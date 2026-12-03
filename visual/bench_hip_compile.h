#ifndef QFT_BENCH_HIP_COMPILE_H
#define QFT_BENCH_HIP_COMPILE_H

#include <stddef.h>

/* Compile one kernel using the AMD Windows driver. The caller frees *elf. */
int qft_compile_amdgpu(const char *source_name,const char *source,size_t source_size,
                       const char *arch,void **elf,size_t *elf_size);
#endif
