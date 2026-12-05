#include "ui/tools/analysis/headers/headers.h"
#include "typelib/build/build.h"
#include "typelib/sdk/sdk.h"
#include "typelib/paths/paths.h"
#include "typelib/pool/pool.h"
#include "decompiler/prototypes/prototypes.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

typelib::target_kind ui::header_target ( const loader::binary& file ) {

	bool elf = file.type == loader::format::ELF32 || file.type == loader::format::ELF64;

	if ( elf )
		return file.arch == loader::machine::ARM64 ? typelib::target_kind::LINUX_ARM64 : typelib::target_kind::LINUX_X64;

	if ( file.arch == loader::machine::X86 )
		return typelib::target_kind::WINDOWS_X86;

	return typelib::target_kind::WINDOWS_X64;

}

void ui::widen_name ( const char* text, base::list < wchar_t >& out ) {

	out.clear ( );

	for ( ; text && *text; text++ )
		out.push ( static_cast < wchar_t > ( static_cast < uint8_t > ( *text ) ) );

	out.push ( 0 );

}

void ui::append_wide ( base::list < wchar_t >& out, const wchar_t* text ) {

	if ( !out.empty ( ) && out.back ( ) == 0 )
		out.pop ( );

	for ( ; text && *text; text++ )
		out.push ( *text );

	out.push ( 0 );

}

void ui::prepare_header_import ( header_import& state, const typelib::store& db, bool wide ) {

	state.db = &db;
	state.wide = wide;
	state.alias.fill ( db.types.size ( ), 0 );
	state.names.clear ( );
	state.names.resize ( db.types.size ( ) );
	state.pending.clear ( );

	for ( int32_t i = 0; i < db.types.count ( ); i++ ) {

		const typelib::type_entry& entry = db.types [ static_cast < size_t > ( i ) ];

		if ( entry.kind != typelib::type_kind::TYPEDEF || !entry.name )
			continue;

		int32_t target = entry.target;

		while ( target >= 0 && db.types [ static_cast < size_t > ( target ) ].kind == typelib::type_kind::QUALIFIED )
			target = db.types [ static_cast < size_t > ( target ) ].target;

		if ( target < 0 )
			continue;

		typelib::type_kind kind = db.types [ static_cast < size_t > ( target ) ].kind;

		if ( ( kind == typelib::type_kind::STRUCTURE || kind == typelib::type_kind::UNIFIED || kind == typelib::type_kind::ENUMERATED ) && !state.alias [ static_cast < size_t > ( target ) ] )
			state.alias [ static_cast < size_t > ( target ) ] = entry.name;

	}

}

bool ui::known_word_size ( const wchar_t* word, bool wide, int64_t size ) {

	if ( !word [ 0 ] || !decompiler::is_type_word ( word ) )
		return false;

	decompiler::c_type shape;
	wchar_t clean [ 64 ];

	if ( !decompiler::parse_type ( word, wide, shape, clean, 64 ) || shape.custom || shape.empty )
		return false;

	return static_cast < int64_t > ( shape.size ) == size;

}

const wchar_t* ui::record_import_name ( header_import& state, int32_t record ) {

	base::text& slot = state.names [ static_cast < size_t > ( record ) ];

	if ( !slot.empty ( ) )
		return slot.get ( );

	const typelib::type_entry& entry = state.db->types [ static_cast < size_t > ( record ) ];
	uint32_t name = state.alias [ static_cast < size_t > ( record ) ];

	if ( !name )
		name = entry.name;

	base::list < wchar_t > text;

	if ( name )
		widen_name ( state.db->name_of ( name ), text );
	else {

		base::writer made;

		made.add ( L"anon_" ).number ( record );
		widen_name ( "", text );
		append_wide ( text, made.text ( ) );
		state.pending.push ( record );

	}

	slot.set ( text.data ( ) );

	return slot.get ( );

}

