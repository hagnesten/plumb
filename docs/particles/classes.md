# Particle module classes

The 121 module classes the Particle Editor knows, generated from its schema with the particle_classes and particle_class MCP tools. Each lists its category, whether the preview simulates it, and its typed parameters.

## C_OP_InstantaneousEmitter

(Instantaneous Emitter, emitter, used by 293 game systems)  Emits a burst of particles at once, optionally after a delay.

Instantaneous Emitter  section emitter  category Emission  simulated in the preview

- m_nMaxEmittedPerFrame  int  typical 100  range 1.000 to 128.000
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_nParticlesToEmit  float input
- m_flInitFromKilledParentParticles  float  typical 1  range 1.000 to 1.000
- m_flStartTime  float input
- m_nSnapshotControlPoint  int  typical 6  range 6.000 to 9.000
- m_flOpStrength  float input
- m_flParentParticleScale  float input

## C_INIT_RandomSequence

(Random Sequence, initializer, used by 179 game systems)  Picks a random sheet sequence for each new particle.

Random Sequence  section initializer  category Sequences and sheets  simulated in the preview

- m_nSequenceMax  int  typical 3  range 1.000 to 63.000
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_nSequenceMin  int  typical 1  range 1.000 to 60.000
- m_bShuffle  bool  typical true
- m_WeightedList  array  typical null null null
- m_bLinear  bool  typical true

## C_INIT_CreateWithinSphereTransform

(Create Within Sphere Transform, initializer, used by 284 game systems)  Places new particles inside a sphere around a control point, with an outward speed.

Create Within Sphere Transform  section initializer  category Position and shape  simulated in the preview

- m_fRadiusMax  float  typical 1  range 0.100 to 750.000
- m_fSpeedMax  float input  typical 1  range 0.650 to 3000.000
- m_vecDistanceBiasAbs  vector  typical 0 0 1
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_fSpeedMin  float input  typical 0.1  range 0.100 to 3000.000
- m_LocalCoordinateSystemSpeedMin  vector  typical 0 0 100
- m_LocalCoordinateSystemSpeedMax  vector  typical 200 200 500
- m_TransformInput  object
- m_bLocalCoords  bool  typical true
- m_vecDistanceBias  vector  typical 1 1 0
- m_fSpeedRandExp  float  typical 0  range 0.000 to 0.750
- m_fRadiusMin  float  typical 100  range 0.100 to 100.000
- m_flOpStartFadeOutTime  float  typical 0.1  range 0.100 to 0.200
- m_flOpEndFadeOutTime  float  typical 0.2  range 0.200 to 1.000
- m_flOpStartFadeInTime  float  typical 0.1  range 0.100 to 0.100
- m_flEndCPGrowthTime  float  typical 2  range 2.000 to 2.000

## C_INIT_InitFloat

(Init Float, initializer, used by 1478 game systems)  Sets a particle attribute such as radius, alpha or lifetime from a number input.

Init Float  section initializer  category Remap and attributes  simulated in the preview

- m_InputValue  float input
- m_nOutputField  int  typical 1  range 1.000 to 40.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_ADD_TO_INITIAL_VALUE, PARTICLE_SET_SCALE_INITIAL_VALUE, PARTICLE_SET_ADD_TO_CURRENT_VALUE, PARTICLE_SET_SCALE_CURRENT_VALUE
- m_Notes  string  typical remap distance to alpha
- m_flOpStrength  float input

## C_INIT_RandomColor

(Random Color, initializer, used by 245 game systems)  Gives each new particle a random color between two tints.

Random Color  section initializer  category Color and alpha  simulated in the preview

- m_ColorMin  color  typical 134 139 142 null
- m_ColorMax  color  typical 200 205 228 null
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flTintPerc  float  typical 0.5  range 0.200 to 0.900
- m_TintMin  color  typical 68 68 68 0
- m_nTintBlendMode  string  typical 4
- m_flUpdateThreshold  float  typical 128  range 128.000 to 256.000
- m_TintMax  color  typical 89 87 81 null
- m_flLightAmplification  float  typical 2  range 2.000 to 2.000
- m_nTintCP  int  typical 4  range 4.000 to 4.000

## C_INIT_RandomYawFlip

(Random Yaw Flip, initializer, used by 94 game systems)  Randomly mirrors the yaw of new particles.

Random Yaw Flip  section initializer  category Rotation  simulated in the preview

- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flPercent  float  typical 0  range 0.000 to 0.000

## C_INIT_InitVec

(Init Vec, initializer, used by 106 game systems)  Sets a particle vector attribute such as color or velocity from a vector input.

Init Vec  section initializer  category Remap and attributes  simulated in the preview

- m_InputValue  vector
- m_nOutputField  int  typical 17  range 0.000 to 32.000
- m_flOpStartFadeOutTime  float  typical 0.5  range 0.500 to 0.500
- m_flOpEndFadeOutTime  float  typical 0.5  range 0.500 to 0.500
- m_bNormalizedOutput  bool  typical true
- m_nSetMethod  enum  typical PARTICLE_SET_ADD_TO_INITIAL_VALUE  options PARTICLE_SET_ADD_TO_INITIAL_VALUE, PARTICLE_SET_SCALE_INITIAL_VALUE
- m_Notes  string  typical FINAL POSITION

## C_INIT_AgeNoise

(Age Noise, initializer, used by 13 game systems)  Starts new particles at a random age so they do not all look the same.

Age Noise  section initializer  category Movement and forces  simulated in the preview

- m_flAgeMin  float  typical 0.1  range 0.100 to 0.250
- m_flAgeMax  float  typical 0.125  range 0.100 to 0.800
- m_flNoiseScaleLoc  float  typical 10  range 5.000 to 10.000
- m_flNoiseScale  float  typical 3  range 3.000 to 3.000

## C_OP_Spin

(Spin, operator, used by 73 game systems)  Spins particles' roll at a rate that can slow down over time.

Spin  section operator  category Rotation  simulated in the preview

- m_nSpinRateDegrees  int  typical 2  range âˆ’1.000 to 180.000
- m_fSpinRateStopTime  float  typical 1  range 0.150 to 10.000
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_nSpinRateMinDegrees  int  typical 1  range 1.000 to 1.000
- m_flOpEndFadeOutTime  float  typical 0.75  range 0.750 to 45.000
- m_flOpStartFadeOutTime  float  typical 0.5  range 0.500 to 0.500

## C_OP_FadeOut

(Fade Out, operator, used by 213 game systems)  Fades alpha out over the end of the particle's life.

Fade Out  section operator  category Color and alpha  simulated in the preview

- m_flFadeOutTimeMin  float  typical 0.5  range 0.015 to 4.500
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flFadeOutTimeMax  float  typical 1  range 0.015 to 5.500
- m_bEaseInAndOut  bool  typical false
- m_bProportional  bool  typical false
- m_flFadeBias  float  typical 0.9  range 0.250 to 0.900

## C_OP_Decay

(Decay, operator, used by 317 game systems)  Removes particles when their lifetime runs out.

Decay  section operator  category Lifetime  simulated in the preview

- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_ON  options PARTICLE_ENDCAP_ENDCAP_ON

## C_OP_InterpolateRadius

(Interpolate Radius, operator, used by 208 game systems)  Scales the radius between two values over a span of the particle's life.

Interpolate Radius  section operator  category Size  simulated in the preview

- m_flStartScale  float  typical 0.5  range 0.000 to 37.500
- m_flEndScale  float  typical 2  range 0.000 to 300.000
- m_flBias  float  typical 0.8  range 0.100 to 1.000
- m_flEndTime  float  typical 6  range 0.060 to 6.000
- m_flStartTime  float  typical 0.5  range 0.030 to 0.900
- m_bEaseInAndOut  bool  typical true

## C_OP_SetFloat

(Set Float, operator, used by 231 game systems)  Sets a number attribute every frame from a number input.

Set Float  section operator  category Remap and attributes  simulated in the preview

- m_InputValue  float input
- m_nOutputField  int  typical 38  range 4.000 to 40.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE, PARTICLE_SET_SCALE_CURRENT_VALUE, PARTICLE_SET_ADD_TO_CURRENT_VALUE, PARTICLE_SET_ADD_TO_INITIAL_VALUE
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_OFF  options PARTICLE_ENDCAP_ENDCAP_OFF
- m_Lerp  float input

## C_OP_SetVec

(Set Vec, operator, used by 28 game systems)  Sets a vector attribute every frame from a vector input.

