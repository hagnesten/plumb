#include "loader/crash/splice/splice.h"
#include "loader/symbols/symbols.h"
#include "base/sort/sort.h"

void loader::crash_gaps ( const binary& file, uint64_t address, uint64_t size, base::list < crash_range >& out ) {

	uint64_t cursor = address;
	uint64_t end = address + size;

	if ( end < address )
		end = ~0ull;

	while ( cursor < end ) {

		uint64_t covered_to = cursor;
		uint64_t next_start = end;

		for ( int32_t i = 1; i < file.sections.count ( ); i++ ) {

			const section& item = file.sections [ static_cast < size_t > ( i ) ];

			if ( !item.raw )
				continue;

			if ( cursor >= item.address && cursor - item.address < item.raw )
				covered_to = base::max ( covered_to, item.address + item.raw );
			else if ( item.address > cursor && item.address < next_start )
				next_start = item.address;

		}

		if ( covered_to > cursor ) {

			cursor = covered_to;

			continue;

		}

		crash_range& gap = out.emplace ( );

		gap.address = cursor;
		gap.size = next_start - cursor;
		cursor = next_start;

	}

}

bool loader::crash_splice ( binary& file, base::list < crash_piece >& pieces ) {

	uint64_t extra = 0;

	for ( const crash_piece& item : pieces )
		extra += item.bytes.size ( );

	if ( !extra || file.size + extra > crash_splice_limit )
		return false;

	uint64_t start = file.size;
	bool own = file.data == file.owned.data ( ) && !file.owned.empty ( );

	if ( !own ) {

		base::list < uint8_t > copy;

		copy.resize ( static_cast < size_t > ( file.size + extra ) );

		for ( uint64_t i = 0; i < file.size; i++ )
			copy [ static_cast < size_t > ( i ) ] = file.data [ i ];

		file.owned = base::move ( copy );

	} else
		file.owned.resize ( static_cast < size_t > ( file.size + extra ) );

	uint64_t cursor = start;

	for ( const crash_piece& item : pieces ) {

		if ( item.bytes.empty ( ) )
			continue;

		for ( size_t i = 0; i < item.bytes.size ( ); i++ )
			file.owned [ static_cast < size_t > ( cursor + i ) ] = item.bytes [ i ];

		section& made = file.sections.emplace ( );

		crash_section_name ( made, item.name );
		made.address = item.address;
		made.size = item.bytes.size ( );
		made.raw = item.bytes.size ( );
		made.offset = cursor;
		made.type = item.type;
		made.read = item.read;
		made.write = item.write;
		made.execute = item.execute;
		cursor += item.bytes.size ( );

	}

	file.data = file.owned.data ( );
	file.size = cursor;

	for ( const crash_piece& item : pieces )
		crash_trim_empty ( file, item.address, item.bytes.size ( ) );

	crash_sort_sections ( file );

	return true;

}

void loader::crash_trim_empty ( binary& file, uint64_t address, uint64_t size ) {

	uint64_t end = address + size;

	for ( int32_t i = 1; i < file.sections.count ( ); i++ ) {

		section& item = file.sections [ static_cast < size_t > ( i ) ];

		if ( item.raw || !item.size )
			continue;

		uint64_t low = item.address;
		uint64_t high = item.address + item.size;

		if ( end <= low || address >= high )
			continue;

		if ( address <= low && end >= high ) {

			item.size = 0;

			continue;

		}

		if ( address <= low ) {

			item.address = end;
			item.size = high - end;

			continue;

		}

		item.size = address - low;

		if ( end < high ) {

			section tail = item;

			tail.address = end;
			tail.size = high - end;
			file.sections.push ( tail );

		}

	}

	int32_t kept = 1;

	for ( int32_t i = 1; i < file.sections.count ( ); i++ ) {

		if ( !file.sections [ static_cast < size_t > ( i ) ].size && !file.sections [ static_cast < size_t > ( i ) ].raw )
			continue;

		if ( kept != i )
			file.sections [ static_cast < size_t > ( kept ) ] = file.sections [ static_cast < size_t > ( i ) ];

		kept++;

	}

	file.sections.resize ( static_cast < size_t > ( kept ) );

}

bool loader::crash_module_file ( const binary& file, const crash_module& module, base::writer& out ) {

	const wchar_t* folder_end = base_name ( file.path.get ( ) );
	base::writer folder;

	for ( const wchar_t* at = file.path.get ( ); at < folder_end; at++ )
		folder.add ( *at );

	out.clear ( );
	out.add ( folder.text ( ) ).add ( module.name.get ( ) );

	if ( !module.name.empty ( ) && exists ( out.text ( ) ) )
		return true;

	const wchar_t* original = module.path.get ( );

	if ( original [ 0 ] ) {

		out.clear ( );
		out.add ( folder.text ( ) ).add ( original [ 0 ] == L'/' ? original + 1 : original );

		if ( original [ 0 ] == L'/' && exists ( out.text ( ) ) )
			return true;

		out.clear ( );
		out.add ( original );

		if ( exists ( out.text ( ) ) )
			return true;

	}

	out.clear ( );

	return false;

}

void loader::crash_unique_functions ( binary& file ) {

	base::sort ( file.functions.data ( ), file.functions.count ( ), [ ] ( const symbol& a, const symbol& b ) { return a.address < b.address; } );

	int32_t kept = 0;

	for ( int32_t i = 0; i < file.functions.count ( ); i++ ) {

		symbol& item = file.functions [ static_cast < size_t > ( i ) ];

		if ( kept && file.functions [ static_cast < size_t > ( kept - 1 ) ].address == item.address ) {

			symbol& held = file.functions [ static_cast < size_t > ( kept - 1 ) ];

			if ( item.type == symbol_kind::ENTRY )
				held.type = symbol_kind::ENTRY;

			if ( held.name.empty ( ) )
				held.name = base::move ( item.name );

			continue;

		}

		if ( kept != i )
			file.functions [ static_cast < size_t > ( kept ) ] = base::move ( item );

		kept++;

	}

	file.functions.resize ( static_cast < size_t > ( kept ) );

	if ( !file.mappings.empty ( ) )
		base::sort ( file.mappings.data ( ), file.mappings.count ( ), [ ] ( const mapping& a, const mapping& b ) { return a.address < b.address; } );

}

bool loader::crash_code_at ( const binary& file, uint64_t address ) {

	int32_t owner = file.section_at ( address );

	return owner > 0 && file.sections [ static_cast < size_t > ( owner ) ].type == kind::CODE && file.sections [ static_cast < size_t > ( owner ) ].raw;

}

void loader::crash_add_symbol ( binary& file, const wchar_t* name, uint64_t address, bool code ) {

	if ( !name || !name [ 0 ] || !address )
		return;

	if ( code && crash_code_at ( file, address ) ) {

		symbol& item = file.functions.emplace ( );

		item.name.set ( name );
		item.address = address;
		item.type = symbol_kind::EXPORT;

		return;

	}

	crash_add_label ( file, name, address );

}
