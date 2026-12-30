//! The panel trait and what keeps a panel's tree between frames.

use egui::{Pos2, UiBuilder, Vec2};

use crate::{
    control::Toggle,
    layout::UiLayoutTree,
    testing::UiTestHarness,
    theme::UiTheme,
    widgets::UiWidgets,
};

/// A panel of an application, ideally one per file.
pub trait UiPanel {
    type Model: 'static;
    type Command: 'static;

    /// Declares the rows and controls. Called again only when the structure
    /// changes.
    fn build(&mut self, layout: &mut UiLayoutTree<Self::Model, Self::Command>);

    /// Whether the rows differ from those built, for instance after another
    /// item was selected. Take what `build` needs from the model here.
    fn needs_rebuild(&mut self, _model: &Self::Model) -> bool {
        false
    }

    fn layout_calc(
        &mut self,
        layout: &mut UiLayoutTree<Self::Model, Self::Command>,
        width: f32,
        height: f32,
    ) {
        layout.calculate(width, height);
    }

    fn render(
        &mut self,
        context: &mut UiRenderContext<'_, Self::Model, Self::Command>,
        model: &Self::Model,
    ) {
        context.render_controls(model);
    }
}

/// Draws the controls of one panel at their rectangles.
pub struct UiRenderContext<'a, M, C> {
    ui: &'a mut egui::Ui,
    theme: UiTheme,
    layout: &'a UiLayoutTree<M, C>,
    origin: Pos2,
    commands: &'a mut Vec<C>,
    harness: &'a mut UiTestHarness,
    toggles: Vec<Toggle>,
}

impl<M: 'static, C: 'static> UiRenderContext<'_, M, C> {
    pub fn render_controls(&mut self, model: &M) {
        // In name order, so that nothing depends on the order of a hash map.
        // Rows are drawn from the top, left to right, which is also the order
        // in which the Tab key moves.
        let mut names: Vec<&String> = self
            .layout
            .nodes
            .iter()
            .filter(|(_, node)| node.control.is_some())
            .map(|(name, _)| name)
            .collect();
        names.sort_by(|a, b| {
            let (a_rect, b_rect) = (self.layout.rect(a), self.layout.rect(b));
            (a_rect.y.total_cmp(&b_rect.y))
                .then(a_rect.x.total_cmp(&b_rect.x))
                .then(a.cmp(b))
        });
        for name in names {
            let control = self.layout.nodes[name].control.as_ref().unwrap();
            let toggle = self.cell(name, |widgets| control.draw(name, widgets, model));
            self.toggles.extend(toggle);
        }
    }

    /// Runs wrapper widgets in the rectangle of one node.
    pub fn cell<R>(&mut self, name: &str, contents: impl FnOnce(&mut UiWidgets<'_, C>) -> R) -> R {
        let local = self.layout.rect(name);
        let rect = egui::Rect::from_min_size(
            self.origin + Vec2::new(local.x, local.y),
            Vec2::new(local.width, local.height),
        );
        let builder = UiBuilder::new()
            .id_salt(name)
            .max_rect(rect)
            .layout(egui::Layout::left_to_right(egui::Align::Center));
        let mut ui = self.ui.new_child(builder);
        let mut widgets =
            UiWidgets::new(&mut ui, self.theme, self.commands, self.harness).filling_cell();
        contents(&mut widgets)
    }
}

/// Keeps a panel together with its retained tree.
pub struct PanelHost<P: UiPanel> {
    pub panel: P,
    layout: UiLayoutTree<P::Model, P::Command>,
}

impl<P> PanelHost<P>
where
    P: UiPanel,
    P::Model: 'static,
    P::Command: 'static,
{
    pub fn new(panel: P) -> Self {
        Self { panel, layout: UiLayoutTree::default() }
    }

    pub(crate) fn show(
        &mut self,
        ui: &mut egui::Ui,
        theme: UiTheme,
        model: &P::Model,
        commands: &mut Vec<P::Command>,
        harness: &mut UiTestHarness,
    ) {
        if self.panel.needs_rebuild(model) || self.layout.stale {
            self.layout.clear();
            self.panel.build(&mut self.layout);
        }
        let size = Vec2::new(ui.available_width(), self.layout.natural_height());
        let (area, _) = ui.allocate_exact_size(size, egui::Sense::hover());
        self.panel
            .layout_calc(&mut self.layout, area.width(), area.height());
        let mut context = UiRenderContext {
            ui,
            theme,
            layout: &self.layout,
            origin: area.left_top(),
            commands,
            harness,
            toggles: Vec::new(),
        };
        self.panel.render(&mut context, model);
        let toggles = context.toggles;
        for toggle in toggles {
            match toggle {
                Toggle::Section(name, open) => {
                    self.layout.open.insert(name, open);
                }
                Toggle::Tab(name, id) => {
                    self.layout.tabs.insert(name, id);
                }
            }
            self.layout.stale = true;
            ui.ctx().request_repaint();
        }
    }
}
