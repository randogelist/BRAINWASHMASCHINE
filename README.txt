PACKAGE=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_34
BASE=FRAKTALFAKTUR_CLOWN_441_v1_0_0 + QFT_STRUCTURE_v0_1_0
PLATFORM=Windows x64; native C/C++17; optional D3D11 compute
PYTHON_RUNTIME=not required
LEAN_RUNTIME=not required

START:
cd /d "%USERPROFILE%\Downloads" && tar -xf "FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_34.zip" && call "FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_34\run.cmd" --renderer qft_phaseflow

DEFAULT=main native catalogue; first QFT entry selected
DIRECT_PHASEFLOW=run_phaseflow.cmd
OPTIONAL_WEYL_WORKSPACE=run_qft_workspace.cmd
COMPILER_DEFAULT=C:\msys64\ucrt64\bin\g++.exe
COMPILER_OVERRIDE=set "FRAKTAL_CXX=C:\path\to\native\g++.exe"
FIRST_RUN=compile, mathematical checks, GPU checks, launch
SUBSEQUENT_RUN=validated source/compiler/executable cache reuse
FORCE_REBUILD=build.cmd
BUILD_DIAGNOSTIC=build.log
QFT_GPU_REJECTION=reported; complete CPU renderer remains available

RENDER_PROFILE:
DEFAULT=Max from bundled performance.cfg; full-resolution jobs and full bounded CPU budget
F9=toggle Max/Responsive for the current session
VISIBLE_CONTROL=profile button in the catalogue,main renderer,and optional QFT workspace
STARTUP_CONFIG=performance.cfg;max_render=on(default packaged profile)|off
STARTUP_CLI=--responsive-render|--max-render;explicit CLI overrides the configuration file
MAX_LIVE=full-resolution render jobs;all active logical processors across Windows processor groups,capped256
EXPLICIT_THREADS=threads=1..256 or --threads 1..256 remains the worker limit
MAX_PROCESS_POLICY=ABOVE_NORMAL process/thread priority;ideal-processor distribution without hard affinity
MAX_GPU=larger D3D11 row batches;parallel RH/QFT shader admission during background preparation
MAX_QFT_DYNAMICS=particle evolution uses the full useful CPU budget;Responsive retains the historical eight-worker cap
MAX_BATCH=up to32 independent prerender jobs and256MiB bounded in-flight frame storage;inner budgets partition the same CPU total
MAX_DURING_SHADER_COMPILATION=full configured Max CPU budget retained
CURRENT_JOB=keeps its captured profile;subsequent jobs use the selected profile
PREPARED_CACHES=retained across profile toggles
CIRCULAR_BATCH_BUDGET=selected when the next batch starts;active batch retained
PERSISTENCE=F9 changes the session only;edit performance.cfg for the next startup
PRESERVED=mathematical settings,export quality,GPU admission,precision repair,and backend fallback
PROFILE_DETAILS=README_PERFORMANCE_SETTINGS.txt

