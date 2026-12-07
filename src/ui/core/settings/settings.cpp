#include "ui/core/settings/settings.h"
#include "ui/core/app/app.h"
#include "ui/style/icons/icons.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"
#include "platform/files/files.h"
#include "platform/desktop/desktop.h"

void ui::app::remember_recent ( const wchar_t* path ) {

	for ( int32_t i = 0; i < recent.count ( ); i++ ) {

		if ( base::same_text ( recent [ static_cast < size_t > ( i ) ].get ( ), path ) ) {

			recent.remove_at ( static_cast < size_t > ( i ) );

			break;

		}

	}

	base::list < base::text > next;

	next.push ( base::text ( path ) );

	for ( const base::text& item : recent ) {

		if ( next.count ( ) < 8 )
			next.push ( item );

	}

	recent = base::move ( next );

	if ( persist )
		save_settings ( );

}

void ui::app::forget_recent ( int32_t index ) {

	if ( index < 0 || index >= recent.count ( ) )
		return;

	recent.remove_at ( static_cast < size_t > ( index ) );

	if ( persist )
		save_settings ( );

}

void ui::project_path ( const loader::binary& file, wchar_t* out, int32_t room ) {

	uint64_t hash = 0xCBF29CE484222325ull;

	for ( const wchar_t* at = file.path.get ( ); *at; at++ ) {

		wchar_t c = *at >= L'A' && *at <= L'Z' ? static_cast < wchar_t > ( *at + 32 ) : *at;

		hash ^= static_cast < uint64_t > ( c );
		hash *= 0x100000001B3ull;

	}

	hash ^= file.size;
	hash *= 0x100000001B3ull;

	base::writer target;

	target.add ( files::folder ( ) ).add ( L"\\project_" ).hex ( hash, 16 ).add ( L".txt" );

	for ( int32_t i = 0; i <= target.size ( ) && i < room; i++ )
		out [ i ] = target.text ( ) [ i ];

}

void ui::app::project_beside ( base::writer& out ) const {

	const wchar_t* path = file.path.get ( );
	int32_t length = 0;
	int32_t dot = -1;

	for ( ; path [ length ]; length++ ) {

		if ( path [ length ] == L'.' )
			dot = length;
		else if ( path [ length ] == L'\\' || path [ length ] == L'/' )
			dot = -1;

	}

	out.clear ( );

	for ( int32_t i = 0; i < ( dot >= 0 ? dot : length ); i++ )
		out.add ( path [ i ] );

	out.add ( L".plumb" );

}

bool ui::app::project_ours ( const wchar_t* path ) const {

	base::list < char > data;

	if ( !files::read ( path, data ) )
		return true;

	data.push ( 0 );

	if ( data.count ( ) < 6 || data [ 0 ] != 'f' || data [ 1 ] != 'i' || data [ 2 ] != 'l' || data [ 3 ] != 'e' || data [ 4 ] != ' ' )
		return true;

	int32_t end = 5;

	while ( data [ static_cast < size_t > ( end ) ] && data [ static_cast < size_t > ( end ) ] != '\n' && data [ static_cast < size_t > ( end ) ] != '\r' )
		end++;

	wchar_t owner [ 600 ];
	int32_t made = base::wide_from_utf8 ( data.data ( ) + 5, end - 5, owner, 599 );

	owner [ made > 0 ? made : 0 ] = 0;

	return platform::compare_ordinal ( owner, -1, file.path.get ( ), -1, true ) == 0;

}

uint64_t ui::hex_word ( const wchar_t* text ) {

	uint64_t value = 0;

	for ( const wchar_t* c = text; c && *c; c++ ) {

		int32_t digit = *c >= L'0' && *c <= L'9' ? *c - L'0' : ( *c >= L'a' && *c <= L'f' ? *c - L'a' + 10 : ( *c >= L'A' && *c <= L'F' ? *c - L'A' + 10 : -1 ) );

		if ( digit < 0 )
			break;

		value = ( value << 4 ) | static_cast < uint64_t > ( digit );

	}

	return value;

}

void ui::ida_append_line ( base::list < user_name >& list, uint64_t address, const wchar_t* text ) {

	for ( user_name& item : list ) {

		if ( item.address != address )
			continue;

		base::writer joined;

		joined.add ( item.text.get ( ) ).add ( L"\n" ).add ( text );
		item.text.set ( joined.text ( ) );

		return;

	}

	user_name& made = list.emplace ( );

	made.address = address;
	made.text.set ( text [ 0 ] ? text : L" " );

}

