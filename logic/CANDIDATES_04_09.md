# Base operators 4–9

A pixel starts at a cell centre $z=x+iy$. Both the windowed and fullscreen squares cover $[-3,3]^2$. In the edge-to-edge view the shorter axis spans six units and the longer axis extends with equal spacing in both directions. The phase control rotates the initial point by $e^{-i\theta}$. Bases 4–6 also scale the seed by $5/8$. Depth $N$ allows 0 to 16 applications of the operator. Colour gain, hue and exposure act after the orbit has been measured.

Write $l=L-1$ and $b=B-1$ for the offsets of the linear and quadratic gains. Write $u+iv=\tau-1$ for the position on the complex-time circle. The CPU computes one coefficient packet from these inputs for the whole frame. Each GPU work item evaluates one orbit in double precision using sums, products and divisions. The fractional coefficients below are dyadic and exactly representable in binary. The orbit itself is subject to floating-point rounding. [Coefficient definitions](qft_field.h)

## 4 · Quadratic Julia

$$w_{n+1}=w_n^2+c,\qquad c=-1/8+l/4+u/8+i(3/4+b/8+v/8).$$

At neutral time, linear gain moves $c$ horizontally and quadratic gain moves it vertically. Every pixel in a frame uses the same $c$. The first view shows how quickly its seed escapes. Dark regions contain seeds still inside the escape test at the chosen depth. A longer run can resolve more of their boundary.

## 5 · McMullen pole map

$$w_{n+1}=w_n^3+c/w_n^3,\qquad c=1/32+l/64+u/128+i(b/32+v/64).$$

The reciprocal term sends the origin to infinity. Its preimages produce the holes surrounding the central opening. For a sixth root of unity $\zeta=e^{i\pi/3}$, $F(\zeta w)=-F(w)$. Since $F$ is odd, all six rotated seeds share the same escape time. Exit quadrants can distinguish their directions. In the slider range $\operatorname{Re}(c)\ge 1/128$, so the pole persists throughout the time loop. [Devaney on McMullen maps](https://www.impan.pl/en/publishing-house/journals-and-series/fundamenta-mathematicae/all/185/3/88866/structure-of-the-mcmullen-domain-in-the-parameter-planes-for-rational-maps)

## 6 · Phoenix memory

$$w_{n+1}=w_n^2+c+a\,w_{n-1},\qquad w_{-1}=0,$$
$$c=9/16+l/8+u/8+iv/8,\qquad a=-1/2+b/4.$$

The dynamical state is the ordered pair $(w_n,w_{n-1})$. The previous point first influences the second update. At depth 1 the memory gain therefore has no visible effect. At greater depth it changes which seeds escape and how long they take.

### Reading the three escape views

For bases 4–6 the escape test is strict, $|w_n|>4$. Phoenix additionally requires $|w_n|\ge|w_{n-1}|$. At the allowed gains this guarantees continued growth by $|w_{n+1}|\ge |w_n|^2-|c|-|a|\,|w_{n-1}|$. The McMullen implementation also detects an exact pole separately.

* **Escape** uses the first escape step and terminal radius. Seeds still unresolved after $N$ updates are dark. Exact McMullen poles have a separate light colour.
* **Exit sectors** colours escaping seeds by the quadrant of their terminal point.
* **Orbit trap** records the closest sampled approach to the unit circle, using $\min_j \bigl||w_j|^2-1\bigr|$ from the initial seed through the terminal point. Bright contours pick out orbits with a visit close to that circle. [Shared escape arithmetic](qft_escape.h)

## 7 · Triangular gasket

Take vertices $v_0=(-5/2,-7/4)$, $v_1=(5/2,-7/4)$ and $v_2=(5b/8+3u/8,5/2+v/2)$. The three contractions share the ratio $a=1/2-l^2/8$ and have the form $z\mapsto a z+(1-a)v_j$. Neutral linear gain gives the usual half-scale Sierpiński construction. Moving linear gain in either direction widens the gaps. The other gain and complex time deform the top vertex.

For each seed the inverse map follows its barycentric coordinates $\lambda_0,\lambda_1,\lambda_2$. Choose the largest coordinate $\lambda_j$. If it is below $1-a$, the point is in a gap. Otherwise subtract $1-a$ from $\lambda_j$, divide all three coordinates by $a$, and repeat. Exact shared boundaries select the lower vertex index.

**Triangle gasket** colours the first gap by its depth. **Corner itinerary** encodes the accepted corners in order as base-four digits $j+1$, so neighbouring seeds with the same early choices have similar colour. **Triangle clearance** shows how close the terminal barycentric point is to an outer edge or the next subdivision boundary. Points outside the enclosing triangle are dark in all three views. [Inverse iteration](qft_fold.h)

## 8 · Elliptic doubling

Use the Legendre curve $y^2=f(w)=w(w-1)(w-\lambda)$ with
$$\lambda=1/2+l/2+u/4+i(3/4+b/4+v/8).$$

If $w$ is the horizontal coordinate of a point $P$ on the curve, the tangent slope is $m=f'(w)/(2y)$. The horizontal coordinate of $2P$ simplifies to
$$D_\lambda(w)=m^2+1+\lambda-2w=\frac{(w^2-\lambda)^2}{4w(w-1)(w-\lambda)}.$$

After $N$ updates the image shows the projection of $2^NP$. The GPU evaluates the rational expression in homogeneous coordinates $[Z:T]$, rescaling the pair after each update. The three finite poles $0,1,\lambda$ land on $[1:0]$, which stays at infinity. The allowed slider range gives $\operatorname{Im}\lambda\ge3/8$, so the four branch values remain distinct. [Milnor on Lattès maps](https://arxiv.org/abs/math/0402147)

**Elliptic branch portrait** colours the terminal point by the nearest of $0,1,\lambda,\infty$ in chordal distance on the sphere. **Branch proximity** shows how close that terminal point is to the nearest branch value. **Orbit returns** shows the closest return to the original seed among steps 1 through $N$. A seed starts with no return at depth zero. For homogeneous points $[Z:T]$ and $[A:B]$, all comparisons use the squared chordal distance $|ZB-AT|^2/\big((|Z|^2+|T|^2)(|A|^2+|B|^2)\big)$. [Projective arithmetic](qft_fold.h)

## 9 · Cayley tree of three circle inversions

The three generators $A,B,C$ reflect in disjoint circles of radius $r=15/8+l/8$. Their centres, in generator order, are $(3b/16+u/8,-5/2+v/8)$, $(-17/8,5/4)$ and $(17/8,5/4)$. Linear gain changes the radius of all three mirrors. Quadratic gain and the complex-time loop move the first centre. Phase rotates the seed plane.

The reflection about centre $c$ is
$$I_c(z)=c+\frac{r^2(z-c)}{|z-c|^2}.$$
Reflecting twice gives the starting point. In a word such as $ABBC$ the adjacent $BB$ cancels, leaving $AC$. Each reflection sends the exterior of its disk into its interior. Since the origin lies outside all three disjoint disks, any nonempty word with no identical adjacent letters takes the origin into the disk of its first letter. It cannot return to the origin. This gives the free product of three groups of order two and a three-regular Cayley tree. There are $3\cdot2^{n-1}$ new vertices at depth $n\ge1$.

**Cayley tree** draws the vertices and edges starting from the orbit of the origin. **Reduced words** colours each tile by its first generator and varies the shade with its suffix. **Inversion circles** reveals the nested mirrors that separate tiles. The renderer follows the containing disk backwards for each pixel, so the depth limit bounds its arithmetic even as the number of vertices grows exponentially. [Tree and mirror arithmetic](qft_cayley.h)
