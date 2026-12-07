#include "assets/particle_sim/particle_sim.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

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

float assets::evaluate_particle_float ( const particle_float& input, const particle& item, float time, uint32_t& random, int32_t limit ) {

	float x = 0.0f;

	switch ( input.source ) {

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
			x = static_cast < float > ( item.id ) / static_cast < float > ( base::max ( limit, 1 ) );
			break;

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
		case 18: return &item.scratch;
		default: return nullptr;

	}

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

	for ( const particle_op& op : system.initializers ) {

		bool placed = op.kind == particle_kind::INIT_SPHERE || op.kind == particle_kind::INIT_BOX || op.kind == particle_kind::INIT_RING;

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

				float value = evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, random, system.max_particles );
				float* field = particle_scalar ( item, op.field );

				if ( op.field == 4 || op.field == 5 )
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

				for ( int32_t i = 0; i < 3; i++ )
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

			default:
				break;

		}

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

	auto emit = [ & ] ( int32_t count ) {

		for ( int32_t k = 0; k < count && instance.particles.count ( ) < system.max_particles; k++ ) {

			particle& made = instance.particles.emplace ( );

			spawn_particle ( system, instance, made );

		}

	};

	if ( !instance.started ) {

		instance.started = true;
		emit ( system.initial_particles );

	}

	for ( int32_t e = 0; e < system.emitters.count ( ); e++ ) {

		const particle_op& op = system.emitters [ static_cast < size_t > ( e ) ];
		particle none;
		float& carry = instance.carry [ static_cast < size_t > ( e ) ];

		if ( op.kind == particle_kind::EMIT_INSTANT ) {

			if ( before <= op.start && op.start < now ) {

				float count = evaluate_particle_float ( op.inputs [ 0 ], none, before, instance.random, system.max_particles );

				emit ( static_cast < int32_t > ( count + 0.5f ) );

			}

		} else if ( op.kind == particle_kind::EMIT_CONTINUOUS ) {

			float duration = evaluate_particle_float ( op.inputs [ 1 ], none, before, instance.random, system.max_particles );
			bool active = now > op.start && ( duration <= 0.0f || before < op.start + duration );

			if ( active ) {

				carry += evaluate_particle_float ( op.inputs [ 0 ], none, before, instance.random, system.max_particles ) * dt;

				int32_t whole = static_cast < int32_t > ( carry );

				carry -= static_cast < float > ( whole );
				emit ( whole );

			}

		} else if ( op.kind == particle_kind::EMIT_MAINTAIN && now > op.start ) {

			int32_t wanted = static_cast < int32_t > ( evaluate_particle_float ( op.inputs [ 0 ], none, before, instance.random, system.max_particles ) );

			emit ( wanted - instance.particles.count ( ) );

		}

	}

	instance.time = now;

	for ( particle& item : instance.particles ) {

		item.age += dt;
		item.radius = item.base_radius;
		item.alpha = item.base_alpha;

		for ( int32_t i = 0; i < 3; i++ )
			item.color [ i ] = item.base_color [ i ];

		float life = base::max ( item.lifetime, 1e-4f );
		float fraction = item.age / life;

		for ( const particle_op& op : system.operators ) {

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

					float value = evaluate_particle_float ( op.inputs [ 0 ], item, instance.time, instance.random, system.max_particles );
					float* field = particle_scalar ( item, op.field );

					if ( op.field == 4 || op.field == 5 )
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

				default:
					break;

			}

		}

		if ( item.age > 60.0f )
			item.dead = true;

	}

	int32_t kept = 0;

	for ( int32_t i = 0; i < instance.particles.count ( ); i++ ) {

		if ( instance.particles [ static_cast < size_t > ( i ) ].dead )
			continue;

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

		for ( const particle_child& child : scene.entries [ static_cast < size_t > ( entry ) ].system.children ) {

			if ( child.end_cap )
				continue;

			for ( int32_t e = 0; e < scene.entries.count ( ); e++ ) {

				const wchar_t* path = scene.entries [ static_cast < size_t > ( e ) ].path.get ( );

				if ( !path || base::compare_folded ( path, child.path.get ( ) ) )
					continue;

				particle_instance& made = scene.instances.emplace ( );

				made.entry = e;
				made.parent = at;
				made.delay = delay + child.delay;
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

void assets::step_particle_scene ( particle_scene& scene, float dt ) {

	scene.time += dt;
	move_controls ( scene );

	for ( particle_instance& instance : scene.instances ) {

		instance.control = &scene.control [ 0 ] [ 0 ];

		if ( scene.time < instance.delay || instance.entry < 0 || instance.entry >= scene.entries.count ( ) )
			continue;

		step_particle_instance ( scene.entries [ static_cast < size_t > ( instance.entry ) ].system, instance, dt );

	}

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

	auto quad = [ & ] ( const float* a, const float* b, const float* c, const float* d, const float* uv, const float* rgba ) {

		corner ( a, uv [ 0 ], uv [ 3 ], rgba );
		corner ( b, uv [ 2 ], uv [ 3 ], rgba );
		corner ( c, uv [ 2 ], uv [ 1 ], rgba );
		corner ( a, uv [ 0 ], uv [ 3 ], rgba );
		corner ( c, uv [ 2 ], uv [ 1 ], rgba );
		corner ( d, uv [ 0 ], uv [ 1 ], rgba );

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

			if ( renderer.draw == particle_draw::MODELS || renderer.draw == particle_draw::OTHER )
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

				if ( renderer.draw == particle_draw::SPRITES ) {

					float c = math::cos ( item.roll );
					float s = math::sin ( item.roll );
					float side [ 3 ] = { };
					float top [ 3 ] = { };
					const float flat_right [ 3 ] = { 1.0f, 0.0f, 0.0f };
					const float flat_up [ 3 ] = { 0.0f, 0.0f, -1.0f };
					const float* r_axis = renderer.flat ? flat_right : right;
					const float* u_axis = renderer.flat ? flat_up : up;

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
					float length = base::clamp ( speed * item.trail, renderer.min_length, renderer.max_length );
					float way [ 3 ] = { 0.0f, 1.0f, 0.0f };

					if ( speed > 1e-4f )
						for ( int32_t i = 0; i < 3; i++ )
							way [ i ] = motion [ i ] / speed;

					float side [ 3 ] = { way [ 1 ] * forward [ 2 ] - way [ 2 ] * forward [ 1 ], way [ 2 ] * forward [ 0 ] - way [ 0 ] * forward [ 2 ], way [ 0 ] * forward [ 1 ] - way [ 1 ] * forward [ 0 ] };
					float side_length = math::sqrt ( side [ 0 ] * side [ 0 ] + side [ 1 ] * side [ 1 ] + side [ 2 ] * side [ 2 ] );

					for ( int32_t i = 0; i < 3; i++ )
						side [ i ] = side_length > 1e-5f ? side [ i ] / side_length * size : right [ i ] * size;

					float tail [ 3 ] = { center [ 0 ] - way [ 0 ] * length, center [ 1 ] - way [ 1 ] * length, center [ 2 ] - way [ 2 ] * length };
					float a [ 3 ] = { tail [ 0 ] - side [ 0 ], tail [ 1 ] - side [ 1 ], tail [ 2 ] - side [ 2 ] };
					float b [ 3 ] = { tail [ 0 ] + side [ 0 ], tail [ 1 ] + side [ 1 ], tail [ 2 ] + side [ 2 ] };
					float c3 [ 3 ] = { center [ 0 ] + side [ 0 ], center [ 1 ] + side [ 1 ], center [ 2 ] + side [ 2 ] };
					float d [ 3 ] = { center [ 0 ] - side [ 0 ], center [ 1 ] - side [ 1 ], center [ 2 ] - side [ 2 ] };

					quad ( a, b, c3, d, uv, rgba );

				} else if ( renderer.draw == particle_draw::ROPES && k + 1 < count ) {

					const particle& next = instance.particles [ static_cast < size_t > ( order [ static_cast < size_t > ( k + 1 ) ] ) ];
					float other [ 3 ] = { };

					convert ( next.position, other );

					float way [ 3 ] = { other [ 0 ] - center [ 0 ], other [ 1 ] - center [ 1 ], other [ 2 ] - center [ 2 ] };
					float side [ 3 ] = { way [ 1 ] * forward [ 2 ] - way [ 2 ] * forward [ 1 ], way [ 2 ] * forward [ 0 ] - way [ 0 ] * forward [ 2 ], way [ 0 ] * forward [ 1 ] - way [ 1 ] * forward [ 0 ] };
					float side_length = math::sqrt ( side [ 0 ] * side [ 0 ] + side [ 1 ] * side [ 1 ] + side [ 2 ] * side [ 2 ] );
					float next_size = next.radius * renderer.radius_scale;

					if ( side_length < 1e-5f )
						continue;

					for ( int32_t i = 0; i < 3; i++ )
						side [ i ] /= side_length;

					float a [ 3 ] = { center [ 0 ] - side [ 0 ] * size, center [ 1 ] - side [ 1 ] * size, center [ 2 ] - side [ 2 ] * size };
					float b [ 3 ] = { center [ 0 ] + side [ 0 ] * size, center [ 1 ] + side [ 1 ] * size, center [ 2 ] + side [ 2 ] * size };
					float c3 [ 3 ] = { other [ 0 ] + side [ 0 ] * next_size, other [ 1 ] + side [ 1 ] * next_size, other [ 2 ] + side [ 2 ] * next_size };
					float d [ 3 ] = { other [ 0 ] - side [ 0 ] * next_size, other [ 1 ] - side [ 1 ] * next_size, other [ 2 ] - side [ 2 ] * next_size };

					quad ( a, b, c3, d, uv, rgba );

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