void ui::app::serialize_project ( base::list < char >& out ) const {

	char utf8 [ 1200 ];

	auto push_line = [ & ] ( const base::writer& line ) {

		int32_t length = base::utf8_from_wide ( line.text ( ), line.size ( ), utf8, 1199 );

		for ( int32_t i = 0; i < length; i++ )
			out.push ( utf8 [ i ] == '\n' ? ' ' : utf8 [ i ] );

		out.push ( '\n' );

	};

	auto write_list = [ & ] ( const wchar_t* key, const base::list < user_name >& list ) {

		for ( const user_name& item : list ) {

			base::writer line;

			line.add ( key ).add ( L" " ).hex ( item.address ).add ( L" " ).add ( item.text.get ( ) );
			push_line ( line );

		}

	};

	write_list ( L"name", renamed );
	write_list ( L"comment", comments );
	write_list ( L"bookmark", bookmarks );
	write_list ( L"note", notes );
	write_list ( L"condition", conditions );
	write_list ( L"number", number_forms );
	write_list ( L"cnumber", code_numbers );
	write_list ( L"proto", prototypes );
	write_list ( L"item", data_items );

	auto write_lines = [ & ] ( const wchar_t* key, const base::list < user_name >& list ) {

		for ( const user_name& item : list ) {

			const wchar_t* at = item.text.get ( );

			do {

				base::writer line;

				line.add ( key ).add ( L" " ).hex ( item.address ).add ( L" " );

				while ( *at && *at != L'\n' )
					line.add ( *at++ );

				push_line ( line );

			} while ( *at++ );

		}

	};

	write_lines ( L"above", above );
	write_lines ( L"below", below );

	for ( int32_t i = 0; i < enums.count ( ); i++ ) {

		const user_enum& item = enums [ static_cast < size_t > ( i ) ];
		base::writer line;

		line.add ( L"enum " ).hex ( static_cast < uint64_t > ( i ) ).add ( L" " ).hex ( static_cast < uint64_t > ( item.width ) ).add ( L" " ).add ( item.bitfield ? L"1" : L"0" ).add ( L" " ).add ( item.name.get ( ) );
		push_line ( line );

		for ( const user_constant& member : item.members ) {

			base::writer entry;

			entry.add ( L"enumval " ).hex ( static_cast < uint64_t > ( i ) ).add ( L" " ).hex ( member.value ).add ( L" " ).hex ( member.mask ).add ( L" " ).add ( member.name.get ( ) );
			push_line ( entry );

		}

	}

	for ( const user_type& item : local_types ) {

		base::writer line;

		line.add ( L"ltype " ).hex ( static_cast < uint64_t > ( item.ordinal ) ).add ( L" " ).add ( item.name.get ( ) ).add ( L" " ).add ( item.text.get ( ) );
		push_line ( line );

	}

	for ( uint64_t item : breakpoints ) {

		base::writer line;

		line.add ( L"bp " ).hex ( item ).add ( L" on" );
		push_line ( line );

	}

	for ( const patched_byte& item : patches ) {

		base::writer line;

		line.add ( L"pb " ).hex ( item.offset ).add ( L" " ).hex ( item.value, 2 ).add ( L" " ).hex ( item.original, 2 );
		push_line ( line );

	}

	for ( const local_entry& entry : locals ) {

		base::writer line;

		line.add ( L"local " ).hex ( entry.function ).add ( L" " ).add ( entry.key.get ( ) ).add ( L" " ).add ( entry.name.empty ( ) ? L"-" : entry.name.get ( ) ).add ( L" " ).add ( entry.type.get ( ) );
		push_line ( line );

	}

	for ( const debugger::point_spec& item : dbg_specs ) {

		base::writer line;

		line.add ( L"bpx " ).hex ( item.offset ).add ( item.log_only ? L" 1 " : L" 0 " );
		base::escape_word ( item.module.get ( ), line );
		line.add ( L" " );
		base::escape_word ( item.condition.get ( ), line );
		line.add ( L" " );
		base::escape_word ( item.log.get ( ), line );
		push_line ( line );

	}

	for ( const debugger::exception_rule& item : dbg_rules ) {

		base::writer line;

		line.add ( L"exrule " ).hex ( item.code ).add ( L" " ).number ( static_cast < int32_t > ( item.mode ) );
		push_line ( line );

	}

	for ( int32_t c = 0; c < fit.classes.count ( ); c++ ) {

		base::writer line;

		line.add ( L"fclass " ).hex ( static_cast < uint64_t > ( c ) ).add ( L" " );
		fitting::class_line ( fit, c, line );
		push_line ( line );

		for ( const fitting::node& item : fit.classes [ static_cast < size_t > ( c ) ].nodes ) {

			base::writer entry;

			entry.add ( L"fnode " ).hex ( static_cast < uint64_t > ( c ) ).add ( L" " );
			fitting::node_line ( item, entry );
			push_line ( entry );

		}

	}

	for ( const gauge::watch_entry& entry : gauge_entries ) {

		base::writer line;

		line.add ( L"watch " ).hex ( entry.address ).add ( L" " );
		gauge::watch_line ( entry, line );
		push_line ( line );

	}

	for ( int32_t i = 0; i < structs.count ( ); i++ ) {

		const user_struct& item = structs [ static_cast < size_t > ( i ) ];
		base::writer line;

		line.add ( L"struct " ).hex ( static_cast < uint64_t > ( i ) ).add ( L" " ).add ( item.name.get ( ) );
		push_line ( line );

		for ( const user_field& field : item.fields ) {

			base::writer entry;

			entry.add ( L"field " ).hex ( static_cast < uint64_t > ( i ) ).add ( L" " ).hex ( static_cast < uint64_t > ( field.offset ) ).add ( L" " ).add ( field.name.get ( ) ).add ( L" " ).add ( field.type.get ( ) );
			push_line ( entry );

		}

	}

}

