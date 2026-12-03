# Candidate preference marks

The runner stores each explicit **Mark** press under the active candidate's directory. Pascal Carry uses `pascal_carry/`, Linked Twist uses `linked_twist/`, and McMullen uses `mcmullen/`. Each candidate's preference score counts the completed marks in its own directory. Repeated marks of identical settings each contribute one. Opening the runner, moving a slider and running a benchmark contribute zero.

Each `mark-<UTC timestamp>-<UUID>/` contains two files.

* `preview.png` is the lossless image at the marked render resolution.
* `snapshot.json` records the stable candidate ID and operator revision, UTC capture time, view, pixel dimensions, transport state and sampled complex time. Each named rail records its continuous value, normalized coordinate, active track position, physical input, editing mode, octave and band bounds. Numbers use 17 significant decimal digits to round-trip binary64.

Linked Twist revision `linked-twist-v2` adds the `shear_reversal` rail above the three loop controls. Its zero setting reproduces `linked-twist-v1`. Both revisions contribute to the same score. When replaying the ten-rail v1 records, use zero for shear reversal. McMullen and Pascal Carry records have ten rails.

The mark uses the last painted frame when its operator, view, viewport and transport settings still match the controls. When an edit is waiting to render, it samples the new settings at the time of the press. The JSON identifies the choice as `painted` or `at_press`. A background worker reproduces that sample and commits the image and JSON together before the GUI updates the count.

Completed directories are ordinary local files that can be reviewed and committed to GitHub together later. Each runner instance uses a unique mark ID. For an isolated trial, set `QFT_SNAPSHOT_DIR` to a separate directory before starting the runner. The same candidate subdirectory is used beneath it.

New marks record their renderer run in `presentation_id`. The presentation's B-tier manifest lists the IDs of marks successfully saved during that run. Older mark records retain their original format.

Run `build.cmd mark-test` to check candidate-specific scores after reopening, repeated marks, concurrent saves, PNG pixels and slider metadata. The test uses its own temporary registry.
