AMENDMENT=QFT_TIMELINE_PRERENDER_v0_3_5
PACKAGE=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_26
SCOPE=main native runner;QFT fields442..476;finite Adaptive/Echo time fields
SOURCE_STATUS=prepared;PORTABLE_QFT_TESTS_PASS
COMPILE_AND_NATIVE_RUNTIME=NATIVE_WINDOWS_PENDING

CONTROLS:
F8=Prerender / Cancel / Clear cache
F9=Max/Responsive render profile;separate visible profile button
BUTTON_LOCATION=fifth control in the existing Time/Play/Step/Reset row
P_AND_V=existing next-field aliases retained
SPACE=existing play/pause
SPACE_DURING_BUILD=toggle queued playback;preparation continues
TIME_SLIDER=exact requested elapsed time
RATE_SLIDER=field-time units per wall-clock second
SHOWN_TIME=actual timestamp of the displayed frame

PRERENDER_TO_PLAY:
START=Prerender enables time mode,rewinds cursor to0,and prepares[0,H]
READY=display the prepared t=0 frame
NEXT_PLAY=immediately reuse the ready cache and start playback from0
PLAY_WHILE_BUILDING=queue automatic cached playback after the last frame completes
SECOND_PLAY_WHILE_BUILDING=remove only the queued playback request;continue preparation
CANCEL_OR_SCENE_EDIT=clear queued playback and invalidate the interrupted build
CPU_RESTART=retain queued playback across an internal GPU-to-CPU sequence restart
REPLAY=Play at H rewinds to0 and starts again
AUTOMATIC_LOOP=none;playback stops at H

TIME_SAMPLES:
H=120 seconds (native QFT elapsed-time mode); static N*dt remains independent
K=actual planned cache count
t_0=0
t_(K-1)=H
t_i=H*i/(K-1),0<i<K-1
INTERVAL=[0,H];both endpoints included;no cyclic wrap
MODEL=each pixel independently restarts from z0=label,m0=label-anchor
STEP_PLAN=existing host-double full-kick/fractional-kick composition
BOUNDARY_ARITHMETIC=existing v0.3.1 represented-grid and shared-memory arithmetic
TRAJECTORY_OVERLAYS=absent

STORAGE:
CONTAINER=separate AudioFrameCache<Frame> instance
FRAME_LIMIT=128
PIXEL_BUDGET=256*1024*1024 bytes
K=min(128,floor(PIXEL_BUDGET/(4*canvas_width*canvas_height)))
MINIMUM_COUNT=2
RETAINED_PIXELS=full-resolution BGRA
ACTUAL_CAPACITY=validated again at insertion
BUDGET_SCOPE=retained cached pixels;worker scratch,frame metadata and displayed snapshots are additional
EXAMPLE_1920x1080=8294400 bytes/frame;up to32 frames
EXAMPLE_3840x2160=33177600 bytes/frame;up to8 frames
TRADEOFF=higher canvas resolution reduces the number of cached times under the same pixel budget
FRAME_SPACING=H/(K-1)
NO_FPS_GUARANTEE=render and presentation rates depend on the selected field and device

SCHEDULING:
WORKER=existing main renderer worker
FRAME_JOBS=one at a time
JOB=immutable State snapshot;singlePass=true;qftTimePreview=false;samples=1
CPU=existing parallel double row rendering within the frame
CPU_PROFILE=Responsive preserves previous budgets;Max uses available logical workers capped256 or the explicit thread limit
PROFILE_SNAPSHOT=current frame job retains its captured profile;next job uses the selected profile
PROFILE_TOGGLE=retains the timeline cache and queued playback
GPU=existing automatically admitted QFT compute path when available
SENSITIVITY=CPU double
BACKEND_LATCH=one actual numerical backend for the completed cache
GPU_TO_CPU_FALLBACK=discard partial cache and restart on CPU;retain queued playback
NEW_FRAME_WORKER_POOL=none
GPU_RESIDENT_TIMELINE_TEXTURES=none;timeline pixels retained in RAM
CANCELLATION=existing generation invalidation;stale or incomplete results rejected
PUBLICATION=only matching full-resolution slot completions enter the cache

PLAYBACK_AND_EXACT_OUTPUT:
PLAYING=wall clock chooses a target time;display nearest prepared time
PIXEL_INTERPOLATION=none
PAUSE=freeze target time;reuse only an exact matching frame or render that time directly
SCRUB=exact selected time;off-grid cache approximation is not final output
HORIZON=stop at H;endpoint has an exact cached slot;next Play rewinds to0
BMP=exact frozen time and matching pixels,metadata,.view
HQ=existing immutable export job;exact frozen time and requested output sampling
DISPLAY_LABEL=SHOWN t remains the rendered timestamp even between cached times
RATE_EDIT=cache remains reusable;the current playback rate is retained
UNCACHED_PLAYBACK=Responsive stride4 preview;Max stride1 full resolution

IDENTITY_AND_INVALIDATION:
INCLUDE=field identity,model coefficients,N,dt,memory policy,kick shaping,domain shaping,visual grading,escape policy,camera,dimensions,gain,display exposure,numerical policy
EXCLUDE=playback rate,current cursor,preset label,cancellation generation,render scheduling profile
TIME=separate exact slot timestamp
EDITS=cancel/invalidate incompatible builds or prepared frames
VIEW_LOAD=paused;cache is not serialized
CLEAR=release retained cache and queued playback;displayed shared snapshot may remain until replaced
LEGACY_AUDIO_AND_CIRCLE_CACHE=separate lifecycle
OPTIONAL_WEYL_WORKSPACE=unchanged
VIEW_SCHEMA=version20 retained

VALIDATION:
NATIVE_BUILD_GATE=build.cmd -> --self-test -> --qft-self-test -> legacy GPU tests -> QFT GPU admission
PRERENDER_TEST_ENTRY=existing --qft-self-test conjunction
CURRENT_EVIDENCE=validation/QFT_V034_VALIDATION.txt
HISTORICAL_EVIDENCE=validation/history_qft_v0_3_3/;earlier histories retained
FORMAL_THEOREM_STATUS=not applicable
