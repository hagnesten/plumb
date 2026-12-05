#include "ui/tools/analysis/debuginfo/debuginfo.h"
#include "loader/dwarf/parse/parse.h"
#include "decompiler/prototypes/prototypes.h"
#include "base/clock/clock.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "platform/files/files.h"

bool ui::debug_elf_section ( const loader::binary& file, const char* wanted, uint64_t& offset, uint64_t& size ) {

	const uint8_t* data = file.data;

	if ( file.size < 64 || data [ 0 ] != 0x7F || data [ 1 ] != 'E' || data [ 5 ] != 1 )
		return false;

	bool wide = data [ 4 ] == 2;
	auto u16 = [ & ] ( uint64_t at ) { return at + 2 <= file.size ? static_cast < uint64_t > ( data [ at ] | ( data [ at + 1 ] << 8 ) ) : 0ull; };
	auto u32 = [ & ] ( uint64_t at ) { return at + 4 <= file.size ? static_cast < uint64_t > ( data [ at ] ) | ( static_cast < uint64_t > ( data [ at + 1 ] ) << 8 ) | ( static_cast < uint64_t > ( data [ at + 2 ] ) << 16 ) | ( static_cast < uint64_t > ( data [ at + 3 ] ) << 24 ) : 0ull; };
	auto word = [ & ] ( uint64_t at ) { return wide ? u32 ( at ) | ( u32 ( at + 4 ) << 32 ) : u32 ( at ); };
	uint64_t table = word ( wide ? 40 : 32 );
	uint64_t entry = u16 ( wide ? 58 : 46 );
	uint64_t count = u16 ( wide ? 60 : 48 );
	uint64_t names = u16 ( wide ? 62 : 50 );

	if ( !table || entry < ( wide ? 64u : 40u ) || names >= count || table + count * entry > file.size )
		return false;

	uint64_t strings = word ( table + names * entry + ( wide ? 24 : 16 ) );
	int32_t length = base::text_length ( wanted );

	for ( uint64_t i = 0; i < count; i++ ) {

		uint64_t at = table + i * entry;
		uint64_t name = strings + u32 ( at );
		bool same = name + static_cast < uint64_t > ( length ) < file.size;

		for ( int32_t k = 0; same && k <= length; k++ )
			same = data [ name + static_cast < uint64_t > ( k ) ] == static_cast < uint8_t > ( wanted [ k ] );

		if ( !same )
			continue;

		offset = word ( at + ( wide ? 24 : 16 ) );
		size = word ( at + ( wide ? 32 : 20 ) );

		return offset + size <= file.size;

	}

	return false;

}

bool ui::try_debug_file ( const wchar_t* path, loader::binary& out ) {

	base::writer problem;

	if ( !platform::exists ( path ) || !out.open ( path, problem ) )
		return false;

	if ( loader::dwarf::has_dwarf ( out ) )
		return true;

	out.close ( );

	return false;

}

bool ui::find_debug_file ( const loader::binary& file, loader::binary& out, base::writer& found ) {

	uint64_t offset = 0;
	uint64_t size = 0;

	if ( debug_elf_section ( file, ".note.gnu.build-id", offset, size ) && size > 16 ) {

		uint32_t name_size = file.data [ offset ] | ( file.data [ offset + 1 ] << 8 );
		uint32_t desc_size = file.data [ offset + 4 ] | ( file.data [ offset + 5 ] << 8 );
		uint64_t desc = offset + 12 + ( ( name_size + 3 ) & ~3u );

		if ( desc_size >= 2 && desc + desc_size <= offset + size ) {

			base::writer path;

			path.add ( L"/usr/lib/debug/.build-id/" ).hex ( file.data [ desc ], 2 ).add ( L"/" );

			for ( uint32_t i = 1; i < desc_size; i++ )
				path.hex ( file.data [ desc + i ], 2 );

			path.add ( L".debug" );

			base::writer lower;

			for ( const wchar_t* p = path.text ( ); *p; p++ )
				lower.add ( *p >= L'A' && *p <= L'F' ? static_cast < wchar_t > ( *p + 32 ) : *p );

			if ( try_debug_file ( lower.text ( ), out ) ) {

				found.add ( lower.text ( ) );

				return true;

			}

		}

	}

	if ( !debug_elf_section ( file, ".gnu_debuglink", offset, size ) || !size )
		return false;

	wchar_t link [ 260 ] = { };

	for ( uint64_t i = 0; i < size && i < 259 && file.data [ offset + i ]; i++ )
		link [ i ] = static_cast < wchar_t > ( file.data [ offset + i ] );

	const wchar_t* path = file.path.get ( );
	int32_t cut = -1;

	for ( int32_t i = 0; path [ i ]; i++ ) {

		if ( path [ i ] == L'/' || path [ i ] == L'\\' )
			cut = i;

	}

	base::writer folder;

	for ( int32_t i = 0; i <= cut; i++ )
		folder.add ( path [ i ] );

	const wchar_t* tries [ 3 ] = { L"", L".debug/", L"" };

	for ( int32_t t = 0; t < 3; t++ ) {

		base::writer candidate;

		if ( t == 2 )
			candidate.add ( L"/usr/lib/debug" ).add ( folder.text ( ) ).add ( link );
		else
			candidate.add ( folder.text ( ) ).add ( tries [ t ] ).add ( link );

		if ( base::same_text ( candidate.text ( ), path ) )
			continue;

		if ( try_debug_file ( candidate.text ( ), out ) ) {

			found.add ( candidate.text ( ) );

			return true;

		}

	}

	return false;

}

