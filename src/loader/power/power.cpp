#include "loader/power/power.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"
#include "base/writer/writer.h"

void loader::power_symbols ( binary& file, uint16_t machine ) {

	if ( machine == 20 )
		power_plt_names ( file );

	if ( machine == 20 || machine == 21 )
		power_table_labels ( file, machine == 21 );

}

void loader::power_relocate ( binary& file, bool wide ) {

	bool big = file.big_endian ( );
	uint64_t step = wide ? 24 : 12;
	uint64_t width = wide ? 8 : 4;
	uint8_t* bytes = const_cast < uint8_t* > ( file.data );

	auto read = [ & ] ( uint64_t at, uint64_t count ) {

		uint64_t value = 0;

		for ( uint64_t k = 0; k < count; k++ )
			value |= static_cast < uint64_t > ( file.data [ at + k ] ) << ( big ? ( count - 1 - k ) * 8 : k * 8 );

		return value;

	};

	for ( const section& item : file.sections ) {

		if ( !base::same_text ( item.name, L".rela.dyn" ) && !base::same_text ( item.name, L".rela.plt" ) )
			continue;

		if ( !item.raw || item.offset + item.raw > file.size )
			continue;

		for ( uint64_t at = item.offset; at + step <= item.offset + item.raw; at += step ) {

			uint64_t place = read ( at, width );
			uint64_t info = read ( at + width, width );
			uint64_t addend = read ( at + width * 2, width );
			uint32_t type = static_cast < uint32_t > ( wide ? info & 0xFFFFFFFFull : info & 0xFF );
			uint64_t offset = 0;

			if ( type != 22 || !file.offset_of ( place, offset ) || offset + width > file.size || read ( offset, width ) )
				continue;

			for ( uint64_t k = 0; k < width; k++ )
				bytes [ offset + k ] = static_cast < uint8_t > ( addend >> ( big ? ( width - 1 - k ) * 8 : k * 8 ) );

		}

	}

}

bool loader::power_has_symbol ( const binary& file, uint64_t address ) {

	for ( const symbol& item : file.functions ) {

		if ( item.address == address )
			return true;

	}

	return false;

}

void loader::power_plt_names ( binary& file ) {

	for ( const section& item : file.sections ) {

		if ( !base::same_text ( item.name, L".plt" ) || !item.execute || !item.size )
			continue;

		for ( const import& owned : file.imports ) {

			if ( owned.slot < item.address || owned.slot >= item.address + item.size || power_has_symbol ( file, owned.slot ) )
				continue;

			symbol& stub = file.functions.emplace ( );

			stub.name.set ( owned.name.get ( ) );
			stub.address = owned.slot;
			stub.type = symbol_kind::DEBUG;

		}

	}

}

int32_t loader::power_find ( const base::list < power_name >& sorted, uint64_t address ) {

	int32_t low = 0;
	int32_t high = sorted.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t value = sorted [ static_cast < size_t > ( middle ) ].address;

		if ( value == address )
			return middle;

		if ( value < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return -1;

}

void loader::power_table_labels ( binary& file, bool wide ) {

	base::list < power_name > sorted;

	for ( int32_t i = 0; i < file.functions.count ( ); i++ ) {

		power_name& made = sorted.emplace ( );

		made.address = file.functions [ static_cast < size_t > ( i ) ].address;
		made.index = i;
		made.function = true;

	}

	for ( int32_t i = 0; i < file.labels.count ( ); i++ ) {

		power_name& made = sorted.emplace ( );

		made.address = file.labels [ static_cast < size_t > ( i ) ].address;
		made.index = i;
		made.function = false;

	}

	if ( sorted.empty ( ) )
		return;

	base::sort ( sorted.data ( ), sorted.count ( ), [ ] ( const power_name& a, const power_name& b ) { return a.address < b.address; } );

	uint64_t step = wide ? 8 : 4;
	bool big = file.big_endian ( );
	base::list < symbol > made;

	for ( const section& item : file.sections ) {

		bool table = base::same_text ( item.name, L".toc" ) || base::same_text ( item.name, L".got" ) || base::same_text ( item.name, L".got2" );

		if ( !table || !item.raw || item.offset + item.raw > file.size )
			continue;

		for ( uint64_t at = 0; at + step <= item.raw; at += step ) {

			uint64_t slot = item.address + at;
			uint64_t value = 0;
			bool imported = false;

			for ( uint64_t k = 0; k < step; k++ )
				value |= static_cast < uint64_t > ( file.data [ item.offset + at + k ] ) << ( big ? ( step - 1 - k ) * 8 : k * 8 );

			for ( const import& owned : file.imports )
				imported = imported || owned.slot == slot;

			if ( imported || !value )
				continue;

			int32_t found = power_find ( sorted, value );

			if ( found < 0 )
				continue;

			const power_name& hit = sorted [ static_cast < size_t > ( found ) ];
			const symbol& named = hit.function ? file.functions [ static_cast < size_t > ( hit.index ) ] : file.labels [ static_cast < size_t > ( hit.index ) ];

			if ( !named.name.get ( ) || !named.name.get ( ) [ 0 ] )
				continue;

			base::writer text;

			text.add ( wide ? L"toc_" : L"got_" ).add ( named.name.get ( ) );

			symbol& entry = made.emplace ( );

			entry.name.set ( text.text ( ) );
			entry.address = slot;
			entry.type = symbol_kind::DEBUG;

		}

	}

	for ( symbol& entry : made )
		file.labels.push ( base::move ( entry ) );

}
