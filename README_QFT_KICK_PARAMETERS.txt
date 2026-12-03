PACKAGE=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_26
AMENDMENT=QFT_KICK_PARAMETERS_v0_3_24
SCOPE=family26 finite QFT phase-field map controls

ACCESS:
BUTTON=parameter-page button
KEY=G
PAGE_CYCLE=Dynamics params -> Kick params -> Operator params -> Domain params -> Visual params
TIME_AND_RATE=remain visible on every page
AUDIO_MODULATION=Shift-click any enabled kick slider; existing sound-input mapping applies

PARAMETERS:
DRIVE_PHASE=[-pi,pi]; g_theta=exp(i*drive_phase)g
LINEAR_KICK_GAIN=[0,2]; scales eta*sqrt(1-q)*g_theta
QUADRATIC_KICK_GAIN=[0,2]; scales eta*sqrt(q)/sqrt(1-q^2)*conj(g_theta)*z^2
POLE_COUPLING_GAIN=[0,2]; scales eta*conj(g_theta)*z/sqrt(1-q) in the denominator
STEP_RELAXATION=[0,2]; magnitude of the quotient increment
INCREMENT_PHASE=[-pi,pi]; rotates the quotient increment

MAP:
r=sqrt(1-q)
b=sqrt(q)/sqrt(1-q^2)
g_theta=exp(i*drive_phase)*g
Q=(z+eta*linear_gain*r*g_theta-eta*quadratic_gain*b*conj(g_theta)*z^2)/(1-eta*pole_gain*conj(g_theta)*z/r)
F=z+step_relaxation*exp(i*increment_phase)*(Q-z)

NEUTRAL:
VALUES={drive_phase=0,linear_gain=1,quadratic_gain=1,pole_gain=1,step_relaxation=1,increment_phase=0}
CONTRACT=an explicit historical arithmetic branch evaluates the original quotient directly
DEFAULT_PIXELS=unchanged relative to v0.3.23 across all15 QFT views and static/timed regression scenes
ZERO_ETA=identity for every valid shaping state

EXECUTION:
NEUTRAL=existing admitted D3D11 path remains eligible
NON_NEUTRAL=CPU binary64; no approximate GPU reinterpretation
QFT_GR=analytic Wirtinger differential includes every shaping parameter
PRERENDER=all six parameters participate in scene identity and stale-frame rejection
PRESETS=preserve the six current shaping values
EXPORT=metadata records all six values and the shaping law

PERSISTENCE:
INTRODUCED_FORMAT=FRAKTALFAKTUR_VIEW 22
CURRENT_FORMAT=FRAKTALFAKTUR_VIEW 24
MATH_REVISION=5
SCHEMA_REVISION=6
FIELDS={drive_phase,linear_gain,quadratic_gain,pole_gain,step_relaxation,increment_phase}
MIGRATION=versions19,20,21 receive neutral kick values; version22 receives neutral domain values; version23 receives neutral operator channels
VALIDATION=VALIDATION_QFT_KICK_PARAMETERS.txt
