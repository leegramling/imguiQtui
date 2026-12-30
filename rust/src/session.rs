//! One frame of an application, the same with or without a window.

use std::fmt::Debug;

use egui::{FullOutput, RawInput};

use crate::{
    panel::{PanelHost, UiPanel},
    testing::{UiTestError, UiTestHarness},
    theme::UiTheme,
    widgets::UiWidgets,
    window::WindowState,
};

/// An application: it places its panels and applies their commands.
pub trait UiApp {
    type Command: Clone + Debug;

    /// Places the panels. Sides first, then `central`, if the middle is not
    /// left to your own drawing.
    fn ui(&mut self, frame: &mut UiFrame<'_, Self::Command>);

    /// The only place where the model changes.
    fn update(&mut self, command: Self::Command);

    fn theme(&self) -> UiTheme {
        UiTheme::default()
    }

    fn wants_exit(&self) -> bool {
        false
    }
}

pub struct UiFrame<'a, C> {
    root: &'a mut egui::Ui,
    theme: UiTheme,
    commands: &'a mut Vec<C>,
    harness: &'a mut UiTestHarness,
}

enum Edge {
    Top,
    Bottom,
    Left,
    Right,
}

impl<C> UiFrame<'_, C> {
    /// A strip across the top, as high as its rows.
    pub fn top<P>(&mut self, id: &str, host: &mut PanelHost<P>, model: &P::Model)
    where
        P: UiPanel<Command = C>,
        P::Model: 'static,
        C: 'static,
    {
        self.side(Edge::Top, id, None, host, model);
    }

    pub fn bottom<P>(&mut self, id: &str, host: &mut PanelHost<P>, model: &P::Model)
    where
        P: UiPanel<Command = C>,
        P::Model: 'static,
        C: 'static,
    {
        self.side(Edge::Bottom, id, None, host, model);
    }

    pub fn left<P>(&mut self, id: &str, width: f32, host: &mut PanelHost<P>, model: &P::Model)
    where
        P: UiPanel<Command = C>,
        P::Model: 'static,
        C: 'static,
    {
        self.side(Edge::Left, id, Some(width), host, model);
    }

    pub fn right<P>(&mut self, id: &str, width: f32, host: &mut PanelHost<P>, model: &P::Model)
    where
        P: UiPanel<Command = C>,
        P::Model: 'static,
        C: 'static,
    {
        self.side(Edge::Right, id, Some(width), host, model);
    }

    fn side<P>(
        &mut self,
        edge: Edge,
        id: &str,
        width: Option<f32>,
        host: &mut PanelHost<P>,
        model: &P::Model,
    ) where
        P: UiPanel<Command = C>,
        P::Model: 'static,
        C: 'static,
    {
        let id = id.to_owned();
        let panel = match edge {
            Edge::Top => egui::Panel::top(id),
            Edge::Bottom => egui::Panel::bottom(id),
            Edge::Left => egui::Panel::left(id),
            Edge::Right => egui::Panel::right(id),
        };
        let panel = match width {
            Some(width) => panel.exact_size(width),
            None => panel.resizable(false),
        };
        let (theme, commands, harness) = (self.theme, &mut *self.commands, &mut *self.harness);
        panel.show(self.root, |ui| {
            if width.is_some() {
                egui::ScrollArea::vertical()
                    .auto_shrink(false)
                    .show(ui, |ui| host.show(ui, theme, model, commands, harness));
            } else {
                host.show(ui, theme, model, commands, harness);
            }
        });
    }

    /// A floating window of a fixed width, while `state` is open. It can be
    /// dragged, minimized and closed; opening it is up to the application.
    pub fn window<P>(
        &mut self,
        name: &str,
        title: &str,
        width: f32,
        state: &mut WindowState,
        host: &mut PanelHost<P>,
        model: &P::Model,
    ) where
        P: UiPanel<Command = C>,
        P::Model: 'static,
        C: 'static,
    {
        if !state.open {
            return;
        }
        let name = format!("window.{name}");
        let (theme, commands, harness) = (self.theme, &mut *self.commands, &mut *self.harness);
        let screen = self.root.ctx().content_rect().height();
        egui::Window::new(title)
            .id(egui::Id::new(&name))
            .title_bar(false)
            .resizable(false)
            .default_pos([40.0, 48.0])
            // egui's own default would cut tall contents short.
            .default_height(screen - 60.0)
            .show(self.root, |ui| {
                ui.set_width(width);
                UiWidgets::new(ui, theme, commands, harness).window_header(&name, title, state);
                if state.collapsed {
                    return;
                }
                // Contents taller than the screen scroll.
                let height = ui.ctx().content_rect().height() - 100.0;
                egui::ScrollArea::vertical()
                    .max_height(height.max(100.0))
                    .show(ui, |ui| host.show(ui, theme, model, commands, harness));
            });
    }

    /// Fills what the sides left free.
    pub fn central<P>(&mut self, host: &mut PanelHost<P>, model: &P::Model)
    where
        P: UiPanel<Command = C>,
        P::Model: 'static,
        C: 'static,
    {
        let (theme, commands, harness) = (self.theme, &mut *self.commands, &mut *self.harness);
        egui::CentralPanel::default().show(self.root, |ui| {
            egui::ScrollArea::vertical()
                .auto_shrink(false)
                .show(ui, |ui| host.show(ui, theme, model, commands, harness));
        });
    }
}

