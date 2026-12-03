# Candidate preference marks

For seeded reviews, a mark's `seed` is a string of 16 hexadecimal digits. Together with `operator_revision`, the physical controls and the sampled loop offsets, it identifies the displayed realization. The gallery keeps published copies outside the live score directories. [Six marked realizations and their B-Tier records](../publications/seeded-admission-05/README.md)

The runner stores each explicit **Mark** press under the active candidate's directory, named for its `candidate` field. For example, Forced Logistic uses `forced_logistic/`. Each candidate's preference score counts the completed marks in its own directory. Repeated marks of identical settings each contribute one. Opening the runner, moving a slider and running a benchmark contribute zero.

Each `mark-<UTC timestamp>-<UUID>/` contains two files.

* `preview.png` is the lossless image at the marked render resolution.
* `snapshot.json` records the stable candidate ID and operator revision, UTC capture time, view, pixel dimensions, transport state and sampled complex time. Each named rail records its continuous value, normalized coordinate, active track position, physical input, editing mode, octave and band bounds. Numbers use 17 significant decimal digits to round-trip binary64.

Candidates use ten rails by default. Linked Twist revision `linked-twist-v2` adds the `shear_reversal` rail above the three loop controls. Its zero setting reproduces `linked-twist-v1`. Both revisions contribute to the same score. When replaying the ten-rail v1 records, use zero for shear reversal.

The mark uses the last painted frame when its operator, view, viewport and transport settings still match the controls. When an edit is waiting to render, it samples the new settings at the time of the press. The JSON identifies the choice as `painted` or `at_press`. A background worker reproduces that sample and commits the image and JSON together before the GUI updates the count.

GGH Torus stores marks in `ggh_torus/` under revision `ggh-torus-v1`. Its three views show critical density, signed helicity and enstrophy on the same torus section.

QQRH Wedge stores marks in `qqrh_wedge/` under revision `qqrh-wedge-v1`. Its escape, wedge-visit and factor-root views share the same two slope anchors.

GGH Torus, QQRH Wedge and Talbot Diffraction open with their time loops running. To reproduce a marked image, use the saved view, slider values and complex offsets under `loop` for that frame.

Completed directories are ordinary local files that can be reviewed and committed to GitHub together later. Each runner instance uses a unique mark ID. For an isolated trial, set `QFT_SNAPSHOT_DIR` to a separate directory before starting the runner. The same candidate subdirectory is used beneath it.

Each visited item in a review batch has a separate presentation ID. Its JSON and B-Tier text share the batch ID, one-based position, planned size and close reason. The reason is `next`, `finish` or `closed`. The marks stay under the candidate that was visible when they were requested.

New marks record their renderer run in `presentation_id`. The presentation's B-tier manifest lists the IDs of marks successfully saved during that run. Older mark records retain their original format.

Run `build.cmd mark-test` to check candidate-specific scores after reopening, repeated marks, concurrent saves, PNG pixels and slider metadata. The test uses its own temporary registry.