NATIVE_AMENDMENT:
CATALOGUE_COUNT=486
LEGACY_PREFIX=entries1..441; identities and mathematics retained
442=qft_phaseflow; finite Adaptive/Echo portrait
443=qft_poles; projective-pole proximity
444=qft_memory; finite-memory magnitude/phase coloring
445=qft_memory_lag; memory phase relative to decoded state
446=qft_sensitivity; finite-time real2/real4 sensitivity
447=qft_winding; finite orbital winding
448=qft_memory_torque; echo-memory torque
449=qft_interference; kick interference
450=qft_recurrence; four-kick recurrence
451=qft_action; finite path action
452=qft_graviton_shear; bounded spin-2 Wirtinger shear
453=qft_tidal_energy; bounded tidal energy proxy
454=qft_quantum_metric_lock; spin-2 radial-frame phase lock
455=qft_memory_curvature; spin-2 memory-frame coupling
456=qft_polarization_transport; successive spin-2 coherence
457=qft_pullback_metric_shear; normalized pullback STF channel
458=qft_metric_trace_perturbation; pullback metric trace defect
459=qft_oriented_area_defect; local oriented area defect
460=qft_fierz_pauli_density; finite quadratic spin-2 density
461=qft_tt_radiation_projection; finite TT step projection
462=qft_helicity_current; discrete helicity current
463=qft_covariant_helicity_drift; radial-frame helicity drift
464=qft_tt_wave_residual; second finite TT difference
465=qft_memory_geometry_slip; radial-memory frame separation
466=qft_bkqr_q_dressing; finite q-product response
467=qft_qg_jacobian_coherence; normalized Jacobian Bloch coherence
468=qft_qg_bloch_polar_defect; Bloch polar displacement
469=qft_qg_fubini_study_speed; consecutive CP1 infidelity
470=qft_qg_pancharatnam_transport; normalized overlap transport
471=qft_qg_bargmann_curvature; gauge-invariant triangle phase
472=qft_qg_clock_sync_defect; spin-2 phase graph defect
473=qft_qg_clock_visibility_loss; complementary clock visibility
474=qft_qg_clock_holonomy; relative phase holonomy
475=qft_qg_memory_fidelity_defect; radial-memory CP1 mismatch
476=qft_qg_bloch_geodesic_acceleration; second Bloch finite difference
477=qft_qg_berry_plaquette; signed spatial Berry plaquette
478=qft_qg_fisher_curvature; Fisher signed/unsigned area
479=qft_qg_spin2_caustic_vortex; rank-loss and optional loop winding
480=qft_qg_projective_monodromy; temporal closed projective holonomy
481=qft_qg_memory_torsion; genuine post-update memory area
482=qft_qg_nonabelian_curvature; su2 commutator direction
483=qft_qg_palatini_cubic_chirality; Bargmann triple chirality
484=qft_qg_triple_clock_frustration; three-phase graph defect
485=qft_qg_retarded_spin2_resonance; causal forced spin2 response
486=qft_qg_spectral_scale_excision; real-axis cubic scale response
PANES=Adaptive(left),Echo(right)
PARTICLE_CLOUDS=removed
TRAJECTORY_LINES=removed
SELECTED_POINT_OVERLAYS=removed from phaseflow
LIVE_PROBE_SIMULATION=removed from visualizer execution
FINITE_FIELD=each pixel starts its own deterministic (z,m)
CAMERA_CHANGES=change the sampled initial-label plane
STATIC_MODE=original N-kick portrait; unchanged by stored time/rate
TIME_MODE=finite field at t in [0,120s]; full dt kicks plus one fractional kick
N_CHANGE=changes static depth; timed cursor retains 120s

TIME_EVOLUTION:
T=toggle Time ON/OFF; cursor resets to0
SPACE=play/pause; automatically enables time mode from t0
F7=advance cursor by dt; automatically enables time mode
RESET_TIME=Reset t=0 button
TIME_SLIDER=scrub arbitrary t in [0,120s]
RATE_SLIDER=field-time units per wall-clock second
HORIZON=playback stops at 120s; next Play rewinds to0 and restarts
TIME_OFF=restores stored static kick convention
FRAME_LABEL=SHOWN t reports rendered frame time
PLAYBACK_LIVE=Responsive uses coalesced stride4 previews;Max uses full resolution;pause/horizon requests full resolution
PLAYBACK_CACHED=nearest complete full-resolution timeline frame; SHOWN t identifies its actual time
EDIT_POLICY=coefficient/preset/export/view-file/catalogue actions pause playback
EXPORT=paused immutable timestamp; BMP/HQ and metadata use the same state
VIEW_LOAD=paused; old version19 views become static t0/rate1
TIME_CONTRACT=QFT_TIME_EVOLUTION.txt

