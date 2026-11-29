#include "loader/dwarf/lines/lines.h"
#include "loader/dwarf/forms/forms.h"
#include "loader/dwarf/constants/constants.h"
#include "base/strings/strings.h"

bool loader::dwarf::absolute_path ( const uint8_t* text, uint64_t length ) {

	if ( !text || !length )
		return false;

	if ( text [ 0 ] == '/' || text [ 0 ] == '\\' )
		return true;

	return length >= 2 && text [ 1 ] == ':' && ( ( text [ 0 ] >= 'A' && text [ 0 ] <= 'Z' ) || ( text [ 0 ] >= 'a' && text [ 0 ] <= 'z' ) );

}

int32_t loader::dwarf::intern_path ( context& state, const unit& owner, const path_piece& directory, const path_piece& name ) {

	if ( !state.out || !name.text )
		return -1;

	base::list < wchar_t >& path = state.scratch;

	path.clear ( );

	if ( !absolute_path ( name.text, name.length ) ) {

		if ( directory.length ) {

			if ( !absolute_path ( directory.text, directory.length ) && owner.comp_dir_length ) {

				append_utf8 ( path, owner.comp_dir, owner.comp_dir_length );
				path.push ( L'/' );

			}

			append_utf8 ( path, directory.text, directory.length );

		} else if ( owner.comp_dir_length )
			append_utf8 ( path, owner.comp_dir, owner.comp_dir_length );

		if ( !path.empty ( ) && path.back ( ) != L'/' && path.back ( ) != L'\\' )
			path.push ( L'/' );

	}

	append_utf8 ( path, name.text, name.length );

	bool backslash = false;

	for ( wchar_t c : path )
		backslash = backslash || c == L'\\';

	if ( backslash && !path.empty ( ) && path [ 0 ] != L'/' ) {

		for ( wchar_t& c : path ) {

			if ( c == L'/' )
				c = L'\\';

		}

	}

	path.push ( 0 );

	uint64_t key = hash_text ( path.data ( ), 0 );
	uint64_t slot = ~0ull;
	int32_t found = -1;

	for ( int32_t candidate = state.file_index.next ( key, slot ); candidate >= 0; candidate = state.file_index.next ( key, slot ) ) {

		if ( base::same_text ( state.out->files [ static_cast < size_t > ( candidate ) ].get ( ), path.data ( ) ) ) {

			found = candidate;

			break;

		}

	}

	if ( found < 0 ) {

		found = state.out->files.count ( );
		state.out->files.emplace ( ).set ( path.data ( ) );
		state.file_index.add ( key, found );

	}

	path.clear ( );

	return found;

}

int32_t loader::dwarf::unit_file ( const context& state, const unit& owner, uint64_t index ) {

	if ( index >= static_cast < uint64_t > ( owner.files_count ) )
		return -1;

	return state.unit_files [ static_cast < size_t > ( owner.files_first + static_cast < int32_t > ( index ) ) ];

}

