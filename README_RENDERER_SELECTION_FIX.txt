PACKAGE=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_23
AMENDMENT=RENDERER_SELECTION_STABILITY

OBSERVED_FAILURE:
A QFT renderer from 447..456 could expose the original five hard-coded field buttons.
Using a field button or V/P could redirect the active renderer to 442..446.
A stale audio prerender state also had no final family/generation restoration guard.

FIX:
QFT_UI_BANK_1=generations1..5; catalogue442..446
QFT_UI_BANK_2=generations6..10; catalogue447..451
QFT_UI_BANK_3=generations11..15; catalogue452..456
FIELD_BUTTONS=labels and targets derive from the active bank
V_OR_P=cycles only inside the active bank
DIRECT_CATALOGUE_SELECTION=unchanged
AUDIO_CACHE_RESTORE=requires current,base,and cached frame family/generation identity

UNCHANGED:
CATALOGUE_COUNT=456
QFT_MAPS=unchanged
QFT_GR_DIAGNOSTICS=unchanged
TIME_CURSOR_AND_PRERENDER=unchanged
VISUAL_PARAMETERS=unchanged
AUDIO_ANALYSIS_AND_EFFECTS=unchanged
GPU_ADMISSION=unchanged
VIEW_SCHEMA=unchanged