void ui::builtin_lowered ( header_import& state, int32_t type, base::list < wchar_t >& out, int64_t& count ) {

	const typelib::type_entry& entry = state.db->types [ static_cast < size_t > ( type ) ];
	int64_t size = state.db->size_of ( type );
	const wchar_t* text = L"int";

	switch ( entry.primitive ) {

		case typelib::basic::NOTHING: text = L"void"; break;
		case typelib::basic::BOOLEAN: text = L"bool"; break;
		case typelib::basic::PLAIN_CHAR:
		case typelib::basic::SIGNED_CHAR: text = L"char"; break;
		case typelib::basic::UNSIGNED_CHAR: text = L"unsigned char"; break;
		case typelib::basic::SHORT_INT: text = L"short"; break;
		case typelib::basic::UNSIGNED_SHORT:
		case typelib::basic::HALF_FLOAT: text = L"unsigned short"; break;
		case typelib::basic::PLAIN_INT: text = L"int"; break;
		case typelib::basic::UNSIGNED_INT: text = L"unsigned int"; break;
		case typelib::basic::LONG_INT: text = size == 8 ? L"__int64" : L"int"; break;
		case typelib::basic::UNSIGNED_LONG: text = size == 8 ? L"unsigned __int64" : L"unsigned int"; break;
		case typelib::basic::LONG_LONG: text = L"__int64"; break;
		case typelib::basic::UNSIGNED_LONG_LONG: text = L"unsigned __int64"; break;
		case typelib::basic::SINGLE_FLOAT: text = L"float"; break;
		case typelib::basic::DOUBLE_FLOAT: text = L"double"; break;
		case typelib::basic::COMPLEX_FLOAT: text = L"float"; count *= 2; break;
		case typelib::basic::COMPLEX_DOUBLE: text = L"double"; count *= 2; break;

		case typelib::basic::VA_LIST:

			if ( size == state.db->info.pointer_size )
				text = L"char *";
			else {

				text = L"unsigned __int64";
				count *= size / 8;

			}

			break;

		default:

			if ( size == 8 )
				text = L"double";
			else {

				text = L"unsigned __int64";
				count *= size / 8 > 0 ? size / 8 : 1;

			}

			break;

	}

	widen_name ( "", out );
	append_wide ( out, text );

}

void ui::pointer_lowered ( header_import& state, int32_t pointee, base::list < wchar_t >& out, int32_t depth ) {

	const typelib::store& db = *state.db;
	int32_t current = pointee;

	widen_name ( "void *", out );

	for ( int32_t guard = 0; guard < 64 && current >= 0 && depth < 8; guard++ ) {

		const typelib::type_entry& entry = db.types [ static_cast < size_t > ( current ) ];

		switch ( entry.kind ) {

			case typelib::type_kind::QUALIFIED:
			case typelib::type_kind::ARRAY:
				current = entry.target;
				continue;

			case typelib::type_kind::TYPEDEF: {

				base::list < wchar_t > name;

				widen_name ( db.name_of ( entry.name ), name );

				if ( entry.name && known_word_size ( name.data ( ), state.wide, db.size_of ( current ) ) ) {

					out = name;
					append_wide ( out, L" *" );

					return;

				}

				current = entry.target;

				continue;

			}

			case typelib::type_kind::FUNCTION:
				widen_name ( "void *", out );
				return;

			case typelib::type_kind::STRUCTURE:
			case typelib::type_kind::UNIFIED:
				widen_name ( "", out );
				append_wide ( out, record_import_name ( state, current ) );
				append_wide ( out, L" *" );
				return;

			case typelib::type_kind::POINTER: {

				base::list < wchar_t > inner;

				pointer_lowered ( state, entry.target, inner, depth + 1 );
				out = inner;
				append_wide ( out, L"*" );

				return;

			}

			case typelib::type_kind::ENUMERATED: {

				int64_t count = 1;

				builtin_lowered ( state, entry.target >= 0 ? entry.target : db.find_type ( "int" ), out, count );
				append_wide ( out, L" *" );

				return;

			}

			default: {

				int64_t count = 1;

				builtin_lowered ( state, current, out, count );
				append_wide ( out, L" *" );

				return;

			}

		}

	}

}

