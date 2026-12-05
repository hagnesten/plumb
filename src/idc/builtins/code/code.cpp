#include "idc/builtins/code/code.h"
#include "idc/builtins/plumb/plumb.h"
#include "idc/convert/convert.h"
#include "base/strings/strings.h"

bool idc::pattern_from_ida ( const value& given, base::list < wchar_t >& out ) {

	value text = text_of ( given );
	const wchar_t* chars = text.chars ( );
	int32_t length = text.length ( );

	auto put_byte = [ & ] ( uint32_t byte ) {

		const wchar_t* digits = L"0123456789ABCDEF";

		if ( !out.empty ( ) )
			out.push ( L' ' );

		out.push ( digits [ ( byte >> 4 ) & 15 ] );
		out.push ( digits [ byte & 15 ] );

	};

	for ( int32_t i = 0; i < length; ) {

		wchar_t c = chars [ i ];

		if ( c == L' ' || c == L'\t' || c == L',' ) {

			i++;

			continue;

		}

		if ( c == L'"' ) {

			i++;

			while ( i < length && chars [ i ] != L'"' )
				put_byte ( static_cast < uint32_t > ( chars [ i++ ] ) & 0xFF );

			i++;

			continue;

		}

		if ( c == L'?' ) {

			while ( i < length && chars [ i ] == L'?' )
				i++;

			if ( !out.empty ( ) )
				out.push ( L' ' );

			out.push ( L'?' );
			out.push ( L'?' );

			continue;

		}

		int32_t start = i;

		while ( i < length && base::hex_value ( chars [ i ] ) >= 0 )
			i++;

		if ( i == start )
			return false;

		int32_t digits = i - start;

		if ( digits <= 2 ) {

			uint32_t byte = 0;

			for ( int32_t k = start; k < i; k++ )
				byte = byte * 16 + static_cast < uint32_t > ( base::hex_value ( chars [ k ] ) );

			put_byte ( byte );

			continue;

		}

		int32_t k = start;

		if ( digits & 1 ) {

			put_byte ( static_cast < uint32_t > ( base::hex_value ( chars [ k ] ) ) );
			k++;

		}

		for ( ; k + 1 < i; k += 2 )
			put_byte ( static_cast < uint32_t > ( base::hex_value ( chars [ k ] ) * 16 + base::hex_value ( chars [ k + 1 ] ) ) );

	}

	return !out.empty ( );

}

