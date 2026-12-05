#include "idc/builtins/plumb/plumb.h"
#include "idc/convert/convert.h"

bool idc::same_chars ( const value& item, const wchar_t* word ) {

	if ( !item.is_text ( ) )
		return false;

	const wchar_t* chars = item.chars ( );
	int32_t length = item.length ( );
	int32_t i = 0;

	for ( ; i < length && word [ i ]; i++ ) {

		if ( chars [ i ] != word [ i ] )
			return false;

	}

	return i == length && !word [ i ];

}

int32_t idc::list_count ( const value& item ) {

	return item.is_object ( ) ? item.object->attributes.count ( ) : 0;

}

idc::value idc::list_item ( const value& item, int32_t index ) {

	if ( !item.is_object ( ) || index < 0 || index >= item.object->attributes.count ( ) )
		return make_empty ( );

	return item.object->attributes [ static_cast < size_t > ( index ) ].item;

}

bool idc::engine::need_database ( builtin_call& call ) {

	if ( current && current->ready ( ) )
		return true;

	return fail ( *call.at, L"No file is open." );

}

bool idc::engine::plumb ( const wchar_t* name, const value* args, int32_t count, value& result ) {

	reason.clear ( );
	result = make_empty ( );

	if ( !current )
		return false;

	return current->invoke ( name, args, count, result, reason );

}

bool idc::engine::plumb_at ( const wchar_t* name, uint64_t address, value& result ) {

	value args [ 1 ] = { make_long ( static_cast < int64_t > ( address ) ) };

	return plumb ( name, args, 1, result );

}

bool idc::engine::plumb_at_n ( const wchar_t* name, uint64_t address, int64_t number, value& result ) {

	value args [ 2 ] = { make_long ( static_cast < int64_t > ( address ) ), make_long ( number ) };

	return plumb ( name, args, 2, result );

}

bool idc::engine::plumb_strict ( builtin_call& call, const wchar_t* name, const value* args, int32_t count, value& result ) {

	if ( plumb ( name, args, count, result ) )
		return true;

	if ( reason.size ( ) )
		return fail ( *call.at, reason.text ( ) );

	base::writer message;

	message.add ( L"'" ).add ( call.name ).add ( L"' failed." );

	return fail ( *call.at, message.text ( ) );

}

bool idc::engine::load_functions ( ) {

	if ( have_functions )
		return true;

	value list;

	if ( !plumb ( L"functions", nullptr, 0, list ) )
		return false;

	function_starts.clear ( );

	for ( int32_t i = 0; i < list_count ( list ); i++ ) {

		value item = list_item ( list, i );

		if ( item.is_long ( ) )
			function_starts.push ( static_cast < uint64_t > ( item.number ) );

	}

	have_functions = true;

	return true;

}

bool idc::engine::load_segments ( ) {

	if ( have_segments )
		return true;

	value list;

	if ( !plumb ( L"sections", nullptr, 0, list ) )
		return false;

	segments.clear ( );

	for ( int32_t i = 0; i < list_count ( list ); i++ ) {

		value row = list_item ( list, i );
		segment_row made;

		made.name = list_item ( row, 0 );
		made.start = static_cast < uint64_t > ( to_long ( list_item ( row, 1 ) ) );
		made.end = static_cast < uint64_t > ( to_long ( list_item ( row, 2 ) ) );
		made.rights = list_item ( row, 3 );

		if ( !made.name.is_text ( ) )
			made.name = make_text ( L"", 0 );

		if ( same_chars ( made.name, L"HEADER" ) || made.end <= made.start )
			continue;

		int32_t at = segments.count ( );

		while ( at > 0 && segments [ static_cast < size_t > ( at - 1 ) ].start > made.start )
			at--;

		segments.insert ( static_cast < size_t > ( at ), made );

	}

	have_segments = true;

	return true;

}

int32_t idc::engine::segment_of ( uint64_t address ) {

	if ( !load_segments ( ) )
		return -1;

	for ( int32_t i = 0; i < segments.count ( ); i++ ) {

		const segment_row& row = segments [ static_cast < size_t > ( i ) ];

		if ( address >= row.start && address < row.end )
			return i;

	}

	return -1;

}

bool idc::engine::instruction_head ( uint64_t address, uint64_t& out ) {

	value result;

	if ( !plumb_at ( L"head", address, result ) || !result.is_long ( ) )
		return false;

	out = static_cast < uint64_t > ( result.number );

	return true;

}

bool idc::engine::data_item ( uint64_t address, uint64_t& head, int64_t& size, int64_t& type ) {

	value result;

	if ( !plumb_at ( L"item_span", address, result ) || list_count ( result ) < 3 )
		return false;

	value start = list_item ( result, 0 );
	value length = list_item ( result, 1 );
	value kind = list_item ( result, 2 );

	if ( !start.is_long ( ) || !length.is_long ( ) )
		return false;

	head = static_cast < uint64_t > ( start.number );
	size = length.number;
	type = 0;

	static const wchar_t* const words [ 7 ] = { L"word", L"dword", L"qword", L"float", L"double", L"ascii", L"utf16" };
	static const int64_t types [ 7 ] = { 0x10000000, 0x20000000, 0x30000000, 0x80000000ll, 0x90000000ll, 0x50000000, 0x50000000 };

	for ( int32_t i = 0; i < 7; i++ ) {

		int32_t k = 0;

		while ( words [ i ] [ k ] && k < kind.length ( ) && kind.chars ( ) [ k ] == words [ i ] [ k ] )
			k++;

		if ( !words [ i ] [ k ] && ( k == kind.length ( ) || kind.chars ( ) [ k ] == L' ' ) )
			type = types [ i ];

	}

	return true;

}