void ui::lowered_type ( header_import& state, int32_t type, base::list < wchar_t >& out, int64_t& count, int32_t depth ) {

	const typelib::store& db = *state.db;
	int32_t current = type;

	widen_name ( "int", out );

	for ( int32_t guard = 0; guard < 64 && current >= 0; guard++ ) {

		const typelib::type_entry& entry = db.types [ static_cast < size_t > ( current ) ];

		switch ( entry.kind ) {

			case typelib::type_kind::TYPEDEF: {

				base::list < wchar_t > name;

				widen_name ( db.name_of ( entry.name ), name );

				if ( entry.name && known_word_size ( name.data ( ), state.wide, db.size_of ( current ) ) ) {

					out = name;

					return;

				}

				current = entry.target;

				continue;

			}

			case typelib::type_kind::QUALIFIED:
				current = entry.target;
				continue;

			case typelib::type_kind::ARRAY:
				count = entry.length > 0 ? count * entry.length : 0;
				current = entry.target;
				continue;

			case typelib::type_kind::POINTER:
				pointer_lowered ( state, entry.target, out, depth + 1 );
				break;

			case typelib::type_kind::STRUCTURE:
			case typelib::type_kind::UNIFIED:
				widen_name ( "", out );
				append_wide ( out, record_import_name ( state, current ) );
				break;

			case typelib::type_kind::ENUMERATED:

				if ( entry.size == 1 )
					widen_name ( "unsigned char", out );
				else if ( entry.size == 2 )
					widen_name ( "unsigned short", out );
				else if ( entry.size == 8 )
					widen_name ( "__int64", out );
				else
					widen_name ( db.is_unsigned ( current ) ? "unsigned int" : "int", out );

				break;

			case typelib::type_kind::FUNCTION:
				widen_name ( "void *", out );
				break;

			default:
				builtin_lowered ( state, current, out, count );
				break;

		}

		break;

	}

	if ( out.count ( ) > 60 )
		widen_name ( "void *", out );

}

void ui::import_fields ( header_import& state, int32_t record, int64_t base, const wchar_t* owner, base::list < user_field >& out, int32_t depth ) {

	const typelib::store& db = *state.db;
	int32_t stripped = db.strip ( record );

	if ( stripped < 0 || depth > 16 )
		return;

	const typelib::type_entry entry = db.types [ static_cast < size_t > ( stripped ) ];
	int64_t last_unit = -1;

	for ( int32_t i = 0; i < entry.count; i++ ) {

		const typelib::field_entry& item = db.fields [ static_cast < size_t > ( entry.first + i ) ];

		if ( !item.name && db.is_record ( item.type ) ) {

			import_fields ( state, item.type, base + item.offset, owner, out, depth + 1 );
			last_unit = -1;

			continue;

		}

		bool bitfield = ( item.flags & typelib::FIELD_BITFIELD ) != 0;

		if ( bitfield && ( item.width == 0 || item.offset == last_unit ) )
			continue;

		last_unit = bitfield ? item.offset : -1;

		int32_t shape = item.type;

		while ( shape >= 0 && ( db.types [ static_cast < size_t > ( shape ) ].kind == typelib::type_kind::ARRAY || db.types [ static_cast < size_t > ( shape ) ].kind == typelib::type_kind::QUALIFIED ) )
			shape = db.types [ static_cast < size_t > ( shape ) ].target;

		if ( shape >= 0 && db.is_record ( shape ) && db.types [ static_cast < size_t > ( shape ) ].kind != typelib::type_kind::TYPEDEF && !db.types [ static_cast < size_t > ( shape ) ].name && !state.alias [ static_cast < size_t > ( shape ) ] && state.names [ static_cast < size_t > ( shape ) ].empty ( ) && item.name ) {

			base::list < wchar_t > made;

			widen_name ( "", made );
			append_wide ( made, owner );
			append_wide ( made, L"_" );

			base::list < wchar_t > field_name;

			widen_name ( db.name_of ( item.name ), field_name );
			append_wide ( made, field_name.data ( ) );
			state.names [ static_cast < size_t > ( shape ) ].set ( made.data ( ) );
			state.pending.push ( shape );

		}

		int64_t count = 1;
		base::list < wchar_t > type_text;
		base::list < wchar_t > name;

		lowered_type ( state, item.type, type_text, count, 0 );
		widen_name ( item.name ? db.name_of ( item.name ) : ( bitfield ? "bits" : "field" ), name );

		if ( count != 1 ) {

			base::writer suffix;

			suffix.add ( L"[" ).number ( count ).add ( L"]" );
			append_wide ( name, suffix.text ( ) );

		}

		user_field& field = out.emplace ( );

		field.offset = static_cast < int32_t > ( base + item.offset );
		field.size = static_cast < int32_t > ( db.size_of ( item.type ) );
		field.name.set ( name.data ( ) );
		field.type.set ( type_text.data ( ) );

	}

}