QFT_PRERENDER:
F8=Prerender / Cancel / Clear cache; fifth button in the existing timeline row
PRERENDER_START=rewind cursor to0;prepare the complete interval[0,120s]
PLAY_AFTER_READY=immediately reuse the prepared frame at0 and begin cached playback
PLAY_DURING_BUILD=queue automatic cached playback after completion;preparation continues
SECOND_PLAY_DURING_BUILD=remove queued playback;preparation continues
QUEUE_CANCEL=actual cancellation or scene edit clears queued playback
CACHE_SCOPE=main QFT fields442..486; deterministic time samples over [0,120s]
CACHE_LIMIT=up to128 full-resolution RAM frames within256MiB of retained pixel storage
CACHE_COUNT=min(128,floor(256MiB/(4*canvas_width*canvas_height)));at least2 required
CACHE_EXAMPLES=1920x1080:32 frames;3840x2160:8 frames
SCHEDULING=one immutable full-resolution frame job at a time; existing worker and CPU row parallelism
BACKENDS=automatic admitted QFT GPU or CPU double; sensitivity CPU double
BACKEND_LATCH=one numerical backend per completed cache; GPU fallback restarts the build on CPU and retains queued playback
PAUSE_SCRUB_EXPORT=exact requested timestamp; off-grid times render directly
RATE_CHANGE=reuses compatible cached pixels; current rate retained
DEPENDENCY_CHANGE=cancel/invalidate cache on field,coefficient,camera,dimensions or baked-paint change
PRERENDER_CONTRACT=README_QFT_PRERENDER.txt

MAIN_RUNNER_CONTROLS:
SLIDERS={epsilon,q,N,anchor_Re,anchor_Im,rho,escape_radius,dt,gain,memory_time}
PRESETS=native preset buttons
LEFT_DRAG=pan
MOUSE_WHEEL=zoom
RIGHT_CLICK=field readout; no orbit trace
R=reset camera
H=help and formulas
V_OR_P=next QFT field
F8=QFT timeline prerender/cancel/clear
F9=Max/Responsive render profile
TAB=return to main catalogue
S=save BMP
CTRL_S=save .view
CTRL_O=load .view
F11=fullscreen
HQ_EXPORT=native image-export path
VIEW_FORMAT=dedicated version20 for phaseflow; version19 migration; legacy versions preserved

PHASEFLOW_MATHEMATICS:
r=sqrt(1-q)
b=sqrt(q)/sqrt(1-q^2)
F(z,g,eta,q)=(z+eta*r*g-eta*b*conjugate(g)*z^2)/(1-eta*conjugate(g)*z/r)
ADAPTIVE:g=z-anchor
ECHO:m_next=rho*m+(1-rho)*(z-anchor);g=m_next
INITIAL_MEMORY=m0=z0-anchor
DEFAULT_KICK=eta=epsilon
SCALED_KICK_OPTION=eta=epsilon*dt
CONTINUOUS_MEMORY_OPTION=rho=exp(-dt/Tmemory) when scaled kick or time mode selected
DEFAULT_MEMORY=per-step rho
TIME_KICKS=eta_full=epsilon*dt;eta_partial=epsilon*h
TIME_PARTIAL_MEMORY=rho^(h/dt),or exp(-h/Tmemory)
ESCAPE=radius R; pole guard retained
SENSITIVITY=finite-difference real2/real4; static /N,time /t; t0=0
TINY_POSITIVE_TIME_SENSITIVITY=masked below 1e-6*max(1,dt)

RENDERING:
CPU=parallel double reference
GPU=D3D11 FP32 finite-field evaluation for admitted views
GPU_ADMISSION=CPU comparison and coordinate-precision gates
SENSITIVITY=CPU double
HQ_SUPERSAMPLING=CPU double reference
THREAD_BUDGET=main worker partition propagated into phaseflow renderer
PIXELS=phaseflow field plus panel divider; no trajectory overlay

OPTIONAL_QFT_WORKSPACE:
WEYL=32-shell shared-propagator model retained
PHASE=static finite fields; N+1 changes iteration depth
PARAMETERS=.qft compatibility retained; old trails setting accepted but ignored
EXPORT_PHASE=selected finite endpoints CSV; no particle-history CSV

