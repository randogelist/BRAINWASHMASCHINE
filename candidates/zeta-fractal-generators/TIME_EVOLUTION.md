# Common reversible time evolution

Revision: zeta-fractal-time-v1. Scope: all thirteen finite reference geometries; optional source-only SVG mode. This is a new post-generation evolution, not a reconstruction of an older time law or a modification of the frozen zeta definitions. No compilation, frame rendering or GPU benchmark has been observed on the Windows host for this revision.

## 1. Operator and invariant

Normalize a candidate's original planar coordinates by a single baseline scale \(B=\max_{v}\max(|v_x|,|v_y|)>0\), over the original vertices. Use the same \(B\) for all clock ticks and curvature settings of that candidate and depth. Its original normalized geometry lies in the square \([-1,1]^2\), including every straight edge.

Set \(S_\kappa(x,y)=(x+\kappa y^2,y)\). Its inverse is \(S_{-\kappa}\), and its Jacobian determinant is one. For a unit phase \(w=(c,s)\), define
\[
U_{\kappa,w}=S_{-\kappa}R_w S_\kappa,\qquad
R_w=\begin{pmatrix}c&-s\\s&c\end{pmatrix}.
\]
Thus \(U_{\kappa,w}(p)=(a-\kappa b^2,b)\), where
\[
a=c(x+\kappa y^2)-sy,\qquad b=s(x+\kappa y^2)+cy .
\]
The following identities hold for all real \(\kappa\) and unit phases, as identities over the reals:
\[
U_{\kappa,1}=I,\quad
U_{\kappa,w}^{-1}=U_{\kappa,\bar w},\quad
U_{\kappa,w}U_{\kappa,v}=U_{\kappa,wv},\quad
\det DU_{\kappa,w}=1 .
\]
They follow by cancellation of the inverse shears and the rotation composition law. The conserved nonlinear quadratic-in-sheared-coordinates energy is
\[
E_\kappa(x,y)=(x+\kappa y^2)^2+y^2,\qquad
E_\kappa(U_{\kappa,w}(p))=E_\kappa(p).
\]
Indeed \(S_\kappa U_{\kappa,w}=R_w S_\kappa\), and rotation preserves squared Euclidean norm. This is an isometry for the pulled-back metric \(d_\kappa(p,q)=|S_\kappa(p)-S_\kappa(q)|\); in general it is not an isometry for the ordinary Euclidean metric. A unit phase can act on the geometry as a set, and on a probability measure by pushforward, preserving total probability. The Bernoulli construction therefore remains a point measure of equal weights and preserved multiplicity.

## 2. Rational 1024-tick clock

For integer tick \(t\), reduce modulo 1024, let \(q=\lfloor t/256\rfloor\), \(n=t\bmod256\), \(u=n/256\), and define
\[
w_t=i^q\frac{1-u^2+2iu}{1+u^2}.
\]
The numerator's squared norm is \((1-u^2)^2+4u^2=(1+u^2)^2\); the phase is exactly on the unit circle over the rationals. The four quadrants join at \(1,i,-1,-i\), and the clock returns to one at tick 1024. No trigonometric evaluation is needed for the clock. The speed within a quadrant is nonuniform in angular distance. In particular \(w_{t+r}=w_tw_r\) is not asserted for general integer ticks. The group law is a law in the unit phase.

Bend is an exactly representable dyadic setting \(b/1024\), integer \(b\in[-256,256]\), so \(|\kappa|\leq1/4\). Phase division and geometry use binary64; exact rational unit-circle membership and exact real identities do not mean every floating-point operation is reversible. At clock endpoints the code directly returns the unchanged normalized coordinate and tangent.

For the fixed-\(\kappa\) transition from tick \(t\) to \(r\),
\[
A_{r,t}=U_{\kappa,w_r\overline{w_t}}.
\]
It satisfies \(A_{s,r}A_{r,t}=A_{s,t}\). More generally if bend is changed interactively, for a sequence \(V_t=U_{\kappa_t,w_t}\) use
\[
A_{r,t}=V_rV_t^{-1}.
\]
This gives the same cocycle identity, det=1, and \(A_{t,r}=A_{r,t}^{-1}\), without silently changing the source geometry. For varying bend there is no assertion of a single common conserved \(E_\kappa\). The reference renders from the unchanged baseline independently at each tick rather than accumulating roundoff through repeated transitions. The varying-bend transition formula is derived here, not a separate interactive transport implementation.

