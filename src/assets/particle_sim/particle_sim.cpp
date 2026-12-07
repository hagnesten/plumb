#include "assets/particle_sim/particle_sim.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"
#include "base/clock/clock.h"

float assets::particle_random ( uint32_t& state ) {

	state ^= state << 13;
	state ^= state >> 17;
	state ^= state << 5;

	return static_cast < float > ( state & 0xFFFFFF ) / 16777216.0f;

}

float assets::particle_unit ( uint32_t seed, uint32_t salt ) {

	uint32_t value = seed * 747796405u + salt * 2891336453u + 1u;

	value ^= value >> 16;
	value *= 0x7FEB352Du;
	value ^= value >> 15;
	value *= 0x846CA68Bu;
	value ^= value >> 16;

	return static_cast < float > ( value & 0xFFFFFF ) / 16777216.0f;

}

float assets::particle_expression ( const particle_op& op, const particle& item, float time, uint32_t& random, int32_t limit, const float* control ) {

	float a = evaluate_particle_float ( op.inputs [ 0 ], item, time, random, limit, control );
	float b = evaluate_particle_float ( op.inputs [ 1 ], item, time, random, limit, control );

	switch ( static_cast < scalar_expression > ( op.second ) ) {

		case scalar_expression::ADD: return a + b;
		case scalar_expression::SUBTRACT: return a - b;
		case scalar_expression::MULTIPLY: return a * b;
		case scalar_expression::DIVIDE: return math::abs ( b ) > 1e-6f ? a / b : 0.0f;
		case scalar_expression::MIN: return base::min ( a, b );
		case scalar_expression::MAX: return base::max ( a, b );
		case scalar_expression::MOD: return math::abs ( b ) > 1e-6f ? a - b * static_cast < float > ( static_cast < int32_t > ( a / b ) ) : 0.0f;
		default: return a;

	}

}

float assets::evaluate_particle_float ( const particle_float& input, const particle& item, float time, uint32_t& random, int32_t limit, const float* control ) {

	float x = 0.0f;

	switch ( input.source ) {

		case particle_source::CONTROL_POINT: {

			const float* point = control && input.control >= 0 ? control + input.control * 3 : nullptr;

			bool unplaced = !point || ( point [ 0 ] == 0.0f && point [ 1 ] == 0.0f && point [ 2 ] == 0.0f );

			if ( unplaced && !input.remap && !input.multiply && input.keys == 0 )
				return input.value;

			x = unplaced ? 0.0f : point [ input.component ];

			break;

		}

		case particle_source::LITERAL:
			return input.value;

		case particle_source::RANDOM:
			return input.low + ( input.high - input.low ) * particle_random ( random );

		case particle_source::AGE:
			x = item.age;
			break;

		case particle_source::AGE_FRACTION:
			x = item.lifetime > 0.0f ? item.age / item.lifetime : 0.0f;
			break;

		case particle_source::SYSTEM_AGE:
			x = time;
			break;

		case particle_source::PARTICLE_NUMBER:
			x = static_cast < float > ( item.id );
			break;

		case particle_source::NUMBER_FRACTION:
			x = static_cast < float > ( item.id ) / static_cast < float > ( base::max ( limit, 1 ) );
			break;

		case particle_source::SPEED:
			x = math::sqrt ( item.velocity [ 0 ] * item.velocity [ 0 ] + item.velocity [ 1 ] * item.velocity [ 1 ] + item.velocity [ 2 ] * item.velocity [ 2 ] );
			break;

		case particle_source::NOISE:
			x = input.low + ( input.high - input.low ) * particle_noise ( item.position, time, input.value, item.seed & 0xFFu );

			if ( input.keys == 0 && !input.remap )
				return x;

			break;

		case particle_source::VECTOR_COMPONENT: {

			float vector [ 3 ] = { };

			x = particle_field_read ( item, input.attribute, vector ) > input.component ? vector [ input.component ] : 0.0f;

			break;

		}

		case particle_source::ATTRIBUTE: {

			if ( input.attribute == 8 )
				x = item.created;
			else {

				const float* field = particle_scalar ( const_cast < particle& > ( item ), input.attribute );

				x = field ? *field : 0.0f;

			}

			break;

		}

	}

	if ( input.keys > 0 )
		return particle_curve ( input.curve, input.keys, x );

	if ( input.multiply )
		return x * input.factor;

	if ( !input.remap )
		return x;

	float span = input.in1 - input.in0;
	float t = math::abs ( span ) > 1e-6f ? base::clamp ( ( x - input.in0 ) / span, 0.0f, 1.0f ) : 0.0f;

	return input.out0 + ( input.out1 - input.out0 ) * t;

}

float* assets::particle_scalar ( particle& item, int32_t field ) {

	switch ( field ) {

		case 1: return &item.lifetime;
		case 3: return &item.radius;
		case 4: return &item.roll;
		case 5: return &item.roll_speed;
		case 7: return &item.alpha;
		case 9: return &item.sequence;
		case 10: return &item.trail;
		case 12: return &item.yaw;
		case 20: return &item.pitch;
		case 18: return &item.scratch;
		default: return nullptr;

	}

}

int32_t assets::particle_field_read ( const particle& item, int32_t field, float* out ) {

	switch ( field ) {

		case 0:
			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = item.position [ i ];
			return 3;

		case 2:
			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = item.position [ i ] - item.velocity [ i ] * particle_step;
			return 3;

		case 6:
			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = item.color [ i ];
			return 3;

		case 17:
			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = item.scratch_vector [ i ];
			return 3;

		case 21:
			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = item.normal [ i ];
			return 3;

		case 8:
			out [ 0 ] = item.created;
			return 1;

		default: {

			const float* value = particle_scalar ( const_cast < particle& > ( item ), field );

			out [ 0 ] = value ? *value : 0.0f;

			return value ? 1 : 0;

		}

	}

}

void assets::particle_field_write ( particle& item, int32_t field, const float* value, int32_t count, bool scale ) {

	float* target = nullptr;
	float previous [ 3 ] = { };

	switch ( field ) {

		case 0:
			target = item.position;
			break;

		case 6:
			target = item.color;
			break;

		case 17:
			target = item.scratch_vector;
			break;

		case 21:
			target = item.normal;
			break;

		case 2: {

			for ( int32_t i = 0; i < 3; i++ )
				previous [ i ] = item.position [ i ] - item.velocity [ i ] * particle_step;

			for ( int32_t i = 0; i < 3; i++ ) {

				float next = scale ? previous [ i ] * value [ count >= 3 ? i : 0 ] : value [ count >= 3 ? i : 0 ];

				item.velocity [ i ] = ( item.position [ i ] - next ) / particle_step;

			}

			return;

		}

		default: {

			float* single = particle_scalar ( item, field );

			if ( single )
				*single = scale ? *single * value [ 0 ] : value [ 0 ];

			return;

		}

	}

	for ( int32_t i = 0; i < 3; i++ )
		target [ i ] = scale ? target [ i ] * value [ count >= 3 ? i : 0 ] : value [ count >= 3 ? i : 0 ];

}

void assets::particle_angle_matrix ( const float* degrees, float* out ) {

	float sp = math::sin ( degrees [ 0 ] * particle_degrees );
	float cp = math::cos ( degrees [ 0 ] * particle_degrees );
	float sy = math::sin ( degrees [ 1 ] * particle_degrees );
	float cy = math::cos ( degrees [ 1 ] * particle_degrees );
	float sr = math::sin ( degrees [ 2 ] * particle_degrees );
	float cr = math::cos ( degrees [ 2 ] * particle_degrees );

	out [ 0 ] = cp * cy;
	out [ 3 ] = cp * sy;
	out [ 6 ] = -sp;
	out [ 1 ] = sr * sp * cy - cr * sy;
	out [ 4 ] = sr * sp * sy + cr * cy;
	out [ 7 ] = sr * cp;
	out [ 2 ] = cr * sp * cy + sr * sy;
	out [ 5 ] = cr * sp * sy - sr * cy;
	out [ 8 ] = cr * cp;

}

void assets::evaluate_particle_vector ( const particle_vector& input, const particle& item, const float* control, float* out ) {

	switch ( input.source ) {

		case vector_source::CONTROL_POINT:
			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = control ? control [ input.control * 3 + i ] * input.scale [ i ] : 0.0f;
			break;

		case vector_source::ATTRIBUTE: {

			float value [ 3 ] = { };
			int32_t got = particle_field_read ( item, input.attribute, value );

			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = ( got == 3 ? value [ i ] : value [ 0 ] ) * input.scale [ i ];

			break;

		}

		case vector_source::CONTROL_DELTA:
			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = control ? control [ input.control * 3 + i ] - control [ input.other * 3 + i ] : 0.0f;
			break;

		case vector_source::VELOCITY:
			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = item.velocity [ i ];
			break;

		default:
			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = input.value [ i ];
			break;

	}

}

void assets::apply_vector_expression ( vector_expression expression, const float* a, const float* b, bool normalize, float* out ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		switch ( expression ) {

			case vector_expression::SUBTRACT: out [ i ] = a [ i ] - b [ i ]; break;
			case vector_expression::MULTIPLY: out [ i ] = a [ i ] * b [ i ]; break;
			case vector_expression::DIVIDE: out [ i ] = math::abs ( b [ i ] ) > 1e-6f ? a [ i ] / b [ i ] : 0.0f; break;
			case vector_expression::INPUT_1: out [ i ] = a [ i ]; break;
			case vector_expression::MIN: out [ i ] = base::min ( a [ i ], b [ i ] ); break;
			case vector_expression::MAX: out [ i ] = base::max ( a [ i ], b [ i ] ); break;
			case vector_expression::CROSS: out [ i ] = a [ ( i + 1 ) % 3 ] * b [ ( i + 2 ) % 3 ] - a [ ( i + 2 ) % 3 ] * b [ ( i + 1 ) % 3 ]; break;
			default: out [ i ] = a [ i ] + b [ i ]; break;

		}

	}

	float length = math::sqrt ( out [ 0 ] * out [ 0 ] + out [ 1 ] * out [ 1 ] + out [ 2 ] * out [ 2 ] );

	if ( normalize && length > 1e-6f )
		for ( int32_t i = 0; i < 3; i++ )
			out [ i ] /= length;

}

float assets::particle_remap ( float value, const float* scalars ) {

	float span = scalars [ 1 ] - scalars [ 0 ];
	float t = math::abs ( span ) > 1e-6f ? base::clamp ( ( value - scalars [ 0 ] ) / span, 0.0f, 1.0f ) : 0.0f;

	return scalars [ 2 ] + ( scalars [ 3 ] - scalars [ 2 ] ) * t;

}

float assets::particle_noise ( const float* position, float time, float scale, uint32_t seed ) {

	float a = value_noise ( position [ 0 ] * scale + time, position [ 1 ] * scale - time * 0.7f, seed );
	float b = value_noise ( position [ 2 ] * scale + time * 0.4f, position [ 0 ] * scale * 0.5f + 17.0f, seed ^ 0x5bd1e995u );

	return ( a + b ) * 0.5f;

}

