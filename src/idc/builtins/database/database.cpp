#include "idc/builtins/database/database.h"
#include "idc/builtins/plumb/plumb.h"
#include "idc/convert/convert.h"
#include "base/strings/strings.h"

bool idc::engine::builtin_database ( builtin_call& call ) {

	if ( !need_database ( call ) )
		return true;

	const value* args = call.args;
	uint64_t ea = call.count ? static_cast < uint64_t > ( call.number ( 0 ) ) : 0;
	value result;

	auto give_text_or_empty = [ & ] ( const value& item ) {

		if ( item.is_text ( ) )
			*call.result = item;
		else
			call.give_text ( L"", 0 );

	};

	auto give_long_or = [ & ] ( const value& item, int64_t fallback ) {

		call.give_long ( item.is_long ( ) ? item.number : fallback );

	};

	auto function_start = [ & ] ( uint64_t address, uint64_t& out ) {

		value found;

		if ( !plumb_at ( L"function_at", address, found ) || !found.is_long ( ) )
			return false;

		out = static_cast < uint64_t > ( found.number );

		return true;

	};

	auto function_flags = [ & ] ( uint64_t start ) {

		value words;
		int64_t flags = 0;

		if ( !plumb_at ( L"function_flags", start, words ) )
			return flags;

		for ( int32_t i = 0; i < list_count ( words ); i++ ) {

			value word = list_item ( words, i );

			if ( same_chars ( word, L"noreturn" ) )
				flags |= 0x1;
			else if ( same_chars ( word, L"thunk" ) )
				flags |= 0x80;

		}

		return flags;

	};

	switch ( call.id ) {

		case code::GET_BYTE:
		case code::GET_WORD:
		case code::GET_DWORD:
		case code::GET_QWORD: {

			const wchar_t* name = call.id == code::GET_BYTE ? L"byte" : ( call.id == code::GET_WORD ? L"word" : ( call.id == code::GET_DWORD ? L"dword" : L"qword" ) );
			int64_t fallback = call.id == code::GET_BYTE ? 0xFF : ( call.id == code::GET_WORD ? 0xFFFF : ( call.id == code::GET_DWORD ? 0xFFFFFFFFll : -1 ) );

			plumb_at ( name, ea, result );
			give_long_or ( result, fallback );

			return true;

		}

		case code::GET_BYTES: {

			int64_t size = call.number ( 1 );

			if ( size <= 0 || size > 16 * 1024 * 1024 ) {

				call.give_long ( 0 );

				return true;

			}

			if ( !plumb_at_n ( L"bytes", ea, size, result ) || list_count ( result ) < size ) {

				call.give_long ( 0 );

				return true;

			}

			base::list < wchar_t > made;

			for ( int32_t i = 0; i < list_count ( result ); i++ )
				made.push ( static_cast < wchar_t > ( to_long ( list_item ( result, i ) ) & 0xFF ) );

			call.give_text ( made.data ( ), made.count ( ) );

			return true;

		}

		case code::GET_ORIGINAL_BYTE:
			plumb_at ( L"original_byte", ea, result );
			give_long_or ( result, 0xFF );
			return true;

		case code::PATCH_BYTE:
		case code::PATCH_WORD:
		case code::PATCH_DWORD:
		case code::PATCH_QWORD: {

			const wchar_t* name = call.id == code::PATCH_BYTE ? L"patch_byte" : ( call.id == code::PATCH_WORD ? L"patch_word" : ( call.id == code::PATCH_DWORD ? L"patch_dword" : L"patch_qword" ) );
			int32_t size = call.id == code::PATCH_BYTE ? 1 : ( call.id == code::PATCH_WORD ? 2 : ( call.id == code::PATCH_DWORD ? 4 : 8 ) );
			const wchar_t* reader = call.id == code::PATCH_BYTE ? L"byte" : ( call.id == code::PATCH_WORD ? L"word" : ( call.id == code::PATCH_DWORD ? L"dword" : L"qword" ) );
			uint64_t wanted = static_cast < uint64_t > ( call.number ( 1 ) );

			if ( size < 8 )
				wanted &= ( 1ull << ( size * 8 ) ) - 1;

			value before;

			if ( !plumb_at ( reader, ea, before ) || !before.is_long ( ) ) {

				call.give_long ( 0 );

				return true;

			}

			if ( static_cast < uint64_t > ( before.number ) == wanted ) {

				call.give_long ( 0 );

				return true;

			}

			value patch_args [ 2 ] = { make_long ( static_cast < int64_t > ( ea ) ), make_long ( static_cast < int64_t > ( wanted ) ) };

			if ( !plumb_strict ( call, name, patch_args, 2, result ) )
				return true;

			have_functions = false;
			call.give_long ( to_long ( result ) != 0 );

			return true;

		}

		case code::IS_LOADED:
			call.give_long ( plumb_at ( L"byte", ea, result ) && result.is_long ( ) );
			return true;

		case code::GET_STRING: {

			if ( !plumb_at ( L"string", ea, result ) || !result.is_text ( ) || !result.length ( ) ) {

				call.give_long ( 0 );

				return true;

			}

			int64_t limit = call.has ( 1 ) ? call.number ( 1 ) : -1;

			if ( limit >= 0 && limit < result.length ( ) )
				call.give_text ( result.chars ( ), static_cast < int32_t > ( limit ) );
			else
				*call.result = result;

			return true;

		}

		case code::GET_FLAGS:
			call.give_long ( base::same_text ( call.name, L"get_flags" ) ? flags_of ( ea ) & ~0xFFll : flags_of ( ea ) );
			return true;

		case code::GET_NAME:
			plumb_at ( L"name", ea, result );
			give_text_or_empty ( result );
			return true;

		case code::SET_NAME:
		case code::MAKE_NAME: {

			value name = text_of ( args [ 1 ] );

			if ( !name.length ( ) ) {

				plumb_at ( L"del_name", ea, result );
				call.give_long ( 1 );

				return true;

			}

			value name_args [ 2 ] = { make_long ( static_cast < int64_t > ( ea ) ), name };

			call.give_long ( plumb ( L"set_name", name_args, 2, result ) && to_long ( result ) != 0 );

			return true;

		}

		case code::NAME_EA:
		case code::NAME_EA_FROM: {

			value name = text_of ( args [ call.id == code::NAME_EA ? 0 : 1 ] );
			value locate_args [ 1 ] = { name };

			plumb ( L"locate", locate_args, 1, result );
			give_long_or ( result, bad_address );

			return true;

		}

		case code::GET_CMT:
		case code::COMMENT_PLAIN:
		case code::COMMENT_REPEATABLE:
			plumb_at ( L"comment", ea, result );
			give_text_or_empty ( result );
			return true;

		case code::SET_CMT:
		case code::MAKE_COMM:
		case code::MAKE_RPT:
		case code::SET_FUNC_CMT: {

			bool note = call.id == code::SET_FUNC_CMT;
			value text = text_of ( args [ 1 ] );

			if ( !text.length ( ) ) {

				plumb_at ( note ? L"del_note" : L"del_comment", ea, result );
				call.give_long ( 1 );

				return true;

			}

			value comment_args [ 2 ] = { make_long ( static_cast < int64_t > ( ea ) ), text };
			bool done = plumb ( note ? L"set_note" : L"set_comment", comment_args, 2, result ) && to_long ( result ) != 0;

			call.give_long ( done && !note );

			return true;

		}

		case code::GET_FUNC_CMT:
			plumb_at ( L"note", ea, result );
			give_text_or_empty ( result );
			return true;

		case code::GET_FUNC_ATTR:
		case code::GET_FUNC_FLAGS: {

			uint64_t start = 0;

			if ( !function_start ( ea, start ) ) {

				call.give_long ( bad_address );

				return true;

			}

			int64_t attribute = call.id == code::GET_FUNC_FLAGS ? 16 : call.number ( 1 );

			if ( attribute == 0 )
				call.give_long ( static_cast < int64_t > ( start ) );
			else if ( attribute == 8 ) {

				plumb_at ( L"function_end", start, result );
				give_long_or ( result, bad_address );

			} else if ( attribute == 16 )
				call.give_long ( function_flags ( start ) );
			else if ( attribute == 64 )
				call.give_long ( 0xFFFFFFFFll );
			else
				call.give_long ( 0 );

			return true;

		}

		case code::NEXT_FUNC:
		case code::PREV_FUNC: {

			if ( !load_functions ( ) ) {

				call.give_long ( bad_address );

				return true;

			}

			int64_t found = bad_address;

			if ( call.id == code::NEXT_FUNC ) {

				int32_t low = 0;
				int32_t high = function_starts.count ( );

				while ( low < high ) {

					int32_t middle = ( low + high ) / 2;

					if ( function_starts [ static_cast < size_t > ( middle ) ] <= ea )
						low = middle + 1;
					else
						high = middle;

				}

				if ( low < function_starts.count ( ) )
					found = static_cast < int64_t > ( function_starts [ static_cast < size_t > ( low ) ] );

			} else {

				for ( int32_t i = function_starts.count ( ) - 1; i >= 0; i-- ) {

					if ( function_starts [ static_cast < size_t > ( i ) ] < ea ) {

						found = static_cast < int64_t > ( function_starts [ static_cast < size_t > ( i ) ] );

						break;

					}

				}

			}

			call.give_long ( found );

			return true;

		}

		case code::FUNC_NAME:
			plumb_at ( L"function_name", ea, result );
			give_text_or_empty ( result );
			return true;

		case code::FUNC_OFFSET: {

			uint64_t start = 0;

			if ( !function_start ( ea, start ) || !plumb_at ( L"function_name", ea, result ) || !result.is_text ( ) ) {

				call.give_text ( L"", 0 );

				return true;

			}

			base::list < wchar_t > made;

			append ( made, result.chars ( ), result.length ( ) );

			if ( ea != start ) {

				made.push ( L'+' );
				append_unsigned ( made, ea - start, 16, true );

			}

			call.give_text ( made.data ( ), made.count ( ) );

			return true;

		}

		case code::ADD_FUNC: {

			if ( plumb_at ( L"is_function", ea, result ) && to_long ( result ) ) {

				call.give_long ( 0 );

				return true;

			}

			if ( plumb_at ( L"add_function", ea, result ) && result.is_long ( ) ) {

				call.give_long ( result.number ? 1 : 0 );

				return true;

			}

			call.give_long ( 0 );

			return true;

		}

		case code::CREATE_BYTE:
		case code::CREATE_WORD:
		case code::CREATE_DWORD:
		case code::CREATE_QWORD:
		case code::CREATE_FLOAT:
		case code::CREATE_DOUBLE:
		case code::CREATE_STRLIT:
		case code::DEL_ITEMS: {

			static const wchar_t* const kinds [ 8 ] = { L"byte", L"word", L"dword", L"qword", L"float", L"double", L"ascii", L"" };
			int32_t pick = static_cast < int32_t > ( call.id ) - static_cast < int32_t > ( code::CREATE_BYTE );
			const wchar_t* kind = kinds [ pick ];
			value pair [ 2 ] = { make_long ( static_cast < int64_t > ( ea ) ), make_text ( kind ) };

			call.give_long ( plumb ( L"define_item", pair, 2, result ) && result.is_long ( ) && result.number ? 1 : 0 );

			return true;

		}

		case code::MAKE_ARRAY: {

			value held;
			int64_t count = call.number ( 1 );

			if ( !plumb_at ( L"item_at", ea, held ) || !held.is_text ( ) || count < 1 ) {

				call.give_long ( 0 );

				return true;

			}

			base::writer text;
			int32_t length = 0;

			while ( length < held.length ( ) && held.chars ( ) [ length ] != L' ' )
				text.add ( held.chars ( ) [ length++ ] );

			text.add ( L" " ).number ( count );

			value pair [ 2 ] = { make_long ( static_cast < int64_t > ( ea ) ), make_text ( text.text ( ) ) };

			call.give_long ( plumb ( L"define_item", pair, 2, result ) && result.is_long ( ) && result.number ? 1 : 0 );

			return true;

		}

		case code::FIND_FUNC_END: {

			if ( plumb_at ( L"is_function", ea, result ) && to_long ( result ) && plumb_at ( L"function_end", ea, result ) )
				give_long_or ( result, bad_address );
			else
				call.give_long ( bad_address );

			return true;

		}

		case code::DECOMPILE:
			plumb_at ( L"decompile", ea, result );
			give_text_or_empty ( result );
			return true;

		case code::FIRST_SEG:
		case code::NEXT_SEG:
		case code::SEG_START:
		case code::SEG_END:
		case code::SEG_NAME:
		case code::SEG_ATTR: {

			if ( !load_segments ( ) || segments.empty ( ) ) {

				if ( call.id == code::SEG_NAME )
					call.give_text ( L"", 0 );
				else
					call.give_long ( bad_address );

				return true;

			}

			if ( call.id == code::FIRST_SEG ) {

				call.give_long ( static_cast < int64_t > ( segments [ 0 ].start ) );

				return true;

			}

			if ( call.id == code::NEXT_SEG ) {

				int64_t found = bad_address;

				for ( const segment_row& row : segments ) {

					if ( row.start > ea ) {

						found = static_cast < int64_t > ( row.start );

						break;

					}

				}

				call.give_long ( found );

				return true;

			}

			int32_t index = segment_of ( ea );

			if ( index < 0 ) {

				if ( call.id == code::SEG_NAME )
					call.give_text ( L"", 0 );
				else
					call.give_long ( bad_address );

				return true;

			}

			const segment_row& row = segments [ static_cast < size_t > ( index ) ];

			if ( call.id == code::SEG_START )
				call.give_long ( static_cast < int64_t > ( row.start ) );
			else if ( call.id == code::SEG_END )
				call.give_long ( static_cast < int64_t > ( row.end ) );
			else if ( call.id == code::SEG_NAME )
				*call.result = row.name;
			else {

				int64_t attribute = call.number ( 1 );

				if ( attribute == 0 )
					call.give_long ( static_cast < int64_t > ( row.start ) );
				else if ( attribute == 8 )
					call.give_long ( static_cast < int64_t > ( row.end ) );
				else if ( attribute == 42 ) {

					int64_t rights = 0;
					const wchar_t* text = row.rights.chars ( );

					for ( int32_t i = 0; i < row.rights.length ( ); i++ ) {

						if ( text [ i ] == L'r' )
							rights |= 4;
						else if ( text [ i ] == L'w' )
							rights |= 2;
						else if ( text [ i ] == L'x' )
							rights |= 1;

					}

					call.give_long ( rights );

				} else if ( attribute == 43 ) {

					plumb ( L"is_64bit", nullptr, 0, result );
					call.give_long ( to_long ( result ) ? 2 : 1 );

				} else
					call.give_long ( 0 );

			}

			return true;

		}

		case code::INF_ATTR:
		case code::MIN_EA:
		case code::MAX_EA:
		case code::BEGIN_EA:
		case code::IMAGE_BASE: {

			int64_t attribute = call.id == code::INF_ATTR ? call.number ( 0 ) : ( call.id == code::MIN_EA ? 19 : ( call.id == code::MAX_EA ? 20 : ( call.id == code::BEGIN_EA ? 16 : -1 ) ) );

			if ( attribute == -1 ) {

				plumb ( L"image_base", nullptr, 0, result );
				give_long_or ( result, bad_address );

				return true;

			}

			if ( attribute == 19 || attribute == 21 || attribute == 20 || attribute == 22 ) {

				if ( !load_segments ( ) || segments.empty ( ) ) {

					call.give_long ( bad_address );

					return true;

				}

				uint64_t high = 0;

				for ( const segment_row& row : segments )
					high = row.end > high ? row.end : high;

				call.give_long ( static_cast < int64_t > ( attribute == 19 || attribute == 21 ? segments [ 0 ].start : high ) );

				return true;

			}

			if ( attribute == 15 || attribute == 16 ) {

				plumb ( L"entry", nullptr, 0, result );
				give_long_or ( result, bad_address );

				return true;

			}

			if ( attribute == 18 ) {

				value main_args [ 1 ] = { make_text ( L"main" ) };

				plumb ( L"locate", main_args, 1, result );
				give_long_or ( result, bad_address );

				return true;

			}

			if ( attribute == 1 ) {

				plumb ( L"machine", nullptr, 0, result );

				if ( same_chars ( result, L"x86-64" ) || same_chars ( result, L"x86" ) )
					call.give_text ( L"metapc" );
				else
					give_text_or_empty ( result );

				return true;

			}

			if ( attribute == 3 ) {

				plumb ( L"is_64bit", nullptr, 0, result );
				call.give_long ( to_long ( result ) ? 0x6 : 0x2 );

				return true;

			}

			call.give_long ( 0 );

			return true;

		}

		case code::AUTO_WAIT:
			plumb ( L"wait", nullptr, 0, result );
			have_functions = false;
			call.give_long ( 1 );
			return true;

		case code::BATCH:
			call.give_long ( 1 );
			return true;

		case code::INPUT_PATH:
		case code::INPUT_NAME:
		case code::IDB_PATH:
			plumb ( call.id == code::INPUT_PATH ? L"file_path" : ( call.id == code::INPUT_NAME ? L"file_name" : L"project_path" ), nullptr, 0, result );
			give_text_or_empty ( result );
			return true;

		default:
			return false;

	}

}
