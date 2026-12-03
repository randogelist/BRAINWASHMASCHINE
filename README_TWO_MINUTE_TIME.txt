PACKAGE=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_26
SCOPE=fifteen native QFT phasefield views only
TIME_CURSOR=[0,120] seconds of actual finite-kick model time
STATIC_N=unchanged;static model still performs exactly N kicks
TIMED_MODEL=t=k*dt+h, k full kicks and one fractional kick when h>0
PRERENDER=existing F8 timeline cache, now includes t=0 and t=120
PLAYBACK=existing Space button;rate=1 advances one field second per wall second
CANCELLATION_AND_CPU_GPU_OWNERSHIP=unchanged
NUMERICS=original represented-binary64 time grid and memory law
GPU_ADMISSION=additional long-time step count gate;CPU fallback when >2048
PERFORMANCE=longer time intervals may require substantially more field kicks
COMPILATION=native Windows compile/test delegated to run.cmd
