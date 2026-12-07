#include "assets/particles/particles.h"
#include "assets/source2/source2.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

const assets::particle_class_name assets::particle_classes [ ] = {

	{ L"C_OP_InstantaneousEmitter", particle_kind::EMIT_INSTANT },
	{ L"C_OP_ContinuousEmitter", particle_kind::EMIT_CONTINUOUS },
	{ L"C_OP_NoiseEmitter", particle_kind::EMIT_CONTINUOUS },
	{ L"C_OP_MaintainEmitter", particle_kind::EMIT_MAINTAIN },
	{ L"C_INIT_CreateWithinSphere", particle_kind::INIT_SPHERE },
	{ L"C_INIT_CreateWithinSphereTransform", particle_kind::INIT_SPHERE },
	{ L"C_INIT_CreateOnModel", particle_kind::INIT_SPHERE },
	{ L"C_INIT_CreateOnModelAtHeight", particle_kind::INIT_SPHERE },
	{ L"C_INIT_CreateWithinCapsuleTransform", particle_kind::INIT_SPHERE },
	{ L"C_INIT_CreateWithinBox", particle_kind::INIT_BOX },
	{ L"C_INIT_RandomLifeTime", particle_kind::INIT_LIFETIME },
	{ L"C_INIT_RandomRadius", particle_kind::INIT_RADIUS },
	{ L"C_INIT_RandomAlpha", particle_kind::INIT_ALPHA },
	{ L"C_INIT_RandomColor", particle_kind::INIT_COLOR },
	{ L"C_INIT_RandomRotation", particle_kind::INIT_ROTATION },
	{ L"C_INIT_RandomRotationSpeed", particle_kind::INIT_ROTATION_SPEED },
	{ L"C_INIT_RandomSequence", particle_kind::INIT_SEQUENCE },
	{ L"C_INIT_InitFloat", particle_kind::INIT_FLOAT },
	{ L"C_INIT_InitVec", particle_kind::INIT_VECTOR },
	{ L"C_INIT_VelocityRandom", particle_kind::INIT_VELOCITY },
	{ L"C_INIT_RandomTrailLength", particle_kind::INIT_TRAIL },
	{ L"C_INIT_PositionOffset", particle_kind::INIT_OFFSET },
	{ L"C_INIT_RingWave", particle_kind::INIT_RING },
	{ L"C_OP_Decay", particle_kind::OP_DECAY },
	{ L"C_OP_BasicMovement", particle_kind::OP_MOVEMENT },
	{ L"C_OP_FadeIn", particle_kind::OP_FADE_IN },
	{ L"C_OP_FadeOut", particle_kind::OP_FADE_OUT },
	{ L"C_OP_FadeInSimple", particle_kind::OP_FADE_IN_SIMPLE },
	{ L"C_OP_FadeOutSimple", particle_kind::OP_FADE_OUT_SIMPLE },
	{ L"C_OP_FadeAndKill", particle_kind::OP_FADE_AND_KILL },
	{ L"C_OP_FadeAndKillForTracers", particle_kind::OP_FADE_AND_KILL },
	{ L"C_OP_InterpolateRadius", particle_kind::OP_RADIUS },
	{ L"C_OP_ColorInterpolate", particle_kind::OP_COLOR },
	{ L"C_OP_Spin", particle_kind::OP_SPIN },
	{ L"C_OP_SpinUpdate", particle_kind::OP_SPIN_UPDATE },
	{ L"C_OP_OscillateScalar", particle_kind::OP_OSCILLATE_SCALAR },
	{ L"C_OP_OscillateScalarSimple", particle_kind::OP_OSCILLATE_SCALAR },
	{ L"C_OP_OscillateVector", particle_kind::OP_OSCILLATE_VECTOR },
	{ L"C_OP_OscillateVectorSimple", particle_kind::OP_OSCILLATE_VECTOR },
	{ L"C_OP_AlphaDecay", particle_kind::OP_ALPHA_DECAY },
	{ L"C_OP_LerpScalar", particle_kind::OP_LERP_SCALAR },
	{ L"C_OP_LerpEndCapScalar", particle_kind::OP_LERP_SCALAR },
	{ L"C_OP_LerpVector", particle_kind::OP_LERP_VECTOR },
	{ L"C_OP_VelocityDecay", particle_kind::OP_VELOCITY_DECAY },
	{ L"C_OP_SetFloat", particle_kind::OP_SET_FLOAT },
	{ L"C_OP_RampScalarLinear", particle_kind::OP_RAMP_SCALAR },
	{ L"C_OP_RampScalarLinearSimple", particle_kind::OP_RAMP_SCALAR },
	{ L"C_OP_SetVec", particle_kind::OP_SET_VECTOR },
	{ L"C_OP_MaxVelocity", particle_kind::OP_MAX_VELOCITY },
	{ L"C_OP_ClampScalar", particle_kind::OP_CLAMP_SCALAR },
	{ L"C_INIT_InitialVelocityNoise", particle_kind::INIT_VELOCITY_NOISE },
	{ L"C_INIT_ScaleVelocity", particle_kind::INIT_SCALE_VELOCITY },
	{ L"C_INIT_AgeNoise", particle_kind::INIT_AGE_NOISE },
	{ L"C_INIT_GlobalScale", particle_kind::INIT_GLOBAL_SCALE },
	{ L"C_INIT_RandomYawFlip", particle_kind::NOTHING },
	{ L"C_INIT_RandomSecondSequence", particle_kind::NOTHING },
	{ L"C_OP_PositionLock", particle_kind::NOTHING },
	{ L"C_INIT_InheritVelocity", particle_kind::NOTHING },
	{ L"C_INIT_Orient2DRelToCP", particle_kind::INIT_ORIENT_CP },
	{ L"C_OP_Orient2DRelToCP", particle_kind::OP_ORIENT_CP },
	{ L"C_OP_MovementPlaceOnGround", particle_kind::OP_GROUND },
	{ L"C_OP_SetFromCPSnapshot", particle_kind::NOTHING },
	{ L"C_OP_MovementSkinnedPositionFromCPSnapshot", particle_kind::NOTHING },
	{ L"C_OP_LockToBone", particle_kind::NOTHING },
	{ L"C_OP_SnapshotSkinToBones", particle_kind::NOTHING },
	{ L"C_OP_RenderSound", particle_kind::NOTHING },
	{ L"C_OP_SetControlPointToHMD", particle_kind::NOTHING },
	{ L"C_OP_ControlpointLight", particle_kind::NOTHING },
	{ L"C_INIT_InitialRepulsionVelocity", particle_kind::NOTHING },
	{ L"C_OP_SetControlPointToImpactPoint", particle_kind::NOTHING },
	{ L"C_OP_LightningSnapshotGenerator", particle_kind::NOTHING },
	{ L"C_INIT_VelocityRadialRandom", particle_kind::INIT_VELOCITY_RADIAL },
	{ L"C_INIT_InitVecCollection", particle_kind::INIT_VECTOR },
	{ L"C_OP_SetControlPointsToModelParticles", particle_kind::OP_MODEL_CPS },
	{ L"C_INIT_InitFloatCollection", particle_kind::INIT_FLOAT },
	{ L"C_OP_SetFloatCollection", particle_kind::OP_SET_FLOAT },
	{ L"C_INIT_InheritFromParentParticles", particle_kind::INIT_INHERIT },
	{ L"C_INIT_InitFromParentKilled", particle_kind::INIT_FROM_KILLED },
	{ L"C_INIT_CreateFromParentParticles", particle_kind::INIT_INHERIT },
	{ L"C_INIT_DistanceToCPInit", particle_kind::INIT_DISTANCE_CP },
	{ L"C_INIT_PositionWarp", particle_kind::INIT_WARP },
	{ L"C_INIT_PositionWarpScalar", particle_kind::INIT_WARP },
	{ L"C_INIT_NormalOffset", particle_kind::INIT_NORMAL_OFFSET },
	{ L"C_INIT_CreationNoise", particle_kind::INIT_CREATION_NOISE },
	{ L"C_INIT_InitFromCPSnapshot", particle_kind::INIT_SNAPSHOT },
	{ L"C_INIT_InitSkinnedPositionFromCPSnapshot", particle_kind::INIT_SNAPSHOT },
	{ L"C_OP_InheritFromParentParticlesV2", particle_kind::OP_INHERIT },
	{ L"C_OP_InheritFromParentParticles", particle_kind::OP_INHERIT },
	{ L"C_OP_Noise", particle_kind::OP_NOISE },
	{ L"C_OP_VectorNoise", particle_kind::OP_VECTOR_NOISE },
	{ L"C_OP_LerpToOtherAttribute", particle_kind::OP_LERP_ATTRIBUTE },
	{ L"C_OP_SetAttributeToScalarExpression", particle_kind::OP_EXPRESSION },
	{ L"C_INIT_SetAttributeToScalarExpression", particle_kind::INIT_EXPRESSION },
	{ L"C_OP_PointVectorAtNextParticle", particle_kind::OP_POINT_NEXT },
	{ L"C_OP_RemapVelocityToVector", particle_kind::OP_VELOCITY_VECTOR },
	{ L"C_OP_DistanceBetweenVecs", particle_kind::OP_VECTOR_DISTANCE },
	{ L"C_OP_SetFloatAttributeToVectorExpression", particle_kind::OP_VECTOR_FLOAT },
	{ L"C_OP_RemapDirectionToCPToVector", particle_kind::OP_DIRECTION_CP },
	{ L"C_INIT_CreateSpiralSphere", particle_kind::INIT_SPIRAL },
	{ L"C_INIT_CreateFromCPs", particle_kind::INIT_FROM_CPS },
	{ L"C_OP_EnableChildrenFromParentParticleCount", particle_kind::PRE_ENABLE_CHILDREN },
	{ L"C_OP_SelectivelyEnableChildren", particle_kind::PRE_ENABLE_CHILDREN },
	{ L"C_OP_SetControlPointToVectorExpression", particle_kind::PRE_CP_EXPRESSION },
	{ L"C_OP_SetGravityToCP", particle_kind::PRE_GRAVITY_CP },
	{ L"C_OP_MaintainSequentialPath", particle_kind::OP_PATH },
	{ L"C_OP_VelocityMatchingForce", particle_kind::OP_VELOCITY_MATCH },
	{ L"C_OP_DecayOffscreen", particle_kind::NOTHING },
	{ L"C_OP_ColorInterpolateRandom", particle_kind::OP_COLOR_RANDOM },
	{ L"C_OP_RemapCrossProductOfTwoVectorsToVector", particle_kind::OP_CROSS },
	{ L"C_INIT_CreateInEpitrochoid", particle_kind::INIT_EPITROCHOID },
	{ L"C_OP_MovementLoopInsideSphere", particle_kind::OP_LOOP_SPHERE },
	{ L"C_OP_DifferencePreviousParticle", particle_kind::OP_DIFFERENCE_PREVIOUS },
	{ L"C_OP_RemapSpeedtoCP", particle_kind::PRE_SPEED_CP },
	{ L"C_OP_ConnectParentParticleToNearest", particle_kind::OP_CONNECT_PARENT },
	{ L"C_INIT_RadiusFromCPObject", particle_kind::INIT_RADIUS_OBJECT },
	{ L"C_OP_RemapModelVolumetoCP", particle_kind::PRE_MODEL_VOLUME },
	{ L"C_INIT_InitialSequenceFromModel", particle_kind::INIT_SEQUENCE_MODEL },
	{ L"C_OP_ControlPointToRadialScreenSpace", particle_kind::PRE_RADIAL_SCREEN },
	{ L"C_OP_RemapCPVelocityToVector", particle_kind::OP_CP_VELOCITY },
	{ L"C_OP_SetCPtoVector", particle_kind::OP_CP_TO_VECTOR },
	{ L"C_OP_RemapTransformVisibilityToScalar", particle_kind::OP_VISIBILITY },
	{ L"C_OP_DistanceToTransform", particle_kind::OP_DISTANCE_CP },
	{ L"C_OP_PlaneCull", particle_kind::OP_PLANE_CULL },
	{ L"C_OP_DistanceCull", particle_kind::OP_DISTANCE_CULL },
	{ L"C_OP_DampenToCP", particle_kind::OP_DAMPEN_CP },
	{ L"C_OP_RadiusDecay", particle_kind::OP_RADIUS_DECAY },
	{ L"C_OP_EndCapDecay", particle_kind::OP_END_CAP_DECAY },
	{ L"C_OP_EndCapTimedDecay", particle_kind::OP_END_CAP_TIMED },
	{ L"C_INIT_CreateSequentialPathV2", particle_kind::INIT_PATH },
	{ L"C_INIT_CreateSequentialPath", particle_kind::INIT_PATH },
	{ L"C_INIT_CreateAlongPath", particle_kind::INIT_PATH },
	{ L"C_INIT_MoveBetweenPoints", particle_kind::INIT_MOVE_BETWEEN },
	{ L"C_INIT_CreateOnGrid", particle_kind::INIT_GRID },
	{ L"C_INIT_RemapParticleCountToScalar", particle_kind::INIT_COUNT_REMAP },
	{ L"C_INIT_RemapScalarToVector", particle_kind::INIT_SCALAR_TO_VECTOR },
	{ L"C_OP_RemapSpeed", particle_kind::OP_REMAP_SPEED },
	{ L"C_OP_Cull", particle_kind::OP_CULL },
	{ L"C_OP_MovementRotateParticleAroundAxis", particle_kind::OP_ROTATE_AXIS },
	{ L"C_OP_NormalizeVector", particle_kind::OP_NORMALIZE },
	{ L"C_INIT_PositionPlaceOnGround", particle_kind::INIT_GROUND },
	{ L"C_INIT_RemapTransformToVector", particle_kind::INIT_TRANSFORM_VECTOR },
	{ L"C_INIT_VelocityFromNormal", particle_kind::INIT_NORMAL_VELOCITY },
	{ L"C_OP_CalculateVectorAttribute", particle_kind::OP_VECTOR_ATTRIBUTE },
	{ L"C_OP_OrientTo2dDirection", particle_kind::OP_ORIENT_2D },
	{ L"C_INIT_SequenceLifeTime", particle_kind::INIT_SEQUENCE_LIFE },
	{ L"C_OP_RemapCPtoVector", particle_kind::OP_REMAP_CP_VECTOR },
	{ L"C_OP_RemapCPtoScalar", particle_kind::OP_REMAP_CP_SCALAR },
	{ L"C_OP_RemapDotProductToScalar", particle_kind::OP_DOT_PRODUCT },
	{ L"C_OP_RestartAfterDuration", particle_kind::OP_RESTART },
	{ L"C_OP_DistanceBetweenTransforms", particle_kind::OP_CP_DISTANCE },
	{ L"C_OP_SetToCP", particle_kind::OP_SET_TO_CP },
	{ L"C_OP_DecayMaintainCount", particle_kind::OP_DECAY_MAINTAIN },
	{ L"C_OP_RemapScalar", particle_kind::OP_REMAP_SCALAR },
	{ L"C_INIT_RtEnvCull", particle_kind::NOTHING },
	{ L"C_OP_SetSingleControlPointPosition", particle_kind::PRE_SET_CP },
	{ L"C_OP_SetControlPointPositions", particle_kind::PRE_SET_CPS },
	{ L"C_OP_DistanceBetweenCPsToCP", particle_kind::PRE_CP_DISTANCE },
	{ L"C_OP_RemapCPtoCP", particle_kind::PRE_REMAP_CP },
	{ L"C_OP_StopAfterCPDuration", particle_kind::PRE_STOP_AFTER },
	{ L"C_OP_SetControlPointToPlayer", particle_kind::PRE_PLAYER },
	{ L"C_OP_SetControlPointToCenter", particle_kind::PRE_CENTER },
	{ L"C_OP_ChooseRandomChildrenInGroup", particle_kind::PRE_CHOOSE_CHILDREN },
	{ L"C_OP_SetPerChildControlPoint", particle_kind::OP_CHILD_CP },
	{ L"C_OP_SetPerChildControlPointFromAttribute", particle_kind::OP_CHILD_CP },
	{ L"C_OP_SetChildControlPoints", particle_kind::OP_CHILD_CPS },
	{ L"C_INIT_ColorLitPerParticle", particle_kind::INIT_COLOR },
	{ L"C_OP_SetControlPointOrientation", particle_kind::PRE_CP_ORIENT },
	{ L"C_OP_SetCPOrientationToPointAtCP", particle_kind::PRE_CP_POINT_AT },
	{ L"C_INIT_RemapTransformOrientationToRotations", particle_kind::INIT_ORIENT_ROTATIONS },
	{ L"C_OP_RemapTransformOrientationToRotations", particle_kind::OP_ORIENT_ROTATIONS },
	{ L"C_OP_RemapControlPointOrientationToRotation", particle_kind::OP_CP_ROTATION },
	{ L"C_OP_RemapTransformOrientationToYaw", particle_kind::OP_CP_YAW },
	{ L"C_INIT_NormalAlignToCP", particle_kind::INIT_NORMAL_ALIGN },
	{ L"C_INIT_RemapInitialDirectionToTransformToVector", particle_kind::INIT_DIRECTION_VECTOR },
	{ L"C_INIT_SetVectorAttributeToVectorExpression", particle_kind::INIT_VECTOR_EXPRESSION },
	{ L"C_OP_SetVectorAttributeToVectorExpression", particle_kind::OP_VECTOR_EXPRESSION },
	{ L"C_INIT_VelocityFromCP", particle_kind::INIT_VELOCITY_CP },
	{ L"C_INIT_LifespanFromVelocity", particle_kind::NOTHING },
	{ L"C_INIT_CreateFromPlaneCache", particle_kind::NOTHING },
	{ L"C_OP_SpinYaw", particle_kind::NOTHING },
	{ L"C_OP_RotateVector", particle_kind::NOTHING },

};

