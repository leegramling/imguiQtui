//! Scripted input and observation of named widgets, one action per frame.

use std::{
    collections::{HashMap, VecDeque},
    fmt,
};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum UiWidgetType {
    Label,
    Button,
    Checkbox,
    U32,
    F32,
    Text,
    Choice,
    Color,
}

#[derive(Debug, Clone, PartialEq)]
pub enum UiWidgetValue {
    None,
    Bool(bool),
    U32(u32),
    F32(f32),
    Text(String),
    Color([f32; 3]),
}

#[derive(Debug, Clone, PartialEq)]
pub struct UiWidgetState {
    pub widget_type: UiWidgetType,
    pub value: UiWidgetValue,
    pub enabled: bool,
    /// Left, top, width and height in points.
    pub rect: [f32; 4],
}

#[derive(Debug, Clone, PartialEq)]
pub enum UiTestAction {
    Click { target: String },
    SetBool { target: String, value: bool },
    SetU32 { target: String, value: u32 },
    SetF32 { target: String, value: f32 },
    SetText { target: String, value: String },
    SetColor { target: String, value: [f32; 3] },
    Wait,
}

impl UiTestAction {
    fn target(&self) -> Option<&str> {
        match self {
            Self::Click { target }
            | Self::SetBool { target, .. }
            | Self::SetU32 { target, .. }
            | Self::SetF32 { target, .. }
            | Self::SetText { target, .. }
            | Self::SetColor { target, .. } => Some(target),
            Self::Wait => None,
        }
    }

    /// The value to give a widget of this type, if the action fits it.
    fn value_for(&self, kind: UiWidgetType) -> Option<UiWidgetValue> {
        use UiWidgetType as T;
        match (self, kind) {
            (Self::Click { .. }, T::Button) => Some(UiWidgetValue::None),
            (Self::SetBool { value, .. }, T::Checkbox) => Some(UiWidgetValue::Bool(*value)),
            (Self::SetU32 { value, .. }, T::U32) => Some(UiWidgetValue::U32(*value)),
            (Self::SetF32 { value, .. }, T::F32) if value.is_finite() => {
                Some(UiWidgetValue::F32(*value))
            }
            (Self::SetText { value, .. }, T::Text | T::Choice) => {
                Some(UiWidgetValue::Text(value.clone()))
            }
            (Self::SetColor { value, .. }, T::Color) => Some(UiWidgetValue::Color(*value)),
            _ => None,
        }
    }
}

#[derive(Debug, Clone, PartialEq)]
pub enum UiTestError {
    DuplicateWidget(String),
    MissingWidget(String),
    Disabled(String),
    WrongAction { action: UiTestAction, actual: UiWidgetType },
    Rejected(String),
    UnconsumedAction(UiTestAction),
    AssertionFailed(String),
}

impl fmt::Display for UiTestError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::DuplicateWidget(name) => write!(f, "two widgets are named {name}"),
            Self::MissingWidget(name) => write!(f, "no widget on screen is named {name}"),
            Self::Disabled(name) => write!(f, "widget {name} is disabled"),
            Self::WrongAction { action, actual } => {
                write!(f, "{action:?} does not fit a widget of type {actual:?}")
            }
            Self::Rejected(message) | Self::AssertionFailed(message) => f.write_str(message),
            Self::UnconsumedAction(action) => {
                write!(f, "no widget on screen took the action {action:?}")
            }
        }
    }
}

impl std::error::Error for UiTestError {}

/// Holds queued actions and what the widgets of the last frame reported.
#[derive(Debug, Default)]
pub struct UiTestHarness {
    widgets: HashMap<String, UiWidgetState>,
    actions: VecDeque<UiTestAction>,
    active: Option<UiTestAction>,
    error: Option<UiTestError>,
}

impl UiTestHarness {
    pub fn push(&mut self, action: UiTestAction) {
        self.actions.push_back(action);
    }

    pub fn click(&mut self, target: impl Into<String>) {
        self.push(UiTestAction::Click { target: target.into() });
    }

    pub fn set_bool(&mut self, target: impl Into<String>, value: bool) {
        self.push(UiTestAction::SetBool { target: target.into(), value });
    }

    pub fn set_u32(&mut self, target: impl Into<String>, value: u32) {
        self.push(UiTestAction::SetU32 { target: target.into(), value });
    }

