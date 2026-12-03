# A closed complex-time path for the frozen kick

The historical circle runner advanced a point of the form $c+r e^{i\phi}$ using elapsed wall time and a frequency in cycles per second. The historical time planner split real elapsed time into full steps and a possible partial step, with kick strength $\eta=\epsilon\,\Delta t$. Those two rules provide the geometry and the place to insert complex time. The extension here allows the normalized kick duration $\tau=\eta/\eta_0$ to take complex values while the original seed chart and the integer number of kicks stay fixed. [Archived circle runner](https://github.com/randogelist/BRAINWASHMASCHINE/blob/bae1155/src/audio_circle.hpp) · [Archived time plan and kick](https://github.com/randogelist/BRAINWASHMASCHINE/blob/bae1155/QFT_TIME_EVOLUTION.txt)

## Clock → point → operator → image

**1. Clock.** Let $s$ be elapsed wall time in seconds, $f$ the signed frequency in hertz and $u$ the accumulated phase in turns. Between parameter edits,

$$u(s)=\operatorname{frac}\!\left(u_a+f(s-s_a)\right).$$

Changing $f$ first evaluates the old clock at the edit time and stores that turn as the new anchor $u_a$. Negative frequency reverses traversal. Zero frequency holds the point. Pause and resume use the same anchoring rule. Returning from a minimized window resumes from the held phase. Restart sets the accumulated turn to zero.

**2. Complex time.** With normalized radius $r\in[0,1]$ and angle $\alpha\in[-\pi,\pi]$ radians,

$$\tau(s)=1+r\bigl(\cos(2\pi u(s)+\alpha)+i\sin(2\pi u(s)+\alpha)\bigr).$$

The centre $1+0i$ is the original real duration. The angle selects a starting point on the circle. At $r=\tfrac12$, $\alpha=0$ and $f=\tfrac18$ Hz, the successive quarter turns give $1.5,\ 1+0.5i,\ 0.5,\ 1-0.5i,\ 1.5$ over eight seconds. Changing radius edits the distance from the centre. The CPU samples the circle once per frame using scalar arithmetic. At representable quarter turns it produces exact cardinal coordinates.

**3. One kick.** For linear and quadratic gains $L,B$, real output phase $\theta$, and seed coordinate $w=U/V$, define

$$K_{\theta,\tau}(w)=e^{i\theta}
\frac{w+\tfrac{\tau}{2}(L-Bw^2)}{1-\tau w}.$$

This follows by holding the original dimensionless seed coordinate fixed and multiplying each historical step term by $\tau$. The homogeneous pair before the output rotation is

$$N=UV+\tfrac{\tau}{2}(L V^2-B U^2),\qquad D=V^2-\tau UV.$$

The output point is $[e^{i\theta}N:D]$. A pole with $D=0,\ N\ne0$ is represented in the reciprocal chart. At the endpoint $\tau=0$ the quotient reduces to phase rotation. Its limiting normalized lift gives drift $-|w|^2/(1+|w|^2)$, tending to $-1$ at infinity, and phase derivative zero. Other simultaneous zeros of the lift give an undefined sample.

**4. Compose and observe.** For each frame, freeze the sampled $\tau$. Start every seed at $p_0$, apply the same kick $n$ times, and measure the next lift at $p_n=K_{\theta,\tau}^{\,n}(p_0)$.

$$C_n=\frac{|N(p_n)|^2+|D(p_n)|^2}{(|U_n|^2+|V_n|^2)^2}-1,\qquad
D_n=\left.\frac{\partial C_n}{\partial\theta}\right|_{p_0,\tau,L,B}.$$

The derivative follows the real output-phase parameter through all $n$ kicks. The CPU and GPU use the same binary64 lift and tangent arithmetic. Drift, phase response and contours each colour this same observation. [Frozen-kick derivation](QFT_CRITICAL_DUAL_RESPONSE.md)

## Closure and verification

At fixed settings with nonzero $f$, the time parameter has period $1/|f|$ seconds. A full turn returns to the same $\tau$, so the same seed produces the same frozen kick and its image. Every frame starts from the original seed. The explicit frame construction also gives a well-defined image if the renderer skips a display time. Real wall-clock samples can straddle the mathematical seam.

Candidate 3 also follows a square root of the time offset. The clock retains the parity of completed laps when it anchors a phase, including on pause, reversal and visibility changes. Together with the current angle this identifies the continuous root on either side of the principal square-root cut. At nonzero radius the central root colors exchange after one lap and return after two. Restart resets the lap count. The trace records the resulting sheet choice alongside the time offset. [Six-root lift](QFT_CRITICAL_DUAL_RESPONSE.md#candidate-3--the-six-root-lift)

- At $r=0$ the original real kernel is selected directly. The image must agree bit for bit with the frozen renderer.
- At $f=0$ a nonzero radius permits inspection of any point by changing the angle. A frequency reversal is continuous at the changeover.
- At positive and negative imaginary offsets, compare the shared lift against an independent homogeneous calculation and compare its real phase derivative against finite differences.
- Measure clock-generated frames separately from slider edits. The render and paint budgets use the same fixed grid and 2.50 ms deadline throughout the traversal.

This defines a periodic family of finite rational operators. Elapsed time orders the sampled frames. Extending an iterate count to a fractional power or constructing a continuous-time generator would require an additional choice of mathematical model.
