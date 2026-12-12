# OZI / UPSF controlled damping on a 1080 × 1080 grid

The [derivation](OZI_UPSF_1080_CONTROLLED_DAMPING.txt) develops an integer clock with independent controls for motion, damping and local interactions. The [reference engine](ozi1080_damped.mjs) implements two exact finite-field reductions of the four-plane evolution. This standalone ECMAScript module has no dependencies and leaves the native C and HIP builds unchanged.

| Constructor | Prime | Depth increment | Exact scalar display |
| --- | ---: | ---: | --- |
| `Ozi1080Damped` | 704161 | 1 | Two RGB565 exposures at the same tick |
| `Ozi1080Damped16` | 47521 | 800 | One RGB565 word |

The complex model accounts for lost energy through a defect operator. The finite-field models store reversible arithmetic residues. The display gives the sum of the planes. A separate checkpoint records the seed and control history for replay.

## Example

In an ES module in this directory, schedule a one-tick swap while motion is paused. The held damping rate continues through that tick.

```js
import { Ozi1080Damped16, readRGB565 } from "./ozi1080_damped.mjs";

const world = new Ozi1080Damped16();
world.rate(1, 800).seek(500);
world.speed(501, 0).pulse(501, 0, 0, 540).tick();
world.rate(502, 0).speed(502, 1).seek(540);
const origin = readRGB565(world.frame()[0]);
```

## Reproduce the arithmetic checks

From this directory, run the following command with Node.js. The full-grid checks can take a few minutes.

```powershell
node --input-type=module -e "import { verifyProfiles, selfTest, protectedModeDemo, protectedModeDemo16 } from './ozi1080_damped.mjs'; console.log(verifyProfiles(), selfTest(), protectedModeDemo(), protectedModeDemo16())"
```

The two demonstrations each hold one prescribed alternating pattern for one million ticks and check recovery of all 1,166,400 sites. Section 4 of the derivation explains why only one independent nonconstant pattern can be protected by a fixed program in this gate family. The derivation is a discussion draft.
