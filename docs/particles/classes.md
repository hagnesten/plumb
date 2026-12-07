# Particle module classes

The 179 module classes the Particle Editor knows, generated from its schema with the particle_classes and particle_class MCP tools. Each lists its category, whether the preview simulates it, and its typed parameters.

## C_OP_InstantaneousEmitter

(Instantaneous Emitter, emitter, used by 1264 game systems)  Emits a burst of particles at once, optionally after a delay.

Instantaneous Emitter  section emitter  category Emission  simulated in the preview

- m_nParticlesToEmit  float input
- m_flStartTime  float input
- m_nMaxEmittedPerFrame  int  typical 100  range 1.000 to 10000.000
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flOpStrength  float input
- m_flInitFromKilledParentParticles  float  typical 1  range 1.000 to 1.000
- m_nSnapshotControlPoint  int  typical 0  range 0.000 to 21.000
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_OFF  options PARTICLE_ENDCAP_ENDCAP_OFF
- m_flParentParticleScale  float input

## C_INIT_InitFloat

(Init Float, initializer, used by 8653 game systems)  Sets a particle attribute such as radius, alpha or lifetime from a number input.

Init Float  section initializer  category Remap and attributes  simulated in the preview

- m_InputValue  float input
- m_nOutputField  int  typical 1  range 1.000 to 40.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE, PARTICLE_SET_ADD_TO_INITIAL_VALUE, PARTICLE_SET_ADD_TO_CURRENT_VALUE, PARTICLE_SET_SCALE_CURRENT_VALUE
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_InputStrength  float input
- m_flOpStrength  float input
- m_Notes  string  typical remap distance to alpha

## C_INIT_CreateWithinSphereTransform

(Create Within Sphere Transform, initializer, used by 1535 game systems)  Places new particles inside a sphere around a control point, with an outward speed.

Create Within Sphere Transform  section initializer  category Position and shape  simulated in the preview

- m_bLocalCoords  bool  typical true
- m_vecDistanceBias  vector  typical 1 1 0
- m_fRadiusMax  float  typical 1  range 0.010 to 5000.000
- m_fSpeedMax  float  typical 100  range âˆ’155.000 to 3000.000
- m_fRadiusMin  float  typical 4  range 0.010 to 4900.000
- m_TransformInput  object
- m_vecDistanceBiasAbs  vector  typical 0 0 1
- m_LocalCoordinateSystemSpeedMin  vector  typical 0 0 100
- m_LocalCoordinateSystemSpeedMax  vector  typical 80 10 80
- m_fSpeedRandExp  float  typical 0.9  range 0.000 to 4.000
- m_fSpeedMin  float input  typical 0.1  range âˆ’5.000 to 3000.000
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flEndCPGrowthTime  float  typical 2  range 1.000 to 2.000
- m_flOpStartFadeOutTime  float  typical 0.1  range 0.100 to 0.200
- m_flOpEndFadeOutTime  float  typical 0.2  range 0.200 to 1.000
- m_flOpStartFadeInTime  float  typical 0.1  range 0.100 to 0.100
- m_flOpFadeOscillatePeriod  float  typical -0.2  range âˆ’0.200 to âˆ’0.200

## C_INIT_RemapTransformOrientationToRotations

(Remap Transform Orientation To Rotations, initializer, used by 23 game systems)  Turns a control point's orientation into particle rotation.

Remap Transform Orientation To Rotations  section initializer  category Rotation  not simulated in the preview, kept and saved as is

- m_TransformInput  object
- m_vecRotation  vector  typical 90 0 0
- m_bWriteNormal  bool  typical true
- m_bUseQuat  bool  typical true

## C_OP_FadeOutSimple

(Fade Out Simple, operator, used by 130 game systems)  Fades alpha out over the last fraction of the particle's life.

Fade Out Simple  section operator  category Color and alpha  simulated in the preview

- m_flFadeOutTime  float  typical 0.5  range 0.050 to 1.000
- m_nFieldOutput  int  typical 16  range 16.000 to 16.000

## C_OP_Decay

(Decay, operator, used by 1830 game systems)  Removes particles when their lifetime runs out.

Decay  section operator  category Lifetime  simulated in the preview

- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_ON  options PARTICLE_ENDCAP_ENDCAP_ON
- m_bForcePreserveParticleOrder  bool  typical true
- m_bRopeDecay  bool  typical true
- m_flOpEndFadeInTime  float  typical 6  range 1.000 to 6.000
- m_flOpStartFadeInTime  float  typical 6  range 1.000 to 6.000
- m_flOpStrength  float input

## C_OP_InterpolateRadius

(Interpolate Radius, operator, used by 1299 game systems)  Scales the radius between two values over a span of the particle's life.

Interpolate Radius  section operator  category Size  simulated in the preview

- m_flEndTime  float  typical 0.5  range 0.010 to 6.000
- m_flEndScale  float  typical 2  range 0.000 to 300.000
- m_flBias  float  typical 0.8  range 0.000 to 1.000
- m_flStartScale  float  typical 0.25  range 0.000 to 50.000
- m_flStartTime  float  typical 0.5  range 0.030 to 0.900
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_bEaseInAndOut  bool  typical true
- m_flOpEndFadeInTime  float  typical 99  range 99.000 to 99.000
- m_flOpStartFadeInTime  float  typical 99  range 99.000 to 99.000
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_OFF  options PARTICLE_ENDCAP_ENDCAP_OFF

## C_OP_BasicMovement

(Basic Movement, operator, used by 1810 game systems)  Moves particles by their velocity, with gravity and drag.

Basic Movement  section operator  category Movement and forces  simulated in the preview

- m_Gravity  vector  typical 0 0 -500
- m_fDrag  float input  typical 0.1  range 0.000 to 1.000
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flOpEndFadeOutTime  float  typical 10  range 10.000 to 45.000
- m_flOpStartFadeOutTime  float  typical 0.25  range 0.250 to 10.000
- m_flOpEndFadeInTime  float  typical 0.1  range 0.100 to 12.000
- m_flOpStartFadeInTime  float  typical 1.2  range 0.100 to 12.000
- m_nMaxConstraintPasses  int  typical 5  range 1.000 to 5.000
- m_flOpFadeOscillatePeriod  float  typical 0.005  range 0.005 to 0.005
- m_flOpStrength  float input

## C_OP_Spin

(Spin, operator, used by 277 game systems)  Spins particles' roll at a rate that can slow down over time.

Spin  section operator  category Rotation  simulated in the preview

- m_nSpinRateDegrees  int  typical 2  range âˆ’1.000 to 180.000
- m_nSpinRateMinDegrees  int  typical 1  range âˆ’10.000 to 15.000
- m_flOpStartFadeOutTime  float  typical 0.5  range 0.250 to 0.500
- m_flOpEndFadeOutTime  float  typical 0.75  range 0.500 to 45.000
- m_fSpinRateStopTime  float  typical 1  range 0.150 to 10.000
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flOpEndFadeInTime  float  typical 0.75  range 0.750 to 0.750

## C_OP_SpinYaw

(Spin Yaw, operator, used by 7 game systems)  Spins particles' yaw.

Spin Yaw  section operator  category Rotation  simulated in the preview

- m_nSpinRateDegrees  int  typical 10  range 10.000 to 300.000
- m_nSpinRateMinDegrees  int  typical 4  range 4.000 to 10.000

## C_OP_RenderModels

(Render Models, renderer, used by 89 game systems)  Draws a model at each particle.

Render Models  section renderer  category Rendering  not simulated in the preview, kept and saved as is

- m_ModelList  array  typical null
- m_modelInput  object
- m_bOrientZ  bool  typical true
- m_vecLocalRotation  vector
- m_bIgnoreRadius  bool  typical true
- m_nSkin  float input
- m_nBodyGroupField  int  typical 13  range 10.000 to 19.000
- m_nSubModelField  int  typical 9  range 9.000 to 19.000
- m_bIgnoreNormal  bool  typical true
- m_nSkinCP  int  typical 1  range 1.000 to 1.000
- m_nModelScaleCP  int  typical 9  range 9.000 to 9.000
- m_bAnimated  bool  typical true
- m_nManualFrameField  int  typical 38  range 19.000 to 38.000
- m_nSubModelFieldType  enum  typical SUBMODEL_AS_MESHGROUP_MASK  options SUBMODEL_AS_MESHGROUP_INDEX, SUBMODEL_AS_MESHGROUP_MASK, SUBMODEL_IGNORED_USE_MODEL_DEFAULT_MESHGROUP_MASK
- m_flManualModelSelection  float input
- m_bForceLoopingAnimation  bool  typical true
- m_vecComponentScale  vector
- m_flRadiusScale  float input
- m_hOverrideMaterial  resource  typical materials/effects/ui_white_model_translucent.vmat
- m_flAnimationRate  float  typical 300  range 140.000 to 300.000
- m_bDisableShadows  bool  typical true
- m_bOverrideTranslucentMaterials  bool  typical false
- m_bOnlyRenderInEffectsBloomPass  bool  typical true
- m_MaterialVars  array  typical null
- m_nColorBlendType  enum  typical PARTICLE_COLOR_BLEND_REPLACE  options PARTICLE_COLOR_BLEND_REPLACE
- m_bSuppressTint  bool  typical true
- m_vecColorScale  vector
- m_vecLocalOffset  vector
- m_nAlpha2Field  int  typical 26  range 26.000 to 26.000
- m_bUseRawMeshGroup  bool  typical true
- m_flAlphaScale  float input
- m_nLOD  int  typical 1  range 1.000 to 1.000
- m_bScaleAnimationRate  bool  typical true
- m_nAnimationField  int  typical 9  range 9.000 to 9.000
- m_bForceDrawInterlevedWithSiblings  bool  typical true
- m_bManualAnimFrame  bool  typical true
- m_bAcceptsDecals  bool  typical false
- m_bAllowApproximateTransforms  bool  typical true
- m_nAnimationScaleField  int  typical 3  range 3.000 to 3.000

## C_OP_ContinuousEmitter

(Continuous Emitter, emitter, used by 957 game systems)  Emits particles at a steady rate per second, optionally for a limited time.

Continuous Emitter  section emitter  category Emission  simulated in the preview

- m_flEmitRate  float input
- m_flEmissionDuration  float input
- m_flOpStartFadeInTime  float  typical 0.8  range 0.020 to 1.000
- m_flOpEndFadeInTime  float  typical 2  range 0.030 to 10.000
- m_flOpStartFadeOutTime  float  typical 0.05  range 0.005 to 11.000
- m_flOpEndFadeOutTime  float  typical 0.05  range 0.010 to 14.000
- m_flOpFadeOscillatePeriod  float  typical 5  range 1.000 to 36.000
- m_flStartTime  float input
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flEmissionScale  float  typical 1  range 0.250 to 1.000
- m_flScalePerParentParticle  float  typical 1  range 0.250 to 3.000
- m_bInitFromKilledParentParticles  bool  typical true
- m_flOpStrength  float input

## C_INIT_RandomColor

(Random Color, initializer, used by 1518 game systems)  Gives each new particle a random color between two tints.

Random Color  section initializer  category Color and alpha  simulated in the preview

- m_ColorMin  color  typical 146 146 146 null
- m_ColorMax  color  typical 69 69 69 null
- m_TintMax  color  typical 146 146 146 null
- m_flTintPerc  float  typical 0.5  range 0.100 to 0.900
- m_nTintBlendMode  string  typical 4
- m_nTintCP  int  typical 4  range 1.000 to 4.000
- m_TintMin  color  typical 68 68 68 0
- m_flUpdateThreshold  float  typical 128  range 16.000 to 512.000
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flLightAmplification  float  typical 2  range 1.500 to 2.000
- m_nFieldOutput  int  typical 22  range 22.000 to 22.000

## C_INIT_RandomSequence

(Random Sequence, initializer, used by 1135 game systems)  Picks a random sheet sequence for each new particle.

Random Sequence  section initializer  category Sequences and sheets  simulated in the preview

- m_nSequenceMax  int  typical 3  range 1.000 to 63.000
- m_nSequenceMin  int  typical 1  range 1.000 to 60.000
- m_bShuffle  bool  typical true
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_WeightedList  array  typical null null
- m_bLinear  bool  typical true

## C_INIT_RingWave

(Ring Wave, initializer, used by 156 game systems)  Places new particles around a ring, optionally evenly spaced and moving outward.

Ring Wave  section initializer  category Position and shape  simulated in the preview

- m_flInitialRadius  float input
- m_flThickness  float input
- m_flInitialSpeedMin  float input
- m_flInitialSpeedMax  float input
- m_bEvenDistribution  bool  typical true
- m_bXYVelocityOnly  bool  typical false
- m_flParticlesPerOrbit  float input  typical 20  range 0.000 to 50.000
- m_TransformInput  object
- m_flYaw  float input
- m_flRoll  float input
- m_flPitch  float input

## C_INIT_InitialVelocityNoise

(Initial Velocity Noise, initializer, used by 348 game systems)  Adds a noise-driven velocity to new particles.

Initial Velocity Noise  section initializer  category Velocity  simulated in the preview

- m_vecOutputMax  vector  typical 3 3 0
- m_vecOutputMin  vector  typical -3 -3 0
- m_flNoiseScaleLoc  float input  typical 1  range 0.000 to 100.000
- m_flNoiseScale  float input  typical 2  range 0.000 to 250.000
- m_TransformInput  object
- m_vecAbsVal  vector  typical 1 1 0
- m_vecAbsValInv  vector  typical 1 1 0
- m_Notes  string  typical Add some Upward Velocity - NOT LOCAL SPACE
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_vecOffsetLoc  vector  typical 10 10 10
- m_flOffset  float  typical 99999  range 1.000 to 99999.000
- m_flOpStrength  float input

## C_OP_ColorInterpolate

(Color Interpolate, operator, used by 322 game systems)  Blends each particle's color toward a target color over its life.

Color Interpolate  section operator  category Color and alpha  simulated in the preview

- m_ColorFade  color  typical 0 0 0
- m_bEaseInOut  bool  typical false
- m_flFadeEndTime  float  typical 0  range 0.000 to 1.200
- m_flFadeStartTime  float  typical 0.5  range 0.100 to 1.000
- m_flOpStartFadeInTime  float  typical 999  range 999.000 to 999.000
- m_flOpEndFadeInTime  float  typical 990  range 990.000 to 990.000

