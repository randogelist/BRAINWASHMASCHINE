FRAKTALFAKTUR: BROAD TWENTY — ENTRIES 297–316

Twenty exploratory complex maps extend the catalogue from 296 to 316.
Here s is the strength slider, t is the additional per-map slider, c is the
complex parameter, and R_a(z)=1/2 [az/(1-az)+a/(z-a)]. Unless specified,
R=R_(exp(-1)), and a=exp(-t) in the Fourier-decay maps.

297 Sine Fourier Shear       sin(z)+c+s R_a(z)
298 Exponential Feedback     exp(s z)-1+c+t z^2
299 Burning Reciprocal       (|Re z|+i|Im z|)^2+c+s R_a(z)
300 Phoenix Memory           z'=z^2+c+s w+t z; w'=z; initial w=0
301 Cayley Fourier Current   z^2+c+s (R(z)-t)/(1+t R(z))
302 Shear Polynomial Newton  z-(z^3-z+s R_a(z)-c)/(3z^2-1+s R'_a(z))
303 Quartic Halley Basins    p=z^4+t z^2+c z-1; z'=z-s 2pp'/(2p'^2-pp'')
304 Relaxed Magnet           (1-s)z+s ((z^2+c-t)/(2z+c-2t))^2
305 Nova Cubic               z-s (z^3+t z-1)/(3z^2+t)+c
306 Antiholomorphic Rational (conj(z)^2+c)/(1+s z)+t conj(z)
307 Blaschke Pair Drift      c+s B_a(z) B_(-.4)(z), a=.3 exp(i t)
308 Chebyshev Pole Gate      z^3-3z+c+s/(z^2-t^2)
309 Anti-Mobius Garden       c+s ((conj(z)-a)/(1-conj(a)conj(z)))^2,
                             a=.3 exp(i t)
310 Alternating Tricorn      even: z^2+c+s; odd: conj(z)^2+c+i t
311 Harmonic Conjugate       z^2+c+s conj(z)/(1+t |z|^2)
312 Spectral Transfer        (z^2-1)/(z^2+t)+c+s z
313 Two-Pole Flow            z^2+c+s z/(1+t z+z^2)
314 Cubic Lambda Atlas       z^2+c+s L (z^3-z), z_0=t+0.1i
315 Square-Root Sheet        z^2+c+s sqrt(z^2+t), principal branch
316 Reciprocal Feedback      c+s(z+1/z)+t z^2

B_a(z)=(z-a)/(1-conj(a)z). The Julia plane uses the pixel for z_0 and the
selected parameter c. The parameter plane uses the pixel for c and z_0=0,
except 302–303 (z_0=.37+.19i) and 316 (z_0=.5+.2i). Entry 314 has a single
complex lambda plane: pixel=L; c is selected independently. Entry 301 uses
rational continuation where the original R representation has removable poles.

Newton and Halley basin colors are angular bins, not certified root labels.
Entries 307, 309 and 312 can use finite near-return coloring; it does not prove
a periodic orbit or attraction. All maps are finite numerical explorations;
they are not assertions of new PDE solutions or mathematically proven fractals.

The new modes use CPU double-precision rendering. Existing prerender and
GPU-resident frame-cache paths are available where supported. They do not add
a live GPU compute shader for these twenty maps. Sliders, circle controls and
audio mappings use the renderer's existing infrastructure.
