# Rust UI library

- Every new `UiPanel` goes in its own `.rs` file.
- Panels do not call egui. Add a wrapper in `src/widgets.rs` for a missing
  widget: it reports to the harness and takes the scripted value.
- A change to behavior comes with a test. Run `cargo test` and
  `cargo clippy --all-targets`.
- A change to plan steps or their rules updates `docs/test-plans.md`, which the
  C++ libraries will follow.
