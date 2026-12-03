FRAKTALFAKTUR -- OUTPUT QUALITY MENU

On the candidate selection screen, click "Output quality [Q]" or press Q.
Use the arrow buttons, or the up/down and left/right arrow keys, to select:

  HQ width: Auto (at least 1920), 1280, 1920, 2560, or 3840 pixels.
  HQ sample grid: 1x1, 2x2, or 3x3 per output pixel for pixel-based maps.

The menu displays the expected dimensions using the selected candidate's
current canvas aspect ratio. Window resizing or changing the candidate before
export may change the height. Reset defaults restores Auto and 2x2. Close with
Done, Enter, Escape or Q. Settings apply immediately and are session-only.

Open the chosen renderer, then press Shift+S to render and save an HQ bitmap
with these settings. S still saves the current full-resolution canvas bitmap.
Each HQ export captures its settings and state when submitted, and the BMP
sidecar records the actual size and sample factor. Escape cancels an export
from the renderer view.

HQ output is bounded to 8192 pixels in either dimension and 32 Mi pixels;
the runner reports a limit error rather than silently changing proportions.
Larger sizes and sample grids require more memory and rendering time. Sample-
history and BKQR modes have mode-specific sample semantics; the catalogue's
RH and extra candidate pixel models use the shown per-pixel sample grid.

Native Windows GUI, GPU operation and HQ export have not been tested in the
preparation environment. run.cmd performs the native build and self-tests.