Set Vec  section operator  category Remap and attributes  simulated in the preview

- m_InputValue  vector
- m_nOutputField  int  typical 0  range 0.000 to 30.000
- m_nSetMethod  enum  typical PARTICLE_SET_ADD_TO_INITIAL_VALUE  options PARTICLE_SET_RAMP_CURRENT_VALUE, PARTICLE_SET_ADD_TO_INITIAL_VALUE, PARTICLE_SET_SCALE_INITIAL_VALUE
- m_Lerp  float input

## C_OP_BasicMovement

(Basic Movement, operator, used by 306 game systems)  Moves particles by their velocity, with gravity and drag.

Basic Movement  section operator  category Movement and forces  simulated in the preview

- m_Gravity  vector  typical 0 0 -500
- m_fDrag  float  typical 0.1  range 0.005 to 0.500
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flOpEndFadeOutTime  float  typical 45  range 12.000 to 45.000
- m_flOpStartFadeOutTime  float  typical 0.25  range 0.250 to 0.250
- m_flOpEndFadeInTime  float  typical 0.1  range 0.100 to 12.000
- m_flOpStartFadeInTime  float  typical 0.45  range 0.450 to 12.000
- m_nMaxConstraintPasses  int  typical 5  range 1.000 to 5.000
- m_flOpStrength  float input

## C_OP_RenderTrails

(Render Trails, renderer, used by 113 game systems)  Draws particles as stretched trails along their velocity.

Render Trails  section renderer  category Rendering  simulated in the preview

- m_nPrevPntSource  int  typical 17  range 17.000 to 30.000
- m_flMaxLength  float  typical 25  range 10.000 to 1500.000
- m_vecTexturesInput  array  typical null
- m_nAnimationType  enum  typical ANIMATION_TYPE_FIT_LIFETIME  options ANIMATION_TYPE_MANUAL_FRAMES, ANIMATION_TYPE_FIT_LIFETIME
- m_nCropTextureOverride  enum  typical PARTICLE_SEQUENCE_CROP_OVERRIDE_FORCE_ON  options PARTICLE_SEQUENCE_CROP_OVERRIDE_FORCE_ON
- m_flDesaturation  float input
- m_bEnableFadingAndClamping  bool  typical true
- m_flStartFadeSize  float input  typical 0.015
- m_flEndFadeSize  float input  typical 0.025
- m_flSourceAlphaValueToMapToZero  float input
- m_bMaxLuminanceBlendingSequence0  bool  typical true
- m_flForwardShift  float  typical 0.35  range âˆ’0.125 to 0.900
- m_bFlipUVBasedOnPitchYaw  bool  typical true
- m_vecColorScale  vector
- m_flAnimationRate  float  typical 1  range 0.000 to 1.500
- m_flSelfIllumAmount  float input  typical 1  range 1.000 to 2.000
- m_nLightingControlPoint  int  typical 0  range 0.000 to 0.000
- m_bUseMixedResolutionRendering  bool  typical true
- m_nFeatheringMode  enum  typical PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL  options PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL, PARTICLE_DEPTH_FEATHERING_ON_REQUIRED
- m_flFeatheringMaxDist  float input  typical 1  range 1.000 to 2.000
- m_flStartFadeDot  float  typical 0.99  range 0.950 to 0.990
- m_flEndFadeDot  float  typical 1  range 1.000 to 1.000
- m_flDiffuseAmount  float input  typical 0  range 0.000 to 0.000
- m_nOutputBlendMode  enum  typical PARTICLE_OUTPUT_BLEND_MODE_ADD  options PARTICLE_OUTPUT_BLEND_MODE_ADD, PARTICLE_OUTPUT_BLEND_MODE_HALF_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_LIGHTEN, PARTICLE_OUTPUT_BLEND_MODE_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_ALPHA, PARTICLE_OUTPUT_BLEND_MODE_NEG_HALF_BLEND_ADD
- m_bSaturateColorPreAlphaBlend  bool  typical false
- m_flOverbrightFactor  float input  typical 3  range 2.000 to 5.000
- m_bOnlyRenderInEffectsBloomPass  bool  typical true
- m_flLengthFadeInTime  float  typical 0.1  range 0.050 to 3.000
- m_flRadiusTaper  float input
- m_flTailAlphaScale  float input
- m_flRadiusScale  float input
- m_bGammaCorrectVertexColors  bool  typical false
- m_bClampV  bool  typical true
- m_flMinLength  float  typical 0.1  range 0.100 to 150.000
- m_flRadiusHeadTaper  float input
- m_flHeadAlphaScale  float input
- m_bIgnoreDT  bool  typical true
- m_flAlphaScale  float input
- m_flLengthScale  float  typical 3  range 2.000 to 3.000
- m_flConstrainRadiusToLengthRatio  float  typical 100  range 100.000 to 100.000
- m_vecHeadColorScale  vector
- m_vecTailColorScale  vector
- m_flAddSelfAmount  float input
- m_nSelfIllumPerParticle  int  typical 18  range 18.000 to 18.000
- m_flMaxSize  float  typical 0.01  range 0.002 to 0.010
- m_nOrientationType  enum  typical PARTICLE_ORIENTATION_WORLD_Z_ALIGNED  options PARTICLE_ORIENTATION_WORLD_Z_ALIGNED
- m_bOnlyRenderInEffectsWaterPass  bool  typical true
- m_flMinSize  float  typical 0.001  range 0.001 to 0.001

## C_INIT_InitialVelocityNoise

(Initial Velocity Noise, initializer, used by 39 game systems)  Adds a noise-driven velocity to new particles.

Initial Velocity Noise  section initializer  category Velocity  simulated in the preview

- m_vecOutputMin  vector  typical -150 -150 0
- m_vecOutputMax  vector  typical 0 0 500
- m_Notes  string  typical Add some Upward Velocity - NOT LOCAL SPACE
- m_TransformInput  object
- m_flNoiseScaleLoc  float input  typical 4  range 0.000 to 100.000
- m_vecAbsVal  vector  typical 1 1 1
- m_flNoiseScale  float  typical 10  range 0.100 to 23.000
- m_flOffset  float input
- m_vecAbsValInv  vector  typical 1 2 3
- m_flOpStrength  float input

## C_OP_RenderSprites

(Render Sprites, renderer, used by 297 game systems)  Draws particles as camera-facing or oriented sprites with an optional texture sheet.

Render Sprites  section renderer  category Rendering  simulated in the preview