const int32_t assets::particle_class_count = static_cast < int32_t > ( sizeof ( particle_classes ) / sizeof ( particle_classes [ 0 ] ) );

const wchar_t* const assets::particle_section_keys [ 4 ] = { L"m_Emitters", L"m_Initializers", L"m_Operators", L"m_Renderers" };

assets::particle_kind assets::particle_class_kind ( const wchar_t* name ) {

	for ( int32_t i = 0; name && i < particle_class_count; i++ )
		if ( base::same_text ( particle_classes [ i ].name, name ) )
			return particle_classes [ i ].kind;

	return particle_kind::UNKNOWN;

}

float assets::kv3_number ( const kv3_document& document, int32_t node, const wchar_t* key, float fallback ) {

	int32_t child = node >= 0 ? kv3_child ( document, node, key ) : -1;

	if ( child < 0 )
		return fallback;

	const kv3_node& item = document.nodes [ static_cast < size_t > ( child ) ];

	if ( item.kind == kv3_kind::REAL )
		return static_cast < float > ( item.real );

	if ( item.kind == kv3_kind::INTEGER || item.kind == kv3_kind::BOOLEAN )
		return static_cast < float > ( item.integer );

	if ( item.kind == kv3_kind::OBJECT ) {

		particle_float input = read_particle_float ( document, node, key, fallback );

		return input.source == particle_source::RANDOM ? ( input.low + input.high ) * 0.5f : input.value;

	}

	return fallback;

}

void assets::kv3_vector ( const kv3_document& document, int32_t node, const wchar_t* key, float* out, int32_t count, float fallback ) {

	for ( int32_t i = 0; i < count; i++ )
		out [ i ] = fallback;

	int32_t child = node >= 0 ? kv3_child ( document, node, key ) : -1;

	if ( child < 0 )
		return;

	if ( document.nodes [ static_cast < size_t > ( child ) ].kind == kv3_kind::OBJECT ) {

		int32_t literal = kv3_child ( document, child, L"m_vLiteralValue" );

		if ( literal < 0 )
			literal = kv3_child ( document, child, L"m_vRandomMin" );

		child = literal;

		if ( child < 0 )
			return;

	}

	for ( int32_t i = 0; i < count && i < kv3_count ( document, child ); i++ )
		out [ i ] = static_cast < float > ( kv3_real ( document, kv3_element ( document, child, i ), nullptr, fallback ) );

}

void assets::kv3_color ( const kv3_document& document, int32_t node, const wchar_t* key, float* out ) {

	for ( int32_t i = 0; i < 4; i++ )
		out [ i ] = 1.0f;

	int32_t child = node >= 0 ? kv3_child ( document, node, key ) : -1;

	if ( child < 0 )
		return;

	for ( int32_t i = 0; i < 4 && i < kv3_count ( document, child ); i++ ) {

		int32_t element = kv3_element ( document, child, i );

		if ( element >= 0 && document.nodes [ static_cast < size_t > ( element ) ].kind != kv3_kind::NONE )
			out [ i ] = static_cast < float > ( kv3_real ( document, element, nullptr, 255.0 ) ) / 255.0f;

	}

}

assets::particle_float assets::read_particle_float ( const kv3_document& document, int32_t node, const wchar_t* key, float fallback ) {

	particle_float out;
	int32_t child = node >= 0 ? kv3_child ( document, node, key ) : -1;

	out.value = fallback;

	if ( child < 0 )
		return out;

	const kv3_node& item = document.nodes [ static_cast < size_t > ( child ) ];

	if ( item.kind != kv3_kind::OBJECT ) {

		out.value = item.kind == kv3_kind::REAL ? static_cast < float > ( item.real ) : static_cast < float > ( item.integer );

		return out;

	}

	const wchar_t* type = kv3_string ( document, child, L"m_nType" );
	const wchar_t* map = kv3_string ( document, child, L"m_nMapType" );

	out.value = kv3_number ( document, child, L"m_flLiteralValue", fallback );
	out.low = kv3_number ( document, child, L"m_flRandomMin", out.value );
	out.high = kv3_number ( document, child, L"m_flRandomMax", out.value );
	out.in0 = kv3_number ( document, child, L"m_flInput0", 0.0f );
	out.in1 = kv3_number ( document, child, L"m_flInput1", 1.0f );
	out.out0 = kv3_number ( document, child, L"m_flOutput0", 0.0f );
	out.out1 = kv3_number ( document, child, L"m_flOutput1", 1.0f );
	out.attribute = static_cast < int32_t > ( kv3_number ( document, child, L"m_nScalarAttribute", 3.0f ) );
	out.remap = base::contains_folded ( map, L"REMAP" );
	out.multiply = base::contains_folded ( map, L"MULT" );
	out.factor = kv3_number ( document, child, L"m_flMultFactor", 1.0f );

	int32_t curve = base::contains_folded ( map, L"CURVE" ) ? kv3_child ( document, child, L"m_Curve" ) : -1;
	int32_t spline = curve >= 0 ? kv3_child ( document, curve, L"m_spline" ) : -1;

	for ( int32_t k = 0; spline >= 0 && k < kv3_count ( document, spline ) && out.keys < particle_curve_keys; k++ ) {

		int32_t key_node = kv3_element ( document, spline, k );

		out.curve [ out.keys ] [ 0 ] = kv3_number ( document, key_node, L"x", 0.0f );
		out.curve [ out.keys ] [ 1 ] = kv3_number ( document, key_node, L"y", 0.0f );
		out.curve [ out.keys ] [ 2 ] = kv3_number ( document, key_node, L"m_flSlopeIncoming", 0.0f );
		out.curve [ out.keys ] [ 3 ] = kv3_number ( document, key_node, L"m_flSlopeOutgoing", 0.0f );
		out.keys++;

	}

	out.control = static_cast < int32_t > ( kv3_number ( document, child, L"m_nControlPoint", 0.0f ) );
	out.control = out.control >= 0 && out.control < particle_control_limit ? out.control : -1;
	out.component = base::clamp ( static_cast < int32_t > ( kv3_number ( document, child, L"m_nVectorComponent", 0.0f ) ), 0, 2 );

	if ( base::contains_folded ( type, L"CONTROL_POINT_COMPONENT" ) )
		out.source = particle_source::CONTROL_POINT;
	else if ( base::contains_folded ( type, L"PARTICLE_NOISE" ) ) {

		out.source = particle_source::NOISE;
		out.low = kv3_number ( document, child, L"m_flNoiseOutputMin", 0.0f );
		out.high = kv3_number ( document, child, L"m_flNoiseOutputMax", 1.0f );
		out.value = kv3_number ( document, child, L"m_flNoiseScale", 0.1f );

	} else if ( base::contains_folded ( type, L"PARTICLE_SPEED" ) )
		out.source = particle_source::SPEED;
	else if ( base::contains_folded ( type, L"PARTICLE_NUMBER_NORMALIZED" ) )
		out.source = particle_source::NUMBER_FRACTION;
	else if ( base::contains_folded ( type, L"PARTICLE_VECTOR_COMPONENT" ) ) {

		out.source = particle_source::VECTOR_COMPONENT;
		out.attribute = static_cast < int32_t > ( kv3_number ( document, child, L"m_nVectorAttribute", 0.0f ) );
		out.component = base::clamp ( static_cast < int32_t > ( kv3_number ( document, child, L"m_nVectorAttributeComponent", static_cast < float > ( out.component ) ) ), 0, 2 );

	} else if ( base::contains_folded ( type, L"PARTICLE_INITIAL_FLOAT" ) )
		out.source = particle_source::ATTRIBUTE;
	else if ( base::contains_folded ( type, L"CONTROL_POINT_CHANGE_AGE" ) || base::contains_folded ( type, L"ENDCAP_AGE" ) )
		out.source = particle_source::SYSTEM_AGE;
	else if ( base::contains_folded ( type, L"DETAIL_LEVEL" ) )
		out.value = kv3_number ( document, child, L"m_flLOD3", out.value );
	else if ( base::contains_folded ( type, L"RANDOM" ) )
		out.source = particle_source::RANDOM;
	else if ( base::contains_folded ( type, L"PARTICLE_AGE_NORMALIZED" ) )
		out.source = particle_source::AGE_FRACTION;
	else if ( base::contains_folded ( type, L"PARTICLE_AGE" ) )
		out.source = particle_source::AGE;
	else if ( base::contains_folded ( type, L"PARTICLE_FLOAT" ) )
		out.source = particle_source::ATTRIBUTE;
	else if ( base::contains_folded ( type, L"PARTICLE_NUMBER" ) )
		out.source = particle_source::PARTICLE_NUMBER;
	else if ( base::contains_folded ( type, L"COLLECTION_AGE" ) || base::contains_folded ( type, L"SYSTEM" ) )
		out.source = particle_source::SYSTEM_AGE;

	return out;

}