bool ui::prototype_text ( header_import& state, int32_t function, base::list < wchar_t >& out ) {

	const typelib::store& db = *state.db;
	const typelib::function_entry& item = db.functions [ static_cast < size_t > ( function ) ];
	int32_t shape = db.strip ( item.type );

	if ( shape < 0 || db.types [ static_cast < size_t > ( shape ) ].kind != typelib::type_kind::FUNCTION )
		return false;

	const typelib::type_entry& entry = db.types [ static_cast < size_t > ( shape ) ];

	if ( ( entry.flags & typelib::TYPE_UNSPECIFIED ) || entry.count > 16 )
		return false;

	int64_t count = 1;
	base::list < wchar_t > text;
	base::list < wchar_t > name;

	lowered_type ( state, entry.target, text, count, 0 );

	if ( count != 1 )
		return false;

	out = text;
	append_wide ( out, L" " );

	if ( db.info.pointer_size == 4 && entry.call != typelib::convention::DEFAULT && entry.call != typelib::convention::CDECL_CONV ) {

		widen_name ( typelib::convention_names [ static_cast < int32_t > ( entry.call ) ], name );
		append_wide ( out, name.data ( ) );
		append_wide ( out, L" " );

	}

	widen_name ( db.name_of ( item.name ), name );
	append_wide ( out, name.data ( ) );
	append_wide ( out, L"(" );

	for ( int32_t i = 0; i < entry.count; i++ ) {

		const typelib::param_entry& param = db.params [ static_cast < size_t > ( entry.first + i ) ];
		int64_t items = 1;

		lowered_type ( state, param.type, text, items, 0 );

		if ( items != 1 )
			return false;

		if ( i )
			append_wide ( out, L", " );

		append_wide ( out, text.data ( ) );

		if ( param.name ) {

			if ( text.count ( ) >= 2 && text [ static_cast < size_t > ( text.count ( ) - 2 ) ] != L'*' )
				append_wide ( out, L" " );

			widen_name ( db.name_of ( param.name ), name );
			append_wide ( out, name.data ( ) );

		}

	}

	if ( entry.flags & typelib::TYPE_VARIADIC )
		append_wide ( out, entry.count ? L", ..." : L"..." );

	append_wide ( out, L")" );

	return out.count ( ) < 250;

}

void ui::plain_import_name ( const wchar_t* name, base::list < char >& out ) {

	out.clear ( );

	if ( base::starts_with ( name, base::text_length ( name ), L"__imp_" ) )
		name += 6;

	int32_t length = 0;

	while ( name [ length ] && name [ length ] != L'@' )
		length++;

	int32_t from = 0;

	if ( name [ length ] == L'@' && name [ 0 ] == L'_' && length > 1 && name [ length + 1 ] >= L'0' && name [ length + 1 ] <= L'9' )
		from = 1;

	for ( int32_t i = from; i < length; i++ )
		out.push ( name [ i ] < 128 ? static_cast < char > ( name [ i ] ) : '?' );

	out.push ( 0 );

}

