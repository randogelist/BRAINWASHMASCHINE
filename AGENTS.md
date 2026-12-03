# Native C migration

Use native C for new implementations, tests and tools. Use the C standard library and Windows system APIs where needed. Keep Python and third-party package dependencies out of this migration.

Keep the evaluator in `logic/` independent of device, rendering and control state. The current build enables only `logic/`. Keep slider input, visual rendering and audio off until the user asks to enable them.
