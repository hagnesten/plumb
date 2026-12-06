#include "gauge/anchors/anchors.h"
#include "x86/decoder/decoder.h"

bool gauge::decode_at ( const loader::binary& file, uint64_t address, x86::instruction& out ) {

	uint64_t offset = 0;

	if ( !file.data || !file.offset_of ( address, offset ) || offset >= file.size )
		return false;

	uint64_t room = file.size - offset;

	return x86::decode ( file.data + offset, static_cast < size_t > ( room < 16 ? room : 16 ), address, true, out );

}

void gauge::anchor_pattern ( const anchor& item, analysis::pattern& out ) {

	out.bytes.clear ( );
	out.mask.clear ( );

	for ( int32_t i = 0; i < item.length; i++ )
		analysis::add_byte ( out, item.bytes [ i ], item.fixed [ i ] != 0 );

}

bool gauge::anchor_at ( const loader::binary& file, uint64_t site, uint64_t target, const pointer_path& path, anchor& out ) {

	x86::instruction first;

	if ( !decode_at ( file, site, first ) )
		return false;

	bool loads_target = false;

	for ( int32_t i = 0; i < first.count && i < 5; i++ ) {

		const x86::operand& item = first.operands [ i ];

		if ( item.memory ( ) && item.rip_relative ( ) && first.address + first.length + static_cast < uint64_t > ( item.value ) == target )
			loads_target = true;

	}

	if ( !loads_target || first.displacement_size != 4 )
		return false;

	out = anchor ( );

	uint64_t offset = 0;

	if ( !file.offset_of ( site, offset ) )
		return false;

	int32_t at = 0;
	int32_t expected = 0;
	uint64_t address = site;

	for ( int32_t step = 0; step < anchor_window && expected < path.depth; step++ ) {

		x86::instruction ins;

		if ( !decode_at ( file, address, ins ) || at + ins.length > anchor_bytes_max )
			return false;

		for ( int32_t i = 0; i < ins.length; i++ ) {

			out.bytes [ at + i ] = file.data [ offset + static_cast < uint64_t > ( at + i ) ];
			out.fixed [ at + i ] = 1;

		}

		bool relative_branch = ins.count && ins.operands [ 0 ].type == x86::kind::REL;

		if ( relative_branch && ins.immediate_size >= 2 ) {

			for ( int32_t i = 0; i < ins.immediate_size; i++ )
				out.fixed [ at + ins.immediate_offset + i ] = 0;

		}

		if ( step == 0 ) {

			if ( out.slot_count >= anchor_slot_max )
				return false;

			anchor_slot& slot = out.slots [ out.slot_count++ ];

			slot.type = slot_kind::RIP;
			slot.at = at + first.displacement_offset;
			slot.size = 4;
			slot.end = at + first.length;
			slot.value = static_cast < int32_t > ( file.read32 ( offset + static_cast < uint64_t > ( slot.at ) ) );
			slot.role = -1;

			for ( int32_t i = 0; i < 4; i++ )
				out.fixed [ slot.at + i ] = 0;

		} else if ( ins.displacement_size ) {

			bool rip = false;
			bool matched = false;

			for ( int32_t i = 0; i < ins.count && i < 5; i++ ) {

				const x86::operand& item = ins.operands [ i ];

				if ( !item.memory ( ) )
					continue;

				if ( item.rip_relative ( ) )
					rip = true;
				else if ( item.base && expected < path.depth && item.value == path.offsets [ expected ] )
					matched = true;

			}

			if ( rip ) {

				for ( int32_t i = 0; i < ins.displacement_size; i++ )
					out.fixed [ at + ins.displacement_offset + i ] = 0;

			} else if ( matched ) {

				if ( out.slot_count >= anchor_slot_max )
					return false;

				anchor_slot& slot = out.slots [ out.slot_count++ ];
				uint64_t where = offset + static_cast < uint64_t > ( at + ins.displacement_offset );

				slot.type = slot_kind::DISPLACEMENT;
				slot.at = at + ins.displacement_offset;
				slot.size = ins.displacement_size;
				slot.end = at + ins.length;
				slot.value = ins.displacement_size == 1 ? static_cast < int8_t > ( file.data [ where ] ) : static_cast < int32_t > ( file.read32 ( where ) );
				slot.role = expected;
				expected++;

				for ( int32_t i = 0; i < ins.displacement_size; i++ )
					out.fixed [ at + ins.displacement_offset + i ] = 0;

			}

		}

		at += ins.length;
		address += ins.length;

	}

	out.length = at;

	return expected == path.depth && at >= 8;

}

