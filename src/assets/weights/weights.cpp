#include "assets/weights/weights.h"
#include "base/math/math.h"

float assets::weight_sum ( const vertex_weights& value ) {

	float sum = 0.0f;

	for ( int32_t k = 0; k < weight_slots; k++ )
		if ( value.bones [ k ] >= 0 )
			sum += value.weights [ k ];

	return sum;

}

float assets::weight_of ( const vertex_weights& value, int32_t bone ) {

	float sum = 0.0f;

	for ( int32_t k = 0; k < weight_slots; k++ )
		if ( value.bones [ k ] == bone )
			sum += value.weights [ k ];

	return sum;

}

void assets::quantize_weights ( vertex_weights& value ) {

	float sum = weight_sum ( value );

	if ( sum <= 0.0f ) {

		for ( int32_t k = 0; k < weight_slots; k++ )
			value.weights [ k ] = 0.0f;

		if ( value.bones [ 0 ] >= 0 )
			value.weights [ 0 ] = 1.0f;

		return;

	}

	int32_t bytes [ weight_slots ] = { };
	int32_t total = 0;
	int32_t strongest = 0;

	for ( int32_t k = 0; k < weight_slots; k++ ) {

		float share = value.bones [ k ] >= 0 ? value.weights [ k ] / sum : 0.0f;

		bytes [ k ] = static_cast < int32_t > ( share * 255.0f + 0.5f );
		total += bytes [ k ];

		if ( bytes [ k ] > bytes [ strongest ] )
			strongest = k;

	}

	bytes [ strongest ] += 255 - total;

	for ( int32_t k = 0; k < weight_slots; k++ ) {

		if ( bytes [ k ] < 0 )
			bytes [ k ] = 0;

		value.weights [ k ] = static_cast < float > ( bytes [ k ] ) / 255.0f;

		if ( bytes [ k ] == 0 && k != strongest )
			value.weights [ k ] = 0.0f;

	}

}

void assets::keep_strongest ( const base::list < weight_entry >& entries, vertex_weights& out ) {

	base::list < weight_entry > merged;

	for ( const weight_entry& entry : entries ) {

		if ( entry.bone < 0 || entry.weight <= 0.0f )
			continue;

		bool found = false;

		for ( weight_entry& existing : merged )
			if ( existing.bone == entry.bone ) {

				existing.weight += entry.weight;
				found = true;

			}

		if ( !found )
			merged.push ( entry );

	}

	int32_t first_bone = out.bones [ 0 ];

	out = vertex_weights ( );

	for ( int32_t k = 0; k < weight_slots; k++ ) {

		int32_t best = -1;

		for ( int32_t i = 0; i < merged.count ( ); i++ )
			if ( merged [ static_cast < size_t > ( i ) ].bone >= 0 && ( best < 0 || merged [ static_cast < size_t > ( i ) ].weight > merged [ static_cast < size_t > ( best ) ].weight ) )
				best = i;

		if ( best < 0 )
			break;

		out.bones [ k ] = merged [ static_cast < size_t > ( best ) ].bone;
		out.weights [ k ] = merged [ static_cast < size_t > ( best ) ].weight;
		merged [ static_cast < size_t > ( best ) ].bone = -1;

	}

	if ( out.bones [ 0 ] < 0 ) {

		out.bones [ 0 ] = first_bone;
		out.weights [ 0 ] = 1.0f;

	}

	quantize_weights ( out );

}

void assets::add_weight ( vertex_weights& value, int32_t bone, float amount ) {

	set_weight ( value, bone, base::max ( 0.0f, base::min ( 1.0f, weight_of ( value, bone ) + amount ) ) );

}

void assets::set_weight ( vertex_weights& value, int32_t bone, float amount ) {

	float target = base::max ( 0.0f, base::min ( 1.0f, amount ) );
	int32_t room = target > 0.0f ? weight_slots - 1 : weight_slots;
	weight_entry kept [ weight_slots ];
	int32_t kept_count = 0;
	float others = 0.0f;
	bool used [ weight_slots ] = { };

	for ( int32_t pick = 0; pick < room; pick++ ) {

		int32_t best = -1;

		for ( int32_t k = 0; k < weight_slots; k++ )
			if ( !used [ k ] && value.bones [ k ] >= 0 && value.bones [ k ] != bone && value.weights [ k ] > 0.0f && ( best < 0 || value.weights [ k ] > value.weights [ best ] ) )
				best = k;

		if ( best < 0 )
			break;

		used [ best ] = true;
		kept [ kept_count ].bone = value.bones [ best ];
		kept [ kept_count ].weight = value.weights [ best ];
		others += value.weights [ best ];
		kept_count++;

	}

	base::list < weight_entry > entries;

	for ( int32_t k = 0; k < kept_count; k++ ) {

		weight_entry& entry = entries.emplace ( );

		entry.bone = kept [ k ].bone;
		entry.weight = others > 0.0f ? kept [ k ].weight / others * ( 1.0f - target ) : 0.0f;

	}

	if ( target > 0.0f ) {

		weight_entry& entry = entries.emplace ( );

		entry.bone = bone;
		entry.weight = target;

	}

	keep_strongest ( entries, value );

}

void assets::blend_weights ( const vertex_weights* sources, const float* factors, int32_t count, vertex_weights& out ) {

	base::list < weight_entry > entries;

	for ( int32_t i = 0; i < count; i++ )
		for ( int32_t k = 0; k < weight_slots; k++ ) {

			if ( sources [ i ].bones [ k ] < 0 || sources [ i ].weights [ k ] <= 0.0f )
				continue;

			weight_entry& entry = entries.emplace ( );

			entry.bone = sources [ i ].bones [ k ];
			entry.weight = sources [ i ].weights [ k ] * factors [ i ];

		}

	keep_strongest ( entries, out );

}

bool assets::same_weights ( const vertex_weights& a, const vertex_weights& b, float tolerance ) {

	for ( int32_t k = 0; k < weight_slots; k++ ) {

		if ( a.bones [ k ] >= 0 && math::abs ( weight_of ( b, a.bones [ k ] ) - weight_of ( a, a.bones [ k ] ) ) > tolerance )
			return false;

		if ( b.bones [ k ] >= 0 && math::abs ( weight_of ( a, b.bones [ k ] ) - weight_of ( b, b.bones [ k ] ) ) > tolerance )
			return false;

	}

	return true;

}