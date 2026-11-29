#include "ui/tools/analysis/debuginfo/debuginfo.h"
#include "loader/dwarf/parse/parse.h"
#include "decompiler/prototypes/prototypes.h"
#include "base/clock/clock.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

void ui::app::load_debug_info ( ) {

	debug_info.clear ( );
	debug_prototypes.clear ( );

	if ( !loader::dwarf::has_dwarf ( file ) )
		return;

	double started = base::seconds ( );

	if ( !loader::dwarf::parse ( file, debug_info ) || !debug_info.found ) {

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
