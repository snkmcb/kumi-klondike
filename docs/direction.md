# Development direction

Kumi Klondike is a playable solitaire game and a reference application for Kumihimo. Choose work that improves play, makes a UI interaction reproducible or teaches other hosts how to use Kumihimo. A documented example using the existing API is a useful outcome.

The [roadmap](roadmap.md) describes long-term goals. Use the [backlog](backlog.md) to select work and [current tasks](current.md) to see what is underway.

## Design principles

- Follow the [architecture](architecture.md). Keep rules, board interaction, HUD and platform responsibilities separate. Introduce a new boundary only when a concrete use case needs it.
- The game owns the deal. The HUD projects state and emits commands. Commit moves immediately so animation never delays a rule change.
- Make ownership explicit for pointer sequences, focus, modal input, clocks and GPU resources.
- Keep the shared Vulkan path as the reference for composition experiments. Start with the smallest independent drawing pass that can test the integration.
- Pin Kumihimo and rerun relevant regressions on each upgrade. Revisit workarounds against the new revision.

## Task lifecycle

1. Add a candidate to the backlog with a unique, stable ID, priority, purpose, acceptance criteria and any prerequisites. Never reuse an ID.
2. When work starts, move the entry to current tasks with the same ID. Keep one primary task. If a small independent task runs alongside it, record why.
3. Record scope, findings, remaining work and verification in the active entry. Give work outside that scope a separate backlog entry.
4. If work pauses, move the entry back to the backlog with the reason and remaining steps. Remove cancelled work and explain the decision in a commit or issue when useful.
5. Once the completion criteria below are met, delete the entire active entry. Keep history in Git, pull requests and issues. Preserve reusable findings in the [integration notes](integration.md).

### Completion criteria

Confirm that the implementation or investigation meets its acceptance criteria. Record the relevant checks, results and limitations, update affected documentation and decide whether Kumihimo needs feedback. Mark skipped checks as unverified. An investigation can finish with a documented conclusion and supporting evidence alone.

## Verification

Use the [development checks](development.md) that exercise the change. Distinguish automated coverage from checks requiring a GPU, physical device or desktop session.

| Area | Evidence to collect |
| --- | --- |
| Rules | Card conservation, move legality, undo, scoring and reproducible deals within a toolchain |
| Interaction | Pointer, keyboard, gamepad, modal focus, semantics and animation with the real Kumihimo runtime |
| Vulkan | Synchronization validation, resize, resource lifetime and captures for each rendering path under test |
| Performance | Fixed seed and input replay, warm-up, environment, mean, p95 and maximum timings |

Use the [RTX A5000 replay](integration.md#sustained-replay) as a reference. Repeat measurements and inspect individual frames before attributing peaks to a particular component.

## Kumihimo feedback

Record the revision, expected and observed behavior, minimal reproduction, workaround, regression coverage and relevance to other hosts. Check existing guides, examples and issues before choosing a documentation change, example, API improvement or core fix. Follow the [reporting workflow](../AGENTS.md#report-findings-to-kumihimo). The [pointer ownership finding](integration.md#pointer-ownership-across-the-board-and-hud) shows how to verify a documented integration pattern after an upstream request closes.

## Scope limits

A general game engine, 3D rendering, broad platform support, an advanced solver, online features and comprehensive coverage of solitaire variants are outside the current scope. Revisit them only for a specific UI question worth testing.
