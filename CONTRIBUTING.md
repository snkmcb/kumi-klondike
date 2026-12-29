# Contributing to Kumi Klondike

Contributions can improve the game, document a Kumihimo integration problem, or make a bug easier to reproduce. Please follow the [Code of Conduct](CODE_OF_CONDUCT.md).

## Choose a change

Search [existing issues](https://github.com/snkmcb/kumi-klondike/issues) before opening a report. For a larger change, describe the player experience and how to verify it. Review the [roadmap](docs/roadmap.md), check [current tasks](docs/current.md) for overlap and follow the [task lifecycle](docs/direction.md#task-lifecycle) when picking up a [backlog entry](docs/backlog.md). Small fixes and documentation corrections can go straight to a pull request.

Use [Security](SECURITY.md) for suspected vulnerabilities. Keep sensitive details out of public discussions.

## Work locally

1. Fork the repository if needed, clone your copy and create a branch from `main`.
2. Follow the [build instructions](README.md#build-on-windows). For changes confined to the rules, use the [standalone build](docs/development.md#run-the-rules-in-isolation).
3. Keep the change focused. Put game rules in `src/game/`, layout and pointer behavior in `src/presentation/`, and HUD markup and styles in `ui/`. See [Architecture](docs/architecture.md) and [HUD authoring](docs/hud.md).
4. Add a regression test for changed behavior where possible. Run the relevant [checks](docs/development.md), including `format-check` for C++ changes. Write documentation in English.

## Open a pull request

Explain what changed, how to reproduce the original behavior and what you tested. For a visual change, include a screenshot and the window size or display scale. Mention any checks you could not run.

## Give feedback to Kumihimo

Part of this game's purpose is to improve Kumihimo through practical UI work. If an interaction fails or requires surprising amounts of host code, record the smallest example, actual dependency revision and any workaround in the [integration notes](docs/integration.md). Follow the [upstream reporting workflow](AGENTS.md#report-findings-to-kumihimo) for reusable bugs, API suggestions and documentation improvements. Link the upstream issue or draft in your pull request.

## License

By submitting a contribution, you agree to license it under the [Apache License, Version 2.0](LICENSE). Identify the source and license of any third-party material you add.