void ui::app::apply_project ( const char* data ) {

	annotation_revision++;

	renamed.clear ( );
	comments.clear ( );
	bookmarks.clear ( );
	notes.clear ( );
	conditions.clear ( );
	number_forms.clear ( );
	code_numbers.clear ( );
	prototypes.clear ( );
	locals.clear ( );
	breakpoints.clear ( );
	structs.clear ( );
	above.clear ( );
	below.clear ( );
	enums.clear ( );
	local_types.clear ( );
	gauge_entries.clear ( );
	watch_pick = -1;
	fit = fitting::model ( );
	fit_rows.clear ( );
	fit_edit_row = -1;
	dbg_specs.clear ( );
	dbg_rules.clear ( );
	watch_editing = -1;

	base::list < patched_byte > before = base::move ( patches );

	for ( int32_t i = before.count ( ) - 1; i >= 0; i-- )
		file.poke ( before [ static_cast < size_t > ( i ) ].offset, before [ static_cast < size_t > ( i ) ].original );

	const char* cursor = data;

	while ( cursor && *cursor ) {

		const char* line = cursor;

		while ( *cursor && *cursor != '\n' )
			cursor++;

		int32_t length = static_cast < int32_t > ( cursor - line );

		if ( *cursor )
			cursor++;

		wchar_t wide [ 1200 ];
		int32_t made = base::wide_from_utf8 ( line, length, wide, 1199 );

		wide [ made > 0 ? made : 0 ] = 0;

		while ( made > 0 && wide [ made - 1 ] == L'\r' )
			wide [ --made ] = 0;

		wchar_t* at = wide;
		wchar_t* key = at;

		while ( *at && *at != L' ' )
			at++;

		if ( !*at )
			continue;

		*at++ = 0;

		if ( base::same_text ( key, L"file" ) )
			continue;

		uint64_t address = 0;

		while ( *at && *at != L' ' ) {

			wchar_t c = *at++;

			address = ( address << 4 ) | static_cast < uint64_t > ( c >= L'a' ? c - L'a' + 10 : ( c >= L'A' ? c - L'A' + 10 : c - L'0' ) );

		}

		if ( *at == L' ' )
			at++;

		auto take_word = [ & ] ( ) {

			wchar_t* start = at;

			while ( *at && *at != L' ' )
				at++;

			if ( *at )
				*at++ = 0;

			return start;

		};

		if ( base::same_text ( key, L"name" ) )
			set_user_text ( renamed, address, at );
		else if ( base::same_text ( key, L"comment" ) )
			set_user_text ( comments, address, at );
		else if ( base::same_text ( key, L"bookmark" ) )
			set_user_text ( bookmarks, address, at );
		else if ( base::same_text ( key, L"note" ) )
			set_user_text ( notes, address, at );
		else if ( base::same_text ( key, L"condition" ) )
			set_user_text ( conditions, address, at );
		else if ( base::same_text ( key, L"number" ) )
			set_user_text ( number_forms, address, at );
		else if ( base::same_text ( key, L"cnumber" ) )
			set_user_text ( code_numbers, address, at );
		else if ( base::same_text ( key, L"proto" ) )
			set_user_text ( prototypes, address, at );
		else if ( base::same_text ( key, L"item" ) )
			set_user_text ( data_items, address, at );
		else if ( base::same_text ( key, L"above" ) || base::same_text ( key, L"below" ) )
			ida_append_line ( base::same_text ( key, L"above" ) ? above : below, address, at );
		else if ( base::same_text ( key, L"enum" ) ) {

			if ( address > 65536 )
				continue;

			wchar_t* width_text = take_word ( );
			wchar_t* bits_text = take_word ( );

			while ( enums.count ( ) <= static_cast < int32_t > ( address ) )
				enums.emplace ( );

			user_enum& item = enums [ static_cast < size_t > ( address ) ];

			item.width = static_cast < uint32_t > ( hex_word ( width_text ) );
			item.bitfield = bits_text [ 0 ] == L'1';
			item.name.set ( at );

		} else if ( base::same_text ( key, L"enumval" ) ) {

			if ( address >= static_cast < uint64_t > ( enums.count ( ) ) )
				continue;

			wchar_t* value_text = take_word ( );
			wchar_t* mask_text = take_word ( );
			user_constant& member = enums [ static_cast < size_t > ( address ) ].members.emplace ( );

			member.value = hex_word ( value_text );
			member.mask = hex_word ( mask_text );
			member.name.set ( at );

		} else if ( base::same_text ( key, L"ltype" ) ) {

			wchar_t* name = take_word ( );
			user_type& item = local_types.emplace ( );

			item.ordinal = static_cast < uint32_t > ( address );
			item.name.set ( name );
			item.text.set ( at );

		} else if ( base::same_text ( key, L"bp" ) )
			breakpoints.push ( address );
		else if ( base::same_text ( key, L"pb" ) ) {

			wchar_t* value_text = take_word ( );
			uint32_t value = 0;

			for ( wchar_t* c = value_text; *c; c++ )
				value = ( value << 4 ) | static_cast < uint32_t > ( *c >= L'a' ? *c - L'a' + 10 : ( *c >= L'A' ? *c - L'A' + 10 : *c - L'0' ) );

			if ( file.loaded ( ) && address < file.size && value_text [ 0 ] )
				set_byte ( address, static_cast < uint8_t > ( value ) );

		}
		else if ( base::same_text ( key, L"bpx" ) ) {

			wchar_t* flag = take_word ( );
			wchar_t* module = take_word ( );
			wchar_t* condition = take_word ( );
			wchar_t* log_word = take_word ( );
			debugger::point_spec& made = dbg_specs.emplace ( );
			base::writer text;

			made.offset = address;
			made.log_only = flag [ 0 ] == L'1';
			base::unescape_word ( module, base::text_length ( module ), text );
			made.module.set ( text.text ( ) );
			text.clear ( );
			base::unescape_word ( condition, base::text_length ( condition ), text );
			made.condition.set ( text.text ( ) );
			text.clear ( );
			base::unescape_word ( log_word, base::text_length ( log_word ), text );
			made.log.set ( text.text ( ) );

		} else if ( base::same_text ( key, L"exrule" ) ) {

			debugger::exception_rule& made = dbg_rules.emplace ( );

			made.code = static_cast < uint32_t > ( address );
			made.mode = static_cast < debugger::fault_mode > ( base::clamp < int64_t > ( read_integer ( at ), 0, 3 ) );

		} else if ( base::same_text ( key, L"fclass" ) )
			fitting::parse_class ( fit, address, at );
		else if ( base::same_text ( key, L"fnode" ) )
			fitting::parse_node ( fit, address, at );
		else if ( base::same_text ( key, L"watch" ) ) {

			gauge::watch_entry entry;

			if ( gauge::watch_parse ( address, at, entry ) )
				gauge_entries.push ( base::move ( entry ) );

		} else if ( base::same_text ( key, L"local" ) ) {

			wchar_t* local_key = take_word ( );
			wchar_t* name = take_word ( );

			if ( !local_key [ 0 ] )
				continue;

			local_entry& entry = locals.emplace ( );

			entry.function = address;
			entry.key.set ( local_key );

			if ( !base::same_text ( name, L"-" ) )
				entry.name.set ( name );

			entry.type.set ( at );

		} else if ( base::same_text ( key, L"struct" ) ) {

			if ( address > 4096 )
				continue;

			while ( structs.count ( ) <= static_cast < int32_t > ( address ) )
				structs.emplace ( );

			structs [ static_cast < size_t > ( address ) ].name.set ( at );

		} else if ( base::same_text ( key, L"field" ) ) {

			if ( address >= static_cast < uint64_t > ( structs.count ( ) ) )
				continue;

			wchar_t* offset_text = take_word ( );
			wchar_t* name = take_word ( );
			uint64_t offset = 0;

			for ( wchar_t* c = offset_text; *c; c++ )
				offset = ( offset << 4 ) | static_cast < uint64_t > ( *c >= L'a' ? *c - L'a' + 10 : ( *c >= L'A' ? *c - L'A' + 10 : *c - L'0' ) );

			add_field ( static_cast < int32_t > ( address ), static_cast < int32_t > ( offset ), name, at );

		}

	}

	names_revision++;
	refresh_filter ( panel::STRUCTS );
	debug_apply ( );

	bool same = before.count ( ) == patches.count ( );

	for ( int32_t i = 0; same && i < patches.count ( ); i++ )
		same = before [ static_cast < size_t > ( i ) ].offset == patches [ static_cast < size_t > ( i ) ].offset && before [ static_cast < size_t > ( i ) ].value == patches [ static_cast < size_t > ( i ) ].value;

	if ( !same )
		reanalyze ( );

}