- m_flStartFadeSize  float  typical 0.675  range 0.400 to 7.000
- m_flEndFadeSize  float  typical 0.98  range 0.550 to 8.000
- m_flMaxSize  float  typical 0.85  range 0.008 to 0.850
- m_flOverbrightFactor  float  typical 0.7  range 0.500 to 10.000
- m_flAnimationRate  float  typical 1  range 0.000 to 300.000
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_vecTexturesInput  array  typical null
- m_nAnimationType  enum  typical ANIMATION_TYPE_MANUAL_FRAMES  options ANIMATION_TYPE_MANUAL_FRAMES, ANIMATION_TYPE_FIT_LIFETIME
- m_bParticleShadows  bool  typical true
- m_flShadowDensity  float  typical 2  range 0.000 to 13.000
- m_vecColorScale  vector
- m_nFeatheringMode  enum  typical PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL  options PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL, PARTICLE_DEPTH_FEATHERING_ON_REQUIRED
- m_flDesaturation  float input
- m_bUseMixedResolutionRendering  bool  typical true
- m_bOnlyRenderInEffectsBloomPass  bool  typical true
- m_nCropTextureOverride  enum  typical PARTICLE_SEQUENCE_CROP_OVERRIDE_FORCE_ON  options PARTICLE_SEQUENCE_CROP_OVERRIDE_FORCE_ON
- m_flMotionVectorScaleU  float input
- m_flMotionVectorScaleV  float input
- m_flSourceAlphaValueToMapToZero  float input
- m_flRadiusScale  float input
- m_flFeatheringMaxDist  float input  typical 8  range 1.000 to 8.000
- m_flSelfIllumAmount  float input  typical 1  range 0.100 to 4.000
- m_nLightingControlPoint  int  typical 0  range 0.000 to 0.000
- m_nOutputBlendMode  enum  typical PARTICLE_OUTPUT_BLEND_MODE_ADD  options PARTICLE_OUTPUT_BLEND_MODE_ADD, PARTICLE_OUTPUT_BLEND_MODE_MOD2X, PARTICLE_OUTPUT_BLEND_MODE_LIGHTEN, PARTICLE_OUTPUT_BLEND_MODE_HALF_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_ALPHA, PARTICLE_OUTPUT_BLEND_MODE_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_NEG_HALF_BLEND_ADD
- m_flDiffuseAmount  float input  typical 0  range 0.000 to 0.000
- m_bSaturateColorPreAlphaBlend  bool  typical false
- m_flMinSize  float  typical 0.001  range 0.001 to 0.005
- m_bDisableZBuffering  bool  typical true
- m_flAddSelfAmount  float  typical 1  range 1.000 to 2.000
- m_bAnimateInFPS  bool  typical true
- m_bRefract  bool  typical true
- m_flRefractAmount  float  typical -0.5  range âˆ’0.500 to âˆ’0.500
- m_nRefractBlurRadius  int  typical 3  range 3.000 to 3.000
- m_nRefractBlurType  enum  typical BLURFILTER_BOX  options BLURFILTER_BOX
- m_bGammaCorrectVertexColors  bool  typical false
- m_bBlendFramesSeq0  bool  typical false
- m_nOrientationType  enum  typical PARTICLE_ORIENTATION_WORLD_Z_ALIGNED  options PARTICLE_ORIENTATION_SCREEN_Z_ALIGNED, PARTICLE_ORIENTATION_WORLD_Z_ALIGNED, PARTICLE_ORIENTATION_ALIGN_TO_PARTICLE_NORMAL
- m_bUseYawWithNormalAligned  bool  typical true
- m_flAlphaScale  float input
- m_nLightingMode  enum  typical PARTICLE_LIGHTING_PER_PIXEL  options PARTICLE_LIGHTING_PER_PIXEL
- m_flFeatheringMinDist  float input
- m_flDepthBias  float  typical 32  range 0.200 to 32.000
- m_OutlineColor  color  typical 0 0 0
- m_nFogType  enum  typical PARTICLE_FOG_DISABLED  options PARTICLE_FOG_DISABLED, PARTICLE_FOG_ENABLED
- m_flCenterXOffset  float input
- m_nOrientationControlPoint  int  typical 1  range 0.000 to 1.000
- m_bTintByFOW  bool  typical true
- m_bTintByGlobalLight  bool  typical true
- m_bOnlyRenderInEffectsWaterPass  bool  typical true
- m_flCenterYOffset  float input

## C_OP_FadeOutSimple

(Fade Out Simple, operator, used by 18 game systems)  Fades alpha out over the last fraction of the particle's life.

Fade Out Simple  section operator  category Color and alpha  simulated in the preview

- m_flFadeOutTime  float  typical 0.1  range 0.100 to 1.000

## C_OP_DistanceBetweenCPsToCP

(Distance Between C Ps To CP, pre_emission, used by 24 game systems)  Writes the distance between two control points into another control point.

Distance Between C Ps To CP  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nOutputCP  int  typical 6  range 3.000 to 6.000
- m_flInputMin  float  typical 100  range 100.000 to 200.000
- m_flInputMax  float  typical 800  range 180.000 to 20500.000
- m_flOutputMin  float  typical 1  range 0.100 to 1.000
- m_flOutputMax  float  typical 0  range 0.000 to 1.100
- m_nEndCP  int  typical 5  range 5.000 to 5.000
- m_bSetOnce  bool  typical true
- m_Notes  string  typical Cp 5 is the start of the Shot. This gives us Distance to Impact

## C_OP_PositionLock

(Position Lock, operator, used by 17 game systems)  Moves particles with their control point so they stay attached to it.

Position Lock  section operator  category Position and shape  simulated in the preview

- m_bLockRot  bool  typical true
- m_flEndTime_max  float  typical 0.2  range 0.200 to 0.200
- m_flEndTime_min  float  typical 0.1  range 0.100 to 0.800
- m_flStartTime_max  float  typical 0  range 0.000 to 0.600
- m_flStartTime_min  float  typical 0  range 0.000 to 0.500
- m_TransformInput  object
- m_flOpStrength  float input

## C_OP_SetSingleControlPointPosition

(Set Single Control Point Position, pre_emission, used by 89 game systems)  Places a control point at a fixed or relative position.

Set Single Control Point Position  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_vecCP1Pos  vector
- m_bRunOnce  bool  typical true
- m_bSetOnce  bool  typical true
- m_nCP1  int  typical 11  range 0.000 to 43.000
- m_transformInput  object

## C_OP_StopAfterCPDuration

(Stop After CP Duration, pre_emission, used by 12 game systems)  Stops the system after a duration, optionally killing its particles.

Stop After CP Duration  section pre_emission  category Lifetime  not simulated in the preview, kept and saved as is

- m_flDuration  float input
- m_bDestroyImmediately  bool  typical true
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_ON  options PARTICLE_ENDCAP_ENDCAP_ON
- m_bPlayEndCap  bool  typical false

## C_INIT_InitFromParentKilled

(Init From Parent Killed, initializer, used by 10 game systems)  Starts particles where the parent system's particles died.

Init From Parent Killed  section initializer  category Children and events  simulated in the preview

- m_nAttributeToCopy  int  typical 0  range 0.000 to 2.000

## C_INIT_PositionWarp

(Position Warp, initializer, used by 19 game systems)  Scales new particle positions toward or away from a control point.

Position Warp  section initializer  category Position and shape  simulated in the preview

- m_vecWarpMin  vector  typical 0 0 0
- m_vecWarpMax  vector  typical -1 -1 1
- m_flWarpTime  float  typical 0.05  range 0.020 to 5.000
- m_flWarpStartTime  float  typical 0.01  range 0.010 to 14.000

## C_INIT_PositionOffset

(Position Offset, initializer, used by 137 game systems)  Moves new particles by a random offset, in world or control point space.

Position Offset  section initializer  category Position and shape  simulated in the preview

- m_OffsetMin  vector  typical 0 0 1
- m_OffsetMax  vector  typical 0 0 1
- m_bLocalCoords  bool  typical true
- m_bProportional  bool  typical true
- m_flOpEndFadeOutTime  float  typical 0.2  range 0.200 to 0.200
- m_flOpFadeOscillatePeriod  float  typical 0.2  range 0.200 to 0.200
- m_TransformInput  object

## C_INIT_PositionPlaceOnGround

(Position Place On Ground, initializer, used by 7 game systems)  Drops new particles onto the ground below them.

Position Place On Ground  section initializer  category Position and shape  simulated in the preview

- m_flMaxTraceLength  float input
- m_bSetNormal  bool  typical true
- m_nTraceSet  enum  typical PARTICLE_TRACE_SET_STATIC  options PARTICLE_TRACE_SET_STATIC, PARTICLE_TRACE_SET_STATIC_AND_KEYFRAMED
- m_bTraceAlongNormal  bool  typical true
- m_bOffsetonColOnly  bool  typical true
- m_CollisionGroupName  string  typical blocksound
- m_flOffset  float input
- m_bIncludeWater  bool  typical true
- m_nTraceMissBehavior  enum  typical PARTICLE_TRACE_MISS_BEHAVIOR_KILL  options PARTICLE_TRACE_MISS_BEHAVIOR_KILL

## C_INIT_Orient2DRelToCP

(Orient 2 D Rel To CP, initializer, used by 10 game systems)  Rotates new particles to face relative to a control point.

Orient 2 D Rel To CP  section initializer  category Control points  simulated in the preview

- m_nCP  int  typical 1  range 1.000 to 1.000
- m_flRotOffset  float  typical 180  range 180.000 to 270.000

## C_OP_FadeIn

(Fade In, operator, used by 52 game systems)  Fades alpha in over the start of the particle's life.

Fade In  section operator  category Color and alpha  simulated in the preview

- m_flFadeInTimeMin  float  typical 0.1  range 0.050 to 3.000
- m_flFadeInTimeMax  float  typical 0.5  range 0.050 to 3.000
- m_bProportional  bool  typical false

## C_OP_RenderProjected

(Render Projected, renderer, used by 7 game systems)  Projects a material onto surfaces as a decal.

Render Projected  section renderer  category Rendering  not simulated in the preview, kept and saved as is

- m_flMinProjectionDepth  float  typical -15  range âˆ’30.000 to âˆ’15.000
- m_flMaxProjectionDepth  float  typical 5  range 5.000 to 30.000
- m_bEnableProjectedDepthControls  bool  typical true
- m_bProjectWater  bool  typical false
- m_bOrientToNormal  bool  typical true
- m_MaterialVars  array  typical null
- m_vecProjectedMaterials  array  typical null
- m_hProjectedMaterial  resource  typical materials/effects/scortch_projected_cheap.vmat