## C_OP_FadeOut

(Fade Out, operator, used by 1182 game systems)  Fades alpha out over the end of the particle's life.

Fade Out  section operator  category Color and alpha  simulated in the preview

- m_flFadeOutTimeMax  float  typical 1  range 0.010 to 8.200
- m_bEaseInAndOut  bool  typical false
- m_flFadeBias  float  typical 0.75  range 0.200 to 0.900
- m_flFadeOutTimeMin  float  typical 1  range 0.000 to 5.000
- m_bProportional  bool  typical false
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_ON  options PARTICLE_ENDCAP_ENDCAP_ON

## C_OP_PositionLock

(Position Lock, operator, used by 227 game systems)  Moves particles with their control point so they stay attached to it.

Position Lock  section operator  category Position and shape  simulated in the preview

- m_flEndTime_max  float  typical 0.25  range 0.050 to 2.000
- m_flEndTime_min  float  typical 0.15  range 0.050 to 2.000
- m_flStartTime_max  float  typical 0  range 0.000 to 0.800
- m_flStartTime_min  float  typical 0  range 0.000 to 0.800
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_OFF  options PARTICLE_ENDCAP_ENDCAP_OFF
- m_TransformInput  object
- m_bLockRot  bool  typical true
- m_flEndTime_exp  float  typical 2  range 2.000 to 2.000
- m_flRange  float  typical 48  range 8.000 to 48.000
- m_flRangeBias  float input
- m_flOpStrength  float input

## C_OP_FadeIn

(Fade In, operator, used by 453 game systems)  Fades alpha in over the start of the particle's life.

Fade In  section operator  category Color and alpha  simulated in the preview

- m_flFadeInTimeMax  float  typical 0.1  range 0.000 to 6.000
- m_bProportional  bool  typical false
- m_flFadeInTimeMin  float  typical 0.1  range 0.000 to 6.000

## C_OP_SetFloat

(Set Float, operator, used by 1177 game systems)  Sets a number attribute every frame from a number input.

Set Float  section operator  category Remap and attributes  simulated in the preview

- m_InputValue  float input
- m_nOutputField  int  typical 38  range 1.000 to 40.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_ADD_TO_INITIAL_VALUE, PARTICLE_SET_SCALE_INITIAL_VALUE, PARTICLE_SET_ADD_TO_CURRENT_VALUE, PARTICLE_SET_SCALE_CURRENT_VALUE
- m_Notes  string  typical this is used for inifinite scaling
- m_Lerp  float input
- m_flOpStrength  float input
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_OFF  options PARTICLE_ENDCAP_ENDCAP_OFF

## C_OP_SpinUpdate

(Spin Update, operator, used by 282 game systems)  Applies the stored roll speed to the roll each frame.

Spin Update  section operator  category Rotation  simulated in the preview

- m_flOpStrength  float input

## C_OP_RenderSprites

(Render Sprites, renderer, used by 1951 game systems)  Draws particles as camera-facing or oriented sprites with an optional texture sheet.

Render Sprites  section renderer  category Rendering  simulated in the preview

- m_flStartFadeSize  float  typical 0.4  range 0.075 to 7.000
- m_flEndFadeSize  float  typical 0.75  range 0.100 to 8.000
- m_vecTexturesInput  array  typical null
- m_flAnimationRate  float  typical 1  range âˆ’1.000 to 300.000
- m_nAnimationType  enum  typical ANIMATION_TYPE_MANUAL_FRAMES  options ANIMATION_TYPE_MANUAL_FRAMES, ANIMATION_TYPE_FIT_LIFETIME
- m_nFeatheringMode  enum  typical PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL  options PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL, PARTICLE_DEPTH_FEATHERING_ON_REQUIRED
- m_nLightingMode  enum  typical PARTICLE_LIGHTING_PER_PIXEL  options PARTICLE_LIGHTING_PER_PIXEL
- m_bUseMixedResolutionRendering  bool  typical true
- m_flFeatheringMaxDist  float input  typical 8  range 1.000 to 48.000
- m_bParticleShadows  bool  typical true
- m_flShadowDensity  float  typical 2  range 0.000 to 40.000
- m_bOnlyRenderInEffectsBloomPass  bool  typical true
- m_nSortMethod  enum  typical PARTICLE_SORTING_CREATION_TIME  options PARTICLE_SORTING_CREATION_TIME
- m_flDepthBias  float input  typical 1  range âˆ’5.000 to 32.000
- m_flDiffuseAmount  float  typical 0  range 0.000 to 1.500
- m_flOverbrightFactor  float  typical 0.7  range 0.500 to 15.000
- m_nOutputBlendMode  enum  typical PARTICLE_OUTPUT_BLEND_MODE_ADD  options PARTICLE_OUTPUT_BLEND_MODE_ADD, PARTICLE_OUTPUT_BLEND_MODE_HALF_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_NEG_HALF_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_LIGHTEN, PARTICLE_OUTPUT_BLEND_MODE_MOD2X, PARTICLE_OUTPUT_BLEND_MODE_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_ALPHA
- m_flRadiusScale  float input  typical 5  range 5.000 to 5.000
- m_bSaturateColorPreAlphaBlend  bool  typical false
- m_flAlphaScale  float input
- m_bDisableZBuffering  bool  typical true
- m_flMaxSize  float  typical 0.85  range 0.000 to 1000.000
- m_nOrientationType  enum  typical PARTICLE_ORIENTATION_WORLD_Z_ALIGNED  options PARTICLE_ORIENTATION_ALIGN_TO_PARTICLE_NORMAL, PARTICLE_ORIENTATION_WORLD_Z_ALIGNED, PARTICLE_ORIENTATION_SCREEN_Z_ALIGNED, PARTICLE_ORIENTATION_SCREENALIGN_TO_PARTICLE_NORMAL
- m_nLightingControlPoint  int  typical 0  range 0.000 to 0.000
- m_vecColorScale  vector
- m_flSelfIllumAmount  float input  typical 1  range 0.100 to 10.000
- m_bBlendFramesSeq0  bool  typical false
- m_nOrientationControlPoint  int  typical 0  range 0.000 to 1.000
- m_flMinSize  float  typical 0.001  range 0.000 to 0.750
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_Notes  string  typical Sun Core
- m_flDesaturation  float input
- m_bAnimateInFPS  bool  typical true
- m_nCropTextureOverride  enum  typical PARTICLE_SEQUENCE_CROP_OVERRIDE_FORCE_ON  options PARTICLE_SEQUENCE_CROP_OVERRIDE_FORCE_ON
- m_flSourceAlphaValueToMapToZero  float input  typical 0.945  range 0.945 to 0.945
- m_flMotionVectorScaleU  float input
- m_flMotionVectorScaleV  float input
- m_flAddSelfAmount  float input  typical 1  range 1.000 to 5.000
- m_nPerParticleAlphaReference  enum  typical SPRITECARD_TEXTURE_PP_SCALE_SHADER_EXTRA_DATA2  options SPRITECARD_TEXTURE_PP_SCALE_SHADER_EXTRA_DATA1, SPRITECARD_TEXTURE_PP_SCALE_SHADER_EXTRA_DATA2
- m_nAlphaReferenceType  enum  typical PARTICLE_ALPHA_REFERENCE_ALPHA_OPAQUE  options PARTICLE_ALPHA_REFERENCE_OPAQUE_OPAQUE, PARTICLE_ALPHA_REFERENCE_ALPHA_OPAQUE
- m_flAlphaReferenceSoftness  float input
- m_nAlpha2Field  int  typical 7  range 7.000 to 26.000
- m_bRefract  bool  typical true
- m_flRefractAmount  float input  typical -0.5  range âˆ’0.600 to 0.500
- m_nRefractBlurRadius  int  typical 3  range 1.000 to 5.000
- m_flSourceAlphaValueToMapToOne  float input
- m_flFeatheringFilter  float input
- m_flFeatheringMinDist  float input
- m_bDisableOperator  bool  typical true
- m_flEndFadeDot  float  typical 0.975  range âˆ’1.000 to 0.975
- m_nShaderType  enum  typical SPRITECARD_SHADER_CUSTOM  options SPRITECARD_SHADER_CUSTOM
- m_bGammaCorrectVertexColors  bool  typical false
- m_nFogType  enum  typical PARTICLE_FOG_DISABLED  options PARTICLE_FOG_DISABLED, PARTICLE_FOG_ENABLED
- m_bOnlyRenderInEffecsGameOverlay  bool  typical true
- m_nSequenceOverride  float input
- m_nSelfIllumPerParticle  int  typical 18  range 18.000 to 18.000
- m_flStartFadeDot  float  typical 0  range 0.000 to 0.000
- m_nRefractBlurType  enum  typical BLURFILTER_BOX  options BLURFILTER_BOX
- m_bOnlyRenderInEffectsWaterPass  bool  typical true
- m_flCenterYOffset  float input
- m_bUseYawWithNormalAligned  bool  typical true
- m_nColorBlendType  enum  typical PARTICLE_COLOR_BLEND_REPLACE  options PARTICLE_COLOR_BLEND_ADD, PARTICLE_COLOR_BLEND_REPLACE
- m_OutlineColor  color  typical 0 0 0
- m_bMaxLuminanceBlendingSequence0  bool  typical true
- m_flCenterXOffset  float input
- m_bTintByFOW  bool  typical true
- m_bTintByGlobalLight  bool  typical true
- m_bDistanceAlpha  bool  typical true
- m_bSoftEdges  bool  typical true
- m_flEdgeSoftnessEnd  float  typical 0.1  range 0.100 to 1.000
- m_flEdgeSoftnessStart  float  typical 1  range 0.000 to 1.000
- m_replicationParameters  object
- m_nOutlineAlpha  int  typical 200  range 200.000 to 200.000
- m_flOutlineStart0  float  typical 0  range 0.000 to 0.000
- m_flOutlineStart1  float  typical 0.1  range 0.100 to 0.100
- m_flOutlineEnd0  float  typical 0.8  range 0.800 to 0.800
- m_flOutlineEnd1  float  typical 1  range 1.000 to 1.000
- m_nHSVShiftControlPoint  int  typical 17  range 17.000 to 17.000
- m_flBumpStrength  float  typical 3  range 3.000 to 3.000

## C_INIT_CreateWithinBox

(Create Within Box, initializer, used by 147 game systems)  Places new particles inside a box around a control point.

Create Within Box  section initializer  category Position and shape  simulated in the preview

- m_vecMin  vector  typical -8 -8 8
- m_vecMax  vector  typical 8 8 16
- m_bLocalSpace  bool  typical true
- m_nControlPointNumber  int  typical 45  range 1.000 to 45.000

## C_INIT_PositionOffset

(Position Offset, initializer, used by 924 game systems)  Moves new particles by a random offset, in world or control point space.

Position Offset  section initializer  category Position and shape  simulated in the preview

- m_bLocalCoords  bool  typical true
- m_OffsetMax  vector  typical 0 0 1
- m_OffsetMin  vector  typical 0 0 1
- m_bProportional  bool  typical true
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_TransformInput  object
- m_flOpEndFadeOutTime  float  typical 0.2  range 0.200 to 0.200
- m_flOpFadeOscillatePeriod  float  typical 0.2  range 0.200 to 0.200

## C_INIT_RemapScalarToVector

(Remap Scalar To Vector, initializer, used by 41 game systems)  Remaps a particle number attribute into a vector attribute.

Remap Scalar To Vector  section initializer  category Remap and attributes  simulated in the preview

- m_flInputMax  float  typical 0.0075  range 0.001 to 8.000
- m_vecOutputMax  vector  typical 15 1 1
- m_nFieldOutput  int  typical 6  range 6.000 to 6.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE
- m_nFieldInput  int  typical 18  range 18.000 to 39.000
- m_vecOutputMin  vector  typical 3 0 0
- m_bLocalCoords  bool  typical false
- m_flInputMin  float  typical 0.1  range 0.100 to 0.100

## C_OP_SetControlPointToImpactPoint

(Set Control Point To Impact Point, pre_emission, used by 4 game systems)  Places a control point where a trace from another control point hits the world.

Set Control Point To Impact Point  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nCPIn  int  typical 0  range 0.000 to 0.000
- m_flUpdateRate  float  typical 5  range 0.100 to 5.000
- m_vecTraceDir  vector  typical 0 0 -1
- m_flTraceLength  float  typical 128  range 128.000 to 128.000
- m_nTraceSet  enum  typical PARTICLE_TRACE_SET_STATIC  options PARTICLE_TRACE_SET_STATIC
- m_bRunOnce  bool  typical true
- m_nCPOut  int  typical 4  range 4.000 to 5.000
- m_CollisionGroupName  string  typical DEBRIS

## C_INIT_InitVec

(Init Vec, initializer, used by 587 game systems)  Sets a particle vector attribute such as color or velocity from a vector input.

Init Vec  section initializer  category Remap and attributes  simulated in the preview

- m_InputValue  vector
- m_nOutputField  int  typical 17  range 0.000 to 32.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE, PARTICLE_SET_ADD_TO_INITIAL_VALUE
- m_flOpStartFadeOutTime  float  typical 0.5  range 0.500 to 0.500
- m_flOpEndFadeOutTime  float  typical 0.5  range 0.500 to 0.500
- m_bNormalizedOutput  bool  typical true
- m_Notes  string  typical FINAL POSITION

## C_OP_FadeInSimple

(Fade In Simple, operator, used by 90 game systems)  Fades alpha in over a fraction of the particle's life.

Fade In Simple  section operator  category Color and alpha  simulated in the preview

- m_flFadeInTime  float  typical 0.05  range 0.050 to 1.000

## C_OP_RenderTrails

(Render Trails, renderer, used by 514 game systems)  Draws particles as stretched trails along their velocity.

Render Trails  section renderer  category Rendering  simulated in the preview

