# Working on Kumi Klondike

This project has two goals. Build a game people enjoy playing, and use real game UI work to improve [Kumihimo](https://github.com/animu-sphere/kumihimo). Treat feedback as part of implementing and reviewing UI changes. A working game can still reveal an API that is awkward to use or documentation that is easy to misread.

Write repository documentation and upstream reports in English. Follow the [architecture](docs/architecture.md) and run the relevant [development checks](docs/development.md).

## Track planned work

Follow the [development direction](docs/direction.md) and use the [roadmap](docs/roadmap.md) for long-term goals. Apply the [task lifecycle](docs/direction.md#task-lifecycle) to planned work.

- Give each candidate a stable ID in the [backlog](docs/backlog.md). Move it to [current tasks](docs/current.md) when work starts. Keep each ID in one place and never reuse it.
- Keep one primary task and explain any parallel work. Record progress, remaining steps and verification in the active entry. Return paused work to the backlog with the reason and remaining steps.
- Check the [completion criteria](docs/direction.md#completion-criteria), preserve reusable findings in the [integration notes](docs/integration.md) and remove the completed entry. Use Git, pull requests and issues for history.

## Evaluate UI work

1. Describe the intended player interaction. Try the existing Kumihimo API and check the relevant documentation and examples.
2. Watch for defects and opportunities to simplify integration. Examples include duplicated host state, surprising pointer or focus behavior, excessive layout code, unclear diagnostics and measurable frame costs.
3. Separate the reusable UI need from the game mechanic. Keep deal rules, scoring and card moves here. A gesture crossing from a game surface into a HUD is relevant to other hosts.
4. Record concrete findings in [the integration notes](docs/integration.md), including those resolved by a local workaround. Keep the game playable and add a regression test where practical. Do not block game development on an upstream fix.

## Report findings to Kumihimo

Use [animu-sphere/kumihimo issues](https://github.com/animu-sphere/kumihimo/issues) for actionable, reusable findings. Search open and closed issues first. Check the upstream support matrix for defects and the current roadmap and backlog for proposals. Link an existing issue when it covers the finding.

- **Bug report** — Identify the affected area, actual Kumihimo revision, environment, minimal reproduction, expected and observed behavior, and relevant diagnostics or test output. Distinguish a confirmed defect from a host mistake or an unverified configuration.
- **Feature request** — Use this for API, workflow, example and documentation improvements. Explain the use case, current workaround and its cost, proposed behavior, alternatives and a concrete acceptance test. Identify the responsible layer if the proposal would change an API contract.

Follow the [upstream issue forms](https://github.com/animu-sphere/kumihimo/issues/new/choose). When authorized to post, file the issue or add new evidence to the existing discussion. Otherwise, leave an English draft in the integration notes and flag it in the task summary. Never publish sensitive details. Follow [Kumihimo's security policy](https://github.com/animu-sphere/kumihimo/blob/main/SECURITY.md) for suspected vulnerabilities.

## Keep README screenshots current

When a change affects the board, card art, HUD, dialogs or other visible output, [refresh the README screenshots](docs/development.md#refresh-the-readme-screenshots) with the `screenshots` target. Inspect both PNGs and include changed captures with the implementation. Keep the filenames stable and check that the README links and alt text still match. For a new screen, consider adding a reproducible scene and linking it from the README. If capture is unavailable, keep the last verified images and mention the gap in the task summary.

## Follow up

Record the issue URL and status beside the finding. When upgrading Kumihimo, rerun the original scenario, remove obsolete workarounds and record which revision resolved the problem. In the task summary, mention any new findings, drafts or upstream links and what remains unverified.
