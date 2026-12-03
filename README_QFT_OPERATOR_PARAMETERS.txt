PACKAGE=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_26
AMENDMENT=QFT_OPERATOR_CHANNELS_v0_3_26
SCOPE=family26 finite QFT phase-field numerator controls

ACCESS:
BUTTON=parameter-page button
KEY=G
PAGE_CYCLE=Dynamics params -> Kick params -> Operator params -> Domain params -> Visual params
TIME_AND_RATE=remain visible on every page
AUDIO_MODULATION=Shift-click any enabled operator slider; existing sound-input mapping applies

PARAMETERS:
SOURCE_GAIN=[0,1]
SOURCE_PHASE=[-pi,pi]
CUBIC_GAIN=[0,0.5]
CUBIC_PHASE=[-pi,pi]
CONJUGATE_GAIN=[0,1]
CONJUGATE_PHASE=[-pi,pi]

MAP:
r=sqrt(1-q)
b=sqrt(q)/sqrt(1-q^2)
g_theta=exp(i*drive_phase)*g
S=source_gain*exp(i*source_phase)
C=cubic_gain*exp(i*cubic_phase)
A=conjugate_gain*exp(i*conjugate_phase)
operator_channels(z)=S+C*z^3+A*conj(z)
Q=[z+eta*linear_gain*r*g_theta-eta*quadratic_gain*b*conj(g_theta)*z^2+eta*operator_channels(z)]/[1-eta*pole_gain*conj(g_theta)*z/r]
F=z+step_relaxation*exp(i*increment_phase)*(Q-z)

INTERPRETATION:
SOURCE=constant complex forcing channel
CUBIC=holomorphic cubic self-interaction channel
CONJUGATE=anti-holomorphic planar coupling channel
PHASES=orient each complex coefficient independently
STATUS=finite numerical map parameters; no physical-QFT identification is asserted

NEUTRAL:
CANONICAL_VALUES={source_gain=0,source_phase=0,cubic_gain=0,cubic_phase=0,conjugate_gain=0,conjugate_phase=0}
EFFECTIVE_NEUTRALITY=all three gains are zero; phases then have no map effect
CONTRACT=the explicit historical quotient branch is retained when kick shaping is neutral and all three channel gains are zero
DEFAULT_PIXELS=exactly unchanged relative to v0.3.25 across 15 views and static/timed parity fixtures
ZERO_ETA=identity for every valid operator-channel state

EXECUTION:
NEUTRAL=existing admitted D3D11 path remains eligible
NON_NEUTRAL=CPU binary64; no approximate GPU reinterpretation
QFT_GR=analytic Wirtinger differential includes 3*C*z^2 in d/dz and A in d/dconj(z)
PRERENDER=all six parameters participate in scene identity and stale-frame rejection
PRESETS=preserve all six current operator values
EXPORT=metadata records all six values and the channel law

PERSISTENCE:
FORMAT=FRAKTALFAKTUR_VIEW 24
MATH_REVISION=5
SCHEMA_REVISION=6
FIELDS={source_gain,source_phase,cubic_gain,cubic_phase,conjugate_gain,conjugate_phase}
MIGRATION=versions19,20,21,22,23 receive zero gains and zero phases
VALIDATION=VALIDATION_QFT_OPERATOR_PARAMETERS.txt
