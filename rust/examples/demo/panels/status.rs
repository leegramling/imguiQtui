use uipanel::{Builder, Control, UiLayoutTree, UiPanel};

use crate::app::{Command, Model};

pub struct StatusPanel;

impl UiPanel for StatusPanel {
    type Model = Model;
    type Command = Command;

    fn build(&mut self, layout: &mut UiLayoutTree<Model, Command>) {
        let mut column = Builder::root(layout, "status");
        column.widget("status.text", Control::text(|m: &Model| m.status.clone()));
    }
}