void assets::spawn_particle ( const particle_system& system, particle_instance& instance, particle& item ) {

	item = particle ( );
	item.radius = system.radius;
	item.lifetime = system.lifespan;
	item.alpha = system.color [ 3 ];
	item.roll = system.rotation * particle_degrees;
	item.roll_speed = system.rotation_speed * particle_degrees;
	item.sequence = static_cast < float > ( system.sequence );
	item.created = instance.time;
	item.id = instance.next_id++;
	item.seed = instance.random * 2654435761u + item.id;

	for ( int32_t i = 0; i < 3; i++ ) {

		item.color [ i ] = system.color [ i ];
		item.position [ i ] = instance.control ? instance.control [ i ] : 0.0f;

	}

	uint32_t& random = instance.random;

	auto pick = [ & ] ( float low, float high ) {

		return low + ( high - low ) * particle_random ( random );

	};

	auto direction = [ & ] ( float* out, const float* bias ) {

		float length = 0.0f;

		for ( int32_t attempt = 0; attempt < 8 && length < 1e-4f; attempt++ ) {

			length = 0.0f;

			for ( int32_t i = 0; i < 3; i++ ) {

				out [ i ] = ( particle_random ( random ) * 2.0f - 1.0f ) * ( bias ? bias [ i ] : 1.0f );
				length += out [ i ] * out [ i ];

			}

		}

		length = math::sqrt ( length );

		for ( int32_t i = 0; i < 3; i++ )
			out [ i ] = length > 1e-4f ? out [ i ] / length : ( i == 2 ? 1.0f : 0.0f );

	};

	for ( int32_t index = 0; index < system.initializers.count ( ); index++ ) {

		const particle_op& op = system.initializers [ static_cast < size_t > ( index ) ];

		if ( op.off )
			continue;

		double started = base::seconds ( );
		bool placed = op.kind == particle_kind::INIT_SPHERE || op.kind == particle_kind::INIT_BOX || op.kind == particle_kind::INIT_RING || op.kind == particle_kind::INIT_SNAPSHOT;

		if ( placed && instance.control && op.control > 0 && op.control < particle_control_limit )
			for ( int32_t i = 0; i < 3; i++ )
				item.position [ i ] += instance.control [ op.control * 3 + i ] - instance.control [ i ];

		switch ( op.kind ) {

			case particle_kind::INIT_SPHERE:
			case particle_kind::INIT_VELOCITY: {

				float way [ 3 ] = { };

				direction ( way, op.kind == particle_kind::INIT_SPHERE ? op.vectors [ 2 ] : nullptr );

				if ( op.kind == particle_kind::INIT_SPHERE )
					for ( int32_t i = 0; i < 3; i++ )
						way [ i ] = op.vectors [ 3 ] [ i ] > 0.0f ? math::abs ( way [ i ] ) : way [ i ];

				float distance = op.kind == particle_kind::INIT_SPHERE ? pick ( op.scalars [ 0 ], op.scalars [ 1 ] ) : 0.0f;
				float speed = pick ( op.scalars [ 2 ], op.scalars [ 3 ] );

				for ( int32_t i = 0; i < 3; i++ ) {

					item.position [ i ] += way [ i ] * distance;
					item.velocity [ i ] += way [ i ] * speed + pick ( op.vectors [ 0 ] [ i ], op.vectors [ 1 ] [ i ] );

				}

				break;

			}

			case particle_kind::INIT_BOX:
			case particle_kind::INIT_OFFSET:
				for ( int32_t i = 0; i < 3; i++ )
					item.position [ i ] += pick ( op.vectors [ 0 ] [ i ], op.vectors [ 1 ] [ i ] );
				break;

			case particle_kind::INIT_LIFETIME:
				item.lifetime = pick ( op.scalars [ 0 ], op.scalars [ 1 ] );
				break;

			case particle_kind::INIT_RADIUS:
				item.radius = pick ( op.scalars [ 0 ], op.scalars [ 1 ] );
				break;

			case particle_kind::INIT_ALPHA:
				item.alpha = pick ( op.scalars [ 0 ], op.scalars [ 1 ] ) / 255.0f;
				break;

			case particle_kind::INIT_COLOR: {

				float t = particle_random ( random );

				for ( int32_t i = 0; i < 3; i++ )
					item.color [ i ] = op.colors [ 0 ] [ i ] + ( op.colors [ 1 ] [ i ] - op.colors [ 0 ] [ i ] ) * t;

				break;

			}

			case particle_kind::INIT_ROTATION:
			case particle_kind::INIT_ROTATION_SPEED: {

				float* field = particle_scalar ( item, op.field );

				if ( field )
					*field = ( op.scalars [ 2 ] + pick ( op.scalars [ 0 ], op.scalars [ 1 ] ) ) * particle_degrees;

				break;

			}

			case particle_kind::INIT_SEQUENCE:
				item.sequence = static_cast < float > ( static_cast < int32_t > ( pick ( op.scalars [ 0 ], op.scalars [ 1 ] + 0.999f ) ) );
				break;

			case particle_kind::INIT_FLOAT: {

				float value = evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, random, system.max_particles, instance.control );
				float* field = particle_scalar ( item, op.field );

				if ( op.field == 4 || op.field == 5 || op.field == 12 || op.field == 20 )
					value *= particle_degrees;

				if ( field )
					*field = op.scale_initial ? *field * value : value;

				break;

			}

			case particle_kind::INIT_VECTOR: {

				float value [ 3 ] = { };
				float scale = 1.0f;

				for ( int32_t i = 0; i < 3; i++ )
					value [ i ] = pick ( op.vectors [ 0 ] [ i ], op.vectors [ 1 ] [ i ] );

				if ( op.stops > 0 ) {

					float input = evaluate_particle_float ( op.inputs [ 2 ], item, instance.time, random, system.max_particles, instance.control );
					float span = op.scalars [ 7 ] - op.scalars [ 6 ];

					particle_gradient ( op, math::abs ( span ) > 1e-6f ? ( input - op.scalars [ 6 ] ) / span : 0.0f, value );

				}

				for ( int32_t i = 0; i < 3 && op.stops == 0; i++ )
					scale = value [ i ] > 1.0f ? 1.0f / 255.0f : scale;

				for ( int32_t i = 0; i < 3; i++ ) {

					if ( op.field == 6 )
						item.color [ i ] = op.scale_initial ? item.color [ i ] * value [ i ] * scale : value [ i ] * scale;
					else if ( op.field == 0 )
						item.position [ i ] += value [ i ];

				}

				break;

			}

			case particle_kind::INIT_TRAIL:
				item.trail = pick ( op.scalars [ 0 ], op.scalars [ 1 ] );
				break;

			case particle_kind::INIT_VELOCITY_NOISE:
				for ( int32_t i = 0; i < 3; i++ )
					item.velocity [ i ] += pick ( op.vectors [ 0 ] [ i ], op.vectors [ 1 ] [ i ] ) * op.scalars [ 0 ];
				break;

			case particle_kind::INIT_SCALE_VELOCITY:
				for ( int32_t i = 0; i < 3; i++ )
					item.velocity [ i ] *= op.vectors [ 0 ] [ i ];
				break;

			case particle_kind::INIT_AGE_NOISE:
				item.age = pick ( op.scalars [ 0 ], op.scalars [ 1 ] ) * item.lifetime;
				break;

			case particle_kind::INIT_GLOBAL_SCALE:
				item.radius *= op.scalars [ 0 ];
				break;

			case particle_kind::INIT_RING: {

				float angle = particle_random ( random ) * 6.2831853f;
				float reach = op.scalars [ 0 ] + op.scalars [ 1 ] * particle_random ( random );
				float speed = pick ( op.scalars [ 2 ], op.scalars [ 3 ] );
				float c = math::cos ( angle );
				float s = math::sin ( angle );

				item.position [ 0 ] += c * reach;
				item.position [ 1 ] += s * reach;
				item.velocity [ 0 ] += c * speed;
				item.velocity [ 1 ] += s * speed;

				break;

			}

			case particle_kind::INIT_FROM_KILLED: {

				const particle* from = instance.spawning_from;

				if ( !from )
					break;

				if ( op.field < 0 || op.field == 0 )
					for ( int32_t i = 0; i < 3; i++ )
						item.position [ i ] = from->position [ i ];

				if ( op.field > 0 ) {

					float value [ 3 ] = { };
					int32_t count = particle_field_read ( *from, op.field, value );

					if ( count )
						particle_field_write ( item, op.field, value, count, false );

				}

				break;

			}

			case particle_kind::INIT_INHERIT: {

				const particle_instance* parent = instance.source;

				if ( !parent || parent->particles.empty ( ) )
					break;

				const particle& from = parent->particles [ static_cast < size_t > ( item.id % static_cast < uint32_t > ( parent->particles.count ( ) ) ) ];

				if ( op.scalars [ 1 ] > 0.5f || op.field == 0 ) {

					for ( int32_t i = 0; i < 3; i++ )
						item.position [ i ] = from.position [ i ];

				}

				if ( op.field != 0 ) {

					float value [ 3 ] = { };
					int32_t count = particle_field_read ( from, op.field, value );

					if ( op.field != 6 )
						for ( int32_t i = 0; i < count; i++ )
							value [ i ] *= op.scalars [ 0 ];

					if ( count )
						particle_field_write ( item, op.field, value, count, false );

				}

				break;

			}

			case particle_kind::INIT_DISTANCE_CP: {

				const float* point = instance.control ? instance.control + op.control * 3 : nullptr;
				float distance = 0.0f;

				for ( int32_t i = 0; point && i < 3; i++ )
					distance += ( item.position [ i ] - point [ i ] ) * ( item.position [ i ] - point [ i ] );

				float value = particle_remap ( math::sqrt ( distance ), op.scalars );

				particle_field_write ( item, op.field, &value, 1, op.scale_initial );

				break;

			}

			case particle_kind::INIT_WARP: {

				const float* point = instance.control ? instance.control + op.control * 3 : nullptr;

				for ( int32_t i = 0; point && i < 3; i++ ) {

					float factor = pick ( op.vectors [ 0 ] [ i ], op.vectors [ 1 ] [ i ] );

					item.position [ i ] = point [ i ] + ( item.position [ i ] - point [ i ] ) * factor;

				}

				break;

			}

			case particle_kind::INIT_NORMAL_OFFSET: {

				float offset [ 3 ] = { };
				float length = 0.0f;

				for ( int32_t i = 0; i < 3; i++ ) {

					offset [ i ] = pick ( op.vectors [ 0 ] [ i ], op.vectors [ 1 ] [ i ] );
					length += offset [ i ] * offset [ i ];

				}

				length = math::sqrt ( length );

				for ( int32_t i = 0; i < 3; i++ )
					item.position [ i ] += op.scalars [ 0 ] > 0.5f && length > 1e-5f ? offset [ i ] / length * math::abs ( op.vectors [ 1 ] [ i ] ) : offset [ i ];

				break;

			}

			case particle_kind::INIT_PATH: {

				if ( !instance.control )
					break;

				int32_t from = base::clamp ( static_cast < int32_t > ( op.scalars [ 0 ] ), 0, particle_control_limit - 1 );
				int32_t to = base::clamp ( static_cast < int32_t > ( op.scalars [ 1 ] ), 0, particle_control_limit - 1 );
				float t = particle_random ( random );

				if ( op.scalars [ 2 ] > 0.5f ) {

					int32_t steps = base::max ( static_cast < int32_t > ( evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, random, system.max_particles, instance.control ) ), 2 );

					t = static_cast < float > ( item.id % static_cast < uint32_t > ( steps ) ) / static_cast < float > ( steps - 1 );

				}

				for ( int32_t i = 0; i < 3; i++ )
					item.position [ i ] = instance.control [ from * 3 + i ] + ( instance.control [ to * 3 + i ] - instance.control [ from * 3 + i ] ) * t;

				break;

			}

			case particle_kind::INIT_MOVE_BETWEEN: {

				if ( !instance.control )
					break;

				int32_t to = base::clamp ( static_cast < int32_t > ( op.scalars [ 0 ] ), 0, particle_control_limit - 1 );
				float way [ 3 ] = { };
				float length = 0.0f;

				for ( int32_t i = 0; i < 3; i++ ) {

					way [ i ] = instance.control [ to * 3 + i ] - item.position [ i ];
					length += way [ i ] * way [ i ];

				}

				length = math::sqrt ( length );

				float low = evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, random, system.max_particles, instance.control );
				float high = evaluate_particle_float ( op.inputs [ 1 ], item, instance.time, random, system.max_particles, instance.control );
				float speed = base::max ( pick ( low, high ), 1e-3f );

				if ( length < 1e-3f )
					break;

				for ( int32_t i = 0; i < 3; i++ )
					item.velocity [ i ] = way [ i ] / length * speed;

				item.lifetime = length / speed;

				break;

			}

			case particle_kind::INIT_GRID: {

				int32_t across = base::max ( static_cast < int32_t > ( evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, random, system.max_particles, instance.control ) ), 1 );
				int32_t deep = base::max ( static_cast < int32_t > ( evaluate_particle_float ( op.inputs [ 1 ], item, instance.time, random, system.max_particles, instance.control ) ), 1 );
				float spacing = evaluate_particle_float ( op.inputs [ 2 ], item, instance.time, random, system.max_particles, instance.control );
				int32_t slot = static_cast < int32_t > ( item.id % static_cast < uint32_t > ( across * deep ) );

				item.position [ 0 ] += ( static_cast < float > ( slot % across ) - static_cast < float > ( across - 1 ) * 0.5f ) * spacing;
				item.position [ 2 ] += ( static_cast < float > ( slot / across ) - static_cast < float > ( deep - 1 ) * 0.5f ) * op.scalars [ 0 ];

				break;

			}

			case particle_kind::INIT_COUNT_REMAP: {

				float value = particle_remap ( static_cast < float > ( item.id ), op.scalars );

				particle_field_write ( item, op.field, &value, 1, op.scale_initial );

				break;

			}

			case particle_kind::INIT_SCALAR_TO_VECTOR: {

				float source = 0.0f;

				if ( particle_field_read ( item, op.second, &source ) != 1 )
					break;

				float span = op.scalars [ 1 ] - op.scalars [ 0 ];
				float t = math::abs ( span ) > 1e-6f ? base::clamp ( ( source - op.scalars [ 0 ] ) / span, 0.0f, 1.0f ) : 0.0f;
				float value [ 3 ] = { };

				for ( int32_t i = 0; i < 3; i++ )
					value [ i ] = op.vectors [ 0 ] [ i ] + ( op.vectors [ 1 ] [ i ] - op.vectors [ 0 ] [ i ] ) * t;

				if ( op.field == 0 )
					for ( int32_t i = 0; i < 3; i++ )
						item.position [ i ] += value [ i ];
				else
					particle_field_write ( item, op.field, value, 3, op.scale_initial );

				break;

			}

			case particle_kind::INIT_GROUND:
				item.position [ 2 ] = evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, random, system.max_particles, instance.control );
				break;

			case particle_kind::INIT_VELOCITY_RADIAL: {

				float way [ 3 ] = { };
				float length = 0.0f;

				for ( int32_t i = 0; i < 3; i++ ) {

					way [ i ] = item.position [ i ] - ( instance.control ? instance.control [ op.control * 3 + i ] : 0.0f );
					length += way [ i ] * way [ i ];

				}

				length = math::sqrt ( length );

				if ( length < 1e-5f )
					direction ( way, nullptr );
				else
					for ( int32_t i = 0; i < 3; i++ )
						way [ i ] /= length;

				float speed = pick ( op.scalars [ 0 ], op.scalars [ 1 ] );

				for ( int32_t i = 0; i < 3; i++ )
					item.velocity [ i ] += way [ i ] * speed * op.vectors [ 0 ] [ i ];

				break;

			}

			case particle_kind::INIT_SPIRAL: {

				float count = op.scalars [ 0 ];
				float index = static_cast < float > ( item.id % static_cast < uint32_t > ( count ) );
				float up = 1.0f - 2.0f * ( index + 0.5f ) / count;
				float ring = math::sqrt ( base::max ( 1.0f - up * up, 0.0f ) );
				float turn = index * 2.39996323f;
				float way [ 3 ] = { ring * math::cos ( turn ), ring * math::sin ( turn ), up };
				float speed = pick ( op.scalars [ 2 ], op.scalars [ 3 ] );

				for ( int32_t i = 0; i < 3; i++ ) {

					item.position [ i ] = ( instance.control ? instance.control [ op.control * 3 + i ] : 0.0f ) + way [ i ] * op.scalars [ 1 ];
					item.velocity [ i ] += way [ i ] * speed;

				}

				break;

			}

			case particle_kind::INIT_EPITROCHOID: {

				float big = op.scalars [ 0 ];
				float small = math::abs ( op.scalars [ 1 ] ) > 1e-3f ? op.scalars [ 1 ] : 1.0f;
				float t = static_cast < float > ( item.id ) * base::max ( op.scalars [ 3 ], 1e-3f ) * 0.1f;
				float ratio = ( big + small ) / small;
				float across = ( big + small ) * math::cos ( t ) - op.scalars [ 2 ] * math::cos ( ratio * t );
				float along = ( big + small ) * math::sin ( t ) - op.scalars [ 2 ] * math::sin ( ratio * t );
				int32_t first = static_cast < int32_t > ( op.scalars [ 4 ] );
				int32_t second = static_cast < int32_t > ( op.scalars [ 5 ] );

				for ( int32_t i = 0; instance.control && i < 3; i++ )
					item.position [ i ] = instance.control [ op.control * 3 + i ];

				item.position [ first ] += across;

				if ( second != first )
					item.position [ second ] += along;

				break;

			}

			case particle_kind::INIT_FROM_CPS: {

				int32_t low = static_cast < int32_t > ( op.scalars [ 1 ] );
				int32_t high = base::max ( static_cast < int32_t > ( op.scalars [ 2 ] ), low );
				int32_t cp = low + static_cast < int32_t > ( ( item.id * static_cast < uint32_t > ( op.scalars [ 0 ] ) ) % static_cast < uint32_t > ( high - low + 1 ) );

				for ( int32_t i = 0; instance.control && i < 3; i++ )
					item.position [ i ] = instance.control [ cp * 3 + i ];

				break;

			}

			case particle_kind::INIT_EXPRESSION: {

				float value = particle_expression ( op, item, instance.time, random, system.max_particles, instance.control );

				particle_field_write ( item, op.field, &value, 1, op.scale_initial );

				break;

			}

			case particle_kind::INIT_ORIENT_CP: {

				float* field = particle_scalar ( item, op.field );

				if ( field && instance.control )
					*field = math::atan2 ( item.position [ 1 ] - instance.control [ op.control * 3 + 1 ], item.position [ 0 ] - instance.control [ op.control * 3 ] ) + op.scalars [ 0 ] * particle_degrees;

				break;

			}

			case particle_kind::INIT_TRANSFORM_VECTOR: {

				if ( !instance.control )
					break;

				float value [ 3 ] = { };

				for ( int32_t i = 0; i < 3; i++ ) {

					float span = op.vectors [ 1 ] [ i ] - op.vectors [ 0 ] [ i ];
					float t = math::abs ( span ) > 1e-6f ? base::clamp ( ( instance.control [ op.control * 3 + i ] - op.vectors [ 0 ] [ i ] ) / span, 0.0f, 1.0f ) : 0.0f;

					value [ i ] = op.vectors [ 2 ] [ i ] + ( op.vectors [ 3 ] [ i ] - op.vectors [ 2 ] [ i ] ) * t;

				}

				particle_field_write ( item, op.field, value, 3, op.scale_initial );

				break;

			}

			case particle_kind::INIT_NORMAL_VELOCITY:
				item.velocity [ 2 ] += pick ( op.scalars [ 0 ], op.scalars [ 1 ] );
				break;

			case particle_kind::INIT_VECTOR_EXPRESSION: {

				float a [ 3 ] = { };
				float b [ 3 ] = { };
				float value [ 3 ] = { };

				evaluate_particle_vector ( op.vector_inputs [ 0 ], item, instance.control, a );
				evaluate_particle_vector ( op.vector_inputs [ 1 ], item, instance.control, b );
				apply_vector_expression ( static_cast < vector_expression > ( op.second ), a, b, op.scalars [ 0 ] > 0.5f, value );
				particle_field_write ( item, op.field, value, 3, false );

				break;

			}

			case particle_kind::INIT_VELOCITY_CP: {

				float value [ 3 ] = { };

				if ( op.scalars [ 2 ] > 0.5f )
					evaluate_particle_vector ( op.vector_inputs [ 0 ], item, instance.control, value );

				float length = math::sqrt ( value [ 0 ] * value [ 0 ] + value [ 1 ] * value [ 1 ] + value [ 2 ] * value [ 2 ] );
				float factor = op.scalars [ 0 ] * ( op.scalars [ 1 ] > 0.5f && length > 1e-6f ? 1.0f / length : 1.0f );

				for ( int32_t i = 0; i < 3; i++ )
					item.velocity [ i ] += value [ i ] * factor;

				break;

			}

			case particle_kind::INIT_ORIENT_ROTATIONS:
			case particle_kind::INIT_NORMAL_ALIGN:
			case particle_kind::INIT_DIRECTION_VECTOR: {

				const float* angles = instance.local_angles [ op.control ];
				float matrix [ 9 ] = { };

				particle_angle_matrix ( angles, matrix );

				if ( op.kind == particle_kind::INIT_ORIENT_ROTATIONS ) {

					item.pitch = ( angles [ 0 ] + op.vectors [ 0 ] [ 0 ] ) * particle_degrees;
					item.yaw = ( angles [ 1 ] + op.vectors [ 0 ] [ 1 ] ) * particle_degrees;
					item.roll = ( angles [ 2 ] + op.vectors [ 0 ] [ 2 ] ) * particle_degrees;

					if ( op.scalars [ 0 ] > 0.5f )
						for ( int32_t i = 0; i < 3; i++ )
							item.normal [ i ] = matrix [ i * 3 ];

				} else if ( op.kind == particle_kind::INIT_NORMAL_ALIGN ) {

					int32_t axis = static_cast < int32_t > ( op.scalars [ 0 ] );

					for ( int32_t i = 0; i < 3; i++ )
						item.normal [ i ] = matrix [ i * 3 + axis ] * op.scalars [ 1 ];

				} else {

					float length = math::sqrt ( item.velocity [ 0 ] * item.velocity [ 0 ] + item.velocity [ 1 ] * item.velocity [ 1 ] + item.velocity [ 2 ] * item.velocity [ 2 ] );
					float value [ 3 ] = { };

					for ( int32_t c = 0; c < 3; c++ ) {

						for ( int32_t r = 0; r < 3; r++ )
							value [ c ] += matrix [ r * 3 + c ] * item.velocity [ r ];

						value [ c ] *= ( op.scalars [ 1 ] > 0.5f && length > 1e-5f ? 1.0f / length : 1.0f ) * op.scalars [ 0 ];

					}

					particle_field_write ( item, op.field, value, 3, false );

				}

				break;

			}

			case particle_kind::INIT_RADIUS_OBJECT:
				item.radius += ( instance.object_radius - item.radius ) * base::clamp ( op.scalars [ 0 ], 0.0f, 1.0f );
				item.base_radius = item.radius;
				break;

			case particle_kind::INIT_SEQUENCE_MODEL: {

				float value = particle_remap ( 0.0f, op.scalars );

				particle_field_write ( item, op.field, &value, 1, false );

				break;

			}

			case particle_kind::INIT_SEQUENCE_LIFE: {

				if ( !instance.sheets || instance.sheets->empty ( ) || op.scalars [ 0 ] <= 0.0f )
					break;

				const texture_sheet& sheet = ( *instance.sheets ) [ 0 ];
				int32_t sequence = static_cast < int32_t > ( item.sequence );

				if ( sequence >= 0 && sequence < sheet.sequences.count ( ) && !sheet.sequences [ static_cast < size_t > ( sequence ) ].frames.empty ( ) )
					item.lifetime = static_cast < float > ( sheet.sequences [ static_cast < size_t > ( sequence ) ].frames.count ( ) ) / op.scalars [ 0 ];

				break;

			}

			case particle_kind::INIT_CREATION_NOISE: {

				float noise = particle_noise ( item.position, instance.time * op.scalars [ 2 ], op.scalars [ 5 ], item.seed & 0xFFu );
				float value = op.scalars [ 0 ] + ( op.scalars [ 1 ] - op.scalars [ 0 ] ) * noise;

				particle_field_write ( item, op.field, &value, 1, false );

				break;

			}

			default:
				break;

		}

		if ( index < instance.init_spent.count ( ) )
			instance.init_spent [ static_cast < size_t > ( index ) ] += static_cast < float > ( base::seconds ( ) - started );

	}

	item.base_radius = item.radius;
	item.base_alpha = item.alpha;

	for ( int32_t i = 0; i < 3; i++ )
		item.base_color [ i ] = item.color [ i ];

}

