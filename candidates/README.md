# B-Tier candidates

This directory contains analytical candidates that are reduced far enough to define a native arithmetic contract, but are not yet admitted into the active `logic/` evaluator.

A candidate may contain a derivation, a machine-readable manifest, and a reference implementation. Publication here means **B-Tier/on-paper closure only**. It does not mean that the source has compiled on the target Windows host, passed the CPU/HIP equivalence suite, met the 2.50 ms frame budget, or earned an immutable `freeze_*` runner branch.

## Candidates

| Candidate | Operator revision | Status |
|---|---|---|
| [Dyadic proper-time relativistic oscillator](rho-dyadic-proper-time-binomial-kernel/) | `rho-dyadic-proper-time-binomial-kernel-v1` | B-Tier; reference kernel prepared; uncompiled |
| [OZI/UPSF exact clock, Gram, projectors, Schur, and raster](ozi-upsf-exact-clock-monomial/) | `ozi-upsf-exact-clock-gram-projector-schur-v4` | B-Tier; strict portable C17 clock, fixed-limb Gram, all-character Fourier, primitive projector, Schur and exact descriptor-raster tests passed; Windows/HIP, interval-display and repository admission pending |
| [OZI/UPSF bounded actual-prime harmonic Gram](ozi-upsf-actual-prime-gram/) | `ozi-upsf-actual-prime-gram-v1` | B-Tier; strict portable C17 finite Euler phases, sparse rational Gram and modular determinant reference passed; target Windows/HIP admission pending |
| [OZI/UPSF mixed prime–shell Gram](ozi-upsf-mixed-prime-shell-gram/) | `ozi-upsf-mixed-prime-shell-gram-v1` | B-Tier; exact common-row shell block and rank-obstruction source prepared and statically inspected; compilation, Windows/HIP and repository admission pending |
| [OZI/UPSF growing mixed prime–shell–log Gram](ozi-upsf-growing-mixed-log-gram/) | `ozi-upsf-growing-mixed-log-gram-v1` | B-Tier; strict portable C17 five-row full-rank and six-row formal-log determinant certificates passed; Baker step is mathematical, Windows/HIP and repository admission pending |
| [OZI/UPSF Schur-growth certificate](ozi-upsf-schur-growth-certificate/) | `ozi-upsf-schur-growth-certificate-v1` | B-Tier; strict portable C17 five-to-six-row Schur residual, leverage and determinant-recurrence tests passed; actual receiver, Windows/HIP and repository admission pending |
| [OZI/UPSF block Schur and receiver quotient](ozi-upsf-block-schur-receiver/) | `ozi-upsf-block-schur-receiver-v1` | B-Tier; strict portable C17 block residual, scaled range projector and kernel-equivalent receiver tests passed; actual critical receiver, Windows/HIP and repository admission pending |
| [OZI/UPSF prefix windows and receiver-defect completion](ozi-upsf-prefix-defect-completion/) | `ozi-upsf-prefix-defect-completion-v1` | B-Tier; strict portable C17 prefix Gram/Schur congruence and exact positive defect-channel completion passed; actual prime windows, actual receiver, Windows/HIP and repository admission pending |
| [OZI/UPSF relative defect and clock filtration](ozi-upsf-relative-defect-clock-filtration/) | `ozi-upsf-relative-defect-clock-filtration-v1` | B-Tier; exact rational defect pencils, nested output tail and clock-covariant completion source prepared and statically inspected; compilation, actual receiver, Windows/HIP and repository admission pending |

| [Zeta fractal generators](zeta-fractal-generators/) | `zeta-fractal-generators-v1` | Mathematical specification; native implementation and validation pending |

| [TPC_RH arithmetic fractal renderer](tpc-rh-fractal-renderer/) | `tpc-rh-fractal-renderer-v2.1` | 78 paper-derived endpoints; standalone browser reference; native admission pending |

## Admission path

1. Keep the mathematical operator fixed.
2. Implement the independent CPU evaluator under `logic/` or retain it as an isolated candidate reference until admission.
3. Add exact and adversarial arithmetic tests.
4. Add the plain HIP device evaluator and compare CPU/GPU outputs.
5. Audit exact integer ranges, algebraic sign decisions, binary64 presentation bounds, and strict-boundary behavior.
6. Measure the synchronized 1080 × 1080 frame budget.
7. Only then integrate the candidate into the live catalogue or publish a new immutable runner freeze.
