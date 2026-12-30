//! Shows the controls of the shared UI side by side, to look at and to try.

use uipanel::{Builder, Control, UiLayoutTree, UiPanel};

use crate::app::{Command, DemoValues};

type Column<'a> = Builder<'a, DemoValues, Command>;

const TABLE: [[&str; 3]; 5] = [
    ["Name", "Type", "Value"],
    ["Samples", "u32", "24"],
    ["Exposure", "f32", "0.0"],
    ["Max bounces", "u32", "3"],
    ["Environment", "f32", "1.0"],
];

pub struct DemoPanel;

impl UiPanel for DemoPanel {
    type Model = DemoValues;
    type Command = Command;

    fn build(&mut self, layout: &mut UiLayoutTree<DemoValues, Command>) {
        let mut column = Builder::root(layout, "demo");
        widgets(&mut column);
        column.divider("demo.divider_1");
        line(&mut column, "demo.horizontal.title", Control::heading("HLayout"));
        column.row("demo.horizontal", |row| {
            for (name, text) in [("left", "Left"), ("center", "Center"), ("right", "Right")] {
                row.widget(&format!("demo.horizontal.{name}"), Control::label(text));
            }
        });
        column.divider("demo.divider_2");
        line(&mut column, "demo.vertical.title", Control::heading("VLayout"));
        for (name, text) in [("top", "Top"), ("middle", "Middle"), ("bottom", "Bottom")] {
            line(&mut column, &format!("demo.vertical.{name}"), Control::label(text));
        }
        column.divider("demo.divider_3");
        flex_rows(&mut column);
        column.divider("demo.divider_4");
        table(&mut column);
    }
}

/// One control across the window, lined up with the labelled rows.
fn line(column: &mut Column<'_>, name: &str, control: Control<DemoValues, Command>) {
    column.row(&format!("{name}_row"), |row| row.widget(name, control));
}

fn widgets(column: &mut Column<'_>) {
    line(column, "demo.widgets.title", Control::heading("Widgets"));
    line(
        column,
        "demo.widgets.description",
        Control::muted("Label, button, checkbox, slider, input, and progress"),
    );
    line(
        column,
        "demo.widgets.button",
        Control::button("Button", |_| Command::Text("Button clicked".into())),
    );
    column.field(
        "demo.widgets.checkbox",
        "Checkbox",
        Control::checkbox(|v: &DemoValues| v.checkbox, Command::Checkbox),
    );
    column.field(
        "demo.widgets.slider",
        "Slider",
        Control::slider_f32(0.0..=1.0, |v: &DemoValues| v.slider, Command::Slider),
    );
    column.field(
        "demo.widgets.text",
        "Input",
        Control::text_field(|v: &DemoValues| v.text.clone(), Command::Text),
    );
    column.field(
        "demo.widgets.progress",
        "Progress",
        Control::progress(
            |v: &DemoValues| v.slider,
            |v: &DemoValues| format!("{:.0}%", v.slider * 100.0),
        ),
    );
}

fn flex_rows(column: &mut Column<'_>) {
    line(column, "demo.flex.title", Control::heading("FlexLayout"));
    line(
        column,
        "demo.flex.description",
        Control::muted("Each column gets a share of the width:"),
    );
    for index in 0..4 {
        let name = format!("demo.flex.row.{index}");
        column.row(&name, |row| {
            row.share(
                &format!("{name}.label"),
                0.16,
                Control::label(format!("Row {}", index + 1)),
            );
            row.share(
                &format!("{name}.input"),
                0.4,
                Control::text_field(
                    move |v: &DemoValues| v.rows[index].text.clone(),
                    move |text| Command::RowText(index, text),
                ),
            );
            row.share(
                &format!("{name}.enabled"),
                0.1,
                Control::checkbox(
                    move |v: &DemoValues| v.rows[index].enabled,
                    move |on| Command::RowEnabled(index, on),
                ),
            );
            // The last one takes what the gaps leave.
            row.widget(
                &format!("{name}.value"),
                Control::slider_f32(
                    0.0..=1.0,
                    move |v: &DemoValues| v.rows[index].value,
                    move |value| Command::RowValue(index, value),
                ),
            );
        });
    }
}

fn table(column: &mut Column<'_>) {
    line(column, "demo.table.title", Control::heading("Table"));
    for (index, cells) in TABLE.iter().enumerate() {
        let name = format!("demo.table.{index}");
        column.row(&name, |row| {
            for (column, text) in ["name", "type", "value"].iter().zip(cells) {
                let control = if index == 0 {
                    Control::muted(*text)
                } else {
                    Control::label(*text)
                };
                row.widget(&format!("{name}.{column}"), control);
            }
        });
    }
}
