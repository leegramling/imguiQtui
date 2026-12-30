//! What a cell of a panel shows. Values are read from the model on every frame
//! and edits are turned into commands; the tree never holds a copy.

use std::{ops::RangeInclusive, rc::Rc};

use crate::widgets::UiWidgets;

type Read<M, T> = Rc<dyn Fn(&M) -> T>;
type Write<C, T> = Rc<dyn Fn(T) -> C>;
type Draw<M, C> = Rc<dyn Fn(&mut UiWidgets<'_, C>, &M)>;

/// Text that is fixed, or read from the model.
pub(crate) enum Text<M> {
    Fixed(String),
    Read(Read<M, String>),
}

impl<M> Text<M> {
    fn get(&self, model: &M) -> String {
        match self {
            Self::Fixed(text) => text.clone(),
            Self::Read(read) => read(model),
        }
    }
}

enum What<M, C> {
    Label(Text<M>),
    Muted(Text<M>),
    Heading(Text<M>),
    Divider,
    Button(Text<M>, Read<M, C>),
    Checkbox(Read<M, bool>, Write<C, bool>),
    SliderF32(RangeInclusive<f32>, Read<M, f32>, Write<C, f32>),
    SliderU32(RangeInclusive<u32>, Read<M, u32>, Write<C, u32>),
    DragF32(RangeInclusive<f32>, f32, Read<M, f32>, Write<C, f32>),
    DragU32(RangeInclusive<u32>, Read<M, u32>, Write<C, u32>),
    TextField(Read<M, String>, Write<C, String>),
    Combo(Read<M, Vec<String>>, Read<M, String>, Write<C, String>),
    Color(Read<M, [f32; 3]>, Write<C, [f32; 3]>),
    Progress(Read<M, f32>, Read<M, String>),
    Tab { group: String, id: String, label: String, selected: bool },
    Section { title: String, open: bool },
    Custom(Draw<M, C>),
}

/// A request from a control to change the tree itself.
pub(crate) enum Toggle {
    Section(String, bool),
    Tab(String, String),
}

pub struct Control<M, C> {
    what: What<M, C>,
    enabled: Option<Read<M, bool>>,
}

impl<M, C> From<What<M, C>> for Control<M, C> {
    fn from(what: What<M, C>) -> Self {
        Self { what, enabled: None }
    }
}

macro_rules! rc {
    ($f:expr) => {
        Rc::new($f)
    };
}

impl<M: 'static, C: 'static> Control<M, C> {
    pub fn label(text: impl Into<String>) -> Self {
        What::Label(Text::Fixed(text.into())).into()
    }

    /// A label whose text follows the model.
    pub fn text(read: impl Fn(&M) -> String + 'static) -> Self {
        What::Label(Text::Read(rc!(read))).into()
    }

    pub fn muted(text: impl Into<String>) -> Self {
        What::Muted(Text::Fixed(text.into())).into()
    }

    pub fn heading(text: impl Into<String>) -> Self {
        What::Heading(Text::Fixed(text.into())).into()
    }

    pub fn divider() -> Self {
        What::Divider.into()
    }

    pub fn button(label: impl Into<String>, command: impl Fn(&M) -> C + 'static) -> Self {
        What::Button(Text::Fixed(label.into()), rc!(command)).into()
    }

    pub fn checkbox(
        read: impl Fn(&M) -> bool + 'static,
        write: impl Fn(bool) -> C + 'static,
    ) -> Self {
        What::Checkbox(rc!(read), rc!(write)).into()
    }

    pub fn slider_f32(
        range: RangeInclusive<f32>,
        read: impl Fn(&M) -> f32 + 'static,
        write: impl Fn(f32) -> C + 'static,
    ) -> Self {
        What::SliderF32(range, rc!(read), rc!(write)).into()
    }

    pub fn slider_u32(
        range: RangeInclusive<u32>,
        read: impl Fn(&M) -> u32 + 'static,
        write: impl Fn(u32) -> C + 'static,
    ) -> Self {
        What::SliderU32(range, rc!(read), rc!(write)).into()
    }

    /// A number that is dragged or typed; `speed` is the change per pixel.
    pub fn drag_f32(
        range: RangeInclusive<f32>,
        speed: f32,
        read: impl Fn(&M) -> f32 + 'static,
        write: impl Fn(f32) -> C + 'static,
    ) -> Self {
        What::DragF32(range, speed, rc!(read), rc!(write)).into()
    }

    pub fn drag_u32(
        range: RangeInclusive<u32>,
        read: impl Fn(&M) -> u32 + 'static,
        write: impl Fn(u32) -> C + 'static,
    ) -> Self {
        What::DragU32(range, rc!(read), rc!(write)).into()
    }

    /// Each edit is sent at once, so the model must apply it.
    pub fn text_field(
        read: impl Fn(&M) -> String + 'static,
        write: impl Fn(String) -> C + 'static,
    ) -> Self {
        What::TextField(rc!(read), rc!(write)).into()
    }

    pub fn combo(
        options: &[&str],
        read: impl Fn(&M) -> String + 'static,
        write: impl Fn(String) -> C + 'static,
    ) -> Self {
        let options: Vec<String> = options.iter().map(|o| o.to_string()).collect();
        Self::list_combo(move |_| options.clone(), read, write)
    }

    /// A combo whose choices come from the model.
    pub fn list_combo(
        options: impl Fn(&M) -> Vec<String> + 'static,
        read: impl Fn(&M) -> String + 'static,
        write: impl Fn(String) -> C + 'static,
    ) -> Self {
        What::Combo(rc!(options), rc!(read), rc!(write)).into()
    }

    /// Color swatch with a picker. Values are linear.
    pub fn color(
        read: impl Fn(&M) -> [f32; 3] + 'static,
        write: impl Fn([f32; 3]) -> C + 'static,
    ) -> Self {
        What::Color(rc!(read), rc!(write)).into()
    }

    /// Bar with a fraction from 0 to 1 and the text drawn over it.
    pub fn progress(
        fraction: impl Fn(&M) -> f32 + 'static,
        text: impl Fn(&M) -> String + 'static,
    ) -> Self {
        What::Progress(rc!(fraction), rc!(text)).into()
    }

    /// Anything else, made of wrapper widgets.
    pub fn custom(draw: impl Fn(&mut UiWidgets<'_, C>, &M) + 'static) -> Self {
        What::Custom(rc!(draw)).into()
    }

    /// Greys the control out while this is false. Tests cannot use it then.
    pub fn enabled_if(mut self, enabled: impl Fn(&M) -> bool + 'static) -> Self {
        self.enabled = Some(rc!(enabled));
        self
    }

    pub(crate) fn tab(group: &str, id: &str, label: &str, selected: bool) -> Self {
        let (group, id, label) = (group.into(), id.into(), label.into());
        What::Tab { group, id, label, selected }.into()
    }

    pub(crate) fn section(title: &str, open: bool) -> Self {
        What::Section { title: title.into(), open }.into()
    }

    pub(crate) fn draw(
        &self,
        name: &str,
        widgets: &mut UiWidgets<'_, C>,
        model: &M,
    ) -> Option<Toggle> {
        widgets.set_enabled(self.enabled.as_ref().is_none_or(|enabled| enabled(model)));
        match &self.what {
            What::Label(text) => widgets.label(name, &text.get(model)),
            What::Muted(text) => widgets.muted(name, &text.get(model)),
            What::Heading(text) => widgets.heading(name, &text.get(model)),
            What::Divider => widgets.separator(),
            What::Button(label, command) => {
                if widgets.button(name, &label.get(model)) {
                    widgets.emit(command(model));
                }
            }
            What::Checkbox(read, write) => {
                let mut value = read(model);
                if widgets.checkbox(name, &mut value, "") {
                    widgets.emit(write(value));
                }
            }
            What::SliderF32(range, read, write) => {
                let mut value = read(model);
                if widgets.slider_f32(name, &mut value, range.clone()) {
                    widgets.emit(write(value));
                }
            }
            What::SliderU32(range, read, write) => {
                let mut value = read(model);
                if widgets.slider_u32(name, &mut value, range.clone()) {
                    widgets.emit(write(value));
                }
            }
            What::DragF32(range, speed, read, write) => {
                let mut value = read(model);
                if widgets.drag_f32(name, &mut value, range.clone(), *speed) {
                    widgets.emit(write(value));
                }
            }
            What::DragU32(range, read, write) => {
                let mut value = read(model);
                if widgets.drag_u32(name, &mut value, range.clone()) {
                    widgets.emit(write(value));
                }
            }
            What::TextField(read, write) => {
                let mut value = read(model);
                if widgets.text_field(name, &mut value) {
                    widgets.emit(write(value));
                }
            }
            What::Combo(options, read, write) => {
                let mut value = read(model);
                if widgets.combo(name, &mut value, &options(model)) {
                    widgets.emit(write(value));
                }
            }
            What::Color(read, write) => {
                let mut value = read(model);
                if widgets.color(name, &mut value) {
                    widgets.emit(write(value));
                }
            }
            What::Progress(fraction, text) => {
                widgets.progress(name, fraction(model), &text(model));
            }
            What::Tab { group, id, label, selected } => {
                if widgets.tab(name, label, *selected) && !selected {
                    return Some(Toggle::Tab(group.clone(), id.clone()));
                }
            }
            What::Section { title, open } => {
                if widgets.section_header(name, title, *open) {
                    return Some(Toggle::Section(name.into(), !open));
                }
            }
            What::Custom(draw) => draw(widgets, model),
        }
        None
    }
}