- m_bFlipUVBasedOnPitchYaw  bool  typical true
- m_nPrevPntSource  int  typical 17  range 17.000 to 30.000
- m_flAlphaScale  float input
- m_vecColorScale  vector
- m_nColorBlendType  enum  typical PARTICLE_COLOR_BLEND_ADD  options PARTICLE_COLOR_BLEND_ADD
- m_vecTexturesInput  array  typical null
- m_flRadiusTaper  float input
- m_flRadiusScale  float input
- m_bSaturateColorPreAlphaBlend  bool  typical false
- m_nOutputBlendMode  enum  typical PARTICLE_OUTPUT_BLEND_MODE_ADD  options PARTICLE_OUTPUT_BLEND_MODE_ADD, PARTICLE_OUTPUT_BLEND_MODE_HALF_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_NEG_HALF_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_LIGHTEN, PARTICLE_OUTPUT_BLEND_MODE_MOD2X, PARTICLE_OUTPUT_BLEND_MODE_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_ALPHA
- m_bClampV  bool  typical true
- m_flLengthFadeInTime  float  typical 0.1  range 0.005 to 4.000
- m_flMaxLength  float  typical 200  range âˆ’300.000 to 5000.000
- m_flSelfIllumAmount  float input  typical 1  range 0.050 to 3.000
- m_flDiffuseAmount  float input  typical 0  range 0.000 to 0.950
- m_flOverbrightFactor  float input  typical 3  range 2.000 to 10.000
- m_bOnlyRenderInEffectsBloomPass  bool  typical true
- m_flAddSelfAmount  float  typical 2  range 1.000 to 2.000
- m_flTailAlphaScale  float input
- m_flAnimationRate  float  typical 1  range 0.000 to 5.000
- m_nAnimationType  enum  typical ANIMATION_TYPE_MANUAL_FRAMES  options ANIMATION_TYPE_MANUAL_FRAMES, ANIMATION_TYPE_FIT_LIFETIME
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_bDisableOperator  bool  typical true
- m_nCropTextureOverride  enum  typical PARTICLE_SEQUENCE_CROP_OVERRIDE_FORCE_ON  options PARTICLE_SEQUENCE_CROP_OVERRIDE_FORCE_ON
- m_bMaxLuminanceBlendingSequence0  bool  typical true
- m_flDesaturation  float input
- m_bEnableFadingAndClamping  bool  typical true
- m_flStartFadeSize  float input  typical 0.015  range 0.675 to 0.675
- m_flEndFadeSize  float input  typical 0.025  range 0.750 to 0.750
- m_flSourceAlphaValueToMapToZero  float input
- m_nAlpha2Field  int  typical 39  range 27.000 to 39.000
- m_flForwardShift  float  typical -0.1  range âˆ’0.350 to 0.900
- m_flMinLength  float  typical 5  range âˆ’50.000 to 300.000
- m_bIgnoreDT  bool  typical true
- m_flConstrainRadiusToLengthRatio  float  typical 0.5  range 0.250 to 100000.000
- m_bUseMixedResolutionRendering  bool  typical true
- m_nFeatheringMode  enum  typical PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL  options PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL, PARTICLE_DEPTH_FEATHERING_ON_REQUIRED
- m_nHSVShiftControlPoint  int  typical 50  range 50.000 to 50.000
- m_flFeatheringMaxDist  float input  typical 1  range 1.000 to 2.000
- m_flRadiusHeadTaper  float input
- m_bGammaCorrectVertexColors  bool  typical false
- m_vecHeadColorScale  vector
- m_vecTailColorScale  vector
- m_flLengthScale  float  typical 3  range 0.000 to 100.000
- m_flStartFadeDot  float  typical 0.99  range 0.800 to 0.998
- m_flEndFadeDot  float  typical 1  range 0.500 to 1.000
- m_nLightingControlPoint  int  typical 0  range 0.000 to 0.000
- m_flSourceAlphaValueToMapToOne  float input
- m_flFeatheringFilter  float input
- m_flRefractAmount  float input  typical -0.2  range âˆ’0.200 to âˆ’0.200
- m_flMaxSize  float  typical 0.01  range 0.001 to 0.850
- m_bBlendFramesSeq0  bool  typical false
- m_flHeadAlphaScale  float input
- m_flDepthBias  float input
- m_bRefract  bool  typical true
- m_flMinSize  float  typical 0.001  range 0.000 to 0.010
- m_bRefractSolid  bool  typical true
- m_nOrientationType  enum  typical PARTICLE_ORIENTATION_ALIGN_TO_PARTICLE_NORMAL  options PARTICLE_ORIENTATION_ALIGN_TO_PARTICLE_NORMAL, PARTICLE_ORIENTATION_WORLD_Z_ALIGNED
- m_nSelfIllumPerParticle  int  typical 18  range 18.000 to 18.000
- m_bReverseZBuffering  bool  typical true
- m_bOnlyRenderInEffectsWaterPass  bool  typical true
- m_bDisableZBuffering  bool  typical true

## C_OP_EndCapTimedDecay

(End Cap Timed Decay, operator, used by 29 game systems)  Fades particles out over a time once the end cap starts.

End Cap Timed Decay  section operator  category Lifetime  simulated in the preview

- m_flDecayTime  float  typical 1  range 1.000 to 10.000
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_ON  options PARTICLE_ENDCAP_ENDCAP_ON

## C_OP_LerpEndCapScalar

(Lerp End Cap Scalar, operator, used by 71 game systems)  Blends a number attribute toward a value once the end cap starts.

Lerp End Cap Scalar  section operator  category Lifetime  simulated in the preview

- m_nFieldOutput  int  typical 7  range 1.000 to 38.000
- m_flOutput  float  typical 0  range 0.000 to 0.000
- m_flLerpTime  float  typical 0.1  range 0.100 to 3.000

## C_OP_NoiseEmitter

(Noise Emitter, emitter, used by 40 game systems)  Emits at a rate that wanders with noise between a minimum and maximum.

Noise Emitter  section emitter  category Emission  simulated in the preview

- m_flOutputMin  float  typical -1  range âˆ’10.000 to 8.000
- m_flNoiseScale  float  typical 2  range 0.500 to 2.000
- m_flOutputMax  float  typical 1  range 1.000 to 30.000
- m_flEmissionDuration  float  typical 7  range 2.000 to 7.000
- m_flOpStrength  float input
- m_flStartTime  float  typical 1  range 1.000 to 1.200
- m_flWorldNoiseScale  float  typical 0.1  range 0.100 to 0.100

## C_INIT_RandomSecondSequence

(Random Second Sequence, initializer, used by 128 game systems)  Picks a random second sheet sequence for each new particle.

Random Second Sequence  section initializer  category Sequences and sheets  simulated in the preview

- m_nSequenceMax  int  typical 9  range 1.000 to 59.000
- m_nSequenceMin  int  typical 5  range 4.000 to 54.000

## C_INIT_RandomYawFlip

(Random Yaw Flip, initializer, used by 622 game systems)  Randomly mirrors the yaw of new particles.

Random Yaw Flip  section initializer  category Rotation  simulated in the preview

- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flPercent  float  typical 0  range 0.000 to 25.000

## C_OP_VectorNoise

(Vector Noise, operator, used by 28 game systems)  Adds noise to a vector attribute every frame.

Vector Noise  section operator  category Movement and forces  simulated in the preview

- m_nFieldOutput  int  typical 0  range 0.000 to 30.000
- m_vecOutputMin  vector  typical -10 -10 -10
- m_vecOutputMax  vector  typical 10 10 10
- m_fl4NoiseScale  float  typical 0.2  range 0.050 to 20.000
- m_bAdditive  bool  typical true
- m_bOffset  bool  typical true
- m_flNoiseAnimationTimeScale  float  typical 0.1  range 0.010 to 50.000
- m_flOpStrength  float input

## C_OP_SetControlPointPositions

(Set Control Point Positions, pre_emission, used by 76 game systems)  Places up to four control points at once.

Set Control Point Positions  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_vecCP1Pos  vector  typical 320 16 8
- m_vecCP2Pos  vector  typical 300 0 27
- m_vecCP3Pos  vector  typical -300 0 -27
- m_vecCP4Pos  vector  typical -300 0 27
- m_nCP1  int  typical 11  range 3.000 to 31.000
- m_nCP2  int  typical 12  range 3.000 to 32.000
- m_nCP3  int  typical 13  range 4.000 to 60.000
- m_nHeadLocation  int  typical 2  range 2.000 to 45.000
- m_nCP4  int  typical 14  range 7.000 to 60.000
- m_bOrient  bool  typical true
- m_bUseWorldLocation  bool  typical true

## C_OP_OscillateScalar

(Oscillate Scalar, operator, used by 317 game systems)  Makes a number attribute swing back and forth.

Oscillate Scalar  section operator  category Remap and attributes  simulated in the preview

- m_nField  int  typical 4  range 3.000 to 18.000
- m_RateMin  float  typical -8  range âˆ’300.000 to 200.000
- m_RateMax  float  typical 8  range âˆ’100.000 to 600.000
- m_FrequencyMin  float  typical 0.125  range âˆ’0.050 to 50.000
- m_FrequencyMax  float  typical 0.5  range âˆ’0.080 to 150.000
- m_flOscMult  float  typical 1  range 0.700 to 20.000
- m_flEndTime_max  float  typical 0.5  range 0.500 to 9999999.000
- m_flEndTime_min  float  typical 0.8  range 0.000 to 9999999.000
- m_flOscAdd  float  typical 0.75  range 0.250 to 0.750
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_bProportional  bool  typical false
- m_bProportionalOp  bool  typical false
- m_flStartTime_max  float  typical 0.075  range âˆ’1.000 to 0.850
- m_flStartTime_min  float  typical 0.6  range âˆ’1.000 to 0.850

## C_OP_FadeAndKill

(Fade And Kill, operator, used by 329 game systems)  Fades alpha in and out over the particle's life and removes it at the end.

Fade And Kill  section operator  category Color and alpha  simulated in the preview

- m_flEndFadeInTime  float  typical 0.25  range 0.000 to 1.000
- m_flStartFadeOutTime  float  typical 0.7  range 0.000 to 0.950
- m_flStartAlpha  float  typical 0  range 0.000 to 0.200
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flEndFadeOutTime  float  typical 0.6  range 0.250 to 1.200
- m_flEndAlpha  float  typical 0.1  range 0.100 to 1.000

## C_OP_RenderSound

(Render Sound, renderer, used by 4 game systems)  Plays a sound for the system.

Render Sound  section renderer  category Rendering  not simulated in the preview, kept and saved as is

- m_pszSoundName  string  typical overpass.Inside.Sparks

## C_OP_RenderStandardLight

(Render Standard Light, renderer, used by 16 game systems)  Adds a dynamic light at each particle.

Render Standard Light  section renderer  category Rendering  not simulated in the preview, kept and saved as is

- m_nLightType  enum  typical PARTICLE_LIGHT_TYPE_FX  options PARTICLE_LIGHT_TYPE_FX
- m_flIntensity  float input
- m_vecColorScale  vector
- m_flRadiusMultiplier  float input
- m_flFalloffLinearity  float  typical 1  range 1.000 to 1.000
- m_nAttenuationStyle  enum  typical LIGHT_STYLE_NEW  options LIGHT_STYLE_NEW
- m_nPriority  int  typical 1  range 1.000 to 1.000
- m_bRenderDiffuse  bool  typical false
- m_bCastShadows  bool  typical true

## C_INIT_VelocityRandom

(Velocity Random, initializer, used by 281 game systems)  Gives new particles a random speed and direction.

Velocity Random  section initializer  category Velocity  simulated in the preview

- m_LocalCoordinateSystemSpeedMax  vector  typical 0 0 120
- m_LocalCoordinateSystemSpeedMin  vector  typical -50 -50 50
- m_fSpeedMax  float  typical 1  range 1.000 to 10.000
- m_fSpeedMin  float  typical 1  range 1.000 to 1.000
- m_nControlPointNumber  int  typical 1  range 1.000 to 3.000
- m_flOpEndFadeOutTime  float  typical 0.25  range 0.250 to 0.250

## C_OP_OscillateVector

(Oscillate Vector, operator, used by 101 game systems)  Makes a vector attribute swing back and forth.

Oscillate Vector  section operator  category Remap and attributes  simulated in the preview

- m_RateMin  vector  typical -2 -2 -0.5
- m_RateMax  vector  typical 2 2 0.5
- m_FrequencyMin  vector  typical 0.5 0.5 0.5
- m_flStartTime_max  float  typical 1  range 0.100 to 1.000
- m_flStartTime_min  float  typical 1  range 0.100 to 1.000
- m_bProportional  bool  typical false
- m_FrequencyMax  vector  typical 3 3 3
- m_flOscMult  float  typical 3  range 1.000 to 3.000
- m_flRateScale  float input
- m_flOscAdd  float  typical 0.25  range 0.250 to 0.600
- m_bOffset  bool  typical true
- m_flOpStartFadeInTime  float  typical 2  range 2.000 to 2.000
- m_flOpEndFadeInTime  float  typical 3  range 3.000 to 3.000
- m_flEndTime_min  float  typical 0.5  range 0.300 to 9999.000
- m_flEndTime_max  float  typical 0.95  range 0.950 to 9999.000
- m_bProportionalOp  bool  typical false
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_ON  options PARTICLE_ENDCAP_ENDCAP_ON
- m_nField  int  typical 2  range 2.000 to 2.000

## C_OP_DistanceToTransform

(Distance To Transform, operator, used by 55 game systems)  Sets an attribute from the distance to a control point.

Distance To Transform  section operator  category Collision and limits  simulated in the preview

- m_flOutputMax  float  typical 0  range 0.000 to 10.000
- m_flOutputMin  float  typical 1  range 0.100 to 4.000
- m_nFieldOutput  int  typical 7  range 4.000 to 38.000
- m_flInputMax  float  typical 60  range 4.000 to 8400.000
- m_flInputMin  float  typical 3  range 3.000 to 500.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE, PARTICLE_SET_SCALE_CURRENT_VALUE, PARTICLE_SET_RAMP_CURRENT_VALUE, PARTICLE_SET_ADD_TO_CURRENT_VALUE
- m_TransformStart  object
- m_vecComponentScale  vector
- m_bActiveRange  bool  typical true

## C_OP_DistanceCull

(Distance Cull, operator, used by 20 game systems)  Removes particles that move too far from a control point.

Distance Cull  section operator  category Collision and limits  simulated in the preview