bool loader::dwarf::read_line_header ( context& state, const unit& owner, cursor& c, line_header& out, base::list < path_piece >& directories, base::list < path_piece >& names, base::list < uint64_t >& name_dirs ) {

	out.offset = c.at;

	uint64_t length = c.u32 ( );

	if ( length == 0xFFFFFFFFull ) {

		length = c.u64 ( );
		out.offset_size = 8;

	} else if ( length >= 0xFFFFFFF0ull )
		return false;

	if ( c.failed )
		return false;

	out.end = length > c.size - c.at ? c.size : c.at + length;
	out.version = c.u16 ( );

	if ( out.version < 2 || out.version > 5 )
		return false;

	out.address_size = owner.shape.address_size;

	if ( out.version >= 5 ) {

		out.address_size = c.u8 ( );
		c.u8 ( );

	}

	uint64_t header_length = c.sized ( out.offset_size );

	if ( c.failed || header_length > out.end - c.at )
		return false;

	out.program = c.at + header_length;
	out.minimum_length = c.u8 ( );

	if ( out.version >= 4 )
		out.maximum_operations = c.u8 ( );

	out.default_stmt = c.u8 ( ) != 0;
	out.line_base = static_cast < int8_t > ( c.u8 ( ) );
	out.line_range = c.u8 ( );
	out.opcode_base = c.u8 ( );

	if ( c.failed || !out.line_range )
		return false;

	if ( !out.maximum_operations )
		out.maximum_operations = 1;

	for ( uint32_t i = 1; i < out.opcode_base; i++ )
		out.standard_lengths [ i ] = c.u8 ( );

	cursor bounded ( c.data, out.program, c.at, c.big );

	if ( out.version < 5 ) {

		directories.push ( path_piece ( ) );

		for ( uint32_t n = 0; n < ( 1u << 20 ) && !bounded.done ( ); n++ ) {

			path_piece piece;

			piece.text = bounded.cstring ( piece.length );

			if ( bounded.failed || !piece.length )
				break;

			directories.push ( piece );

		}

		names.push ( path_piece ( ) );
		name_dirs.push ( 0 );

		for ( uint32_t n = 0; n < ( 1u << 20 ) && !bounded.done ( ); n++ ) {

			path_piece piece;

			piece.text = bounded.cstring ( piece.length );

			if ( bounded.failed || !piece.length )
				break;

			uint64_t directory = bounded.uleb ( );

			bounded.uleb ( );
			bounded.uleb ( );
			names.push ( piece );
			name_dirs.push ( directory );

		}

		return true;

	}

	unit shaped = owner;

	shaped.shape.offset_size = out.offset_size;
	shaped.shape.address_size = out.address_size;

	for ( int32_t round = 0; round < 2; round++ ) {

		uint32_t format_count = bounded.u8 ( );
		uint64_t kinds [ 256 ];
		uint64_t forms [ 256 ];

		for ( uint32_t i = 0; i < format_count; i++ ) {

			kinds [ i ] = bounded.uleb ( );
			forms [ i ] = bounded.uleb ( );

		}

		uint64_t count = bounded.uleb ( );

		if ( bounded.failed || count > bounded.size - bounded.at + 1 )
			return false;

		for ( uint64_t n = 0; n < count; n++ ) {

			path_piece piece;
			uint64_t directory = 0;

			for ( uint32_t i = 0; i < format_count; i++ ) {

				form_value value;

				if ( !read_form ( bounded, shaped, static_cast < uint32_t > ( forms [ i ] ), 0, value ) )
					return false;

				if ( kinds [ i ] == lnct_path )
					text_of ( state, owner, value, piece.text, piece.length );
				else if ( kinds [ i ] == lnct_directory_index )
					unsigned_of ( value, directory );

			}

			if ( round == 0 )
				directories.push ( piece );
			else {

				names.push ( piece );
				name_dirs.push ( directory );

			}

		}

	}

	return true;

}