## C_OP_ChooseRandomChildrenInGroup

(Choose Random Children In Group, pre_emission, used by 8 game systems)  Enables a random subset of child systems from a group.

Choose Random Children In Group  section pre_emission  category Children and events  not simulated in the preview, kept and saved as is

- m_bRunOnce  bool  typical true
- m_nChildGroupID  int  typical 2  range 0.000 to 2.000
- m_flNumberOfChildren  float input

## C_INIT_GlobalScale

(Global Scale, initializer, used by 8 game systems)  Scales the radius, position and velocity of new particles together.

Global Scale  section initializer  category Size  simulated in the preview

- m_flScale  float  typical 115  range 1.500 to 115.000
- m_nScaleControlPointNumber  int  typical 5  range 1.000 to 5.000

## C_OP_OscillateVector

(Oscillate Vector, operator, used by 18 game systems)  Makes a vector attribute swing back and forth.

Oscillate Vector  section operator  category Remap and attributes  simulated in the preview

- m_flOscMult  float  typical 3  range 2.500 to 3.000
- m_FrequencyMax  vector  typical 0.25 0.25 0.25
- m_FrequencyMin  vector  typical 0.5 0.5 0.5
- m_RateMax  vector  typical 2 2 0.5
- m_flRateScale  float input
- m_RateMin  vector  typical -0.5 -0.5 -0.5
- m_flOscAdd  float  typical 0.25  range 0.250 to 0.250

## C_OP_OscillateScalar

(Oscillate Scalar, operator, used by 41 game systems)  Makes a number attribute swing back and forth.

Oscillate Scalar  section operator  category Remap and attributes  simulated in the preview

- m_nField  int  typical 4  range 3.000 to 16.000
- m_RateMin  float  typical -5  range âˆ’100.000 to 100.000
- m_RateMax  float  typical 5  range âˆ’100.000 to 200.000
- m_FrequencyMax  float  typical 0.25  range 0.125 to 30.000
- m_FrequencyMin  float  typical 0.125  range 0.125 to 30.000
- m_bProportional  bool  typical false
- m_flOscMult  float  typical 0.7  range 0.700 to 4.000
- m_flEndTime_min  float  typical 0.5  range 0.400 to 99999.000
- m_flEndTime_max  float  typical 0.5  range 0.500 to 99999.000
- m_flOscAdd  float  typical 0.75  range 0.750 to 0.750

## C_OP_RenderModels

(Render Models, renderer, used by 22 game systems)  Draws a model at each particle.

Render Models  section renderer  category Rendering  not simulated in the preview, kept and saved as is

- m_ModelList  array  typical null
- m_nSubModelField  int  typical 9  range 9.000 to 9.000
- m_bAnimated  bool  typical true
- m_nManualFrameField  int  typical 38  range 38.000 to 38.000
- m_modelInput  object
- m_nSubModelFieldType  enum  typical SUBMODEL_AS_MESHGROUP_MASK  options SUBMODEL_AS_MESHGROUP_INDEX, SUBMODEL_AS_MESHGROUP_MASK, SUBMODEL_IGNORED_USE_MODEL_DEFAULT_MESHGROUP_MASK
- m_flManualModelSelection  float input
- m_bForceLoopingAnimation  bool  typical true
- m_vecComponentScale  vector
- m_nSkin  float input
- m_bOrientZ  bool  typical true
- m_vecLocalRotation  vector
- m_flRadiusScale  float input
- m_bUseRawMeshGroup  bool  typical true
- m_nLOD  int  typical 1  range 1.000 to 1.000
- m_bScaleAnimationRate  bool  typical true
- m_nBodyGroupField  int  typical 10  range 10.000 to 10.000
- m_hOverrideMaterial  resource  typical materials/effects/ui_white_model_translucent.vmat
- m_MaterialVars  array  typical null
- m_bDisableShadows  bool  typical true
- m_bManualAnimFrame  bool  typical true
- m_bAcceptsDecals  bool  typical false
- m_vecColorScale  vector
- m_bForceDrawInterlevedWithSiblings  bool  typical true
- m_bAllowApproximateTransforms  bool  typical true

## C_INIT_RemapTransformOrientationToRotations

(Remap Transform Orientation To Rotations, initializer, used by 4 game systems)  Turns a control point's orientation into particle rotation.

Remap Transform Orientation To Rotations  section initializer  category Rotation  not simulated in the preview, kept and saved as is

- m_vecRotation  vector  typical 0 -90 0

## C_OP_LerpScalar

(Lerp Scalar, operator, used by 3 game systems)  Blends a number attribute toward a value over a span of the particle's life.

Lerp Scalar  section operator  category Remap and attributes  simulated in the preview

- m_nFieldOutput  int  typical 4  range 4.000 to 10.000
- m_flOutput  float input
- m_flEndTime  float  typical 0.01  range 0.010 to 0.650

## C_OP_InheritFromParentParticlesV2

(Inherit From Parent Particles V2, operator, used by 13 game systems)  Copies an attribute from the parent system's particles every frame.

Inherit From Parent Particles V2  section operator  category Children and events  simulated in the preview

- m_nFieldOutput  int  typical 33  range 0.000 to 38.000
- m_nMissingParentBehavior  enum  typical MISSING_PARENT_KILL  options MISSING_PARENT_KILL, MISSING_PARENT_FIND_NEW

## C_OP_SpinUpdate

(Spin Update, operator, used by 35 game systems)  Applies the stored roll speed to the roll each frame.

Spin Update  section operator  category Rotation  simulated in the preview

- m_flOpStrength  float input

## C_OP_VectorNoise

(Vector Noise, operator, used by 3 game systems)  Adds noise to a vector attribute every frame.

Vector Noise  section operator  category Movement and forces  simulated in the preview

- m_nFieldOutput  int  typical 0  range 0.000 to 0.000
- m_vecOutputMin  vector  typical -2 -2 -2
- m_vecOutputMax  vector  typical 2 2 2
- m_fl4NoiseScale  float  typical 0.15  range 0.050 to 0.500
- m_bAdditive  bool  typical true
- m_flOpStrength  float input

## C_OP_SetPerChildControlPoint

(Set Per Child Control Point, operator, used by 1 game systems)  Gives each child system a control point taken from a particle.

Set Per Child Control Point  section operator  category Children and events  not simulated in the preview, kept and saved as is

- m_nFirstControlPoint  int  typical 1  range 1.000 to 1.000
- m_nNumControlPoints  int  typical 20  range 20.000 to 20.000
- m_bNumBasedOnParticleCount  bool  typical true

## C_OP_Noise

(Noise, operator, used by 8 game systems)  Sets a number attribute from moving noise.

Noise  section operator  category Movement and forces  simulated in the preview

- m_nFieldOutput  int  typical 16  range 5.000 to 18.000
- m_flOutputMin  float  typical 1  range âˆ’1.000 to 2.000
- m_flOutputMax  float  typical 2  range 2.000 to 300.000
- m_fl4NoiseScale  float  typical 0.5  range 0.500 to 1.000
- m_bAdditive  bool  typical true
- m_flNoiseAnimationTimeScale  float  typical 15  range 15.000 to 15.000

## C_OP_SetFloatCollection

(Set Float Collection, operator, used by 4 game systems)  Sets a number attribute for a collection every frame.

Set Float Collection  section operator  category Remap and attributes  simulated in the preview

- m_InputValue  float input
- m_nOutputField  int  typical 10  range 10.000 to 10.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE

## C_OP_ContinuousEmitter

(Continuous Emitter, emitter, used by 61 game systems)  Emits particles at a steady rate per second, optionally for a limited time.

Continuous Emitter  section emitter  category Emission  simulated in the preview

- m_flEmitRate  float input
- m_flScalePerParentParticle  float  typical 1  range 1.000 to 1.000
- m_flEmissionDuration  float input
- m_flStartTime  float input
- m_flOpEndFadeInTime  float  typical 1  range 1.000 to 10.000
- m_flOpStrength  float input
- m_flEmissionScale  float  typical 0.25  range 0.250 to 0.250
- m_flOpStartFadeOutTime  float  typical 10  range 10.000 to 10.000
- m_flOpEndFadeOutTime  float  typical 14  range 14.000 to 14.000

## C_INIT_VelocityRandom

(Velocity Random, initializer, used by 54 game systems)  Gives new particles a random speed and direction.

