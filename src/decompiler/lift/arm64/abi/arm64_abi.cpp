#include "decompiler/lift/arm64/abi/arm64_abi.h"
#include "decompiler/lift/arm64/effects/arm64_effects.h"
#include "analysis/graph/graph.h"
#include "base/writer/writer.h"

int32_t decompiler::arm64_returned_width ( const analysis::database& db, uint64_t function, int32_t slot ) {

	int32_t callee = db.function_starting ( function );

	if ( callee < 0 || ( db.functions [ static_cast < size_t > ( callee ) ].flags & analysis::THUNK ) || slot < 0 || slot >= 64 )
		return 0;

	analysis::function_graph graph;

	if ( !analysis::build_graph ( db, function, graph ) )
		return 0;

	int32_t count = graph.blocks.count ( );
	uint64_t bit = 1ull << slot;
	base::list < uint8_t > seen;
	base::list < a64_path > work;
	int32_t width = 0;

	seen.fill ( static_cast < size_t > ( count ), 0 );

	auto cyclic = [ & ] ( int32_t from ) {

		base::list < uint8_t > reached;
		base::list < int32_t > pending;

		reached.fill ( static_cast < size_t > ( count ), 0 );
		pending.push ( from );

		for ( int32_t q = 0; q < pending.count ( ); q++ ) {

			const analysis::block& item = graph.blocks [ static_cast < size_t > ( pending [ static_cast < size_t > ( q ) ] ) ];

			for ( int32_t e = 0; e < item.out_count; e++ ) {

				int32_t to = graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to;

				if ( to == from )
					return true;

				if ( to >= 0 && to < count && !reached [ static_cast < size_t > ( to ) ] ) {

					reached [ static_cast < size_t > ( to ) ] = 1;
					pending.push ( to );

				}

			}

		}

		return false;

	};

	for ( int32_t i = 0; i < count; i++ ) {

		const analysis::block& item = graph.blocks [ static_cast < size_t > ( i ) ];
		arm64::instruction last;

		if ( item.returns && db.decode_arm ( item.last, last ) && a64_kind ( last ) == a64::RET ) {

			a64_path path;

			path.block = i;
			seen [ static_cast < size_t > ( i ) ] = 1;
			work.push ( path );

		}

	}

	if ( work.empty ( ) )
		return 0;

	for ( int32_t q = 0; q < work.count ( ); q++ ) {

		a64_path path = work [ static_cast < size_t > ( q ) ];
		const analysis::block& item = graph.blocks [ static_cast < size_t > ( path.block ) ];
		bool decided = false;

		for ( uint64_t address = item.last; address >= item.start && address < item.end; address -= 4 ) {

			arm64::instruction ins;

			if ( !db.decode_arm ( address, ins ) )
				return 0;

			a64 kind = a64_kind ( ins );
			uint64_t use = 0;
			uint64_t def = 0;

			if ( kind == a64::BL || kind == a64::BLR || kind == a64::SVC )
				return 0;

			if ( kind != a64::RET ) {

				a64_effects ( ins, kind, use, def );

				if ( def & bit ) {

					const arm64::operand& target = ins.operands [ 0 ];

					if ( ( path.later & bit ) || !ins.count || ( target.type != arm64::kind::REG && target.type != arm64::kind::VECTOR && target.type != arm64::kind::LIST ) || cyclic ( path.block ) )
						return 0;

					bool quad = target.form == arm64::layout::B16 || target.form == arm64::layout::H8 || target.form == arm64::layout::S4 || target.form == arm64::layout::D2;
					bool lanes = target.type == arm64::kind::VECTOR || target.type == arm64::kind::LIST;
					int32_t found = slot < 32 ? 8 : ( lanes ? ( quad ? 16 : 8 ) | 0x100 : a64_width ( target.size ) );

					if ( target.type == arm64::kind::REG && target.size == arm64::bank::Q )
						found = 16 | 0x100;

					if ( width && found != width )
						return 0;

					width = found;
					decided = true;

					break;

				}

				path.later |= use;

			}

			if ( address == item.start )
				break;

		}

		if ( decided )
			continue;

		if ( item.start == function )
			return 0;

		for ( const analysis::edge& link : graph.edges ) {

			if ( link.to != path.block || link.from < 0 || link.from >= count || seen [ static_cast < size_t > ( link.from ) ] )
				continue;

			a64_path next;

			next.block = link.from;
			next.later = path.later;
			seen [ static_cast < size_t > ( link.from ) ] = 1;
			work.push ( next );

		}

	}

	return width;

}