void assets::step_particle_instance ( const particle_system& system, particle_instance& instance, float dt ) {

	float before = instance.time;
	float now = before + dt;

	instance.carry.resize ( static_cast < size_t > ( system.emitters.count ( ) ) );

	if ( instance.op_cost.count ( ) != system.operators.count ( ) )
		instance.op_cost.fill ( static_cast < size_t > ( system.operators.count ( ) ), 0.0f );

	if ( instance.init_cost.count ( ) != system.initializers.count ( ) ) {

		instance.init_cost.fill ( static_cast < size_t > ( system.initializers.count ( ) ), 0.0f );
		instance.init_spent.fill ( static_cast < size_t > ( system.initializers.count ( ) ), 0.0f );

	}

	auto emit = [ & ] ( int32_t count ) {

		for ( int32_t k = 0; k < count && instance.particles.count ( ) < system.max_particles; k++ ) {

			particle& made = instance.particles.emplace ( );

			spawn_particle ( system, instance, made );

		}

	};

	int32_t existing = instance.particles.count ( );
	bool halted = false;

	for ( const particle_op& op : system.pre_emission ) {

		if ( op.kind != particle_kind::PRE_STOP_AFTER || op.off )
			continue;

		particle none;
		float duration = evaluate_particle_float ( op.inputs [ 0 ], none, before, instance.random, system.max_particles, instance.control );

		if ( duration > 0.0f && before >= duration ) {

			halted = true;

			if ( op.scalars [ 0 ] > 0.5f )
				for ( particle& item : instance.particles )
					item.dead = true;

		}

	}

	if ( !instance.started ) {

		instance.started = true;
		emit ( system.initial_particles );

	}

	for ( int32_t e = 0; e < system.emitters.count ( ) && !instance.stopped && !halted; e++ ) {

		const particle_op& op = system.emitters [ static_cast < size_t > ( e ) ];
		particle none;
		float& carry = instance.carry [ static_cast < size_t > ( e ) ];

		if ( op.off )
			continue;

		if ( op.kind == particle_kind::EMIT_INSTANT && op.scalars [ 0 ] > 0.0f ) {

			if ( !instance.source )
				continue;

			for ( const particle& dead : instance.source->killed ) {

				if ( particle_unit ( dead.seed, 41 ) >= op.scalars [ 0 ] )
					continue;

				instance.spawning_from = &dead;
				emit ( static_cast < int32_t > ( evaluate_particle_float ( op.inputs [ 0 ], dead, before, instance.random, system.max_particles, instance.control ) + 0.5f ) );

			}

			instance.spawning_from = nullptr;

		} else if ( op.kind == particle_kind::EMIT_INSTANT ) {

			if ( before <= op.start && op.start < now ) {

				float count = evaluate_particle_float ( op.inputs [ 0 ], none, before, instance.random, system.max_particles, instance.control );

				emit ( static_cast < int32_t > ( count + 0.5f ) );

			}

		} else if ( op.kind == particle_kind::EMIT_CONTINUOUS ) {

			float duration = evaluate_particle_float ( op.inputs [ 1 ], none, before, instance.random, system.max_particles, instance.control );
			bool active = now > op.start && ( duration <= 0.0f || before < op.start + duration );

			if ( active ) {

				carry += base::max ( evaluate_particle_float ( op.inputs [ 0 ], none, before, instance.random, system.max_particles, instance.control ), 0.0f ) * dt;

				int32_t whole = static_cast < int32_t > ( carry );

				carry -= static_cast < float > ( whole );
				emit ( whole );

			}

		} else if ( op.kind == particle_kind::EMIT_MAINTAIN && now > op.start ) {

			int32_t wanted = static_cast < int32_t > ( evaluate_particle_float ( op.inputs [ 0 ], none, before, instance.random, system.max_particles, instance.control ) );

			emit ( wanted - instance.particles.count ( ) );

		}

	}

	instance.time = now;

	for ( int32_t k = 0; k < instance.init_spent.count ( ); k++ ) {

		float& cost = instance.init_cost [ static_cast < size_t > ( k ) ];

		cost += ( instance.init_spent [ static_cast < size_t > ( k ) ] - cost ) * particle_cost_blend;
		instance.init_spent [ static_cast < size_t > ( k ) ] = 0.0f;

	}

	for ( int32_t slot = 0; slot < instance.particles.count ( ); slot++ ) {

		particle& item = instance.particles [ static_cast < size_t > ( slot ) ];

		item.age += slot < existing ? dt : 0.0f;
		item.radius = item.base_radius;
		item.alpha = item.base_alpha;

		for ( int32_t i = 0; i < 3; i++ )
			item.color [ i ] = item.base_color [ i ];

	}

	for ( int32_t o = 0; o < system.operators.count ( ); o++ ) {

		const particle_op& op = system.operators [ static_cast < size_t > ( o ) ];
		double started = base::seconds ( );

		for ( int32_t slot = 0; slot < instance.particles.count ( ) && !op.off; slot++ ) {

			particle& item = instance.particles [ static_cast < size_t > ( slot ) ];
			float life = base::max ( item.lifetime, 1e-4f );
			float fraction = item.age / life;

			switch ( op.kind ) {

				case particle_kind::OP_DECAY:
					item.dead = item.dead || item.age >= item.lifetime;
					break;

				case particle_kind::OP_MOVEMENT: {

					float keep = math::pow ( base::clamp ( 1.0f - op.scalars [ 0 ], 0.0f, 1.0f ), dt * 30.0f );

					for ( int32_t i = 0; i < 3; i++ ) {

						item.velocity [ i ] = ( item.velocity [ i ] + op.vectors [ 0 ] [ i ] * dt ) * keep;
						item.position [ i ] += item.velocity [ i ] * dt;

					}

					break;

				}

				case particle_kind::OP_FADE_IN: {

					float span = op.scalars [ 0 ] + ( op.scalars [ 1 ] - op.scalars [ 0 ] ) * particle_unit ( item.seed, 1 );

					if ( op.scalars [ 2 ] > 0.5f )
						span *= life;

					item.alpha *= span > 1e-5f ? base::clamp ( item.age / span, 0.0f, 1.0f ) : 1.0f;

					break;

				}

				case particle_kind::OP_FADE_OUT: {

					float span = op.scalars [ 0 ] + ( op.scalars [ 1 ] - op.scalars [ 0 ] ) * particle_unit ( item.seed, 2 );

					if ( op.scalars [ 2 ] > 0.5f )
						span *= life;

					item.alpha *= span > 1e-5f ? base::clamp ( ( life - item.age ) / span, 0.0f, 1.0f ) : 1.0f;

					break;

				}

				case particle_kind::OP_FADE_IN_SIMPLE:
					item.alpha *= op.scalars [ 0 ] > 1e-5f ? base::clamp ( fraction / op.scalars [ 0 ], 0.0f, 1.0f ) : 1.0f;
					break;

				case particle_kind::OP_FADE_OUT_SIMPLE:
					item.alpha *= op.scalars [ 0 ] > 1e-5f ? base::clamp ( ( 1.0f - fraction ) / op.scalars [ 0 ], 0.0f, 1.0f ) : 1.0f;
					break;

				case particle_kind::OP_FADE_AND_KILL: {

					float level = 1.0f;

					if ( fraction < op.scalars [ 0 ] )
						level = op.scalars [ 4 ];
					else if ( fraction < op.scalars [ 1 ] )
						level = op.scalars [ 4 ] + ( 1.0f - op.scalars [ 4 ] ) * ( fraction - op.scalars [ 0 ] ) / base::max ( op.scalars [ 1 ] - op.scalars [ 0 ], 1e-5f );
					else if ( fraction >= op.scalars [ 2 ] )
						level = 1.0f + ( op.scalars [ 5 ] - 1.0f ) * base::clamp ( ( fraction - op.scalars [ 2 ] ) / base::max ( op.scalars [ 3 ] - op.scalars [ 2 ], 1e-5f ), 0.0f, 1.0f );

					item.alpha *= base::max ( level, 0.0f );
					item.dead = item.dead || fraction >= op.scalars [ 3 ];

					break;

				}

				case particle_kind::OP_RADIUS: {

					float t = base::clamp ( ( fraction - op.scalars [ 0 ] ) / base::max ( op.scalars [ 1 ] - op.scalars [ 0 ], 1e-5f ), 0.0f, 1.0f );

					item.radius *= op.scalars [ 2 ] + ( op.scalars [ 3 ] - op.scalars [ 2 ] ) * t;

					break;

				}

				case particle_kind::OP_COLOR: {

					float t = base::clamp ( ( fraction - op.scalars [ 0 ] ) / base::max ( op.scalars [ 1 ] - op.scalars [ 0 ], 1e-5f ), 0.0f, 1.0f );

					for ( int32_t i = 0; i < 3; i++ )
						item.color [ i ] += ( op.colors [ 0 ] [ i ] - item.color [ i ] ) * t;

					break;

				}

				case particle_kind::OP_SPIN: {

					float rate = op.scalars [ 0 ];

					if ( op.scalars [ 2 ] > 0.0f )
						rate = op.scalars [ 1 ] + ( rate - op.scalars [ 1 ] ) * base::clamp ( 1.0f - item.age / op.scalars [ 2 ], 0.0f, 1.0f );

					item.roll += rate * particle_degrees * dt;

					break;

				}

				case particle_kind::OP_SPIN_UPDATE:
					item.roll += item.roll_speed * dt;
					break;

				case particle_kind::OP_OSCILLATE_SCALAR: {

					float rate = op.scalars [ 0 ] + ( op.scalars [ 1 ] - op.scalars [ 0 ] ) * particle_unit ( item.seed, 3 );
					float frequency = op.scalars [ 2 ] + ( op.scalars [ 3 ] - op.scalars [ 2 ] ) * particle_unit ( item.seed, 4 );
					float wave = math::sin ( item.age * frequency * 6.2831853f ) * rate;
					float* field = particle_scalar ( item, op.field );

					if ( field && op.field == 4 )
						*field += wave * dt;
					else if ( field )
						*field = base::max ( *field + wave * ( op.field == 7 ? 1.0f : *field ), 0.0f );

					break;

				}

				case particle_kind::OP_OSCILLATE_VECTOR: {

					for ( int32_t i = 0; i < 3; i++ ) {

						float rate = op.vectors [ 0 ] [ i ] + ( op.vectors [ 1 ] [ i ] - op.vectors [ 0 ] [ i ] ) * particle_unit ( item.seed, 5 + static_cast < uint32_t > ( i ) );
						float frequency = op.vectors [ 2 ] [ i ] + ( op.vectors [ 3 ] [ i ] - op.vectors [ 2 ] [ i ] ) * particle_unit ( item.seed, 8 + static_cast < uint32_t > ( i ) );
						float wave = math::sin ( item.age * frequency * 6.2831853f ) * rate;

						if ( op.field == 0 )
							item.position [ i ] += wave * dt * 30.0f;
						else if ( op.field == 6 )
							item.color [ i ] = base::clamp ( item.color [ i ] + wave, 0.0f, 4.0f );

					}

					break;

				}

				case particle_kind::OP_ALPHA_DECAY:
					item.dead = item.dead || ( item.age > dt && item.alpha <= op.scalars [ 0 ] );
					break;

				case particle_kind::OP_LERP_SCALAR: {

					float t = base::clamp ( ( item.age - op.scalars [ 1 ] ) / base::max ( op.scalars [ 2 ] - op.scalars [ 1 ], 1e-5f ), 0.0f, 1.0f );
					float* field = particle_scalar ( item, op.field );

					if ( field )
						*field += ( op.scalars [ 0 ] - *field ) * t;

					break;

				}

				case particle_kind::OP_LERP_VECTOR: {

					float t = base::clamp ( ( item.age - op.scalars [ 1 ] ) / base::max ( op.scalars [ 2 ] - op.scalars [ 1 ], 1e-5f ), 0.0f, 1.0f );

					if ( op.field == 6 )
						for ( int32_t i = 0; i < 3; i++ )
							item.color [ i ] += ( op.vectors [ 0 ] [ i ] - item.color [ i ] ) * t;

					break;

				}

				case particle_kind::OP_SET_FLOAT: {

					float value = evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, instance.random, system.max_particles, instance.control );
					float* field = particle_scalar ( item, op.field );

					if ( op.field == 4 || op.field == 5 || op.field == 12 || op.field == 20 )
						value *= particle_degrees;

					if ( field )
						*field = op.scale_initial ? *field * value : *field + ( value - *field ) * base::clamp ( op.scalars [ 0 ], 0.0f, 1.0f );

					break;

				}

				case particle_kind::OP_RAMP_SCALAR: {

					if ( item.age < op.scalars [ 2 ] || item.age > op.scalars [ 3 ] )
						break;

					float rate = op.scalars [ 0 ] + ( op.scalars [ 1 ] - op.scalars [ 0 ] ) * particle_unit ( item.seed, 11 );

					if ( op.field == 3 ) {

						item.base_radius = base::max ( item.base_radius + rate * dt, 0.0f );
						item.radius = base::max ( item.radius + rate * dt, 0.0f );

					} else if ( op.field == 7 ) {

						item.base_alpha = base::clamp ( item.base_alpha + rate * dt, 0.0f, 1.0f );
						item.alpha = base::clamp ( item.alpha + rate * dt, 0.0f, 1.0f );

					} else {

						float* field = particle_scalar ( item, op.field );

						if ( field )
							*field += rate * dt;

					}

					break;

				}

				case particle_kind::OP_SET_VECTOR:
					if ( op.stops > 0 ) {

						float input = evaluate_particle_float ( op.inputs [ 2 ], item, instance.time, instance.random, system.max_particles, instance.control );
						float span = op.scalars [ 7 ] - op.scalars [ 6 ];
						float value [ 3 ] = { };

						particle_gradient ( op, math::abs ( span ) > 1e-6f ? ( input - op.scalars [ 6 ] ) / span : 0.0f, value );
						particle_field_write ( item, op.field, value, 3, false );

						break;

					}

					for ( int32_t i = 0; i < 3; i++ ) {

						if ( op.field == 6 )
							item.color [ i ] = op.vectors [ 0 ] [ i ] > 1.0f ? op.vectors [ 0 ] [ i ] / 255.0f : op.vectors [ 0 ] [ i ];
						else if ( op.field == 0 )
							item.position [ i ] = op.vectors [ 0 ] [ i ];

					}
					break;

				case particle_kind::OP_MAX_VELOCITY: {

					float speed = math::sqrt ( item.velocity [ 0 ] * item.velocity [ 0 ] + item.velocity [ 1 ] * item.velocity [ 1 ] + item.velocity [ 2 ] * item.velocity [ 2 ] );

					if ( speed > op.scalars [ 0 ] && speed > 0.0f )
						for ( int32_t i = 0; i < 3; i++ )
							item.velocity [ i ] *= op.scalars [ 0 ] / speed;

					break;

				}

				case particle_kind::OP_CLAMP_SCALAR: {

					float* field = particle_scalar ( item, op.field );

					if ( field )
						*field = base::clamp ( *field, op.scalars [ 0 ], op.scalars [ 1 ] );

					break;

				}

				case particle_kind::OP_VELOCITY_DECAY: {

					float speed = math::sqrt ( item.velocity [ 0 ] * item.velocity [ 0 ] + item.velocity [ 1 ] * item.velocity [ 1 ] + item.velocity [ 2 ] * item.velocity [ 2 ] );

					item.dead = item.dead || ( item.age > dt && speed < op.scalars [ 0 ] );

					break;

				}

				case particle_kind::OP_INHERIT: {

					const particle_instance* parent = instance.source;

					if ( !parent )
						break;

					if ( slot >= parent->particles.count ( ) ) {

						item.dead = item.dead || op.scalars [ 0 ] > 0.5f;

						break;

					}

					float value [ 3 ] = { };
					int32_t count = particle_field_read ( parent->particles [ static_cast < size_t > ( slot ) ], op.field, value );

					if ( count )
						particle_field_write ( item, op.field, value, count, false );

					break;

				}

				case particle_kind::OP_NOISE: {

					float noise = particle_noise ( item.position, instance.time * op.scalars [ 4 ] * 0.1f, op.scalars [ 2 ] * 0.05f, item.seed & 0xFFu );
					float value = op.scalars [ 0 ] + ( op.scalars [ 1 ] - op.scalars [ 0 ] ) * noise;
					float* field = particle_scalar ( item, op.field );
					bool resets = op.field == 3 || op.field == 7;

					if ( field )
						*field = op.scalars [ 3 ] > 0.5f ? *field + value * ( resets ? 1.0f : dt ) : value;

					break;

				}

				case particle_kind::OP_VECTOR_NOISE: {

					for ( int32_t i = 0; i < 3; i++ ) {

						float shifted [ 3 ] = { item.position [ 0 ] + static_cast < float > ( i ) * 31.0f, item.position [ 1 ], item.position [ 2 ] };
						float noise = particle_noise ( shifted, instance.time * op.scalars [ 4 ] * 0.1f, op.scalars [ 2 ] * 0.05f, ( item.seed + static_cast < uint32_t > ( i ) ) & 0xFFu );
						float value = op.vectors [ 0 ] [ i ] + ( op.vectors [ 1 ] [ i ] - op.vectors [ 0 ] [ i ] ) * noise;

						if ( op.field == 0 )
							item.position [ i ] += op.scalars [ 3 ] > 0.5f ? value * dt * 30.0f : 0.0f;
						else if ( op.field == 6 )
							item.color [ i ] = base::clamp ( op.scalars [ 3 ] > 0.5f ? item.color [ i ] + value : value, 0.0f, 4.0f );

					}

					break;

				}

				case particle_kind::OP_LERP_ATTRIBUTE: {

					float from [ 3 ] = { };
					float to [ 3 ] = { };
					int32_t count = particle_field_read ( item, op.field, to );
					float t = base::clamp ( evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, instance.random, system.max_particles, instance.control ), 0.0f, 1.0f );

					if ( !count || particle_field_read ( item, op.second, from ) != count )
						break;

					for ( int32_t i = 0; i < count; i++ )
						to [ i ] += ( from [ i ] - to [ i ] ) * t;

					particle_field_write ( item, op.field, to, count, false );

					break;

				}

				case particle_kind::OP_EXPRESSION: {

					float value = particle_expression ( op, item, instance.time, instance.random, system.max_particles, instance.control );

					particle_field_write ( item, op.field, &value, 1, op.scale_initial );

					break;

				}

				case particle_kind::OP_VELOCITY_VECTOR:
				case particle_kind::OP_DIRECTION_CP: {

					float value [ 3 ] = { };

					for ( int32_t i = 0; i < 3; i++ )
						value [ i ] = op.kind == particle_kind::OP_VELOCITY_VECTOR ? item.velocity [ i ] : ( instance.control ? instance.control [ op.control * 3 + i ] : 0.0f ) - item.position [ i ];

					float length = math::sqrt ( value [ 0 ] * value [ 0 ] + value [ 1 ] * value [ 1 ] + value [ 2 ] * value [ 2 ] );
					float factor = op.scalars [ 0 ] * ( op.scalars [ 1 ] > 0.5f && length > 1e-6f ? 1.0f / length : 1.0f );

					for ( int32_t i = 0; i < 3; i++ )
						value [ i ] *= factor;

					particle_field_write ( item, op.field, value, 3, false );

					break;

				}

				case particle_kind::OP_VECTOR_DISTANCE:
				case particle_kind::OP_VECTOR_FLOAT: {

					float a [ 3 ] = { };
					float b [ 3 ] = { };

					evaluate_particle_vector ( op.vector_inputs [ 0 ], item, instance.control, a );
					evaluate_particle_vector ( op.vector_inputs [ 1 ], item, instance.control, b );

					float d [ 3 ] = { a [ 0 ] - b [ 0 ], a [ 1 ] - b [ 1 ], a [ 2 ] - b [ 2 ] };
					float squared = d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ];
					float length_a = a [ 0 ] * a [ 0 ] + a [ 1 ] * a [ 1 ] + a [ 2 ] * a [ 2 ];
					float value = 0.0f;

					if ( op.kind == particle_kind::OP_VECTOR_DISTANCE )
						value = particle_remap ( math::sqrt ( squared ), op.scalars );
					else if ( op.second == 0 )
						value = a [ 0 ] * b [ 0 ] + a [ 1 ] * b [ 1 ] + a [ 2 ] * b [ 2 ];
					else if ( op.second == 1 )
						value = math::sqrt ( squared );
					else if ( op.second == 2 )
						value = squared;
					else if ( op.second == 3 )
						value = math::sqrt ( length_a );
					else
						value = length_a;

					particle_field_write ( item, op.field, &value, 1, op.scale_initial );

					break;

				}

				case particle_kind::OP_CP_TO_VECTOR:
					if ( instance.control )
						particle_field_write ( item, op.field, instance.control + op.control * 3, 3, false );
					break;

				case particle_kind::OP_VISIBILITY: {

					float value = particle_remap ( 1.0f, op.scalars );

					particle_field_write ( item, op.field, &value, 1, op.scale_initial );

					break;

				}

				case particle_kind::OP_CP_VELOCITY: {

					float value [ 3 ] = { instance.control_velocity [ op.control ] [ 0 ], instance.control_velocity [ op.control ] [ 1 ], instance.control_velocity [ op.control ] [ 2 ] };
					float length = math::sqrt ( value [ 0 ] * value [ 0 ] + value [ 1 ] * value [ 1 ] + value [ 2 ] * value [ 2 ] );
					float factor = op.scalars [ 0 ] * ( op.scalars [ 1 ] > 0.5f && length > 1e-6f ? 1.0f / length : 1.0f );

					for ( int32_t i = 0; i < 3; i++ )
						value [ i ] *= factor;

					particle_field_write ( item, op.field, value, 3, false );

					break;

				}

				case particle_kind::OP_COLOR_RANDOM: {

					float t = base::clamp ( ( fraction - op.scalars [ 0 ] ) / base::max ( op.scalars [ 1 ] - op.scalars [ 0 ], 1e-5f ), 0.0f, 1.0f );
					float pick_color = particle_unit ( item.seed, 13 );

					for ( int32_t i = 0; i < 3; i++ )
						item.color [ i ] += ( op.colors [ 0 ] [ i ] + ( op.colors [ 1 ] [ i ] - op.colors [ 0 ] [ i ] ) * pick_color - item.color [ i ] ) * t;

					break;

				}

				case particle_kind::OP_CROSS: {

					float a [ 3 ] = { };
					float b [ 3 ] = { };
					float value [ 3 ] = { };

					evaluate_particle_vector ( op.vector_inputs [ 0 ], item, instance.control, a );
					evaluate_particle_vector ( op.vector_inputs [ 1 ], item, instance.control, b );
					apply_vector_expression ( vector_expression::CROSS, a, b, op.scalars [ 0 ] > 0.5f, value );
					particle_field_write ( item, op.field, value, 3, false );

					break;

				}

				case particle_kind::OP_LOOP_SPHERE: {

					if ( !instance.control )
						break;

					const float* center = instance.control + op.control * 3;
					float d [ 3 ] = { item.position [ 0 ] - center [ 0 ], item.position [ 1 ] - center [ 1 ], item.position [ 2 ] - center [ 2 ] };
					float length = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );
					float reach = base::max ( op.scalars [ 0 ], 1e-3f );

					if ( length > reach )
						for ( int32_t i = 0; i < 3; i++ )
							item.position [ i ] = center [ i ] - d [ i ] / length * ( 2.0f * reach - length );

					break;

				}

				case particle_kind::OP_DIFFERENCE_PREVIOUS: {

					if ( slot == 0 )
						break;

					particle before = instance.particles [ static_cast < size_t > ( slot - 1 ) ];
					particle current = item;
					const float* now = particle_scalar ( current, op.second );
					const float* then = particle_scalar ( before, op.second );

					if ( !now || !then )
						break;

					float value = particle_remap ( *now - *then, op.scalars );

					particle_field_write ( item, op.field, &value, 1, op.scale_initial );

					break;

				}

				case particle_kind::OP_PATH: {

					if ( !instance.control )
						break;

					int32_t from = base::clamp ( static_cast < int32_t > ( op.scalars [ 0 ] ), 0, particle_control_limit - 1 );
					int32_t to = base::clamp ( static_cast < int32_t > ( op.scalars [ 1 ] ), 0, particle_control_limit - 1 );
					int32_t steps = op.scalars [ 3 ] > 0.5f ? instance.particles.count ( ) : static_cast < int32_t > ( evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, instance.random, system.max_particles, instance.control ) );
					float t = steps > 1 ? static_cast < float > ( slot % steps ) / static_cast < float > ( steps - 1 ) : 0.0f;

					for ( int32_t i = 0; i < 3; i++ )
						item.position [ i ] = instance.control [ from * 3 + i ] + ( instance.control [ to * 3 + i ] - instance.control [ from * 3 + i ] ) * t;

					break;

				}

				case particle_kind::OP_VELOCITY_MATCH: {

					float average [ 3 ] = { };
					int32_t counted = 0;

					for ( const particle& other : instance.particles ) {

						if ( other.dead )
							continue;

						for ( int32_t i = 0; i < 3; i++ )
							average [ i ] += other.velocity [ i ];

						counted++;

					}

					if ( counted < 2 )
						break;

					float speed = math::sqrt ( item.velocity [ 0 ] * item.velocity [ 0 ] + item.velocity [ 1 ] * item.velocity [ 1 ] + item.velocity [ 2 ] * item.velocity [ 2 ] );
					float mean [ 3 ] = { average [ 0 ] / static_cast < float > ( counted ), average [ 1 ] / static_cast < float > ( counted ), average [ 2 ] / static_cast < float > ( counted ) };
					float mean_speed = math::sqrt ( mean [ 0 ] * mean [ 0 ] + mean [ 1 ] * mean [ 1 ] + mean [ 2 ] * mean [ 2 ] );
					float turn = base::clamp ( op.scalars [ 0 ], 0.0f, 1.0f );
					float pace = base::clamp ( op.scalars [ 1 ], 0.0f, 1.0f );

					if ( speed < 1e-5f || mean_speed < 1e-5f )
						break;

					float target = speed + ( mean_speed - speed ) * pace;

					for ( int32_t i = 0; i < 3; i++ ) {

						float way = item.velocity [ i ] / speed + ( mean [ i ] / mean_speed - item.velocity [ i ] / speed ) * turn;

						item.velocity [ i ] = way * target;

					}

					break;

				}

				case particle_kind::OP_POINT_NEXT: {

					if ( slot + 1 >= instance.particles.count ( ) )
						break;

					const particle& next = instance.particles [ static_cast < size_t > ( slot + 1 ) ];
					float way [ 3 ] = { next.position [ 0 ] - item.position [ 0 ], next.position [ 1 ] - item.position [ 1 ], next.position [ 2 ] - item.position [ 2 ] };
					float length = math::sqrt ( way [ 0 ] * way [ 0 ] + way [ 1 ] * way [ 1 ] + way [ 2 ] * way [ 2 ] );

					if ( length < 1e-5f )
						break;

					float current [ 3 ] = { };
					float blend = base::clamp ( evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, instance.random, system.max_particles, instance.control ), 0.0f, 1.0f );
					int32_t got = particle_field_read ( item, op.field, current );

					for ( int32_t i = 0; i < 3; i++ )
						way [ i ] = ( got == 3 ? current [ i ] : 0.0f ) + ( way [ i ] / length - ( got == 3 ? current [ i ] : 0.0f ) ) * blend;

					particle_field_write ( item, op.field, way, 3, false );

					break;

				}

				case particle_kind::OP_DISTANCE_CP: {

					const float* point = instance.control ? instance.control + op.control * 3 : nullptr;
					float distance = 0.0f;

					for ( int32_t i = 0; point && i < 3; i++ )
						distance += ( item.position [ i ] - point [ i ] ) * ( item.position [ i ] - point [ i ] );

					float value = particle_remap ( math::sqrt ( distance ), op.scalars );

					particle_field_write ( item, op.field, &value, 1, op.scale_initial );

					break;

				}

				case particle_kind::OP_PLANE_CULL: {

					const float* point = instance.control ? instance.control + op.control * 3 : nullptr;
					float along = 0.0f;

					for ( int32_t i = 0; point && i < 3; i++ )
						along += ( item.position [ i ] - point [ i ] ) * op.vectors [ 0 ] [ i ];

					item.dead = item.dead || ( point && along < -op.scalars [ 0 ] );

					break;

				}

				case particle_kind::OP_DISTANCE_CULL: {

					const float* point = instance.control ? instance.control + op.control * 3 : nullptr;
					float distance = 0.0f;

					for ( int32_t i = 0; point && i < 3; i++ )
						distance += ( item.position [ i ] - point [ i ] ) * ( item.position [ i ] - point [ i ] );

					distance = math::sqrt ( distance );
					item.dead = item.dead || ( point && ( op.scalars [ 1 ] > 0.5f ? distance < op.scalars [ 0 ] : distance > op.scalars [ 0 ] ) );

					break;

				}

				case particle_kind::OP_DAMPEN_CP: {

					const float* point = instance.control ? instance.control + op.control * 3 : nullptr;
					float distance = 0.0f;

					for ( int32_t i = 0; point && i < 3; i++ )
						distance += ( item.position [ i ] - point [ i ] ) * ( item.position [ i ] - point [ i ] );

					distance = math::sqrt ( distance );

					if ( point && distance < op.scalars [ 0 ] ) {

						float keep = op.scalars [ 1 ] + ( 1.0f - op.scalars [ 1 ] ) * distance / base::max ( op.scalars [ 0 ], 1e-4f );

						for ( int32_t i = 0; i < 3; i++ )
							item.velocity [ i ] *= keep;

					}

					break;

				}

				case particle_kind::OP_RADIUS_DECAY:
					item.dead = item.dead || ( item.age > dt && item.radius <= op.scalars [ 0 ] );
					break;

				case particle_kind::OP_REMAP_SPEED: {

					float speed = math::sqrt ( item.velocity [ 0 ] * item.velocity [ 0 ] + item.velocity [ 1 ] * item.velocity [ 1 ] + item.velocity [ 2 ] * item.velocity [ 2 ] );
					float value = particle_remap ( speed, op.scalars );

					particle_field_write ( item, op.field, &value, 1, op.scale_initial );

					break;

				}

				case particle_kind::OP_CULL:
					if ( fraction >= op.scalars [ 1 ] && fraction <= op.scalars [ 2 ] && particle_unit ( item.seed, 31 ) < op.scalars [ 0 ] )
						item.dead = true;
					break;

				case particle_kind::OP_ROTATE_AXIS: {

					const float* point = instance.control ? instance.control + op.control * 3 : nullptr;
					float axis [ 3 ] = { op.vectors [ 0 ] [ 0 ], op.vectors [ 0 ] [ 1 ], op.vectors [ 0 ] [ 2 ] };
					float length = math::sqrt ( axis [ 0 ] * axis [ 0 ] + axis [ 1 ] * axis [ 1 ] + axis [ 2 ] * axis [ 2 ] );

					if ( !point || length < 1e-5f )
						break;

					for ( int32_t i = 0; i < 3; i++ )
						axis [ i ] /= length;

					float angle = evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, instance.random, system.max_particles, instance.control ) * particle_degrees * dt;
					float c = math::cos ( angle );
					float s = math::sin ( angle );
					float v [ 3 ] = { item.position [ 0 ] - point [ 0 ], item.position [ 1 ] - point [ 1 ], item.position [ 2 ] - point [ 2 ] };
					float along = axis [ 0 ] * v [ 0 ] + axis [ 1 ] * v [ 1 ] + axis [ 2 ] * v [ 2 ];
					float cross [ 3 ] = { axis [ 1 ] * v [ 2 ] - axis [ 2 ] * v [ 1 ], axis [ 2 ] * v [ 0 ] - axis [ 0 ] * v [ 2 ], axis [ 0 ] * v [ 1 ] - axis [ 1 ] * v [ 0 ] };

					for ( int32_t i = 0; i < 3; i++ )
						item.position [ i ] = point [ i ] + v [ i ] * c + cross [ i ] * s + axis [ i ] * along * ( 1.0f - c );

					break;

				}

				case particle_kind::OP_NORMALIZE: {

					float value [ 3 ] = { };

					if ( particle_field_read ( item, op.field, value ) != 3 || op.field == 0 )
						break;

					float length = math::sqrt ( value [ 0 ] * value [ 0 ] + value [ 1 ] * value [ 1 ] + value [ 2 ] * value [ 2 ] );

					if ( length > 1e-6f ) {

						for ( int32_t i = 0; i < 3; i++ )
							value [ i ] = value [ i ] / length * op.scalars [ 0 ];

						particle_field_write ( item, op.field, value, 3, false );

					}

					break;

				}

				case particle_kind::OP_VECTOR_ATTRIBUTE: {

					float value [ 3 ] = { op.vectors [ 0 ] [ 0 ], op.vectors [ 0 ] [ 1 ], op.vectors [ 0 ] [ 2 ] };
					float input [ 3 ] = { };
					int32_t got = op.second >= 0 ? particle_field_read ( item, op.second, input ) : 0;
					int32_t cp = static_cast < int32_t > ( op.scalars [ 1 ] );

					for ( int32_t i = 0; i < got && got == 3; i++ )
						value [ i ] += input [ i ] * op.scalars [ 0 ];

					if ( got == 1 )
						for ( int32_t i = 0; i < 3; i++ )
							value [ i ] += input [ 0 ] * op.scalars [ 0 ];

					if ( instance.control && cp >= 0 && cp < particle_control_limit )
						for ( int32_t i = 0; i < 3; i++ )
							value [ i ] += instance.control [ cp * 3 + i ] * op.scalars [ 2 ];

					for ( int32_t i = 0; i < 3; i++ )
						value [ i ] *= op.vectors [ 1 ] [ i ];

					if ( op.field != 0 )
						particle_field_write ( item, op.field, value, 3, false );

					break;

				}

				case particle_kind::OP_ORIENT_2D: {

					float speed = item.velocity [ 0 ] * item.velocity [ 0 ] + item.velocity [ 1 ] * item.velocity [ 1 ];

					if ( speed > 1e-6f )
						item.roll += ( math::atan2 ( item.velocity [ 1 ], item.velocity [ 0 ] ) + op.scalars [ 0 ] * particle_degrees - item.roll ) * base::clamp ( op.scalars [ 1 ], 0.0f, 1.0f );

					break;

				}

				case particle_kind::OP_VECTOR_EXPRESSION: {

					float a [ 3 ] = { };
					float b [ 3 ] = { };
					float value [ 3 ] = { };

					evaluate_particle_vector ( op.vector_inputs [ 0 ], item, instance.control, a );
					evaluate_particle_vector ( op.vector_inputs [ 1 ], item, instance.control, b );
					apply_vector_expression ( static_cast < vector_expression > ( op.second ), a, b, op.scalars [ 0 ] > 0.5f, value );
					particle_field_write ( item, op.field, value, 3, false );

					break;

				}

				case particle_kind::OP_ORIENT_ROTATIONS: {

					const float* angles = instance.local_angles [ op.control ];

					item.pitch = ( angles [ 0 ] + op.vectors [ 0 ] [ 0 ] ) * particle_degrees;
					item.yaw = ( angles [ 1 ] + op.vectors [ 0 ] [ 1 ] ) * particle_degrees;
					item.roll = ( angles [ 2 ] + op.vectors [ 0 ] [ 2 ] ) * particle_degrees;

					break;

				}

				case particle_kind::OP_CP_ROTATION:
				case particle_kind::OP_CP_YAW: {

					const float* angles = instance.local_angles [ op.control ];
					float* field = particle_scalar ( item, op.field );
					float target = ( ( op.kind == particle_kind::OP_CP_YAW ? angles [ 1 ] : angles [ static_cast < int32_t > ( op.scalars [ 1 ] ) ] ) + op.scalars [ 0 ] ) * particle_degrees;

					if ( field )
						*field += ( target - *field ) * ( op.kind == particle_kind::OP_CP_YAW ? base::clamp ( op.scalars [ 1 ], 0.0f, 1.0f ) : 1.0f );

					break;

				}

				case particle_kind::OP_REMAP_CP_VECTOR:
				case particle_kind::OP_REMAP_CP_SCALAR: {

					const float* point = instance.control && op.second >= 0 ? instance.control + op.second * 3 : nullptr;

					if ( !point || ( point [ 0 ] == 0.0f && point [ 1 ] == 0.0f && point [ 2 ] == 0.0f ) )
						break;

					if ( op.kind == particle_kind::OP_REMAP_CP_SCALAR ) {

						float value = particle_remap ( point [ static_cast < int32_t > ( op.scalars [ 4 ] ) ], op.scalars );

						particle_field_write ( item, op.field, &value, 1, op.scale_initial );

						break;

					}

					float value [ 3 ] = { };

					for ( int32_t i = 0; i < 3; i++ ) {

						float span = op.vectors [ 1 ] [ i ] - op.vectors [ 0 ] [ i ];
						float t = math::abs ( span ) > 1e-6f ? base::clamp ( ( point [ i ] - op.vectors [ 0 ] [ i ] ) / span, 0.0f, 1.0f ) : 0.0f;

						value [ i ] = op.vectors [ 2 ] [ i ] + ( op.vectors [ 3 ] [ i ] - op.vectors [ 2 ] [ i ] ) * t;

					}

					particle_field_write ( item, op.field, value, 3, op.scale_initial );

					break;

				}

				case particle_kind::OP_DOT_PRODUCT: {

					float dot = 1.0f;
					float low = base::min ( op.scalars [ 0 ], op.scalars [ 1 ] );
					float high = base::max ( op.scalars [ 0 ], op.scalars [ 1 ] );

					if ( op.scalars [ 4 ] > 0.5f && ( dot < low || dot > high ) )
						break;

					float value = particle_remap ( dot, op.scalars );

					particle_field_write ( item, op.field, &value, 1, op.scale_initial );

					break;

				}

				case particle_kind::OP_CP_DISTANCE: {

					if ( !instance.control )
						break;

					const float* a = instance.control + op.control * 3;
					const float* b = instance.control + op.second * 3;
					float d [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
					float range [ 4 ] = { evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, instance.random, system.max_particles, instance.control ), op.scalars [ 1 ], op.scalars [ 2 ], op.scalars [ 3 ] };
					float value = particle_remap ( math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] ), range );

					particle_field_write ( item, op.field, &value, 1, op.scale_initial );

					break;

				}

				case particle_kind::OP_SET_TO_CP:
					if ( instance.control )
						for ( int32_t i = 0; i < 3; i++ )
							item.position [ i ] = instance.control [ op.control * 3 + i ] + op.vectors [ 0 ] [ i ];
					break;

				case particle_kind::OP_GROUND:
					item.position [ 2 ] = evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, instance.random, system.max_particles, instance.control );
					item.velocity [ 2 ] = base::max ( item.velocity [ 2 ], 0.0f );
					break;

				case particle_kind::OP_ORIENT_CP: {

					float* field = particle_scalar ( item, op.field );

					if ( field && instance.control ) {

						float target = math::atan2 ( item.position [ 1 ] - instance.control [ op.control * 3 + 1 ], item.position [ 0 ] - instance.control [ op.control * 3 ] ) + op.scalars [ 0 ] * particle_degrees;

						*field += ( target - *field ) * base::clamp ( op.scalars [ 1 ], 0.0f, 1.0f );

					}

					break;

				}

				case particle_kind::OP_MODEL_CPS: {

					int32_t k = slot - static_cast < int32_t > ( op.scalars [ 2 ] );
					int32_t cp = static_cast < int32_t > ( op.scalars [ 0 ] ) + k;

					if ( k >= 0 && k < static_cast < int32_t > ( op.scalars [ 1 ] ) && cp >= 0 && cp < particle_control_limit )
						for ( int32_t i = 0; i < 3; i++ )
							instance.local [ cp ] [ i ] = item.position [ i ];

					break;

				}

				case particle_kind::OP_DECAY_MAINTAIN:
					if ( slot < instance.particles.count ( ) - static_cast < int32_t > ( base::max ( op.scalars [ 0 ], 0.0f ) ) )
						item.dead = true;
					break;

				case particle_kind::OP_REMAP_SCALAR: {

					const float* input = op.second == 8 ? &item.created : particle_scalar ( item, op.second );

					if ( !input )
						break;

					float value = particle_remap ( *input, op.scalars );

					particle_field_write ( item, op.field, &value, 1, false );

					break;

				}

				case particle_kind::OP_END_CAP_DECAY:
					item.dead = item.dead || instance.stopped;
					break;

				case particle_kind::OP_END_CAP_TIMED:
					if ( instance.stopped ) {

						float faded = instance.stop_age / base::max ( op.scalars [ 0 ], 1e-4f );

						item.alpha *= base::clamp ( 1.0f - faded, 0.0f, 1.0f );
						item.dead = item.dead || faded >= 1.0f;

					}
					break;

				default:
					break;

			}

		}

		float& cost = instance.op_cost [ static_cast < size_t > ( o ) ];

		cost += ( static_cast < float > ( base::seconds ( ) - started ) - cost ) * particle_cost_blend;

	}

	for ( particle& item : instance.particles )
		if ( item.age > 60.0f )
			item.dead = true;

	int32_t kept = 0;

	instance.killed.clear ( );

	for ( int32_t i = 0; i < instance.particles.count ( ); i++ ) {

		if ( instance.particles [ static_cast < size_t > ( i ) ].dead ) {

			if ( instance.killed.count ( ) < particle_killed_limit )
				instance.killed.push ( instance.particles [ static_cast < size_t > ( i ) ] );

			continue;

		}

		if ( kept != i )
			instance.particles [ static_cast < size_t > ( kept ) ] = instance.particles [ static_cast < size_t > ( i ) ];

		kept++;

	}

	instance.particles.resize ( static_cast < size_t > ( kept ) );

}