bool idc::engine::builtin_code ( builtin_call& call ) {

	if ( !need_database ( call ) )
		return true;

	uint64_t ea = call.count ? static_cast < uint64_t > ( call.number ( 0 ) ) : 0;
	value result;

	auto give_text_or_empty = [ & ] ( const value& item ) {

		if ( item.is_text ( ) )
			*call.result = item;
		else
			call.give_text ( L"", 0 );

	};

	auto image_end = [ & ] ( ) {

		uint64_t high = 0;

		if ( load_segments ( ) ) {

			for ( const segment_row& row : segments )
				high = row.end > high ? row.end : high;

		}

		return high;

	};

	auto next_head = [ & ] ( uint64_t from, uint64_t limit ) {

		uint64_t head = 0;
		int64_t size = 0;
		uint64_t at = from + 1;

		if ( instruction_head ( from, head ) && instruction_size ( head, size ) && size > 0 )
			at = head + static_cast < uint64_t > ( size );

		uint64_t end = image_end ( );

		if ( limit > end )
			limit = end;

		for ( uint64_t scanned = 0; at < limit && scanned < 0x1000000; at++, scanned++ ) {

			int32_t index = segment_of ( at );

			if ( index < 0 ) {

				uint64_t jump = 0;

				for ( const segment_row& row : segments ) {

					if ( row.start > at && ( !jump || row.start < jump ) )
						jump = row.start;

				}

				if ( !jump )
					break;

				at = jump - 1;

				continue;

			}

			if ( is_instruction ( at ) )
				return static_cast < int64_t > ( at );

		}

		return bad_address;

	};

	auto prev_head = [ & ] ( uint64_t from, uint64_t limit ) {

		for ( uint64_t at = from, scanned = 0; at > limit && at > 0 && scanned < 0x1000000; scanned++ ) {

			at--;

			uint64_t head = 0;

			if ( instruction_head ( at, head ) )
				return head >= limit ? static_cast < int64_t > ( head ) : bad_address;

			if ( segment_of ( at ) < 0 ) {

				uint64_t jump = 0;

				for ( const segment_row& row : segments ) {

					if ( row.end <= at && row.end > jump )
						jump = row.end;

				}

				if ( !jump )
					break;

				at = jump;

			}

		}

		return bad_address;

	};

	auto walk_refs = [ & ] ( bool to, int32_t which, bool next ) {

		base::list < xref_row > found;
		uint64_t target = ea;

		collect_refs ( target, to, which, found );

		int32_t pick = 0;

		if ( next ) {

			uint64_t current_ref = static_cast < uint64_t > ( call.number ( 1 ) );

			pick = -1;

			for ( int32_t i = 0; i < found.count ( ) && pick < 0; i++ ) {

				if ( found [ static_cast < size_t > ( i ) ].address == current_ref )
					pick = i + 1;

			}

			if ( pick < 0 )
				pick = found.count ( );

		}

		if ( pick >= found.count ( ) ) {

			call.give_long ( bad_address );

			return true;

		}

		xref_kind = found [ static_cast < size_t > ( pick ) ].type;
		call.give_long ( static_cast < int64_t > ( found [ static_cast < size_t > ( pick ) ].address ) );

		return true;

	};

	switch ( call.id ) {

		case code::HERE:
			plumb ( L"here", nullptr, 0, result );
			call.give_long ( result.is_long ( ) ? result.number : bad_address );
			return true;

		case code::JUMP_TO:
			call.give_long ( plumb_at ( L"jump", ea, result ) && to_long ( result ) != 0 );
			return true;

		case code::NEXT_HEAD:
			call.give_long ( next_head ( ea, call.has ( 1 ) ? static_cast < uint64_t > ( call.number ( 1 ) ) : ~0ull ) );
			return true;

		case code::PREV_HEAD:
			call.give_long ( prev_head ( ea, call.has ( 1 ) ? static_cast < uint64_t > ( call.number ( 1 ) ) : 0 ) );
			return true;

		case code::NEXT_NOT_TAIL: {

			uint64_t head = 0;
			int64_t size = 0;

			if ( instruction_head ( ea, head ) && instruction_size ( head, size ) && size > 0 )
				call.give_long ( static_cast < int64_t > ( head + static_cast < uint64_t > ( size ) ) );
			else
				call.give_long ( static_cast < int64_t > ( ea + 1 ) );

			return true;

		}

		case code::PREV_NOT_TAIL: {

			uint64_t head = 0;

			if ( !ea )
				call.give_long ( bad_address );
			else if ( instruction_head ( ea - 1, head ) )
				call.give_long ( static_cast < int64_t > ( head ) );
			else
				call.give_long ( static_cast < int64_t > ( ea - 1 ) );

			return true;

		}

		case code::NEXT_ADDR:
			call.give_long ( ea == ~0ull ? bad_address : static_cast < int64_t > ( ea + 1 ) );
			return true;

		case code::PREV_ADDR:
			call.give_long ( ea == 0 ? bad_address : static_cast < int64_t > ( ea - 1 ) );
			return true;

		case code::ITEM_SIZE:
		case code::ITEM_HEAD:
		case code::ITEM_END: {

			uint64_t head = 0;
			int64_t size = 0;
			int64_t data_type = 0;
			bool inside = instruction_head ( ea, head ) && instruction_size ( head, size ) && size > 0;

			if ( !inside )
				inside = data_item ( ea, head, size, data_type ) && size > 0;

			if ( call.id == code::ITEM_SIZE )
				call.give_long ( inside ? static_cast < int64_t > ( head + static_cast < uint64_t > ( size ) - ea ) : 1 );
			else if ( call.id == code::ITEM_HEAD )
				call.give_long ( static_cast < int64_t > ( inside ? head : ea ) );
			else
				call.give_long ( static_cast < int64_t > ( inside ? head + static_cast < uint64_t > ( size ) : ea + 1 ) );

			return true;

		}

		case code::MNEMONIC:
			plumb_at ( L"mnemonic", ea, result );
			give_text_or_empty ( result );
			return true;

		case code::DISASM: {

			value comment;

			plumb_at ( L"instruction", ea, result );

			if ( result.is_text ( ) && plumb_at ( L"comment", ea, comment ) && comment.is_text ( ) && comment.length ( ) ) {

				base::list < wchar_t > made;

				append ( made, result.chars ( ), result.length ( ) );
				append ( made, L"; " );
				append ( made, comment.chars ( ), comment.length ( ) );
				call.give_text ( made.data ( ), made.count ( ) );

				return true;

			}

			give_text_or_empty ( result );

			return true;

		}

		case code::OPERAND_TEXT: {

			base::list < wchar_t > made;

			if ( operand_text ( ea, static_cast < int32_t > ( call.number ( 1 ) ), made ) )
				call.give_text ( made.data ( ), made.count ( ) );
			else
				call.give_text ( L"", 0 );

			return true;

		}

		case code::OPERAND_VALUE:
		case code::OPERAND_TYPE: {

			int64_t which = call.number ( 1 );
			value operands;

			if ( !plumb_at ( L"operands", ea, operands ) || !operands.is_long ( ) ) {

				call.give_long ( call.id == code::OPERAND_TYPE ? -1 : bad_address );

				return true;

			}

			if ( which < 0 || which >= operands.number ) {

				call.give_long ( call.id == code::OPERAND_TYPE ? 0 : bad_address );

				return true;

			}

			value kind_name;
			value reg;

			plumb_at_n ( L"operand_kind", ea, which, kind_name );
			plumb_at_n ( L"operand_register", ea, which, reg );

			if ( call.id == code::OPERAND_VALUE ) {

				if ( same_chars ( kind_name, L"register" ) ) {

					call.give_long ( register_number ( reg ) );

					return true;

				}

				plumb_at_n ( L"operand_value", ea, which, result );

				if ( !result.is_long ( ) && same_chars ( kind_name, L"other" ) )
					plumb_at ( L"target", ea, result );

				call.give_long ( result.is_long ( ) ? result.number : bad_address );

				return true;

			}

			int64_t type = 0;

			if ( same_chars ( kind_name, L"register" ) ) {

				const wchar_t* name = reg.chars ( );

				if ( reg.length ( ) > 3 && ( ( name [ 0 ] == L'x' || name [ 0 ] == L'y' || name [ 0 ] == L'z' ) && name [ 1 ] == L'm' && name [ 2 ] == L'm' ) )
					type = 13;
				else if ( reg.length ( ) >= 2 && name [ 0 ] == L's' && name [ 1 ] == L't' )
					type = 11;
				else if ( reg.length ( ) >= 3 && name [ 0 ] == L'm' && name [ 1 ] == L'm' )
					type = 12;
				else
					type = 1;

			} else if ( same_chars ( kind_name, L"immediate" ) )
				type = 5;
			else if ( same_chars ( kind_name, L"address" ) )
				type = 7;
			else if ( same_chars ( kind_name, L"other" ) && plumb_at ( L"target", ea, result ) && result.is_long ( ) )
				type = 7;
			else if ( same_chars ( kind_name, L"memory" ) ) {

				if ( !reg.is_text ( ) || same_chars ( reg, L"rip" ) || same_chars ( reg, L"eip" ) )
					type = 2;
				else {

					plumb_at_n ( L"operand_value", ea, which, result );
					type = to_long ( result ) ? 4 : 3;

				}

			}

			call.give_long ( type );

			return true;

		}

		case code::CREATE_INSN: {

			int64_t size = 0;

			call.give_long ( is_instruction ( ea ) && instruction_size ( ea, size ) ? size : 0 );

			return true;

		}

		case code::CREF_TO_FIRST: return walk_refs ( true, 0, false );
		case code::CREF_TO_NEXT: return walk_refs ( true, 0, true );
		case code::CREF_FROM_FIRST: return walk_refs ( false, 0, false );
		case code::CREF_FROM_NEXT: return walk_refs ( false, 0, true );
		case code::FCREF_TO_FIRST: return walk_refs ( true, 1, false );
		case code::FCREF_TO_NEXT: return walk_refs ( true, 1, true );
		case code::FCREF_FROM_FIRST: return walk_refs ( false, 1, false );
		case code::FCREF_FROM_NEXT: return walk_refs ( false, 1, true );
		case code::DREF_TO_FIRST: return walk_refs ( true, 2, false );
		case code::DREF_TO_NEXT: return walk_refs ( true, 2, true );
		case code::DREF_FROM_FIRST: return walk_refs ( false, 2, false );
		case code::DREF_FROM_NEXT: return walk_refs ( false, 2, true );

		case code::XREF_TYPE:
			call.give_long ( xref_kind );
			return true;

		case code::FIND_BINARY: {

			int64_t flags = call.number ( 1 );
			base::list < wchar_t > pattern;

			if ( !pattern_from_ida ( call.args [ 2 ], pattern ) ) {

				call.give_long ( bad_address );

				return true;

			}

			pattern.push ( 0 );

			bool down = ( flags & 1 ) != 0;
			bool skip = ( flags & 2 ) != 0;

			if ( down ) {

				value search_args [ 2 ] = { make_text ( pattern.data ( ) ), make_long ( static_cast < int64_t > ( skip ? ea + 1 : ea ) ) };

				plumb ( L"find_bytes", search_args, 2, result );
				call.give_long ( result.is_long ( ) ? result.number : bad_address );

				return true;

			}

			value search_args [ 1 ] = { make_text ( pattern.data ( ) ) };
			int64_t found = bad_address;

			plumb ( L"find_all_bytes", search_args, 1, result );

			for ( int32_t i = 0; i < list_count ( result ); i++ ) {

				uint64_t at = static_cast < uint64_t > ( to_long ( list_item ( result, i ) ) );

				if ( at < ea )
					found = static_cast < int64_t > ( at );

			}

			call.give_long ( found );

			return true;

		}

		case code::FIND_TEXT: {

			int64_t flags = call.number ( 1 );
			bool down = ( flags & 1 ) != 0;
			bool skip = ( flags & 2 ) != 0;
			value search_args [ 1 ] = { text_of ( call.args [ 4 ] ) };
			int64_t found = bad_address;

			plumb ( L"search", search_args, 1, result );

			for ( int32_t i = 0; i < list_count ( result ); i++ ) {

				uint64_t at = static_cast < uint64_t > ( to_long ( list_item ( list_item ( result, i ), 0 ) ) );

				if ( down ? ( skip ? at > ea : at >= ea ) && ( found == bad_address || at < static_cast < uint64_t > ( found ) ) : ( skip ? at < ea : at <= ea ) && ( found == bad_address || at > static_cast < uint64_t > ( found ) ) )
					found = static_cast < int64_t > ( at );

			}

			call.give_long ( found );

			return true;

		}

		case code::FIND_CODE: {

			int64_t flags = call.number ( 1 );

			call.give_long ( ( flags & 1 ) ? next_head ( ea, ~0ull ) : prev_head ( ea, 0 ) );

			return true;

		}

		case code::SET_TYPE: {

			value text = text_of ( call.args [ 1 ] );

			if ( !plumb_at ( L"is_function", ea, result ) || !to_long ( result ) ) {

				call.give_long ( 0 );

				return true;

			}

			if ( !text.length ( ) ) {

				plumb_at ( L"del_prototype", ea, result );
				call.give_long ( 1 );

				return true;

			}

			base::list < wchar_t > shaped;
			const wchar_t* chars = text.chars ( );
			int32_t length = text.length ( );

			while ( length && ( chars [ length - 1 ] == L';' || chars [ length - 1 ] == L' ' ) )
				length--;

			append ( shaped, chars, length );

			value type_args [ 2 ] = { make_long ( static_cast < int64_t > ( ea ) ), make_text ( shaped.data ( ), shaped.count ( ) ) };

			if ( plumb ( L"set_prototype", type_args, 2, result ) ) {

				call.give_long ( 1 );

				return true;

			}

			int32_t open = -1;

			for ( int32_t i = 0; i < shaped.count ( ) && open < 0; i++ ) {

				if ( shaped [ static_cast < size_t > ( i ) ] == L'(' )
					open = i;

			}

			value name;

			if ( open < 0 || !plumb_at ( L"function_name", ea, name ) || !name.is_text ( ) ) {

				call.give_long ( 0 );

				return true;

			}

			base::list < wchar_t > named;

			append ( named, shaped.data ( ), open );

			while ( !named.empty ( ) && named.back ( ) == L' ' )
				named.pop ( );

			named.push ( L' ' );
			append ( named, name.chars ( ), name.length ( ) );
			append ( named, shaped.data ( ) + open, shaped.count ( ) - open );
			type_args [ 1 ] = make_text ( named.data ( ), named.count ( ) );
			call.give_long ( plumb ( L"set_prototype", type_args, 2, result ) );

			return true;

		}

		case code::GET_TYPE:
			plumb_at ( L"prototype", ea, result );
			give_text_or_empty ( result );
			return true;

		default:
			return false;

	}

}
