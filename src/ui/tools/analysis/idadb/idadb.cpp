#include "ui/tools/analysis/idadb/idadb.h"
#include "loader/idb/database/database.h"
#include "loader/idb/locate/locate.h"
#include "loader/idb/functions/functions.h"
#include "decompiler/prototypes/prototypes.h"
#include "loader/firmware/options/options.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

uint64_t ui::ida_delta ( const loader::binary& file, const loader::idb::database& data ) {

	bool image = file.type == loader::format::PE32 || file.type == loader::format::PE64;

	if ( !image || !data.image_base )
		return 0;

	return file.base - data.image_base;

}

bool ui::ida_slot ( const base::list < uint64_t >& slots, uint64_t address ) {

	int32_t low = 0;
	int32_t high = slots.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t value = slots [ static_cast < size_t > ( middle ) ];

		if ( value == address )
			return true;

		if ( value < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return false;

}

void ui::ida_merge ( const base::list < loader::idb::comment_entry >& items, uint64_t delta, base::list < user_name >& out ) {

	for ( const loader::idb::comment_entry& item : items ) {

		uint64_t address = item.address + delta;

		if ( !out.empty ( ) && out.back ( ).address == address ) {

			base::list < wchar_t > joined;

			for ( const wchar_t* at = out.back ( ).text.get ( ); *at; at++ )
				joined.push ( *at );

			joined.push ( L'\n' );

			for ( const wchar_t* at = item.text.get ( ); *at; at++ )
				joined.push ( *at );

			joined.push ( 0 );
			out.back ( ).text.set ( joined.data ( ) );

			continue;

		}

		user_name& made = out.emplace ( );

		made.address = address;
		made.text.set ( item.text.get ( ) );

	}

}

bool ui::ida_slot_default ( const loader::binary& file, uint64_t slot, const wchar_t* name ) {

	for ( const loader::import& item : file.imports ) {

		if ( item.slot != slot )
			continue;

		const wchar_t* bare = name;

		if ( base::starts_with ( bare, 6, L"__imp_" ) )
			bare += 6;
		else if ( base::starts_with ( bare, 5, L"_imp_" ) )
			bare += 5;
		else if ( base::starts_with ( bare, 4, L"imp_" ) )
			bare += 4;

		if ( !item.name.empty ( ) && ( base::same_text ( bare, item.name.get ( ) ) || base::same_text ( name, item.name.get ( ) ) ) )
			return true;

		if ( item.by_ordinal || item.name.empty ( ) ) {

			int32_t length = static_cast < int32_t > ( base::text_length ( bare ) );
			int32_t at = length;

			while ( at > 0 && bare [ at - 1 ] >= L'0' && bare [ at - 1 ] <= L'9' )
				at--;

			uint64_t number = 0;

			for ( int32_t i = at; i < length; i++ )
				number = number * 10 + static_cast < uint64_t > ( bare [ i ] - L'0' );

			if ( at > 0 && at < length && bare [ at - 1 ] == L'_' && number == item.ordinal )
				return true;

		}

		return false;

	}

	return false;

}

void ui::ida_permissions ( uint32_t permissions, base::writer& out ) {

	out.add ( ( permissions & 4 ) ? L"R" : L"-" ).add ( ( permissions & 2 ) ? L"W" : L"-" ).add ( ( permissions & 1 ) ? L"X" : L"-" );

}

void ui::section_permissions ( const loader::section& item, base::writer& out ) {

	out.add ( item.read ? L"R" : L"-" ).add ( item.write ? L"W" : L"-" ).add ( item.execute ? L"X" : L"-" );

}

void ui::ida_join ( base::list < user_name >& list, uint64_t address, const wchar_t* text ) {

	if ( !list.empty ( ) && list.back ( ).address == address ) {

		base::writer joined;

		joined.add ( list.back ( ).text.get ( ) ).add ( L"\n" ).add ( text );
		list.back ( ).text.set ( joined.text ( ) );

		return;

	}

	user_name& made = list.emplace ( );

	made.address = address;
	made.text.set ( text [ 0 ] ? text : L" " );

}

void ui::ida_append ( base::list < user_name >& list, uint64_t address, const wchar_t* text ) {

	for ( user_name& item : list ) {

		if ( item.address != address )
			continue;

		if ( base::contains_folded ( item.text.get ( ), text ) )
			return;

		base::writer joined;

		joined.add ( item.text.get ( ) ).add ( L"\n" ).add ( text );
		item.text.set ( joined.text ( ) );

		return;

	}

	user_name& made = list.emplace ( );

	made.address = address;
	made.text.set ( text );

}

bool ui::app::ida_auto_comment ( const loader::idb::comment_entry& item, uint64_t delta ) const {

	if ( item.automatic )
		return true;

	uint64_t offset = 0;

	if ( !file.offset_of ( item.address + delta, offset ) || offset + 2 > file.size )
		return false;

	uint8_t first = file.byte ( offset );
	uint8_t second = file.byte ( offset + 1 );

	if ( first == 0xCC && base::same_text ( item.text.get ( ), L"Trap to Debugger" ) )
		return true;

	return first == 0xCD && second == 0x29 && base::same_text ( item.text.get ( ), L"Win8: RtlFailFast(ecx)" );

}

int32_t ui::app::enum_named ( const wchar_t* name ) const {

	for ( int32_t i = 0; i < enums.count ( ); i++ ) {

		if ( base::same_text ( enums [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return i;

	}

	return -1;

}

bool ui::app::enum_constant_text ( const wchar_t* type, int64_t value, wchar_t* out, int32_t room ) const {

	if ( enums.empty ( ) || !type || room < 2 )
		return false;

	wchar_t name [ 64 ];
	int32_t length = 0;

	for ( const wchar_t* at = type; *at && length < 63; ) {

		if ( base::starts_with ( at, 6, L"const " ) ) {

			at += 6;

			continue;

		}

		if ( base::starts_with ( at, 5, L"enum " ) ) {

			at += 5;

			continue;

		}

		if ( *at == L' ' || *at == L'*' || *at == L'&' )
			return false;

		name [ length++ ] = *at++;

	}

	name [ length ] = 0;

	int32_t index = enum_named ( name );

	if ( index < 0 )
		return false;

	const user_enum& item = enums [ static_cast < size_t > ( index ) ];
	uint64_t width_mask = item.width && item.width < 8 ? ( 1ull << ( item.width * 8 ) ) - 1 : ~0ull;
	uint64_t wanted = static_cast < uint64_t > ( value ) & width_mask;
	base::writer text;

	if ( !item.bitfield ) {

		for ( const user_constant& member : item.members ) {

			if ( ( member.value & width_mask ) == wanted ) {

				text.add ( member.name.get ( ) );

				break;

			}

		}

	} else {

		uint64_t rest = wanted;

		for ( const user_constant& member : item.members ) {

			uint64_t mask = member.mask ? member.mask : member.value;

			if ( member.value && ( rest & mask ) == member.value ) {

				if ( text.size ( ) )
					text.add ( L" | " );

				text.add ( member.name.get ( ) );
				rest &= ~member.value;

			}

		}

		if ( !text.size ( ) || rest ) {

			if ( !text.size ( ) )
				return false;

			text.add ( L" | 0x" ).hex ( rest );

		}

	}

	if ( !text.size ( ) || text.size ( ) >= room )
		return false;

	for ( int32_t i = 0; i <= text.size ( ); i++ )
		out [ i ] = text.text ( ) [ i ];

	return true;

}

int32_t ui::app::apply_ida_enums ( const loader::idb::database& data ) {

	int32_t added = 0;

	for ( const loader::idb::enum_entry& item : data.enums ) {

		if ( item.name.empty ( ) || enum_named ( item.name.get ( ) ) >= 0 )
			continue;

		user_enum& made = enums.emplace ( );

		made.name.set ( item.name.get ( ) );
		made.width = item.width;
		made.bitfield = item.bitfield;

		for ( const loader::idb::enum_member& member : item.members ) {

			user_constant& entry = made.members.emplace ( );

			entry.name.set ( member.name.get ( ) );
			entry.value = member.value;
			entry.mask = member.mask;

		}

		added++;

	}

	return added;

}

int32_t ui::app::apply_ida_types ( const loader::idb::database& data ) {

	int32_t added = 0;

	for ( const loader::idb::local_type& item : data.local_types ) {

		if ( item.name.empty ( ) )
			continue;

		bool known = false;

		for ( const user_type& entry : local_types )
			known = known || base::same_text ( entry.name.get ( ), item.name.get ( ) );

		if ( known )
			continue;

		user_type& made = local_types.emplace ( );

		made.ordinal = item.ordinal;
		made.name.set ( item.name.get ( ) );
		made.text.set ( item.declaration.empty ( ) ? item.name.get ( ) : item.declaration.get ( ) );
		added++;

	}

	return added;

}

int32_t ui::app::apply_ida_segments ( const loader::idb::database& data, uint64_t delta, int32_t& sections_added ) {

	int32_t noted = 0;
	bool raw = file.type == loader::format::RAW;
	uint64_t low = ~0ull;

	sections_added = 0;

	uint32_t bitness = 0;

	for ( const loader::idb::segment_entry& item : data.segments ) {

		low = item.start < low ? item.start : low;
		bitness = item.bitness > bitness ? item.bitness : bitness;

	}

	if ( raw && data.segments.count ( ) ) {

		if ( file.arch == loader::machine::UNKNOWN && base::same_text ( data.processor.get ( ), L"metapc" ) ) {

			loader::raw_options options;

			options.has_arch = true;
			options.arch = bitness >= 2 ? loader::machine::X64 : loader::machine::X86;
			options.bits = static_cast < uint8_t > ( bitness >= 2 ? 64 : ( bitness == 1 ? 32 : 16 ) );
			options.has_base = true;
			options.base = low;
			file.reload_raw ( options );

		}

		while ( file.sections.count ( ) > 1 )
			file.sections.remove_at ( static_cast < size_t > ( file.sections.count ( ) - 1 ) );

		file.sections [ 0 ].size = 0;
		file.sections [ 0 ].raw = 0;

	}

	for ( const loader::idb::segment_entry& item : data.segments ) {

		uint64_t start = item.start + delta;
		uint64_t end = item.end + delta;
		int32_t owner = raw ? -1 : file.section_at ( start );
		bool code = base::same_text ( item.kind.get ( ), L"CODE" ) || ( item.permissions & 1 );

		if ( end <= start )
			continue;

		if ( owner < 0 ) {

			loader::section made;
			int32_t length = 0;

			for ( const wchar_t* at = item.name.get ( ); *at && length < 31; at++ )
				made.name [ length++ ] = *at;

			made.name [ length ] = 0;
			made.address = start;
			made.size = end - start;
			made.type = code ? loader::kind::CODE : ( base::same_text ( item.kind.get ( ), L"BSS" ) ? loader::kind::EMPTY : loader::kind::DATA );
			made.read = ( item.permissions & 4 ) || !item.permissions;
			made.write = ( item.permissions & 2 ) != 0;
			made.execute = ( item.permissions & 1 ) != 0;

			if ( raw && item.start - low < file.size ) {

				made.offset = item.start - low;
				made.raw = base::min ( made.size, file.size - made.offset );

			}

			file.sections.push ( made );
			sections_added++;

			base::writer line;

			line.add ( L"; segment " ).add ( item.name.get ( ) ).add ( L" class " ).add ( item.kind.get ( ) ).add ( L" " );
			ida_permissions ( item.permissions, line );
			line.add ( raw ? L", from the IDA database" : L", created in IDA" );
			ida_append ( above, start, line.text ( ) );
			noted++;

			continue;

		}

		const loader::section& section = file.sections [ static_cast < size_t > ( owner ) ];
		base::writer theirs;
		base::writer ours;

		ida_permissions ( item.permissions, theirs );
		section_permissions ( section, ours );

		bool same_name = base::same_text ( section.name, item.name.get ( ) );
		bool same_start = section.address == start;
		bool same_permissions = !item.permissions || base::same_text ( theirs.text ( ), ours.text ( ) );
		bool same_class = item.kind.empty ( ) || ( code == ( section.type == loader::kind::CODE ) );

		if ( same_name && same_start && same_permissions && same_class )
			continue;

		base::writer line;

		line.add ( L"; segment " ).add ( item.name.get ( ) ).add ( L" class " ).add ( item.kind.get ( ) ).add ( L" " ).add ( theirs.text ( ) ).add ( L" (section " ).add ( section.name ).add ( L" " ).add ( ours.text ( ) ).add ( L")" );

		ida_append ( above, start, line.text ( ) );

		bool slot = false;

		for ( const loader::import& entry : file.imports )
			slot = slot || entry.slot == start;

		if ( !same_start && !slot && !user_text ( renamed, start ) && item.name.size ( ) )
			import_note ( renamed, start, item.name.get ( ) );

		noted++;

	}

	base::sort ( above.data ( ), above.count ( ), [ ] ( const user_name& a, const user_name& b ) { return a.address < b.address; } );

	return noted;

}

int32_t ui::app::apply_ida_tails ( const loader::idb::database& data, uint64_t delta ) {

	int32_t added = 0;

	for ( const loader::idb::tail_entry& item : data.tails ) {

		uint64_t start = item.start + delta;
		bool known = false;

		for ( const loader::chunk_hint& hint : file.chunk_hints )
			known = known || hint.start == start;

		if ( known || file.section_at ( start ) < 0 )
			continue;

		loader::chunk_hint& made = file.chunk_hints.emplace ( );

		made.start = start;
		made.end = item.end + delta;
		made.owner = item.owner + delta;
		added++;

	}

	return added;

}

int32_t ui::app::apply_ida_lines ( const loader::idb::database& data, uint64_t delta ) {

	int32_t added = 0;
	base::list < user_name > before;
	base::list < user_name > after;

	for ( const loader::idb::extra_line& item : data.extra )
		ida_join ( item.posterior ? after : before, item.address + delta, item.text.get ( ) );

	for ( const user_name& item : before ) {

		if ( file.section_at ( item.address ) < 0 )
			continue;

		ida_append ( above, item.address, item.text.get ( ) );
		added++;

	}

	for ( const user_name& item : after ) {

		if ( file.section_at ( item.address ) < 0 )
			continue;

		ida_append ( below, item.address, item.text.get ( ) );
		added++;

	}

	base::sort ( above.data ( ), above.count ( ), [ ] ( const user_name& a, const user_name& b ) { return a.address < b.address; } );
	base::sort ( below.data ( ), below.count ( ), [ ] ( const user_name& a, const user_name& b ) { return a.address < b.address; } );

	return added;

}

int32_t ui::app::apply_ida_database ( const loader::idb::database& data, const wchar_t* path ) {

	uint64_t delta = ida_delta ( file, data );
	base::list < uint64_t > slots;

	for ( const loader::import& item : file.imports )
		slots.push ( item.slot );

	base::sort ( slots.data ( ), slots.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	int32_t sections_added = 0;
	int32_t segments_noted = apply_ida_segments ( data, delta, sections_added );
	int32_t names_added = 0;
	int32_t automatic = 0;
	int32_t slot_names = 0;
	int32_t slot_renames = 0;

	for ( const loader::idb::name_entry& item : data.names ) {

		if ( item.automatic && loader::idb::function_starting ( data, item.address ) < 0 ) {

			automatic++;

			continue;

		}

		uint64_t address = item.address + delta;

		if ( ida_slot ( slots, address ) ) {

			if ( item.automatic || ida_slot_default ( file, address, item.text.get ( ) ) ) {

				slot_names++;

				continue;

			}

			slot_renames += import_note ( renamed, address, item.text.get ( ) ) ? 1 : 0;

			continue;

		}

		names_added += import_note ( renamed, address, item.text.get ( ) ) ? 1 : 0;

	}

	names_added += slot_renames;

	base::list < loader::idb::comment_entry > kept;
	int32_t auto_comments = 0;

	for ( const loader::idb::comment_entry& item : data.comments ) {

		if ( !ida_all_comments && ida_auto_comment ( item, delta ) ) {

			auto_comments++;

			continue;

		}

		loader::idb::comment_entry& copy = kept.emplace ( );

		copy.address = item.address;
		copy.repeatable = item.repeatable;
		copy.automatic = item.automatic;
		copy.text.set ( item.text.get ( ) );

	}

	base::list < user_name > merged;
	int32_t comments_added = 0;
	int32_t notes_added = 0;

	ida_merge ( kept, delta, merged );

	for ( const user_name& item : merged )
		comments_added += import_note ( comments, item.address, item.text.get ( ) ) ? 1 : 0;

	merged.clear ( );
	ida_merge ( data.function_comments, delta, merged );

	for ( const user_name& item : merged )
		notes_added += import_note ( notes, item.address, item.text.get ( ) ) ? 1 : 0;

	int32_t types_added = 0;
	int32_t types_refused = 0;

	for ( const loader::idb::prototype_entry& item : data.prototypes ) {

		decompiler::c_prototype parsed;
		base::writer problem;

		if ( !decompiler::parse_prototype ( item.text.get ( ), file.wide ( ), parsed, problem ) ) {

			types_refused++;

			continue;

		}

		types_added += import_note ( prototypes, item.address + delta, item.text.get ( ) ) ? 1 : 0;

	}

	int32_t structs_added = 0;

	for ( const loader::idb::struct_entry& item : data.structs ) {

		if ( item.name.empty ( ) || struct_named ( item.name.get ( ) ) >= 0 )
			continue;

		user_struct& made = structs.emplace ( );

		made.name.set ( item.name.get ( ) );

		for ( const loader::idb::member_entry& member : item.members ) {

			user_field& field = made.fields.emplace ( );

			field.offset = static_cast < int32_t > ( member.offset );
			field.size = static_cast < int32_t > ( member.size ? member.size : 1 );
			field.name.set ( member.name.empty ( ) ? L"field" : member.name.get ( ) );
			field.type.set ( member.type.empty ( ) ? L"char" : member.type.get ( ) );

		}

		structs_added++;

	}

	base::list < uint64_t > known;

	for ( const loader::symbol& item : file.functions )
		known.push ( item.address );

	base::sort ( known.data ( ), known.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	int32_t seeded = 0;

	for ( const loader::idb::function_entry& item : data.functions ) {

		uint64_t address = item.start + delta;

		if ( file.section_at ( address ) < 0 || ida_slot ( known, address ) )
			continue;

		loader::symbol& made = file.functions.emplace ( );

		made.address = address;
		made.type = loader::symbol_kind::DEBUG;
		seeded++;

	}

	int32_t placed = 0;

	for ( const loader::idb::segment_entry& item : data.segments )
		placed += file.section_at ( item.start + delta ) >= 0 ? 1 : 0;

	int32_t enums_added = apply_ida_enums ( data );
	int32_t locals_added = apply_ida_types ( data );
	int32_t tails_added = apply_ida_tails ( data, delta );
	int32_t lines_added = apply_ida_lines ( data, delta );
	int32_t total = names_added + comments_added + notes_added + types_added + structs_added + enums_added + locals_added + tails_added + lines_added + segments_noted;

	if ( total || seeded ) {

		names_revision++;
		annotation_revision++;
		code_cache.clear ( );
		refresh_filter ( panel::FUNCTIONS );
		refresh_filter ( panel::STRUCTS );
		changed ( );

	}

	if ( tails_added || sections_added )
		ida_reanalyze = true;

	base::writer line;

	line.add ( L"Imported from the IDA database " ).add ( path ).add ( L": " ).grouped ( static_cast < uint64_t > ( names_added ) ).add ( L" names, " ).grouped ( static_cast < uint64_t > ( comments_added ) ).add ( L" comments, " ).grouped ( static_cast < uint64_t > ( notes_added ) ).add ( L" function comments, " ).grouped ( static_cast < uint64_t > ( types_added ) ).add ( L" prototypes, " ).grouped ( static_cast < uint64_t > ( structs_added ) ).add ( L" structures, " ).number ( enums_added ).add ( L" enums, " ).grouped ( static_cast < uint64_t > ( locals_added ) ).add ( L" local types, " ).number ( tails_added ).add ( L" function tail chunks, " ).grouped ( static_cast < uint64_t > ( lines_added ) ).add ( L" extra line blocks, " ).number ( segments_noted ).add ( L" segment notes, " ).number ( sections_added ).add ( L" sections and " ).grouped ( static_cast < uint64_t > ( seeded ) ).add ( L" function starts." );
	log ( total || seeded ? log_kind::GOOD : log_kind::WARN, line.text ( ) );
	line.clear ( );
	line.add ( L"IDA database: " ).grouped ( static_cast < uint64_t > ( data.functions.count ( ) ) ).add ( L" functions, " ).number ( placed ).add ( L" of " ).number ( data.segments.count ( ) ).add ( L" segments land in this file's sections, " ).grouped ( static_cast < uint64_t > ( automatic ) ).add ( L" IDA auto names and " ).grouped ( static_cast < uint64_t > ( slot_names ) ).add ( L" import slot names left to Plumb, " ).number ( slot_renames ).add ( L" import slot names taken (user renames or names IDA resolved for ordinal imports), " ).grouped ( static_cast < uint64_t > ( auto_comments ) ).add ( ida_all_comments ? L" automatic comments kept, " : L" automatic type comments skipped, " ).number ( types_refused ).add ( L" prototypes Plumb couldn't parse." );

	if ( delta )
		line.add ( L" Rebased by 0x" ).hex ( delta ).add ( L"." );

	log ( log_kind::INFO, line.text ( ) );

	for ( const base::text& note : data.notes )
		log ( log_kind::INFO, note.get ( ) );

	return total;

}

void ui::app::list_ida_database ( const loader::idb::database& data ) {

	base::writer line;

	line.add ( L"The IDA database holds " ).grouped ( static_cast < uint64_t > ( data.functions.count ( ) ) ).add ( L" functions, " ).grouped ( static_cast < uint64_t > ( data.names.count ( ) ) ).add ( L" names, " ).grouped ( static_cast < uint64_t > ( data.comments.count ( ) ) ).add ( L" comments, " ).grouped ( static_cast < uint64_t > ( data.prototypes.count ( ) ) ).add ( L" prototypes and " ).number ( data.structs.count ( ) ).add ( L" structures." );
	log ( log_kind::INFO, line.text ( ) );

	int32_t shown = 0;
	int32_t at = 0;

	for ( const loader::idb::function_entry& item : data.functions ) {

		while ( at < data.names.count ( ) && data.names [ static_cast < size_t > ( at ) ].address < item.start )
			at++;

		if ( shown >= 24 )
			break;

		line.clear ( );
		line.add ( L"  0x" ).hex ( item.start ).add ( L"  " );

		if ( at < data.names.count ( ) && data.names [ static_cast < size_t > ( at ) ].address == item.start )
			line.add ( data.names [ static_cast < size_t > ( at ) ].text.get ( ) );
		else
			line.add ( L"sub_" ).hex ( item.start );

		log ( log_kind::INFO, line.text ( ) );
		shown++;

	}

	if ( data.functions.count ( ) > shown ) {

		line.clear ( );
		line.add ( L"  ... and " ).grouped ( static_cast < uint64_t > ( data.functions.count ( ) - shown ) ).add ( L" more." );
		log ( log_kind::INFO, line.text ( ) );

	}

}

bool ui::app::open_ida_database ( const wchar_t* path, loader::idb::database& data, base::writer& binary ) {

	base::writer problem;

	if ( !loader::idb::read_database ( path, data, problem ) ) {

		log ( log_kind::FAIL, base::writer ( ).add ( L"Couldn't read the IDA database " ).add ( path ).add ( L". " ).add ( problem.text ( ) ).text ( ) );

		return false;

	}

	base::writer report;

	if ( !loader::idb::find_input ( data, path, binary, report ) ) {

		log ( log_kind::WARN, base::writer ( ).add ( report.text ( ) ).add ( L" Put the binary next to " ).add ( path ).add ( L" and open the database again." ).text ( ) );
		list_ida_database ( data );

		return false;

	}

	log ( log_kind::INFO, report.text ( ) );

	return true;

}

int32_t ui::app::import_ida_database ( const wchar_t* path ) {

	if ( !file.loaded ( ) )
		return open_file ( path ) ? 1 : -1;

	loader::idb::database data;
	base::writer problem;

	if ( !loader::idb::read_database ( path, data, problem ) ) {

		log ( log_kind::FAIL, base::writer ( ).add ( L"Couldn't read the IDA database " ).add ( path ).add ( L". " ).add ( problem.text ( ) ).text ( ) );

		return -1;

	}

	if ( loader::idb::input_match ( data, file.path.get ( ) ) == 0 )
		log ( log_kind::WARN, base::writer ( ).add ( L"The open file differs from the one the IDA database " ).add ( path ).add ( L" was made from; names may land on the wrong code." ).text ( ) );

	wait_analysis ( );
	remember_undo ( );

	int32_t seeds = file.functions.count ( );

	ida_reanalyze = false;

	int32_t added = apply_ida_database ( data, path );

	if ( file.functions.count ( ) != seeds || ida_reanalyze )
		reanalyze ( );

	return added;

}
