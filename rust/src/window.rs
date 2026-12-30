/// Whether a floating window is shown, and only its title.
#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub struct WindowState {
    pub open: bool,
    pub collapsed: bool,
}

impl WindowState {
    pub const OPEN: Self = Self { open: true, collapsed: false };
}
