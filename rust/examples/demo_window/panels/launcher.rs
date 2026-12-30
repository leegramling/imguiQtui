use uipanel::{Builder, Control, UiLayoutTree, UiPanel};

use crate::app::{Command, DemoValues};

/// Brings the window back after it was closed.
pub struct LauncherPanel;

impl UiPanel for LauncherPanel {
    type Model = DemoValues;
    type Command = Command;

    fn build(&mut self, layout: &mut UiLayoutTree<DemoValues, Command>) {
        let mut column = Builder::root(layout, "launcher");
        column.row("launcher.row", |row| {
            row.fixed(
                "window.demo.open",
                110.0,
                Control::button("Demo window", |_| Command::OpenDemo),
            );
        });
    }
}
