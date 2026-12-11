# Portable compile report

**Date:** 2026-12-11  
**Scope:** static/native C17 CPU reference in the assistant workspace  
**Target admission status:** not yet compiled on the user’s Windows host; no HIP equivalence or 2.50 ms synchronized frame certification

## Commands

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test.c -lm -o test
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror notebook.c -lm -o notebook
./test
./notebook output/ozi_upfs_common_clock_1080.bmp output/ozi_upfs_common_clock_1080.tsv
```

## Result

```text
PASS qft_torus_clock: closed form, mass, symmetry, delta launch, schedule
COMPLETE OZI_UPSF_COMMON_CLOCK_NOTEBOOK
SIZE=1080x1080
B_MAX=6.9847163201182658
INITIAL_PEAK=1080
FINAL_RANGE=[0.99814986123959293,1.0018535681186282]
MAX_MASS_ERROR=7.283e-14
```

The observed portable render completed in approximately `0.13 s` and used under `1 MiB` resident memory. This is a CPU notebook-generation measurement, not the repository’s synchronized AMD HIP frame benchmark.