CURRENT_DOCUMENTATION={README_PERFORMANCE_SETTINGS.txt,README_QFT_PRERENDER.txt,QFT_TIME_EVOLUTION.txt,QFT_MAIN_AMENDMENT.txt,QFT_MODELS.txt,QFT_SOURCE_MAP.txt,README_QFT_GRAVITY_FIVE.txt}
CURRENT_VALIDATION=QFT_VALIDATION.txt; VALIDATION_QFT_GRAVITY_FIVE.txt
CURRENT_EVIDENCE_SCOPE=PORTABLE_CXX17_QFT_AND_CLASSIC_TESTS_PASS; native Windows compile and D3D runtime pending run.cmd
HISTORICAL_QFT_VALIDATION=validation\history_qft_v0_1_0\
LEGACY_DOCUMENTATION=README_CLOWN441_BASE.txt and inherited README_* files
QFT_TESTS=run_qft_tests.cmd
CATALOGUE_CHECK=workflow_check.cmd --allow-append
SCOPE=finite numerical visualizer; no continuum-QFT or Lean closure claim

V0_2_1_FIX=legacy extra-test catalogue assertion441 ->446 plus identity admission
HOTFIX_DETAILS=QFT_HOTFIX_v0_2_1.txt
V0_2_0_VALIDATION=validation\history_qft_v0_2_0\
V0_2_1_VALIDATION=validation\history_qft_v0_2_1\
V0_3_0_VALIDATION=validation\history_qft_v0_3_0\
V0_3_1_VALIDATION=validation\history_qft_v0_3_1\
V0_3_1_FIX=compiler-contraction-safe time boundaries and shared QFT arithmetic
HOTFIX_TIME_DETAILS=QFT_HOTFIX_v0_3_1.txt
V0_3_2_AMENDMENT=bounded QFT timeline prerender in the existing main runner
V0_3_2_VALIDATION=validation\history_qft_v0_3_2\
V0_3_3_FIX=prerender rewinds to0;Play queues during preparation;repeat Play restarts from0
V0_3_3_VALIDATION=validation\history_qft_v0_3_3\
V0_3_4_AMENDMENT=Max/Responsive render profile;startup configuration and session toggle

VISUAL_SONIFICATION_v0_3_6:
CONTROL=Sound: ON/OFF [F10], all native catalogue/renderer/QFT views; ON by default; F6 test
SOURCE=displayed renderer image pixels; UI only; no additional renderer passes
MEASUREMENT=32x18 normalized RGB samples, RMS frame difference, weighted spatial centroid
AUDIO=Windows stereo PCM output; perceptual intensity -> volume, color/brightness -> pentatonic pitch, change centroid -> stereo pan
SILENCE=first image silent; near-identical images silent; no new image event fades naturally to silence
PLAYBACK=QFT cached frames evaluated only when displayed; existing F8 cache and Space timeline untouched
GPU_CACHE=small frame fingerprints recorded before optional pixel release; no GPU readback added
AUDIO_INPUT=Audio [U] remains the independent WASAPI loopback feature; simultaneous use can create acoustic feedback
EXIT=audio output thread stopped; no timers, new render jobs, or changes to mathematical models
VERIFICATION=portable numeric checks passed; matching native Windows compile/audio execution pending run.cmd
DETAILS=README_VISUAL_SOUND.txt

VISUAL_SOUND_FIX_v0_3_7:
STATUS=ON_BY_DEFAULT + AUDIBLE_STARTUP_CONFIRMATION + F6_TEST_TONE
SENSITIVITY=48x27 RGB; SOUND_THRESHOLD=0.0006_NORMALIZED_RMS
UNCHANGED_FRAME=SILENT; FIRST_FRAME=BASELINE_NOT_TEST_TONE_CANCEL
BACKEND_FAILURE=VISIBLE_ERROR_NOTICE

