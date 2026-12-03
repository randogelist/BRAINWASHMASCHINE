PACKAGE=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_26
AMENDMENT=QFT_VISUAL_PARAMETERS_v0_3_22
SCOPE=family26 finite QFT phase-field visual output

ACCESS:
BUTTON=G cycles Dynamics params / Kick params / Operator params / Domain params / Visual params
KEY=G
DYNAMICS_PAGE=all preexisting QFT map,time,and memory controls
VISUAL_PAGE=six display-only controls; time cursor and playback rate remain visible

PARAMETERS:
HUE_CYCLES=[0.25,8]; multiplies phase hue before wrapping
HUE_ROTATION=[-pi,pi] radians; rotates phase hue
SATURATION=[0,2]; scales HSV saturation
VALUE_GAMMA=[0.25,4]; applies v^gamma after level mapping
BLACK_POINT=[0,0.49]; remaps values at or below this level to zero
WHITE_POINT=[0.51,1]; remaps values at or above this level to one
CONSTRAINT=black point < white point

PIPELINE:
INPUT=native CPU or admitted D3D11 QFT phase-field RGB
ORDER=RGB-to-HSV -> hue cycles/rotation -> saturation -> black/white remap -> value gamma -> RGB
APPLICATION=after field rendering; before background/timeline cache admission
OVERLAYS=divider and diagnostic overlays are applied after grading
NEUTRAL={1,0,1,1,0,1}
NEUTRAL_CONTRACT=exact early return; historical QFT pixel bytes retained
QFT_MAP_CHANGE=none
TIME_LAW_CHANGE=none
SENSITIVITY_CHANGE=none
AUDIO_CHANGE=none

PERSISTENCE:
INTRODUCED_FORMAT=FRAKTALFAKTUR_VIEW 21
CURRENT_FORMAT=FRAKTALFAKTUR_VIEW 24
MATH_REVISION=5
SCHEMA_REVISION=6
FIELDS={color_cycles,color_shift,color_saturation,color_gamma,color_black,color_white}
MIGRATION=versions19 and20 load with neutral grading; version21 loads with neutral kick shaping; version22 loads with neutral domain shaping; version23 loads with neutral operator channels

PRERENDER:
SCENE_KEY=all six visual parameters
EDIT_EFFECT=invalidates an incompatible prepared timeline
PLAYBACK=uses frames prepared with the exact grading state