    pub fn set_f32(&mut self, target: impl Into<String>, value: f32) {
        self.push(UiTestAction::SetF32 { target: target.into(), value });
    }

    pub fn set_text(&mut self, target: impl Into<String>, value: impl Into<String>) {
        self.push(UiTestAction::SetText { target: target.into(), value: value.into() });
    }

    pub fn set_color(&mut self, target: impl Into<String>, value: [f32; 3]) {
        self.push(UiTestAction::SetColor { target: target.into(), value });
    }

    pub fn wait_frames(&mut self, count: u32) {
        for _ in 0..count {
            self.push(UiTestAction::Wait);
        }
    }

    pub fn pending_actions(&self) -> usize {
        self.actions.len()
    }

    pub(crate) fn begin_frame(&mut self) {
        self.widgets.clear();
        self.error = None;
        self.active = self.actions.pop_front();
    }

    pub(crate) fn finish_frame(&mut self) -> Result<(), UiTestError> {
        let active = self.active.take();
        if let Some(error) = self.error.take() {
            return Err(error);
        }
        match active {
            Some(action) if action != UiTestAction::Wait => {
                Err(UiTestError::UnconsumedAction(action))
            }
            _ => Ok(()),
        }
    }

    /// Fails the current frame.
    pub(crate) fn reject(&mut self, message: String) {
        self.error.get_or_insert(UiTestError::Rejected(message));
    }

    /// Registers a widget that is being drawn. Returns the value of the active
    /// action when it is for this widget and fits it.
    pub(crate) fn widget(
        &mut self,
        name: &str,
        widget_type: UiWidgetType,
        value: UiWidgetValue,
        enabled: bool,
        rect: [f32; 4],
    ) -> Option<UiWidgetValue> {
        let state = UiWidgetState { widget_type, value, enabled, rect };
        if self.widgets.insert(name.into(), state).is_some() {
            self.error
                .get_or_insert_with(|| UiTestError::DuplicateWidget(name.into()));
        }
        if self.active.as_ref().and_then(UiTestAction::target) != Some(name) {
            return None;
        }
        let action = self.active.take().unwrap();
        if !enabled {
            self.error
                .get_or_insert_with(|| UiTestError::Disabled(name.into()));
            return None;
        }
        let given = action.value_for(widget_type);
        match &given {
            Some(UiWidgetValue::None) => {}
            Some(new) => self.widgets.get_mut(name).unwrap().value = new.clone(),
            None => {
                self.error.get_or_insert(UiTestError::WrongAction {
                    action,
                    actual: widget_type,
                });
            }
        }
        given
    }

    /// A widget of the last frame.
    pub fn get(&self, name: &str) -> Result<&UiWidgetState, UiTestError> {
        self.widgets
            .get(name)
            .ok_or_else(|| UiTestError::MissingWidget(name.into()))
    }

    pub fn widget_names(&self) -> Vec<&str> {
        let mut names: Vec<&str> = self.widgets.keys().map(String::as_str).collect();
        names.sort_unstable();
        names
    }

    pub fn assert_value(&self, name: &str, expected: &UiWidgetValue) -> Result<(), UiTestError> {
        let actual = &self.get(name)?.value;
        let equal = match (actual, expected) {
            (UiWidgetValue::F32(a), UiWidgetValue::F32(b)) => (a - b).abs() <= 1e-4,
            _ => actual == expected,
        };
        if equal {
            Ok(())
        } else {
            Err(UiTestError::AssertionFailed(format!(
                "{name} is {actual:?}, expected {expected:?}"
            )))
        }
    }

    pub fn assert_bool(&self, name: &str, value: bool) -> Result<(), UiTestError> {
        self.assert_value(name, &UiWidgetValue::Bool(value))
    }

    pub fn assert_u32(&self, name: &str, value: u32) -> Result<(), UiTestError> {
        self.assert_value(name, &UiWidgetValue::U32(value))
    }

    pub fn assert_f32(&self, name: &str, value: f32) -> Result<(), UiTestError> {
        self.assert_value(name, &UiWidgetValue::F32(value))
    }

    pub fn assert_text(&self, name: &str, value: &str) -> Result<(), UiTestError> {
        self.assert_value(name, &UiWidgetValue::Text(value.into()))
    }
}
