# Codex CLI kickoff prompt

You are implementing DesignerUI, a C++20 Qt5 Designer XML to Dear ImGui library with a VulkanSceneGraph + vsgImGui demo. Read PLAN.md and task.md completely before making changes. Treat PLAN.md as the scope/architecture contract and task.md as the ordered execution ledger.

Inspect the repository, AGENTS.md instructions, build configuration, existing dependencies, git status and test conventions first. Preserve existing work. Use VSG native windowing and event handling with vsgImGui. Reuse existing compatible integration or verify installed upstream APIs and examples. Do not add GLFW or another windowing dependency. Document the ownership of window, surface, swapchain, input, frame lifecycle and ImGui context. If a required integration is unavailable, report the blocker rather than silently changing the stack.

Execute exactly one smallest independently testable task per invocation. Start with the first unfinished task whose dependencies are complete. Before editing, state its ID, goal, proposed files, assumptions and any genuine blocking question. Resolve nonblocking questions using documented defaults. If a task is too large, split it into smaller ordered tasks in task.md before implementing only the first. Do not do later tasks opportunistically, add speculative abstractions, reformat unrelated code, install system dependencies without permission, or commit unless asked.

For each task:
1. Add or identify the smallest test that proves the goal. Prefer a failing test first where meaningful.
2. Make the minimal implementation that passes it.
3. Run the task completion tests and applicable existing regression tests. Record exact commands, results and manual evidence. Do not claim success for unrun tests.
4. Update the task's completion answer, including the question “Was the smallest step taken to complete the goal?” Answer Yes or No with evidence; if No, explain why and what could have been deferred. Mark status PASS only when all task gates pass; otherwise mark BLOCKED or PARTIAL with precise remaining work.
5. Stop. Summarize changed files, test results, decisions, limitations and the next task ID. Do not start the next task.

Keep the core free of Qt, Vulkan, VSG and ImGui dependencies. Use value types, stable IDs, typed lambda callbacks, explicit style scopes and backend wrappers. Keep layout independent, using simple row/column geometry first; Yoga requires evidence and approval. The MVP acceptance is a real Qt5 Designer preview compared to the VSG/vsgImGui application rendering the same unmodified .ui file, not a mockup or a hardcoded UI.

Begin with T00 only. Do not implement the entire plan in one pass.
