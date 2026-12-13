# B-Tier candidates

This directory contains analytical candidates that are reduced far enough to define a native arithmetic contract, but are not yet admitted into the active `logic/` evaluator.

A candidate may contain a derivation, a machine-readable manifest, and a reference implementation. Publication here means **B-Tier/on-paper closure only**. It does not mean that the source has compiled, passed the CPU/HIP equivalence suite, met the 2.50 ms frame budget, or earned an immutable `freeze_*` runner branch.

## Candidates

| Candidate | Operator revision | Status |
|---|---|---|
| [Dyadic proper-time relativistic oscillator](rho-dyadic-proper-time-binomial-kernel/) | `rho-dyadic-proper-time-binomial-kernel-v1` | B-Tier; reference kernel prepared; uncompiled |

| [Zeta fractal generators](zeta-fractal-generators/) | `zeta-fractal-generators-v1` | Mathematical specification; native implementation and validation pending |

| [TPC_RH arithmetic fractal renderer](tpc-rh-fractal-renderer/) | `tpc-rh-fractal-renderer-v2.1` | 78 paper-derived endpoints; standalone browser reference; native admission pending |

## Admission path

1. Keep the mathematical operator fixed.
2. Implement the independent CPU evaluator under `logic/`.
3. Add exact and adversarial arithmetic tests.
4. Add the plain HIP device evaluator and compare CPU/GPU outputs.
5. Audit binary64 range and strict-boundary behavior.
6. Measure the synchronized 1080 × 1080 frame budget.
7. Only then integrate the candidate into the live catalogue or publish a new immutable runner freeze.
