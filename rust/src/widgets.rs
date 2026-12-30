//! Wrappers around egui widgets. This is the only file that draws them, so
//! every control reports itself to tests and takes scripted input.

use std::ops::RangeInclusive;

use egui::{Response, Vec2};

use crate::{
    testing::{UiTestHarness, UiWidgetType, UiWidgetValue},
    theme::UiTheme,
    window::WindowState,
};

/// Only an edit by the user may change a value; drawing it must not.
fn keep_unedited<T>(value: &mut T, previous: T, response: &Response) {
    if !response.changed() {
        *value = previous;
    }
}

/// Widget facade handed to panels. The egui `Ui` is private, so that panels
/// cannot get around the wrappers.
pub struct UiWidgets<'a, C> {
    ui: &'a mut egui::Ui,
    theme: UiTheme,
    commands: &'a mut Vec<C>,
    harness: &'a mut UiTestHarness,
    enabled: bool,
    /// Editors stretch over their cell.
    fill: bool,
}

impl<'a, C> UiWidgets<'a, C> {
    pub(crate) fn new(
        ui: &'a mut egui::Ui,
        theme: UiTheme,
        commands: &'a mut Vec<C>,
        harness: &'a mut UiTestHarness,
    ) -> Self {
        Self { ui, theme, commands, harness, enabled: true, fill: false }
    }

    pub(crate) fn filling_cell(mut self) -> Self {
        self.fill = true;
        self
    }

    pub fn emit(&mut self, command: C) {
        self.commands.push(command);
    }

    /// Whether the following widgets can be used.
    pub fn set_enabled(&mut self, enabled: bool) {
        self.enabled = enabled;
    }

    /// Draws a widget under a stable egui id and returns its response.
    fn add(&mut self, name: &str, draw: impl FnOnce(&mut egui::Ui) -> Response) -> Response {
        let (enabled, fill) = (self.enabled, self.fill);
        self.ui
            .push_id(name, |ui| {
                if !enabled {
                    ui.disable();
                }
                if fill {
                    ui.spacing_mut().interact_size = ui.max_rect().size();
                    ui.spacing_mut().button_padding = Vec2::new(6.0, 1.0);
                }
                draw(ui)
            })
            .inner
    }

    /// Reports a widget to the test and returns the value the test gives it.
    fn report(
        &mut self,
        name: &str,
        kind: UiWidgetType,
        value: UiWidgetValue,
        response: &Response,
    ) -> Option<UiWidgetValue> {
        let rect = response.rect;
        self.harness.widget(
            name,
            kind,
            value,
            self.enabled,
            [rect.left(), rect.top(), rect.width(), rect.height()],
        )
    }

    fn text_line(&mut self, name: &str, text: &str, style: impl FnOnce(egui::RichText) -> egui::RichText) {
        let rich = style(egui::RichText::new(text));
        let response = self.add(name, |ui| ui.add(egui::Label::new(rich).truncate()));
        let value = UiWidgetValue::Text(text.into());
        self.report(name, UiWidgetType::Label, value, &response);
    }

    pub fn label(&mut self, name: &str, text: &str) {
        self.text_line(name, text, |t| t);
    }

    pub fn muted(&mut self, name: &str, text: &str) {
        let color = self.theme.text_muted;
        self.text_line(name, text, |t| t.color(color));
    }

    pub fn heading(&mut self, name: &str, text: &str) {
        self.text_line(name, text, |t| t.strong());
    }

    pub fn separator(&mut self) {
        let width = self.ui.available_width();
        self.ui
            .add_sized(Vec2::new(width, 6.0), egui::Separator::default().horizontal());
    }

    /// Returns whether it was clicked.
    pub fn button(&mut self, name: &str, label: &str) -> bool {
        let fill = self.fill;
        let response = self.add(name, |ui| {
            let button = egui::Button::new(label);
            if fill {
                ui.add_sized(ui.max_rect().size(), button)
            } else {
                ui.add(button)
            }
        });
        let scripted = self.report(name, UiWidgetType::Button, UiWidgetValue::None, &response);
        scripted.is_some() || response.clicked()
    }

