QG_TEN_GEOMETRY_INTEGRATION_READY_v0_2_1
MODE=B_TIER_DERIVATION
ROOT=QG_TEN_GEOMETRY_INTEGRATION_READY
SOURCE_RENDERER=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_29
ALGEBRA=UNCHANGED
RENDERER_MODIFICATIONS=NONE
A_TIER=NOT_CLAIMED

FIX=MSYS2_RUNTIME_DLL_DISCOVERY_AND_STATIC_CXX_LINK
DETAILS:
- run.cmd puts the detected compiler bin directory on PATH before launching.
- run.cmd prefers static C++ linkage, with dynamic fallback under corrected PATH.
- Versioned executable names bypass any previously cached DLL-dependent builds.
- install.cmd optionally installs missing MSYS2 UCRT64 GCC/C++ runtime dependencies.

RUN (CMD.EXE):
cd /d "%USERPROFILE%\Downloads" && tar -xf "QG_TEN_GEOMETRY_INTEGRATION_READY_v0_2_1.zip" && call "QG_TEN_GEOMETRY_INTEGRATION_READY_v0_2_1\run.cmd"

INSTALL DEPENDENCIES (IF NECESSARY):
cd /d "%USERPROFILE%\Downloads" && call "QG_TEN_GEOMETRY_INTEGRATION_READY_v0_2_1\install.cmd" && call "QG_TEN_GEOMETRY_INTEGRATION_READY_v0_2_1\run.cmd"

This is a mathematical reference/test package, NOT a visual renderer update.
The Windows native build remains unverified until run.cmd is executed there.
