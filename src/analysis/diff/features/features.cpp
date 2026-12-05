#include "analysis/diff/features/features.h"
#include "analysis/calls/calls.h"
#include "analysis/signatures/signatures.h"
#include "x86/instruction/instruction.h"
#include "arm64/instruction/instruction.h"
#include "base/math/math.h"

uint32_t analysis::mnemonic_bucket ( const char* text ) {

	uint32_t hash = 2166136261u;

	for ( ; *text; text++ )
		hash = ( hash ^ static_cast < uint8_t > ( *text ) ) * 16777619u;

	return hash % mix_buckets;

}

void analysis::describe_function ( const database& db, int32_t index, function_shape& out ) {

	const function_info& item = db.functions [ static_cast < size_t > ( index ) ];

	out = function_shape ( );
	out.blocks = item.blocks;
	analysis::function_key ( db, index, out.exact, false );

	if ( db.arm && db.cpu == isa::ARM64 ) {

		for ( uint64_t at = item.start & ~3ull; at + 4 <= item.end; at += 4 ) {

			arm64::instruction ins;

			if ( !db.decode_arm ( at, ins ) )
				continue;

			out.instructions++;
			out.mix [ mnemonic_bucket ( ins.name ) ]++;
			out.calls += ins.control == arm64::flow::CALL ? 1 : 0;
			out.returns += ins.control == arm64::flow::RETURN ? 1 : 0;

		}

		return;

	}

	uint64_t at = item.start;

	while ( at < item.end ) {

		x86::instruction ins;

		if ( !db.is_start ( at ) || !db.decode ( at, ins ) ) {

			at++;

			continue;

		}

		at += ins.length;
		out.instructions++;
		out.mix [ ( static_cast < uint32_t > ( ins.name ) * 2654435761u >> 7 ) % mix_buckets ]++;
		out.calls += ins.control == x86::flow::CALL ? 1 : 0;
		out.returns += ins.control == x86::flow::RETURN ? 1 : 0;

	}

}

void analysis::describe_program ( const database& db, program_shape& out ) {

	int32_t total = db.functions.count ( );

	out.shapes.resize ( static_cast < size_t > ( total ) );

	for ( int32_t i = 0; i < total; i++ )
		describe_function ( db, i, out.shapes [ static_cast < size_t > ( i ) ] );

	call_graph ( db, out.callees, out.callers );

}

double analysis::shape_similarity ( const function_shape& a, const function_shape& b ) {

	auto ratio = [ ] ( uint32_t x, uint32_t y ) {

		if ( !x && !y )
			return 1.0;

		return static_cast < double > ( x < y ? x : y ) / static_cast < double > ( x > y ? x : y );

	};

	double dot = 0.0;
	double left = 0.0;
	double right = 0.0;

	for ( int32_t i = 0; i < mix_buckets; i++ ) {

		dot += static_cast < double > ( a.mix [ i ] ) * b.mix [ i ];
		left += static_cast < double > ( a.mix [ i ] ) * a.mix [ i ];
		right += static_cast < double > ( b.mix [ i ] ) * b.mix [ i ];

	}

	double cosine = left > 0.0 && right > 0.0 ? dot / ( math::sqrt ( left ) * math::sqrt ( right ) ) : ( left == right ? 1.0 : 0.0 );

	return cosine * 0.4 + ratio ( a.instructions, b.instructions ) * 0.25 + ratio ( a.blocks, b.blocks ) * 0.2 + ratio ( a.calls, b.calls ) * 0.1 + ratio ( a.returns, b.returns ) * 0.05;

}

uint64_t analysis::structure_key ( const function_shape& item ) {

	uint64_t key = 1469598103934665603ull;
	uint64_t parts [ 4 ] = { item.instructions, item.blocks, item.calls, item.returns };

	for ( uint64_t part : parts )
		key = ( key ^ part ) * 1099511628211ull;

	for ( uint32_t bucket : item.mix )
		key = ( key ^ bucket ) * 1099511628211ull;

	return key ? key : 1;

}