void ui::app::load_debug_info ( ) {

	debug_info.clear ( );
	debug_prototypes.clear ( );
	load_declared ( );

	double started = base::seconds ( );
	loader::binary separate;
	base::writer separate_path;
	bool parsed = false;

	if ( loader::dwarf::has_dwarf ( file ) )
		parsed = loader::dwarf::parse ( file, debug_info );
	else if ( find_debug_file ( file, separate, separate_path ) ) {

		parsed = loader::dwarf::parse ( separate, debug_info );
		separate.close ( );

		if ( parsed )
			log ( log_kind::INFO, base::writer ( ).add ( L"Using separate debug info from " ).add ( separate_path.text ( ) ).text ( ) );

	} else
		return;

	if ( !parsed || !debug_info.found ) {

		log ( log_kind::WARN, L"The file has DWARF debug info, but Plumb couldn't read it." );

		return;

	}

	int32_t typed = 0;

	for ( const loader::dwarf::function& item : debug_info.functions ) {

		if ( !item.start || item.inlined || item.name.empty ( ) )
			continue;

		base::writer text;

		text.add ( item.returns.empty ( ) ? L"void" : item.returns.get ( ) ).add ( L" " ).add ( item.name.get ( ) ).add ( L"(" );

		for ( int32_t i = 0; i < item.parameters.count ( ); i++ ) {

			const loader::dwarf::variable& param = item.parameters [ static_cast < size_t > ( i ) ];

			if ( i )
				text.add ( L", " );

			text.add ( param.type.empty ( ) ? L"__int64" : param.type.get ( ) );

			if ( !param.name.empty ( ) )
				text.add ( L" " ).add ( param.name.get ( ) );

		}

		if ( item.variadic )
			text.add ( item.parameters.empty ( ) ? L"..." : L", ..." );

		text.add ( L")" );

		decompiler::c_prototype parsed;
		base::writer problem;

		if ( !decompiler::parse_prototype ( text.text ( ), file.wide ( ), parsed, problem ) )
			continue;

		user_name& entry = debug_prototypes.emplace ( );

		entry.address = item.start;
		entry.text.set ( text.text ( ) );
		typed++;

	}

	base::sort ( debug_prototypes.data ( ), debug_prototypes.count ( ), [ ] ( const user_name& a, const user_name& b ) { return a.address < b.address; } );

	int32_t added = 0;

	for ( const loader::dwarf::type_record& record : debug_info.types ) {

		if ( record.name.empty ( ) || record.members.empty ( ) || ( record.type != loader::dwarf::record_kind::STRUCT && record.type != loader::dwarf::record_kind::CLASS && record.type != loader::dwarf::record_kind::UNION ) )
			continue;

		bool exists = false;

		for ( const user_struct& item : structs )
			exists = exists || base::same_text ( item.name.get ( ), record.name.get ( ) );

		if ( exists )
			continue;

		user_struct& made = structs.emplace ( );

		made.name.set ( record.name.get ( ) );

		for ( int32_t i = 0; i < record.members.count ( ); i++ ) {

			const loader::dwarf::member& part = record.members [ static_cast < size_t > ( i ) ];

			if ( part.bit_size && !made.fields.empty ( ) && static_cast < uint64_t > ( made.fields.back ( ).offset ) == part.offset )
				continue;

			uint64_t next = record.size;

			for ( int32_t k = i + 1; k < record.members.count ( ) && record.type != loader::dwarf::record_kind::UNION; k++ ) {

				if ( record.members [ static_cast < size_t > ( k ) ].offset > part.offset ) {

					next = record.members [ static_cast < size_t > ( k ) ].offset;

					break;

				}

			}

			user_field& field = made.fields.emplace ( );

			field.offset = static_cast < int32_t > ( part.offset );
			field.size = static_cast < int32_t > ( next > part.offset ? next - part.offset : 1 );
			field.name.set ( part.name.empty ( ) ? L"field" : part.name.get ( ) );
			field.type.set ( part.type.empty ( ) ? L"char" : part.type.get ( ) );

		}

		added++;

	}

	if ( added )
		refresh_filter ( panel::STRUCTS );

	log ( log_kind::GOOD, base::writer ( ).add ( L"Read DWARF debug info in " ).fixed ( ( base::seconds ( ) - started ) * 1000.0, 1 ).add ( L" ms: " ).grouped ( static_cast < uint64_t > ( typed ) ).add ( L" typed functions, " ).grouped ( static_cast < uint64_t > ( added ) ).add ( L" structures, " ).grouped ( static_cast < uint64_t > ( debug_info.lines.count ( ) ) ).add ( L" source lines" ).text ( ) );

}