- m_flDistance  float  typical 160  range 60.000 to 1000.000
- m_flOpStartFadeInTime  float  typical 0.95  range 0.950 to 0.950
- m_flOpEndFadeInTime  float  typical 0.95  range 0.950 to 0.950
- m_flOpStartFadeOutTime  float  typical 1  range 1.000 to 1.000
- m_flOpEndFadeOutTime  float  typical 1  range 1.000 to 1.000
- m_flOpFadeOscillatePeriod  float  typical 2  range 2.000 to 2.000
- m_nControlPoint  int  typical 1  range 1.000 to 1.000
- m_bCullInside  bool  typical true

## C_OP_RampScalarLinear

(Ramp Scalar Linear, operator, used by 208 game systems)  Changes a number attribute at a random linear rate.

Ramp Scalar Linear  section operator  category Remap and attributes  simulated in the preview

- m_flStartTime_max  float  typical 0.7  range 0.700 to 0.700
- m_flStartTime_min  float  typical 0.7  range 0.700 to 0.700
- m_RateMax  float  typical -6  range âˆ’10.000 to 900.000
- m_nField  int  typical 16  range 7.000 to 38.000
- m_RateMin  float  typical -6  range âˆ’10.000 to 250.000
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_ON  options PARTICLE_ENDCAP_ENDCAP_ON
- m_flEndTime_min  float  typical 999999  range 999999.000 to 999999.000
- m_flEndTime_max  float  typical 999999  range 999999.000 to 999999.000

## C_OP_RemapSpeed

(Remap Speed, operator, used by 20 game systems)  Sets an attribute from the particle's speed.

Remap Speed  section operator  category Velocity  simulated in the preview

- m_flOutputMax  float  typical 1.2  range 0.100 to 6.000
- m_flOutputMin  float  typical 1  range âˆ’6.000 to 1.000
- m_nFieldOutput  int  typical 26  range 4.000 to 26.000
- m_flInputMax  float  typical 11  range 11.000 to 768.000
- m_flInputMin  float  typical 10  range 9.000 to 100.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE, PARTICLE_SET_ADD_TO_CURRENT_VALUE

## C_INIT_CreateOnModel

(Create On Model, initializer, used by 6 game systems)  Places new particles on the surface or hitboxes of a model held by a control point.

Create On Model  section initializer  category Position and shape  simulated in the preview

- m_nForceInModel  int  typical 1  range 1.000 to 1.000
- m_vecDirectionBias  vector  typical 0 0 0.8
- m_nControlPointNumber  int  typical 1  range 1.000 to 5.000

## C_OP_VelocityDecay

(Velocity Decay, operator, used by 29 game systems)  Slows particles down below a minimum speed.

Velocity Decay  section operator  category Lifetime  simulated in the preview

- m_flMinVelocity  float  typical 0.1  range 0.100 to 0.100

## C_OP_SetVec

(Set Vec, operator, used by 121 game systems)  Sets a vector attribute every frame from a vector input.

Set Vec  section operator  category Remap and attributes  simulated in the preview

- m_InputValue  vector
- m_nOutputField  int  typical 17  range 0.000 to 42.000
- m_nSetMethod  enum  typical PARTICLE_SET_RAMP_CURRENT_VALUE  options PARTICLE_SET_RAMP_CURRENT_VALUE, PARTICLE_SET_ADD_TO_INITIAL_VALUE, PARTICLE_SET_SCALE_INITIAL_VALUE, PARTICLE_SET_ADD_TO_CURRENT_VALUE, PARTICLE_SET_SCALE_CURRENT_VALUE
- m_Lerp  float input

## C_OP_DistanceBetweenCPsToCP

(Distance Between C Ps To CP, pre_emission, used by 51 game systems)  Writes the distance between two control points into another control point.

Distance Between C Ps To CP  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nOutputCP  int  typical 6  range 3.000 to 6.000
- m_flInputMin  float  typical 100  range 50.000 to 400.000
- m_flInputMax  float  typical 800  range 180.000 to 22000.000
- m_flOutputMin  float  typical 1  range 0.050 to 1.000
- m_flOutputMax  float  typical 0  range 0.000 to 1.100
- m_nEndCP  int  typical 5  range 5.000 to 5.000
- m_bSetOnce  bool  typical true
- m_Notes  string  typical Cp 5 is the start of the Shot. This gives us Distance to Impact
- m_bRunOnce  bool  typical true

## C_OP_SetAttributeToScalarExpression

(Set Attribute To Scalar Expression, operator, used by 92 game systems)  Sets an attribute from an expression of two number inputs.

Set Attribute To Scalar Expression  section operator  category Remap and attributes  simulated in the preview

- m_nExpression  enum  typical SCALAR_EXPRESSION_MUL  options SCALAR_EXPRESSION_MUL, SCALAR_EXPRESSION_MIN
- m_flInput1  float input
- m_flInput2  float input
- m_nOutputField  int  typical 26  range 26.000 to 27.000

## C_OP_RotateVector

(Rotate Vector, operator, used by 71 game systems)  Rotates a vector attribute around an axis over time.

Rotate Vector  section operator  category Remap and attributes  simulated in the preview

- m_vecRotAxisMin  vector  typical -1 0 -1
- m_vecRotAxisMax  vector  typical 1 0 1
- m_flRotRateMin  float  typical 700  range âˆ’64.000 to 3500.000
- m_flRotRateMax  float  typical 2000  range 25.000 to 4500.000
- m_flScale  float input

## C_INIT_AgeNoise

(Age Noise, initializer, used by 56 game systems)  Starts new particles at a random age so they do not all look the same.

Age Noise  section initializer  category Movement and forces  simulated in the preview

- m_flAgeMin  float  typical 0.1  range 0.100 to 0.250
- m_flAgeMax  float  typical 0.125  range 0.100 to 0.800
- m_flOpEndFadeInTime  float  typical 0.75  range 0.750 to 0.750
- m_flOpStartFadeInTime  float  typical 0.75  range 0.750 to 0.750
- m_flNoiseScaleLoc  float  typical 0.25  range 0.250 to 100.000
- m_flNoiseScale  float  typical 3  range 0.200 to 10.000

## C_INIT_SequenceLifeTime

(Sequence Life Time, initializer, used by 78 game systems)  Sets each particle's lifetime so its sheet sequence plays exactly once.

Sequence Life Time  section initializer  category Lifetime  not simulated in the preview, kept and saved as is

- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flFramerate  float  typical 20  range 14.000 to 90.000

## C_OP_SetSingleControlPointPosition

(Set Single Control Point Position, pre_emission, used by 511 game systems)  Places a control point at a fixed or relative position.

Set Single Control Point Position  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_vecCP1Pos  vector  typical 0 0 0
- m_bRunOnce  bool  typical true
- m_bSetOnce  bool  typical true
- m_nCP1  int  typical 2  range 0.000 to 50.000
- m_transformInput  object
- m_bUseWorldLocation  bool  typical true
- m_nHeadLocation  int  typical 2  range 2.000 to 7.000
- m_Notes  string  typical HSV For Blue fire

## C_OP_StopAfterCPDuration

(Stop After CP Duration, pre_emission, used by 97 game systems)  Stops the system after a duration, optionally killing its particles.

Stop After CP Duration  section pre_emission  category Lifetime  not simulated in the preview, kept and saved as is

- m_flDuration  float input
- m_bDestroyImmediately  bool  typical true
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_ON  options PARTICLE_ENDCAP_ENDCAP_ON
- m_bPlayEndCap  bool  typical false
- m_bRunOnce  bool  typical true

## C_INIT_InitFromParentKilled

(Init From Parent Killed, initializer, used by 55 game systems)  Starts particles where the parent system's particles died.

Init From Parent Killed  section initializer  category Children and events  simulated in the preview

- m_nAttributeToCopy  int  typical 0  range 0.000 to 38.000

## C_INIT_PositionWarp

(Position Warp, initializer, used by 84 game systems)  Scales new particle positions toward or away from a control point.

Position Warp  section initializer  category Position and shape  simulated in the preview

- m_vecWarpMin  vector  typical -1 -1 1
- m_vecWarpMax  vector  typical -1 -1 1
- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flWarpTime  float  typical 1  range 0.000 to 35.000
- m_flWarpStartTime  float  typical 14  range 0.000 to 14.000
- m_nControlPointNumber  int  typical 44  range 44.000 to 44.000

## C_INIT_Orient2DRelToCP

(Orient 2 D Rel To CP, initializer, used by 39 game systems)  Rotates new particles to face relative to a control point.

Orient 2 D Rel To CP  section initializer  category Control points  simulated in the preview

- m_nCP  int  typical 1  range 1.000 to 7.000
- m_flRotOffset  float  typical 270  range âˆ’90.000 to 270.000
- m_nFieldOutput  int  typical 20  range 12.000 to 20.000

## C_INIT_PositionPlaceOnGround

(Position Place On Ground, initializer, used by 61 game systems)  Drops new particles onto the ground below them.

Position Place On Ground  section initializer  category Position and shape  simulated in the preview

- m_flMaxTraceLength  float input  typical 512  range 20.000 to 600.000
- m_bSetNormal  bool  typical true
- m_CollisionGroupName  string  typical DEBRIS
- m_flOffset  float  typical 1  range 0.100 to 2.000
- m_nTraceMissBehavior  enum  typical PARTICLE_TRACE_MISS_BEHAVIOR_KILL  options PARTICLE_TRACE_MISS_BEHAVIOR_KILL, PARTICLE_TRACE_MISS_BEHAVIOR_NONE
- m_nTraceSet  enum  typical PARTICLE_TRACE_SET_STATIC_AND_KEYFRAMED  options PARTICLE_TRACE_SET_STATIC, PARTICLE_TRACE_SET_STATIC_AND_KEYFRAMED
- m_bTraceAlongNormal  bool  typical true
- m_bOffsetonColOnly  bool  typical true
- m_bIncludeWater  bool  typical true
- m_flOffsetByRadiusFactor  float  typical 0.35  range âˆ’0.100 to 0.350

## C_OP_RenderProjected

(Render Projected, renderer, used by 25 game systems)  Projects a material onto surfaces as a decal.

Render Projected  section renderer  category Rendering  not simulated in the preview, kept and saved as is

- m_flMinProjectionDepth  float  typical -15  range âˆ’30.000 to âˆ’5.000
- m_flMaxProjectionDepth  float  typical 5  range 5.000 to 30.000
- m_bEnableProjectedDepthControls  bool  typical true
- m_bProjectWater  bool  typical false
- m_bOrientToNormal  bool  typical true
- m_MaterialVars  array  typical null
- m_vecProjectedMaterials  array  typical null
- m_hProjectedMaterial  resource  typical materials/effects/scortch_projected_cheap.vmat

## C_OP_ChooseRandomChildrenInGroup

(Choose Random Children In Group, pre_emission, used by 36 game systems)  Enables a random subset of child systems from a group.

Choose Random Children In Group  section pre_emission  category Children and events  not simulated in the preview, kept and saved as is

- m_bRunOnce  bool  typical true
- m_nChildGroupID  int  typical 2  range 0.000 to 2.000
- m_flNumberOfChildren  float input

## C_INIT_CreateSequentialPathV2

(Create Sequential Path V2, initializer, used by 101 game systems)  Places new particles one after another along a path between control points.

Create Sequential Path V2  section initializer  category Position and shape  simulated in the preview

- m_flNumToAssign  float  typical 8  range 8.000 to 20.000
- m_PathParams  object
- m_bLoop  bool  typical false
- m_bSaveOffset  bool  typical true
- m_fMaxDistance  float  typical 1  range 1.000 to 1.000

## C_INIT_PositionWarpScalar

(Position Warp Scalar, initializer, used by 36 game systems)  Scales new particle positions by a number input around a control point.

Position Warp Scalar  section initializer  category Position and shape  simulated in the preview

- m_vecWarpMin  vector  typical 0 1 1
- m_InputValue  float input
- m_nControlPointNumber  int  typical 6  range 1.000 to 6.000
- m_vecWarpMax  vector  typical 2 2 2

## C_INIT_GlobalScale

(Global Scale, initializer, used by 72 game systems)  Scales the radius, position and velocity of new particles together.

Global Scale  section initializer  category Size  simulated in the preview

- m_flScale  float  typical 1.7  range âˆ’1.000 to 250.000
- m_nScaleControlPointNumber  int  typical 45  range 1.000 to 45.000
- m_bScalePosition  bool  typical false
- m_bScaleVelocity  bool  typical false
- m_bScaleRadius  bool  typical false
- m_nControlPointNumber  int  typical 44  range 1.000 to 44.000

## C_INIT_DistanceToCPInit

(Distance To CP Init, initializer, used by 122 game systems)  Sets an attribute from the distance to a control point.

Distance To CP Init  section initializer  category Control points  simulated in the preview

- m_nFieldOutput  int  typical 7  range 1.000 to 39.000
- m_flInputMin  float input  typical 25  range 25.000 to 320.000
- m_flInputMax  float input  typical 350  range 19.000 to 1024.000
- m_nStartCP  int  typical 1  range 1.000 to 6.000
- m_flOutputMin  float input  typical 1  range 0.050 to 60.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_CURRENT_VALUE, PARTICLE_SET_SCALE_INITIAL_VALUE
- m_flOutputMax  float  typical 0.5  range 0.000 to 20.000
- m_flRemapBias  float  typical 0.255  range 0.200 to 0.450
- m_vecDistanceScale  vector  typical 0 1 0
- m_bActiveRange  bool  typical true

## C_INIT_VelocityFromCP

(Velocity From CP, initializer, used by 9 game systems)  Takes velocity from a control point's value.

Velocity From CP  section initializer  category Control points  not simulated in the preview, kept and saved as is

- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_nControlPoint  int  typical 2  range 1.000 to 2.000
- m_flVelocityScale  float  typical 150  range 0.500 to 150.000
- m_velocityInput  vector
- m_transformInput  object
- m_bDirectionOnly  bool  typical true

## C_INIT_InheritVelocity

(Inherit Velocity, initializer, used by 33 game systems)  Gives new particles the velocity of a control point.

Inherit Velocity  section initializer  category Velocity  simulated in the preview

- m_flOpTimeOffsetMax  float  typical 1  range 1.000 to 1.000
- m_flVelocityScale  float  typical 0.5  range 0.080 to 2.000
- m_nControlPointNumber  int  typical 1  range 1.000 to 3.000
- m_flOpStrength  float input