## 3. Fixed viewport

If \(|x|,|y|\leq1\), after the shear \(|x+\kappa y^2|\leq5/4\) and \(|y|\leq1\). Hence rotation sends the sheared point into the disk of radius \(\sqrt{41}/4\). Applying the inverse shear bounds the absolute x coordinate by
\[
\frac{\sqrt{41}}4+\frac{41}{64}<\frac94
\]
and the y coordinate by \(\sqrt{41}/4<9/4\). The strict bound holds for every admissible tick and bend. Use a single 1080 x 1080 viewport, origin at pixel (540,540), zoom \(500/(9/4)\) pixels per normalized unit. This allows comparisons across time without camera auto-fit; time-mode neutral framing is intentionally different from the standalone static auto-fit preview. No equality of raster pixels is claimed.

## 4. Curved edges and an exact error identity

An original normalized straight edge is \(p(v)=p_0+vD\) for \(0\leq v\leq1\), with direction \(D=(D_x,D_y)\). The warped coordinate \(b(v)\) is a polynomial of degree at most two, and \(a(v)-\kappa b(v)^2\) has degree at most four. The leading quartic coefficient in its x coordinate is
\[
C_4=-\kappa^3s^2D_y^4 .
\]
Evaluate its derivatives analytically from \(a,b\); for a parameter tangent \(D\),
\[
a'=c(D_x+2\kappa yD_y)-sD_y,\quad
b'=s(D_x+2\kappa yD_y)+cD_y,\quad
(U\circ p)'=(a'-2\kappa bb',b').
\]

For each of four equal subintervals \([l,l+h]\), \(h=1/4\), construct the unique cubic Hermite interpolant \(H\) from positions and derivatives at its endpoints. The y coordinate is represented exactly, since it is quadratic. In x, the polynomial remainder has degree at most four and double roots at both endpoints. Its leading coefficient is \(C_4\), so
\[
(U\circ p)_x(v)-H_x(v)=C_4(v-l)^2(v-l-h)^2.
\]
This is an exact algebraic remainder, not an asymptotic estimate. Because \(|D_y|\leq2\), \(|s|\leq1\), \(|\kappa|\leq1/4\), we have \(|C_4|\leq1/4\). The maximum normalized interpolation error is at most \((1/4)h^4/16=1/16384\). In the specified viewport it is at most
\[
\frac{500}{9/4}\frac1{16384}=\frac{125}{9216}<0.014\ \text{pixels}.
\]
These are bounds in exact arithmetic for the reference edge image, excluding binary64 and SVG decimal rounding, SVG rasterization, stroke width, and truncation/sampling of the original zeta geometry. The implementation uses four cubic Bezier pieces with controls \(P_0+hT_0/3\), \(P_1-hT_1/3\), \(P_1\), where \(T_i\) is the corresponding endpoint derivative. It keeps point primitives as points.

## 5. Windows reference execution

From the repository root in an updated Windows checkout, the original one-argument/static invocation is preserved. To render all thirteen at depth 9, tick 128, and maximum positive bend:

~~~powershell
.\candidates\zeta-fractal-generators\render_reference.cmd 9 128 256
~~~

Tick range: 0 through 1024 inclusive. Bend numerator: -256 through 256, default 256. The output uses a fresh directory, records clock and bend in SVG metadata, and logs the numeric phase. One invocation renders one tick; a live animation driver, frame scheduler and interactive controls are not supplied by this reference. All existing reference finite tests remain and the source adds smoke regressions at several clock ticks, bend settings and points for circle norm, reversal, invariant, group composition, viewport containment, exact neutral coordinates and one Hermite remainder midpoint. Tests are prepared, not executed.

No changes to the existing native explorer, HIP renderer, active catalogue, provider pin or frozen runner. Native compilation, independent numerical/raster regression, and synchronized 2.50 ms performance measurements are still required before admission.
