//! A small application to copy when starting a new one.
//!
//! cargo run --example demo
//! cargo run --example demo -- --test-plan tests/plans/settings.json

mod app;
mod panels;

use uipanel::shell::{ShellApp, ShellOptions, run};

impl ShellApp for app::DemoApp {}

fn main() -> Result<(), String> {
    run(app::DemoApp::default(), ShellOptions::new("uipanel demo").from_args()?)
}