float assets::particle_curve ( const float ( *keys ) [ 4 ], int32_t count, float x ) {

	if ( count <= 0 )
		return 0.0f;

	if ( x <= keys [ 0 ] [ 0 ] )
		return keys [ 0 ] [ 1 ];

	if ( x >= keys [ count - 1 ] [ 0 ] )
		return keys [ count - 1 ] [ 1 ];

	int32_t at = 0;

	while ( at + 1 < count - 1 && x > keys [ at + 1 ] [ 0 ] )
		at++;

	float x0 = keys [ at ] [ 0 ];
	float x1 = keys [ at + 1 ] [ 0 ];
	float span = x1 - x0;

	if ( span <= 1e-6f )
		return keys [ at + 1 ] [ 1 ];

	float t = ( x - x0 ) / span;
	float t2 = t * t;
	float t3 = t2 * t;
	float h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
	float h10 = t3 - 2.0f * t2 + t;
	float h01 = -2.0f * t3 + 3.0f * t2;
	float h11 = t3 - t2;

	return h00 * keys [ at ] [ 1 ] + h10 * span * keys [ at ] [ 3 ] + h01 * keys [ at + 1 ] [ 1 ] + h11 * span * keys [ at + 1 ] [ 2 ];

}

void assets::read_op_gradient ( const kv3_document& document, int32_t input, particle_op& out ) {

	if ( input < 0 || !base::contains_folded ( kv3_string ( document, input, L"m_nType" ), L"GRADIENT" ) )
		return;

	int32_t gradient = kv3_child ( document, input, L"m_Gradient" );
	int32_t stops = gradient >= 0 ? kv3_child ( document, gradient, L"m_Stops" ) : -1;

	for ( int32_t k = 0; stops >= 0 && k < kv3_count ( document, stops ) && out.stops < particle_gradient_stops; k++ ) {

		int32_t stop = kv3_element ( document, stops, k );
		float color [ 4 ] = { };

		kv3_color ( document, stop, L"m_Color", color );
		out.gradient [ out.stops ] [ 0 ] = kv3_number ( document, stop, L"m_flPosition", 0.0f );

		for ( int32_t i = 0; i < 3; i++ )
			out.gradient [ out.stops ] [ i + 1 ] = color [ i ];

		out.stops++;

	}

	out.inputs [ 2 ] = read_particle_float ( document, input, L"m_FloatInterp", 0.0f );
	out.scalars [ 6 ] = kv3_number ( document, input, L"m_flInterpInput0", 0.0f );
	out.scalars [ 7 ] = kv3_number ( document, input, L"m_flInterpInput1", 1.0f );

}

void assets::particle_gradient ( const particle_op& op, float t, float* out ) {

	int32_t left = -1;
	int32_t right = -1;

	for ( int32_t k = 0; k < op.stops; k++ ) {

		if ( op.gradient [ k ] [ 0 ] <= t && ( left < 0 || op.gradient [ k ] [ 0 ] >= op.gradient [ left ] [ 0 ] ) )
			left = k;

		if ( op.gradient [ k ] [ 0 ] >= t && ( right < 0 || op.gradient [ k ] [ 0 ] < op.gradient [ right ] [ 0 ] ) )
			right = k;

	}

	left = left < 0 ? right : left;
	right = right < 0 ? left : right;

	if ( left < 0 ) {

		out [ 0 ] = out [ 1 ] = out [ 2 ] = 1.0f;

		return;

	}

	float span = op.gradient [ right ] [ 0 ] - op.gradient [ left ] [ 0 ];
	float mix = span > 1e-6f ? ( t - op.gradient [ left ] [ 0 ] ) / span : 0.0f;

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = op.gradient [ left ] [ i + 1 ] + ( op.gradient [ right ] [ i + 1 ] - op.gradient [ left ] [ i + 1 ] ) * mix;

}

bool assets::particle_renderer_known ( const wchar_t* name ) {

	const wchar_t* known [ ] = { L"C_OP_RenderSprites", L"C_OP_RenderTrails", L"C_OP_RenderRopes", L"C_OP_RenderDeferredLight", L"C_OP_RenderOmni2Light", L"C_OP_RenderStandardLight", L"C_OP_RenderLights", L"C_OP_RenderProjected", L"C_OP_RenderModels", L"C_OP_RenderCables", L"C_OP_RenderSound", L"C_OP_RenderGpuImplicit" };

	for ( const wchar_t* entry : known )
		if ( base::same_text ( name, entry ) )
			return true;

	return false;

}

assets::particle_vector assets::read_particle_vector ( const kv3_document& document, int32_t node, const wchar_t* key ) {

	particle_vector out;
	int32_t child = kv3_child ( document, node, key );

	if ( child < 0 )
		return out;

	if ( document.nodes [ static_cast < size_t > ( child ) ].kind != kv3_kind::OBJECT ) {

		kv3_vector ( document, node, key, out.value, 3, 0.0f );

		return out;

	}

	const wchar_t* type = kv3_string ( document, child, L"m_nType" );
	auto point = [ & ] ( const wchar_t* name ) {

		int32_t cp = static_cast < int32_t > ( kv3_number ( document, child, name, 0.0f ) );

		return cp >= 0 && cp < particle_control_limit ? cp : 0;

	};

	kv3_vector ( document, child, L"m_vLiteralValue", out.value, 3, 0.0f );
	out.control = point ( L"m_nControlPoint" );
	out.other = point ( L"m_nDeltaControlPoint" );
	out.attribute = static_cast < int32_t > ( kv3_number ( document, child, L"m_nVectorAttribute", 0.0f ) );

	if ( base::contains_folded ( type, L"CP_VALUE" ) ) {

		out.source = vector_source::CONTROL_POINT;
		kv3_vector ( document, child, L"m_vCPValueScale", out.scale, 3, 1.0f );

	} else if ( base::contains_folded ( type, L"PARTICLE_VECTOR" ) ) {

		out.source = vector_source::ATTRIBUTE;
		kv3_vector ( document, child, L"m_vVectorAttributeScale", out.scale, 3, 1.0f );

	} else if ( base::contains_folded ( type, L"PARTICLE_VELOCITY" ) )
		out.source = vector_source::VELOCITY;
	else if ( base::contains_folded ( type, L"CP_DELTA" ) || base::contains_folded ( type, L"CP_RELATIVE" ) )
		out.source = vector_source::CONTROL_DELTA;

	return out;

}