void assets::reset_particle_scene ( particle_scene& scene ) {

	scene.instances.clear ( );
	scene.time = 0.0f;
	move_controls ( scene );

	if ( scene.entries.empty ( ) )
		return;

	particle_instance& root = scene.instances.emplace ( );

	root.entry = 0;
	root.random = 0x9E3779B9u;

	for ( int32_t at = 0; at < scene.instances.count ( ) && scene.instances.count ( ) < 96; at++ ) {

		int32_t entry = scene.instances [ static_cast < size_t > ( at ) ].entry;
		float delay = scene.instances [ static_cast < size_t > ( at ) ].delay;
		int32_t depth = 0;

		for ( int32_t up = scene.instances [ static_cast < size_t > ( at ) ].parent; up >= 0 && depth < 8; up = scene.instances [ static_cast < size_t > ( up ) ].parent )
			depth++;

		if ( depth >= 6 )
			continue;

		bool capped = scene.instances [ static_cast < size_t > ( at ) ].end_cap;
		const particle_system& parent_system = scene.entries [ static_cast < size_t > ( entry ) ].system;
		base::list < uint8_t > skipped;

		skipped.fill ( static_cast < size_t > ( parent_system.children.count ( ) ), 0 );

		for ( const particle_op& op : parent_system.pre_emission ) {

			if ( op.kind == particle_kind::PRE_ENABLE_CHILDREN && !op.off ) {

				uint32_t seed = 1;
				particle none;
				int32_t first = static_cast < int32_t > ( op.scalars [ 1 ] );
				int32_t wanted = static_cast < int32_t > ( evaluate_particle_float ( op.inputs [ 0 ], none, 0.0f, seed, 1 ) + 0.5f );
				int32_t member = 0;

				for ( int32_t c = 0; c < parent_system.children.count ( ); c++ ) {

					if ( parent_system.children [ static_cast < size_t > ( c ) ].group != static_cast < int32_t > ( op.scalars [ 0 ] ) )
						continue;

					if ( member < first || member >= first + base::max ( wanted, 0 ) )
						skipped [ static_cast < size_t > ( c ) ] = 1;

					member++;

				}

				continue;

			}

			if ( op.kind != particle_kind::PRE_CHOOSE_CHILDREN )
				continue;

			uint32_t seed = 0x9E3779B9u ^ ( static_cast < uint32_t > ( at + 1 ) * 0xC2B2AE35u );
			particle none;
			int32_t wanted = static_cast < int32_t > ( evaluate_particle_float ( op.inputs [ 0 ], none, 0.0f, seed, 1 ) + 0.5f );
			base::list < int32_t > members;

			for ( int32_t c = 0; c < parent_system.children.count ( ); c++ )
				if ( parent_system.children [ static_cast < size_t > ( c ) ].group == static_cast < int32_t > ( op.scalars [ 0 ] ) )
					members.push ( c );

			for ( int32_t k = members.count ( ) - 1; k > 0; k-- ) {

				int32_t pick = static_cast < int32_t > ( particle_random ( seed ) * static_cast < float > ( k + 1 ) );
				int32_t held = members [ static_cast < size_t > ( k ) ];

				pick = base::clamp ( pick, 0, k );
				members [ static_cast < size_t > ( k ) ] = members [ static_cast < size_t > ( pick ) ];
				members [ static_cast < size_t > ( pick ) ] = held;

			}

			for ( int32_t k = base::max ( wanted, 0 ); k < members.count ( ); k++ )
				skipped [ static_cast < size_t > ( members [ static_cast < size_t > ( k ) ] ) ] = 1;

		}

		for ( int32_t c = 0; c < parent_system.children.count ( ); c++ ) {

			const particle_child& child = parent_system.children [ static_cast < size_t > ( c ) ];

			if ( skipped [ static_cast < size_t > ( c ) ] )
				continue;

			for ( int32_t e = 0; e < scene.entries.count ( ); e++ ) {

				const wchar_t* path = scene.entries [ static_cast < size_t > ( e ) ].path.get ( );

				if ( !path || base::compare_folded ( path, child.path.get ( ) ) )
					continue;

				particle_instance& made = scene.instances.emplace ( );

				made.entry = e;
				made.parent = at;
				made.child = child.index;
				made.end_cap = capped || child.end_cap;
				made.delay = delay + child.delay;

				if ( child.end_cap )
					made.delay = scene.stop_time >= 0.0f ? scene.stop_time + child.delay : particle_never;
				made.random = 0x9E3779B9u ^ ( static_cast < uint32_t > ( scene.instances.count ( ) ) * 0x85EBCA6Bu );

				break;

			}

		}

	}

}