void ui::app::save_project ( ) {

	if ( !persist || !file.loaded ( ) )
		return;

	base::list < char > out;
	wchar_t path [ 600 ];
	char utf8 [ 1200 ];

	serialize_project ( out );
	project_path ( file, path, 600 );

	if ( !project_file.empty ( ) ) {

		base::list < char > shared;
		base::writer head;

		head.add ( L"file " ).add ( file.path.get ( ) ).add ( L"\n" );

		int32_t length = base::utf8_from_wide ( head.text ( ), head.size ( ), utf8, 1199 );

		for ( int32_t i = 0; i < length; i++ )
			shared.push ( utf8 [ i ] );

		for ( char c : out )
			shared.push ( c );

		files::write_later ( project_file.get ( ), shared.data ( ), shared.count ( ) );

	}

	if ( out.empty ( ) ) {

		platform::remove_file ( path );

		return;

	}

	files::write_later ( path, out.data ( ), out.count ( ) );

}

void ui::app::load_project ( ) {

	apply_project ( nullptr );
	undo_stack.clear ( );
	redo_stack.clear ( );

	if ( !file.loaded ( ) )
		return;

	wchar_t path [ 600 ];
	base::list < char > data;

	project_path ( file, path, 600 );

	bool loaded = false;

	if ( project_file.empty ( ) ) {

		base::writer beside;
		base::writer legacy;

		project_beside ( beside );
		legacy.add ( file.path.get ( ) ).add ( L".plumb" );

		if ( platform::exists ( beside.text ( ) ) && project_ours ( beside.text ( ) ) )
			project_file.set ( beside.text ( ) );
		else if ( platform::exists ( legacy.text ( ) ) && files::read ( legacy.text ( ), data ) ) {

			loaded = true;
			project_file.set ( project_ours ( beside.text ( ) ) ? beside.text ( ) : legacy.text ( ) );

		}

	}

	if ( !loaded && !( !project_file.empty ( ) && files::read ( project_file.get ( ), data ) ) && !files::read ( path, data ) )
		return;

	data.push ( 0 );
	apply_project ( data.data ( ) );

}

