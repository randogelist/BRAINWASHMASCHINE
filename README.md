# BRAINWASHMASCHINE

The native C migration starts with the frozen QFT kick. The default executable evaluates one seed and prints the radial drift and its derivative with respect to a common output phase. Audio, visuals and slider input are off. The build links only the evaluator and its command-line entry point.

| Directory | Owns | Build status |
|---|---|---|
| `logic/` | Projective kick, radial drift, analytic phase derivative, input validation and numerical tests | Active |
| `sliders/` | Control ranges, labels and mappings from one slider position to parameter values | Off |
| `visual/` | Mapping the computed drift and derivative to colours | Off |
| `audio/` | Windowing samples and calculating their spectrum | Off |

## Logic boundary

A call to `qft_critical_evaluate` takes the complex seed as two doubles, the number of kicks, the common phase in radians, and the linear and quadratic kick gains. It returns the signed drift, its phase derivative at fixed seed, and a validity flag. A pole can be represented in the reciprocal chart. A vanishing homogeneous pair has no projective direction and yields an invalid result.

The same six inputs give the same response regardless of any device, clock, palette or control state. A future slider or audio mapping can supply parameter values at this boundary. A future visual can consume the returned numbers. The gain that changes the kick belongs to logic. The gain that scales the brightness of its derivative belongs to visual. [Mathematical derivation](logic/QFT_CRITICAL_DUAL_RESPONSE.md)

## Run on Windows

Use the native MinGW-w64 C compiler. `build.cmd` looks for the installed UCRT64 compiler on C: and then for `gcc.exe` on PATH. Set `FRAKTAL_CC` to select another native GCC installation.

```bat
run.cmd
run.cmd -1.3 0.77 3 0.31 1 1
build.cmd test
```

The two run commands evaluate the same example. Output is one JSON object. The first six fields record the inputs. A defined response exits with 0, an undefined response with 1, and invalid arguments with 2. The test compares the evaluator with an independent normalized homogeneous orbit and checks the derivative by finite differences.

## Migration baseline

The full pre-migration catalogue is preserved on the local branch `archive/catalogue-before-native-c` at commit `bae1155`. This branch starts with an empty-tree commit followed by the four-directory layout.
