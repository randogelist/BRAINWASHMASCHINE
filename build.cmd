@echo off
setlocal EnableExtensions DisableDelayedExpansion
if /i "%~1"=="replay" (
    if "%~2"=="" goto replay_usage
    if not "%~4"=="" goto replay_usage
    set "qft_replay_mark=%~f2"
    set "qft_replay_src=%~dp0."
    if not "%~3"=="" set "qft_replay_src=%~f3"
)
pushd "%~dp0" || exit /b 1
set "qft_cc=%FRAKTAL_CC%"
if not defined qft_cc if exist "C:\msys64\ucrt64\bin\gcc.exe" set "qft_cc=C:\msys64\ucrt64\bin\gcc.exe"
if not defined qft_cc set "qft_cc=gcc.exe"
for %%C in ("%qft_cc%") do if exist "%%~fC" set "PATH=%%~dpC;%PATH%"
if not exist build mkdir build
if not exist build exit /b 1
set "qft_flags=-std=c17 -O2 -Wall -Wextra -Wpedantic -Werror"
set "qft_ui=sliders\inspector.c sliders\inspector_paint.c sliders\inspector_model.c sliders\qft_regime.c sliders\qft_live_controls.c"
set "qft_frontdoor=logic\frontdoor_bigint.c logic\frontdoor_model.c"
if /i "%~1"=="frontdoor" goto frontdoor
if /i "%~1"=="frontdoor-test" goto frontdoor_test
if /i "%~1"=="render-bench" goto render_benchmark
if /i "%~1"=="slider-test" goto slider_test
if /i "%~1"=="sliders" goto sliders
if /i "%~1"=="explorer" goto explorer
if /i "%~1"=="mark-test" goto mark_test
if /i "%~1"=="review-test" goto review_test
if /i "%~1"=="batch-review-test" goto batch_review_test
if /i "%~1"=="viewport-test" goto viewport_test
if /i "%~1"=="control-bench" goto control_benchmark
if /i "%~1"=="replay" goto replay
if /i "%~1"=="trace-report" goto trace_report
if /i "%~1"=="bench" goto benchmark
rem RHO_DYADIC_DISPATCH_BEGIN
if /i "%~1"=="rho" goto rho
if /i "%~1"=="rho-test" goto rho_test
if /i "%~1"=="quantum-test" goto quantum_test
if /i "%~1"=="five-body" goto five_body
if /i "%~1"=="five-body-test" goto five_body_test
if /i "%~1"=="moving-fields-test" goto moving_fields_test
if /i "%~1"=="runner-maps-test" goto runner_maps_test
rem RHO_DYADIC_DISPATCH_END
if /i "%~1"=="test" goto test
"%qft_cc%" %qft_flags% logic\main.c logic\qft_critical_dual.c logic\qft_batch.c -o build\qft_logic.exe
exit /b %errorlevel%
rem RHO_DYADIC_LABELS_BEGIN
:rho
"%qft_cc%" %qft_flags% logic\rho_main.c logic\qft_rho_batch.c -o build\qft_rho.exe
if errorlevel 1 exit /b 1
if "%~2"=="" (
    build\qft_rho.exe
) else (
    build\qft_rho.exe %2 %3 %4 %5 %6
)
exit /b %errorlevel%
:rho_test
"%qft_cc%" %qft_flags% logic\test_rho_dyadic.c logic\qft_rho_batch.c -o build\qft_rho_test.exe
if errorlevel 1 exit /b 1
build\qft_rho_test.exe
exit /b %errorlevel%
rem RHO_DYADIC_LABELS_END
:five_body
"%qft_cc%" %qft_flags% logic\five_body_main.c -o build\qft_five_body.exe
if errorlevel 1 exit /b 1
build\qft_five_body.exe %2 %3
exit /b %errorlevel%
:five_body_test
"%qft_cc%" %qft_flags% logic\test_five_body.c -o build\qft_five_body_test.exe
if errorlevel 1 exit /b 1
build\qft_five_body_test.exe
exit /b %errorlevel%
:runner_maps_test
"%qft_cc%" %qft_flags% logic\test_runner_maps.c -o build\qft_runner_maps_test.exe
if errorlevel 1 exit /b 1
build\qft_runner_maps_test.exe
exit /b %errorlevel%
:moving_fields_test
"%qft_cc%" %qft_flags% logic\test_moving_fields.c -o build\qft_moving_fields_test.exe
if errorlevel 1 exit /b 1
build\qft_moving_fields_test.exe
exit /b %errorlevel%
:quantum_test
"%qft_cc%" %qft_flags% logic\test_quantum_geometry.c -o build\qft_quantum_test.exe
if errorlevel 1 exit /b 1
build\qft_quantum_test.exe
exit /b %errorlevel%
:test
call :frontdoor_test
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test.c logic\qft_critical_dual.c logic\qft_batch.c -o build\qft_logic_test.exe
if errorlevel 1 exit /b 1
build\qft_logic_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_time_loop.c logic\qft_time_loop.c -o build\qft_time_loop_test.exe
if errorlevel 1 exit /b 1
build\qft_time_loop_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_time_kick.c logic\qft_critical_dual.c -o build\qft_time_kick_test.exe
if errorlevel 1 exit /b 1
build\qft_time_kick_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_forced.c logic\qft_critical_dual.c -o build\qft_forced_test.exe
if errorlevel 1 exit /b 1
build\qft_forced_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_halley.c -o build\qft_halley_test.exe
if errorlevel 1 exit /b 1
build\qft_halley_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_sextic.c -o build\qft_sextic_test.exe
if errorlevel 1 exit /b 1
build\qft_sextic_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_escape.c -o build\qft_escape_test.exe
if errorlevel 1 exit /b 1
build\qft_escape_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_fold.c -o build\qft_fold_test.exe
if errorlevel 1 exit /b 1
build\qft_fold_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_cayley.c -o build\qft_cayley_test.exe
if errorlevel 1 exit /b 1
build\qft_cayley_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_twist.c -o build\qft_twist_test.exe
if errorlevel 1 exit /b 1
build\qft_twist_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_carry.c -o build\qft_carry_test.exe
if errorlevel 1 exit /b 1
build\qft_carry_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_logistic.c -o build\qft_logistic_test.exe
if errorlevel 1 exit /b 1
build\qft_logistic_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_talbot.c -o build\qft_talbot_test.exe
if errorlevel 1 exit /b 1
build\qft_talbot_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_ggh.c -o build\qft_ggh_test.exe
if errorlevel 1 exit /b 1
build\qft_ggh_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_qqrh.c -o build\qft_qqrh_test.exe
if errorlevel 1 exit /b 1
build\qft_qqrh_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_wedge_batch.c -o build\qft_wedge_batch_test.exe
if errorlevel 1 exit /b 1
build\qft_wedge_batch_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_packing.c -o build\qft_packing_test.exe
if errorlevel 1 exit /b 1
build\qft_packing_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_golay.c -o build\qft_golay_test.exe
if errorlevel 1 exit /b 1
build\qft_golay_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_baker.c -o build\qft_baker_test.exe
if errorlevel 1 exit /b 1
build\qft_baker_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_sponge.c -o build\qft_sponge_test.exe
if errorlevel 1 exit /b 1
build\qft_sponge_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_admission_orbit.c -o build\qft_admission_orbit_test.exe
if errorlevel 1 exit /b 1
build\qft_admission_orbit_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_admission_shell.c -o build\qft_admission_shell_test.exe
if errorlevel 1 exit /b 1
build\qft_admission_shell_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_dynamic_shear.c -o build\qft_dynamic_shear_test.exe
if errorlevel 1 exit /b 1
build\qft_dynamic_shear_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_dynamic_wave.c -o build\qft_dynamic_wave_test.exe
if errorlevel 1 exit /b 1
build\qft_dynamic_wave_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_dynamic_substitution.c -o build\qft_dynamic_substitution_test.exe
if errorlevel 1 exit /b 1
build\qft_dynamic_substitution_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_seed.c -o build\qft_seed_test.exe
if errorlevel 1 exit /b 1
build\qft_seed_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_seeded_orbits.c -o build\qft_seeded_orbits_test.exe
if errorlevel 1 exit /b 1
build\qft_seeded_orbits_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\test_seeded_witness.c -o build\qft_seeded_witness_test.exe
if errorlevel 1 exit /b 1
build\qft_seeded_witness_test.exe
if errorlevel 1 exit /b 1
rem RHO_DYADIC_GLOBAL_TEST_BEGIN
call :rho_test
if errorlevel 1 exit /b 1
rem RHO_DYADIC_GLOBAL_TEST_END
call :quantum_test
if errorlevel 1 exit /b 1
call :five_body_test
if errorlevel 1 exit /b 1
call :moving_fields_test
if errorlevel 1 exit /b 1
call :runner_maps_test
exit /b %errorlevel%
:benchmark
if "%~2"=="" goto bench_build
for %%T in (1 2 4 8 16 32 64 128 256) do if "%~2"=="%%T" (
    set "qft_flags=%qft_flags% -DQFT_BATCH_TILE=%%T"
    goto bench_build
)
echo Expected tile size 1, 2, 4, 8, 16, 32, 64, 128 or 256. 1>&2
exit /b 2
:bench_build
call :test 1>&2
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% -DQFT_BENCH_PROFILE -c logic\qft_critical_dual.c -o build\qft_profile.o
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\bench.c logic\qft_critical_dual.c logic\qft_batch.c build\qft_profile.o -o build\qft_bench.exe
if errorlevel 1 exit /b 1
build\qft_bench.exe
exit /b %errorlevel%
:frontdoor
"%qft_cc%" %qft_flags% -municode -Ilogic visual\frontdoor_plot.c visual\frontdoor_render.c %qft_frontdoor% -lshell32 -o build\frontdoor_plot.exe
set "qft_frontdoor_status=%errorlevel%"
popd
exit /b %qft_frontdoor_status%
:frontdoor_test
"%qft_cc%" %qft_flags% logic\test_frontdoor.c %qft_frontdoor% -o build\frontdoor_test.exe
if errorlevel 1 exit /b 1
build\frontdoor_test.exe
exit /b %errorlevel%
:render_benchmark
if not "%~3"=="" (
    echo Usage: build.cmd render-bench [CPU_WORKERS] 1>&2
    exit /b 2
)
if not exist "%SystemRoot%\System32\amdhip64_7.dll" goto missing_hip
if not exist "%SystemRoot%\System32\amd_comgr_3.dll" goto missing_hip
call :test 1>&2
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% visual\bench_render.c visual\bench_cpu.c visual\bench_hip.c visual\bench_hip_compile.c visual\qft_palette.c logic\qft_batch.c logic\qft_critical_dual.c "%SystemRoot%\System32\amdhip64_7.dll" "%SystemRoot%\System32\amd_comgr_3.dll" -o build\qft_render_bench.exe
if errorlevel 1 exit /b 1
build\qft_render_bench.exe %2
exit /b %errorlevel%
:replay
if not exist "%SystemRoot%\System32\amdhip64_7.dll" goto missing_hip
if not exist "%SystemRoot%\System32\amd_comgr_3.dll" goto missing_hip
if not exist "%qft_replay_mark%" (
    echo The snapshot JSON file could not be found. 1>&2
    exit /b 2
)
if not exist "%qft_replay_src%\visual\bench_hip.c" goto replay_usage
"%qft_cc%" %qft_flags% -municode -I"%qft_replay_src%\visual" visual\replay_mark.c "%qft_replay_src%\visual\bench_hip.c" "%qft_replay_src%\visual\bench_hip_compile.c" "%SystemRoot%\System32\amdhip64_7.dll" "%SystemRoot%\System32\amd_comgr_3.dll" -lwindowscodecs -lole32 -luuid -o build\qft_replay.exe
if errorlevel 1 exit /b 1
set "qft_replay_bin=%CD%\build\qft_replay.exe"
pushd "%qft_replay_src%" || exit /b 1
"%qft_replay_bin%" "%qft_replay_mark%"
exit /b %errorlevel%
:replay_usage
echo Usage: build.cmd replay "path\to\snapshot.json" ["path\to\reviewed-source-checkout"] 1>&2
exit /b 2
:missing_hip
echo The GPU targets require the AMD Windows HIP 7 runtime and COMGR 3 compiler DLLs. 1>&2
exit /b 1
:slider_test
"%qft_cc%" %qft_flags% sliders\test_regime.c sliders\qft_regime.c -o build\qft_slider_test.exe
if errorlevel 1 exit /b 1
build\qft_slider_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% sliders\test_inspector.c sliders\inspector_model.c sliders\qft_regime.c sliders\qft_live_controls.c -o build\qft_inspector_test.exe
if errorlevel 1 exit /b 1
build\qft_inspector_test.exe
exit /b %errorlevel%
:sliders
"%qft_cc%" %qft_flags% -municode -mwindows sliders\inspector_main.c %qft_ui% -lcomctl32 -lgdi32 -ldwmapi -o build\qft_sliders.exe
exit /b %errorlevel%
:explorer
if not exist "%SystemRoot%\System32\amdhip64_7.dll" goto missing_hip
if not exist "%SystemRoot%\System32\amd_comgr_3.dll" goto missing_hip
"%qft_cc%" %qft_flags% -municode -mwindows visual\explorer.c visual\live_preview.c visual\preview_trace.c visual\candidate_marks.c visual\review_session.c visual\review_feedback.c visual\bench_hip.c visual\bench_hip_compile.c logic\qft_time_loop.c %qft_ui% "%SystemRoot%\System32\amdhip64_7.dll" "%SystemRoot%\System32\amd_comgr_3.dll" -lcomctl32 -lgdi32 -ldwmapi -lwindowscodecs -lole32 -luuid -lbcrypt -o build\qft_explorer.exe
exit /b %errorlevel%
:mark_test
"%qft_cc%" %qft_flags% visual\test_candidate_marks.c visual\candidate_marks.c -lwindowscodecs -lole32 -luuid -o build\qft_candidate_marks_test.exe
if errorlevel 1 exit /b 1
build\qft_candidate_marks_test.exe
exit /b %errorlevel%
:review_test
"%qft_cc%" %qft_flags% visual\test_review_session.c visual\review_session.c -o build\qft_review_test.exe
if errorlevel 1 exit /b 1
build\qft_review_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% visual\test_review_feedback.c visual\review_feedback.c -lole32 -o build\qft_feedback_test.exe
if errorlevel 1 exit /b 1
build\qft_feedback_test.exe
exit /b %errorlevel%
:batch_review_test
call :explorer
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% -municode visual\test_batch_gui.c -o build\qft_batch_gui_test.exe
if errorlevel 1 exit /b 1
build\qft_batch_gui_test.exe
exit /b %errorlevel%
:viewport_test
if not exist "%SystemRoot%\System32\amdhip64_7.dll" goto missing_hip
if not exist "%SystemRoot%\System32\amd_comgr_3.dll" goto missing_hip
"%qft_cc%" %qft_flags% visual\test_viewport.c visual\bench_hip.c visual\bench_hip_compile.c "%SystemRoot%\System32\amdhip64_7.dll" "%SystemRoot%\System32\amd_comgr_3.dll" -o build\qft_viewport_test.exe
if errorlevel 1 exit /b 1
build\qft_viewport_test.exe
exit /b %errorlevel%
:control_benchmark
if not exist "%SystemRoot%\System32\amdhip64_7.dll" goto missing_hip
if not exist "%SystemRoot%\System32\amd_comgr_3.dll" goto missing_hip
"%qft_cc%" %qft_flags% visual\bench_controls.c visual\bench_hip.c visual\bench_hip_compile.c logic\qft_time_loop.c sliders\inspector_model.c sliders\qft_live_controls.c sliders\qft_regime.c "%SystemRoot%\System32\amdhip64_7.dll" "%SystemRoot%\System32\amd_comgr_3.dll" -o build\qft_control_bench.exe
if errorlevel 1 exit /b 1
build\qft_control_bench.exe %2
exit /b %errorlevel%
:trace_report
set "qft_trace_file=%~2"
if not defined qft_trace_file for /f "delims=" %%F in ('dir /b /a:-d /o:-d "build\preview-*-*.tsv" 2^>nul') do if not defined qft_trace_file set "qft_trace_file=build\%%F"
if not defined qft_trace_file (
    echo No slider trace found. Open the explorer first or pass a session TSV file. 1>&2
    exit /b 2
)
"%qft_cc%" %qft_flags% visual\report_trace.c -o build\qft_report_trace.exe
if errorlevel 1 exit /b 1
build\qft_report_trace.exe "%qft_trace_file%"
exit /b %errorlevel%