void assets::move_controls ( particle_scene& scene ) {

	float angle = scene.time * control_turn_rate;
	float radius = scene.control_radius;

	for ( int32_t cp = 0; cp < particle_control_limit; cp++ ) {

		float offset [ 3 ] = { };

		switch ( static_cast < control_motion > ( scene.control_motion [ cp ] ) ) {

			case control_motion::ORBIT:
				offset [ 0 ] = radius * math::cos ( angle );
				offset [ 1 ] = radius * math::sin ( angle );
				break;

			case control_motion::SWAY:
				offset [ 0 ] = radius * math::sin ( angle );
				break;

			case control_motion::LINE:
				offset [ 0 ] = radius * scene.time;
				break;

			default:
				break;

		}

		for ( int32_t i = 0; i < 3; i++ )
			scene.control [ cp ] [ i ] = scene.control_base [ cp ] [ i ] + offset [ i ];

	}

}

void assets::apply_preview_controls ( particle_scene& scene ) {

	if ( scene.entries.empty ( ) )
		return;

	const particle_system& root = scene.entries [ 0 ].system;

	for ( int32_t cp = 0; cp < particle_control_limit; cp++ )
		if ( root.preview_mask & ( 1ull << cp ) )
			for ( int32_t i = 0; i < 3; i++ )
				scene.control_base [ cp ] [ i ] = root.preview [ cp ] [ i ];

	move_controls ( scene );

}

