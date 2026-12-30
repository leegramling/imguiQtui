//! wgpuRender's Demo window: the shared controls side by side.
//!
//! cargo run --example demo_window
//! cargo run --example demo_window -- --test-plan tests/plans/demo_window.json

mod app;
mod panels;

use uipanel::shell::{ShellApp, ShellOptions, run};

impl ShellApp for app::DemoWindowApp {}

fn main() -> Result<(), String> {
    run(
        app::DemoWindowApp::default(),
        ShellOptions::new("uipanel demo window").from_args()?,
    )
}
