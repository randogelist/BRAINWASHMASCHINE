# Dyadic exploration and linear fine control

Each scalar parameter has a physical domain, a unit and a neutral value. Its normalized address lies in `[0,1)`. The blue switch selects the dyadic overview. The red switch expands the selected octave into a full-width linear control. Switching preserves the physical value and its normalized address.

## A logarithmic coordinate with finite endpoints

Choose a positive reference scale $s$ in the parameter's units. For a nonzero magnitude $r=\lvert x\rvert/s$, write $r=2^k m$, with integer $k$ and $1\le m<2$. The real number $k+\log_2 m$ runs from negative infinity to positive infinity as the magnitude runs from zero to infinity. To fit those octaves on a finite rail, give octave boundaries the addresses

$$
A_k=\begin{cases}
2^{k-1} & k\le 0,\\
1-2^{-k-1} & k>0.
\end{cases}
$$

Within each octave, the overview interpolates in log magnitude.

$$
P(0)=0,\qquad P(r)=A_k+(A_{k+1}-A_k)\log_2 m.
$$

| Magnitude $r$ | 0 | 1/4 | 1/2 | 1 | 2 | 4 | $+\infty$ |
|---|---:|---:|---:|---:|---:|---:|---:|
| Overview $P(r)$ | 0 | 1/8 | 1/4 | 1/2 | 3/4 | 7/8 | approaches 1 |

The octave intervals join at their endpoints and each has positive slope in log space. Their union, together with the zero position, covers `[0,1)`. Given $u>0$, locate the octave with $A_k\le u<A_{k+1}$, take $f=(u-A_k)/(A_{k+1}-A_k)$, and recover $r=2^k 2^f$. The increasing and decreasing tails each contain infinitely many octaves.

The parameter's domain determines the chart.

| Domain | Coordinate | Boundary behaviour |
|---|---|---|
| Positive ray, including zero | $u=P(x/s)$ | Zero at 0. Increasing positive magnitude approaches 1. |
| Negative ray, including zero | $u=P(-x/s)$ | Zero at 0. Moving right increases negative magnitude toward minus infinity. |
| Both signs | $u=(1+\operatorname{sgn}(x)P(\lvert x\rvert/s))/2$ | Minus infinity approaches 0, zero is exactly 1/2, plus infinity approaches 1. |

Finite values on the signed axis occupy the open interval `(0,1)`. Infinity labels are direction marks. A single ordered half-open rail cannot give both infinities distinct, selectable endpoints while also retaining that continuous ordering. For multiple parameters the coordinates apply independently; the input space has one rail per parameter.

## Gesture and precision

1. In **Dyadic** mode, move on the overview. One octave spans a factor of two in magnitude. Zero is a dedicated selection with no intrinsic octave.
2. Press **Linear** to freeze the current band. At $x=3/8$ with $s=1$, the band is $[1/4,1/2]$. Its logarithmic local position is $\log_2(3/2)$. The same value is exactly halfway along the linear rail.
3. Drag within that band. If its allowed magnitude endpoints are $a,b$, a local fraction $t$ selects $a+(b-a)t$. On a negative ray, apply the minus sign after interpolation. At $t=3/4$ in the example, the result is $7/16$. Press **Dyadic** to return to the overview with that value selected.

The inspector keeps a continuous cursor in native units and its selected band. For a finite physical domain with projected endpoints $a,b$, the normalized address is $(u-a)/(b-a)$, capped at the greatest binary64 value below one. This represents both allowed physical endpoints. The thumb shows the position in the active range. A switch at physical zero selects the band from zero to one on a nonnegative control or from minus one to one on a signed control. Binary powers and representable dyadic linear choices are exact. Fractional logarithms, exponentials and general orbit results require rounding in binary64.

## Inspector controls

| Control | Allowed physical values | Fine behaviour |
|---|---|---|
| Linear and quadratic kick gains | Independent gains in `[0,2]`, both neutral at 1 | Use the positive ray with unit scale. Expose both finite endpoints; clip any selected band to the allowed range. |
| Output phase | Signed radians from $-\pi$ to $+\pi$ | Zero phase sits at the centre of the normalized overview. The two native endpoints describe the same rotation. |
| Kick depth | Integers from 0 to 16 | The cursor moves continuously. Its operator value rounds to the nearest whole kick, with ties rounded upward. |
| Dual colour gain, hue and exposure | Existing display-only ranges | Optional appearance controls. They affect presentation and use the same domain and mode rules. |
| Loop frequency | −2 to +2 cycles per second | Zero holds the point. Crossing zero reverses the traversal continuously. |
| Loop radius | 0 to 1 in normalized kick-duration units | Zero selects the original real step. |
| Loop angle | −π to +π radians | Moves the starting point around the complex-time circle. The endpoints have the same orientation. |

For a future binding, apply the gesture to the source slider first, then map its physical position to the bound targets as one edit. Finite control bounds remain authoritative. If a band contains just one allowed value, show that value. The testable chart uses $s=1$; a control specifying another unit scale supplies its own conversion at the boundary.

## Fixed settings

Resolution, the sample grid and numerical precision stay fixed for a run. Keep quality controls, frame rate and performance tuning outside the binding catalogue. At the 400 FPS target a synchronized frame has 2.50 ms. Count actual frames meeting that deadline at the chosen settings. The existing HIP benchmark measures offscreen completion through host readback. [Frame deadline measurements](../visual/benchmarks/rx9070xt-400fps.tsv)

The kick is a finite rational recurrence and the phase derivative follows the chain rule. Neither operation needs integration. Retain the common CPU/GPU FP64 orbit arithmetic. The existing phase rotation uses rounded sine and cosine; the GPU's final colour conversion uses FP32. Neither supplies the slider's authoritative value.

Run `build.cmd slider-test` to exercise the coordinate prototype without enabling the UI. It extracts the binary64 exponent and significand directly. It computes the fractional logarithm on one octave with a bounded odd-power series in `(m−1)/(m+1)` and its inverse with a bounded exponential series. The tests use the platform logarithm as an independent reference. The evaluator does no chart work per seed. [Native C chart](qft_regime.c)