int32_t decompiler::arm64_result_registers ( const analysis::database& db, uint64_t function, bool floating, int32_t& width ) {

	width = 0;

	if ( !floating ) {

		if ( !arm64_returned_width ( db, function, 0 ) || !arm64_returned_width ( db, function, 1 ) )
			return 1;

		width = 8;

		return 2;

	}

	int32_t first = arm64_returned_width ( db, function, 32 );

	if ( !first )
		first = arm64_returned_width ( db, function, 33 );

	if ( !first )
		return 1;

	int32_t found = 1;

	for ( int32_t slot = 33; slot < 36; slot++ ) {

		if ( arm64_returned_width ( db, function, slot ) != first )
			break;

		found++;

	}

	width = first;

	return found;

}

int32_t decompiler::arm64_format_kinds ( const loader::binary& file, uint64_t address, uint8_t* kinds, int32_t room ) {

	uint64_t offset = 0;

	if ( !address || !file.data || !file.offset_of ( address, offset ) || offset >= file.size )
		return -1;

	int32_t count = 0;
	uint64_t at = offset;
	uint64_t end = offset + 4096 < file.size ? offset + 4096 : file.size;

	while ( at < end && file.data [ at ] ) {

		if ( file.data [ at++ ] != '%' )
			continue;

		if ( at < end && file.data [ at ] == '%' ) {

			at++;

			continue;

		}

		while ( at < end && ( file.data [ at ] == '-' || file.data [ at ] == '+' || file.data [ at ] == ' ' || file.data [ at ] == '#' || file.data [ at ] == '0' || file.data [ at ] == '\'' ) )
			at++;

		for ( int32_t part = 0; part < 2; part++ ) {

			if ( at < end && file.data [ at ] == '*' ) {

				if ( count < room )
					kinds [ count ] = 0;

				count++;
				at++;

			}

			while ( at < end && file.data [ at ] >= '0' && file.data [ at ] <= '9' )
				at++;

			if ( part == 0 && at < end && file.data [ at ] == '.' )
				at++;
			else
				break;

		}

		while ( at < end && ( file.data [ at ] == 'h' || file.data [ at ] == 'l' || file.data [ at ] == 'L' || file.data [ at ] == 'q' || file.data [ at ] == 'j' || file.data [ at ] == 'z' || file.data [ at ] == 't' ) )
			at++;

		if ( at >= end || !file.data [ at ] )
			break;

		uint8_t c = file.data [ at++ ];
		bool real = c == 'f' || c == 'F' || c == 'e' || c == 'E' || c == 'g' || c == 'G' || c == 'a' || c == 'A';
		bool integer = c == 'd' || c == 'i' || c == 'u' || c == 'x' || c == 'X' || c == 'o' || c == 'c' || c == 's' || c == 'p' || c == 'n' || c == 'C' || c == 'S';

		if ( !real && !integer )
			return -1;

		if ( count < room )
			kinds [ count ] = real ? 1 : 0;

		count++;

	}

	return count <= room ? count : -1;

}

void decompiler::a64_hfa_name ( int32_t width, int32_t count, wchar_t* out, int32_t room ) {

	base::writer text;
	int32_t n = 0;

	text.add ( L"struct hfa_" ).add ( width == 4 ? L"float" : ( width == 2 ? L"half" : L"double" ) ).number ( count );

	for ( const wchar_t* part = text.text ( ); *part && n < room - 1; part++ )
		out [ n++ ] = *part;

	out [ n ] = 0;

}
