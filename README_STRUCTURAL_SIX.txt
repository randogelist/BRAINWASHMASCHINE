FRAKTALFAKTUR - SIX STRUCTURAL CANDIDATES

This package extends the preceding RH Lab GPU NEW TEN renderer. The previous
42 catalogue entries and the engine's native Windows application are retained.
The six additions are exploratory finite dynamical systems; they do not prove
RH, zeta(5) irrationality, or any infinite-dimensional spectral statement.

RUN ON WINDOWS

Extract the complete package and call run.cmd in Windows CMD. The launcher
uses an existing native x64 MinGW-w64 C++ compiler; FRAKTAL_CXX can specify
its full path. It builds the application and runs its self-tests. Check
build.log if compilation or a self-test fails. The application and its build
do not require Python.

  call run.cmd

Tab opens the renderer catalogue. The six new entries follow the previous 42.
The mouse wheel zooms; dragging pans; P cycles palettes; H opens help; S saves
an image. The status line reports the active rendering backend. The six new maps use
the parallel CPU renderer. For coupled and non-autonomous maps, the displayed complex plane
is a specified slice or projection of the full state space.

SIX STRUCTURES

43. Fibonacci transfer-trace: coupled three-state trace dynamics. The pixel
    determines x and y=x-V/2, with z=2xy-1; update (x,y,z) -> (2xy-z,x,y). The default V is c=1/2.
    The cubic trace invariant has value V^2/4 initially. The c controls set V.

44. Projective homogeneous dynamics on CP1: a map in projective coordinates.
    The update is (p:q) -> (p^2+c*q^2 : p^2+(1+lambda)*q^2), starting at
    (pixel:1). Infinity is valid; base-point handling is numerical. c and
    lambda are adjustable. Phase-color bins do not certify distinct attractors.

45. Reciprocal memory: two coupled complex states evolve together. The image
    starts with h=0: z_next=z^2+c+lambda*h and h_next=z/(1+h). c and lambda
    are adjustable; h=-1 is singular.

46. Thue-Morse forcing: a non-autonomous complex iteration whose forcing is
    determined by the binary Thue-Morse sequence: at step n, use z if
    popcount(n) is even and conjugate(z) otherwise, then square and add c.
    c is adjustable.

47. Ktheta-Mo finite normalized transfer map: a finite visual model based on a
    normalized transfer ratio: z_next=z^2+c+lambda*z*(N-D)/(N+D), with
    N=product_{j=9..40}(1+z/j^2) and D=(1+z)(1+z/4)^6(1+z/9)^6.
    c and lambda are adjustable. This finite visual model is not a
    Ktheta-Mo irrationality certificate.

48. Binary reciprocal IFS: a fixed pair of inverse branches defines the
    displayed finite-depth binary construction. Set a0=(1+i)/6, a1=(1-i)/6,
    t=1-a1; update z/a0 if |z|<=|z-t|, otherwise (z-t)/a1. The cutoff is
    6/5. Its input is not claimed to be a real number's digit sequence.

Except for the Fibonacci default noted above, where applicable the baseline
parameters are c=-1/2+i/4 and lambda=1/4. The remaining fixed model parameters
are described by the formulas/help in the application and the source.
Finite cutoffs, iteration limits and proximity tests are numerical display
choices, not certified membership or nonmembership tests for infinite sets.

VALIDATION STATUS

Earlier validation logs in this archive refer to their original versions and
are historical. This structural edition, including its Windows compilation,
GUI, GPU path and self-tests, has not been run here. If GPU support is not
available, the launcher may report CPU fallback. No visual outcome is claimed
before the package is actually run.