void loader::dwarf::run_line_program ( context& state, unit& owner, const line_header& header, cursor& c, const base::list < path_piece >& directories ) {

	result& out = *state.out;
	line_state now;
	size_t sequence = out.lines.size ( );
	bool collect = state.settings.lines;

	now.is_stmt = header.default_stmt;

	auto advance = [ & ] ( uint64_t steps ) {

		if ( header.maximum_operations <= 1 )
			now.address += header.minimum_length * steps;
		else {

			uint64_t total = now.operation + steps;

			now.address += header.minimum_length * ( total / header.maximum_operations );
			now.operation = static_cast < uint32_t > ( total % header.maximum_operations );

		}

	};

	auto emit = [ & ] ( bool last ) {

		if ( !collect )
			return;

		line_row& row = out.lines.emplace ( );

		row.address = now.address;
		row.file = unit_file ( state, owner, now.file );
		row.line = static_cast < uint32_t > ( now.line );
		row.column = static_cast < uint16_t > ( now.column > 0xFFFF ? 0xFFFF : now.column );
		row.is_stmt = now.is_stmt;
		row.end_sequence = last;

	};

	auto finish = [ & ] ( ) {

		if ( collect && out.lines.size ( ) > sequence && tombstone ( state, owner, out.lines [ sequence ].address ) )
			out.lines.resize ( sequence );

		sequence = out.lines.size ( );
		now = line_state ( );
		now.is_stmt = header.default_stmt;

	};

	while ( c.at < header.end && !c.failed ) {

		uint8_t op = c.u8 ( );

		if ( op >= header.opcode_base ) {

			uint32_t adjusted = op - header.opcode_base;

			advance ( adjusted / header.line_range );
			now.line += static_cast < uint64_t > ( static_cast < int64_t > ( header.line_base ) + adjusted % header.line_range );
			emit ( false );

			continue;

		}

		if ( op == 0 ) {

			uint64_t length = c.uleb ( );

			if ( c.failed || length > header.end - c.at )
				break;

			uint64_t stop = c.at + length;

			if ( !length )
				continue;

			uint8_t sub = c.u8 ( );

			if ( sub == lne_end_sequence ) {

				emit ( true );
				finish ( );

			} else if ( sub == lne_set_address ) {

				uint64_t size = length - 1;

				now.address = size >= 1 && size <= 8 ? c.sized ( static_cast < uint32_t > ( size ) ) : 0;
				now.operation = 0;

			} else if ( sub == lne_define_file && header.version < 5 ) {

				path_piece name;

				name.text = c.cstring ( name.length );

				uint64_t directory = c.uleb ( );

				if ( !c.failed && name.text && owner.files_first + owner.files_count == state.unit_files.count ( ) ) {

					path_piece folder;

					if ( directory < directories.size ( ) )
						folder = directories [ static_cast < size_t > ( directory ) ];

					state.unit_files.push ( intern_path ( state, owner, folder, name ) );
					owner.files_count++;

				}

			}

			c = cursor ( c.data, c.size, stop, c.big );

			continue;

		}

		switch ( op ) {

			case lns_copy:
				emit ( false );
				break;

			case lns_advance_pc:
				advance ( c.uleb ( ) );
				break;

			case lns_advance_line:
				now.line += static_cast < uint64_t > ( c.sleb ( ) );
				break;

			case lns_set_file:
				now.file = c.uleb ( );
				break;

			case lns_set_column:
				now.column = c.uleb ( );
				break;

			case lns_negate_stmt:
				now.is_stmt = !now.is_stmt;
				break;

			case lns_set_basic_block:
			case lns_set_prologue_end:
			case lns_set_epilogue_begin:
				break;

			case lns_const_add_pc:
				advance ( ( 255u - header.opcode_base ) / header.line_range );
				break;

			case lns_fixed_advance_pc:
				now.address += c.u16 ( );
				now.operation = 0;
				break;

			case lns_set_isa:
				c.uleb ( );
				break;

			default:
				for ( uint32_t i = 0; i < header.standard_lengths [ op ]; i++ )
					c.uleb ( );
				break;

		}

	}

	if ( collect && out.lines.size ( ) > sequence )
		out.lines.resize ( sequence );

}

void loader::dwarf::read_lines ( context& state, unit& owner ) {

	if ( !owner.has_lines || !state.out )
		return;

	int32_t known = state.line_index.find ( owner.stmt_list );

	if ( known >= 0 ) {

		const line_table_ref& table = state.line_tables [ static_cast < size_t > ( known ) ];

		owner.files_first = table.first;
		owner.files_count = table.count;

		return;

	}

	const section_data& source = state.section ( part::LINE );

	owner.files_first = state.unit_files.count ( );
	owner.files_count = 0;

	int32_t slot = state.line_tables.count ( );

	state.line_tables.emplace ( ).offset = owner.stmt_list;
	state.line_index.add ( owner.stmt_list, slot );

	if ( !source.data || owner.stmt_list >= source.size )
		return;

	cursor c ( source.data, source.size, owner.stmt_list, state.big );
	line_header header;
	base::list < path_piece > directories;
	base::list < path_piece > names;
	base::list < uint64_t > name_dirs;

	if ( !read_line_header ( state, owner, c, header, directories, names, name_dirs ) ) {

		problem ( state, L"Unreadable line table header", owner.stmt_list );
		state.line_tables [ static_cast < size_t > ( slot ) ].first = owner.files_first;

		return;

	}

	if ( !owner.comp_dir_length && header.version >= 5 && !directories.empty ( ) ) {

		owner.comp_dir = directories [ 0 ].text;
		owner.comp_dir_length = directories [ 0 ].length;

	}

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		const path_piece& name = names [ static_cast < size_t > ( i ) ];
		uint64_t directory = name_dirs [ static_cast < size_t > ( i ) ];
		path_piece folder;

		if ( directory < directories.size ( ) )
			folder = directories [ static_cast < size_t > ( directory ) ];

		state.unit_files.push ( name.text ? intern_path ( state, owner, folder, name ) : -1 );
		owner.files_count++;

	}

	cursor program ( source.data, header.end, header.program, state.big );

	run_line_program ( state, owner, header, program, directories );

	line_table_ref& table = state.line_tables [ static_cast < size_t > ( slot ) ];

	table.first = owner.files_first;
	table.count = owner.files_count;

}