void assets::read_particle_op ( const kv3_document& document, int32_t node, particle_op& out ) {

	out = particle_op ( );
	out.node = node;
	out.kind = particle_class_kind ( kv3_string ( document, node, L"_class" ) );

	int32_t transform = kv3_child ( document, node, L"m_TransformInput" );

	if ( transform >= 0 )
		out.control = static_cast < int32_t > ( kv3_number ( document, transform, L"m_nControlPoint", 0.0f ) );
	else if ( kv3_child ( document, node, L"m_nControlPointNumber" ) >= 0 )
		out.control = static_cast < int32_t > ( kv3_number ( document, node, L"m_nControlPointNumber", 0.0f ) );
	else if ( kv3_child ( document, node, L"m_nCP" ) >= 0 )
		out.control = static_cast < int32_t > ( kv3_number ( document, node, L"m_nCP", 0.0f ) );

	out.control = out.control >= 0 && out.control < particle_control_limit ? out.control : 0;

	auto number = [ & ] ( const wchar_t* key, float fallback ) {

		return kv3_number ( document, node, key, fallback );

	};

	auto vector = [ & ] ( int32_t slot, const wchar_t* key, float fallback ) {

		kv3_vector ( document, node, key, out.vectors [ slot ], 3, fallback );

	};

	switch ( out.kind ) {

		case particle_kind::EMIT_INSTANT:
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_nParticlesToEmit", 100.0f );
			out.start = number ( L"m_flStartTime", 0.0f );
			out.scalars [ 0 ] = number ( L"m_flInitFromKilledParentParticles", 0.0f );
			break;

		case particle_kind::INIT_FROM_KILLED:
			out.field = static_cast < int32_t > ( number ( L"m_nAttributeToCopy", -1.0f ) );
			break;

		case particle_kind::EMIT_CONTINUOUS:
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_flEmitRate", 100.0f );
			out.inputs [ 1 ] = read_particle_float ( document, node, L"m_flEmissionDuration", 0.0f );
			out.start = number ( L"m_flStartTime", 0.0f );
			break;

		case particle_kind::EMIT_MAINTAIN:
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_nParticlesToMaintain", 100.0f );
			out.start = number ( L"m_flStartTime", 0.0f );
			break;

		case particle_kind::INIT_SPHERE:
			out.scalars [ 0 ] = number ( L"m_fRadiusMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_fRadiusMax", 0.0f );
			out.scalars [ 2 ] = number ( L"m_fSpeedMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_fSpeedMax", 0.0f );
			vector ( 0, L"m_LocalCoordinateSystemSpeedMin", 0.0f );
			vector ( 1, L"m_LocalCoordinateSystemSpeedMax", 0.0f );
			vector ( 2, L"m_vecDistanceBias", 1.0f );
			vector ( 3, L"m_vecDistanceBiasAbs", 0.0f );
			break;

		case particle_kind::INIT_BOX:
			vector ( 0, L"m_vecMin", 0.0f );
			vector ( 1, L"m_vecMax", 0.0f );
			break;

		case particle_kind::INIT_LIFETIME:
			out.scalars [ 0 ] = number ( L"m_fLifetimeMin", 1.0f );
			out.scalars [ 1 ] = number ( L"m_fLifetimeMax", out.scalars [ 0 ] );
			break;

		case particle_kind::INIT_RADIUS:
			out.scalars [ 0 ] = number ( L"m_flRadiusMin", 1.0f );
			out.scalars [ 1 ] = number ( L"m_flRadiusMax", out.scalars [ 0 ] );
			break;

		case particle_kind::INIT_ALPHA:
			out.scalars [ 0 ] = number ( L"m_nAlphaMin", 255.0f );
			out.scalars [ 1 ] = number ( L"m_nAlphaMax", 255.0f );
			break;

		case particle_kind::INIT_COLOR:
			kv3_color ( document, node, L"m_ColorMin", out.colors [ 0 ] );
			kv3_color ( document, node, L"m_ColorMax", out.colors [ 1 ] );
			break;

		case particle_kind::INIT_ROTATION:
		case particle_kind::INIT_ROTATION_SPEED:
			out.scalars [ 0 ] = number ( L"m_flDegreesMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flDegreesMax", 360.0f );
			out.scalars [ 2 ] = number ( L"m_flDegrees", 0.0f );
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", out.kind == particle_kind::INIT_ROTATION ? 4.0f : 5.0f ) );
			break;

		case particle_kind::INIT_SEQUENCE:
			out.scalars [ 0 ] = number ( L"m_nSequenceMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_nSequenceMax", 0.0f );
			break;

		case particle_kind::INIT_FLOAT:
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_InputValue", 0.0f );
			out.field = static_cast < int32_t > ( number ( L"m_nOutputField", 3.0f ) );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			break;

		case particle_kind::INIT_VECTOR: {

			int32_t input = kv3_child ( document, node, L"m_InputValue" );

			out.field = static_cast < int32_t > ( number ( L"m_nOutputField", 6.0f ) );
			kv3_vector ( document, input, L"m_vLiteralValue", out.vectors [ 0 ], 3, 0.0f );
			kv3_vector ( document, input, L"m_vRandomMin", out.vectors [ 0 ], 3, out.vectors [ 0 ] [ 0 ] );

			if ( kv3_child ( document, input, L"m_vRandomMin" ) < 0 )
				kv3_vector ( document, input, L"m_vLiteralValue", out.vectors [ 0 ], 3, 0.0f );

			kv3_vector ( document, input, L"m_vRandomMax", out.vectors [ 1 ], 3, 0.0f );

			if ( kv3_child ( document, input, L"m_vRandomMax" ) < 0 )
				for ( int32_t i = 0; i < 3; i++ )
					out.vectors [ 1 ] [ i ] = out.vectors [ 0 ] [ i ];

			if ( kv3_child ( document, input, L"m_LiteralColor" ) >= 0 ) {

				float color [ 4 ] = { };

				kv3_color ( document, input, L"m_LiteralColor", color );

				for ( int32_t i = 0; i < 3; i++ ) {

					out.vectors [ 0 ] [ i ] = color [ i ];
					out.vectors [ 1 ] [ i ] = color [ i ];

				}

			}

			read_op_gradient ( document, input, out );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );

			break;

		}

		case particle_kind::INIT_VELOCITY:
			out.scalars [ 2 ] = number ( L"m_fSpeedMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_fSpeedMax", 0.0f );
			vector ( 0, L"m_LocalCoordinateSystemSpeedMin", 0.0f );
			vector ( 1, L"m_LocalCoordinateSystemSpeedMax", 0.0f );
			break;

		case particle_kind::INIT_TRAIL:
			out.scalars [ 0 ] = number ( L"m_flMinLength", 0.1f );
			out.scalars [ 1 ] = number ( L"m_flMaxLength", 0.1f );
			break;

		case particle_kind::INIT_OFFSET:
			vector ( 0, L"m_OffsetMin", 0.0f );
			vector ( 1, L"m_OffsetMax", 0.0f );
			break;

		case particle_kind::INIT_RING:
			out.scalars [ 0 ] = number ( L"m_flInitialRadius", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flThickness", 0.0f );
			out.scalars [ 2 ] = number ( L"m_flInitialSpeedMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flInitialSpeedMax", 0.0f );
			break;

		case particle_kind::OP_MOVEMENT:
			vector ( 0, L"m_Gravity", 0.0f );
			out.scalars [ 0 ] = number ( L"m_fDrag", 0.0f );
			break;

		case particle_kind::OP_FADE_IN:
			out.scalars [ 0 ] = number ( L"m_flFadeInTimeMin", 0.25f );
			out.scalars [ 1 ] = number ( L"m_flFadeInTimeMax", 0.25f );
			out.scalars [ 2 ] = number ( L"m_bProportional", 1.0f );
			break;

		case particle_kind::OP_FADE_OUT:
			out.scalars [ 0 ] = number ( L"m_flFadeOutTimeMin", 0.25f );
			out.scalars [ 1 ] = number ( L"m_flFadeOutTimeMax", 0.25f );
			out.scalars [ 2 ] = number ( L"m_bProportional", 1.0f );
			break;

		case particle_kind::OP_FADE_IN_SIMPLE:
			out.scalars [ 0 ] = number ( L"m_flFadeInTime", 0.25f );
			break;

		case particle_kind::OP_FADE_OUT_SIMPLE:
			out.scalars [ 0 ] = number ( L"m_flFadeOutTime", 0.25f );
			break;

		case particle_kind::OP_FADE_AND_KILL:
			out.scalars [ 0 ] = number ( L"m_flStartFadeInTime", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flEndFadeInTime", 0.5f );
			out.scalars [ 2 ] = number ( L"m_flStartFadeOutTime", 0.5f );
			out.scalars [ 3 ] = number ( L"m_flEndFadeOutTime", 1.0f );
			out.scalars [ 4 ] = number ( L"m_flStartAlpha", 1.0f );
			out.scalars [ 5 ] = number ( L"m_flEndAlpha", 0.0f );
			break;

		case particle_kind::OP_RADIUS:
			out.scalars [ 0 ] = number ( L"m_flStartTime", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flEndTime", 1.0f );
			out.scalars [ 2 ] = number ( L"m_flStartScale", 1.0f );
			out.scalars [ 3 ] = number ( L"m_flEndScale", 1.0f );
			break;

		case particle_kind::OP_COLOR:
			kv3_color ( document, node, L"m_ColorFade", out.colors [ 0 ] );
			out.scalars [ 0 ] = number ( L"m_flFadeStartTime", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flFadeEndTime", 1.0f );
			break;

		case particle_kind::OP_SPIN:
			out.scalars [ 0 ] = number ( L"m_nSpinRateDegrees", 0.0f );
			out.scalars [ 1 ] = number ( L"m_nSpinRateMinDegrees", 0.0f );
			out.scalars [ 2 ] = number ( L"m_fSpinRateStopTime", 0.0f );
			break;

		case particle_kind::OP_OSCILLATE_SCALAR:
			out.field = static_cast < int32_t > ( number ( L"m_nField", 7.0f ) );
			out.scalars [ 0 ] = number ( L"m_RateMin", number ( L"m_Rate", 0.0f ) );
			out.scalars [ 1 ] = number ( L"m_RateMax", number ( L"m_Rate", 0.0f ) );
			out.scalars [ 2 ] = number ( L"m_FrequencyMin", number ( L"m_Frequency", 1.0f ) );
			out.scalars [ 3 ] = number ( L"m_FrequencyMax", number ( L"m_Frequency", 1.0f ) );
			out.scalars [ 4 ] = number ( L"m_flOscMult", 2.0f );
			out.scalars [ 5 ] = number ( L"m_flOscAdd", 0.5f );
			break;

		case particle_kind::OP_OSCILLATE_VECTOR:
			out.field = static_cast < int32_t > ( number ( L"m_nField", 0.0f ) );
			vector ( 0, L"m_RateMin", 0.0f );
			vector ( 1, L"m_RateMax", 0.0f );
			vector ( 2, L"m_FrequencyMin", 1.0f );
			vector ( 3, L"m_FrequencyMax", 1.0f );

			if ( kv3_child ( document, node, L"m_Rate" ) >= 0 ) {

				vector ( 0, L"m_Rate", 0.0f );
				vector ( 1, L"m_Rate", 0.0f );
				vector ( 2, L"m_Frequency", 1.0f );
				vector ( 3, L"m_Frequency", 1.0f );

			}

			out.scalars [ 4 ] = number ( L"m_flOscMult", 2.0f );
			out.scalars [ 5 ] = number ( L"m_flOscAdd", 0.5f );
			break;

		case particle_kind::OP_ALPHA_DECAY:
			out.scalars [ 0 ] = number ( L"m_flMinAlpha", 0.0f );
			break;

		case particle_kind::OP_LERP_SCALAR:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 3.0f ) );
			out.scalars [ 0 ] = number ( L"m_flOutput", 1.0f );
			out.scalars [ 1 ] = number ( L"m_flStartTime", 0.0f );
			out.scalars [ 2 ] = number ( L"m_flEndTime", 1.0f );
			break;

		case particle_kind::OP_LERP_VECTOR:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 6.0f ) );
			vector ( 0, L"m_vecOutput", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flStartTime", 0.0f );
			out.scalars [ 2 ] = number ( L"m_flEndTime", 1.0f );
			break;

		case particle_kind::OP_VELOCITY_DECAY:
			out.scalars [ 0 ] = number ( L"m_flMinVelocity", 1.0f );
			break;

		case particle_kind::OP_SET_FLOAT:
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_InputValue", 0.0f );
			out.field = static_cast < int32_t > ( number ( L"m_nOutputField", 3.0f ) );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			out.scalars [ 0 ] = number ( L"m_Lerp", 1.0f );
			break;

		case particle_kind::OP_RAMP_SCALAR:
			out.field = static_cast < int32_t > ( number ( L"m_nField", 3.0f ) );
			out.scalars [ 0 ] = number ( L"m_RateMin", number ( L"m_Rate", 0.0f ) );
			out.scalars [ 1 ] = number ( L"m_RateMax", number ( L"m_Rate", 0.0f ) );
			out.scalars [ 2 ] = number ( L"m_flStartTime", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flEndTime", 100000.0f );
			break;

		case particle_kind::OP_SET_VECTOR: {

			int32_t input = kv3_child ( document, node, L"m_InputValue" );

			out.field = static_cast < int32_t > ( number ( L"m_nOutputField", 6.0f ) );
			kv3_vector ( document, input, L"m_vLiteralValue", out.vectors [ 0 ], 3, 1.0f );

			if ( kv3_child ( document, input, L"m_LiteralColor" ) >= 0 ) {

				float color [ 4 ] = { };

				kv3_color ( document, input, L"m_LiteralColor", color );

				for ( int32_t i = 0; i < 3; i++ )
					out.vectors [ 0 ] [ i ] = color [ i ];

			}

			read_op_gradient ( document, input, out );

			break;

		}

		case particle_kind::INIT_INHERIT:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", number ( L"m_nAttributeToCopy", 0.0f ) ) );
			out.scalars [ 0 ] = number ( L"m_flScale", 1.0f );
			out.scalars [ 1 ] = kv3_child ( document, node, L"m_nAttributeToCopy" ) >= 0 || kv3_child ( document, node, L"m_nFieldOutput" ) >= 0 ? 0.0f : 1.0f;
			break;

		case particle_kind::INIT_DISTANCE_CP:
		case particle_kind::OP_DISTANCE_CP:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 3.0f ) );
			out.scalars [ 0 ] = number ( L"m_flInputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flInputMax", 128.0f );
			out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flOutputMax", 1.0f );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			out.control = base::clamp ( static_cast < int32_t > ( number ( L"m_nStartCP", static_cast < float > ( out.control ) ) ), 0, particle_control_limit - 1 );
			break;

		case particle_kind::INIT_WARP: {

			int32_t low = kv3_child ( document, node, L"m_vecWarpMin" );
			int32_t high = kv3_child ( document, node, L"m_vecWarpMax" );

			if ( low >= 0 && document.nodes [ static_cast < size_t > ( low ) ].kind == kv3_kind::OBJECT )
				kv3_vector ( document, low, L"m_vLiteralValue", out.vectors [ 0 ], 3, 1.0f );
			else
				vector ( 0, L"m_vecWarpMin", 1.0f );

			if ( high >= 0 && document.nodes [ static_cast < size_t > ( high ) ].kind == kv3_kind::OBJECT )
				kv3_vector ( document, high, L"m_vLiteralValue", out.vectors [ 1 ], 3, 1.0f );
			else
				vector ( 1, L"m_vecWarpMax", 1.0f );

			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_InputValue", -1.0f );
			break;

		}

		case particle_kind::INIT_NORMAL_OFFSET:
			vector ( 0, L"m_OffsetMin", 0.0f );
			vector ( 1, L"m_OffsetMax", 0.0f );
			out.scalars [ 0 ] = number ( L"m_bNormalize", 0.0f );
			break;

		case particle_kind::INIT_CREATION_NOISE:
		case particle_kind::OP_NOISE:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 3.0f ) );
			out.scalars [ 0 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flOutputMax", 1.0f );
			out.scalars [ 2 ] = number ( L"m_fl4NoiseScale", number ( L"m_flNoiseScale", 0.1f ) );
			out.scalars [ 3 ] = number ( L"m_bAdditive", 0.0f );
			out.scalars [ 4 ] = number ( L"m_flNoiseAnimationTimeScale", 0.0f );
			out.scalars [ 5 ] = number ( L"m_flNoiseScaleLoc", 0.01f );
			break;

		case particle_kind::OP_VECTOR_NOISE:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 0.0f ) );
			vector ( 0, L"m_vecOutputMin", 0.0f );
			vector ( 1, L"m_vecOutputMax", 1.0f );
			out.scalars [ 2 ] = number ( L"m_fl4NoiseScale", 0.01f );
			out.scalars [ 3 ] = number ( L"m_bAdditive", 0.0f );
			out.scalars [ 4 ] = number ( L"m_flNoiseAnimationTimeScale", 0.0f );
			break;

		case particle_kind::OP_LERP_ATTRIBUTE:
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_flInterpolation", 1.0f );
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 0.0f ) );
			out.second = static_cast < int32_t > ( number ( L"m_nFieldInput", 0.0f ) );
			break;

		case particle_kind::OP_VELOCITY_VECTOR:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 0.0f ) );
			out.scalars [ 0 ] = number ( L"m_flScale", 1.0f );
			out.scalars [ 1 ] = number ( L"m_bNormalize", 0.0f );
			break;

		case particle_kind::OP_VECTOR_DISTANCE:
			out.vector_inputs [ 0 ] = read_particle_vector ( document, node, L"m_vecPoint1" );
			out.vector_inputs [ 1 ] = read_particle_vector ( document, node, L"m_vecPoint2" );
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 3.0f ) );
			out.scalars [ 0 ] = number ( L"m_flInputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flInputMax", 1.0f );
			out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flOutputMax", 1.0f );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			break;

		case particle_kind::OP_VECTOR_FLOAT: {

			const wchar_t* expression = kv3_string ( document, node, L"m_nExpression" );
			const wchar_t* names [ 5 ] = { L"_DOTPRODUCT", L"_DISTANCE", L"_DISTANCESQR", L"_INPUT1_LENGTH", L"_INPUT1_LENGTHSQR" };

			out.vector_inputs [ 0 ] = read_particle_vector ( document, node, L"m_vInput1" );
			out.vector_inputs [ 1 ] = read_particle_vector ( document, node, L"m_vInput2" );
			out.field = static_cast < int32_t > ( number ( L"m_nOutputField", 3.0f ) );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			out.second = 0;

			for ( int32_t k = 0; k < 5; k++ )
				if ( base::ends_with_folded ( expression, names [ k ] ) )
					out.second = k;

			break;

		}

		case particle_kind::OP_DIRECTION_CP:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 0.0f ) );
			out.scalars [ 0 ] = number ( L"m_flScale", 1.0f );
			out.scalars [ 1 ] = number ( L"m_bNormalize", 0.0f );
			break;

		case particle_kind::INIT_SPIRAL:
			out.scalars [ 0 ] = base::max ( number ( L"m_nDensity", 1.0f ), 1.0f );
			out.scalars [ 1 ] = number ( L"m_flInitialRadius", 0.0f );
			out.scalars [ 2 ] = number ( L"m_flInitialSpeedMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flInitialSpeedMax", 0.0f );
			break;

		case particle_kind::INIT_FROM_CPS:
			out.scalars [ 0 ] = base::max ( number ( L"m_nIncrement", 1.0f ), 1.0f );
			out.scalars [ 1 ] = base::clamp ( number ( L"m_nMinCP", 0.0f ), 0.0f, static_cast < float > ( particle_control_limit - 1 ) );
			out.scalars [ 2 ] = base::clamp ( number ( L"m_nMaxCP", 0.0f ), 0.0f, static_cast < float > ( particle_control_limit - 1 ) );
			break;

		case particle_kind::OP_POINT_NEXT:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 21.0f ) );
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_flInterpolation", 1.0f );
			break;

		case particle_kind::INIT_EXPRESSION:
		case particle_kind::OP_EXPRESSION: {

			const wchar_t* expression = kv3_string ( document, node, L"m_nExpression" );
			const wchar_t* names [ 8 ] = { L"_ADD", L"_SUBTRACT", L"_MUL", L"_DIVIDE", L"_INPUT_1", L"_MIN", L"_MAX", L"_MOD" };

			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_flInput1", 0.0f );
			out.inputs [ 1 ] = read_particle_float ( document, node, L"m_flInput2", 1.0f );
			out.field = static_cast < int32_t > ( number ( L"m_nOutputField", 3.0f ) );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			out.second = static_cast < int32_t > ( scalar_expression::ADD );

			for ( int32_t k = 0; k < 8; k++ )
				if ( base::ends_with_folded ( expression, names [ k ] ) )
					out.second = k;

			break;

		}

		case particle_kind::OP_INHERIT:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 0.0f ) );
			out.scalars [ 0 ] = base::contains_folded ( kv3_string ( document, node, L"m_nMissingParentBehavior" ), L"KILL" ) ? 1.0f : 0.0f;
			out.scalars [ 1 ] = number ( L"m_flScale", 1.0f );
			break;

		case particle_kind::OP_PLANE_CULL:
			out.scalars [ 0 ] = number ( L"m_flPlaneOffset", 0.0f );
			vector ( 0, L"m_vecPlaneDirection", 0.0f );

			if ( kv3_child ( document, node, L"m_vecPlaneDirection" ) < 0 )
				out.vectors [ 0 ] [ 2 ] = 1.0f;

			break;

		case particle_kind::OP_DISTANCE_CULL:
			out.scalars [ 0 ] = number ( L"m_flDistance", 0.0f );
			out.scalars [ 1 ] = number ( L"m_bCullInside", 0.0f );
			break;

		case particle_kind::OP_DAMPEN_CP:
			out.scalars [ 0 ] = number ( L"m_flRange", 100.0f );
			out.scalars [ 1 ] = number ( L"m_flScale", 1.0f );
			break;

		case particle_kind::OP_RADIUS_DECAY:
			out.scalars [ 0 ] = number ( L"m_flMinRadius", 1.0f );
			break;

		case particle_kind::OP_END_CAP_TIMED:
			out.scalars [ 0 ] = number ( L"m_flDecayTime", 1.0f );
			break;

		case particle_kind::PRE_SPEED_CP: {

			int32_t input = static_cast < int32_t > ( number ( L"m_nInControlPointNumber", 0.0f ) );
			int32_t output = static_cast < int32_t > ( number ( L"m_nOutControlPointNumber", 1.0f ) );

			out.control = input >= 0 && input < particle_control_limit ? input : 0;
			out.second = output >= 0 && output < particle_control_limit ? output : -1;
			out.scalars [ 0 ] = number ( L"m_flInputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flInputMax", 1000.0f );
			out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flOutputMax", 1.0f );
			out.scalars [ 5 ] = number ( L"m_nField", 0.0f );
			break;

		}

		case particle_kind::OP_CP_TO_VECTOR: {

			int32_t input = static_cast < int32_t > ( number ( L"m_nCPInput", static_cast < float > ( out.control ) ) );

			out.control = input >= 0 && input < particle_control_limit ? input : 0;
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 0.0f ) );
			break;

		}

		case particle_kind::OP_VISIBILITY:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 3.0f ) );
			out.scalars [ 0 ] = number ( L"m_flInputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flInputMax", 1.0f );
			out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flOutputMax", 1.0f );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			break;

		case particle_kind::OP_CP_VELOCITY:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 0.0f ) );
			out.scalars [ 0 ] = number ( L"m_flScale", 1.0f );
			out.scalars [ 1 ] = number ( L"m_bNormalize", 0.0f );
			break;

		case particle_kind::OP_COLOR_RANDOM:
			kv3_color ( document, node, L"m_ColorFadeMin", out.colors [ 0 ] );
			kv3_color ( document, node, L"m_ColorFadeMax", out.colors [ 1 ] );
			out.scalars [ 0 ] = number ( L"m_flFadeStartTime", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flFadeEndTime", 1.0f );
			break;

		case particle_kind::OP_CROSS:
			out.vector_inputs [ 0 ] = read_particle_vector ( document, node, L"m_InputVec1" );
			out.vector_inputs [ 1 ] = read_particle_vector ( document, node, L"m_InputVec2" );
			out.field = static_cast < int32_t > ( number ( L"m_nOutputVec", 21.0f ) );
			out.scalars [ 0 ] = number ( L"m_bNormalize", 0.0f );
			break;

		case particle_kind::INIT_EPITROCHOID:
			out.scalars [ 0 ] = number ( L"m_flRadius1", 40.0f );
			out.scalars [ 1 ] = number ( L"m_flRadius2", 24.0f );
			out.scalars [ 2 ] = number ( L"m_flOffset", 4.0f );
			out.scalars [ 3 ] = number ( L"m_flParticleDensity", 1.0f );
			out.scalars [ 4 ] = base::clamp ( number ( L"m_nComponent1", 0.0f ), 0.0f, 2.0f );
			out.scalars [ 5 ] = base::clamp ( number ( L"m_nComponent2", 1.0f ), 0.0f, 2.0f );
			break;

		case particle_kind::OP_LOOP_SPHERE:
			out.scalars [ 0 ] = number ( L"m_flDistance", 100.0f );
			break;

		case particle_kind::OP_DIFFERENCE_PREVIOUS:
			out.second = static_cast < int32_t > ( number ( L"m_nFieldInput", 3.0f ) );
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 3.0f ) );
			out.scalars [ 0 ] = number ( L"m_flInputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flInputMax", 1.0f );
			out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flOutputMax", 1.0f );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			break;

		case particle_kind::OP_VELOCITY_MATCH:
			out.scalars [ 0 ] = number ( L"m_flDirScale", 0.01f );
			out.scalars [ 1 ] = number ( L"m_flSpdScale", 0.01f );
			break;

		case particle_kind::OP_PATH:
		case particle_kind::INIT_PATH: {

			int32_t path = kv3_child ( document, node, L"m_PathParams" );

			out.scalars [ 0 ] = kv3_number ( document, path, L"m_nStartControlPointNumber", 0.0f );
			out.scalars [ 1 ] = kv3_number ( document, path, L"m_nEndControlPointNumber", 1.0f );
			out.scalars [ 2 ] = kv3_child ( document, node, L"m_flNumToAssign" ) >= 0 ? 1.0f : 0.0f;
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_flNumToAssign", 16.0f );
			out.scalars [ 3 ] = number ( L"m_bUseParticleCount", 0.0f );
			break;

		}

		case particle_kind::INIT_MOVE_BETWEEN:
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_flSpeedMin", 100.0f );
			out.inputs [ 1 ] = read_particle_float ( document, node, L"m_flSpeedMax", 100.0f );
			out.scalars [ 0 ] = number ( L"m_nEndControlPointNumber", 1.0f );
			break;

		case particle_kind::INIT_GRID:
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_nXCount", 4.0f );
			out.inputs [ 1 ] = read_particle_float ( document, node, L"m_nZCount", 4.0f );
			out.inputs [ 2 ] = read_particle_float ( document, node, L"m_nXSpacing", 16.0f );
			out.scalars [ 0 ] = kv3_number ( document, kv3_child ( document, node, L"m_nZSpacing" ), L"m_flLiteralValue", number ( L"m_nZSpacing", 16.0f ) );
			break;

		case particle_kind::INIT_COUNT_REMAP:
		case particle_kind::OP_REMAP_SPEED:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 3.0f ) );
			out.scalars [ 0 ] = number ( L"m_nInputMin", number ( L"m_flInputMin", 0.0f ) );
			out.scalars [ 1 ] = number ( L"m_nInputMax", number ( L"m_flInputMax", 10.0f ) );
			out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flOutputMax", 1.0f );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			break;

		case particle_kind::INIT_SCALAR_TO_VECTOR:
			out.second = static_cast < int32_t > ( number ( L"m_nFieldInput", 18.0f ) );
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 6.0f ) );
			out.scalars [ 0 ] = number ( L"m_flInputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flInputMax", 1.0f );
			vector ( 0, L"m_vecOutputMin", 0.0f );
			vector ( 1, L"m_vecOutputMax", 1.0f );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			break;

		case particle_kind::OP_CULL:
			out.scalars [ 0 ] = number ( L"m_flCullPerc", 0.5f );
			out.scalars [ 1 ] = number ( L"m_flCullStart", 0.0f );
			out.scalars [ 2 ] = number ( L"m_flCullEnd", 1.0f );
			break;

		case particle_kind::OP_ROTATE_AXIS: {

			int32_t axis = kv3_child ( document, node, L"m_vecRotAxis" );

			out.vectors [ 0 ] [ 2 ] = 1.0f;

			if ( axis >= 0 && document.nodes [ static_cast < size_t > ( axis ) ].kind == kv3_kind::OBJECT )
				kv3_vector ( document, axis, L"m_vLiteralValue", out.vectors [ 0 ], 3, 0.0f );
			else if ( axis >= 0 )
				vector ( 0, L"m_vecRotAxis", 0.0f );

			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_flRotRate", 180.0f );
			break;

		}

		case particle_kind::OP_NORMALIZE:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 21.0f ) );
			out.scalars [ 0 ] = number ( L"m_flScale", 1.0f );
			break;

		case particle_kind::INIT_GROUND:
		case particle_kind::OP_GROUND:
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_flOffset", 0.0f );
			break;

		case particle_kind::INIT_VELOCITY_RADIAL:
			out.scalars [ 0 ] = number ( L"m_fSpeedMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_fSpeedMax", 0.0f );
			vector ( 0, L"m_vecLocalCoordinateSystemSpeedScale", 1.0f );
			break;

		case particle_kind::INIT_ORIENT_CP:
		case particle_kind::OP_ORIENT_CP: {

			int32_t cp = static_cast < int32_t > ( number ( L"m_nCP", 0.0f ) );

			out.control = cp >= 0 && cp < particle_control_limit ? cp : 0;
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 4.0f ) );
			out.scalars [ 0 ] = number ( L"m_flRotOffset", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flSpinStrength", 1.0f );
			break;

		}

		case particle_kind::OP_MODEL_CPS:
			out.scalars [ 0 ] = number ( L"m_nFirstControlPoint", 0.0f );
			out.scalars [ 1 ] = number ( L"m_nNumControlPoints", 1.0f );
			out.scalars [ 2 ] = number ( L"m_nFirstSourcePoint", 0.0f );
			break;

		case particle_kind::INIT_TRANSFORM_VECTOR:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 0.0f ) );
			vector ( 0, L"m_vInputMin", 0.0f );
			vector ( 1, L"m_vInputMax", 1.0f );
			vector ( 2, L"m_vOutputMin", 0.0f );
			vector ( 3, L"m_vOutputMax", 1.0f );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			break;

		case particle_kind::INIT_NORMAL_VELOCITY:
			out.scalars [ 0 ] = number ( L"m_fSpeedMin", 1.0f );
			out.scalars [ 1 ] = number ( L"m_fSpeedMax", 1.0f );
			break;

		case particle_kind::OP_VECTOR_ATTRIBUTE: {

			int32_t point = kv3_child ( document, node, L"m_nControlPointInput1" );

			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 6.0f ) );
			out.second = static_cast < int32_t > ( number ( L"m_nFieldInput1", -1.0f ) );
			out.scalars [ 0 ] = number ( L"m_flInputScale1", 1.0f );
			out.scalars [ 1 ] = point >= 0 ? kv3_number ( document, point, L"m_nControlPoint", -1.0f ) : -1.0f;
			out.scalars [ 2 ] = number ( L"m_flControlPointScale1", 1.0f );
			vector ( 0, L"m_vStartValue", 0.0f );
			vector ( 1, L"m_vFinalOutputScale", 1.0f );
			break;

		}

		case particle_kind::OP_ORIENT_2D:
			out.scalars [ 0 ] = number ( L"m_flRotOffset", 90.0f );
			out.scalars [ 1 ] = number ( L"m_flSpinStrength", 1.0f );
			break;

		case particle_kind::INIT_SEQUENCE_LIFE:
			out.scalars [ 0 ] = number ( L"m_flFramerate", 30.0f );
			break;

		case particle_kind::OP_REMAP_CP_VECTOR:
		case particle_kind::OP_REMAP_CP_SCALAR: {

			int32_t cp = static_cast < int32_t > ( number ( L"m_nCPInput", 0.0f ) );
			bool vector_out = out.kind == particle_kind::OP_REMAP_CP_VECTOR;

			out.second = cp >= 0 && cp < particle_control_limit ? cp : -1;
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", vector_out ? 6.0f : 3.0f ) );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );

			if ( vector_out ) {

				vector ( 0, L"m_vInputMin", 0.0f );
				vector ( 1, L"m_vInputMax", 1.0f );
				vector ( 2, L"m_vOutputMin", 0.0f );
				vector ( 3, L"m_vOutputMax", 1.0f );

			} else {

				out.scalars [ 0 ] = number ( L"m_flInputMin", 0.0f );
				out.scalars [ 1 ] = number ( L"m_flInputMax", 1.0f );
				out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
				out.scalars [ 3 ] = number ( L"m_flOutputMax", 1.0f );
				out.scalars [ 4 ] = base::clamp ( number ( L"m_nField", 0.0f ), 0.0f, 2.0f );

			}

			break;

		}

		case particle_kind::OP_DOT_PRODUCT:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 3.0f ) );
			out.scalars [ 0 ] = number ( L"m_flInputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flInputMax", 1.0f );
			out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flOutputMax", 1.0f );
			out.scalars [ 4 ] = number ( L"m_bActiveRange", 0.0f );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			break;

		case particle_kind::OP_RESTART:
			out.scalars [ 0 ] = number ( L"m_flDurationMin", 1.0f );
			out.scalars [ 1 ] = number ( L"m_flDurationMax", out.scalars [ 0 ] );
			out.scalars [ 2 ] = number ( L"m_bOnlyChildren", 0.0f );
			break;

		case particle_kind::OP_CP_DISTANCE: {

			int32_t start = static_cast < int32_t > ( kv3_number ( document, kv3_child ( document, node, L"m_TransformStart" ), L"m_nControlPoint", 0.0f ) );
			int32_t end = static_cast < int32_t > ( kv3_number ( document, kv3_child ( document, node, L"m_TransformEnd" ), L"m_nControlPoint", 1.0f ) );

			out.control = start >= 0 && start < particle_control_limit ? start : 0;
			out.second = end >= 0 && end < particle_control_limit ? end : 0;
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 3.0f ) );
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_flInputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flInputMax", 128.0f );
			out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flOutputMax", 1.0f );
			out.scale_initial = base::contains_folded ( kv3_string ( document, node, L"m_nSetMethod" ), L"SCALE" );
			break;

		}

		case particle_kind::OP_SET_TO_CP:
			vector ( 0, L"m_vecOffset", 0.0f );
			break;

		case particle_kind::OP_DECAY_MAINTAIN:
			out.scalars [ 0 ] = number ( L"m_nParticlesToMaintain", 100.0f );
			break;

		case particle_kind::PRE_SET_CP:
		case particle_kind::PRE_SET_CPS: {

			auto point = [ & ] ( const wchar_t* key, float fallback ) {

				int32_t cp = static_cast < int32_t > ( number ( key, fallback ) );

				return static_cast < float > ( cp >= 0 && cp < particle_control_limit ? cp : -1 );

			};

			auto place = [ & ] ( int32_t index, const wchar_t* key, float x, float y, float z ) {

				int32_t child = kv3_child ( document, node, key );
				float fallback [ 3 ] = { x, y, z };

				for ( int32_t i = 0; i < 3; i++ )
					out.vectors [ index ] [ i ] = fallback [ i ];

				if ( child >= 0 && document.nodes [ static_cast < size_t > ( child ) ].kind == kv3_kind::OBJECT )
					kv3_vector ( document, child, L"m_vLiteralValue", out.vectors [ index ], 3, 0.0f );
				else if ( child >= 0 )
					kv3_vector ( document, node, key, out.vectors [ index ], 3, 0.0f );

			};

			out.scalars [ 4 ] = number ( L"m_bUseWorldLocation", 0.0f );

			if ( out.kind == particle_kind::PRE_SET_CP ) {

				int32_t transform = kv3_child ( document, node, L"m_transformInput" );
				int32_t base_cp = transform >= 0 ? static_cast < int32_t > ( kv3_number ( document, transform, L"m_nControlPoint", 0.0f ) ) : static_cast < int32_t > ( number ( L"m_nHeadLocation", 0.0f ) );

				out.control = base_cp >= 0 && base_cp < particle_control_limit ? base_cp : 0;
				out.scalars [ 0 ] = point ( L"m_nCP1", 1.0f );
				place ( 0, L"m_vecCP1Pos", 128.0f, 0.0f, 0.0f );

			} else {

				int32_t head = static_cast < int32_t > ( number ( L"m_nHeadLocation", 0.0f ) );

				out.control = head >= 0 && head < particle_control_limit ? head : 0;
				out.scalars [ 0 ] = point ( L"m_nCP1", 1.0f );
				out.scalars [ 1 ] = point ( L"m_nCP2", 2.0f );
				out.scalars [ 2 ] = point ( L"m_nCP3", 3.0f );
				out.scalars [ 3 ] = point ( L"m_nCP4", 4.0f );
				place ( 0, L"m_vecCP1Pos", 128.0f, 0.0f, 0.0f );
				place ( 1, L"m_vecCP2Pos", 0.0f, 128.0f, 0.0f );
				place ( 2, L"m_vecCP3Pos", -128.0f, 0.0f, 0.0f );
				place ( 3, L"m_vecCP4Pos", 0.0f, -128.0f, 0.0f );

			}

			break;

		}

		case particle_kind::PRE_CP_DISTANCE:
		case particle_kind::PRE_REMAP_CP: {

			bool distance = out.kind == particle_kind::PRE_CP_DISTANCE;
			int32_t from = static_cast < int32_t > ( number ( distance ? L"m_nStartCP" : L"m_nInputControlPoint", 0.0f ) );
			int32_t to = static_cast < int32_t > ( number ( distance ? L"m_nOutputCP" : L"m_nOutputControlPoint", distance ? 2.0f : 1.0f ) );
			int32_t end = static_cast < int32_t > ( number ( L"m_nEndCP", 1.0f ) );

			out.control = from >= 0 && from < particle_control_limit ? from : 0;
			out.second = to >= 0 && to < particle_control_limit ? to : -1;
			out.scalars [ 0 ] = number ( L"m_flInputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flInputMax", 128.0f );
			out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flOutputMax", distance ? 1.0f : 128.0f );
			out.scalars [ 4 ] = static_cast < float > ( end >= 0 && end < particle_control_limit ? end : 0 );
			out.scalars [ 5 ] = base::clamp ( number ( distance ? L"m_nOutputCPField" : L"m_nOutputField", 0.0f ), 0.0f, 2.0f );
			out.scalars [ 6 ] = base::clamp ( number ( L"m_nInputField", 0.0f ), 0.0f, 2.0f );
			break;

		}

		case particle_kind::PRE_STOP_AFTER:
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_flDuration", 1.0f );
			out.scalars [ 0 ] = number ( L"m_bDestroyImmediately", 0.0f );
			break;

		case particle_kind::PRE_PLAYER:
		case particle_kind::PRE_CENTER: {

			int32_t cp = static_cast < int32_t > ( number ( L"m_nCP1", 1.0f ) );

			out.scalars [ 0 ] = static_cast < float > ( cp >= 0 && cp < particle_control_limit ? cp : -1 );
			vector ( 0, L"m_vecCP1Pos", 0.0f );
			break;

		}

		case particle_kind::PRE_CHOOSE_CHILDREN:
			out.scalars [ 0 ] = number ( L"m_nChildGroupID", 0.0f );
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_flNumberOfChildren", 1.0f );
			break;

		case particle_kind::PRE_CP_EXPRESSION: {

			const wchar_t* expression = kv3_string ( document, node, L"m_nExpression" );
			const wchar_t* names [ 8 ] = { L"_ADD", L"_SUBTRACT", L"_MUL", L"_DIVIDE", L"_INPUT_1", L"_MIN", L"_MAX", L"_CROSSPRODUCT" };

			out.vector_inputs [ 0 ] = read_particle_vector ( document, node, L"m_vInput1" );
			out.vector_inputs [ 1 ] = read_particle_vector ( document, node, L"m_vInput2" );
			out.scalars [ 0 ] = number ( L"m_bNormalizedOutput", 0.0f );
			out.scalars [ 1 ] = number ( L"m_nOutputCP", 1.0f );
			out.second = static_cast < int32_t > ( vector_expression::ADD );

			for ( int32_t k = 0; k < 8; k++ )
				if ( base::ends_with_folded ( expression, names [ k ] ) )
					out.second = k;

			break;

		}

		case particle_kind::PRE_GRAVITY_CP: {

			int32_t input = static_cast < int32_t > ( number ( L"m_nCPInput", 0.0f ) );
			int32_t scale = kv3_child ( document, node, L"m_flScale" );

			out.control = input >= 0 && input < particle_control_limit ? input : 0;
			out.scalars [ 0 ] = number ( L"m_nCPOutput", 1.0f );
			out.scalars [ 1 ] = scale >= 0 && document.nodes [ static_cast < size_t > ( scale ) ].kind == kv3_kind::OBJECT ? kv3_number ( document, scale, L"m_flLiteralValue", 1.0f ) : number ( L"m_flScale", 1.0f );
			break;

		}

		case particle_kind::PRE_ENABLE_CHILDREN:
			out.scalars [ 0 ] = number ( L"m_nChildGroupID", 0.0f );
			out.scalars [ 1 ] = number ( L"m_nFirstChild", 0.0f );
			out.inputs [ 0 ] = read_particle_float ( document, node, L"m_nNumChildrenToEnable", 1.0f );
			break;

		case particle_kind::PRE_CP_ORIENT: {

			int32_t cp = static_cast < int32_t > ( number ( L"m_nCP", 1.0f ) );

			out.second = cp >= 0 && cp < particle_control_limit ? cp : -1;
			vector ( 0, L"m_vecRotation", 0.0f );

			if ( kv3_child ( document, node, L"m_vecRotationB" ) >= 0 )
				vector ( 1, L"m_vecRotationB", 0.0f );
			else
				for ( int32_t i = 0; i < 3; i++ )
					out.vectors [ 1 ] [ i ] = out.vectors [ 0 ] [ i ];

			break;

		}

		case particle_kind::PRE_CP_POINT_AT: {

			int32_t from = static_cast < int32_t > ( number ( L"m_nInputCP", 0.0f ) );
			int32_t to = static_cast < int32_t > ( number ( L"m_nOutputCP", 1.0f ) );

			out.control = from >= 0 && from < particle_control_limit ? from : 0;
			out.second = to >= 0 && to < particle_control_limit ? to : -1;
			break;

		}

		case particle_kind::INIT_ORIENT_ROTATIONS:
		case particle_kind::OP_ORIENT_ROTATIONS:
			vector ( 0, L"m_vecRotation", 0.0f );
			out.scalars [ 0 ] = number ( L"m_bWriteNormal", 0.0f );
			break;

		case particle_kind::OP_CP_ROTATION:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 4.0f ) );
			out.scalars [ 0 ] = number ( L"m_flOffsetRot", 0.0f );
			out.scalars [ 1 ] = base::clamp ( number ( L"m_nComponent", 2.0f ), 0.0f, 2.0f );
			break;

		case particle_kind::OP_CP_YAW:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 12.0f ) );
			out.scalars [ 0 ] = number ( L"m_flRotOffset", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flSpinStrength", 1.0f );
			break;

		case particle_kind::INIT_NORMAL_ALIGN: {

			const wchar_t* axis = kv3_string ( document, node, L"m_nControlPointAxis" );

			out.scalars [ 0 ] = base::contains_folded ( axis, L"_Y" ) ? 1.0f : ( base::contains_folded ( axis, L"_Z" ) ? 2.0f : 0.0f );
			out.scalars [ 1 ] = base::contains_folded ( axis, L"NEGATIVE" ) ? -1.0f : 1.0f;
			break;

		}

		case particle_kind::INIT_VECTOR_EXPRESSION:
		case particle_kind::OP_VECTOR_EXPRESSION: {

			const wchar_t* expression = kv3_string ( document, node, L"m_nExpression" );
			const wchar_t* names [ 8 ] = { L"_ADD", L"_SUBTRACT", L"_MUL", L"_DIVIDE", L"_INPUT_1", L"_MIN", L"_MAX", L"_CROSSPRODUCT" };

			out.vector_inputs [ 0 ] = read_particle_vector ( document, node, L"m_vInput1" );
			out.vector_inputs [ 1 ] = read_particle_vector ( document, node, L"m_vInput2" );
			out.field = static_cast < int32_t > ( number ( L"m_nOutputField", 6.0f ) );
			out.scalars [ 0 ] = number ( L"m_bNormalizedOutput", 0.0f );
			out.second = static_cast < int32_t > ( vector_expression::ADD );

			for ( int32_t k = 0; k < 8; k++ )
				if ( base::ends_with_folded ( expression, names [ k ] ) )
					out.second = k;

			break;

		}

		case particle_kind::INIT_VELOCITY_CP: {

			int32_t transform = kv3_child ( document, node, L"m_transformInput" );
			int32_t cp = transform >= 0 ? static_cast < int32_t > ( kv3_number ( document, transform, L"m_nControlPoint", 0.0f ) ) : static_cast < int32_t > ( number ( L"m_nControlPoint", 0.0f ) );

			out.control = cp >= 0 && cp < particle_control_limit ? cp : 0;
			out.vector_inputs [ 0 ] = read_particle_vector ( document, node, L"m_velocityInput" );
			out.scalars [ 0 ] = number ( L"m_flVelocityScale", 1.0f );
			out.scalars [ 1 ] = number ( L"m_bDirectionOnly", 0.0f );
			out.scalars [ 2 ] = kv3_child ( document, node, L"m_velocityInput" ) >= 0 ? 1.0f : 0.0f;
			break;

		}

		case particle_kind::INIT_DIRECTION_VECTOR:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 21.0f ) );
			out.scalars [ 0 ] = number ( L"m_flScale", 1.0f );
			out.scalars [ 1 ] = number ( L"m_bNormalize", 0.0f );
			break;

		case particle_kind::OP_CHILD_CP:
		case particle_kind::OP_CHILD_CPS: {

			int32_t source = kv3_child ( document, node, L"m_nFirstSourcePoint" );

			out.scalars [ 0 ] = number ( L"m_nFirstControlPoint", 0.0f );
			out.scalars [ 1 ] = number ( L"m_nNumControlPoints", 1.0f );
			out.scalars [ 2 ] = source >= 0 && document.nodes [ static_cast < size_t > ( source ) ].kind == kv3_kind::OBJECT ? kv3_number ( document, source, L"m_flLiteralValue", 0.0f ) : number ( L"m_nFirstSourcePoint", 0.0f );
			out.scalars [ 3 ] = kv3_child ( document, node, L"m_nAttributeToRead" ) >= 0 ? number ( L"m_nAttributeToRead", 0.0f ) : 0.0f;
			out.scalars [ 4 ] = base::clamp ( number ( L"m_nCPField", 0.0f ), 0.0f, 2.0f );
			out.scalars [ 5 ] = number ( L"m_bNumBasedOnParticleCount", 0.0f );
			break;

		}

		case particle_kind::OP_REMAP_SCALAR:
			out.second = static_cast < int32_t > ( number ( L"m_nFieldInput", 3.0f ) );
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 3.0f ) );
			out.scalars [ 0 ] = number ( L"m_flInputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flInputMax", 1.0f );
			out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flOutputMax", 1.0f );
			break;

		case particle_kind::OP_MAX_VELOCITY:
			out.scalars [ 0 ] = number ( L"m_flMaxVelocity", 1000.0f );
			break;

		case particle_kind::OP_CLAMP_SCALAR:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 3.0f ) );
			out.scalars [ 0 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flOutputMax", 1.0f );
			break;

		case particle_kind::INIT_VELOCITY_NOISE:
			vector ( 0, L"m_vecOutputMin", -1.0f );
			vector ( 1, L"m_vecOutputMax", 1.0f );
			out.scalars [ 0 ] = number ( L"m_flNoiseScale", 1.0f );
			break;

		case particle_kind::INIT_SCALE_VELOCITY:
			vector ( 0, L"m_vecScale", 1.0f );
			break;

		case particle_kind::INIT_AGE_NOISE:
			out.scalars [ 0 ] = number ( L"m_flAgeMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flAgeMax", 1.0f );
			break;

		case particle_kind::INIT_GLOBAL_SCALE:
			out.scalars [ 0 ] = number ( L"m_flScale", 1.0f );
			break;

		case particle_kind::OP_CONNECT_PARENT: {

			int32_t first = static_cast < int32_t > ( number ( L"m_nFirstControlPoint", 0.0f ) );
			int32_t second = static_cast < int32_t > ( number ( L"m_nSecondControlPoint", 1.0f ) );

			out.control = first >= 0 && first < particle_control_limit ? first : 0;
			out.second = second >= 0 && second < particle_control_limit ? second : -1;
			break;

		}

		case particle_kind::INIT_RADIUS_OBJECT: {

			particle_float strength = read_particle_float ( document, node, L"m_flOpStrength", 1.0f );

			out.scalars [ 0 ] = strength.source == particle_source::LITERAL ? strength.value : 1.0f;
			break;

		}

		case particle_kind::PRE_MODEL_VOLUME: {

			int32_t output = static_cast < int32_t > ( number ( L"m_nOutControlPointNumber", 1.0f ) );

			out.control = base::clamp ( static_cast < int32_t > ( number ( L"m_nInControlPointNumber", 0.0f ) ), 0, particle_control_limit - 1 );
			out.second = output >= 0 && output < particle_control_limit ? output : -1;
			out.scalars [ 0 ] = number ( L"m_flInputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flInputMax", 1.0f );
			out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flOutputMax", 1.0f );
			out.scalars [ 5 ] = number ( L"m_nField", 0.0f );
			break;

		}

		case particle_kind::INIT_SEQUENCE_MODEL:
			out.field = static_cast < int32_t > ( number ( L"m_nFieldOutput", 13.0f ) );
			out.scalars [ 0 ] = number ( L"m_flInputMin", 0.0f );
			out.scalars [ 1 ] = number ( L"m_flInputMax", 1.0f );
			out.scalars [ 2 ] = number ( L"m_flOutputMin", 0.0f );
			out.scalars [ 3 ] = number ( L"m_flOutputMax", 1.0f );
			break;

		case particle_kind::PRE_RADIAL_SCREEN: {

			int32_t output = static_cast < int32_t > ( number ( L"m_nCPOut", 1.0f ) );

			out.control = base::clamp ( static_cast < int32_t > ( number ( L"m_nCPIn", 0.0f ) ), 0, particle_control_limit - 1 );
			out.second = output >= 0 && output < particle_control_limit ? output : -1;
			break;

		}

		default:
			break;

	}

}

