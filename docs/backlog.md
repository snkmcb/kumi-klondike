# Backlog

Move an entry to [current tasks](current.md) when work begins. Follow the [task lifecycle](direction.md#task-lifecycle) and leave gaps in the ID sequence intact.

## P1

### KL-004 — Physical input and display scaling

Paused after the [simulated DPI round trip](integration.md#display-scaling). Both monitors reported 96 DPI and all four XInput slots returned 1167. The [USB DualSense](integration.md#usb-dualsense-experiment) did not expose an XInput slot.

Resume either check independently in normal play. Record the hardware, results and any untested cases.

- With a physical XInput controller, verify navigation, repeat, disconnection, reconnection and focus recovery.
- Move the window between displays with different scaling and back. Check hint and board focus retention, click Pause on the second display, then check Resume focus and activation on return.

## P3

### KL-013 — Evaluate Draw 3

Start only when the variant would answer a specific game UI question. Document the decision and rationale. If adopted, add regression tests for rules, controls and the HUD.
