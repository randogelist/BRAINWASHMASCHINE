# Critical and dual response of the frozen QFT kick

**B-Tier · analytic derivation · proposed controls.** The native C evaluator computes the fixed-phase response below. The two control objectives are to retain a fixed witness's threshold after each step and, more restrictively, to need zero radial correction at every step.

## Scope and coordinates

Fix viscosity, horizon and a calibrated GGH witness. In the [periodic candidate](https://github.com/randogelist/attack-on-stokes/blob/main/PROJECT_GOAL.txt), the strict test is $\|\psi_v(a)\|<1$, with $\psi_v(a)=4\beta_vR_v(Ea-F(v))$. Equality is the threshold of this witness. Another witness may admit the same datum.

On a three-dimensional affine seed slice the response is affine. Suppose its squared norm has positive definite quadratic part $A$ and minimum $m<1$ at $x_c$. Completing the square gives

$$
\|\psi_v(a(x))\|^2=m+(1-m)\|y\|^2,\qquad
y=A^{1/2}(x-x_c)/\sqrt{1-m}.
$$

Thus the threshold is the unit sphere in $y$. All distances below use these coordinates. Without calibrated slice coefficients the sphere is a model only.

## Kick and normalization

Freeze $g\ne0$ and real $\eta\ne0$. With neutral shaping, put $r=\sqrt{1-q}$, $w=\eta\bar g z/r$, $\kappa=\eta^2|g|^2$, $\alpha=\sqrt{q/(1+q)}$. Substitution into the [native kick](https://github.com/randogelist/BRAINWASHMASCHINE/blob/bae1155a360ccbc059777c2c730166a926ff2073/src/qft_phase.hpp) and an **added output rotation** give

$$
f_\theta(w)=e^{i\theta}\frac{w+\kappa-\alpha w^2}{1-w}.
$$

Use the projective extension at poles. The native runner rejects near-zero denominators and can stop on escape. Its adaptive and echo drives, drive phase and increment phase are distinct from this model's output rotation.

Fix $q=1/3,\ \kappa=1/2$, hence $\alpha=1/2$. For a unit complex pair $p=(U,V)$ with $w=U/V$, define

$$
B(p)=(2\Re(U\bar V),2\Im(U\bar V),|U|^2-|V|^2)=(X,Y,Z),
$$

$$
H_\theta(p)=\tfrac12(e^{i\theta}P,Q),\quad
P=2UV+V^2-U^2,\quad Q=2V^2-2UV.
$$

Since $\|B(h)\|=\|h\|^2$, the proposed endpoint $B(H_\theta(p))$ has signed radial drift $C=\|H_\theta(p)\|^2-1$. For any nonzero output $h$, the amplitude multiplier $1/\|h\|$ on the pair restores the threshold exactly and leaves the quotient unchanged. The correction on the sphere is $-C\,y_{\rm next}$. The raw drift depends on the chosen lift. It is not a physical force.

## Theorem — phase feedback preserves zero correction but contracts the accessible set

Let $\Gamma=\{y\in S^2:C(y)=0\}$. From **every** $y_0\in\Gamma$ there are two output phases modulo $2\pi$ at each step that keep $y_{n+1}\in\Gamma$. Either choice can be repeated indefinitely. With $s_n=-(X_n+Z_n)$,

$$
0\le s_n\le\tfrac12,\qquad
\frac{s_n^4}{8}\le s_{n+1}\le\frac{s_n^4}{4}.
$$

Hence the distance to $\{(0,1,0),(0,-1,0)\}$ tends to zero. A sequence that switches signs need not converge to a single point.

### Proof and control law

Expansion gives $|P|^2=1+Y^2-2XZ$ and $|Q|^2=2(1-Z)(1-X)$. Therefore

$$
C(y)=\frac{2-(1+X)^2-(1+Z)^2}{4}.
$$

The immediate drift is independent of the output phase. On $\Gamma$, $s=(X^2+Z^2)/2$ and $XZ=(s^2-2s)/2$. The output pair already has norm one. Its third coordinate is

$$
Z'=1-|Q|^2/2=X+Z-XZ=-s^2/2\in[-1/8,0].
$$

Choose the target coordinates

$$
X'=-1+\sqrt{2-(1+Z')^2},\qquad
Y'=\sigma\sqrt{1-X'^2-Z'^2},\quad \sigma\in\{-1,+1\}.
$$