void assets::read_particle_renderer ( const kv3_document& document, int32_t node, particle_renderer& out ) {

	out = particle_renderer ( );
	out.node = node;

	const wchar_t* type = kv3_string ( document, node, L"_class" );
	const wchar_t* blend = kv3_string ( document, node, L"m_nOutputBlendMode" );
	const wchar_t* orientation = kv3_string ( document, node, L"m_nOrientationType" );
	const wchar_t* animation = kv3_string ( document, node, L"m_nAnimationType" );

	if ( base::same_text ( type, L"C_OP_RenderSprites" ) || base::same_text ( type, L"C_OP_RenderGpuImplicit" ) )
		out.draw = particle_draw::SPRITES;
	else if ( base::same_text ( type, L"C_OP_RenderTrails" ) )
		out.draw = particle_draw::TRAILS;
	else if ( base::same_text ( type, L"C_OP_RenderRopes" ) || base::same_text ( type, L"C_OP_RenderCables" ) )
		out.draw = particle_draw::ROPES;
	else if ( base::same_text ( type, L"C_OP_RenderModels" ) )
		out.draw = particle_draw::MODELS;
	else if ( base::same_text ( type, L"C_OP_RenderDeferredLight" ) || base::same_text ( type, L"C_OP_RenderOmni2Light" ) || base::same_text ( type, L"C_OP_RenderLights" ) || base::same_text ( type, L"C_OP_RenderStandardLight" ) )
		out.draw = particle_draw::LIGHTS;
	else
		out.draw = particle_draw::OTHER;

	if ( base::contains_folded ( blend, L"MOD2X" ) || kv3_number ( document, node, L"m_bMod2X", 0.0f ) > 0.5f || base::same_text ( type, L"C_OP_RenderProjected" ) )
		out.blend = particle_blend::MOD;
	else if ( base::contains_folded ( blend, L"ADD" ) || kv3_number ( document, node, L"m_bAdditive", 0.0f ) > 0.5f )
		out.blend = particle_blend::ADD;

	int32_t inputs = kv3_child ( document, node, L"m_vecTexturesInput" );
	const wchar_t* texture = inputs >= 0 && kv3_count ( document, inputs ) > 0 ? kv3_string ( document, kv3_element ( document, inputs, 0 ), L"m_hTexture" ) : L"";

	const wchar_t* channels = inputs >= 0 && kv3_count ( document, inputs ) > 0 ? kv3_string ( document, kv3_element ( document, inputs, 0 ), L"m_nTextureChannels" ) : kv3_string ( document, node, L"m_nTextureChannels" );

	out.alpha_from_rgb = base::contains_folded ( channels, L"RGBALPHA" );

	if ( !texture || !*texture )
		texture = kv3_string ( document, node, L"m_hTexture" );

	if ( out.draw == particle_draw::MODELS ) {

		int32_t models = kv3_child ( document, node, L"m_ModelList" );
		const wchar_t* path = models >= 0 && kv3_count ( document, models ) > 0 ? kv3_string ( document, kv3_element ( document, models, 0 ), L"m_model" ) : L"";

		out.model.set ( path ? path : L"" );
		out.ignore_radius = kv3_number ( document, node, L"m_bIgnoreRadius", 0.0f ) > 0.5f;
		out.submodel_field = static_cast < int32_t > ( kv3_number ( document, node, L"m_nSubModelField", -1.0f ) );

	}

	if ( base::same_text ( type, L"C_OP_RenderProjected" ) ) {

		out.draw = particle_draw::SPRITES;
		texture = L"";

	}

	out.texture.set ( texture ? texture : L"" );
	out.animation_rate = kv3_number ( document, node, L"m_flAnimationRate", 0.1f );
	out.fit_lifetime = base::contains_folded ( animation, L"FIT_LIFETIME" ) || kv3_number ( document, node, L"m_bFitCycleToLifetime", 0.0f ) > 0.5f;
	out.flat = base::contains_folded ( orientation, L"WORLD_Z" ) || kv3_number ( document, node, L"m_nOrientationType", 0.0f ) == 2.0f || base::same_text ( type, L"C_OP_RenderProjected" );
	out.radius_scale = kv3_number ( document, node, L"m_flRadiusScale", 1.0f );
	out.alpha_scale = kv3_number ( document, node, L"m_flAlphaScale", 1.0f );
	out.max_length = kv3_number ( document, node, L"m_flMaxLength", 2000.0f );
	out.min_length = kv3_number ( document, node, L"m_flMinLength", 0.0f );
	out.overbright = kv3_number ( document, node, L"m_flOverbrightFactor", 1.0f );

	auto literal = [ & ] ( const wchar_t* key, float fallback ) {

		particle_float value = read_particle_float ( document, node, key, fallback );

		return value.source == particle_source::LITERAL ? value.value : fallback;

	};

	int32_t orient_number = static_cast < int32_t > ( kv3_number ( document, node, L"m_nOrientationType", 0.0f ) );

	if ( base::contains_folded ( orientation, L"SCREENALIGN_TO_PARTICLE_NORMAL" ) || orient_number == 4 )
		out.orient = particle_orient::SCREEN_NORMAL;
	else if ( base::contains_folded ( orientation, L"ALIGN_TO_PARTICLE_NORMAL" ) || orient_number == 3 )
		out.orient = particle_orient::NORMAL;
	else if ( base::contains_folded ( orientation, L"SCREEN_Z_ALIGNED" ) || orient_number == 1 )
		out.orient = particle_orient::SCREEN_Z;
	else if ( base::contains_folded ( orientation, L"FULL_3AXIS" ) || orient_number == 5 )
		out.orient = particle_orient::FULL;
	else if ( out.flat )
		out.orient = particle_orient::WORLD_Z;

	if ( out.draw == particle_draw::TRAILS ) {

		out.length_scale = kv3_number ( document, node, L"m_flLengthScale", 1.0f );
		out.length_fade = kv3_number ( document, node, L"m_flLengthFadeInTime", 0.0f );
		out.taper = literal ( L"m_flRadiusTaper", 1.0f );
		out.tail_alpha = literal ( L"m_flTailAlphaScale", 1.0f );
		kv3_vector ( document, node, L"m_vecTailColorScale", out.tail_color, 3, 1.0f );

	}

	if ( out.draw == particle_draw::ROPES ) {

		out.v_world = literal ( L"m_flTextureVWorldSize", 0.0f );
		out.v_scroll = literal ( L"m_flTextureVScrollRate", 0.0f );
		out.v_offset = literal ( L"m_flTextureVOffset", 0.0f );
		out.tessellation = static_cast < int32_t > ( kv3_number ( document, node, L"m_nMaxTesselation", 0.0f ) );

	}

	int32_t controls = inputs >= 0 && kv3_count ( document, inputs ) > 0 ? kv3_child ( document, kv3_element ( document, inputs, 0 ), L"m_TextureControls" ) : -1;

	if ( controls >= 0 ) {

		particle_float scale_u = read_particle_float ( document, controls, L"m_flFinalTextureScaleU", 1.0f );
		particle_float scale_v = read_particle_float ( document, controls, L"m_flFinalTextureScaleV", 1.0f );

		out.flip_u = scale_u.source == particle_source::LITERAL && scale_u.value < 0.0f;
		out.flip_v = scale_v.source == particle_source::LITERAL && scale_v.value < 0.0f;

	}

	if ( out.draw == particle_draw::LIGHTS ) {

		out.blend = particle_blend::ADD;
		out.texture.set ( L"" );
		out.radius_scale = kv3_number ( document, node, L"m_flRadiusScale", 1.0f ) * particle_light_spread;
		out.alpha_scale = kv3_number ( document, node, L"m_flAlphaScale", 1.0f ) * particle_light_strength;

	}

}