void assets::step_particle_scene ( particle_scene& scene, float dt ) {

	scene.time += dt;
	move_controls ( scene );

	bool stopping = scene.stop_time >= 0.0f && scene.time >= scene.stop_time;

	for ( int32_t at = 0; at < scene.instances.count ( ); at++ ) {

		particle_instance& instance = scene.instances [ static_cast < size_t > ( at ) ];

		if ( !instance.started || stopping || instance.entry < 0 || instance.entry >= scene.entries.count ( ) )
			continue;

		for ( const particle_op& op : scene.entries [ static_cast < size_t > ( instance.entry ) ].system.operators ) {

			if ( op.kind != particle_kind::OP_RESTART )
				continue;

			float span = op.scalars [ 0 ] + ( op.scalars [ 1 ] - op.scalars [ 0 ] ) * particle_unit ( static_cast < uint32_t > ( at ), instance.next_id );

			instance.restart += dt;

			if ( span > 0.0f && instance.restart >= span ) {

				instance.restart -= span;

				for ( particle_instance& target : scene.instances ) {

					bool chosen = op.scalars [ 2 ] > 0.5f ? target.parent == at : &target == &instance;

					if ( !chosen )
						continue;

					target.time = 0.0f;
					target.started = false;
					target.carry.clear ( );

				}

			}

			break;

		}

	}

	for ( int32_t at = 0; at < scene.instances.count ( ); at++ ) {

		particle_instance& instance = scene.instances [ static_cast < size_t > ( at ) ];
		bool inherited = instance.parent >= 0 && instance.parent < at;
		const float* from = inherited ? &scene.instances [ static_cast < size_t > ( instance.parent ) ].local [ 0 ] [ 0 ] : &scene.control [ 0 ] [ 0 ];

		const float* from_angles = inherited ? &scene.instances [ static_cast < size_t > ( instance.parent ) ].local_angles [ 0 ] [ 0 ] : &scene.control_angles [ 0 ] [ 0 ];

		for ( int32_t cp = 0; cp < particle_control_limit; cp++ )
			for ( int32_t i = 0; i < 3; i++ ) {

				instance.local [ cp ] [ i ] = instance.forced_mask & ( 1ull << cp ) ? instance.forced [ cp ] [ i ] : from [ cp * 3 + i ];
				instance.local_angles [ cp ] [ i ] = from_angles [ cp * 3 + i ];

			}

		if ( instance.entry >= 0 && instance.entry < scene.entries.count ( ) )
			instance.sheets = &scene.entries [ static_cast < size_t > ( instance.entry ) ].sheets;

		instance.control = &instance.local [ 0 ] [ 0 ];
		instance.source = instance.parent >= 0 && instance.parent < scene.instances.count ( ) ? &scene.instances [ static_cast < size_t > ( instance.parent ) ] : nullptr;
		instance.stopped = stopping && !instance.end_cap;
		instance.stop_age = stopping ? scene.time - scene.stop_time : 0.0f;

		if ( scene.time < instance.delay || instance.entry < 0 || instance.entry >= scene.entries.count ( ) )
			continue;

		const particle_system& system = scene.entries [ static_cast < size_t > ( instance.entry ) ].system;

		run_pre_emission ( system, instance, scene );
		step_particle_instance ( system, instance, dt );
		set_child_controls ( system, at, scene );

	}

	if ( !scene.instances.empty ( ) )
		for ( int32_t cp = 0; cp < particle_control_limit; cp++ )
			for ( int32_t i = 0; i < 3; i++ )
				scene.control [ cp ] [ i ] = scene.instances [ 0 ].local [ cp ] [ i ];

}

void assets::set_child_controls ( const particle_system& system, int32_t at, particle_scene& scene ) {

	const particle_instance& owner = scene.instances [ static_cast < size_t > ( at ) ];

	for ( const particle_op& op : system.operators ) {

		if ( op.off || ( op.kind != particle_kind::OP_CHILD_CP && op.kind != particle_kind::OP_CHILD_CPS ) )
			continue;

		int32_t first = static_cast < int32_t > ( op.scalars [ 0 ] );
		int32_t count = op.scalars [ 5 ] > 0.5f ? owner.particles.count ( ) : static_cast < int32_t > ( op.scalars [ 1 ] );
		int32_t source = static_cast < int32_t > ( op.scalars [ 2 ] );
		int32_t attribute = static_cast < int32_t > ( op.scalars [ 3 ] );
		int32_t child = 0;

		for ( particle_instance& target : scene.instances ) {

			if ( target.parent != at )
				continue;

			int32_t slots = op.kind == particle_kind::OP_CHILD_CPS ? count : 1;

			for ( int32_t k = 0; k < slots; k++ ) {

				int32_t cp = first + k;
				int32_t pick = source + ( op.kind == particle_kind::OP_CHILD_CPS ? k : child );
				float value [ 3 ] = { };

				if ( cp < 0 || cp >= particle_control_limit || pick < 0 || pick >= owner.particles.count ( ) || ( op.kind == particle_kind::OP_CHILD_CP && child >= count ) )
					continue;

				int32_t got = particle_field_read ( owner.particles [ static_cast < size_t > ( pick ) ], attribute, value );

				for ( int32_t i = 0; i < 3; i++ )
					target.forced [ cp ] [ i ] = got == 3 ? value [ i ] : ( target.forced_mask & ( 1ull << cp ) ? target.forced [ cp ] [ i ] : 0.0f );

				if ( got == 1 )
					target.forced [ cp ] [ static_cast < int32_t > ( op.scalars [ 4 ] ) ] = value [ 0 ];

				target.forced_mask |= 1ull << cp;

			}

			child++;

		}

	}

}