bool gauge::build_anchors ( const analysis::database& db, const loader::binary& file, const pointer_path& path, anchor_set& out ) {

	out = anchor_set ( );

	if ( path.depth < 1 || path.depth > pointer_depth_max )
		return false;

	uint64_t target = file.base + path.offset;
	int32_t first = 0;
	int32_t count = 0;

	db.refs_to ( target, first, count );

	for ( int32_t k = 0; k < count && k < 48 && out.count < anchor_per_path; k++ ) {

		uint64_t site = db.ref_source ( db.refs [ static_cast < size_t > ( first + k ) ] );
		anchor candidate;

		if ( !anchor_at ( file, site, target, path, candidate ) )
			continue;

		analysis::pattern find;
		base::list < uint64_t > hits;

		anchor_pattern ( candidate, find );

		if ( analysis::scan ( file, find, true, hits, 4 ) != 1 )
			continue;

		out.items [ out.count++ ] = candidate;

	}

	return out.count > 0;

}

bool gauge::read_slot ( const loader::binary& file, uint64_t hit, const anchor_slot& slot, int64_t& value ) {

	uint64_t offset = 0;

	if ( !file.offset_of ( hit, offset ) )
		return false;

	uint64_t where = offset + static_cast < uint64_t > ( slot.at );

	if ( where + static_cast < uint64_t > ( slot.size ) > file.size )
		return false;

	value = slot.size == 1 ? static_cast < int64_t > ( static_cast < int8_t > ( file.data [ where ] ) ) : static_cast < int64_t > ( static_cast < int32_t > ( file.read32 ( where ) ) );

	return true;

}

void gauge::resolve_anchors ( const loader::binary& file, const anchor_set& set, const pointer_path& path, anchor_result& out ) {

	out = anchor_result ( );
	out.tried = set.count;

	uint64_t found_offset = 0;
	int32_t found_offsets [ pointer_depth_max ] = { };
	bool have = false;
	bool disagree = false;
	bool crowded = false;

	for ( int32_t a = 0; a < set.count; a++ ) {

		analysis::pattern find;
		base::list < uint64_t > hits;

		anchor_pattern ( set.items [ a ], find );

		int32_t matches = analysis::scan ( file, find, true, hits, 8 );

		if ( matches > 1 )
			crowded = true;

		if ( matches != 1 )
			continue;

		uint64_t offset = 0;
		int32_t offsets [ pointer_depth_max ] = { };
		bool good = true;

		for ( int32_t s = 0; s < set.items [ a ].slot_count && good; s++ ) {

			const anchor_slot& slot = set.items [ a ].slots [ s ];
			int64_t value = 0;

			if ( !read_slot ( file, hits [ 0 ], slot, value ) ) {

				good = false;

				continue;

			}

			if ( slot.type == slot_kind::RIP )
				offset = hits [ 0 ] + static_cast < uint64_t > ( slot.end ) + static_cast < uint64_t > ( value ) - file.base;
			else if ( slot.role >= 0 && slot.role < pointer_depth_max )
				offsets [ slot.role ] = static_cast < int32_t > ( value );

		}

		if ( !good )
			continue;

		out.resolved++;

		if ( !have ) {

			have = true;
			found_offset = offset;

			for ( int32_t d = 0; d < pointer_depth_max; d++ )
				found_offsets [ d ] = offsets [ d ];

			continue;

		}

		bool same = offset == found_offset;

		for ( int32_t d = 0; d < path.depth; d++ )
			same = same && offsets [ d ] == found_offsets [ d ];

		disagree = disagree || !same;

	}

	if ( !have ) {

		out.state = crowded ? anchor_state::AMBIGUOUS : anchor_state::BROKEN;
		out.why.set ( crowded ? L"the code pattern matches more than one place in this build" : L"the code that walks this path is not in this build" );

		return;

	}

	if ( disagree ) {

		out.state = anchor_state::AMBIGUOUS;
		out.why.set ( L"the anchors found different answers" );

		return;

	}

	out.offset = found_offset;

	for ( int32_t d = 0; d < path.depth; d++ )
		out.offsets [ d ] = found_offsets [ d ];

	bool unchanged = found_offset == path.offset;

	for ( int32_t d = 0; d < path.depth; d++ )
		unchanged = unchanged && found_offsets [ d ] == path.offsets [ d ];

	out.state = unchanged ? anchor_state::SAME : anchor_state::MOVED;
	out.why.set ( L"" );

}