Velocity Random  section initializer  category Velocity  simulated in the preview

- m_fSpeedMin  float input  typical 1  range 1.000 to 1.000
- m_LocalCoordinateSystemSpeedMin  vector  typical 500 150 50
- m_LocalCoordinateSystemSpeedMax  vector  typical 75 75 150
- m_nControlPointNumber  int  typical 1  range 1.000 to 3.000
- m_fSpeedMax  float input  typical 10  range 10.000 to 10.000

## C_OP_RenderRopes

(Render Ropes, renderer, used by 27 game systems)  Draws particles as a connected rope or beam.

Render Ropes  section renderer  category Rendering  simulated in the preview

- m_vecTexturesInput  array  typical null
- m_flAnimationRate  float  typical 1  range 1.000 to 1.000
- m_flTextureVWorldSize  float input
- m_nAnimationType  enum  typical ANIMATION_TYPE_FIT_LIFETIME  options ANIMATION_TYPE_FIT_LIFETIME
- m_flTessScale  float  typical 0  range 0.000 to 2.000
- m_bEnableFadingAndClamping  bool  typical true
- m_flStartFadeSize  float  typical 0.0625  range 0.063 to 0.063
- m_flEndFadeSize  float  typical 0.3125  range 0.313 to 0.313
- m_nFeatheringMode  enum  typical PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL  options PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL
- m_flFeatheringMaxDist  float input
- m_flSelfIllumAmount  float input
- m_flAlphaScale  float input
- m_nLightingControlPoint  int  typical 0  range 0.000 to 0.000
- m_nMinTesselation  int  typical 5  range 2.000 to 32.000
- m_flStartFadeDot  float  typical 0.9975  range 0.998 to 0.998
- m_flEndFadeDot  float  typical 1  range 1.000 to 1.000
- m_flRadiusTaper  float  typical 5  range 3.000 to 24.000
- m_nMaxTesselation  int  typical 1  range 1.000 to 32.000
- m_flTextureVScrollRate  float input
- m_bUseScalarForTextureCoordinate  bool  typical true
- m_nScalarFieldForTextureCoordinate  int  typical 18  range 18.000 to 18.000
- m_flScalarAttributeTextureCoordScale  float  typical 2  range 2.000 to 2.000
- m_flDiffuseAmount  float input
- m_flOverbrightFactor  float input
- m_flRadiusScale  float input
- m_vecColorScale  vector
- m_flAddSelfAmount  float input
- m_nAlpha2Field  int  typical 27  range 27.000 to 27.000
- m_nOutputBlendMode  enum  typical PARTICLE_OUTPUT_BLEND_MODE_ADD  options PARTICLE_OUTPUT_BLEND_MODE_ADD, PARTICLE_OUTPUT_BLEND_MODE_ALPHA, PARTICLE_OUTPUT_BLEND_MODE_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_NEG_HALF_BLEND_ADD
- m_bClosedLoop  bool  typical true
- m_nOrientationType  enum  typical PARTICLE_ORIENTATION_ALIGN_TO_PARTICLE_NORMAL  options PARTICLE_ORIENTATION_ALIGN_TO_PARTICLE_NORMAL, PARTICLE_ORIENTATION_WORLD_Z_ALIGNED
- m_flTextureVOffset  float input
- m_bOnlyRenderInEffectsWaterPass  bool  typical true
- m_bOnlyRenderInEffectsBloomPass  bool  typical true

## C_OP_MaxVelocity

(Max Velocity, operator, used by 15 game systems)  Caps how fast particles can move.

Max Velocity  section operator  category Velocity  simulated in the preview

- m_flMaxVelocity  float  typical 300  range 80.000 to 2200.000
- m_flMinVelocity  float  typical 5  range 5.000 to 5.000

## C_OP_PlaneCull

(Plane Cull, operator, used by 7 game systems)  Removes particles that cross a plane.

Plane Cull  section operator  category Collision and limits  simulated in the preview

- m_flPlaneOffset  float  typical 50  range 50.000 to 80.000

## C_OP_SetControlPointPositions

(Set Control Point Positions, pre_emission, used by 14 game systems)  Places up to four control points at once.

Set Control Point Positions  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_vecCP1Pos  vector  typical 300 0 -27
- m_vecCP2Pos  vector  typical 300 0 27
- m_nCP1  int  typical 11  range 11.000 to 11.000
- m_nCP2  int  typical 12  range 12.000 to 12.000
- m_nCP3  int  typical 13  range 13.000 to 13.000
- m_nCP4  int  typical 14  range 14.000 to 14.000
- m_vecCP3Pos  vector  typical -300 0 -27
- m_vecCP4Pos  vector  typical -300 0 27

## C_INIT_SequenceLifeTime

(Sequence Life Time, initializer, used by 3 game systems)  Sets each particle's lifetime so its sheet sequence plays exactly once.

Sequence Life Time  section initializer  category Lifetime  not simulated in the preview, kept and saved as is

- m_flFramerate  float  typical 20  range 20.000 to 60.000

## C_INIT_DistanceToCPInit

(Distance To CP Init, initializer, used by 12 game systems)  Sets an attribute from the distance to a control point.

Distance To CP Init  section initializer  category Control points  simulated in the preview

- m_flInputMax  float  typical 750  range 100.000 to 750.000
- m_flOutputMin  float  typical 60  range 0.850 to 60.000
- m_flOutputMax  float  typical 15  range 0.000 to 15.000
- m_nFieldOutput  int  typical 7  range 1.000 to 27.000
- m_nStartCP  int  typical 1  range 1.000 to 3.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE
- m_flInputMin  float  typical 300  range 300.000 to 300.000

## C_OP_FadeAndKill

(Fade And Kill, operator, used by 30 game systems)  Fades alpha in and out over the particle's life and removes it at the end.

Fade And Kill  section operator  category Color and alpha  simulated in the preview

- m_flStartFadeOutTime  float  typical 0.7  range 0.100 to 0.950
- m_flEndFadeInTime  float  typical 0  range 0.000 to 0.250
- m_flStartAlpha  float  typical 0  range 0.000 to 0.100
- m_flEndFadeOutTime  float  typical 0.6  range 0.600 to 0.600

## C_OP_ColorInterpolate

(Color Interpolate, operator, used by 35 game systems)  Blends each particle's color toward a target color over its life.

Color Interpolate  section operator  category Color and alpha  simulated in the preview

- m_flFadeEndTime  float  typical 0  range 0.000 to 1.200
- m_ColorFade  color  typical 0 0 0
- m_flFadeStartTime  float  typical 0.1  range 0.100 to 1.000

## C_INIT_RandomSecondSequence

(Random Second Sequence, initializer, used by 22 game systems)  Picks a random second sheet sequence for each new particle.

Random Second Sequence  section initializer  category Sequences and sheets  simulated in the preview

- m_nSequenceMax  int  typical 10  range 3.000 to 10.000
- m_nSequenceMin  int  typical 10  range 5.000 to 10.000

## C_INIT_CreateWithinBox

(Create Within Box, initializer, used by 14 game systems)  Places new particles inside a box around a control point.

Create Within Box  section initializer  category Position and shape  simulated in the preview

- m_vecMin  vector  typical -30 -30 50
- m_vecMax  vector  typical 30 30 280

## C_OP_DistanceToTransform

(Distance To Transform, operator, used by 13 game systems)  Sets an attribute from the distance to a control point.

Distance To Transform  section operator  category Collision and limits  simulated in the preview

- m_flInputMax  float  typical 60  range 15.000 to 8400.000
- m_nFieldOutput  int  typical 18  range 4.000 to 38.000
- m_flOutputMax  float  typical 0  range 0.000 to 10.000
- m_flOutputMin  float  typical 1  range 0.750 to 1.000
- m_flInputMin  float  typical 3  range 3.000 to 500.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_CURRENT_VALUE  options PARTICLE_SET_SCALE_CURRENT_VALUE, PARTICLE_SET_SCALE_INITIAL_VALUE, PARTICLE_SET_ADD_TO_CURRENT_VALUE
- m_vecComponentScale  vector

## C_OP_DampenToCP

(Dampen To CP, operator, used by 4 game systems)  Slows particles as they get close to a control point.

Dampen To CP  section operator  category Control points  simulated in the preview

- m_flRange  float  typical 30  range 30.000 to 50.000
- m_flScale  float  typical 0.5  range âˆ’1.000 to 0.500

## C_OP_DistanceCull

