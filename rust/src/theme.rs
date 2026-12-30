use egui::Color32;

/// Colors shared by every panel.
#[derive(Debug, Clone, Copy)]
pub struct UiTheme {
    pub window_background: Color32,
    pub panel_background: Color32,
    pub surface: Color32,
    pub surface_hovered: Color32,
    pub surface_active: Color32,
    pub text: Color32,
    pub text_muted: Color32,
    pub accent: Color32,
    pub border: Color32,
}

impl Default for UiTheme {
    fn default() -> Self {
        Self {
            window_background: Color32::from_rgb(23, 26, 29),
            panel_background: Color32::from_rgb(23, 26, 29),
            surface: Color32::from_rgb(30, 35, 40),
            surface_hovered: Color32::from_rgb(37, 45, 48),
            surface_active: Color32::from_rgb(31, 75, 73),
            text: Color32::from_rgb(225, 231, 235),
            text_muted: Color32::from_rgb(157, 169, 176),
            accent: Color32::from_rgb(74, 211, 196),
            border: Color32::from_rgb(53, 63, 71),
        }
    }
}

impl UiTheme {
    pub(crate) fn apply(&self, context: &egui::Context) {
        context.set_theme(egui::Theme::Dark);
        let mut visuals = egui::Visuals::dark();
        visuals.override_text_color = Some(self.text);
        visuals.panel_fill = self.panel_background;
        visuals.window_fill = self.window_background;
        visuals.extreme_bg_color = self.surface;
        for (widget, fill, stroke) in [
            (&mut visuals.widgets.inactive, self.surface, self.border),
            (&mut visuals.widgets.hovered, self.surface_hovered, self.border),
            (&mut visuals.widgets.active, self.surface_active, self.accent),
        ] {
            widget.bg_fill = fill;
            widget.weak_bg_fill = fill;
            widget.fg_stroke.color = self.text;
            widget.bg_stroke = egui::Stroke::new(1.0, stroke);
            widget.corner_radius = egui::CornerRadius::same(3);
            widget.expansion = 0.0;
        }
        visuals.selection.bg_fill = self.surface_active;
        visuals.selection.stroke.color = self.accent;
        context.set_visuals(visuals);
    }
}
