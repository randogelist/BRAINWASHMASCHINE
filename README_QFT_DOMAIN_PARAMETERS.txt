PACKAGE=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_26
AMENDMENT=QFT_DOMAIN_PARAMETERS_v0_3_25
SCOPE=family26 finite QFT phase-field initial-coordinate controls

ACCESS:
BUTTON=parameter-page button
KEY=G
PAGE_CYCLE=Dynamics params -> Kick params -> Operator params -> Domain params -> Visual params
TIME_AND_RATE=remain visible on every page
AUDIO_MODULATION=Shift-click any enabled domain slider; existing sound-input mapping applies

PARAMETERS:
DOMAIN_ROTATION=[-pi,pi] radians
DOMAIN_SCALE=[0.25,4]
DOMAIN_ASPECT=[0.25,4]
DOMAIN_SHEAR=[-2,2]
RADIAL_POWER=[0.25,3]
ANGULAR_TWIST=[-8,8]

MAP:
u=pixel-anchor
x'=aspect*Re(u)+shear*Im(u)
y'=Im(u)/aspect
v=scale*exp(i*rotation)*(x'+i*y')
r=abs(v)
w=0 when r=0; otherwise (v/r)*r^radial_power*exp(i*angular_twist*log(1+r))
z_initial=anchor+w
m_initial=z_initial-anchor

NEUTRAL:
VALUES={rotation=0,scale=1,aspect=1,shear=0,radial_power=1,angular_twist=0}
CONTRACT=explicit early return preserves the historical pixel label exactly
DEFAULT_PIXELS=unchanged relative to v0.3.24 across all15 QFT views and static/timed regression scenes

EXECUTION:
NEUTRAL=existing admitted D3D11 path remains eligible
NON_NEUTRAL=CPU binary64; no approximate GPU reinterpretation
DYNAMICS=the existing finite kick law acts on the transformed initial coordinate
PRERENDER=all six parameters participate in scene identity and stale-frame rejection
PRESETS=preserve the six current domain values
EXPORT=metadata records all six values and the domain law

PERSISTENCE:
INTRODUCED_FORMAT=FRAKTALFAKTUR_VIEW 23
CURRENT_FORMAT=FRAKTALFAKTUR_VIEW 24
MATH_REVISION=5
SCHEMA_REVISION=6
FIELDS={domain_rotation,domain_scale,domain_aspect,domain_shear,radial_power,angular_twist}
MIGRATION=versions19,20,21,22 receive the neutral domain values; version23 receives neutral operator channels
VALIDATION=VALIDATION_QFT_DOMAIN_PARAMETERS.txt
