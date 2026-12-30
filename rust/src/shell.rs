//! The winit + wgpu window of an application, which also plays test plans.
//!
//! Command line: `[--test-plan PLAN.json] [--keep-open]`.

use std::{
    path::Path,
    sync::Arc,
    time::{Duration, Instant},
};

use egui_wgpu::ScreenDescriptor;
use winit::{
    application::ApplicationHandler,
    dpi::LogicalSize,
    event::WindowEvent,
    event_loop::{ActiveEventLoop, ControlFlow, EventLoop},
    window::{Window, WindowId},
};

use crate::{
    plan::{Advance, PlanRunner, TestPlan, TestReport},
    session::{UiApp, UiSession},
};

/// What an application draws under the panels.
pub struct ViewportDraw<'a> {
    pub device: &'a wgpu::Device,
    pub queue: &'a wgpu::Queue,
    pub encoder: &'a mut wgpu::CommandEncoder,
    /// Already cleared to the window color; load it, do not clear it.
    pub target: &'a wgpu::TextureView,
    /// Left, top, width and height of the area without panels, in pixels.
    pub viewport: [u32; 4],
}

/// A `UiApp` with its own drawing. Both methods may be left out.
pub trait ShellApp: UiApp {
    fn init_gpu(&mut self, _device: &wgpu::Device, _format: wgpu::TextureFormat) {}
    fn draw_viewport(&mut self, _draw: ViewportDraw<'_>) {}
}

pub struct ShellOptions {
    pub title: String,
    pub size: [u32; 2],
    pub plan: Option<TestPlan>,
    /// Stay open after the plan.
    pub keep_open: bool,
}

impl ShellOptions {
    pub fn new(title: &str) -> Self {
        Self { title: title.into(), size: [1200, 800], plan: None, keep_open: false }
    }

    /// Reads the test arguments of the command line.
    pub fn from_args(mut self) -> Result<Self, String> {
        let mut args = std::env::args().skip(1);
        while let Some(arg) = args.next() {
            match arg.as_str() {
                "--test-plan" => {
                    let path = args.next().ok_or("--test-plan needs a file")?;
                    self.plan = Some(TestPlan::load(Path::new(&path))?);
                }
                "--keep-open" => self.keep_open = true,
                other => return Err(format!("unknown argument {other}")),
            }
        }
        Ok(self)
    }
}

/// Runs the application until its window closes. An error includes a failed
/// test plan, so that `main` can return it and exit with a failure.
pub fn run<A: ShellApp>(app: A, mut options: ShellOptions) -> Result<(), String> {
    let plan = options.plan.take();
    if let Some(size) = plan.as_ref().and_then(|plan| plan.window_size) {
        options.size = size;
    }
    let event_loop = EventLoop::new().map_err(|e| e.to_string())?;
    let mut shell = Shell {
        session: UiSession::new(app),
        options,
        gpu: None,
        runner: plan.map(PlanRunner::new),
        report: None,
        error: None,
        repaint_at: None,
    };
    event_loop.run_app(&mut shell).map_err(|e| e.to_string())?;
    if let Some(error) = shell.error {
        return Err(error);
    }
    match shell.report {
        Some(report) if !report.passed => Err(format!(
            "test {} failed at step {}: {}",
            report.name,
            report.failed_step.unwrap_or(0),
            report.message.unwrap_or_default()
        )),
        _ if shell.runner.is_some() => Err("closed before the test plan ended".into()),
        _ => Ok(()),
    }
}

struct Gpu {
    window: Arc<Window>,
    input: egui_winit::State,
    surface: wgpu::Surface<'static>,
    device: wgpu::Device,
    queue: wgpu::Queue,
    config: wgpu::SurfaceConfiguration,
    egui: egui_wgpu::Renderer,
}

/// What egui drew last, kept so that a capture can draw it again.
struct Painted {
    jobs: Vec<egui::ClippedPrimitive>,
    screen: ScreenDescriptor,
    viewport: [u32; 4],
}

struct Shell<A: ShellApp> {
    session: UiSession<A>,
    options: ShellOptions,
    gpu: Option<(Gpu, Option<Painted>)>,
    runner: Option<PlanRunner>,
    report: Option<TestReport>,
    error: Option<String>,
    repaint_at: Option<Instant>,
}

impl<A: ShellApp> Shell<A> {
    fn start(&mut self, event_loop: &ActiveEventLoop) -> Result<Gpu, String> {
        let [width, height] = self.options.size;
        let attributes = Window::default_attributes()
            .with_title(&self.options.title)
            .with_inner_size(LogicalSize::new(width, height));
        let window = Arc::new(
            event_loop
                .create_window(attributes)
                .map_err(|e| e.to_string())?,
        );
        let input = egui_winit::State::new(
            self.session.context().clone(),
            egui::ViewportId::ROOT,
            window.as_ref(),
            Some(window.scale_factor() as f32),
            None,
            None,
        );
        let instance = wgpu::Instance::new(
            wgpu::InstanceDescriptor::new_without_display_handle().with_env(),
        );
        let surface = instance
            .create_surface(window.clone())
            .map_err(|e| e.to_string())?;
        let adapter = block_on(instance.request_adapter(&wgpu::RequestAdapterOptions {
            compatible_surface: Some(&surface),
            ..Default::default()
        }))
        .map_err(|e| e.to_string())?;
        let (device, queue) = block_on(adapter.request_device(&wgpu::DeviceDescriptor::default()))
            .map_err(|e| e.to_string())?;
        let size = window.inner_size();
        let mut config = surface
            .get_default_config(&adapter, size.width.max(1), size.height.max(1))
            .ok_or("the adapter cannot draw to this window")?;
        // egui blends in gamma space.
        let formats = surface.get_capabilities(&adapter).formats;
        if let Some(format) = formats.iter().find(|format| !format.is_srgb()) {
            config.format = *format;
        }
        surface.configure(&device, &config);
        let egui =
            egui_wgpu::Renderer::new(&device, config.format, egui_wgpu::RendererOptions::default());
        self.session.app.init_gpu(&device, config.format);
        Ok(Gpu { window, input, surface, device, queue, config, egui })
    }

