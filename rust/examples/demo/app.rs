//! The model, the commands and where the panels go. No egui here, so tests can
//! include this file without a window.

use uipanel::{PanelHost, UiApp, UiFrame};

use crate::panels::{items::ItemsPanel, settings::SettingsPanel, status::StatusPanel};

#[derive(Debug, Clone, PartialEq)]
pub struct Item {
    /// Stays with the record, for widget names.
    pub id: u32,
    pub name: String,
    pub enabled: bool,
}

#[derive(Debug, Clone, PartialEq)]
pub struct Model {
    pub title: String,
    pub visible: bool,
    pub exposure: f32,
    pub samples: u32,
    pub units: String,
    pub color: [f32; 3],
    pub items: Vec<Item>,
    pub status: String,
}

impl Default for Model {
    fn default() -> Self {
        let item = |id, name: &str, enabled| Item { id, name: name.into(), enabled };
        Self {
            title: "Untitled".into(),
            visible: true,
            exposure: 0.0,
            samples: 24,
            units: "inches".into(),
            color: [0.2, 0.5, 0.8],
            items: vec![item(1, "Shelf", true), item(2, "Door", false)],
            status: "Ready".into(),
        }
    }
}

#[derive(Debug, Clone, PartialEq)]
pub enum Command {
    SetTitle(String),
    SetVisible(bool),
    SetExposure(f32),
    SetSamples(u32),
    SetUnits(String),
    SetColor([f32; 3]),
    AddItem,
    RemoveItem(u32),
    SetItemEnabled(u32, bool),
    Reset,
}

pub struct DemoApp {
    pub model: Model,
    settings: PanelHost<SettingsPanel>,
    items: PanelHost<ItemsPanel>,
    status: PanelHost<StatusPanel>,
}

impl Default for DemoApp {
    fn default() -> Self {
        Self {
            model: Model::default(),
            settings: PanelHost::new(SettingsPanel),
            items: PanelHost::new(ItemsPanel::default()),
            status: PanelHost::new(StatusPanel),
        }
    }
}

impl UiApp for DemoApp {
    type Command = Command;

    fn ui(&mut self, frame: &mut UiFrame<'_, Command>) {
        frame.bottom("status", &mut self.status, &self.model);
        frame.left("items", 260.0, &mut self.items, &self.model);
        frame.right("settings", 320.0, &mut self.settings, &self.model);
    }

    fn update(&mut self, command: Command) {
        let model = &mut self.model;
        model.status = format!("{command:?}");
        match command {
            Command::SetTitle(value) => model.title = value,
            Command::SetVisible(value) => model.visible = value,
            Command::SetExposure(value) => model.exposure = value,
            Command::SetSamples(value) => model.samples = value,
            Command::SetUnits(value) => model.units = value,
            Command::SetColor(value) => model.color = value,
            Command::AddItem => {
                let id = model.items.iter().map(|item| item.id).max().unwrap_or(0) + 1;
                let name = format!("Item {id}");
                model.items.push(Item { id, name, enabled: true });
            }
            Command::RemoveItem(id) => model.items.retain(|item| item.id != id),
            Command::SetItemEnabled(id, enabled) => {
                if let Some(item) = model.items.iter_mut().find(|item| item.id == id) {
                    item.enabled = enabled;
                }
            }
            Command::Reset => *model = Model::default(),
        }
    }
}