The other quadratic root is outside the sphere. Since $0\le X'\le -Z'$, both signs exist and are distinct. Let $(X_b,Y_b,Z')=B(H_0(p))$. Set

$$
\theta=\operatorname{atan2}(Y',X')-\operatorname{atan2}(Y_b,X_b)
\pmod{2\pi}.
$$

This rotates the two horizontal coordinates to the target. The target lies on $\Gamma$, proving invariance by induction. Substituting $Z'=-s^2/2$ and $0\le X'\le -Z'$ into $s'=(X'^2+Z'^2)/2$ gives the bounds. A random bit selects $\sigma$. All sign histories from a fixed seed have the same $X_n,Z_n$ and at most two distinct endpoints at each positive depth.

## Movable controls

| Control | Exact effect | Limit |
|---|---|---|
| Normalize the pair after the kick | Restores radius one at every pixel for nonzero output | Raw drift can be nonzero |
| Adaptive output phase | Keeps raw drift zero indefinitely from $\Gamma$ | Per-seed feedback contracts toward two points |
| Output phase plus tilt | Can select any next point on $\Gamma$ from a current point on $\Gamma$ | Additional controlled motion changes the dynamics |
| Native linear and quadratic gains | Provide a local compensation pair in the frozen model | Feasibility depends on the pixel and slider limits |
| Palette or output volume alone | Leaves the underlying state unchanged | Audio mapped back into dynamics can move the state |

**Tilt construction.** Choose a target on $\Gamma$ by its latitude $Z_t\in[(-1-\sqrt7)/4,(-1+\sqrt7)/4]$ and sign of $Y_t$, using the same square-root formulas as in the proof. The endpoints follow by setting $Y_t=0$. Rotate the base output about the vertical axis to the target azimuth, then tilt in that meridian by the difference in polar angles. Both rotations preserve radius. Choosing successive targets by arc length gives a continuous traversal and avoids the phase-only contraction. This prescribes the traversal externally.

**Existing gain knobs.** Under neutral drive phase, pole gain one, relaxation one, increment phase zero and zero auxiliary channels, the [native linear and quadratic gains](https://github.com/randogelist/BRAINWASHMASCHINE/blob/bae1155a360ccbc059777c2c730166a926ff2073/src/qft_phase.hpp) $L,B_q\in[0,2]$ replace $\kappa,\alpha$ by $L\kappa,B_q\alpha$ at fixed $w$. Write $a=B_q\alpha$, $w=u+iv$, $R=u^2+v^2$. For finite $w$ the raw radius equals one exactly when

$$
L=\frac{a(u^2-v^2)-u\ \pm\sqrt{R^2+R+2u-v^2(1-2au)^2}}{\kappa}.
$$

This follows from $|w+L\kappa-aw^2|^2+|1-w|^2=(1+R)^2$. Reject negative radicands and gains outside the slider range. At $w=i$ and the benchmark settings, $L+B_q=2$ preserves the threshold and leaves $i$ fixed for zero output phase. This is a local check, not a universal slider setting. Changing $q,\eta,g$ also changes the chart from native $z$ to $w$.

## Fixed-phase portrait and dual response

For one common phase at every kick, write $y_n=f_\theta^n(y_0)$ in sphere coordinates. Define $C_n=C(y_n)$ and the dual at fixed seed by

$$
D_n=\partial_\theta C_n
=-\tfrac12\big[(1+X_n)\partial_\theta X_n+(1+Z_n)\partial_\theta Z_n\big].
$$

This derivative probes the unconstrained phase sweep. Along exact feedback the total derivative of the locked drift vanishes.

At $\theta=0$ the real equator is invariant. Its initial zeros are $w=(-2\pm\sqrt7)/3$. Each real target $u$ has two real preimages $1+u\pm\sqrt{u^2+2}$ on opposite sides of the pole. Thus $C_n=0$ has exactly $2^{n+1}$ distinct real equator crossings. Conjugation changes $\theta$ to $-\theta$ and preserves $C$, so $D_n=0$ there. Draw a visible baseline for the contour before adding brightness proportional to $|D_n|$.

The doubling counts inverse images under a fixed map. It does not count forward feedback endpoints or establish a fractal GGH boundary. The model has no calibrated witness or Lean certification.

## Native evaluator

At depth zero the evaluator returns the initial drift. Unit linear and quadratic gains select the benchmark. Adjusting either gain changes the numerator and recomputes drift and its derivative for the resulting homogeneous lift. The output phase rotates the whole quotient after each kick. Adaptive phase feedback and tilt remain analytic proposals. [C implementation](qft_critical_dual.c)

## Candidate 2 · cubic Halley basins

For a pixel at $z$, start at $w_0=e^{-i\theta}z$. The controls specify a monic cubic $P(w)=(w-r_0)(w-r_1)(w-r_2)$ with roots

$$
r_0=\frac{1+L}{2}+\frac{\tau-1}{4},\qquad
r_1=-\frac12+i\frac{1+B}{2},\qquad
r_2=-\frac12-i\frac{1+B}{2}.
$$

Here $L$ and $B$ are the two gain sliders and $\tau$ is the current complex-time sample. The moving root follows a circle one quarter the radius of the time loop. With the UI ranges the horizontal separation from the other two roots is at least $3/4$, and those two are at least one unit apart. Their admission disks of radius $1/16$ are therefore disjoint.

The corrective force is the Halley displacement. Each step samples the cubic and its first two derivatives at the current point.

$$
\Delta(w)=\frac{P(w)P'(w)}{P'(w)^2-P(w)P''(w)/2},\qquad w_{n+1}=w_n-\Delta(w_n).
$$

For example, at unit gains, unit time and zero phase, $P(w)=w^3+w/4-5/4$. The seed $w=0$ takes a first step to $5$. The force can take a seed far from its starting neighborhood before it approaches a root.

A pixel receives a root label the first time $|w_n-r_j|^2<1/256$, including the starting point. The depth slider limits the number of corrections. Uncaptured seeds keep a separate shade, so a low depth shows the evidence available at that depth. Capture time counts applied corrections, and the correction view measures the last applied $|\Delta|^2$. A pole without a finite next iterate is shown in black. Both host and device use binary64 for the orbit. [Shared evaluator](qft_halley.h)

## Candidate 3 · the six-root lift

Start with the cubic $P$ from candidate 2. Set $c=(1+L)/2$ and compose it with a quadratic to obtain the even, degree-six polynomial $Q(w)=P(w^2+c)$. Write $a_j=r_j-c$ and $G(s)=\prod_{j=0}^2(s-a_j)$. Each cubic root now has two preimages, $\pm\sqrt{a_j}$. The CPU computes these six roots once per frame. The GPU follows the squared seed coordinate only when evaluating $G$. Its actual Halley step moves the seed in the $w$ plane.

$$
s=w^2,\qquad Q'=2wG'(s),\qquad \frac{Q''}{2}=G'(s)+2sG''(s),\qquad
w_{\rm next}=w-\frac{QQ'}{(Q')^2-QQ''/2}.
$$

Because $Q$ is even, opposite seeds take opposite steps and reach opposite members of the same root pair. The **Cubic root pairs** view gives both members their parent cubic's color. **Six-root basins** gives each member a separate color. **Sextic capture time** reports the number of corrections before first admission.

The moving pair satisfies $a_0=(\tau-1)/4$. For $\tau=1+\rho e^{i\phi}$, its roots are

$$
w_\pm=\pm\frac{\sqrt{\rho}}{2} e^{i\phi/2}.
$$

For $\rho>0$, increasing $\phi$ by $2\pi$ restores the same polynomial and exchanges these two roots. A second circuit restores their original positions. Following each root's color through the exchange makes this **monodromy** visible. The four outer roots keep their individual labels. The pair-color and capture-time views already repeat after one circuit.

At $\rho=0$ the two central roots merge into a double root at $w=0$. This also changes the local dynamics. In the slider domain and before the stopping test, the Halley map near the origin is $3w+O(w^3)$ for nonzero radius and $w/3+O(w^3)$ at the collision. Capture uses the same open disks of radius $1/16$ as candidate 2. For a split central pair each disk has radius $\min(1/16,|w_+|/2)$, so even very close roots keep distinct capture regions. At collision a single disk represents the double root. [Shared sextic evaluator](qft_sextic.h)

## Earlier experiment · forced admission

The strict model admission test is $R<1$, where $R=\|h\|^2$ is the sphere radius of the raw homogeneous kick $h=(a,b)$ from a unit input pair. Choose the fixed dyadic threshold $T=15/16$ to leave a reserve of $1/16$. The actuator damps the numerator more strongly than the denominator whenever the proposed radius exceeds this threshold.

$$
t=\begin{cases}1 & R\leq T,\\ T/R & R>T,\end{cases}
\qquad h_{\rm forced}=(t^2a,\;tb).
$$

On the active branch the resulting radius satisfies

$$
R_{\rm forced}=t^4|a|^2+t^2|b|^2\leq t^2R=T^2/R<T.
$$

On the inactive branch the radius already satisfies $R\leq T$. The guarantee applies to each kick from a normalized input in the spherical model. The next step uses the projective direction $[ta:b]$, so the forcing changes the trajectory whenever it activates and both components are nonzero. The shared CPU/GPU recurrence can drop the common factor $t$. For example, at $w=0$, unit gains, zero phase and unit duration, the kick proposes $(1/2,1)$. Its radius is $5/4$, the damping factor is $3/4$, and the force moves the next projective coordinate from $1/2$ to $3/8$.

At the displayed depth the signed field is the **pre-force excess** $E=R-T$ along this feedback trajectory. Positive values identify seeds that require damping at that kick. Negative values give the remaining headroom. The zero contour marks the switch. The phase view follows the phase derivative of this field through all previous forced steps, using the right-hand derivative at a switching point. A zero lift has a measurable excess of $-T$. Continuing past it requires a defined projective direction, which the zero-duration map supplies by continuity. The prototype uses an artificial actuator on the uncalibrated model sphere.
