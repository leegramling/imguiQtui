//! Headless tests of the Demo window example.

#[path = "../examples/demo_window/app.rs"]
mod app;
#[path = "../examples/demo_window/panels/mod.rs"]
mod panels;

use app::DemoWindowApp;
use uipanel::{UiSession, plan};

#[test]
fn the_demo_window_plan_passes() {
    let mut ui = UiSession::new(DemoWindowApp::default());
    let path = concat!(env!("CARGO_MANIFEST_DIR"), "/tests/plans/demo_window.json");
    let report = plan::run_headless(&mut ui, plan::TestPlan::load(path).unwrap());
    assert!(report.passed, "{report:?}");
}

#[test]
fn the_window_keeps_its_width_and_holds_its_contents() {
    let mut ui = UiSession::new(DemoWindowApp::default());
    let widths: Vec<f32> = (0..30)
        .map(|_| {
            ui.step().unwrap();
            ui.harness.get("demo.widgets.button").unwrap().rect[2]
        })
        .collect();
    assert!((widths[29] - widths[2]).abs() < 1.0, "{widths:?}");
    let [left, _, width, _] = ui.harness.get("demo.flex.row.0.value").unwrap().rect;
    let [button_left, _, button_width, _] = ui.harness.get("demo.widgets.button").unwrap().rect;
    assert!(left + width <= button_left + button_width + 1.0);
}

#[test]
fn the_window_starts_below_the_launcher() {
    let mut ui = UiSession::new(DemoWindowApp::default());
    ui.size = [900.0, 800.0];
    ui.run().unwrap();
    ui.run().unwrap();
    let [_, top, _, height] = ui.harness.get("window.demo.open").unwrap().rect;
    let close = ui.harness.get("window.demo.close").unwrap().rect;
    assert!(close[1] >= top + height, "{close:?}");
}
