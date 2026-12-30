//! Headless tests of the demo's real panels: no window and no GPU.

#[path = "../examples/demo/app.rs"]
mod app;
#[path = "../examples/demo/panels/mod.rs"]
mod panels;

use app::{Command, DemoApp};
use uipanel::{UiSession, plan, testing::UiTestError};

fn session() -> UiSession<DemoApp> {
    UiSession::new(DemoApp::default())
}

#[test]
fn every_editor_emits_its_command() {
    let mut ui = session();
    ui.harness.set_text("settings.title", "Kitchen");
    ui.harness.set_bool("settings.visible", false);
    ui.harness.set_text("settings.units", "millimeters");
    ui.harness.set_color("settings.color", [1.0, 0.0, 0.0]);
    ui.harness.click("settings.tabs.render");
    // The new tab is built in the next frame.
    ui.harness.wait_frames(1);
    ui.harness.set_f32("settings.exposure", 9.0);
    ui.harness.set_u32("settings.samples", 64);
    assert_eq!(
        ui.run().unwrap(),
        [
            Command::SetTitle("Kitchen".into()),
            Command::SetVisible(false),
            Command::SetUnits("millimeters".into()),
            Command::SetColor([1.0, 0.0, 0.0]),
            // Kept within the range of the slider.
            Command::SetExposure(4.0),
            Command::SetSamples(64),
        ]
    );
    ui.harness.assert_u32("settings.samples", 64).unwrap();
    ui.harness.assert_text("settings.progress", "64 / 4096").unwrap();
}

#[test]
fn rows_follow_the_records() {
    let mut ui = session();
    ui.harness.click("items.add");
    ui.harness.wait_frames(1);
    ui.harness.set_bool("items.table.3.enabled", false);
    ui.harness.click("items.table.1.remove");
    assert_eq!(
        ui.run().unwrap(),
        [
            Command::AddItem,
            Command::SetItemEnabled(3, false),
            Command::RemoveItem(1),
        ]
    );
    assert!(ui.harness.get("items.table.1.name").is_err());
    ui.harness.assert_text("items.table.3.name", "Item 3").unwrap();
}

#[test]
fn a_closed_section_hides_its_widgets() {
    let mut ui = session();
    ui.harness.click("settings.look");
    ui.run().unwrap();
    assert!(ui.harness.get("settings.color").is_err());
    ui.harness.set_color("settings.color", [0.0; 3]);
    assert!(matches!(ui.step(), Err(UiTestError::UnconsumedAction(_))));
}

#[test]
fn wrong_actions_fail() {
    let mut ui = session();
    ui.harness.click("settings.missing");
    assert!(matches!(ui.step(), Err(UiTestError::UnconsumedAction(_))));
    ui.harness.set_bool("settings.title", true);
    assert!(matches!(ui.step(), Err(UiTestError::WrongAction { .. })));
    ui.harness.set_text("settings.units", "cubits");
    assert!(matches!(ui.step(), Err(UiTestError::Rejected(_))));
    // Nothing differs from the defaults yet, so there is nothing to reset.
    ui.harness.click("settings.reset");
    assert_eq!(ui.step(), Err(UiTestError::Disabled("settings.reset".into())));
    assert_eq!(ui.app.model, app::Model::default());
}

#[test]
fn the_real_pointer_and_keyboard_work() {
    let mut ui = session();
    assert_eq!(
        ui.pointer_click("settings.visible").unwrap(),
        [Command::SetVisible(false)]
    );
    assert_eq!(ui.pointer_click("items.add").unwrap(), [Command::AddItem]);
    ui.pointer_click("settings.title").unwrap();
    let input = ui.headless_input(vec![egui::Event::Text("!".into())]);
    let (mut output, result) = ui.frame(input);
    output.egui.textures_delta.clear();
    result.unwrap();
    assert!(matches!(output.commands.as_slice(), [Command::SetTitle(t)] if t.contains('!')));
}

fn passes(plan_file: &str) {
    let path = format!("{}/tests/plans/{plan_file}", env!("CARGO_MANIFEST_DIR"));
    let report = plan::run_headless(&mut session(), plan::TestPlan::load(path).unwrap());
    assert!(report.passed, "{report:?}");
}

#[test]
fn the_settings_plan_passes() {
    passes("settings.json");
}

#[test]
fn the_items_plan_passes() {
    passes("items.json");
}
