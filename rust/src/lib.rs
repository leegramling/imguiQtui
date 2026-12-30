//! Retained-mode panels on top of egui.
//!
//! A panel declares its rows and controls once. Each control has a stable name,
//! a function that reads its value from your model and one that turns an edit
//! into your command type. Tests drive the same panels by those names.
//!
//! - [`UiPanel`] and [`Builder`] describe a panel.
//! - [`UiWidgets`] is the only place that calls egui widgets.
//! - [`UiApp`] and [`UiSession`] run frames, with or without a window.
//! - [`plan`] replays JSON test plans; [`shell`] is the winit + wgpu window.

mod builder;
mod control;
mod layout;
mod panel;
pub mod plan;
mod session;
#[cfg(feature = "shell")]
pub mod shell;
pub mod testing;
mod theme;
mod widgets;
mod window;

pub use builder::{Builder, TableBuilder};
pub use control::Control;
pub use layout::{UiEdges, UiLayoutTree, UiLength, UiRect};
pub use panel::{PanelHost, UiPanel, UiRenderContext};
pub use session::{UiApp, UiFrame, UiFrameOutput, UiSession};
pub use theme::UiTheme;
pub use widgets::UiWidgets;
pub use window::WindowState;