(Distance Cull, operator, used by 2 game systems)  Removes particles that move too far from a control point.

Distance Cull  section operator  category Collision and limits  simulated in the preview

- m_flDistance  float  typical 160  range 160.000 to 160.000

## C_OP_FadeInSimple

(Fade In Simple, operator, used by 9 game systems)  Fades alpha in over a fraction of the particle's life.

Fade In Simple  section operator  category Color and alpha  simulated in the preview

- m_flFadeInTime  float  typical 0.2  range 0.100 to 1.000

## C_INIT_RingWave

(Ring Wave, initializer, used by 22 game systems)  Places new particles around a ring, optionally evenly spaced and moving outward.

Ring Wave  section initializer  category Position and shape  simulated in the preview

- m_bEvenDistribution  bool  typical true
- m_flInitialRadius  float input
- m_flThickness  float input
- m_flInitialSpeedMin  float input
- m_flInitialSpeedMax  float input
- m_bXYVelocityOnly  bool  typical false
- m_flParticlesPerOrbit  float input
- m_flRoll  float input
- m_flPitch  float input
- m_TransformInput  object
- m_flYaw  float input

## C_INIT_RemapTransformToVector

(Remap Transform To Vector, initializer, used by 6 game systems)  Turns a control point's transform into a particle vector attribute.

Remap Transform To Vector  section initializer  category Remap and attributes  simulated in the preview

- m_nFieldOutput  int  typical 6  range 6.000 to 6.000
- m_vInputMax  vector  typical 255 255 255
- m_vOutputMax  vector  typical 1 1 1
- m_TransformInput  object
- m_LocalSpaceTransform  object

## C_OP_RemapDotProductToScalar

(Remap Dot Product To Scalar, operator, used by 12 game systems)  Sets an attribute from the angle between two control point directions.

Remap Dot Product To Scalar  section operator  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_nInputCP2  int  typical 3  range 1.000 to 12.000
- m_nFieldOutput  int  typical 18  range 7.000 to 18.000
- m_flInputMin  float  typical 0.5  range âˆ’1.000 to 1.000
- m_flInputMax  float  typical -1  range âˆ’1.000 to âˆ’0.800
- m_bUseParticleNormal  bool  typical true
- m_flOutputMax  float  typical 0.5  range 0.500 to 0.500
- m_nInputCP1  int  typical 11  range 11.000 to 11.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE
- m_flOutputMin  float  typical -1  range âˆ’1.000 to âˆ’1.000

## C_OP_CalculateVectorAttribute

(Calculate Vector Attribute, operator, used by 12 game systems)  Builds a vector attribute from other attributes and control points.

Calculate Vector Attribute  section operator  category Remap and attributes  simulated in the preview

- m_nControlPointInput1  object
- m_vFinalOutputScale  vector  typical 1 1 0.25
- m_vStartValue  vector  typical 1 0 0

## C_INIT_InitFromCPSnapshot

(Init From CP Snapshot, initializer, used by 37 game systems)  Copies positions and other attributes from a control point snapshot.

Init From CP Snapshot  section initializer  category Control points  simulated in the preview

- m_nControlPointNumber  int  typical 6  range 5.000 to 11.000
- m_nAttributeToRead  int  typical 0  range 0.000 to 21.000
- m_nAttributeToWrite  int  typical 1  range 1.000 to 27.000
- m_nRandomSeed  int  typical 1  range 1.000 to 1.000
- m_nLocalSpaceCP  int  typical 1  range 1.000 to 1.000
- m_bRandom  bool  typical true

## C_OP_RampScalarLinear

(Ramp Scalar Linear, operator, used by 30 game systems)  Changes a number attribute at a random linear rate.

Ramp Scalar Linear  section operator  category Remap and attributes  simulated in the preview

- m_RateMin  float  typical -6  range âˆ’6.000 to 0.200
- m_RateMax  float  typical -6  range âˆ’8.000 to 0.300
- m_nField  int  typical 16  range 16.000 to 38.000
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_ON  options PARTICLE_ENDCAP_ENDCAP_ON

## C_OP_NormalizeVector

(Normalize Vector, operator, used by 3 game systems)  Rescales a vector attribute to a fixed length.

Normalize Vector  section operator  category Remap and attributes  simulated in the preview

- m_nFieldOutput  int  typical 21  range 21.000 to 21.000

## C_OP_LerpToOtherAttribute

(Lerp To Other Attribute, operator, used by 13 game systems)  Blends one attribute toward another over time.

Lerp To Other Attribute  section operator  category Remap and attributes  simulated in the preview

- m_flInterpolation  float input
- m_nFieldInput  int  typical 17  range 17.000 to 30.000
- m_flOpStartFadeOutTime  float  typical 1  range 1.000 to 1.000
- m_flOpEndFadeOutTime  float  typical 1  range 1.000 to 1.000
- m_nFieldOutput  int  typical 2  range 2.000 to 21.000
- m_nFieldInputFrom  int  typical 0  range 0.000 to 32.000
- m_flOpStrength  float input

## C_OP_SetAttributeToScalarExpression

(Set Attribute To Scalar Expression, operator, used by 38 game systems)  Sets an attribute from an expression of two number inputs.

Set Attribute To Scalar Expression  section operator  category Remap and attributes  simulated in the preview

- m_nExpression  enum  typical SCALAR_EXPRESSION_MUL  options SCALAR_EXPRESSION_MUL
- m_flInput1  float input
- m_flInput2  float input
- m_nOutputField  int  typical 26  range 26.000 to 27.000

## C_OP_RotateVector

(Rotate Vector, operator, used by 18 game systems)  Rotates a vector attribute around an axis over time.

Rotate Vector  section operator  category Remap and attributes  simulated in the preview

- m_vecRotAxisMin  vector  typical -1 0 -1
- m_vecRotAxisMax  vector  typical 1 0 1
- m_flRotRateMin  float  typical 700  range 700.000 to 700.000
- m_flRotRateMax  float  typical 2000  range 2000.000 to 2000.000
- m_flScale  float input

## C_OP_SetControlPointToPlayer

(Set Control Point To Player, pre_emission, used by 12 game systems)  Places a control point at the local player.

Set Control Point To Player  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nCP1  int  typical 12  range 5.000 to 12.000
- m_bOrientToEyes  bool  typical true

## C_INIT_CreationNoise

(Creation Noise, initializer, used by 2 game systems)  Sets an attribute from noise sampled at creation.

Creation Noise  section initializer  category Movement and forces  simulated in the preview

- m_nFieldOutput  int  typical 34  range 34.000 to 34.000
- m_flOutputMin  float  typical -0.25  range âˆ’0.250 to âˆ’0.250
- m_flNoiseScaleLoc  float  typical 0.5  range 0.500 to 0.500

## C_INIT_InheritFromParentParticles

(Inherit From Parent Particles, initializer, used by 51 game systems)  Copies an attribute from the matching particle in the parent system.

Inherit From Parent Particles  section initializer  category Children and events  simulated in the preview

- m_nFieldOutput  int  typical 6  range 0.000 to 17.000
- m_flScale  float  typical 0.5  range 0.500 to 0.500

## C_INIT_CreateAlongPath

(Create Along Path, initializer, used by 9 game systems)  Places new particles along the path between control points.

Create Along Path  section initializer  category Position and shape  simulated in the preview

- m_PathParams  object

## C_OP_VelocityDecay

(Velocity Decay, operator, used by 9 game systems)  Slows particles down below a minimum speed.

Velocity Decay  section operator  category Lifetime  simulated in the preview

- m_flMinVelocity  float  typical 0.1  range 0.100 to 0.100

## C_OP_ClampScalar

(Clamp Scalar, operator, used by 13 game systems)  Keeps a number attribute between a minimum and maximum.

Clamp Scalar  section operator  category Collision and limits  simulated in the preview

- m_flOutputMax  float  typical 30  range 10.000 to 30.000
- m_nFieldOutput  int  typical 10  range 10.000 to 18.000
- m_flOutputMin  float  typical -1  range âˆ’1.000 to âˆ’1.000

## C_OP_SetControlPointOrientation

(Set Control Point Orientation, pre_emission, used by 20 game systems)  Sets a control point's orientation, fixed or random.

Set Control Point Orientation  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nCP  int  typical 11  range 3.000 to 11.000
- m_vecRotation  vector  typical 0 90 0
- m_vecRotationB  vector  typical 0 90 0

## C_INIT_NormalOffset

(Normal Offset, initializer, used by 8 game systems)  Offsets the normal of new particles randomly.