    /// Runs one UI frame and shows it. With a plan, the runner chooses what
    /// this frame does.
    fn redraw(&mut self, event_loop: &ActiveEventLoop) {
        let Some((mut gpu, mut painted)) = self.gpu.take() else {
            return;
        };
        let mut events = Vec::new();
        if let Some(runner) = &mut self.runner {
            loop {
                match runner.advance(&mut self.session.harness) {
                    Advance::Frame(scripted) => {
                        events = scripted;
                        break;
                    }
                    Advance::Capture(name) => {
                        let folder = runner.plan().output_dir();
                        let result = match &painted {
                            Some(painted) => capture(
                                &mut gpu,
                                painted,
                                &mut self.session.app,
                                &folder.join(format!("{name}.png")),
                            ),
                            None => Err("nothing was drawn yet".into()),
                        };
                        runner.captured(name, result);
                    }
                    Advance::Done(report) => {
                        let folder = runner.plan().output_dir();
                        if let Err(error) = report.write(&folder) {
                            self.error = Some(format!("{}: {error}", folder.display()));
                        }
                        println!(
                            "test {}: {} ({})",
                            report.name,
                            if report.passed { "passed" } else { "FAILED" },
                            folder.join("result.json").display()
                        );
                        self.report = Some(report);
                        self.runner = None;
                        if !self.options.keep_open {
                            event_loop.exit();
                        }
                        break;
                    }
                }
            }
        }
        painted = Some(self.frame(&mut gpu, events));
        self.present(&mut gpu, painted.as_ref().unwrap());
        self.gpu = Some((gpu, painted));
        if self.session.app.wants_exit() {
            event_loop.exit();
        }
    }

    fn frame(&mut self, gpu: &mut Gpu, events: Vec<egui::Event>) -> Painted {
        let mut input = gpu.input.take_egui_input(&gpu.window);
        if self.runner.is_some() {
            // The user's pointer and keys must not disturb a running test.
            input.events = events;
            input.focused = true;
        }
        let (output, result) = self.session.frame(input);
        match &mut self.runner {
            Some(runner) => runner.frame_done(result),
            None => {
                if let Err(error) = result {
                    log::warn!("{error}");
                }
            }
        }
        let mut egui = output.egui;
        gpu.input
            .handle_platform_output(&gpu.window, egui.platform_output);
        let delay = egui
            .viewport_output
            .get(&egui::ViewportId::ROOT)
            .map(|viewport| viewport.repaint_delay);
        self.repaint_at = delay.and_then(|delay| Instant::now().checked_add(delay));

        // egui insists that its texture changes are taken, not only read.
        let mut textures = std::mem::take(&mut egui.textures_delta);
        for (id, deltas) in textures.set.drain() {
            for delta in deltas {
                gpu.egui.update_texture(&gpu.device, &gpu.queue, id, &delta);
            }
        }
        let scale = egui.pixels_per_point;
        let [width, height] = [gpu.config.width, gpu.config.height];
        let left = ((output.viewport.min.x * scale).round().max(0.0) as u32).min(width);
        let top = ((output.viewport.min.y * scale).round().max(0.0) as u32).min(height);
        let viewport = [
            left,
            top,
            ((output.viewport.width() * scale).round().max(0.0) as u32).min(width - left),
            ((output.viewport.height() * scale).round().max(0.0) as u32).min(height - top),
        ];
        let painted = Painted {
            jobs: self.session.context().tessellate(egui.shapes, scale),
            screen: ScreenDescriptor {
                size_in_pixels: [width, height],
                pixels_per_point: scale,
            },
            viewport,
        };
        for id in &textures.free {
            gpu.egui.free_texture(id);
        }
        textures.clear();
        painted
    }