void assets::run_pre_emission ( const particle_system& system, particle_instance& instance, particle_scene& scene ) {

	for ( int32_t cp = 0; cp < particle_control_limit; cp++ )
		for ( int32_t i = 0; i < 3; i++ )
			instance.control_velocity [ cp ] [ i ] = instance.prior_set ? ( instance.local [ cp ] [ i ] - instance.prior [ cp ] [ i ] ) / particle_step : 0.0f;

	for ( const particle_op& op : system.pre_emission ) {

		if ( op.off )
			continue;

		const float* base_point = instance.local [ op.control ];

		switch ( op.kind ) {

			case particle_kind::PRE_CP_ORIENT: {

				if ( op.second < 0 )
					break;

				float t = particle_unit ( static_cast < uint32_t > ( op.second ) * 7919u + 17u, 11 );

				for ( int32_t i = 0; i < 3; i++ )
					instance.local_angles [ op.second ] [ i ] = op.vectors [ 0 ] [ i ] + ( op.vectors [ 1 ] [ i ] - op.vectors [ 0 ] [ i ] ) * t;

				break;

			}

			case particle_kind::PRE_CP_POINT_AT: {

				if ( op.second < 0 )
					break;

				const float* target = instance.local [ op.second ];
				float d [ 3 ] = { base_point [ 0 ] - target [ 0 ], base_point [ 1 ] - target [ 1 ], base_point [ 2 ] - target [ 2 ] };
				float flat = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] );

				if ( flat < 1e-5f && math::abs ( d [ 2 ] ) < 1e-5f )
					break;

				instance.local_angles [ op.second ] [ 0 ] = -math::atan2 ( d [ 2 ], flat ) / particle_degrees;
				instance.local_angles [ op.second ] [ 1 ] = math::atan2 ( d [ 1 ], d [ 0 ] ) / particle_degrees;
				instance.local_angles [ op.second ] [ 2 ] = 0.0f;

				break;

			}

			case particle_kind::PRE_PLAYER:
			case particle_kind::PRE_CENTER: {

				int32_t target = static_cast < int32_t > ( op.scalars [ 0 ] );
				float at [ 3 ] = { scene.viewer [ 0 ], scene.viewer [ 1 ], scene.viewer [ 2 ] };

				if ( target < 0 )
					break;

				if ( op.kind == particle_kind::PRE_CENTER ) {

					if ( instance.particles.empty ( ) )
						break;

					for ( int32_t i = 0; i < 3; i++ )
						at [ i ] = 0.0f;

					for ( const particle& item : instance.particles )
						for ( int32_t i = 0; i < 3; i++ )
							at [ i ] += item.position [ i ];

					for ( int32_t i = 0; i < 3; i++ )
						at [ i ] /= static_cast < float > ( instance.particles.count ( ) );

				}

				for ( int32_t i = 0; i < 3; i++ )
					instance.local [ target ] [ i ] = at [ i ] + op.vectors [ 0 ] [ i ];

				break;

			}

			case particle_kind::PRE_CP_EXPRESSION: {

				int32_t target = static_cast < int32_t > ( op.scalars [ 1 ] );

				if ( target < 0 || target >= particle_control_limit )
					break;

				particle none;
				float a [ 3 ] = { };
				float b [ 3 ] = { };
				float value [ 3 ] = { };

				evaluate_particle_vector ( op.vector_inputs [ 0 ], none, &instance.local [ 0 ] [ 0 ], a );
				evaluate_particle_vector ( op.vector_inputs [ 1 ], none, &instance.local [ 0 ] [ 0 ], b );
				apply_vector_expression ( static_cast < vector_expression > ( op.second ), a, b, op.scalars [ 0 ] > 0.5f, value );

				for ( int32_t i = 0; i < 3; i++ )
					instance.local [ target ] [ i ] = value [ i ];

				break;

			}

			case particle_kind::PRE_GRAVITY_CP: {

				int32_t target = static_cast < int32_t > ( op.scalars [ 0 ] );

				if ( target < 0 || target >= particle_control_limit )
					break;

				for ( int32_t i = 0; i < 3; i++ )
					instance.local [ target ] [ i ] = base_point [ i ] - ( i == 2 ? op.scalars [ 1 ] : 0.0f );

				break;

			}

			case particle_kind::PRE_SET_CP:
			case particle_kind::PRE_SET_CPS: {

				int32_t count = op.kind == particle_kind::PRE_SET_CP ? 1 : 4;
				float origin [ 3 ] = { };

				for ( int32_t i = 0; i < 3 && op.scalars [ 4 ] < 0.5f; i++ )
					origin [ i ] = base_point [ i ];

				for ( int32_t k = 0; k < count; k++ ) {

					int32_t target = static_cast < int32_t > ( op.scalars [ k ] );

					if ( target < 0 || target >= particle_control_limit )
						continue;

					for ( int32_t i = 0; i < 3; i++ )
						instance.local [ target ] [ i ] = origin [ i ] + op.vectors [ k ] [ i ];

				}

				break;

			}

			case particle_kind::PRE_CP_DISTANCE:
			case particle_kind::PRE_REMAP_CP: {

				if ( op.second < 0 )
					break;

				float input = 0.0f;

				if ( op.kind == particle_kind::PRE_CP_DISTANCE ) {

					const float* end = instance.local [ static_cast < int32_t > ( op.scalars [ 4 ] ) ];
					float d [ 3 ] = { end [ 0 ] - base_point [ 0 ], end [ 1 ] - base_point [ 1 ], end [ 2 ] - base_point [ 2 ] };

					input = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

				} else
					input = base_point [ static_cast < int32_t > ( op.scalars [ 6 ] ) ];

				instance.local [ op.second ] [ static_cast < int32_t > ( op.scalars [ 5 ] ) ] = particle_remap ( input, op.scalars );

				break;

			}

			case particle_kind::PRE_MODEL_VOLUME:
				if ( op.second >= 0 )
					instance.local [ op.second ] [ base::clamp ( static_cast < int32_t > ( op.scalars [ 5 ] ), 0, 2 ) ] = particle_remap ( scene.control_radius * 2.0f, op.scalars );
				break;

			case particle_kind::PRE_RADIAL_SCREEN: {

				if ( op.second < 0 )
					break;

				float view [ 3 ] = { base_point [ 0 ] - scene.viewer [ 0 ], base_point [ 1 ] - scene.viewer [ 1 ], base_point [ 2 ] - scene.viewer [ 2 ] };
				float side [ 3 ] = { view [ 1 ], -view [ 0 ], 0.0f };
				float length = math::sqrt ( side [ 0 ] * side [ 0 ] + side [ 1 ] * side [ 1 ] );

				for ( int32_t i = 0; i < 3; i++ )
					instance.local [ op.second ] [ i ] = base_point [ i ] + ( length > 1e-5f ? side [ i ] / length * scene.control_radius : 0.0f );

				break;

			}

			case particle_kind::PRE_SPEED_CP: {

				if ( op.second < 0 || op.second >= particle_control_limit )
					break;

				const float* moving = instance.control_velocity [ op.control ];
				float speed = math::sqrt ( moving [ 0 ] * moving [ 0 ] + moving [ 1 ] * moving [ 1 ] + moving [ 2 ] * moving [ 2 ] );

				instance.local [ op.second ] [ base::clamp ( static_cast < int32_t > ( op.scalars [ 5 ] ), 0, 2 ) ] = particle_remap ( speed, op.scalars );

				break;

			}

			default:
				break;

		}

	}

	instance.object_radius = scene.control_radius;

	for ( const particle_op& op : system.operators ) {

		if ( op.off || op.kind != particle_kind::OP_CONNECT_PARENT || op.second < 0 || !instance.source || instance.source->particles.empty ( ) )
			continue;

		const float* from = instance.local [ op.control ];
		const particle* nearest = nullptr;
		float best = 0.0f;

		for ( const particle& other : instance.source->particles ) {

			float gap [ 3 ] = { other.position [ 0 ] - from [ 0 ], other.position [ 1 ] - from [ 1 ], other.position [ 2 ] - from [ 2 ] };
			float distance = gap [ 0 ] * gap [ 0 ] + gap [ 1 ] * gap [ 1 ] + gap [ 2 ] * gap [ 2 ];

			if ( !nearest || distance < best ) {

				nearest = &other;
				best = distance;

			}

		}

		for ( int32_t i = 0; i < 3; i++ )
			instance.local [ op.second ] [ i ] = nearest->position [ i ];

	}

	for ( int32_t cp = 0; cp < particle_control_limit; cp++ )
		for ( int32_t i = 0; i < 3; i++ )
			instance.prior [ cp ] [ i ] = instance.local [ cp ] [ i ];

	instance.prior_set = true;

}

float assets::lattice_noise ( int32_t x, int32_t y, uint32_t seed ) {

	return particle_unit ( static_cast < uint32_t > ( x ) * 73856093u ^ static_cast < uint32_t > ( y ) * 19349663u, seed );

}

float assets::value_noise ( float x, float y, uint32_t seed ) {

	int32_t ix = static_cast < int32_t > ( x >= 0.0f ? x : x - 1.0f );
	int32_t iy = static_cast < int32_t > ( y >= 0.0f ? y : y - 1.0f );
	float fx = x - static_cast < float > ( ix );
	float fy = y - static_cast < float > ( iy );
	float sx = fx * fx * ( 3.0f - 2.0f * fx );
	float sy = fy * fy * ( 3.0f - 2.0f * fy );
	float a = lattice_noise ( ix, iy, seed );
	float b = lattice_noise ( ix + 1, iy, seed );
	float c = lattice_noise ( ix, iy + 1, seed );
	float d = lattice_noise ( ix + 1, iy + 1, seed );

	return a + ( b - a ) * sx + ( c - a ) * sy + ( a - b - c + d ) * sx * sy;

}

void assets::particle_puff_texture ( int32_t size, base::list < uint8_t >& bgra ) {

	bgra.resize ( static_cast < size_t > ( size ) * static_cast < size_t > ( size ) * 4 );

	for ( int32_t y = 0; y < size; y++ ) {

		for ( int32_t x = 0; x < size; x++ ) {

			float u = ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( size ) * 2.0f - 1.0f;
			float v = ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( size ) * 2.0f - 1.0f;
			float fbm = 0.0f;
			float amplitude = 0.5f;
			float frequency = 3.0f;

			for ( int32_t octave = 0; octave < 5; octave++ ) {

				fbm += value_noise ( u * frequency + 17.0f, v * frequency + 31.0f, 9u + static_cast < uint32_t > ( octave ) ) * amplitude;
				amplitude *= 0.5f;
				frequency *= 2.0f;

			}

			float radius = math::sqrt ( u * u + v * v ) + ( fbm - 0.5f ) * 0.35f;
			float edge = base::clamp ( 1.0f - radius, 0.0f, 1.0f );
			float alpha = edge * edge * ( 0.35f + 0.65f * fbm );
			float shade = 0.72f + 0.28f * fbm;
			uint8_t* out = bgra.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( size ) + static_cast < size_t > ( x ) ) * 4;

			out [ 0 ] = static_cast < uint8_t > ( shade * 255.0f );
			out [ 1 ] = static_cast < uint8_t > ( shade * 255.0f );
			out [ 2 ] = static_cast < uint8_t > ( shade * 255.0f );
			out [ 3 ] = static_cast < uint8_t > ( base::clamp ( alpha, 0.0f, 1.0f ) * 255.0f );

		}

	}

}

int32_t assets::live_particles ( const particle_scene& scene ) {

	int32_t total = 0;

	for ( const particle_instance& instance : scene.instances )
		total += instance.particles.count ( );

	return total;

}