void ui::app::load_declared ( ) {

	if ( file.prototypes.empty ( ) && file.records.empty ( ) )
		return;

	auto before = [ ] ( const wchar_t* x, const wchar_t* y ) {

		while ( *x && *x == *y ) {

			x++;
			y++;

		}

		return *x < *y;

	};

	for ( const loader::declared_prototype& item : file.prototypes ) {

		decompiler::c_prototype parsed;
		base::writer problem;

		if ( !decompiler::parse_prototype ( item.text.get ( ), file.wide ( ), parsed, problem ) )
			continue;

		user_name& entry = debug_prototypes.emplace ( );

		entry.address = item.address;
		entry.text.set ( item.text.get ( ) );

	}

	base::sort ( debug_prototypes.data ( ), debug_prototypes.count ( ), [ ] ( const user_name& a, const user_name& b ) { return a.address < b.address; } );

	base::list < const wchar_t* > known;

	for ( const user_struct& item : structs )
		known.push ( item.name.get ( ) );

	base::sort ( known.data ( ), known.count ( ), before );

	int32_t added = 0;
	int32_t existing = known.count ( );
	base::list < bool > fresh;

	for ( const loader::declared_record& record : file.records ) {

		int32_t low = 0;
		int32_t high = existing - 1;
		bool exists = false;

		while ( low <= high && !exists ) {

			int32_t middle = ( low + high ) / 2;
			const wchar_t* value = known [ static_cast < size_t > ( middle ) ];

			exists = base::same_text ( value, record.name.get ( ) );

			if ( before ( value, record.name.get ( ) ) )
				low = middle + 1;
			else
				high = middle - 1;

		}

		fresh.push ( !exists );

	}

	for ( int32_t i = 0; i < file.records.count ( ); i++ ) {

		const loader::declared_record& record = file.records [ static_cast < size_t > ( i ) ];

		if ( !fresh [ static_cast < size_t > ( i ) ] )
			continue;

		user_struct& made = structs.emplace ( );

		made.name.set ( record.name.get ( ) );

		for ( const loader::declared_field& part : record.fields ) {

			user_field& field = made.fields.emplace ( );

			field.offset = part.offset;
			field.size = part.size;
			field.name.set ( part.name.get ( ) );
			field.type.set ( part.type.get ( ) );

		}

		added++;

	}

	if ( added )
		refresh_filter ( panel::STRUCTS );

	log ( log_kind::GOOD, base::writer ( ).add ( L"Applied " ).grouped ( static_cast < uint64_t > ( debug_prototypes.count ( ) ) ).add ( L" IL2CPP prototypes and " ).grouped ( static_cast < uint64_t > ( added ) ).add ( L" class structures" ).text ( ) );

}

const wchar_t* ui::app::debug_prototype ( uint64_t function ) const {

	int32_t low = 0;
	int32_t high = debug_prototypes.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t value = debug_prototypes [ static_cast < size_t > ( middle ) ].address;

		if ( value == function )
			return debug_prototypes [ static_cast < size_t > ( middle ) ].text.get ( );

		if ( value < function )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

bool ui::app::source_line ( uint64_t address, base::writer& out ) const {

	if ( debug_info.lines.empty ( ) )
		return false;

	const loader::dwarf::line_row* row = loader::dwarf::find_line ( debug_info, address );

	if ( !row || !row->line )
		return false;

	const wchar_t* path = loader::dwarf::file_name ( debug_info, row->file );
	const wchar_t* leaf = path ? path : L"?";

	for ( const wchar_t* p = leaf; *p; p++ ) {

		if ( *p == L'/' || *p == L'\\' )
			leaf = p + 1;

	}

	out.add ( leaf ).add ( L":" ).number ( row->line );

	return true;

}