## C_INIT_InitSkinnedPositionFromCPSnapshot

(Init Skinned Position From CP Snapshot, initializer, used by 15 game systems)  Places new particles on a skinned snapshot of a model.

Init Skinned Position From CP Snapshot  section initializer  category Control points  simulated in the preview

- m_bCopyAlpha  bool  typical true
- m_bSetRadius  bool  typical true
- m_flMaxNormalVelocity  float  typical 1  range âˆ’30.000 to 30.000
- m_flBoneVelocity  float  typical 1  range 0.250 to 1.000
- m_flBoneVelocityMax  float  typical 100  range 35.000 to 200.000
- m_nSnapshotControlPointNumber  int  typical 43  range 2.000 to 43.000
- m_flIncrement  float  typical 0  range 0.000 to 8.000
- m_nSnapShotStartPoint  int  typical 2000  range 1500.000 to 2000.000
- m_bRandom  bool  typical true
- m_bSetNormal  bool  typical true
- m_nIndexType  enum  typical SNAPSHOT_INDEX_DIRECT  options SNAPSHOT_INDEX_DIRECT
- m_flReadIndex  float input
- m_nControlPointNumber  int  typical 44  range 24.000 to 44.000

## C_INIT_InitFromCPSnapshot

(Init From CP Snapshot, initializer, used by 298 game systems)  Copies positions and other attributes from a control point snapshot.

Init From CP Snapshot  section initializer  category Control points  simulated in the preview

- m_nAttributeToRead  int  typical 0  range 0.000 to 34.000
- m_nAttributeToWrite  int  typical 3  range 1.000 to 34.000
- m_nControlPointNumber  int  typical 5  range 1.000 to 21.000
- m_bLocalSpaceAngles  bool  typical true
- m_nLocalSpaceCP  int  typical 1  range âˆ’1.000 to 11.000
- m_Notes  string  typical Fraction from ray trace to wall 0 - 1 - Max Size
- m_bRandom  bool  typical true
- m_nSnapShotIncrement  float input
- m_nRandomSeed  int  typical 1  range 1.000 to 1.000
- m_bReverse  bool  typical true

## C_OP_MovementSkinnedPositionFromCPSnapshot

(Movement Skinned Position From CP Snapshot, operator, used by 6 game systems)  Moves particles to the skinned positions in a control point's snapshot.

Movement Skinned Position From CP Snapshot  section operator  category Control points  not simulated in the preview, kept and saved as is

- m_flInterpolation  float input
- m_nSnapshotControlPointNumber  int  typical 5  range 0.000 to 5.000
- m_nRandomSeed  int  typical 1  range 1.000 to 1.000
- m_bSetNormal  bool  typical true
- m_flIncrement  float input
- m_nIndexType  enum  typical SNAPSHOT_INDEX_DIRECT  options SNAPSHOT_INDEX_DIRECT
- m_flReadIndex  float input

## C_OP_RenderRopes

(Render Ropes, renderer, used by 166 game systems)  Draws particles as a connected rope or beam.

Render Ropes  section renderer  category Rendering  simulated in the preview

- m_vecTexturesInput  array  typical null
- m_flTextureVWorldSize  float input  typical 3999.999756  range 1.000 to 10000000.000
- m_flSelfIllumAmount  float input  typical 1  range 1.000 to 1.000
- m_flDiffuseAmount  float input  typical 0  range 0.000 to 0.000
- m_bSaturateColorPreAlphaBlend  bool  typical false
- m_flAddSelfAmount  float input
- m_flOverbrightFactor  float input  typical 15  range 3.000 to 15.000
- m_flTextureVScrollRate  float input  typical -19999.998047  range âˆ’19999.998 to 1000.000
- m_bOnlyRenderInEffectsBloomPass  bool  typical true
- m_flRadiusScale  float input  typical 0.5  range 0.500 to 0.500
- m_nMaxTesselation  int  typical 1  range 1.000 to 120.000
- m_vecColorScale  vector
- m_nOutputBlendMode  enum  typical PARTICLE_OUTPUT_BLEND_MODE_ADD  options PARTICLE_OUTPUT_BLEND_MODE_HALF_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_ADD, PARTICLE_OUTPUT_BLEND_MODE_NEG_HALF_BLEND_ADD, PARTICLE_OUTPUT_BLEND_MODE_MOD2X, PARTICLE_OUTPUT_BLEND_MODE_ALPHA, PARTICLE_OUTPUT_BLEND_MODE_BLEND_ADD
- m_nFeatheringMode  enum  typical PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL  options PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL, PARTICLE_DEPTH_FEATHERING_ON_REQUIRED
- m_flFeatheringMaxDist  float input
- m_bEnableFadingAndClamping  bool  typical true
- m_flMaxSize  float  typical 0.1  range 0.030 to 0.100
- m_flStartFadeSize  float  typical 0.0625  range 0.015 to 0.063
- m_flEndFadeSize  float  typical 0.3125  range 0.025 to 0.313
- m_flStartFadeDot  float  typical 0.9975  range 0.900 to 0.998
- m_nSelfIllumPerParticle  int  typical 26  range 26.000 to 26.000
- m_flEndFadeDot  float  typical 1  range 0.995 to 1.000
- m_nOrientationType  enum  typical PARTICLE_ORIENTATION_ALIGN_TO_PARTICLE_NORMAL  options PARTICLE_ORIENTATION_SCREENALIGN_TO_PARTICLE_NORMAL, PARTICLE_ORIENTATION_SCREEN_Z_ALIGNED, PARTICLE_ORIENTATION_WORLD_Z_ALIGNED, PARTICLE_ORIENTATION_ALIGN_TO_PARTICLE_NORMAL
- m_flAnimationRate  float  typical 1  range 0.050 to 1.000
- m_nScalarFieldForTextureCoordinate  int  typical 18  range 11.000 to 27.000
- m_flMinSize  float  typical 0.001  range 0.001 to 0.001
- m_nAlpha2Field  int  typical 27  range 7.000 to 27.000
- m_bCannotBeRefracted  bool  typical false
- m_bDrawAsOpaque  bool  typical true
- m_flAlphaScale  float input
- m_nMinTesselation  int  typical 2  range 2.000 to 64.000
- m_flTessScale  float  typical 2  range 0.000 to 50.000
- m_bOnlyRenderInEffecsGameOverlay  bool  typical true
- m_bReverseZBuffering  bool  typical true
- m_bGenerateNormals  bool  typical true
- m_bGammaCorrectVertexColors  bool  typical false
- m_bUseMixedResolutionRendering  bool  typical true
- m_nAnimationType  enum  typical ANIMATION_TYPE_FIT_LIFETIME  options ANIMATION_TYPE_FIT_LIFETIME
- m_nLightingControlPoint  int  typical 0  range 0.000 to 0.000
- m_flTextureVOffset  float input
- m_bDisableOperator  bool  typical true
- m_flRadiusTaper  float  typical 5  range 2.000 to 50.000
- m_bUseScalarForTextureCoordinate  bool  typical true
- m_flScalarAttributeTextureCoordScale  float  typical 2  range 2.000 to 500.000
- m_nHSVShiftControlPoint  int  typical 17  range 17.000 to 17.000
- m_bClosedLoop  bool  typical true
- m_flDepthBias  float  typical -5  range âˆ’5.000 to âˆ’5.000
- m_nColorBlendType  enum  typical PARTICLE_COLOR_BLEND_MIN  options PARTICLE_COLOR_BLEND_MIN
- m_bOnlyRenderInEffectsWaterPass  bool  typical true
- m_bDisableZBuffering  bool  typical true

## C_OP_NormalizeVector

(Normalize Vector, operator, used by 7 game systems)  Rescales a vector attribute to a fixed length.

Normalize Vector  section operator  category Remap and attributes  simulated in the preview

- m_nFieldOutput  int  typical 21  range 21.000 to 21.000

## C_OP_MaxVelocity

(Max Velocity, operator, used by 116 game systems)  Caps how fast particles can move.

Max Velocity  section operator  category Velocity  simulated in the preview

- m_flMaxVelocity  float  typical 300  range 1.000 to 2200.000
- m_flOpStrength  float input
- m_flMinVelocity  float  typical 5  range 5.000 to 5.000

## C_INIT_InheritFromParentParticles

(Inherit From Parent Particles, initializer, used by 288 game systems)  Copies an attribute from the matching particle in the parent system.

Inherit From Parent Particles  section initializer  category Children and events  simulated in the preview

- m_nFieldOutput  int  typical 6  range 0.000 to 21.000
- m_nRandomSeed  int  typical 12  range 12.000 to 1234567.000
- m_nIncrement  int  typical 3  range 2.000 to 3.000
- m_bRandomDistribution  bool  typical true
- m_flScale  float  typical 0.5  range 0.500 to 3.000

## C_OP_Orient2DRelToCP

(Orient 2 D Rel To CP, operator, used by 5 game systems)  Rolls particles to face a control point in screen space.

Orient 2 D Rel To CP  section operator  category Control points  not simulated in the preview, kept and saved as is

- m_flRotOffset  float  typical 90  range 90.000 to 90.000

## C_INIT_NormalOffset

(Normal Offset, initializer, used by 34 game systems)  Offsets the normal of new particles randomly.

Normal Offset  section initializer  category Position and shape  simulated in the preview

- m_OffsetMin  vector  typical -4 -4 -4
- m_OffsetMax  vector  typical 4 4 4
- m_bNormalize  bool  typical true
- m_bLocalCoords  bool  typical true
- m_nControlPointNumber  int  typical 3  range 3.000 to 3.000

## C_OP_DecayOffscreen

(Decay Offscreen, operator, used by 2 game systems)  Kills particles that stay off screen for longer than a set time.

Decay Offscreen  section operator  category Lifetime  not simulated in the preview, kept and saved as is


## C_OP_SetPerChildControlPoint

(Set Per Child Control Point, operator, used by 14 game systems)  Gives each child system a control point taken from a particle.

Set Per Child Control Point  section operator  category Children and events  not simulated in the preview, kept and saved as is

- m_nNumControlPoints  int  typical 7  range 5.000 to 20.000
- m_nFirstControlPoint  int  typical 1  range 1.000 to 10.000
- m_nOrientationField  int  typical 21  range 21.000 to 21.000
- m_bNumBasedOnParticleCount  bool  typical true
- m_nFirstSourcePoint  float input
- m_bSetOrientation  bool  typical true

## C_OP_LerpScalar

(Lerp Scalar, operator, used by 19 game systems)  Blends a number attribute toward a value over a span of the particle's life.

Lerp Scalar  section operator  category Remap and attributes  simulated in the preview

- m_nFieldOutput  int  typical 4  range 4.000 to 12.000
- m_flOutput  float input
- m_flEndTime  float  typical 0.65  range 0.010 to 0.800
- m_flStartTime  float  typical 0.15  range 0.150 to 0.150

## C_OP_MaintainEmitter

(Maintain Emitter, emitter, used by 62 game systems)  Keeps a set number of particles alive, emitting new ones as old ones die.

Maintain Emitter  section emitter  category Emission  simulated in the preview

- m_nParticlesToMaintain  float input  typical 1  range 1.000 to 256.000
- m_nSnapshotControlPoint  int  typical 12  range 0.000 to 21.000
- m_flOpStrength  float input
- m_flScale  float input
- m_flOpStartFadeOutTime  float  typical 6  range 6.000 to 8.000
- m_flOpEndFadeOutTime  float  typical 7  range 5.000 to 10.000
- m_bEmitInstantaneously  bool  typical true
- m_flEmissionRate  float  typical 10  range 10.000 to 300.000
- m_flEmissionDuration  float input
- m_flStartTime  float  typical 0.1  range 0.100 to 0.100

## C_OP_LockToBone

(Lock To Bone, operator, used by 8 game systems)  Keeps particles attached to bones of a model.

Lock To Bone  section operator  category Position and shape  not simulated in the preview, kept and saved as is

- m_flLifeTimeFadeEnd  float  typical 0.1  range 0.100 to 2.000
- m_flLifeTimeFadeStart  float  typical 0.125  range 0.025 to 0.125
- m_nControlPointNumber  int  typical 1  range 1.000 to 1.000
- m_modelInput  object
- m_HitboxSetName  string  typical cstrike

## C_INIT_CreationNoise

(Creation Noise, initializer, used by 62 game systems)  Sets an attribute from noise sampled at creation.

Creation Noise  section initializer  category Movement and forces  simulated in the preview

- m_flNoiseScale  float  typical 1  range 0.200 to 15.000
- m_flNoiseScaleLoc  float  typical 1  range 0.050 to 3.000
- m_flOutputMin  float  typical -0.25  range âˆ’720.000 to 18.000
- m_flOutputMax  float  typical 720  range 0.500 to 720.000
- m_nFieldOutput  int  typical 34  range 1.000 to 34.000
- m_vecOffsetLoc  vector  typical 23 523 23523
- m_flWorldTimeScale  float  typical 2  range 1.000 to 234.000
- m_flOffset  float  typical 324  range 324.000 to 324.000

## C_OP_Cull

(Cull, operator, used by 8 game systems)  Removes a random share of particles.

Cull  section operator  category Collision and limits  simulated in the preview

- m_flCullPerc  float  typical 0.6  range 0.600 to 0.900
- m_flCullEnd  float  typical 0.1  range 0.100 to 0.100
- m_flCullStart  float  typical 0.5  range 0.500 to 0.500

## C_INIT_LifespanFromVelocity

(Lifespan From Velocity, initializer, used by 13 game systems)  Sets each particle's lifetime from how long its velocity takes to reach a surface.

Lifespan From Velocity  section initializer  category Lifetime  not simulated in the preview, kept and saved as is

- m_flMaxTraceLength  float  typical 2000  range 600.000 to 2048.000
- m_CollisionGroupName  string  typical DEBRIS
- m_flTraceOffset  float  typical -400  range âˆ’400.000 to âˆ’400.000
- m_flTraceTolerance  float  typical 48  range 48.000 to 88.000
- m_nMaxPlanes  int  typical 48  range 48.000 to 64.000
- m_vecComponentScale  vector  typical 0.98 0.98 0.98

## C_INIT_CreateFromPlaneCache

(Create From Plane Cache, initializer, used by 9 game systems)  Places new particles on cached planes from the world around a control point.