bool idc::engine::instruction_size ( uint64_t address, int64_t& out ) {

	value result;

	if ( !plumb_at ( L"size", address, result ) || !result.is_long ( ) )
		return false;

	out = result.number;

	return true;

}

bool idc::engine::is_instruction ( uint64_t address ) {

	value result;

	return plumb_at ( L"is_code", address, result ) && result.is_long ( ) && result.number != 0;

}

bool idc::engine::falls_through ( uint64_t address ) {

	value result;

	return plumb_at ( L"falls_through", address, result ) && result.is_long ( ) && result.number != 0;

}

bool idc::engine::collect_refs ( uint64_t address, bool to, int32_t which, base::list < xref_row >& out ) {

	out.clear ( );

	auto add = [ & ] ( uint64_t at, int64_t type ) {

		for ( const xref_row& known : out ) {

			if ( known.address == at )
				return;

		}

		xref_row& made = out.emplace ( );

		made.address = at;
		made.type = type;

	};

	if ( which == 0 && is_instruction ( address ) ) {

		if ( to ) {

			uint64_t previous = 0;
			int64_t size = 0;

			if ( address && instruction_head ( address - 1, previous ) && instruction_size ( previous, size ) && previous + static_cast < uint64_t > ( size ) == address && falls_through ( previous ) )
				add ( previous, 21 );

		} else {

			int64_t size = 0;

			if ( falls_through ( address ) && instruction_size ( address, size ) && is_instruction ( address + static_cast < uint64_t > ( size ) ) )
				add ( address + static_cast < uint64_t > ( size ), 21 );

		}

	}

	value list;

	if ( !plumb_at ( to ? L"refs_to_info" : L"refs_from_info", address, list ) )
		return !out.empty ( );

	base::list < xref_row > found;

	for ( int32_t i = 0; i < list_count ( list ); i++ ) {

		value row = list_item ( list, i );
		value kind_name = list_item ( row, 1 );
		uint64_t at = static_cast < uint64_t > ( to_long ( list_item ( row, 0 ) ) );
		bool code_ref = same_chars ( kind_name, L"call" ) || same_chars ( kind_name, L"jump" ) || same_chars ( kind_name, L"branch" );

		if ( ( which == 2 ) == code_ref )
			continue;

		int64_t type = same_chars ( kind_name, L"call" ) ? 17 : ( code_ref ? 19 : ( same_chars ( kind_name, L"read" ) ? 3 : ( same_chars ( kind_name, L"write" ) ? 2 : 1 ) ) );
		xref_row& made = found.emplace ( );

		made.address = at;
		made.type = type;

	}

	if ( to ) {

		for ( int32_t i = 1; i < found.count ( ); i++ ) {

			xref_row held = found [ static_cast < size_t > ( i ) ];
			int32_t k = i;

			while ( k > 0 && found [ static_cast < size_t > ( k - 1 ) ].address > held.address ) {

				found [ static_cast < size_t > ( k ) ] = found [ static_cast < size_t > ( k - 1 ) ];
				k--;

			}

			found [ static_cast < size_t > ( k ) ] = held;

		}

		base::list < xref_row > merged;

		for ( const xref_row& row : found )
			merged.push ( row );

		for ( const xref_row& row : out ) {

			int32_t k = 0;

			while ( k < merged.count ( ) && merged [ static_cast < size_t > ( k ) ].address < row.address )
				k++;

			merged.insert ( static_cast < size_t > ( k ), row );

		}

		out.clear ( );

		for ( const xref_row& row : merged )
			add ( row.address, row.type );

		return true;

	}

	for ( const xref_row& row : found )
		add ( row.address, row.type );

	return true;

}