    /// Returns whether the value changed, as do the editors below.
    pub fn checkbox(&mut self, name: &str, value: &mut bool, label: &str) -> bool {
        let previous = *value;
        let response = self.add(name, |ui| ui.checkbox(value, label));
        let seen = UiWidgetValue::Bool(previous);
        if let Some(UiWidgetValue::Bool(new)) =
            self.report(name, UiWidgetType::Checkbox, seen, &response)
        {
            *value = new;
        }
        *value != previous
    }

    pub fn slider_f32(&mut self, name: &str, value: &mut f32, range: RangeInclusive<f32>) -> bool {
        let previous = *value;
        let slider = egui::Slider::new(value, range.clone());
        let response = self.add_slider(name, slider);
        keep_unedited(value, previous, &response);
        self.script_f32(name, value, previous, &range, &response);
        *value != previous
    }

    pub fn slider_u32(&mut self, name: &str, value: &mut u32, range: RangeInclusive<u32>) -> bool {
        let previous = *value;
        let slider = egui::Slider::new(value, range.clone());
        let response = self.add_slider(name, slider);
        keep_unedited(value, previous, &response);
        self.script_u32(name, value, previous, &range, &response);
        *value != previous
    }

    /// Track and value box together fill the cell.
    fn add_slider(&mut self, name: &str, slider: egui::Slider<'_>) -> Response {
        const VALUE_WIDTH: f32 = 46.0;
        let fill = self.fill;
        self.add(name, |ui| {
            if fill {
                let width = ui.max_rect().width();
                ui.spacing_mut().interact_size = Vec2::new(VALUE_WIDTH, 18.0);
                ui.spacing_mut().item_spacing.x = 6.0;
                ui.spacing_mut().slider_width = (width - VALUE_WIDTH - 6.0).max(20.0);
            }
            // Showing a value outside the range must not change it.
            ui.add(slider.clamping(egui::SliderClamping::Edits))
        })
    }

    pub fn drag_f32(
        &mut self,
        name: &str,
        value: &mut f32,
        range: RangeInclusive<f32>,
        speed: f32,
    ) -> bool {
        let previous = *value;
        let drag = egui::DragValue::new(value)
            .range(range.clone())
            .clamp_existing_to_range(false)
            .speed(speed);
        let response = self.add(name, |ui| ui.add(drag));
        keep_unedited(value, previous, &response);
        self.script_f32(name, value, previous, &range, &response);
        *value != previous
    }

    pub fn drag_u32(&mut self, name: &str, value: &mut u32, range: RangeInclusive<u32>) -> bool {
        let previous = *value;
        let drag = egui::DragValue::new(value)
            .range(range.clone())
            .clamp_existing_to_range(false);
        let response = self.add(name, |ui| ui.add(drag));
        keep_unedited(value, previous, &response);
        self.script_u32(name, value, previous, &range, &response);
        *value != previous
    }

    fn script_f32(
        &mut self,
        name: &str,
        value: &mut f32,
        previous: f32,
        range: &RangeInclusive<f32>,
        response: &Response,
    ) {
        let seen = UiWidgetValue::F32(previous);
        if let Some(UiWidgetValue::F32(new)) = self.report(name, UiWidgetType::F32, seen, response)
        {
            *value = new.clamp(*range.start(), *range.end());
        }
    }

    fn script_u32(
        &mut self,
        name: &str,
        value: &mut u32,
        previous: u32,
        range: &RangeInclusive<u32>,
        response: &Response,
    ) {
        let seen = UiWidgetValue::U32(previous);
        if let Some(UiWidgetValue::U32(new)) = self.report(name, UiWidgetType::U32, seen, response)
        {
            *value = new.clamp(*range.start(), *range.end());
        }
    }

    pub fn text_field(&mut self, name: &str, value: &mut String) -> bool {
        let previous = value.clone();
        let width = if self.fill {
            f32::INFINITY
        } else {
            self.ui.spacing().text_edit_width
        };
        let response = self.add(name, |ui| {
            ui.add(egui::TextEdit::singleline(value).desired_width(width))
        });
        let seen = UiWidgetValue::Text(previous.clone());
        if let Some(UiWidgetValue::Text(new)) =
            self.report(name, UiWidgetType::Text, seen, &response)
        {
            *value = new;
        }
        *value != previous
    }