void ui::app::changed ( ) {

	dirty = true;

	if ( autosave ) {

		save_project ( );
		dirty = false;

	}

}

bool ui::app::confirm_discard ( int32_t next, const wchar_t* path ) {

	if ( !dirty || !file.loaded ( ) || ( !persist && !ask_discard ) )
		return true;

	discard_open = true;
	discard_next = next;
	discard_path.set ( path ? path : L"" );
	pending = base::max ( pending, 3 );

	return false;

}

void ui::app::finish_discard ( bool save ) {

	discard_open = false;

	if ( save )
		run ( command::SAVE_PROJECT );

	dirty = false;

	if ( discard_next == 1 )
		pending_request = request::CLOSE;
	else if ( discard_next == 2 && !discard_path.empty ( ) )
		open_file ( discard_path.get ( ) );
	else
		close_file ( );

}

void ui::app::cancel_discard ( ) {

	discard_open = false;

	if ( raw_requested ) {

		raw_requested = false;
		log ( log_kind::INFO, L"Kept the file as it was. The raw reload was cancelled." );

	}

}

bool ui::app::can_close ( ) {

	return confirm_discard ( 1, nullptr );

}

void ui::app::remember_undo ( ) {

	base::list < char >& snapshot = undo_stack.emplace ( );

	serialize_project ( snapshot );
	snapshot.push ( 0 );
	redo_stack.clear ( );

	if ( undo_stack.count ( ) > 200 )
		undo_stack.remove_at ( 0 );

}