pub struct UiFrameOutput<C> {
    /// For the renderer.
    pub egui: FullOutput,
    /// Already applied to the application.
    pub commands: Vec<C>,
    /// The area no panel took, in points.
    pub viewport: egui::Rect,
}

/// An application with its egui context and test harness.
pub struct UiSession<A: UiApp> {
    pub app: A,
    pub harness: UiTestHarness,
    context: egui::Context,
    /// Size of the screen in headless frames.
    pub size: [f32; 2],
    time: f64,
}

impl<A: UiApp> UiSession<A> {
    pub fn new(app: A) -> Self {
        let context = egui::Context::default();
        // egui may otherwise run a frame twice to settle sizes, and widgets
        // must act only once.
        context.options_mut(|options| options.max_passes = std::num::NonZeroUsize::MIN);
        Self {
            app,
            harness: UiTestHarness::default(),
            context,
            size: [1200.0, 800.0],
            time: 0.0,
        }
    }

    pub fn context(&self) -> &egui::Context {
        &self.context
    }

    /// Runs the UI once with real or made-up input and applies its commands.
    /// An error means that a scripted action failed; the frame still happened.
    pub fn frame(
        &mut self,
        input: RawInput,
    ) -> (UiFrameOutput<A::Command>, Result<(), UiTestError>) {
        let theme = self.app.theme();
        theme.apply(&self.context);
        let mut commands = Vec::new();
        let mut viewport = egui::Rect::NOTHING;
        self.harness.begin_frame();
        let Self { app, harness, context, .. } = self;
        let egui = context.run_ui(input, |root| {
            let mut frame = UiFrame { root, theme, commands: &mut commands, harness };
            app.ui(&mut frame);
            viewport = frame.root.available_rect_before_wrap();
        });
        let result = self.harness.finish_frame();
        for command in &commands {
            self.app.update(command.clone());
        }
        (UiFrameOutput { egui, commands, viewport }, result)
    }

    /// The input of a frame without a window.
    pub fn headless_input(&mut self, events: Vec<egui::Event>) -> RawInput {
        self.time += 1.0 / 60.0;
        RawInput {
            screen_rect: Some(egui::Rect::from_min_size(
                egui::Pos2::ZERO,
                self.size.into(),
            )),
            time: Some(self.time),
            events,
            ..Default::default()
        }
    }

    fn headless_frame(
        &mut self,
        events: Vec<egui::Event>,
    ) -> Result<Vec<A::Command>, UiTestError> {
        let input = self.headless_input(events);
        let (mut output, result) = self.frame(input);
        output.egui.textures_delta.clear();
        result.map(|()| output.commands)
    }

    /// One frame without a window. Takes at most one queued action.
    pub fn step(&mut self) -> Result<Vec<A::Command>, UiTestError> {
        self.headless_frame(Vec::new())
    }

    /// Runs all queued actions and one more frame, which shows the result.
    pub fn run(&mut self) -> Result<Vec<A::Command>, UiTestError> {
        let mut commands = Vec::new();
        while self.harness.pending_actions() > 0 {
            commands.extend(self.step()?);
        }
        commands.extend(self.step()?);
        Ok(commands)
    }

    /// Presses and releases the real mouse button over a widget, which checks
    /// that egui itself reacts and not only the scripted path.
    pub fn pointer_click(&mut self, target: &str) -> Result<Vec<A::Command>, UiTestError> {
        if self.harness.get(target).is_err() {
            self.step()?;
        }
        let mut commands = Vec::new();
        for events in pointer_click_events(&self.harness, target)? {
            commands.extend(self.headless_frame(events)?);
        }
        commands.extend(self.step()?);
        Ok(commands)
    }
}

/// The events of each frame of a click on a widget.
pub(crate) fn pointer_click_events(
    harness: &UiTestHarness,
    target: &str,
) -> Result<Vec<Vec<egui::Event>>, UiTestError> {
    let widget = harness.get(target)?;
    if !widget.enabled {
        return Err(UiTestError::Disabled(target.into()));
    }
    let [x, y, width, height] = widget.rect;
    let pos = egui::pos2(x + width / 2.0, y + height / 2.0);
    let button = |pressed| egui::Event::PointerButton {
        pos,
        button: egui::PointerButton::Primary,
        pressed,
        modifiers: egui::Modifiers::NONE,
    };
    Ok(vec![
        vec![egui::Event::PointerMoved(pos)],
        vec![button(true)],
        vec![button(false)],
    ])
}