Normal Offset  section initializer  category Position and shape  simulated in the preview

- m_OffsetMin  vector  typical -5 -5 -5
- m_OffsetMax  vector  typical 5 5 5
- m_bNormalize  bool  typical true
- m_nControlPointNumber  int  typical 3  range 3.000 to 3.000
- m_bLocalCoords  bool  typical true

## C_INIT_InitFloatCollection

(Init Float Collection, initializer, used by 11 game systems)  Sets a number attribute for a collection of particles.

Init Float Collection  section initializer  category Remap and attributes  simulated in the preview

- m_InputValue  float input
- m_nOutputField  int  typical 18  range 10.000 to 18.000

## C_OP_EndCapTimedDecay

(End Cap Timed Decay, operator, used by 1 game systems)  Fades particles out over a time once the end cap starts.

End Cap Timed Decay  section operator  category Lifetime  simulated in the preview


## C_INIT_NormalAlignToCP

(Normal Align To CP, initializer, used by 2 game systems)  Aligns the normal of new particles to a control point's orientation.

Normal Align To CP  section initializer  category Control points  not simulated in the preview, kept and saved as is

- m_nControlPointAxis  enum  typical PARTICLE_CP_AXIS_NEGATIVE_Z  options PARTICLE_CP_AXIS_NEGATIVE_Z, PARTICLE_CP_AXIS_Z

## C_INIT_RemapParticleCountToScalar

(Remap Particle Count To Scalar, initializer, used by 2 game systems)  Sets a number attribute from the particle's spawn index.

Remap Particle Count To Scalar  section initializer  category Remap and attributes  simulated in the preview

- m_nInputMin  int  typical 3  range 3.000 to 3.000
- m_nInputMax  int  typical 8  range 5.000 to 8.000
- m_flOutputMin  float  typical 2  range 2.000 to 2.000
- m_flOutputMax  float  typical 0.5  range 0.500 to 0.500
- m_nFieldOutput  int  typical 7  range 7.000 to 7.000

## C_OP_SpinYaw

(Spin Yaw, operator, used by 2 game systems)  Spins particles' yaw.

Spin Yaw  section operator  category Rotation  simulated in the preview

- m_nSpinRateDegrees  int  typical 10  range 10.000 to 10.000
- m_nSpinRateMinDegrees  int  typical 4  range 4.000 to 4.000

## C_OP_AlphaDecay

(Alpha Decay, operator, used by 2 game systems)  Removes particles once their alpha falls below a threshold.

Alpha Decay  section operator  category Lifetime  simulated in the preview


## C_OP_MaintainEmitter

(Maintain Emitter, emitter, used by 6 game systems)  Keeps a set number of particles alive, emitting new ones as old ones die.

Maintain Emitter  section emitter  category Emission  simulated in the preview

- m_nParticlesToMaintain  int  typical 1  range 1.000 to 150.000
- m_nSnapshotControlPoint  int  typical 11  range 11.000 to 11.000
- m_flOpStartFadeOutTime  float  typical 8  range 8.000 to 8.000
- m_flOpEndFadeOutTime  float  typical 10  range 10.000 to 10.000
- m_flEmissionDuration  float input
- m_flScale  float input

## C_INIT_VelocityFromNormal

(Velocity From Normal, initializer, used by 5 game systems)  Sets velocity along the particle's normal.

Velocity From Normal  section initializer  category Velocity  simulated in the preview

- m_fSpeedMin  float  typical 1  range 1.000 to 100.000
- m_fSpeedMax  float  typical 1  range 1.000 to 100.000

## C_OP_LerpEndCapScalar

(Lerp End Cap Scalar, operator, used by 2 game systems)  Blends a number attribute toward a value once the end cap starts.

Lerp End Cap Scalar  section operator  category Lifetime  simulated in the preview

- m_nFieldOutput  int  typical 7  range 7.000 to 7.000
- m_flOutput  float  typical 0  range 0.000 to 0.000
- m_flLerpTime  float  typical 0.2  range 0.100 to 0.200

## C_OP_EndCapDecay

(End Cap Decay, operator, used by 2 game systems)  Removes particles when the system enters its end cap.

End Cap Decay  section operator  category Lifetime  simulated in the preview


## C_OP_RadiusDecay

(Radius Decay, operator, used by 1 game systems)  Removes particles once their radius falls below a threshold.

Radius Decay  section operator  category Lifetime  simulated in the preview

- m_flMinRadius  float  typical 0  range 0.000 to 0.000

## C_OP_RemapCPtoVector

(Remap C Pto Vector, operator, used by 4 game systems)  Sets a vector attribute from a control point's value.

Remap C Pto Vector  section operator  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_nCPInput  int  typical 16  range 16.000 to 16.000
- m_nFieldOutput  int  typical 6  range 6.000 to 6.000
- m_vInputMax  vector  typical 256 256 256
- m_vOutputMax  vector  typical 1 1 1

## C_OP_RampScalarLinearSimple

(Ramp Scalar Linear Simple, operator, used by 19 game systems)  Changes a number attribute at a fixed linear rate.

Ramp Scalar Linear Simple  section operator  category Remap and attributes  simulated in the preview

- m_Rate  float  typical -10  range âˆ’10.000 to 10.000
- m_flEndTime  float  typical 99999999  range 99999999.000 to 99999999.000
- m_nField  int  typical 16  range 7.000 to 38.000
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_ON  options PARTICLE_ENDCAP_ENDCAP_ON

## C_INIT_CreateSequentialPathV2

(Create Sequential Path V2, initializer, used by 13 game systems)  Places new particles one after another along a path between control points.

Create Sequential Path V2  section initializer  category Position and shape  simulated in the preview

- m_flNumToAssign  float input
- m_PathParams  object

## C_OP_NoiseEmitter

(Noise Emitter, emitter, used by 3 game systems)  Emits at a rate that wanders with noise between a minimum and maximum.

Noise Emitter  section emitter  category Emission  simulated in the preview

- m_flOutputMin  float  typical -1  range âˆ’5.000 to âˆ’1.000
- m_flOutputMax  float  typical 15  range 2.000 to 15.000
- m_flOpStrength  float input

## C_OP_RemapSpeed

(Remap Speed, operator, used by 1 game systems)  Sets an attribute from the particle's speed.

Remap Speed  section operator  category Velocity  simulated in the preview

- m_nFieldOutput  int  typical 7  range 7.000 to 7.000
- m_flInputMax  float  typical 150  range 150.000 to 150.000
- m_flOutputMin  float  typical 1  range 1.000 to 1.000
- m_flOutputMax  float  typical 0.1  range 0.100 to 0.100
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE

## C_OP_SetPerChildControlPointFromAttribute

(Set Per Child Control Point From Attribute, operator, used by 7 game systems)  Gives each child system a control point from a particle attribute.

Set Per Child Control Point From Attribute  section operator  category Children and events  not simulated in the preview, kept and saved as is

- m_nFirstControlPoint  int  typical 22  range 1.000 to 22.000
- m_nAttributeToRead  int  typical 11  range 9.000 to 13.000
- m_nNumControlPoints  int  typical 5  range 5.000 to 5.000
- m_bNumBasedOnParticleCount  bool  typical true
- m_nCPField  int  typical 1  range 1.000 to 1.000

## C_OP_OscillateVectorSimple

(Oscillate Vector Simple, operator, used by 2 game systems)  Makes a vector attribute swing at a single rate.

Oscillate Vector Simple  section operator  category Remap and attributes  simulated in the preview

- m_Rate  vector  typical 100 100 100
- m_Frequency  vector  typical 30 30 30
- m_flOscMult  float  typical 3  range 3.000 to 3.000
- m_flOpStrength  float input

## C_INIT_PositionWarpScalar

(Position Warp Scalar, initializer, used by 9 game systems)  Scales new particle positions by a number input around a control point.

Position Warp Scalar  section initializer  category Position and shape  simulated in the preview

- m_vecWarpMax  vector  typical 2 2 2
- m_InputValue  float input
- m_vecWarpMin  vector  typical 0 1 1.2
- m_nControlPointNumber  int  typical 3  range 1.000 to 3.000

## C_OP_EnableChildrenFromParentParticleCount

(Enable Children From Parent Particle Count, pre_emission, used by 2 game systems)  Enables child systems as the parent emits particles.

Enable Children From Parent Particle Count  section pre_emission  category Children and events  not simulated in the preview, kept and saved as is


## C_INIT_InitialSequenceFromModel

