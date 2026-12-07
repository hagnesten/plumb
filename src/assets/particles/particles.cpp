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
	{ L"C_INIT_Orient2DRelToCP", particle_kind::NOTHING },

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

	if ( base::contains_folded ( type, L"DETAIL_LEVEL" ) )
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

	out.control = base::clamp ( out.control, 0, particle_control_limit - 1 );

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

			break;

		}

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

	if ( base::same_text ( type, L"C_OP_RenderSprites" ) )
		out.draw = particle_draw::SPRITES;
	else if ( base::same_text ( type, L"C_OP_RenderTrails" ) )
		out.draw = particle_draw::TRAILS;
	else if ( base::same_text ( type, L"C_OP_RenderRopes" ) )
		out.draw = particle_draw::ROPES;
	else if ( base::same_text ( type, L"C_OP_RenderModels" ) )
		out.draw = particle_draw::MODELS;
	else
		out.draw = particle_draw::OTHER;

	if ( base::contains_folded ( blend, L"MOD2X" ) || kv3_number ( document, node, L"m_bMod2X", 0.0f ) > 0.5f )
		out.blend = particle_blend::MOD;
	else if ( base::contains_folded ( blend, L"ADD" ) || kv3_number ( document, node, L"m_bAdditive", 0.0f ) > 0.5f )
		out.blend = particle_blend::ADD;

	int32_t inputs = kv3_child ( document, node, L"m_vecTexturesInput" );
	const wchar_t* texture = inputs >= 0 && kv3_count ( document, inputs ) > 0 ? kv3_string ( document, kv3_element ( document, inputs, 0 ), L"m_hTexture" ) : L"";

	if ( !texture || !*texture )
		texture = kv3_string ( document, node, L"m_hTexture" );

	out.texture.set ( texture ? texture : L"" );
	out.animation_rate = kv3_number ( document, node, L"m_flAnimationRate", 0.1f );
	out.fit_lifetime = base::contains_folded ( animation, L"FIT_LIFETIME" ) || kv3_number ( document, node, L"m_bFitCycleToLifetime", 0.0f ) > 0.5f;
	out.flat = base::contains_folded ( orientation, L"WORLD_Z" ) || kv3_number ( document, node, L"m_nOrientationType", 0.0f ) == 2.0f;
	out.radius_scale = kv3_number ( document, node, L"m_flRadiusScale", 1.0f );
	out.alpha_scale = kv3_number ( document, node, L"m_flAlphaScale", 1.0f );
	out.max_length = kv3_number ( document, node, L"m_flMaxLength", 2000.0f );
	out.min_length = kv3_number ( document, node, L"m_flMinLength", 0.0f );
	out.overbright = kv3_number ( document, node, L"m_flOverbrightFactor", 1.0f );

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
	kv3_vector ( document, 0, L"m_BoundingBoxMin", low, 3, -64.0f );
	kv3_vector ( document, 0, L"m_BoundingBoxMax", high, 3, 64.0f );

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

	int32_t renderers = kv3_child ( document, 0, particle_section_keys [ 3 ] );

	for ( int32_t i = 0; renderers >= 0 && i < kv3_count ( document, renderers ); i++ )
		read_particle_renderer ( document, kv3_element ( document, renderers, i ), out.renderers.emplace ( ) );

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

	}

	return true;

}