VISUAL_SOUND_MICRO_v0_3_14:
CONTROL=Sound FX -> Local 24: Cell Voices / Hotspot Bias / Edge Spark / Pitch Spread
SONIFICATION=8x3 independent localized stereo voices; rising contour transients
ZERO_CELL_VOICES=IDENTICAL_TO_v0_3_13_AUDIO_ANALYSIS
RENDER_AND_QFT_STATE=UNCHANGED
DOCUMENTATION=README_VISUAL_SOUND_LOCAL24.txt

VISUAL_SOUND_PRECISION144_v0_3_15:
Sound FX -> Detail adds 144 fine-scale detectors, per-tile motion pitch,
sharper localized attacks, and flow-based pan for the existing 24 voices.
README_VISUAL_SOUND_PRECISION144.txt contains controls and constraints.


QFT_GRAVITY_FIVE_v0_3_21:
CATALOGUE=452..456; family26 generations11..15
SOURCE=src/qft_gravity_five.hpp
TESTS=tests/qft_gravity_tests.hpp
STRUCTURE=complex anti-holomorphic derivative dF/dconj(z), the planar symmetric trace-free Jacobian component
NORMALIZATION=gamma=(dF/dconj(z))/(1+|dF/dz|+|dF/dconj(z)|)
FIELDS={spin-2 shear,tidal energy proxy,quantum-metric lock,memory-curvature coupling,polarization transport}
EXECUTION=CPU binary64; existing map,time,prerender,sound,export and render-profile infrastructure
PHYSICAL_STATUS=linearized-gravity-inspired finite-map diagnostics; no Einstein-equation, quantum-gravity or physical-graviton claim
DETAILS=README_QFT_GRAVITY_FIVE.txt
VALIDATION=VALIDATION_QFT_GRAVITY_FIVE.txt


QFT_VISUAL_PARAMETERS_v0_3_22:
CONTROL_PAGE=Visual params button or G
PARAMETERS={Hue cycles,Hue rotation,Saturation,Value gamma,Black point,White point}
SCOPE=post-render QFT phase-field grading only
DEFAULTS=exact byte-preserving no-op
PRERENDER=visual values are part of the immutable scene/cache identity
VIEW_FORMAT_INTRODUCED=FRAKTALFAKTUR_VIEW 21; schema revision 3
CURRENT_VIEW_FORMAT=FRAKTALFAKTUR_VIEW 26; schema revision 6; v25 registers QFT-GR fields and v26 registers quantum-geometry fields
DETAILS=README_QFT_VISUAL_PARAMETERS.txt


RENDERER_SELECTION_FIX_v0_3_23:
QFT_BANKS={442..446,447..451,452..456}; field buttons and V/P cycle only inside the active five-entry bank
NEW_QFT_ENTRIES=no longer fall back to generations1..5 when their field controls are used
CACHE_GUARD=audio prerender playback cannot restore a frame from a different family/generation
CATALOGUE_AND_RENDERER_COUNT=unchanged at456
MATHEMATICAL_MAP_CHANGE=none
DETAILS=README_RENDERER_SELECTION_FIX.txt


QFT_KICK_PARAMETERS_v0_3_24:
CONTROL_PAGE=G cycles Dynamics params -> Kick params -> Operator params -> Domain params -> Visual params
PARAMETERS={Drive phase,Linear kick gain,Quadratic kick gain,Pole coupling gain,Step relaxation,Increment phase}
NEUTRAL={0,1,1,1,1,0}; exact historical arithmetic path and pixel output retained
MAP=rotate the finite drive; independently scale linear,quadratic,and pole terms; apply complex relaxation to the quotient increment
EXECUTION=non-neutral shaping uses CPU binary64; neutral shaping retains the validated GPU path
PRERENDER=all six values are immutable scene/cache identity inputs
VIEW_FORMAT_INTRODUCED=FRAKTALFAKTUR_VIEW 22; math revision3; schema revision4
CURRENT_VIEW_FORMAT=FRAKTALFAKTUR_VIEW 26; math revision7; schema revision6; v19..v25 remain readable
AUDIO_TARGETING=each enabled kick slider remains selectable by the existing visual-sound modulation system
DETAILS=README_QFT_KICK_PARAMETERS.txt