(Initial Sequence From Model, initializer, used by 1 game systems)  Takes the starting sequence from a model's animation.

Initial Sequence From Model  section initializer  category Sequences and sheets  not simulated in the preview, kept and saved as is

- m_nFieldOutput  int  typical 13  range 13.000 to 13.000
- m_flInputMax  float  typical 99998  range 99998.000 to 99998.000
- m_flOutputMax  float  typical 99999  range 99999.000 to 99999.000
- m_flOutputMin  float  typical 1  range 1.000 to 1.000

## C_INIT_CreateFromParentParticles

(Create From Parent Particles, initializer, used by 2 game systems)  Places new particles at the positions of the parent system's particles.

Create From Parent Particles  section initializer  category Children and events  simulated in the preview


## C_OP_SetControlPointsToModelParticles

(Set Control Points To Model Particles, operator, used by 3 game systems)  Places control points at the particles of another system.

Set Control Points To Model Particles  section operator  category Control points  not simulated in the preview, kept and saved as is

- m_nFirstControlPoint  int  typical 24  range 24.000 to 24.000
- m_bSkin  bool  typical true

## C_INIT_InitSkinnedPositionFromCPSnapshot

(Init Skinned Position From CP Snapshot, initializer, used by 1 game systems)  Places new particles on a skinned snapshot of a model.

Init Skinned Position From CP Snapshot  section initializer  category Control points  simulated in the preview

- m_nSnapshotControlPointNumber  int  typical 43  range 43.000 to 43.000
- m_nControlPointNumber  int  typical 24  range 24.000 to 24.000
- m_bRandom  bool  typical true

## C_OP_LockToBone

(Lock To Bone, operator, used by 1 game systems)  Keeps particles attached to bones of a model.

Lock To Bone  section operator  category Position and shape  not simulated in the preview, kept and saved as is

- m_modelInput  object

## C_OP_SelectivelyEnableChildren

(Selectively Enable Children, pre_emission, used by 2 game systems)  Enables or disables child systems from a control point value.

Selectively Enable Children  section pre_emission  category Children and events  not simulated in the preview, kept and saved as is

- m_nNumChildrenToEnable  float input

## C_INIT_CreateOnGrid

(Create On Grid, initializer, used by 2 game systems)  Places new particles on a grid of points.

Create On Grid  section initializer  category Position and shape  simulated in the preview

- m_nXCount  float input
- m_nZCount  float input
- m_nXSpacing  float input
- m_nZSpacing  float input

## C_OP_RemapControlPointOrientationToRotation

(Remap Control Point Orientation To Rotation, operator, used by 2 game systems)  Turns a control point's orientation into particle rotation.

Remap Control Point Orientation To Rotation  section operator  category Control points  not simulated in the preview, kept and saved as is


## C_INIT_InitVecCollection

(Init Vec Collection, initializer, used by 1 game systems)  Sets a vector attribute for a collection of particles.

Init Vec Collection  section initializer  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_InputValue  vector
- m_nOutputField  int  typical 21  range 21.000 to 21.000

## C_OP_MovementRotateParticleAroundAxis

(Movement Rotate Particle Around Axis, operator, used by 5 game systems)  Orbits particles around an axis through a control point.

Movement Rotate Particle Around Axis  section operator  category Movement and forces  simulated in the preview

- m_vecRotAxis  vector
- m_flRotRate  float input
- m_TransformInput  object
- m_bLocalSpace  bool  typical true

## C_OP_RenderSound

(Render Sound, renderer, used by 1 game systems)  Plays a sound for the system.

Render Sound  section renderer  category Rendering  not simulated in the preview, kept and saved as is

- m_pszSoundName  string  typical Music.MVPAnthem.juelz_01

## C_OP_RestartAfterDuration

(Restart After Duration, operator, used by 2 game systems)  Restarts the system's emission after a duration.

Restart After Duration  section operator  category Other  not simulated in the preview, kept and saved as is

- m_flDurationMin  float  typical 1  range 1.000 to 1.000
- m_bOnlyChildren  bool  typical true

## C_INIT_RemapScalarToVector

(Remap Scalar To Vector, initializer, used by 7 game systems)  Remaps a particle number attribute into a vector attribute.

Remap Scalar To Vector  section initializer  category Remap and attributes  simulated in the preview

- m_nFieldInput  int  typical 18  range 18.000 to 18.000
- m_vecOutputMax  vector  typical 15 1 1
- m_vecOutputMin  vector  typical 3 0 0

## C_INIT_RemapInitialDirectionToTransformToVector

(Remap Initial Direction To Transform To Vector, initializer, used by 1 game systems)  Stores the direction to a control point as a vector attribute.

Remap Initial Direction To Transform To Vector  section initializer  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_nFieldOutput  int  typical 21  range 21.000 to 21.000
- m_bNormalize  bool  typical true

## C_INIT_InheritVelocity

(Inherit Velocity, initializer, used by 9 game systems)  Gives new particles the velocity of a control point.

Inherit Velocity  section initializer  category Velocity  simulated in the preview

- m_flVelocityScale  float  typical 2  range 0.080 to 2.000

## C_OP_Cull

(Cull, operator, used by 2 game systems)  Removes a random share of particles.

Cull  section operator  category Collision and limits  simulated in the preview

- m_flCullPerc  float  typical 0.6  range 0.600 to 0.600
- m_flCullStart  float  typical 0.5  range 0.500 to 0.500

## C_OP_RenderStandardLight

(Render Standard Light, renderer, used by 1 game systems)  Adds a dynamic light at each particle.

Render Standard Light  section renderer  category Rendering  not simulated in the preview, kept and saved as is

- m_vecColorScale  vector
- m_flIntensity  float input
- m_flRadiusMultiplier  float input

## C_INIT_ScaleVelocity

(Scale Velocity, initializer, used by 9 game systems)  Scales the velocity of new particles.

Scale Velocity  section initializer  category Size  simulated in the preview

- m_vecScale  vector

## C_OP_OrientTo2dDirection

(Orient To 2d Direction, operator, used by 4 game systems)  Turns particles to face the direction they move in.

Orient To 2d Direction  section operator  category Rotation  simulated in the preview

- m_flRotOffset  float  typical 180  range 180.000 to 180.000

## C_INIT_CreateOnModelAtHeight

(Create On Model At Height, initializer, used by 1 game systems)  Places new particles on a model's surface at a chosen height.

Create On Model At Height  section initializer  category Position and shape  simulated in the preview

- m_nHeightCP  int  typical 8  range 8.000 to 8.000
- m_bForceZ  bool  typical true
- m_HitboxSetName  string  typical cstrike
- m_flDesiredHeight  float input

## C_OP_RemapCPtoCP

(Remap C Pto CP, pre_emission, used by 3 game systems)  Copies one control point's value into another, remapped.

Remap C Pto CP  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nInputControlPoint  int  typical 5  range 5.000 to 6.000
- m_nOutputControlPoint  int  typical 5  range 5.000 to 6.000
- m_nInputField  int  typical 1  range 1.000 to 1.000
- m_flInputMax  float  typical 50  range 50.000 to 50.000
- m_flOutputMax  float  typical 50  range 50.000 to 50.000
- m_nOutputField  int  typical 1  range 1.000 to 1.000

## C_INIT_VelocityFromCP

(Velocity From CP, initializer, used by 1 game systems)  Takes velocity from a control point's value.

Velocity From CP  section initializer  category Control points  not simulated in the preview, kept and saved as is

- m_flVelocityScale  float  typical 50  range 50.000 to 50.000
- m_bDirectionOnly  bool  typical true
- m_velocityInput  vector
- m_transformInput  object

## C_INIT_MoveBetweenPoints

(Move Between Points, initializer, used by 3 game systems)  Moves new particles from their start toward a control point over their life.

Move Between Points  section initializer  category Movement and forces  simulated in the preview

- m_flSpeedMax  float input
- m_flSpeedMin  float input

## C_OP_FadeAndKillForTracers

(Fade And Kill For Tracers, operator, used by 3 game systems)  Fade and kill tuned for bullet tracers.

Fade And Kill For Tracers  section operator  category Color and alpha  simulated in the preview

- m_flStartFadeInTime  float  typical 0.2  range 0.200 to 0.200
- m_flStartAlpha  float  typical 0  range 0.000 to 0.000
- m_flStartFadeOutTime  float  typical 0.95  range 0.950 to 0.950
- m_flEndFadeInTime  float  typical 0.3  range 0.300 to 0.300