int64_t idc::engine::flags_of ( uint64_t address ) {

	value read;

	if ( !plumb_at ( L"byte", address, read ) || !read.is_long ( ) )
		return 0;

	int64_t flags = 0x100 | ( read.number & 0xFF );
	uint64_t head = 0;

	if ( instruction_head ( address, head ) ) {

		if ( head != address )
			return flags | 0x200;

		flags |= 0x600;

		value test;

		if ( plumb_at ( L"is_function", address, test ) && test.is_long ( ) && test.number )
			flags |= 0x10000000;

		uint64_t previous = 0;
		int64_t size = 0;

		if ( address && instruction_head ( address - 1, previous ) && instruction_size ( previous, size ) && previous + static_cast < uint64_t > ( size ) == address && falls_through ( previous ) )
			flags |= 0x10000;

	} else {

		uint64_t data_head = 0;
		int64_t data_size = 0;
		int64_t data_type = 0;

		if ( data_item ( address, data_head, data_size, data_type ) ) {

			if ( data_head != address )
				return flags | 0x200;

			flags |= 0x400 | data_type;

		}

	}

	value text;

	if ( plumb_at ( L"comment", address, text ) && text.is_text ( ) && text.length ( ) )
		flags |= 0x800;

	value refs;

	if ( plumb_at ( L"refs_to", address, refs ) && list_count ( refs ) )
		flags |= 0x1000;

	value name;

	if ( plumb_at ( L"name", address, name ) && name.is_text ( ) && name.length ( ) ) {

		const wchar_t* dummies [ ] = { L"fn_", L"sub_", L"loc_", L"locret_", L"byte_", L"word_", L"dword_", L"qword_", L"xmmword_", L"off_", L"unk_", L"stru_", L"asc_", L"flt_", L"dbl_", L"j_" };
		bool dummy = false;

		for ( const wchar_t* prefix : dummies ) {

			int32_t k = 0;

			while ( prefix [ k ] && k < name.length ( ) && name.chars ( ) [ k ] == prefix [ k ] )
				k++;

			dummy = dummy || !prefix [ k ];

		}

		flags |= dummy ? 0x8000 : 0x4000;

	}

	return flags;

}

bool idc::engine::operand_text ( uint64_t address, int32_t which, base::list < wchar_t >& out ) {

	value text;
	value mnemonic;

	out.clear ( );

	if ( !plumb_at ( L"instruction", address, text ) || !text.is_text ( ) || !plumb_at ( L"mnemonic", address, mnemonic ) || !mnemonic.is_text ( ) )
		return false;

	const wchar_t* chars = text.chars ( );
	int32_t length = text.length ( );
	int32_t size = mnemonic.length ( );
	int32_t at = -1;

	for ( int32_t i = 0; i + size <= length && at < 0; i++ ) {

		int32_t k = 0;

		while ( k < size && chars [ i + k ] == mnemonic.chars ( ) [ k ] )
			k++;

		if ( k == size && ( i + size == length || chars [ i + size ] == L' ' ) )
			at = i + size;

	}

	if ( at < 0 )
		return false;

	int32_t level = 0;
	int32_t index = 0;
	int32_t start = at;

	for ( int32_t i = at; i <= length; i++ ) {

		wchar_t c = i < length ? chars [ i ] : L',';

		if ( c == L'[' || c == L'(' )
			level++;
		else if ( c == L']' || c == L')' )
			level--;

		if ( c != L',' || level > 0 )
			continue;

		if ( index == which ) {

			int32_t from = start;
			int32_t to = i;

			while ( from < to && chars [ from ] == L' ' )
				from++;

			while ( to > from && chars [ to - 1 ] == L' ' )
				to--;

			append ( out, chars + from, to - from );

			return true;

		}

		index++;
		start = i + 1;

	}

	return false;

}

int64_t idc::engine::register_number ( const value& name ) const {

	const wchar_t* families [ 16 ] [ 4 ] = {

		{ L"rax", L"eax", L"ax", L"al" },
		{ L"rcx", L"ecx", L"cx", L"cl" },
		{ L"rdx", L"edx", L"dx", L"dl" },
		{ L"rbx", L"ebx", L"bx", L"bl" },
		{ L"rsp", L"esp", L"sp", L"spl" },
		{ L"rbp", L"ebp", L"bp", L"bpl" },
		{ L"rsi", L"esi", L"si", L"sil" },
		{ L"rdi", L"edi", L"di", L"dil" },
		{ L"r8", L"r8d", L"r8w", L"r8b" },
		{ L"r9", L"r9d", L"r9w", L"r9b" },
		{ L"r10", L"r10d", L"r10w", L"r10b" },
		{ L"r11", L"r11d", L"r11w", L"r11b" },
		{ L"r12", L"r12d", L"r12w", L"r12b" },
		{ L"r13", L"r13d", L"r13w", L"r13b" },
		{ L"r14", L"r14d", L"r14w", L"r14b" },
		{ L"r15", L"r15d", L"r15w", L"r15b" },

	};

	for ( int32_t family = 0; family < 16; family++ ) {

		for ( int32_t width = 0; width < 4; width++ ) {

			if ( !same_chars ( name, families [ family ] [ width ] ) )
				continue;

			if ( width == 3 && family < 4 )
				return 16 + family;

			if ( width == 3 && family < 8 )
				return 20 + family;

			return family;

		}

	}

	const wchar_t* high [ 4 ] = { L"ah", L"ch", L"dh", L"bh" };

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( same_chars ( name, high [ i ] ) )
			return 20 + i;

	}

	if ( name.is_text ( ) && name.length ( ) >= 4 && ( same_chars ( name, L"xmm" ) || ( name.chars ( ) [ 0 ] == L'x' && name.chars ( ) [ 1 ] == L'm' && name.chars ( ) [ 2 ] == L'm' ) ) )
		return 64 + parse_long ( name.chars ( ) + 3, name.length ( ) - 3, 10 );

	return -1;

}