QFT_DOMAIN_PARAMETERS_v0_3_25:
CONTROL_PAGE=G cycles Dynamics params -> Kick params -> Operator params -> Domain params -> Visual params
PARAMETERS={Domain rotation,Domain scale,Domain aspect,Domain shear,Radial power,Angular twist}
NEUTRAL={0,1,1,0,1,0}; exact historical coordinate labels retained
MAP=affine rotate/scale/aspect/shear around anchor, followed by radial power and radius-dependent angular twist
EXECUTION=non-neutral shaping uses CPU binary64; neutral shaping retains the validated GPU path
PRERENDER=all six values are immutable scene/cache identity inputs
INTRODUCED_VIEW_FORMAT=FRAKTALFAKTUR_VIEW 23; CURRENT_VIEW_FORMAT=FRAKTALFAKTUR_VIEW 26; math revision7; schema revision6; v19..v25 remain readable
AUDIO_TARGETING=each enabled domain slider remains selectable by the existing visual-sound modulation system
DETAILS=README_QFT_DOMAIN_PARAMETERS.txt


QFT_OPERATOR_CHANNELS_v0_3_26:
CONTROL_PAGE=G cycles Dynamics params -> Kick params -> Operator params -> Domain params -> Visual params
PARAMETERS={Source gain,Source phase,Cubic gain,Cubic phase,Conjugate gain,Conjugate phase}
MAP=add eta*(S*exp(i*phiS)+C*exp(i*phiC)*z^3+A*exp(i*phiA)*conj(z)) to the finite quotient numerator
NEUTRAL={0,0,0,0,0,0}; zero gains preserve the exact historical quotient branch
EXECUTION=non-neutral channels use CPU binary64; neutral channels retain the validated GPU path
QFT_GR_DIFFERENTIAL=exact dz contribution 3*C*z^2 and dzbar contribution A
PRERENDER=all six values are immutable scene/cache identity inputs
VIEW_FORMAT=FRAKTALFAKTUR_VIEW 24; math revision5; schema revision6; v19..v23 migrate to zero channels
AUDIO_TARGETING=each enabled operator slider remains selectable by the existing visual-sound modulation system
DETAILS=README_QFT_OPERATOR_PARAMETERS.txt

QFT_GRAVITY_TEN_v0_3_27:
CATALOGUE=457..466; family26 generations16..25; total catalogue466
ALGEBRA=exact pullback metric of dF(v)=p*v+s*conj(v), normalized trace/STF/area split, planar Fierz-Pauli quadratic diagnostic, discrete helicity transport, finite BKQR q-product response
FIELDS={pullback metric shear,metric trace perturbation,oriented area defect,Fierz-Pauli density,TT radiation projection,helicity current,covariant helicity drift,TT wave residual,memory-geometry slip,BKQR q-dressing response}
EXECUTION=CPU binary64; existing finite QFT map,parameters,time cursor,prerender,playback,sound,export,and render-profile infrastructure retained
VIEW_FORMAT=FRAKTALFAKTUR_VIEW 25; math revision6; schema revision6; versions19..24 remain readable
REGRESSION=prior QFT generations1..15 exact static/timed pixel parity 30/30 against v0.3.26
PHYSICAL_STATUS=finite-map diagnostics inspired by linearized metric/helicity identities; no Einstein-equation solution,quantization,or physical-graviton claim
DETAILS=README_QFT_GRAVITY_TEN.txt
VALIDATION=VALIDATION_QFT_GRAVITY_TEN.txt
PREVIEW=QFT_GRAVITY_TEN_PREVIEW.png