    fn present(&mut self, gpu: &mut Gpu, painted: &Painted) {
        use wgpu::CurrentSurfaceTexture as Current;
        let frame = match gpu.surface.get_current_texture() {
            Current::Success(frame) | Current::Suboptimal(frame) => frame,
            Current::Outdated | Current::Lost => {
                gpu.surface.configure(&gpu.device, &gpu.config);
                gpu.window.request_redraw();
                return;
            }
            // A hidden window is not drawn, but its UI frames still run.
            _ => return,
        };
        let view = frame.texture.create_view(&Default::default());
        let encoder = paint(gpu, painted, &mut self.session.app, &view);
        gpu.queue.submit([encoder.finish()]);
        gpu.queue.present(frame);
    }
}

/// Window color, the application's drawing, then the panels.
fn paint<A: ShellApp>(
    gpu: &mut Gpu,
    painted: &Painted,
    app: &mut A,
    target: &wgpu::TextureView,
) -> wgpu::CommandEncoder {
    let mut encoder = gpu.device.create_command_encoder(&Default::default());
    let color = app.theme().window_background;
    let channel = |value: u8| f64::from(value) / 255.0;
    let clear = wgpu::Color {
        r: channel(color.r()),
        g: channel(color.g()),
        b: channel(color.b()),
        a: 1.0,
    };
    begin_pass(&mut encoder, target, wgpu::LoadOp::Clear(clear));
    app.draw_viewport(ViewportDraw {
        device: &gpu.device,
        queue: &gpu.queue,
        encoder: &mut encoder,
        target,
        viewport: painted.viewport,
    });
    let buffers = gpu.egui.update_buffers(
        &gpu.device,
        &gpu.queue,
        &mut encoder,
        &painted.jobs,
        &painted.screen,
    );
    gpu.queue.submit(buffers);
    let mut pass = begin_pass(&mut encoder, target, wgpu::LoadOp::Load).forget_lifetime();
    gpu.egui.render(&mut pass, &painted.jobs, &painted.screen);
    drop(pass);
    encoder
}

fn begin_pass<'a>(
    encoder: &'a mut wgpu::CommandEncoder,
    view: &wgpu::TextureView,
    load: wgpu::LoadOp<wgpu::Color>,
) -> wgpu::RenderPass<'a> {
    encoder.begin_render_pass(&wgpu::RenderPassDescriptor {
        label: Some("ui"),
        color_attachments: &[Some(wgpu::RenderPassColorAttachment {
            view,
            depth_slice: None,
            resolve_target: None,
            ops: wgpu::Operations { load, store: wgpu::StoreOp::Store },
        })],
        depth_stencil_attachment: None,
        timestamp_writes: None,
        occlusion_query_set: None,
        multiview_mask: None,
    })
}

