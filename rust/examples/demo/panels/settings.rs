use uipanel::{Builder, Control, UiLayoutTree, UiPanel};

use crate::app::{Command, Model};

/// Rows that never change: declared once.
pub struct SettingsPanel;

impl UiPanel for SettingsPanel {
    type Model = Model;
    type Command = Command;

    fn build(&mut self, layout: &mut UiLayoutTree<Model, Command>) {
        let mut column = Builder::root(layout, "settings");
        column.heading("settings.heading", "Settings");
        column.tabs(
            "settings.tabs",
            &[("general", "General"), ("render", "Render")],
            |selected, page| match selected {
                "render" => render_page(page),
                _ => general_page(page),
            },
        );
        column.divider("settings.divider");
        column.row("settings.footer", |row| {
            row.widget(
                "settings.reset",
                Control::button("Reset", |_| Command::Reset)
                    .enabled_if(|m: &Model| *m != Model { status: m.status.clone(), ..Model::default() }),
            );
        });
    }
}

fn general_page(page: &mut Builder<'_, Model, Command>) {
    page.field(
        "settings.title",
        "Title",
        Control::text_field(|m: &Model| m.title.clone(), Command::SetTitle),
    );
    page.field(
        "settings.visible",
        "Visible",
        Control::checkbox(|m: &Model| m.visible, Command::SetVisible),
    );
    page.field(
        "settings.units",
        "Lengths",
        Control::combo(
            &["inches", "millimeters"],
            |m: &Model| m.units.clone(),
            Command::SetUnits,
        ),
    );
    page.section("settings.look", "Look", true, |section| {
        section.field(
            "settings.color",
            "Color",
            Control::color(|m: &Model| m.color, Command::SetColor),
        );
    });
}

fn render_page(page: &mut Builder<'_, Model, Command>) {
    page.field(
        "settings.exposure",
        "Exposure",
        Control::slider_f32(-4.0..=4.0, |m: &Model| m.exposure, Command::SetExposure),
    );
    page.field(
        "settings.samples",
        "Samples",
        Control::drag_u32(1..=4096, |m: &Model| m.samples, Command::SetSamples),
    );
    page.field(
        "settings.progress",
        "Progress",
        Control::progress(
            |m: &Model| m.samples as f32 / 4096.0,
            |m: &Model| format!("{} / 4096", m.samples),
        ),
    );
}