Create From Plane Cache  section initializer  category Collision and limits  not simulated in the preview, kept and saved as is

- m_vecOffsetMax  vector  typical 18 18 0
- m_vecOffsetMin  vector  typical -18 -18 0

## C_OP_MovementPlaceOnGround

(Movement Place On Ground, operator, used by 7 game systems)  Keeps particles on the ground below them, with an offset and lerp rate.

Movement Place On Ground  section operator  category Movement and forces  not simulated in the preview, kept and saved as is

- m_bIncludeWater  bool  typical true
- m_flMaxTraceLength  float  typical 2200  range 100.000 to 2200.000
- m_CollisionGroupName  string  typical DEBRIS
- m_flLerpRate  float  typical 10  range 10.000 to 10.000
- m_flOffset  float  typical 1  range 1.000 to 1.000
- m_nTraceMissBehavior  enum  typical PARTICLE_TRACE_MISS_BEHAVIOR_KILL  options PARTICLE_TRACE_MISS_BEHAVIOR_KILL, PARTICLE_TRACE_MISS_BEHAVIOR_NONE
- m_flTolerance  float  typical 1  range 1.000 to 1.000
- m_flTraceOffset  float  typical 1  range 1.000 to 1.000

## C_OP_RemapCPtoScalar

(Remap C Pto Scalar, operator, used by 11 game systems)  Sets a number attribute from one component of a control point.

Remap C Pto Scalar  section operator  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_nCPInput  int  typical 1  range 1.000 to 21.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_CURRENT_VALUE  options PARTICLE_SET_SCALE_CURRENT_VALUE, PARTICLE_SET_SCALE_INITIAL_VALUE
- m_flOutputMax  float  typical 100  range 100.000 to 100.000
- m_nField  int  typical 2  range 2.000 to 2.000
- m_nFieldOutput  int  typical 7  range 7.000 to 7.000

## C_OP_DampenToCP

(Dampen To CP, operator, used by 37 game systems)  Slows particles as they get close to a control point.

Dampen To CP  section operator  category Control points  simulated in the preview

- m_flScale  float  typical 0.2  range âˆ’1.000 to 0.500
- m_flRange  float  typical 200  range 5.000 to 500.000
- m_nControlPointNumber  int  typical 1  range 1.000 to 1.000
- m_flOpEndFadeOutTime  float  typical 0.5  range 0.500 to 0.500
- m_flOpStartFadeOutTime  float  typical 0.25  range 0.250 to 0.250

## C_INIT_RemapTransformToVector

(Remap Transform To Vector, initializer, used by 15 game systems)  Turns a control point's transform into a particle vector attribute.

Remap Transform To Vector  section initializer  category Remap and attributes  simulated in the preview

- m_nFieldOutput  int  typical 6  range 6.000 to 17.000
- m_vInputMax  vector  typical 255 255 255
- m_vOutputMax  vector  typical 1 1 1
- m_TransformInput  object
- m_LocalSpaceTransform  object

## C_OP_LerpToOtherAttribute

(Lerp To Other Attribute, operator, used by 56 game systems)  Blends one attribute toward another over time.

Lerp To Other Attribute  section operator  category Remap and attributes  simulated in the preview

- m_flInterpolation  float input
- m_nFieldInputFrom  int  typical 30  range 0.000 to 32.000
- m_nFieldInput  int  typical 17  range 15.000 to 32.000
- m_nFieldOutput  int  typical 21  range 2.000 to 21.000
- m_flOpStartFadeOutTime  float  typical 1  range 1.000 to 1.000
- m_flOpEndFadeOutTime  float  typical 1  range 1.000 to 1.000
- m_flOpStrength  float input

## C_OP_EnableChildrenFromParentParticleCount

(Enable Children From Parent Particle Count, pre_emission, used by 11 game systems)  Enables child systems as the parent emits particles.

Enable Children From Parent Particle Count  section pre_emission  category Children and events  not simulated in the preview, kept and saved as is

- m_nNumChildrenToEnable  float input  typical 10  range 10.000 to 10.000
- m_bDisableChildren  bool  typical true

## C_OP_PointVectorAtNextParticle

(Point Vector At Next Particle, operator, used by 4 game systems)  Points a vector attribute at the next particle in the list.

Point Vector At Next Particle  section operator  category Position and shape  not simulated in the preview, kept and saved as is


## C_INIT_CreateFromParentParticles

(Create From Parent Particles, initializer, used by 40 game systems)  Places new particles at the positions of the parent system's particles.

Create From Parent Particles  section initializer  category Children and events  simulated in the preview

- m_flVelocityScale  float  typical 1  range âˆ’1.000 to 4.000
- m_bRandomDistribution  bool  typical true
- m_nRandomSeed  int  typical 12  range 12.000 to 12.000
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_OFF  options PARTICLE_ENDCAP_ENDCAP_OFF
- m_bSubFrame  bool  typical false

## C_OP_SetControlPointOrientation

(Set Control Point Orientation, pre_emission, used by 94 game systems)  Sets a control point's orientation, fixed or random.

Set Control Point Orientation  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_bSetOnce  bool  typical true
- m_nCP  int  typical 11  range 3.000 to 11.000
- m_vecRotation  vector  typical 0 90 0
- m_vecRotationB  vector  typical 0 90 0
- m_bUseWorldLocation  bool  typical true
- m_nHeadLocation  int  typical 1  range 1.000 to 1.000
- m_bRunOnce  bool  typical true

## C_OP_SetControlPointToPlayer

(Set Control Point To Player, pre_emission, used by 57 game systems)  Places a control point at the local player.

Set Control Point To Player  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nCP1  int  typical 12  range 3.000 to 12.000
- m_bOrientToEyes  bool  typical true

## C_OP_RemapDotProductToScalar

(Remap Dot Product To Scalar, operator, used by 35 game systems)  Sets an attribute from the angle between two control point directions.

Remap Dot Product To Scalar  section operator  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_nInputCP1  int  typical 11  range 1.000 to 11.000
- m_nInputCP2  int  typical 12  range 1.000 to 12.000
- m_nFieldOutput  int  typical 18  range 1.000 to 27.000
- m_flInputMin  float  typical -1  range âˆ’1.000 to 1.000
- m_flInputMax  float  typical -1  range âˆ’1.000 to 0.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE
- m_flOutputMin  float  typical -1  range âˆ’1.000 to 360.000
- m_flOutputMax  float  typical -360  range âˆ’360.000 to 1800.000
- m_bActiveRange  bool  typical true
- m_bUseParticleNormal  bool  typical true

## C_INIT_InitFloatCollection

(Init Float Collection, initializer, used by 46 game systems)  Sets a number attribute for a collection of particles.

Init Float Collection  section initializer  category Remap and attributes  simulated in the preview

- m_InputValue  float input
- m_nOutputField  int  typical 18  range 1.000 to 39.000

## C_OP_SetFromCPSnapshot

(Set From CP Snapshot, operator, used by 33 game systems)  Copies attributes from a control point's snapshot to particles each frame.

Set From CP Snapshot  section operator  category Control points  not simulated in the preview, kept and saved as is

- m_nAttributeToWrite  int  typical 34  range 2.000 to 34.000
- m_nControlPointNumber  int  typical 1  range 1.000 to 21.000
- m_nAttributeToRead  int  typical 0  range 0.000 to 21.000
- m_flInterpolation  float input
- m_bReverse  bool  typical true

## C_OP_RenderCables

(Render Cables, renderer, used by 9 game systems)  Draws particles as connected cables with a material that tiles along their length.

Render Cables  section renderer  category Rendering  not simulated in the preview, kept and saved as is

- m_flTextureRepeatsPerSegment  float input
- m_hMaterial  resource  typical materials/cable/csgo_placeholder_cable.vmat
- m_nMaxTesselation  int  typical 4  range 4.000 to 4.000
- m_nRoundness  int  typical 0  range 0.000 to 0.000
- m_LightingTransform  object
- m_flTessScale  float  typical 0  range 0.000 to 0.100
- m_nTextureRepetitionMode  enum  typical TEXTURE_REPETITION_PATH  options TEXTURE_REPETITION_PATH
- m_nMinTesselation  int  typical 0  range 0.000 to 0.000

## C_OP_DifferencePreviousParticle

(Difference Previous Particle, operator, used by 1 game systems)  Sets an attribute from the difference to the previous particle.

Difference Previous Particle  section operator  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_flInputMax  float  typical 30  range 30.000 to 30.000
- m_flOutputMin  float  typical 0.5  range 0.500 to 0.500
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_CURRENT_VALUE  options PARTICLE_SET_SCALE_CURRENT_VALUE

## C_OP_Noise

(Noise, operator, used by 25 game systems)  Sets a number attribute from moving noise.

Noise  section operator  category Movement and forces  simulated in the preview

- m_nFieldOutput  int  typical 16  range 5.000 to 18.000
- m_flOutputMin  float  typical 1  range âˆ’2.000 to 2.000
- m_flOutputMax  float  typical 2  range 0.080 to 300.000
- m_fl4NoiseScale  float  typical 0.5  range 0.500 to 1.000
- m_bAdditive  bool  typical true
- m_flNoiseAnimationTimeScale  float  typical 15  range 15.000 to 15.000

## C_OP_SetFloatCollection

(Set Float Collection, operator, used by 20 game systems)  Sets a number attribute for a collection every frame.

Set Float Collection  section operator  category Remap and attributes  simulated in the preview

- m_InputValue  float input
- m_nOutputField  int  typical 10  range 10.000 to 10.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE

## C_INIT_CreateSpiralSphere

(Create Spiral Sphere, initializer, used by 2 game systems)  Places new particles on a sphere in spiral bands, with optional outward speed.

Create Spiral Sphere  section initializer  category Position and shape  not simulated in the preview, kept and saved as is

- m_nDensity  int  typical 4  range 4.000 to 10.000
- m_flInitialRadius  float  typical 8  range 8.000 to 100.000
- m_flInitialSpeedMin  float  typical 550  range 50.000 to 550.000
- m_flInitialSpeedMax  float  typical 650  range 50.000 to 650.000

## C_OP_SetControlPointToHMD

(Set Control Point To HMD, pre_emission, used by 2 game systems)  Places a control point at the VR headset.

Set Control Point To HMD  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nCP1  int  typical 8  range 8.000 to 8.000

## C_INIT_CreateFromCPs

(Create From C Ps, initializer, used by 2 game systems)  Places new particles at a range of control points in turn.

Create From C Ps  section initializer  category Position and shape  not simulated in the preview, kept and saved as is

- m_nMinCP  int  typical 1  range 1.000 to 1.000
- m_nMaxCP  int  typical 4  range 4.000 to 4.000

## C_OP_RemapCPtoVector

(Remap C Pto Vector, operator, used by 78 game systems)  Sets a vector attribute from a control point's value.

Remap C Pto Vector  section operator  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_nCPInput  int  typical 16  range 1.000 to 16.000
- m_nFieldOutput  int  typical 6  range 6.000 to 22.000
- m_vInputMax  vector  typical 255 255 255
- m_vOutputMax  vector  typical 1 1 1
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE
- m_flOpStrength  float input

## C_OP_MovementLoopInsideSphere

(Movement Loop Inside Sphere, operator, used by 1 game systems)  Wraps particles that leave a sphere around a control point back inside it.

Movement Loop Inside Sphere  section operator  category Movement and forces  not simulated in the preview, kept and saved as is

- m_flDistance  float input

## C_OP_SetCPOrientationToPointAtCP

(Set CP Orientation To Point At CP, pre_emission, used by 17 game systems)  Turns a control point so it faces another control point.

Set CP Orientation To Point At CP  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nInputCP  int  typical 12  range 0.000 to 12.000
- m_nOutputCP  int  typical 3  range 1.000 to 5.000

## C_OP_EndCapDecay

(End Cap Decay, operator, used by 39 game systems)  Removes particles when the system enters its end cap.

End Cap Decay  section operator  category Lifetime  simulated in the preview

- m_flOpTimeScaleMin  float  typical 0  range 0.000 to 0.000
- m_flOpTimeScaleMax  float  typical 0  range 0.000 to 0.000

## C_OP_CalculateVectorAttribute

(Calculate Vector Attribute, operator, used by 22 game systems)  Builds a vector attribute from other attributes and control points.

Calculate Vector Attribute  section operator  category Remap and attributes  simulated in the preview

- m_nControlPointInput1  object
- m_Notes  string  typical Calculate proper normal to player. We don't want planets to change location
- m_vFinalOutputScale  vector  typical 1 1 0.25
- m_nFieldInput2  int  typical 2  range 2.000 to 2.000
- m_nFieldInput1  int  typical 30  range 30.000 to 30.000
- m_flInputScale1  float  typical 5  range 5.000 to 5.000
- m_flInputScale2  float  typical 1  range 1.000 to 1.000
- m_nFieldOutput  int  typical 0  range 0.000 to 0.000
- m_vStartValue  vector  typical 1 0 0

## C_OP_SetToCP

(Set To CP, operator, used by 1 game systems)  Moves particles to a control point with an offset.

Set To CP  section operator  category Control points  not simulated in the preview, kept and saved as is

- m_nControlPointNumber  int  typical 3  range 3.000 to 3.000

## C_OP_ControlPointToRadialScreenSpace

(Control Point To Radial Screen Space, pre_emission, used by 1 game systems)  Places a control point on a ring in screen space around another one.

Control Point To Radial Screen Space  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nCPOut  int  typical 5  range 5.000 to 5.000
- m_nCPIn  int  typical 3  range 3.000 to 3.000

## C_OP_RemapTransformVisibilityToScalar

(Remap Transform Visibility To Scalar, operator, used by 1 game systems)  Sets a number attribute from how visible a control point is on screen.

Remap Transform Visibility To Scalar  section operator  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_nFieldOutput  int  typical 16  range 16.000 to 16.000
- m_TransformInput  object

## C_OP_RampScalarLinearSimple

(Ramp Scalar Linear Simple, operator, used by 85 game systems)  Changes a number attribute at a fixed linear rate.

Ramp Scalar Linear Simple  section operator  category Remap and attributes  simulated in the preview