void ui::app::undo ( bool forward ) {

	base::list < base::list < char > >& from = forward ? redo_stack : undo_stack;
	base::list < base::list < char > >& to = forward ? undo_stack : redo_stack;

	if ( from.empty ( ) ) {

		log ( log_kind::INFO, forward ? L"Nothing to redo." : L"Nothing to undo." );

		return;

	}

	base::list < char >& current = to.emplace ( );

	serialize_project ( current );
	current.push ( 0 );
	apply_project ( from.back ( ).data ( ) );
	from.pop ( );
	sync_breakpoints ( );
	refresh_filter ( panel::FUNCTIONS );
	changed ( );
	log ( log_kind::INFO, forward ? L"Redone." : L"Undone." );

}

void ui::put_line ( base::list < char >& out, const char* key, const wchar_t* value ) {

	for ( const char* at = key; *at; at++ )
		out.push ( *at );

	out.push ( '=' );

	char utf8 [ 1024 ];
	int32_t length = base::utf8_from_wide ( value, -1, utf8, 1023 );

	for ( int32_t i = 0; i < length - 1; i++ )
		out.push ( utf8 [ i ] );

	out.push ( '\n' );

}

void ui::app::save_settings ( ) {

	if ( settings_frozen )
		return;

	base::list < char > out;
	base::writer value;
	wchar_t path [ 600 ];

	put_line ( out, "theme", light ? L"light" : L"dark" );
	put_line ( out, "c_paren_spaces", c_spaced ? L"1" : L"0" );
	put_line ( out, "c_no_ternary", c_no_ternary ? L"1" : L"0" );
	put_line ( out, "c_hide_casts", c_hide_casts ? L"1" : L"0" );
	put_line ( out, "c_collapse_locals", c_collapse_locals ? L"1" : L"0" );
	put_line ( out, "c_guess_structs", c_guess_structs ? L"1" : L"0" );
	put_line ( out, "c_index_pointers", c_index_pointers ? L"1" : L"0" );
	put_line ( out, "virtual_names", name_virtuals ? L"1" : L"0" );

	{

		const char* font_keys [ 3 ] = { "font_interface", "font_disassembly", "font_c" };
		const char* size_keys [ 3 ] = { "size_interface", "size_disassembly", "size_c" };

		for ( int32_t g = 0; g < 3; g++ ) {

			if ( font_names [ g ] [ 0 ] )
				put_line ( out, font_keys [ g ], font_names [ g ] );

			if ( font_sizes [ g ] >= 6.0f ) {

				value.clear ( );
				value.number ( static_cast < int64_t > ( font_sizes [ g ] + 0.5f ) );
				put_line ( out, size_keys [ g ], value.text ( ) );

			}

		}

		for ( int32_t theme = 0; theme < 2; theme++ ) {

			for ( int32_t i = 0; i < tone_choice_count ( ); i++ ) {

				int32_t slot = static_cast < int32_t > ( tone_choice ( i ) );

				if ( !custom_set [ theme ] [ slot ] )
					continue;

				char key [ 64 ];
				int32_t length = 0;
				const char* prefix = theme ? "color_light_" : "color_dark_";

				for ( ; *prefix; prefix++ )
					key [ length++ ] = *prefix;

				for ( const char* at = tone_choice_key ( i ); *at && length < 62; at++ )
					key [ length++ ] = *at;

				key [ length ] = 0;
				value.clear ( );
				value.hex ( custom_colors [ theme ] [ slot ], 6 );
				put_line ( out, key, value.text ( ) );

			}

		}

	}
	{

		base::writer loaded;

		for ( const plugin_slot& item : plugins )
			if ( item.loaded )
				loaded.add ( loaded.size ( ) ? L"," : L"" ).add ( item.id.get ( ) );

		put_line ( out, "plugins", loaded.text ( ) );

	}
	put_line ( out, "autosave", autosave ? L"1" : L"0" );
	put_line ( out, "opcode_bytes", show_bytes ? L"1" : L"0" );
	put_line ( out, "debug_line_highlight", debug_line_highlight ? L"1" : L"0" );
	put_line ( out, "script_jit", script_jit ? L"1" : L"0" );
	value.clear ( );
	value.number ( static_cast < int64_t > ( dock_size [ 0 ] ) ).add ( L',' ).number ( static_cast < int64_t > ( dock_size [ 1 ] ) ).add ( L',' ).number ( static_cast < int64_t > ( dock_size [ 2 ] ) );
	put_line ( out, "dock_sizes", value.text ( ) );
	value.clear ( );
	value.number ( static_cast < int32_t > ( docks [ 0 ] ) ).add ( L',' ).number ( static_cast < int32_t > ( docks [ 1 ] ) );
	put_line ( out, "docks", value.text ( ) );
	value.clear ( );
	value.number ( ( browser_open ? 1 : 0 ) | ( output_open ? 4 : 0 ) );
	put_line ( out, "panels", value.text ( ) );

	if ( placement_valid ) {

		value.clear ( );

		for ( int32_t i = 0; i < 4; i++ ) {

			if ( i )
				value.add ( L',' );

			value.number ( placement [ i ] );

		}

		put_line ( out, "window", value.text ( ) );
		put_line ( out, "maximized", placement_maximized ? L"1" : L"0" );

	}

	for ( const base::text& item : recent )
		put_line ( out, "recent", item.get ( ) );

	base::writer target;

	target.add ( files::folder ( ) ).add ( L"\\settings.ini" );

	for ( int32_t i = 0; i <= target.size ( ); i++ )
		path [ i ] = target.text ( ) [ i ];

	files::write_later ( path, out.data ( ), out.count ( ) );

}