void gauge::describe_result ( const pointer_path& before, const anchor_result& result, base::writer& out ) {

	if ( result.state == anchor_state::SAME ) {

		out.add ( L"unchanged" );

		return;

	}

	if ( result.state != anchor_state::MOVED ) {

		out.add ( result.state == anchor_state::AMBIGUOUS ? L"ambiguous: " : L"broken: " ).add ( result.why.get ( ) );

		return;

	}

	bool wrote = false;

	if ( result.offset != before.offset ) {

		out.add ( L"base 0x" ).hex ( before.offset ).add ( L" to 0x" ).hex ( result.offset );
		wrote = true;

	}

	for ( int32_t d = 0; d < before.depth; d++ ) {

		if ( result.offsets [ d ] == before.offsets [ d ] )
			continue;

		if ( wrote )
			out.add ( L", " );

		out.add ( L"offset " ).number ( d + 1 ).add ( L" 0x" ).hex ( static_cast < uint64_t > ( before.offsets [ d ] ) ).add ( L" to 0x" ).hex ( static_cast < uint64_t > ( result.offsets [ d ] ) );
		wrote = true;

	}

}

void gauge::format_anchors ( const anchor_set& set, base::writer& out ) {

	for ( int32_t a = 0; a < set.count; a++ ) {

		const anchor& item = set.items [ a ];

		if ( a )
			out.add ( L"/" );

		out.number ( item.length ).add ( L"," );

		for ( int32_t i = 0; i < item.length; i++ )
			out.hex ( item.bytes [ i ], 2 );

		out.add ( L"," );

		for ( int32_t i = 0; i < item.length; i++ )
			out.add ( item.fixed [ i ] ? L"1" : L"0" );

		for ( int32_t s = 0; s < item.slot_count; s++ ) {

			const anchor_slot& slot = item.slots [ s ];

			out.add ( L"," ).number ( static_cast < int32_t > ( slot.type ) ).add ( L":" ).number ( slot.at ).add ( L":" ).number ( slot.size ).add ( L":" ).number ( slot.end ).add ( L":" ).number ( slot.role + 1 );

		}

	}

}

bool gauge::parse_anchors ( const wchar_t* text, anchor_set& out ) {

	out = anchor_set ( );

	if ( !text )
		return false;

	auto digit = [ ] ( wchar_t c ) { return c >= L'0' && c <= L'9' ? c - L'0' : ( c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1 ) ); };
	auto number = [ & ] ( const wchar_t*& at, int32_t& value ) {

		bool negative = *at == L'-' || *at == 0x2212;
		int32_t result = 0;
		bool any = false;

		if ( negative )
			at++;

		while ( *at >= L'0' && *at <= L'9' ) {

			result = result * 10 + ( *at++ - L'0' );
			any = true;

		}

		value = negative ? -result : result;

		return any;

	};

	const wchar_t* at = text;

	while ( *at && out.count < anchor_per_path ) {

		anchor& item = out.items [ out.count ];
		int32_t length = 0;

		if ( !number ( at, length ) || length <= 0 || length > anchor_bytes_max || *at != L',' )
			return false;

		at++;
		item.length = length;

		for ( int32_t i = 0; i < length; i++ ) {

			int32_t high = digit ( at [ 0 ] );
			int32_t low = high >= 0 ? digit ( at [ 1 ] ) : -1;

			if ( low < 0 )
				return false;

			item.bytes [ i ] = static_cast < uint8_t > ( high * 16 + low );
			at += 2;

		}

		if ( *at++ != L',' )
			return false;

		for ( int32_t i = 0; i < length; i++ ) {

			if ( *at != L'0' && *at != L'1' )
				return false;

			item.fixed [ i ] = *at++ == L'1' ? 1 : 0;

		}

		while ( *at == L',' && item.slot_count < anchor_slot_max ) {

			at++;

			int32_t type = 0;
			int32_t position = 0;
			int32_t size = 0;
			int32_t end = 0;
			int32_t role = 0;

			if ( !number ( at, type ) || *at++ != L':' || !number ( at, position ) || *at++ != L':' || !number ( at, size ) || *at++ != L':' || !number ( at, end ) || *at++ != L':' || !number ( at, role ) )
				return false;

			anchor_slot& slot = item.slots [ item.slot_count++ ];

			slot.type = type == 0 ? slot_kind::RIP : slot_kind::DISPLACEMENT;
			slot.at = position;
			slot.size = size;
			slot.end = end;
			slot.role = role - 1;

		}

		out.count++;

		if ( *at == L'/' )
			at++;

	}

	return out.count > 0;

}