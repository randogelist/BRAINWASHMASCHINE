FRAKTALFAKTUR - PERSISTENT GPU SHADER CACHE

The existing Direct3D 11 compute shaders are compiled on first use and their
compiled bytecode is saved locally. Subsequent launches can load the bytecode
instead of recompiling the same shader. The device still creates the shader and
the graphics driver may perform its own processing.

Default location:
  %LOCALAPPDATA%\Fraktalfaktur\ShaderCache\v1

The cache identity includes the exact shader source, source name, entry point,
profile, compiler flags, and the installed D3D compiler file identity. Cache
files also contain a payload checksum. If an entry is missing, damaged, rejected
by the device, or the directory is unavailable, the program compiles normally.
Writes are best-effort and use temporary files followed by replacement. To clear
the cache, close the program and delete the v1 directory; it will be recreated.
For a custom already-existing cache directory, set FRAKTAL_SHADER_CACHE_DIR.

Console messages include SHADER_CACHE=COMPILE, HIT, and REJECTED. On a cold
run, COMPILE is expected; on a later run using the same shaders, HIT is
expected. Not all shader families are initialized on every run. The build's
GPU self-test may populate entries before the application opens. A GPU test
may be unavailable on a machine without a compatible Direct3D 11 device.

This improves repeated shader compilation latency only; it does not promise
higher frame rates or accelerate per-pixel computation. The newly introduced
catalogue modes remain CPU-rendered. First-time compilation and Windows GPU
behavior must be verified on the target machine.