int64_t ui::read_integer ( const wchar_t* text ) {

	int64_t value = 0;
	bool negative = *text == L'-';

	if ( negative )
		text++;

	while ( *text >= L'0' && *text <= L'9' )
		value = value * 10 + ( *text++ - L'0' );

	return negative ? -value : value;

}

void ui::app::load_settings ( ) {

	base::list < char > data;
	base::writer target;

	target.add ( files::folder ( ) ).add ( L"\\settings.ini" );

	if ( !files::read ( target.text ( ), data ) )
		return;

	const char* cursor = data.data ( );

	while ( *cursor ) {

		const char* name = cursor;

		while ( *cursor && *cursor != '=' && *cursor != '\n' )
			cursor++;

		if ( *cursor != '=' ) {

			while ( *cursor && *cursor != '\n' )
				cursor++;

			if ( *cursor )
				cursor++;

			continue;

		}

		int32_t name_length = static_cast < int32_t > ( cursor - name );
		const char* start = ++cursor;

		while ( *cursor && *cursor != '\n' && *cursor != '\r' )
			cursor++;

		wchar_t value [ 1024 ];
		int32_t made = base::wide_from_utf8 ( start, static_cast < int32_t > ( cursor - start ), value, 1023 );

		value [ made > 0 ? made : 0 ] = 0;

		while ( *cursor == '\r' || *cursor == '\n' )
			cursor++;

		auto named = [ & ] ( const char* key ) {

			int32_t i = 0;

			for ( ; key [ i ]; i++ ) {

				if ( i >= name_length || key [ i ] != name [ i ] )
					return false;

			}

			return i == name_length;

		};

		if ( named ( "theme" ) )
			light = base::same_text ( value, L"light" );
		else if ( named ( "c_paren_spaces" ) )
			c_spaced = value [ 0 ] == L'1';
		else if ( named ( "c_no_ternary" ) )
			c_no_ternary = value [ 0 ] == L'1';
		else if ( named ( "c_hide_casts" ) )
			c_hide_casts = value [ 0 ] == L'1';
		else if ( named ( "c_collapse_locals" ) )
			c_collapse_locals = value [ 0 ] == L'1';
		else if ( named ( "c_guess_structs" ) )
			c_guess_structs = value [ 0 ] == L'1';
		else if ( named ( "c_index_pointers" ) )
			c_index_pointers = value [ 0 ] == L'1';
		else if ( named ( "virtual_names" ) )
			name_virtuals = value [ 0 ] == L'1';
		else if ( named ( "font_interface" ) || named ( "font_disassembly" ) || named ( "font_c" ) ) {

			int32_t g = named ( "font_interface" ) ? 0 : ( named ( "font_disassembly" ) ? 1 : 2 );
			int32_t k = 0;

			for ( ; value [ k ] && k < 63; k++ )
				font_names [ g ] [ k ] = value [ k ];

			font_names [ g ] [ k ] = 0;
			fonts_dirty = true;

		} else if ( named ( "size_interface" ) || named ( "size_disassembly" ) || named ( "size_c" ) ) {

			int32_t g = named ( "size_interface" ) ? 0 : ( named ( "size_disassembly" ) ? 1 : 2 );
			int64_t size = read_integer ( value );

			if ( size >= 9 && size <= 20 ) {

				font_sizes [ g ] = static_cast < float > ( size );
				fonts_dirty = true;

			}

		} else if ( name_length > 6 && name [ 0 ] == 'c' && name [ 1 ] == 'o' && name [ 5 ] == '_' ) {

			for ( int32_t theme = 0; theme < 2; theme++ ) {

				for ( int32_t i = 0; i < tone_choice_count ( ); i++ ) {

					char key [ 64 ];
					int32_t length = 0;
					const char* prefix = theme ? "color_light_" : "color_dark_";

					for ( ; *prefix; prefix++ )
						key [ length++ ] = *prefix;

					for ( const char* at = tone_choice_key ( i ); *at && length < 62; at++ )
						key [ length++ ] = *at;

					key [ length ] = 0;

					uint64_t color = 0;

					if ( named ( key ) && base::parse_hex ( value, color ) ) {

						int32_t slot = static_cast < int32_t > ( tone_choice ( i ) );

						custom_colors [ theme ] [ slot ] = static_cast < uint32_t > ( color & 0xFFFFFF );
						custom_set [ theme ] [ slot ] = true;

					}

				}

			}

		}
		else if ( named ( "autosave" ) )
			autosave = value [ 0 ] == L'1';
		else if ( named ( "plugins" ) )
			plugins_wanted = base::text ( value );
		else if ( named ( "opcode_bytes" ) )
			show_bytes = value [ 0 ] == L'1';
		else if ( named ( "debug_line_highlight" ) )
			debug_line_highlight = value [ 0 ] == L'1';
		else if ( named ( "script_jit" ) )
			script_jit = value [ 0 ] == L'1';
		else if ( named ( "dock_sizes" ) || named ( "docks" ) ) {

			const wchar_t* at = value;
			bool sizes = named ( "dock_sizes" );
			int64_t numbers [ 3 ] = { };
			int32_t found = 0;

			for ( int32_t i = 0; i < 3 && *at; i++ ) {

				numbers [ found++ ] = read_integer ( at );

				while ( *at && *at != L',' )
					at++;

				if ( *at == L',' )
					at++;

			}

			if ( sizes ) {

				for ( int32_t i = 0; i < found; i++ )
					dock_size [ i ] = base::clamp ( static_cast < float > ( numbers [ i ] ), 90.0f, 900.0f );

			} else if ( found >= 2 ) {

				docks [ 0 ] = static_cast < dock_side > ( base::clamp < int64_t > ( numbers [ 0 ], 0, 2 ) );
				docks [ 1 ] = static_cast < dock_side > ( base::clamp < int64_t > ( numbers [ found == 3 ? 2 : 1 ], 0, 2 ) );

			}

		}
		else if ( named ( "panels" ) ) {

			int64_t flags = read_integer ( value );

			browser_open = ( flags & 1 ) != 0;
			output_open = ( flags & 4 ) != 0;

		} else if ( named ( "window" ) ) {

			const wchar_t* at = value;

			for ( int32_t i = 0; i < 4; i++ ) {

				placement [ i ] = static_cast < int32_t > ( read_integer ( at ) );

				while ( *at && *at != L',' )
					at++;

				if ( *at == L',' )
					at++;

			}

			placement_valid = placement [ 2 ] > 300 && placement [ 3 ] > 200;

		} else if ( named ( "maximized" ) )
			placement_maximized = value [ 0 ] == L'1';
		else if ( named ( "recent" ) && value [ 0 ] && recent.count ( ) < 8 )
			recent.push ( base::text ( value ) );

	}

	theme_mix = light ? 1.0f : 0.0f;
	browser_show = browser_open ? 1.0f : 0.0f;
	output_show = output_open ? 1.0f : 0.0f;
	update_theme ( );

}