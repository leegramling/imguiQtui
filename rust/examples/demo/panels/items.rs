use uipanel::{Builder, Control, UiLayoutTree, UiPanel};

use crate::app::{Command, Model};

/// One row for each record: rebuilt when records come or go.
#[derive(Default)]
pub struct ItemsPanel {
    ids: Vec<u32>,
}

impl UiPanel for ItemsPanel {
    type Model = Model;
    type Command = Command;

    fn needs_rebuild(&mut self, model: &Model) -> bool {
        let ids: Vec<u32> = model.items.iter().map(|item| item.id).collect();
        let changed = ids != self.ids;
        self.ids = ids;
        changed
    }

    fn build(&mut self, layout: &mut UiLayoutTree<Model, Command>) {
        let mut column = Builder::root(layout, "items");
        column.heading("items.heading", "Items");
        column.table("items.table", &["Name", "Enabled", ""], |table| {
            for &id in &self.ids {
                table.row(&id.to_string(), |name, row| {
                    // Each closure looks its record up again when it is used.
                    let find = move |m: &Model| m.items.iter().find(|item| item.id == id).cloned();
                    row.widget(
                        &format!("{name}.name"),
                        Control::text(move |m| find(m).map_or(String::new(), |i| i.name)),
                    );
                    row.widget(
                        &format!("{name}.enabled"),
                        Control::checkbox(
                            move |m| find(m).is_some_and(|i| i.enabled),
                            move |on| Command::SetItemEnabled(id, on),
                        ),
                    );
                    row.widget(
                        &format!("{name}.remove"),
                        Control::button("Remove", move |_| Command::RemoveItem(id)),
                    );
                });
            }
        });
        column.row("items.actions", |row| {
            row.widget("items.add", Control::button("Add item", |_| Command::AddItem));
        });
    }
}
