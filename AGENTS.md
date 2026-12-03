# Native C migration

Use native C and its standard library for host code, tests and tools. Write numerical operators with explicit scalar arithmetic and basic math functions. Keep the CPU implementation independently runnable. Use Windows APIs for platform services such as worker threads and timing.

Use AMD HIP as the GPU computing foundation. Keep the device kernel to plain data, arithmetic and indexing. Put code-object compilation, memory transfers, launch and synchronization at the host/device boundary, using the AMD C interfaces directly. Keep Python, framework wrappers and third-party numerical packages out of the computation.

Keep the evaluator in `logic/` independent of device, rendering and control state. The default build enables only `logic/`. The explicit render benchmark may compute offscreen frames. Keep slider input, display windows and audio off until requested.