void assets::particle_quads ( const particle_scene& scene, const float* right, const float* up, const float* forward, base::list < float >& vertices, base::list < int32_t >& batches ) {

	vertices.clear ( );
	batches.clear ( );

	auto convert = [ ] ( const float* source, float* out ) {

		out [ 0 ] = source [ 0 ];
		out [ 1 ] = source [ 2 ];
		out [ 2 ] = -source [ 1 ];

	};

	auto corner = [ & ] ( const float* at, float u, float v, const float* rgba ) {

		for ( int32_t i = 0; i < 3; i++ )
			vertices.push ( at [ i ] );

		vertices.push ( u );
		vertices.push ( v );

		for ( int32_t i = 0; i < 4; i++ )
			vertices.push ( rgba [ i ] );

	};

	auto shaded = [ & ] ( const float* a, const float* b, const float* c, const float* d, const float* uv, const float* near_rgba, const float* far_rgba ) {

		corner ( a, uv [ 0 ], uv [ 3 ], near_rgba );
		corner ( b, uv [ 2 ], uv [ 3 ], near_rgba );
		corner ( c, uv [ 2 ], uv [ 1 ], far_rgba );
		corner ( a, uv [ 0 ], uv [ 3 ], near_rgba );
		corner ( c, uv [ 2 ], uv [ 1 ], far_rgba );
		corner ( d, uv [ 0 ], uv [ 1 ], far_rgba );

	};

	auto quad = [ & ] ( const float* a, const float* b, const float* c, const float* d, const float* uv, const float* rgba ) {

		shaded ( a, b, c, d, uv, rgba, rgba );

	};

	auto unit = [ ] ( float* v, const float* fallback ) {

		float length = math::sqrt ( v [ 0 ] * v [ 0 ] + v [ 1 ] * v [ 1 ] + v [ 2 ] * v [ 2 ] );

		for ( int32_t i = 0; i < 3; i++ )
			v [ i ] = length > 1e-5f ? v [ i ] / length : fallback [ i ];

	};

	auto spline = [ ] ( const float* p0, const float* p1, const float* p2, const float* p3, float t, float* out ) {

		float t2 = t * t;
		float t3 = t2 * t;

		for ( int32_t i = 0; i < 3; i++ )
			out [ i ] = 0.5f * ( 2.0f * p1 [ i ] + ( p2 [ i ] - p0 [ i ] ) * t + ( 2.0f * p0 [ i ] - 5.0f * p1 [ i ] + 4.0f * p2 [ i ] - p3 [ i ] ) * t2 + ( 3.0f * p1 [ i ] - p0 [ i ] - 3.0f * p2 [ i ] + p3 [ i ] ) * t3 );

	};

	auto facing = [ & ] ( float* axis ) {

		if ( axis [ 0 ] * right [ 0 ] + axis [ 1 ] * right [ 1 ] + axis [ 2 ] * right [ 2 ] < 0.0f )
			for ( int32_t i = 0; i < 3; i++ )
				axis [ i ] = -axis [ i ];

	};

	auto cross = [ ] ( const float* a, const float* b, float* out ) {

		out [ 0 ] = a [ 1 ] * b [ 2 ] - a [ 2 ] * b [ 1 ];
		out [ 1 ] = a [ 2 ] * b [ 0 ] - a [ 0 ] * b [ 2 ];
		out [ 2 ] = a [ 0 ] * b [ 1 ] - a [ 1 ] * b [ 0 ];

	};

	base::list < int32_t > order;
	base::list < float > depth;

	for ( const particle_instance& instance : scene.instances ) {

		if ( instance.entry < 0 || instance.entry >= scene.entries.count ( ) || instance.particles.empty ( ) )
			continue;

		const particle_entry& entry = scene.entries [ static_cast < size_t > ( instance.entry ) ];

		if ( entry.hidden )
			continue;

		for ( int32_t r = 0; r < entry.system.renderers.count ( ); r++ ) {

			const particle_renderer& renderer = entry.system.renderers [ static_cast < size_t > ( r ) ];

			if ( renderer.draw == particle_draw::MODELS || renderer.draw == particle_draw::OTHER || renderer.off )
				continue;

			int32_t first = vertices.count ( ) / particle_vertex_floats;
			int32_t count = instance.particles.count ( );
			const texture_sheet* sheet = r < entry.sheets.count ( ) ? &entry.sheets [ static_cast < size_t > ( r ) ] : nullptr;

			order.resize ( static_cast < size_t > ( count ) );
			depth.resize ( static_cast < size_t > ( count ) );

			for ( int32_t i = 0; i < count; i++ ) {

				float at [ 3 ] = { };
				const particle& item = instance.particles [ static_cast < size_t > ( i ) ];

				convert ( item.position, at );
				order [ static_cast < size_t > ( i ) ] = i;
				depth [ static_cast < size_t > ( i ) ] = renderer.draw == particle_draw::ROPES ? static_cast < float > ( item.id ) : -( at [ 0 ] * forward [ 0 ] + at [ 1 ] * forward [ 1 ] + at [ 2 ] * forward [ 2 ] );

			}

			for ( int32_t gap = count / 2; gap > 0; gap /= 2 ) {

				for ( int32_t i = gap; i < count; i++ ) {

					int32_t moving = order [ static_cast < size_t > ( i ) ];
					int32_t j = i;

					while ( j >= gap && depth [ static_cast < size_t > ( order [ static_cast < size_t > ( j - gap ) ] ) ] > depth [ static_cast < size_t > ( moving ) ] ) {

						order [ static_cast < size_t > ( j ) ] = order [ static_cast < size_t > ( j - gap ) ];
						j -= gap;

					}

					order [ static_cast < size_t > ( j ) ] = moving;

				}

			}

			float travelled = 0.0f;

			for ( int32_t k = 0; k < count; k++ ) {

				const particle& item = instance.particles [ static_cast < size_t > ( order [ static_cast < size_t > ( k ) ] ) ];
				float center [ 3 ] = { };
				float rgba [ 4 ] = { };
				float uv [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
				float size = item.radius * renderer.radius_scale;

				convert ( item.position, center );

				for ( int32_t i = 0; i < 3; i++ )
					rgba [ i ] = item.color [ i ] * renderer.overbright;

				rgba [ 3 ] = base::clamp ( item.alpha * renderer.alpha_scale, 0.0f, 1.0f );

				if ( rgba [ 3 ] <= 0.002f || size <= 0.0f )
					continue;

				const sheet_frame* frame = sheet ? sheet_frame_at ( *sheet, static_cast < int32_t > ( item.sequence ), item.age * renderer.animation_rate, renderer.fit_lifetime, item.age / base::max ( item.lifetime, 1e-4f ) ) : nullptr;

				if ( frame )
					for ( int32_t i = 0; i < 4; i++ )
						uv [ i ] = frame->uv [ i ];

				if ( renderer.flip_u ) {

					float swap = uv [ 0 ];

					uv [ 0 ] = uv [ 2 ];
					uv [ 2 ] = swap;

				}

				if ( renderer.flip_v ) {

					float swap = uv [ 1 ];

					uv [ 1 ] = uv [ 3 ];
					uv [ 3 ] = swap;

				}

				if ( renderer.draw == particle_draw::SPRITES || renderer.draw == particle_draw::LIGHTS ) {

					float c = math::cos ( item.roll );
					float s = math::sin ( item.roll );
					float side [ 3 ] = { };
					float top [ 3 ] = { };
					float r_axis [ 3 ] = { right [ 0 ], right [ 1 ], right [ 2 ] };
					float u_axis [ 3 ] = { up [ 0 ], up [ 1 ], up [ 2 ] };
					float normal [ 3 ] = { };
					const float world_up [ 3 ] = { 0.0f, 1.0f, 0.0f };

					convert ( item.normal, normal );
					unit ( normal, world_up );

					if ( renderer.orient == particle_orient::WORLD_Z || renderer.flat ) {

						r_axis [ 0 ] = 1.0f;
						r_axis [ 1 ] = 0.0f;
						r_axis [ 2 ] = 0.0f;
						u_axis [ 0 ] = 0.0f;
						u_axis [ 1 ] = 0.0f;
						u_axis [ 2 ] = -1.0f;

					} else if ( renderer.orient == particle_orient::SCREEN_Z ) {

						cross ( world_up, forward, r_axis );
						unit ( r_axis, right );
						facing ( r_axis );

						for ( int32_t i = 0; i < 3; i++ )
							u_axis [ i ] = world_up [ i ];

					} else if ( renderer.orient == particle_orient::NORMAL || renderer.orient == particle_orient::FULL ) {

						const float* seed = math::abs ( normal [ 1 ] ) < 0.95f ? world_up : right;

						cross ( seed, normal, r_axis );
						unit ( r_axis, right );
						cross ( normal, r_axis, u_axis );
						unit ( u_axis, up );

					} else if ( renderer.orient == particle_orient::SCREEN_NORMAL ) {

						cross ( normal, forward, r_axis );
						unit ( r_axis, right );
						cross ( forward, r_axis, u_axis );
						unit ( u_axis, up );

						if ( u_axis [ 0 ] * normal [ 0 ] + u_axis [ 1 ] * normal [ 1 ] + u_axis [ 2 ] * normal [ 2 ] < 0.0f )
							for ( int32_t i = 0; i < 3; i++ )
								u_axis [ i ] = -u_axis [ i ];

						facing ( r_axis );

					}

					for ( int32_t i = 0; i < 3; i++ ) {

						side [ i ] = ( r_axis [ i ] * c + u_axis [ i ] * s ) * size;
						top [ i ] = ( u_axis [ i ] * c - r_axis [ i ] * s ) * size;

					}

					float a [ 3 ] = { center [ 0 ] - side [ 0 ] - top [ 0 ], center [ 1 ] - side [ 1 ] - top [ 1 ], center [ 2 ] - side [ 2 ] - top [ 2 ] };
					float b [ 3 ] = { center [ 0 ] + side [ 0 ] - top [ 0 ], center [ 1 ] + side [ 1 ] - top [ 1 ], center [ 2 ] + side [ 2 ] - top [ 2 ] };
					float c3 [ 3 ] = { center [ 0 ] + side [ 0 ] + top [ 0 ], center [ 1 ] + side [ 1 ] + top [ 1 ], center [ 2 ] + side [ 2 ] + top [ 2 ] };
					float d [ 3 ] = { center [ 0 ] - side [ 0 ] + top [ 0 ], center [ 1 ] - side [ 1 ] + top [ 1 ], center [ 2 ] - side [ 2 ] + top [ 2 ] };

					quad ( a, b, c3, d, uv, rgba );

				} else if ( renderer.draw == particle_draw::TRAILS ) {

					float motion [ 3 ] = { };

					convert ( item.velocity, motion );

					float speed = math::sqrt ( motion [ 0 ] * motion [ 0 ] + motion [ 1 ] * motion [ 1 ] + motion [ 2 ] * motion [ 2 ] );
					float length = base::clamp ( speed * item.trail * renderer.length_scale, renderer.min_length, renderer.max_length );

					if ( renderer.length_fade > 1e-5f )
						length *= base::clamp ( item.age / renderer.length_fade, 0.0f, 1.0f );

					float way [ 3 ] = { 0.0f, 1.0f, 0.0f };

					if ( speed > 1e-4f )
						for ( int32_t i = 0; i < 3; i++ )
							way [ i ] = motion [ i ] / speed;

					float side [ 3 ] = { way [ 1 ] * forward [ 2 ] - way [ 2 ] * forward [ 1 ], way [ 2 ] * forward [ 0 ] - way [ 0 ] * forward [ 2 ], way [ 0 ] * forward [ 1 ] - way [ 1 ] * forward [ 0 ] };
					float side_length = math::sqrt ( side [ 0 ] * side [ 0 ] + side [ 1 ] * side [ 1 ] + side [ 2 ] * side [ 2 ] );

					for ( int32_t i = 0; i < 3; i++ )
						side [ i ] = side_length > 1e-5f ? side [ i ] / side_length * size : right [ i ] * size;

					float tail [ 3 ] = { center [ 0 ] - way [ 0 ] * length, center [ 1 ] - way [ 1 ] * length, center [ 2 ] - way [ 2 ] * length };
					float taper = base::max ( renderer.taper, 0.0f );
					float a [ 3 ] = { tail [ 0 ] - side [ 0 ] * taper, tail [ 1 ] - side [ 1 ] * taper, tail [ 2 ] - side [ 2 ] * taper };
					float b [ 3 ] = { tail [ 0 ] + side [ 0 ] * taper, tail [ 1 ] + side [ 1 ] * taper, tail [ 2 ] + side [ 2 ] * taper };
					float c3 [ 3 ] = { center [ 0 ] + side [ 0 ], center [ 1 ] + side [ 1 ], center [ 2 ] + side [ 2 ] };
					float d [ 3 ] = { center [ 0 ] - side [ 0 ], center [ 1 ] - side [ 1 ], center [ 2 ] - side [ 2 ] };
					float tail_rgba [ 4 ] = { rgba [ 0 ] * renderer.tail_color [ 0 ], rgba [ 1 ] * renderer.tail_color [ 1 ], rgba [ 2 ] * renderer.tail_color [ 2 ], base::clamp ( rgba [ 3 ] * renderer.tail_alpha, 0.0f, 1.0f ) };

					shaded ( a, b, c3, d, uv, tail_rgba, rgba );

				} else if ( renderer.draw == particle_draw::ROPES && k + 1 < count ) {

					const particle& next = instance.particles [ static_cast < size_t > ( order [ static_cast < size_t > ( k + 1 ) ] ) ];
					const particle& before = instance.particles [ static_cast < size_t > ( order [ static_cast < size_t > ( k > 0 ? k - 1 : k ) ] ) ];
					const particle& after = instance.particles [ static_cast < size_t > ( order [ static_cast < size_t > ( k + 2 < count ? k + 2 : k + 1 ) ] ) ];
					float other [ 3 ] = { };
					float prior [ 3 ] = { };
					float later [ 3 ] = { };

					convert ( next.position, other );
					convert ( before.position, prior );
					convert ( after.position, later );

					float next_size = next.radius * renderer.radius_scale;
					int32_t steps = base::clamp ( renderer.tessellation, 0, particle_rope_tessellation ) + 1;

					for ( int32_t step = 0; step < steps; step++ ) {

						float t0 = static_cast < float > ( step ) / static_cast < float > ( steps );
						float t1 = static_cast < float > ( step + 1 ) / static_cast < float > ( steps );
						float from [ 3 ] = { };
						float to [ 3 ] = { };

						spline ( prior, center, other, later, t0, from );
						spline ( prior, center, other, later, t1, to );

						float from_size = size + ( next_size - size ) * t0;
						float to_size = size + ( next_size - size ) * t1;
						float way [ 3 ] = { to [ 0 ] - from [ 0 ], to [ 1 ] - from [ 1 ], to [ 2 ] - from [ 2 ] };
						float side [ 3 ] = { way [ 1 ] * forward [ 2 ] - way [ 2 ] * forward [ 1 ], way [ 2 ] * forward [ 0 ] - way [ 0 ] * forward [ 2 ], way [ 0 ] * forward [ 1 ] - way [ 1 ] * forward [ 0 ] };
						float side_length = math::sqrt ( side [ 0 ] * side [ 0 ] + side [ 1 ] * side [ 1 ] + side [ 2 ] * side [ 2 ] );

						if ( side_length < 1e-5f )
							continue;

						for ( int32_t i = 0; i < 3; i++ )
							side [ i ] /= side_length;

						float a [ 3 ] = { from [ 0 ] - side [ 0 ] * from_size, from [ 1 ] - side [ 1 ] * from_size, from [ 2 ] - side [ 2 ] * from_size };
						float b [ 3 ] = { from [ 0 ] + side [ 0 ] * from_size, from [ 1 ] + side [ 1 ] * from_size, from [ 2 ] + side [ 2 ] * from_size };
						float c3 [ 3 ] = { to [ 0 ] + side [ 0 ] * to_size, to [ 1 ] + side [ 1 ] * to_size, to [ 2 ] + side [ 2 ] * to_size };
						float d [ 3 ] = { to [ 0 ] - side [ 0 ] * to_size, to [ 1 ] - side [ 1 ] * to_size, to [ 2 ] - side [ 2 ] * to_size };
						float span = math::sqrt ( way [ 0 ] * way [ 0 ] + way [ 1 ] * way [ 1 ] + way [ 2 ] * way [ 2 ] );

						if ( renderer.v_world <= 1e-3f ) {

							quad ( a, b, c3, d, uv, rgba );
							continue;

						}

						float v_start = ( travelled + scene.time * renderer.v_scroll ) / renderer.v_world + renderer.v_offset;
						float v_end = v_start + span / renderer.v_world;
						float s0 = 0.0f;
						int32_t pieces = 0;

						travelled += span;

						while ( s0 < 1.0f && pieces++ < particle_rope_pieces ) {

							float v0 = v_start + ( v_end - v_start ) * s0;
							float floor0 = static_cast < float > ( static_cast < int64_t > ( v0 ) );

							if ( floor0 > v0 )
								floor0 -= 1.0f;

							if ( v0 - floor0 > 0.99999f )
								floor0 += 1.0f;

							float s1 = v_end - v_start > 1e-6f ? base::min ( ( floor0 + 1.0f - v_start ) / ( v_end - v_start ), 1.0f ) : 1.0f;
							float f0 = v0 - floor0;
							float f1 = s1 >= 1.0f ? v_end - floor0 : 1.0f;
							float piece [ 4 ] [ 3 ] = { };

							for ( int32_t i = 0; i < 3; i++ ) {

								piece [ 0 ] [ i ] = a [ i ] + ( d [ i ] - a [ i ] ) * s0;
								piece [ 1 ] [ i ] = b [ i ] + ( c3 [ i ] - b [ i ] ) * s0;
								piece [ 2 ] [ i ] = b [ i ] + ( c3 [ i ] - b [ i ] ) * s1;
								piece [ 3 ] [ i ] = a [ i ] + ( d [ i ] - a [ i ] ) * s1;

							}

							float piece_uv [ 4 ] = { uv [ 0 ], uv [ 3 ] + ( uv [ 1 ] - uv [ 3 ] ) * f1, uv [ 2 ], uv [ 3 ] + ( uv [ 1 ] - uv [ 3 ] ) * f0 };

							quad ( piece [ 0 ], piece [ 1 ], piece [ 2 ], piece [ 3 ], piece_uv, rgba );

							if ( s1 <= s0 )
								break;

							s0 = s1;

						}

					}

				}

			}

			int32_t made = vertices.count ( ) / particle_vertex_floats - first;

			if ( made <= 0 )
				continue;

			batches.push ( first );
			batches.push ( made );
			batches.push ( r < entry.slots.count ( ) ? entry.slots [ static_cast < size_t > ( r ) ] : -1 );
			batches.push ( static_cast < int32_t > ( renderer.blend ) );

		}

	}

}