FULL_SYSTEM_UTILIZATION_v0_3_28:
CPU_TOPOLOGY=processor-group-aware active logical processor discovery; automatic ceiling256
CPU_SCHEDULING=persistent pools use chunked row claims and Max worker ideal-processor hints
GPU_SCHEDULING=Max uses larger compute dispatch batches; RH and isolated QFT shader admission prepare concurrently
QFT_TIME_DYNAMICS=Max trajectory updates scale beyond the prior eight-worker cap
PRERENDER=Max circular/audio batches may run up to32 independent frames within a256MiB in-flight bound
DEFAULT_PROFILE=performance.cfg starts Max with adaptive RH GPU scheduling
NUMERICAL_CHANGE=none; no CPU/GPU mixed pixels; existing precision/admission/fallback contracts retained
DETAILS=README_FULL_SYSTEM_UTILIZATION.txt
VALIDATION=VALIDATION_FULL_SYSTEM_UTILIZATION.txt

QFT_QUANTUM_GEOMETRY_TEN_v0_3_33:
CATALOGUE=467..476; family26 generations26..35; total catalogue486
ALGEBRA=normalized Jacobian-channel CP1 state from dF(v)=p*v+s*conj(v); exact Bloch identity; Fubini-Study infidelity; Pancharatnam links; Bargmann triangle; synchronized spin-2 phase-clock defect and visibility identity; memory-coordinate fidelity; Bloch second difference
FIELDS={Jacobian-channel coherence,Bloch polar defect,Fubini-Study speed,Pancharatnam transport,Bargmann curvature,GR-QM clock defect,clock visibility loss,relative clock holonomy,memory fidelity defect,Bloch geodesic acceleration}
EXECUTION=CPU binary64; existing finite QFT map,all mathematical parameters,time cursor,prerender,playback,sound,export,and Max/Responsive scheduling retained
VIEW_FORMAT=FRAKTALFAKTUR_VIEW 26; math revision7; schema revision6; versions19..25 remain readable
MAP_CHANGE=none for generations1..25; diagnostics are passive observers of the same finite map
PHYSICAL_STATUS=finite-map quantum-geometry and synchronized-clock visual diagnostics; no Einstein equation,quantized graviton,interacting QFT,or physical QM-GR equivalence claim
DETAILS=README_QFT_QUANTUM_GEOMETRY_TEN.txt
DERIVATION=QFT_QUANTUM_GEOMETRY_CROSS_BRANCH_ALGEBRA_B_TIER.txt
VALIDATION=VALIDATION_QFT_QUANTUM_GEOMETRY_TEN.txt
PREVIEW=QFT_QUANTUM_GEOMETRY_TEN_PREVIEW.png


QG_GEOMETRY_NEW_TEN_V0_3_30:
CATALOGUE=477..486; family26 generations36..45; total catalogue486
MATHEMATICS=QG_TEN_GEOMETRY_INTEGRATION_READY_B_TIER; finite-map conditional algebra
NATIVE_SOURCE=src/qft_geometry_new_ten.hpp; src/qg_ten_reference.hpp
NEW_TEST=QFT_GEOMETRY_NEW_TEN_TEST
VIEW_FORMAT=FRAKTALFAKTUR_VIEW 27; math_revision8; schema_revision6; versions19..26 remain readable
BACKEND=CPU binary64 for new fields; no altered GPU eligibility for existing fields
SOURCE_MAP=the existing QFT kick, memory and fractional time plan are preserved
WINDOWS_BUILD_STATUS=run.cmd builds and runs native compiler checks; no local Windows compiler was executed here

QFT_SUBCRITICAL_TEN_v0_3_34:
CATALOGUE=487..496, FAMILY=26, GENERATIONS=46..55
CONTENT=10 explicit finite-map subcriticality thresholds and observables;
        Adaptive/Echo paired images; 120-second time cursor and existing
        prerender/audio controls; CPU binary64 diagnostics.
READ=README_QFT_SUBCRITICAL_TEN.txt, QFT_SUBCRITICAL_TEN_B_TIER.txt
PREVIEW=QFT_SUBCRITICAL_TEN_PREVIEW.png
NOTE=Not a proof of general PDE regularity or physical quantum gravity.