- m_Rate  float  typical -10  range âˆ’10.000 to 60.000
- m_flEndTime  float  typical 99999999  range 0.150 to 99999999.000
- m_nField  int  typical 16  range 7.000 to 39.000
- m_nOpEndCapState  enum  typical PARTICLE_ENDCAP_ENDCAP_ON  options PARTICLE_ENDCAP_ENDCAP_ON

## C_OP_AlphaDecay

(Alpha Decay, operator, used by 5 game systems)  Removes particles once their alpha falls below a threshold.

Alpha Decay  section operator  category Lifetime  simulated in the preview

- m_flMinAlpha  float  typical -0.1  range âˆ’0.100 to âˆ’0.100

## C_INIT_RemapInitialDirectionToTransformToVector

(Remap Initial Direction To Transform To Vector, initializer, used by 15 game systems)  Stores the direction to a control point as a vector attribute.

Remap Initial Direction To Transform To Vector  section initializer  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_nFieldOutput  int  typical 21  range 17.000 to 21.000
- m_bNormalize  bool  typical true

## C_OP_RenderOmni2Light

(Render Omni 2 Light, renderer, used by 5 game systems)  Adds an omni or spot light at each particle using the newer light model.

Render Omni 2 Light  section renderer  category Rendering  not simulated in the preview, kept and saved as is

- m_flBrightnessLumens  float input
- m_flSkirt  float input
- m_flRange  float input
- m_hLightCookie  resource  typical materials/effects/c4_bomb_led_cookie.vtex
- m_vColorBlend  vector

## C_OP_RemapTransformOrientationToRotations

(Remap Transform Orientation To Rotations, operator, used by 5 game systems)  Sets particle rotations from a control point's orientation.

Remap Transform Orientation To Rotations  section operator  category Rotation  not simulated in the preview, kept and saved as is

- m_bUseQuat  bool  typical true
- m_TransformInput  object
- m_vecRotation  vector  typical 0 -90 0
- m_flOpStrength  float input

## C_INIT_VelocityRadialRandom

(Velocity Radial Random, initializer, used by 5 game systems)  Gives new particles a random speed away from a control point.

Velocity Radial Random  section initializer  category Velocity  not simulated in the preview, kept and saved as is

- m_fSpeedMin  float  typical -50  range âˆ’375.000 to 37.500
- m_fSpeedMax  float  typical -50  range âˆ’500.000 to 12.500
- m_vecLocalCoordinateSystemSpeedScale  vector  typical 1 1 0

## C_OP_ClampScalar

(Clamp Scalar, operator, used by 71 game systems)  Keeps a number attribute between a minimum and maximum.

Clamp Scalar  section operator  category Collision and limits  simulated in the preview

- m_nFieldOutput  int  typical 10  range 7.000 to 18.000
- m_flOutputMax  float  typical 30  range 8.000 to 150.000
- m_flOutputMin  float  typical 1  range âˆ’1.000 to 20.000

## C_OP_SetChildControlPoints

(Set Child Control Points, operator, used by 10 game systems)  Places child systems' control points at particle positions.

Set Child Control Points  section operator  category Children and events  not simulated in the preview, kept and saved as is

- m_nFirstControlPoint  int  typical 1  range 1.000 to 9.000
- m_nNumControlPoints  int  typical 12  range 2.000 to 15.000
- m_nFirstSourcePoint  int  typical 1  range 1.000 to 1.000

## C_OP_InheritFromParentParticlesV2

(Inherit From Parent Particles V2, operator, used by 31 game systems)  Copies an attribute from the parent system's particles every frame.

Inherit From Parent Particles V2  section operator  category Children and events  simulated in the preview

- m_nFieldOutput  int  typical 33  range 0.000 to 38.000
- m_nMissingParentBehavior  enum  typical MISSING_PARENT_KILL  options MISSING_PARENT_KILL, MISSING_PARENT_FIND_NEW

## C_OP_PlaneCull

(Plane Cull, operator, used by 27 game systems)  Removes particles that cross a plane.

Plane Cull  section operator  category Collision and limits  simulated in the preview

- m_flPlaneOffset  float  typical 50  range âˆ’2.000 to 80.000
- m_vecPlaneDirection  vector  typical 0 0 -1

## C_OP_RemapVelocityToVector

(Remap Velocity To Vector, operator, used by 3 game systems)  Sets a vector attribute from each particle's velocity.

Remap Velocity To Vector  section operator  category Velocity  not simulated in the preview, kept and saved as is

- m_nFieldOutput  int  typical 21  range 21.000 to 21.000
- m_bNormalize  bool  typical true

## C_OP_DistanceBetweenTransforms

(Distance Between Transforms, operator, used by 11 game systems)  Sets a number attribute from the distance between two control points.

Distance Between Transforms  section operator  category Collision and limits  not simulated in the preview, kept and saved as is

- m_nFieldOutput  int  typical 16  range 12.000 to 40.000
- m_flInputMax  float  typical 10240  range 10240.000 to 10240.000
- m_flOutputMin  float  typical 0.1  range 0.100 to 0.100
- m_flOutputMax  float  typical 7  range 7.000 to 7.000
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE
- m_TransformEnd  object
- m_TransformStart  object
- m_flInputMin  float input

## C_INIT_NormalAlignToCP

(Normal Align To CP, initializer, used by 14 game systems)  Aligns the normal of new particles to a control point's orientation.

Normal Align To CP  section initializer  category Control points  not simulated in the preview, kept and saved as is

- m_nControlPointAxis  enum  typical PARTICLE_CP_AXIS_NEGATIVE_Y  options PARTICLE_CP_AXIS_NEGATIVE_Z, PARTICLE_CP_AXIS_Z, PARTICLE_CP_AXIS_NEGATIVE_Y, PARTICLE_CP_AXIS_NEGATIVE_X

## C_OP_RadiusDecay

(Radius Decay, operator, used by 7 game systems)  Removes particles once their radius falls below a threshold.

Radius Decay  section operator  category Lifetime  simulated in the preview

- m_flMinRadius  float  typical 13  range 0.000 to 13.000

## C_INIT_VelocityFromNormal

(Velocity From Normal, initializer, used by 65 game systems)  Sets velocity along the particle's normal.

Velocity From Normal  section initializer  category Velocity  simulated in the preview

- m_fSpeedMin  float  typical 1  range âˆ’200.000 to 100.000
- m_fSpeedMax  float  typical -5  range âˆ’150.000 to 150.000

## C_INIT_CreateAlongPath

(Create Along Path, initializer, used by 25 game systems)  Places new particles along the path between control points.

Create Along Path  section initializer  category Position and shape  simulated in the preview

- m_PathParams  object
- m_bSaveOffset  bool  typical true

## C_OP_RemapTransformOrientationToYaw

(Remap Transform Orientation To Yaw, operator, used by 2 game systems)  Sets particle yaw from a control point's orientation.

Remap Transform Orientation To Yaw  section operator  category Rotation  not simulated in the preview, kept and saved as is

- m_TransformInput  object

## C_INIT_RemapParticleCountToScalar

(Remap Particle Count To Scalar, initializer, used by 9 game systems)  Sets a number attribute from the particle's spawn index.

Remap Particle Count To Scalar  section initializer  category Remap and attributes  simulated in the preview

- m_nInputMin  int  typical 5  range 3.000 to 5.000
- m_flOutputMin  float  typical 1  range 1.000 to 2.000
- m_flOutputMax  float  typical 0  range 0.000 to 0.500
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE
- m_nFieldOutput  int  typical 18  range 7.000 to 26.000
- m_nInputMax  int  typical 3  range 1.000 to 8.000

## C_OP_MaintainSequentialPath

(Maintain Sequential Path, operator, used by 4 game systems)  Keeps particles spread evenly along a path between two control points.

Maintain Sequential Path  section operator  category Position and shape  not simulated in the preview, kept and saved as is

- m_flNumToAssign  float  typical 10  range 2.000 to 32.000
- m_PathParams  object
- m_flOpStartFadeOutTime  float  typical 0.05  range 0.050 to 0.050
- m_flOpEndFadeOutTime  float  typical 0.25  range 0.250 to 0.250
- m_bUseParticleCount  bool  typical true

## C_OP_RemapScalar

(Remap Scalar, operator, used by 3 game systems)  Remaps one number attribute into another through an input and output range.

Remap Scalar  section operator  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_nFieldInput  int  typical 8  range 8.000 to 8.000
- m_flOutputMin  float  typical 3.5  range 0.100 to 3.500
- m_flOutputMax  float  typical 0  range 0.000 to 0.000
- m_nFieldOutput  int  typical 7  range 7.000 to 10.000

## C_OP_OrientTo2dDirection

(Orient To 2d Direction, operator, used by 19 game systems)  Turns particles to face the direction they move in.

Orient To 2d Direction  section operator  category Rotation  simulated in the preview

- m_flRotOffset  float  typical -45  range âˆ’45.000 to 180.000

## C_OP_SetCPtoVector

(Set C Pto Vector, operator, used by 1 game systems)  Sets a vector attribute from a control point's position.

Set C Pto Vector  section operator  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_nFieldOutput  int  typical 17  range 17.000 to 17.000

## C_OP_SetControlPointsToModelParticles

(Set Control Points To Model Particles, operator, used by 18 game systems)  Places control points at the particles of another system.

Set Control Points To Model Particles  section operator  category Control points  not simulated in the preview, kept and saved as is

- m_bSkin  bool  typical true
- m_nFirstControlPoint  int  typical 44  range 24.000 to 45.000
- m_AttachmentName  string  typical primary
- m_bAttachment  bool  typical true

## C_OP_SetGravityToCP

(Set Gravity To CP, pre_emission, used by 3 game systems)  Places a control point along the gravity direction from another one.

Set Gravity To CP  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nCPOutput  int  typical 17  range 14.000 to 17.000
- m_bSetZDown  bool  typical false

## C_OP_SetControlPointToVectorExpression

(Set Control Point To Vector Expression, pre_emission, used by 4 game systems)  Sets a control point from an expression of two vector inputs.

Set Control Point To Vector Expression  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nExpression  enum  typical VECTOR_EXPRESSION_INPUT_1  options VECTOR_EXPRESSION_INPUT_1
- m_nOutputCP  int  typical 17  range 6.000 to 17.000
- m_vInput1  vector
- m_bNormalizedOutput  bool  typical true
- m_vInput2  vector

## C_OP_DistanceBetweenVecs

(Distance Between Vecs, operator, used by 3 game systems)  Sets a number attribute from the distance between two vector inputs.

Distance Between Vecs  section operator  category Collision and limits  not simulated in the preview, kept and saved as is

- m_vecPoint1  vector
- m_vecPoint2  vector
- m_flOutputMin  float input
- m_flOutputMax  float input
- m_nFieldOutput  int  typical 18  range 16.000 to 18.000
- m_flInputMax  float input
- m_nSetMethod  enum  typical PARTICLE_SET_SCALE_INITIAL_VALUE  options PARTICLE_SET_SCALE_INITIAL_VALUE

## C_INIT_InitialRepulsionVelocity

(Initial Repulsion Velocity, initializer, used by 5 game systems)  Pushes new particles away from nearby surfaces found by traces.

Initial Repulsion Velocity  section initializer  category Velocity  not simulated in the preview, kept and saved as is

- m_nControlPointNumber  int  typical 11  range 11.000 to 11.000
- m_flTraceLength  float  typical 48  range 48.000 to 48.000
- m_bInherit  bool  typical true
- m_CollisionGroupName  string  typical DEBRIS
- m_vecOutputMax  vector  typical 3 3 3
- m_nChildCP  int  typical 1  range 1.000 to 1.000

## C_INIT_SetAttributeToScalarExpression

(Set Attribute To Scalar Expression, initializer, used by 4 game systems)  Sets an attribute from an expression of two number inputs.

Set Attribute To Scalar Expression  section initializer  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_nExpression  enum  typical SCALAR_EXPRESSION_DIVIDE  options SCALAR_EXPRESSION_DIVIDE
- m_flInput1  float input
- m_flInput2  float input
- m_flOutputRemap  float input
- m_nOutputField  int  typical 27  range 27.000 to 27.000

## C_OP_RenderGpuImplicit

(Render Gpu Implicit, renderer, used by 1 game systems)  Draws particles as a GPU-built implicit surface that blends nearby particles together.

Render Gpu Implicit  section renderer  category Rendering  not simulated in the preview, kept and saved as is

- m_bUsePerParticleRadius  bool  typical true
- m_nVertexCountKb  int  typical 170  range 170.000 to 170.000
- m_nIndexCountKb  int  typical 287  range 287.000 to 287.000
- m_fGridSize  float input
- m_fIsosurfaceThreshold  float input
- m_hMaterial  resource  typical materials/dev/visualize_implicit.vmat

## C_OP_ColorInterpolateRandom

(Color Interpolate Random, operator, used by 1 game systems)  Fades particle color toward a random color picked between two colors.

Color Interpolate Random  section operator  category Color and alpha  not simulated in the preview, kept and saved as is

- m_ColorFadeMin  color  typical 122 73 208
- m_ColorFadeMax  color  typical 96 96 233
- m_flFadeEndTime  float  typical 0.5  range 0.500 to 0.500
- m_flFadeStartTime  float  typical 0.75  range 0.750 to 0.750

## C_OP_RemapCrossProductOfTwoVectorsToVector

(Remap Cross Product Of Two Vectors To Vector, operator, used by 1 game systems)  Sets a vector attribute to the cross product of two vector inputs.

Remap Cross Product Of Two Vectors To Vector  section operator  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_InputVec1  vector
- m_InputVec2  vector
- m_nFieldOutput  int  typical 30  range 30.000 to 30.000
- m_bNormalize  bool  typical true

## C_OP_RemapSpeedtoCP

(Remap Speedto CP, pre_emission, used by 4 game systems)  Writes a control point's speed into a component of another control point.

Remap Speedto CP  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nOutControlPointNumber  int  typical 2  range 1.000 to 2.000
- m_flInputMax  float  typical 10  range 10.000 to 10.000
- m_flOutputMax  float  typical 2  range 2.000 to 2.000

## C_OP_RemapCPVelocityToVector

(Remap CP Velocity To Vector, operator, used by 1 game systems)  Sets a vector attribute from a control point's velocity.

Remap CP Velocity To Vector  section operator  category Control points  not simulated in the preview, kept and saved as is

