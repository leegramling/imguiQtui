//! JSON test plans, run headless or in the real window. The format uses only
//! widget names and values, so that other UI libraries can read it too.

use std::{
    collections::VecDeque,
    fs,
    path::{Path, PathBuf},
};

use serde::{Deserialize, Serialize};

use crate::{
    session::{UiApp, UiSession, pointer_click_events},
    testing::{UiTestAction, UiTestError, UiTestHarness},
};

#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct TestPlan {
    pub name: String,
    /// Window size in points.
    #[serde(default)]
    pub window_size: Option<[u32; 2]>,
    #[serde(default)]
    pub output_dir: Option<PathBuf>,
    pub steps: Vec<TestStep>,
}

#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(tag = "event", rename_all = "snake_case")]
pub enum TestStep {
    Click { target: String },
    SetBool { target: String, value: bool },
    SetU32 { target: String, value: u32 },
    SetF32 { target: String, value: f32 },
    SetText { target: String, value: String },
    SetColor { target: String, value: [f32; 3] },
    /// Click with the pointer at the widget's place.
    PointerClick { target: String },
    /// Type into the field that has the keyboard.
    TypeText { text: String },
    WaitFrames { count: u32 },
    AssertBool { target: String, value: bool },
    AssertU32 { target: String, value: u32 },
    AssertF32 { target: String, value: f32 },
    AssertText { target: String, value: String },
    AssertExists { target: String },
    AssertMissing { target: String },
    /// Save the window as `<name>.png`; skipped without a window.
    Capture { name: String },
}

impl TestPlan {
    pub fn load(path: impl AsRef<Path>) -> Result<Self, String> {
        let path = path.as_ref();
        let text = fs::read_to_string(path).map_err(|e| format!("{}: {e}", path.display()))?;
        serde_json::from_str(&text).map_err(|e| format!("{}: {e}", path.display()))
    }

    pub fn output_dir(&self) -> PathBuf {
        self.output_dir
            .clone()
            .unwrap_or_else(|| Path::new("test-results").join(&self.name))
    }
}

#[derive(Debug, Clone, Serialize)]
pub struct TestReport {
    pub name: String,
    pub passed: bool,
    /// Counted from 1.
    pub failed_step: Option<usize>,
    pub message: Option<String>,
    pub captures: Vec<String>,
    pub skipped_captures: Vec<String>,
}

impl TestReport {
    /// Writes `result.json`.
    pub fn write(&self, folder: &Path) -> std::io::Result<()> {
        fs::create_dir_all(folder)?;
        let json = serde_json::to_string_pretty(self)?;
        fs::write(folder.join("result.json"), json)
    }
}

/// What the runner needs next.
pub enum Advance {
    /// Run one frame with these input events, then call `frame_done`.
    Frame(Vec<egui::Event>),
    /// Save the window as shown.
    Capture(String),
    Done(TestReport),
}

/// Steps through a plan without owning the frames, so that a window's event
/// loop can drive it.
pub struct PlanRunner {
    plan: TestPlan,
    next: usize,
    frames: VecDeque<Vec<egui::Event>>,
    report: TestReport,
}

impl PlanRunner {
    pub fn new(plan: TestPlan) -> Self {
        let report = TestReport {
            name: plan.name.clone(),
            passed: true,
            failed_step: None,
            message: None,
            captures: Vec::new(),
            skipped_captures: Vec::new(),
        };
        // One frame first, so that there are widgets to look at.
        let frames = VecDeque::from([Vec::new()]);
        Self { plan, next: 0, frames, report }
    }

    pub fn plan(&self) -> &TestPlan {
        &self.plan
    }

    pub fn advance(&mut self, harness: &mut UiTestHarness) -> Advance {
        loop {
            if !self.report.passed {
                return Advance::Done(self.report.clone());
            }
            if let Some(events) = self.frames.pop_front() {
                return Advance::Frame(events);
            }
            let Some(step) = self.plan.steps.get(self.next).cloned() else {
                return Advance::Done(self.report.clone());
            };
            self.next += 1;
            match self.start(step, harness) {
                Ok(Some(capture)) => return Advance::Capture(capture),
                Ok(None) => {}
                Err(error) => self.fail(error.to_string()),
            }
        }
    }

    pub fn frame_done(&mut self, result: Result<(), UiTestError>) {
        if let Err(error) = result {
            self.fail(error.to_string());
        }
    }

    pub fn captured(&mut self, name: String, result: Result<(), String>) {
        match result {
            Ok(()) => self.report.captures.push(name),
            Err(error) => self.fail(format!("capture {name}: {error}")),
        }
    }

    pub fn skip_capture(&mut self, name: String) {
        self.report.skipped_captures.push(name);
    }

    fn fail(&mut self, message: String) {
        if self.report.passed {
            self.report.passed = false;
            self.report.failed_step = Some(self.next);
            self.report.message = Some(message);
        }
    }

    fn start(
        &mut self,
        step: TestStep,
        harness: &mut UiTestHarness,
    ) -> Result<Option<String>, UiTestError> {
        use TestStep as S;
        let action = match step {
            S::Click { target } => UiTestAction::Click { target },
            S::SetBool { target, value } => UiTestAction::SetBool { target, value },
            S::SetU32 { target, value } => UiTestAction::SetU32 { target, value },
            S::SetF32 { target, value } => UiTestAction::SetF32 { target, value },
            S::SetText { target, value } => UiTestAction::SetText { target, value },
            S::SetColor { target, value } => UiTestAction::SetColor { target, value },
            S::PointerClick { target } => {
                self.frames.extend(pointer_click_events(harness, &target)?);
                self.frames.push_back(Vec::new());
                return Ok(None);
            }
            S::TypeText { text } => {
                self.frames.push_back(vec![egui::Event::Text(text)]);
                self.frames.push_back(Vec::new());
                return Ok(None);
            }
            S::WaitFrames { count } => {
                self.frames.extend((0..count).map(|_| Vec::new()));
                return Ok(None);
            }
            S::AssertBool { target, value } => {
                return harness.assert_bool(&target, value).map(|()| None);
            }
            S::AssertU32 { target, value } => {
                return harness.assert_u32(&target, value).map(|()| None);
            }
            S::AssertF32 { target, value } => {
                return harness.assert_f32(&target, value).map(|()| None);
            }
            S::AssertText { target, value } => {
                return harness.assert_text(&target, &value).map(|()| None);
            }
            S::AssertExists { target } => return harness.get(&target).map(|_| None),
            S::AssertMissing { target } => {
                return match harness.get(&target) {
                    Ok(_) => Err(UiTestError::AssertionFailed(format!("{target} is shown"))),
                    Err(_) => Ok(None),
                };
            }
            S::Capture { name } => return Ok(Some(name)),
        };
        harness.push(action);
        // The frame of the action, then one that shows what it did.
        self.frames.extend([Vec::new(), Vec::new()]);
        Ok(None)
    }
}

/// Runs a whole plan without a window.
pub fn run_headless<A: UiApp>(session: &mut UiSession<A>, plan: TestPlan) -> TestReport {
    if let Some([width, height]) = plan.window_size {
        session.size = [width as f32, height as f32];
    }
    let mut runner = PlanRunner::new(plan);
    loop {
        match runner.advance(&mut session.harness) {
            Advance::Frame(events) => {
                let input = session.headless_input(events);
                let (mut output, result) = session.frame(input);
                output.egui.textures_delta.clear();
                runner.frame_done(result);
            }
            Advance::Capture(name) => runner.skip_capture(name),
            Advance::Done(report) => return report,
        }
    }
}