bool assets::load_particle_system ( const uint8_t* data, uint64_t size, particle_system& out ) {

	out = particle_system ( );

	uint64_t offset = 0;
	uint64_t length = 0;

	if ( !find_resource_block ( data, size, "DATA", offset, length ) || !parse_kv3 ( data + offset, length, out.document ) || out.document.nodes.empty ( ) )
		return false;

	return read_particle_definition ( out );

}

bool assets::read_particle_definition ( particle_system& out ) {

	if ( out.document.nodes.empty ( ) )
		return false;

	out.pre_emission.clear ( );
	out.emitters.clear ( );
	out.initializers.clear ( );
	out.operators.clear ( );
	out.renderers.clear ( );
	out.children.clear ( );
	out.unsupported = 0;

	const kv3_document& document = out.document;
	float color [ 4 ] = { };
	float low [ 3 ] = { };
	float high [ 3 ] = { };

	out.max_particles = base::clamp ( static_cast < int32_t > ( kv3_number ( document, 0, L"m_nMaxParticles", 1000.0f ) ), 1, 20000 );
	out.initial_particles = static_cast < int32_t > ( kv3_number ( document, 0, L"m_nInitialParticles", 0.0f ) );
	out.radius = kv3_number ( document, 0, L"m_flConstantRadius", 5.0f );
	out.lifespan = kv3_number ( document, 0, L"m_flConstantLifespan", 1.0f );
	out.rotation = kv3_number ( document, 0, L"m_flConstantRotation", 0.0f );
	out.rotation_speed = kv3_number ( document, 0, L"m_flConstantRotationSpeed", 0.0f );
	out.sequence = static_cast < int32_t > ( kv3_number ( document, 0, L"m_nConstantSequenceNumber", 0.0f ) );
	kv3_color ( document, 0, L"m_ConstantColor", color );
	kv3_vector ( document, 0, L"m_BoundingBoxMin", low, 3, -10.0f );
	kv3_vector ( document, 0, L"m_BoundingBoxMax", high, 3, 10.0f );

	for ( int32_t i = 0; i < 4; i++ )
		out.color [ i ] = color [ i ];

	for ( int32_t i = 0; i < 3; i++ ) {

		out.bounds [ i ] = low [ i ];
		out.bounds [ i + 3 ] = high [ i ];

	}

	base::list < particle_op >* lists [ 3 ] = { &out.emitters, &out.initializers, &out.operators };

	for ( int32_t s = 0; s < 3; s++ ) {

		int32_t section = kv3_child ( document, 0, particle_section_keys [ s ] );

		for ( int32_t i = 0; section >= 0 && i < kv3_count ( document, section ); i++ ) {

			particle_op& op = lists [ s ]->emplace ( );

			read_particle_op ( document, kv3_element ( document, section, i ), op );

			if ( op.kind == particle_kind::UNKNOWN )
				out.unsupported++;

		}

	}

	int32_t pre = kv3_child ( document, 0, L"m_PreEmissionOperators" );

	for ( int32_t i = 0; pre >= 0 && i < kv3_count ( document, pre ); i++ ) {

		particle_op& op = out.pre_emission.emplace ( );

		read_particle_op ( document, kv3_element ( document, pre, i ), op );

		if ( op.kind == particle_kind::UNKNOWN )
			out.unsupported++;

	}

	int32_t renderers = kv3_child ( document, 0, particle_section_keys [ 3 ] );

	for ( int32_t i = 0; renderers >= 0 && i < kv3_count ( document, renderers ); i++ )
		read_particle_renderer ( document, kv3_element ( document, renderers, i ), out.renderers.emplace ( ) );

	int32_t configurations = kv3_child ( document, 0, L"m_controlPointConfigurations" );
	int32_t drivers = configurations >= 0 && kv3_count ( document, configurations ) > 0 ? kv3_child ( document, kv3_element ( document, configurations, 0 ), L"m_drivers" ) : -1;

	for ( int32_t i = 0; drivers >= 0 && i < kv3_count ( document, drivers ); i++ ) {

		int32_t driver = kv3_element ( document, drivers, i );
		int32_t cp = static_cast < int32_t > ( kv3_number ( document, driver, L"m_iControlPoint", 0.0f ) );

		if ( cp < 0 || cp >= particle_control_limit )
			continue;

		kv3_vector ( document, driver, L"m_vecOffset", out.preview [ cp ], 3, 0.0f );
		out.preview_mask |= 1ull << cp;

	}

	int32_t children = kv3_child ( document, 0, L"m_Children" );

	for ( int32_t i = 0; children >= 0 && i < kv3_count ( document, children ); i++ ) {

		int32_t item = kv3_element ( document, children, i );
		const wchar_t* path = kv3_string ( document, item, L"m_ChildRef" );

		if ( !path || !*path || kv3_number ( document, item, L"m_bDisableChild", 0.0f ) > 0.5f )
			continue;

		particle_child& child = out.children.emplace ( );

		child.path.set ( path );
		child.delay = kv3_number ( document, item, L"m_flDelay", 0.0f );
		child.end_cap = kv3_number ( document, item, L"m_bEndCap", 0.0f ) > 0.5f;
		child.group = static_cast < int32_t > ( kv3_number ( document, item, L"m_nChildGroupID", 0.0f ) );
		child.index = i;

	}

	return true;

}