- m_nFieldOutput  int  typical 17  range 17.000 to 17.000

## C_OP_SetVectorAttributeToVectorExpression

(Set Vector Attribute To Vector Expression, operator, used by 2 game systems)  Sets a vector attribute each frame from an expression of two vector inputs.

Set Vector Attribute To Vector Expression  section operator  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_vInput1  vector
- m_vInput2  vector
- m_nOutputField  int  typical 2  range 2.000 to 17.000

## C_OP_RemapControlPointOrientationToRotation

(Remap Control Point Orientation To Rotation, operator, used by 13 game systems)  Turns a control point's orientation into particle rotation.

Remap Control Point Orientation To Rotation  section operator  category Control points  not simulated in the preview, kept and saved as is


## C_OP_ControlpointLight

(Controlpoint Light, operator, used by 11 game systems)  Lights particles from up to four control points acting as point lights.

Controlpoint Light  section operator  category Color and alpha  not simulated in the preview, kept and saved as is

- m_bClampLowerRange  bool  typical true
- m_LightZeroDist1  float  typical 1500  range 800.000 to 5000.000
- m_LightFiftyDist1  float  typical 500  range 150.000 to 2250.000
- m_bLightDynamic1  bool  typical true
- m_LightColor1  color  typical 93 93 93 null
- m_nControlPoint1  int  typical 1  range 1.000 to 7.000
- m_flOpStartFadeOutTime  float  typical 0.01  range 0.005 to 0.100
- m_flOpEndFadeOutTime  float  typical 0.01  range 0.005 to 0.100
- m_flOpFadeOscillatePeriod  float  typical 10  range 3.750 to 16.000
- m_vecCPOffset1  vector  typical 150 0 0
- m_flScale  float  typical 0.5  range 0.400 to 0.800
- m_bUseNormal  bool  typical true
- m_nControlPoint2  int  typical 9  range 9.000 to 9.000
- m_vecCPOffset2  vector  typical -500 -200 50
- m_LightColor2  color  typical 71 88 92 null
- m_LightFiftyDist2  float  typical 150  range 150.000 to 150.000
- m_LightZeroDist2  float  typical 1200  range 1200.000 to 1200.000
- m_flOpEndFadeInTime  float  typical 0.03  range 0.030 to 0.030
- m_bLightType1  bool  typical true

## C_INIT_ColorLitPerParticle

(Color Lit Per Particle, initializer, used by 20 game systems)  Sets each particle's color, tinted by the lighting at its position.

Color Lit Per Particle  section initializer  category Color and alpha  not simulated in the preview, kept and saved as is

- m_ColorMin  color  typical 255 243 215 15
- m_ColorMax  color  typical 255 232 176 15
- m_TintMax  color  typical 85 85 85 15
- m_flLightAmplification  float  typical 1.5  range 1.500 to 1.500
- m_TintMin  color  typical 61 61 61 0
- m_flTintPerc  float  typical 0.75  range 0.750 to 0.750

## C_INIT_RtEnvCull

(Rt Env Cull, initializer, used by 34 game systems)  Removes new particles whose path to a control point is blocked by the world.

Rt Env Cull  section initializer  category Collision and limits  not simulated in the preview, kept and saved as is

- m_bCullOnMiss  bool  typical true
- m_bLifeAdjust  bool  typical true
- m_bUseVelocity  bool  typical true
- m_vecTestNormal  vector  typical 0 0 -1
- m_RtEnvName  string  typical PRECIPITATIONBLOCKER

## C_OP_DecayMaintainCount

(Decay Maintain Count, operator, used by 1 game systems)  Kills the oldest particles so no more than a set count stay alive.

Decay Maintain Count  section operator  category Lifetime  not simulated in the preview, kept and saved as is


## C_INIT_ScaleVelocity

(Scale Velocity, initializer, used by 24 game systems)  Scales the velocity of new particles.

Scale Velocity  section initializer  category Size  simulated in the preview

- m_vecScale  vector

## C_INIT_CreateSequentialPath

(Create Sequential Path, initializer, used by 9 game systems)  Places new particles along a path between two control points, one step per particle.

Create Sequential Path  section initializer  category Position and shape  simulated in the preview

- m_flNumToAssign  float  typical 8  range 2.000 to 32.000
- m_PathParams  object
- m_fMaxDistance  float  typical 2  range 2.000 to 2.000

## C_OP_SetControlPointToCenter

(Set Control Point To Center, pre_emission, used by 18 game systems)  Places a control point at the center of the system's particles.

Set Control Point To Center  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nCP1  int  typical 10  range 10.000 to 10.000

## C_OP_VelocityMatchingForce

(Velocity Matching Force, operator, used by 2 game systems)  Steers particles toward the direction and speed of nearby particles.

Velocity Matching Force  section operator  category Velocity  not simulated in the preview, kept and saved as is

- m_flDirScale  float  typical 0.025  range 0.025 to 0.025
- m_flSpdScale  float  typical 0.02  range 0.020 to 0.050

## C_OP_RestartAfterDuration

(Restart After Duration, operator, used by 21 game systems)  Restarts the system's emission after a duration.

Restart After Duration  section operator  category Lifetime  not simulated in the preview, kept and saved as is

- m_flDurationMin  float  typical 1  range 0.050 to 1.000
- m_bOnlyChildren  bool  typical true
- m_flDurationMax  float  typical 0.25  range 0.250 to 0.500

## C_OP_LightningSnapshotGenerator

(Lightning Snapshot Generator, pre_emission, used by 4 game systems)  Builds a branching lightning path into a control point's snapshot.

Lightning Snapshot Generator  section pre_emission  category Position and shape  not simulated in the preview, kept and saved as is

- m_nCPStartPnt  int  typical 5  range 5.000 to 5.000
- m_nCPEndPnt  int  typical 6  range 6.000 to 6.000
- m_flSegments  float input
- m_flOffset  float input
- m_flRecalcRate  float input
- m_flSplitRate  float input
- m_flBranchTwist  float input
- m_flRadiusStart  float input
- m_flRadiusEnd  float input
- m_nBranchBehavior  enum  typical PARTICLE_LIGHTNING_BRANCH_ENDPOINT_DIR  options PARTICLE_LIGHTNING_BRANCH_ENDPOINT_DIR

## C_OP_ConnectParentParticleToNearest

(Connect Parent Particle To Nearest, operator, used by 6 game systems)  Moves each particle toward the nearest particle of the parent system.

Connect Parent Particle To Nearest  section operator  category Children and events  not simulated in the preview, kept and saved as is

- m_nFirstControlPoint  int  typical 6  range 6.000 to 6.000
- m_nSecondControlPoint  int  typical 5  range 5.000 to 5.000

## C_OP_MovementRotateParticleAroundAxis

(Movement Rotate Particle Around Axis, operator, used by 18 game systems)  Orbits particles around an axis through a control point.

Movement Rotate Particle Around Axis  section operator  category Movement and forces  simulated in the preview

- m_vecRotAxis  vector
- m_flRotRate  float input
- m_flOpStrength  float input
- m_TransformInput  object
- m_bLocalSpace  bool  typical true

## C_OP_SetPerChildControlPointFromAttribute

(Set Per Child Control Point From Attribute, operator, used by 15 game systems)  Gives each child system a control point from a particle attribute.

Set Per Child Control Point From Attribute  section operator  category Children and events  not simulated in the preview, kept and saved as is

- m_nFirstControlPoint  int  typical 1  range 1.000 to 22.000
- m_nAttributeToRead  int  typical 11  range 9.000 to 18.000
- m_nNumControlPoints  int  typical 5  range 5.000 to 5.000
- m_bNumBasedOnParticleCount  bool  typical true
- m_nCPField  int  typical 1  range 1.000 to 1.000

## C_OP_OscillateVectorSimple

(Oscillate Vector Simple, operator, used by 5 game systems)  Makes a vector attribute swing at a single rate.

Oscillate Vector Simple  section operator  category Remap and attributes  simulated in the preview

- m_Rate  vector  typical 100 100 100
- m_Frequency  vector  typical 30 30 30
- m_flOscMult  float  typical 3  range 3.000 to 3.000
- m_flOpStrength  float input

## C_INIT_CreateOnGrid

(Create On Grid, initializer, used by 48 game systems)  Places new particles on a grid of points.

Create On Grid  section initializer  category Position and shape  simulated in the preview

- m_nXCount  float input
- m_nZCount  float input
- m_nXSpacing  float input
- m_nZSpacing  float input
- m_bCenter  bool  typical false

## C_INIT_RadiusFromCPObject

(Radius From CP Object, initializer, used by 1 game systems)  Sets each particle's radius from the size of the object at a control point.

Radius From CP Object  section initializer  category Control points  not simulated in the preview, kept and saved as is

- m_flOpStrength  float input

## C_INIT_SetVectorAttributeToVectorExpression

(Set Vector Attribute To Vector Expression, initializer, used by 13 game systems)  Sets a vector attribute from an expression of two vector inputs.

Set Vector Attribute To Vector Expression  section initializer  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_nExpression  enum  typical VECTOR_EXPRESSION_CROSSPRODUCT  options VECTOR_EXPRESSION_SUBTRACT, VECTOR_EXPRESSION_CROSSPRODUCT
- m_vInput1  vector
- m_vInput2  vector
- m_nOutputField  int  typical 2  range 2.000 to 2.000

## C_OP_RemapDirectionToCPToVector

(Remap Direction To CP To Vector, operator, used by 2 game systems)  Sets a vector attribute to the direction from each particle to a control point.

Remap Direction To CP To Vector  section operator  category Control points  not simulated in the preview, kept and saved as is

- m_nCP  int  typical 3  range 3.000 to 3.000
- m_nFieldOutput  int  typical 17  range 17.000 to 17.000
- m_bNormalize  bool  typical true

## C_OP_SetFloatAttributeToVectorExpression

(Set Float Attribute To Vector Expression, operator, used by 3 game systems)  Sets a number attribute from an expression of two vector inputs, such as a length or dot product.

Set Float Attribute To Vector Expression  section operator  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_vInput1  vector
- m_vInput2  vector
- m_flOutputRemap  float input
- m_nOutputField  int  typical 7  range 7.000 to 40.000

## C_INIT_MoveBetweenPoints

(Move Between Points, initializer, used by 19 game systems)  Moves new particles from their start toward a control point over their life.

Move Between Points  section initializer  category Movement and forces  simulated in the preview

- m_flSpeedMin  float input  typical 10000  range 10000.000 to 10000.000
- m_flSpeedMax  float input  typical 10000  range 10000.000 to 10000.000
- m_nEndControlPointNumber  int  typical 32  range 32.000 to 32.000
- m_flEndSpread  float input

## C_OP_RemapModelVolumetoCP

(Remap Model Volumeto CP, pre_emission, used by 1 game systems)  Writes the volume or size of the model at a control point into another control point.

Remap Model Volumeto CP  section pre_emission  category Control points  not simulated in the preview, kept and saved as is

- m_nOutControlPointNumber  int  typical 0  range 0.000 to 0.000

## C_INIT_InitVecCollection

(Init Vec Collection, initializer, used by 11 game systems)  Sets a vector attribute for a collection of particles.

Init Vec Collection  section initializer  category Remap and attributes  not simulated in the preview, kept and saved as is

- m_InputValue  vector
- m_nOutputField  int  typical 21  range 21.000 to 21.000

## C_INIT_InitialSequenceFromModel

(Initial Sequence From Model, initializer, used by 1 game systems)  Takes the starting sequence from a model's animation.

Initial Sequence From Model  section initializer  category Sequences and sheets  not simulated in the preview, kept and saved as is

- m_nFieldOutput  int  typical 13  range 13.000 to 13.000
- m_flInputMax  float  typical 99998  range 99998.000 to 99998.000
- m_flOutputMax  float  typical 99999  range 99999.000 to 99999.000
- m_flOutputMin  float  typical 1  range 1.000 to 1.000

## C_OP_SnapshotSkinToBones

(Snapshot Skin To Bones, operator, used by 1 game systems)  Moves particles with the bones of a model's skinned snapshot.

Snapshot Skin To Bones  section operator  category Position and shape  not simulated in the preview, kept and saved as is

- m_nControlPointNumber  int  typical 44  range 44.000 to 44.000
- m_flLifeTimeFadeStart  float  typical 0.15  range 0.150 to 0.150
- m_flLifeTimeFadeEnd  float  typical 0.25  range 0.250 to 0.250

## C_OP_SelectivelyEnableChildren

(Selectively Enable Children, pre_emission, used by 2 game systems)  Enables or disables child systems from a control point value.

Selectively Enable Children  section pre_emission  category Children and events  not simulated in the preview, kept and saved as is

- m_nNumChildrenToEnable  float input

## C_INIT_CreateInEpitrochoid

(Create In Epitrochoid, initializer, used by 1 game systems)  Places new particles on an epitrochoid curve around a control point.

Create In Epitrochoid  section initializer  category Position and shape  not simulated in the preview, kept and saved as is

- m_flParticleDensity  float input
- m_flOffset  float input
- m_flRadius1  float input
- m_flRadius2  float input
- m_bUseCount  bool  typical true
- m_bUseLocalCoords  bool  typical true

## C_INIT_CreateOnModelAtHeight

(Create On Model At Height, initializer, used by 8 game systems)  Places new particles on a model's surface at a chosen height.

Create On Model At Height  section initializer  category Position and shape  simulated in the preview

- m_nHeightCP  int  typical 8  range 8.000 to 8.000
- m_bForceZ  bool  typical true
- m_HitboxSetName  string  typical cstrike
- m_vecHitBoxScale  vector
- m_flHitboxVelocityScale  float input
- m_flMaxBoneVelocity  float input
- m_bPreferMovingBoxes  bool  typical true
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

## C_OP_FadeAndKillForTracers

(Fade And Kill For Tracers, operator, used by 7 game systems)  Fade and kill tuned for bullet tracers.

Fade And Kill For Tracers  section operator  category Color and alpha  simulated in the preview

- m_flStartFadeInTime  float  typical 0.2  range 0.150 to 0.200
- m_flStartAlpha  float  typical 0  range 0.000 to 0.000
- m_flStartFadeOutTime  float  typical 0.95  range 0.950 to 0.950
- m_flEndFadeInTime  float  typical 0.3  range 0.250 to 0.350