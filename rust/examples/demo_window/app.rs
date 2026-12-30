//! What the controls show, their edits and where the window goes.

use uipanel::{PanelHost, UiApp, UiFrame, WindowState};

use crate::panels::{demo::DemoPanel, launcher::LauncherPanel};

const WINDOW_WIDTH: f32 = 460.0;

/// Nothing else depends on these.
#[derive(Debug, Clone, PartialEq)]
pub struct DemoValues {
    pub checkbox: bool,
    pub slider: f32,
    pub text: String,
    pub rows: [DemoRow; 4],
}

#[derive(Debug, Clone, PartialEq)]
pub struct DemoRow {
    pub text: String,
    pub enabled: bool,
    pub value: f32,
}

impl Default for DemoValues {
    fn default() -> Self {
        let row = |text: &str, enabled, value| DemoRow { text: text.into(), enabled, value };
        Self {
            checkbox: true,
            slider: 0.5,
            text: "Editable text".into(),
            rows: [
                row("First row", true, 0.25),
                row("Second row", false, 0.5),
                row("Third row", true, 0.75),
                row("Fourth row", true, 1.0),
            ],
        }
    }
}

#[derive(Debug, Clone, PartialEq)]
pub enum Command {
    OpenDemo,
    Checkbox(bool),
    Slider(f32),
    Text(String),
    RowText(usize, String),
    RowEnabled(usize, bool),
    RowValue(usize, f32),
}

pub struct DemoWindowApp {
    pub values: DemoValues,
    pub window: WindowState,
    demo: PanelHost<DemoPanel>,
    launcher: PanelHost<LauncherPanel>,
}

impl Default for DemoWindowApp {
    fn default() -> Self {
        Self {
            values: DemoValues::default(),
            window: WindowState::OPEN,
            demo: PanelHost::new(DemoPanel),
            launcher: PanelHost::new(LauncherPanel),
        }
    }
}

impl UiApp for DemoWindowApp {
    type Command = Command;

    fn ui(&mut self, frame: &mut UiFrame<'_, Command>) {
        frame.top("launcher", &mut self.launcher, &self.values);
        frame.window(
            "demo",
            "Demo",
            WINDOW_WIDTH,
            &mut self.window,
            &mut self.demo,
            &self.values,
        );
    }

    fn update(&mut self, command: Command) {
        let values = &mut self.values;
        match command {
            Command::OpenDemo => self.window = WindowState::OPEN,
            Command::Checkbox(value) => values.checkbox = value,
            Command::Slider(value) => values.slider = value,
            Command::Text(value) => values.text = value,
            Command::RowText(row, value) => values.rows[row].text = value,
            Command::RowEnabled(row, value) => values.rows[row].enabled = value,
            Command::RowValue(row, value) => values.rows[row].value = value,
        }
    }
}