    pub fn combo(&mut self, name: &str, value: &mut String, options: &[String]) -> bool {
        let previous = value.clone();
        let fill = self.fill;
        let response = self.add(name, |ui| {
            let mut combo = egui::ComboBox::from_id_salt("combo").selected_text(value.clone());
            if fill {
                combo = combo.width(ui.max_rect().width());
            }
            combo
                .show_ui(ui, |ui| {
                    for option in options {
                        ui.selectable_value(value, option.clone(), option);
                    }
                })
                .response
        });
        let seen = UiWidgetValue::Text(previous.clone());
        if let Some(UiWidgetValue::Text(new)) =
            self.report(name, UiWidgetType::Choice, seen, &response)
        {
            if options.contains(&new) {
                *value = new;
            } else {
                self.harness
                    .reject(format!("unknown option {new:?} for {name}"));
            }
        }
        *value != previous
    }

    pub fn color(&mut self, name: &str, value: &mut [f32; 3]) -> bool {
        let previous = *value;
        let response = self.add(name, |ui| ui.color_edit_button_rgb(value));
        // The button converts to HSV and back, which moves the value a little.
        keep_unedited(value, previous, &response);
        let seen = UiWidgetValue::Color(previous);
        if let Some(UiWidgetValue::Color(new)) =
            self.report(name, UiWidgetType::Color, seen, &response)
        {
            *value = new;
        }
        *value != previous
    }

    pub fn progress(&mut self, name: &str, fraction: f32, text: &str) {
        let response = self.add(name, |ui| {
            let height = ui.max_rect().height();
            ui.add(
                egui::ProgressBar::new(fraction)
                    .desired_height(height)
                    .text(text),
            )
        });
        let value = UiWidgetValue::Text(text.into());
        self.report(name, UiWidgetType::Label, value, &response);
    }

    /// One of several views to choose from. Returns whether it was clicked.
    pub fn tab(&mut self, name: &str, label: &str, selected: bool) -> bool {
        let response = self.add(name, |ui| {
            ui.add_sized(ui.max_rect().size(), egui::Button::selectable(selected, label))
        });
        let scripted = self.report(name, UiWidgetType::Button, UiWidgetValue::None, &response);
        scripted.is_some() || response.clicked()
    }

    /// Header of a collapsible section. Returns whether it was clicked.
    pub fn section_header(&mut self, name: &str, title: &str, open: bool) -> bool {
        let label = format!("{} {title}", if open { "⏷" } else { "⏵" });
        let response = self.add(name, |ui| {
            let button = egui::Button::new(egui::RichText::new(label).strong())
                .frame(false)
                .truncate();
            let size = ui.max_rect().size();
            ui.painter().hline(
                ui.max_rect().x_range(),
                ui.max_rect().top(),
                ui.visuals().widgets.noninteractive.bg_stroke,
            );
            let left = egui::Layout::left_to_right(egui::Align::Center);
            ui.allocate_ui_with_layout(size, left, |ui| ui.add(button.min_size(size).right_text("")))
                .inner
        });
        let scripted = self.report(name, UiWidgetType::Button, UiWidgetValue::None, &response);
        scripted.is_some() || response.clicked()
    }

    /// The title of a floating window with its buttons, `<name>.minimize` and
    /// `<name>.close`.
    pub(crate) fn window_header(&mut self, name: &str, title: &str, state: &mut WindowState) {
        let Self { ui, theme, commands, harness, .. } = self;
        ui.horizontal(|ui| {
            ui.strong(title);
            ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                let mut widgets = UiWidgets::new(ui, *theme, commands, harness);
                if widgets.button(&format!("{name}.close"), "×") {
                    state.open = false;
                }
                let icon = if state.collapsed { "+" } else { "−" };
                if widgets.button(&format!("{name}.minimize"), icon) {
                    state.collapsed = !state.collapsed;
                }
            });
        });
        ui.separator();
    }

    /// Widgets beside each other, inside a custom control.
    pub fn row(&mut self, contents: impl FnOnce(&mut UiWidgets<'_, C>)) {
        let Self { ui, theme, commands, harness, enabled, .. } = self;
        ui.horizontal(|ui| {
            let mut widgets = UiWidgets::new(ui, *theme, commands, harness);
            widgets.enabled = *enabled;
            contents(&mut widgets);
        });
    }
}