/// Draws the last frame into a texture of its own and saves it.
fn capture<A: ShellApp>(
    gpu: &mut Gpu,
    painted: &Painted,
    app: &mut A,
    path: &Path,
) -> Result<(), String> {
    let [width, height] = painted.screen.size_in_pixels;
    let size = wgpu::Extent3d { width, height, depth_or_array_layers: 1 };
    let texture = gpu.device.create_texture(&wgpu::TextureDescriptor {
        label: Some("capture"),
        size,
        mip_level_count: 1,
        sample_count: 1,
        dimension: wgpu::TextureDimension::D2,
        format: gpu.config.format,
        usage: wgpu::TextureUsages::RENDER_ATTACHMENT | wgpu::TextureUsages::COPY_SRC,
        view_formats: &[],
    });
    let view = texture.create_view(&Default::default());
    let mut encoder = paint(gpu, painted, app, &view);
    let row = (width * 4).next_multiple_of(wgpu::COPY_BYTES_PER_ROW_ALIGNMENT);
    let buffer = gpu.device.create_buffer(&wgpu::BufferDescriptor {
        label: Some("capture"),
        size: u64::from(row) * u64::from(height),
        usage: wgpu::BufferUsages::COPY_DST | wgpu::BufferUsages::MAP_READ,
        mapped_at_creation: false,
    });
    encoder.copy_texture_to_buffer(
        texture.as_image_copy(),
        wgpu::TexelCopyBufferInfo {
            buffer: &buffer,
            layout: wgpu::TexelCopyBufferLayout {
                offset: 0,
                bytes_per_row: Some(row),
                rows_per_image: None,
            },
        },
        size,
    );
    gpu.queue.submit([encoder.finish()]);
    let (sender, receiver) = std::sync::mpsc::channel();
    buffer.map_async(wgpu::MapMode::Read, .., move |result| {
        let _ = sender.send(result);
    });
    gpu.device
        .poll(wgpu::PollType::wait_indefinitely())
        .map_err(|e| e.to_string())?;
    receiver
        .recv()
        .map_err(|e| e.to_string())?
        .map_err(|e| e.to_string())?;
    let mapped = buffer
        .get_mapped_range(..)
        .map_err(|e| e.to_string())?;
    let mut pixels = Vec::with_capacity(width as usize * height as usize * 4);
    for line in mapped.chunks(row as usize) {
        pixels.extend_from_slice(&line[..width as usize * 4]);
    }
    use wgpu::TextureFormat as Format;
    match gpu.config.format {
        Format::Bgra8Unorm | Format::Bgra8UnormSrgb => {
            pixels.chunks_exact_mut(4).for_each(|p| p.swap(0, 2));
        }
        Format::Rgba8Unorm | Format::Rgba8UnormSrgb => {}
        other => return Err(format!("cannot save a {other:?} window")),
    }
    pixels.chunks_exact_mut(4).for_each(|p| p[3] = 255);
    if let Some(folder) = path.parent() {
        std::fs::create_dir_all(folder).map_err(|e| e.to_string())?;
    }
    let file = std::fs::File::create(path).map_err(|e| e.to_string())?;
    let mut encoder = png::Encoder::new(std::io::BufWriter::new(file), width, height);
    encoder.set_color(png::ColorType::Rgba);
    encoder.set_depth(png::BitDepth::Eight);
    encoder
        .write_header()
        .and_then(|mut writer| writer.write_image_data(&pixels))
        .map_err(|e| e.to_string())
}

impl<A: ShellApp> ApplicationHandler for Shell<A> {
    fn resumed(&mut self, event_loop: &ActiveEventLoop) {
        if self.gpu.is_some() {
            return;
        }
        match self.start(event_loop) {
            Ok(gpu) => {
                gpu.window.request_redraw();
                self.gpu = Some((gpu, None));
            }
            Err(error) => {
                self.error = Some(error);
                event_loop.exit();
            }
        }
    }

    fn window_event(&mut self, event_loop: &ActiveEventLoop, _: WindowId, event: WindowEvent) {
        let Some((gpu, _)) = &mut self.gpu else {
            return;
        };
        let response = gpu.input.on_window_event(&gpu.window, &event);
        match event {
            WindowEvent::CloseRequested => event_loop.exit(),
            WindowEvent::Resized(size) if size.width > 0 && size.height > 0 => {
                gpu.config.width = size.width;
                gpu.config.height = size.height;
                gpu.surface.configure(&gpu.device, &gpu.config);
                gpu.window.request_redraw();
            }
            WindowEvent::RedrawRequested => self.redraw(event_loop),
            _ if response.repaint => gpu.window.request_redraw(),
            _ => {}
        }
    }

    fn about_to_wait(&mut self, event_loop: &ActiveEventLoop) {
        // A test does not wait to be asked: a hidden window gets no redraws.
        if self.runner.is_some() {
            self.redraw(event_loop);
            event_loop.set_control_flow(ControlFlow::wait_duration(Duration::from_millis(16)));
            return;
        }
        match self.repaint_at {
            Some(at) if at <= Instant::now() => {
                self.repaint_at = None;
                if let Some((gpu, _)) = &self.gpu {
                    gpu.window.request_redraw();
                }
                event_loop.set_control_flow(ControlFlow::Wait);
            }
            Some(at) => event_loop.set_control_flow(ControlFlow::WaitUntil(at)),
            None => event_loop.set_control_flow(ControlFlow::Wait),
        }
    }
}

/// wgpu's futures finish without an executor on native backends.
fn block_on<F: Future>(future: F) -> F::Output {
    let waker = std::task::Waker::noop();
    let mut context = std::task::Context::from_waker(waker);
    let mut future = std::pin::pin!(future);
    loop {
        match future.as_mut().poll(&mut context) {
            std::task::Poll::Ready(value) => return value,
            std::task::Poll::Pending => std::thread::yield_now(),
        }
    }
}