bool ui::app::load_header ( const wchar_t* path, const base::list < base::text >& folders, base::writer& summary ) {

	if ( !file.loaded ( ) ) {

		summary.add ( L"Open a file first, so the structures have a project to live in." );

		return false;

	}

	typelib::build_options options;
	base::text own_folder;

	options.target = header_target ( file );
	typelib::folder_of ( path, own_folder );
	options.includes.emplace ( ).set ( own_folder.get ( ) );

	for ( const base::text& folder : folders )
		options.includes.emplace ( ).set ( folder.get ( ) );

	if ( options.target == typelib::target_kind::WINDOWS_X64 || options.target == typelib::target_kind::WINDOWS_X86 )
		typelib::windows_sdk_includes ( options.includes );
	else if ( folders.empty ( ) )
		typelib::linux_includes ( L"/", options.includes, typelib::target_triplet ( options.target ) );

	typelib::store library;
	typelib::report problems;
	typelib::build_result result;

	if ( !typelib::build_file ( path, options, library, problems, result ) ) {

		summary.add ( L"Couldn't read the header " ).add ( path ).add ( L"." );
		log ( log_kind::FAIL, summary.text ( ) );

		return false;

	}

	header_import state;
	int32_t added = 0;
	int32_t existing = 0;
	int32_t typed = 0;

	prepare_header_import ( state, library, file.wide ( ) );

	typelib::pool seen;
	base::list < char > narrowed;

	auto narrow_name = [ & ] ( const wchar_t* text ) {

		narrowed.clear ( );

		for ( ; text && *text; text++ )
			narrowed.push ( *text < 128 ? static_cast < char > ( *text ) : '?' );

	};

	for ( const user_struct& item : structs ) {

		narrow_name ( item.name.get ( ) );
		seen.intern ( narrowed.data ( ), narrowed.count ( ) );

	}

	auto taken = [ & ] ( const wchar_t* name ) {

		narrow_name ( name );

		if ( seen.find ( narrowed.data ( ), narrowed.count ( ) ) >= 0 )
			return true;

		seen.intern ( narrowed.data ( ), narrowed.count ( ) );

		return false;

	};

	auto import_record = [ & ] ( int32_t type ) {

		const wchar_t* name = record_import_name ( state, type );

		if ( taken ( name ) ) {

			existing++;

			return;

		}

		user_struct made;
		base::list < user_field > fields;
		int64_t size = library.size_of ( type );
		int64_t covered = 0;

		made.name.set ( name );
		import_fields ( state, type, 0, made.name.get ( ), fields, 0 );

		for ( const user_field& field : fields ) {

			made.fields.push ( field );

			if ( field.offset + field.size > covered )
				covered = field.offset + field.size;

		}

		if ( size > covered ) {

			user_field& padding = made.fields.emplace ( );
			base::writer padding_name;

			padding_name.add ( L"padding" );

			if ( size - covered > 1 )
				padding_name.add ( L"[" ).number ( size - covered ).add ( L"]" );

			padding.offset = static_cast < int32_t > ( covered );
			padding.size = static_cast < int32_t > ( size - covered );
			padding.name.set ( padding_name.text ( ) );
			padding.type.set ( L"unsigned char" );

		}

		structs.push ( made );
		added++;

	};

	for ( int32_t i = 0; i < library.types.count ( ); i++ ) {

		const typelib::type_entry& entry = library.types [ static_cast < size_t > ( i ) ];
		bool record = entry.kind == typelib::type_kind::STRUCTURE || entry.kind == typelib::type_kind::UNIFIED;

		if ( !record || !( entry.flags & typelib::TYPE_COMPLETE ) )
			continue;

		if ( entry.name ? library.tag ( entry.name ) != i : !state.alias [ static_cast < size_t > ( i ) ] )
			continue;

		import_record ( i );

	}

	for ( int32_t i = 0; i < state.pending.count ( ); i++ ) {

		int32_t type = state.pending [ static_cast < size_t > ( i ) ];

		if ( library.types [ static_cast < size_t > ( type ) ].flags & typelib::TYPE_COMPLETE )
			import_record ( type );

	}

	for ( int32_t i = 0; i < library.types.count ( ); i++ ) {

		const typelib::type_entry& entry = library.types [ static_cast < size_t > ( i ) ];

		if ( entry.kind != typelib::type_kind::ENUMERATED || !entry.count || ( entry.name ? library.tag ( entry.name ) != i : !state.alias [ static_cast < size_t > ( i ) ] ) )
			continue;

		const wchar_t* name = record_import_name ( state, i );

		if ( taken ( name ) ) {

			existing++;

			continue;

		}

		int64_t count = 1;
		base::list < wchar_t > type_text;
		user_struct& made = structs.emplace ( );
		user_field& value = made.fields.emplace ( );

		lowered_type ( state, i, type_text, count, 0 );
		made.name.set ( name );
		value.offset = 0;
		value.size = static_cast < int32_t > ( entry.size );
		value.name.set ( L"value" );
		value.type.set ( type_text.data ( ) );
		added++;

	}

	auto accept = [ & ] ( int32_t function, uint64_t address ) {

		if ( !address || user_text ( prototypes, address ) )
			return false;

		base::list < wchar_t > text;

		if ( !prototype_text ( state, function, text ) )
			return false;

		decompiler::c_prototype parsed;
		base::writer problem;

		if ( !decompiler::parse_prototype ( text.data ( ), file.wide ( ), parsed, problem ) )
			return false;

		for ( int32_t k = -1; k < parsed.count; k++ ) {

			base::writer unknown;

			if ( !known_type ( k < 0 ? parsed.result_type : parsed.params [ k ], unknown ) )
				return false;

		}

		set_user_text ( prototypes, address, text.data ( ) );
		typed++;

		return true;

	};

	for ( const loader::import& item : file.imports ) {

		base::list < char > plain;

		plain_import_name ( item.name.get ( ), plain );

		int32_t function = library.find_function ( plain.data ( ) );

		if ( function >= 0 )
			accept ( function, item.slot );

	}

	if ( this->db && analysis_applied ) {

		for ( const analysis::function_info& item : this->db->functions ) {

			wchar_t name [ 256 ];

			if ( !symbol_name ( item.start, true, name, 256 ) || base::starts_with ( name, base::text_length ( name ), L"fn_" ) || base::starts_with ( name, base::text_length ( name ), L"sub_" ) )
				continue;

			base::list < char > plain;

			plain_import_name ( name, plain );

			int32_t function = library.find_function ( plain.data ( ) );

			if ( function >= 0 )
				accept ( function, item.start );

		}

	}

	names_revision++;
	code_cache.clear ( );
	refresh_filter ( panel::STRUCTS );

	typelib::store_counts counts = library.counts ( );

	summary.add ( L"Loaded " ).add ( path ).add ( L": " ).grouped ( static_cast < uint64_t > ( added ) ).add ( L" structures added" );

	if ( existing )
		summary.add ( L" (" ).grouped ( static_cast < uint64_t > ( existing ) ).add ( L" already there)" );

	summary.add ( L", " ).grouped ( static_cast < uint64_t > ( typed ) ).add ( L" prototypes set from " ).grouped ( static_cast < uint64_t > ( counts.functions ) ).add ( L" declarations; " ).grouped ( static_cast < uint64_t > ( result.files ) ).add ( L" files, " ).grouped ( static_cast < uint64_t > ( result.lines ) ).add ( L" lines in " ).fixed ( result.preprocess_ms + result.parse_ms, 0 ).add ( L" ms; " ).grouped ( static_cast < uint64_t > ( problems.total ) ).add ( L" problems." );
	log ( problems.total ? log_kind::WARN : log_kind::GOOD, summary.text ( ) );

	for ( int32_t i = 0; i < problems.problems.count ( ) && i < 5; i++ ) {

		base::writer line;

		problems.format ( i, line );
		log ( log_kind::INFO, line.text ( ) );

	}

	return true;

}