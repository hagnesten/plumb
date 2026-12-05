#include "loader/unreal/objects/objects.h"
#include "loader/unreal/detect/detect.h"
#include "base/sort/sort.h"

bool loader::unreal_read ( const binary& file, uint64_t address, void* out, uint32_t count ) {

	uint64_t offset = 0;

	if ( !file.offset_of ( address, offset ) || offset + count > file.size )
		return false;

	uint8_t* target = static_cast < uint8_t* > ( out );

	for ( uint32_t i = 0; i < count; i++ )
		target [ i ] = file.data [ offset + i ];

	return true;

}

uint64_t loader::unreal_pointer ( const binary& file, uint64_t address ) {

	uint64_t value = 0;

	return unreal_read ( file, address, &value, 8 ) ? value : 0;

}

uint64_t loader::unreal_find_pool ( const binary& file ) {

	static const char pattern [ 16 ] = { 'B', 'y', 't', 'e', 'P', 'r', 'o', 'p', 'e', 'r', 't', 'y', 0, 0, 0, 0 };
	uint64_t block = 0;

	for ( const section& item : file.sections ) {

		if ( !item.raw || item.offset >= file.size || block )
			continue;

		uint64_t end = base::min ( item.offset + item.raw, file.size );

		for ( uint64_t at = item.offset; at + 20 <= end; at += 2 ) {

			const uint8_t* p = file.data + at;

			if ( p [ 2 ] != 'N' || p [ 3 ] != 'o' || p [ 4 ] != 'n' || p [ 5 ] != 'e' || ( ( p [ 0 ] | p [ 1 ] << 8 ) >> 6 ) != 4 || ( ( p [ 6 ] | p [ 7 ] << 8 ) >> 6 ) != 12 )
				continue;

			bool same = true;

			for ( int32_t k = 0; k < 12 && same; k++ )
				same = p [ 8 + k ] == static_cast < uint8_t > ( pattern [ k ] );

			if ( same && file.address_of ( at, block ) )
				break;

			block = 0;

		}

	}

	if ( !block )
		return 0;

	for ( const section& item : file.sections ) {

		if ( !item.raw || item.offset >= file.size )
			continue;

		uint64_t end = base::min ( item.offset + item.raw, file.size );

		for ( uint64_t at = ( item.offset + 7 ) & ~7ull; at + 8 <= end; at += 8 ) {

			uint64_t value = 0;

			for ( int32_t k = 0; k < 8; k++ )
				value |= static_cast < uint64_t > ( file.data [ at + static_cast < uint64_t > ( k ) ] ) << ( k * 8 );

			uint64_t slot = 0;

			if ( value != block || !file.address_of ( at, slot ) )
				continue;

			uint32_t current = 0;
			uint32_t cursor = 0;

			if ( unreal_read ( file, slot - 8, &current, 4 ) && unreal_read ( file, slot - 4, &cursor, 4 ) && current < 8192 && cursor <= 0x20000 )
				return slot - 0x10;

		}

	}

	return 0;

}

int32_t loader::unreal_walk_names ( const binary& file, uint64_t pool, int32_t limit, base::list < unreal_name >& out ) {

	out.clear ( );

	uint32_t current = 0;
	uint32_t cursor = 0;

	if ( !unreal_read ( file, pool + 8, &current, 4 ) || !unreal_read ( file, pool + 12, &cursor, 4 ) || current >= 8192 )
		return 0;

	for ( uint32_t b = 0; b <= current && out.count ( ) < limit; b++ ) {

		uint64_t block = unreal_pointer ( file, pool + 0x10 + b * 8ull );
		uint32_t end = b == current ? cursor : 0x20000;

		if ( !block )
			break;

		for ( uint32_t offset = 0; offset + 2 <= end && out.count ( ) < limit; ) {

			uint16_t header = 0;

			if ( !unreal_read ( file, block + offset, &header, 2 ) )
				break;

			uint32_t length = header >> 6;
			bool wide = ( header & 1 ) != 0;

			if ( !length )
				break;

			uint32_t bytes = wide ? length * 2 : length;
			wchar_t text [ 1100 ];
			uint8_t raw [ 2048 ];

			if ( bytes > 2046 || !unreal_read ( file, block + offset + 2, raw, bytes ) )
				break;

			for ( uint32_t k = 0; k < length && k < 1024; k++ )
				text [ k ] = wide ? static_cast < wchar_t > ( raw [ k * 2 ] | raw [ k * 2 + 1 ] << 8 ) : static_cast < wchar_t > ( raw [ k ] );

			text [ length < 1024 ? length : 1024 ] = 0;

			unreal_name& made = out.emplace ( );

			made.index = ( b << 16 ) | ( offset >> 1 );
			made.text.set ( text );
			offset += ( 2 + bytes + 1 ) & ~1u;

		}

	}

	return out.count ( );

}

const wchar_t* loader::unreal_name_of ( const base::list < unreal_name >& names, uint32_t index ) {

	int32_t low = 0;
	int32_t high = names.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint32_t value = names [ static_cast < size_t > ( middle ) ].index;

		if ( value == index )
			return names [ static_cast < size_t > ( middle ) ].text.get ( );

		if ( value < index )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

uint64_t loader::unreal_find_objects ( const binary& file ) {

	return unreal_object_array ( file );

}

int32_t loader::unreal_walk_objects ( const binary& file, uint64_t array, int32_t limit, base::list < unreal_object >& out ) {

	out.clear ( );

	uint64_t chunks = unreal_pointer ( file, array + 0x10 );
	int32_t maximum = 0;
	int32_t count = 0;

	if ( !chunks || !unreal_read ( file, array + 0x20, &maximum, 4 ) || !unreal_read ( file, array + 0x24, &count, 4 ) || count < 0 || count > maximum || maximum > 0x4000000 )
		return 0;

	for ( int32_t i = 0; i < count && out.count ( ) < limit; i++ ) {

		uint64_t chunk = unreal_pointer ( file, chunks + static_cast < uint64_t > ( i >> 16 ) * 8 );

		if ( !chunk )
			continue;

		uint64_t object = unreal_pointer ( file, chunk + static_cast < uint64_t > ( i & 0xFFFF ) * 0x18 );

		if ( !object )
			continue;

		uint64_t klass = unreal_pointer ( file, object + 0x10 );
		unreal_object& made = out.emplace ( );

		made.address = object;
		unreal_read ( file, object + 0x18, &made.name, 4 );

		if ( klass )
			unreal_read ( file, klass + 0x18, &made.class_name, 4 );

	}

	return out.count ( );

}

bool loader::unreal_dump_apply ( binary& file ) {

	if ( file.type != format::MINIDUMP )
		return false;

	uint64_t pool = unreal_find_pool ( file );

	if ( !pool )
		return false;

	base::list < unreal_name > names;
	base::list < unreal_object > objects;
	uint64_t array = unreal_find_objects ( file );

	unreal_walk_names ( file, pool, 4000000, names );

	if ( array )
		unreal_walk_objects ( file, array, 1000000, objects );

	auto label = [ & ] ( uint64_t address, const wchar_t* text ) {

		symbol& made = file.labels.emplace ( );

		made.name.set ( text );
		made.address = address;
		made.type = symbol_kind::DEBUG;

	};

	label ( pool, L"GNames" );

	if ( array )
		label ( array, L"GUObjectArray" );

	int32_t labelled = 0;

	for ( const unreal_object& item : objects ) {

		const wchar_t* name = unreal_name_of ( names, item.name );
		const wchar_t* klass = unreal_name_of ( names, item.class_name );

		if ( !name || labelled >= 200000 )
			continue;

		base::writer text;

		text.add ( klass ? klass : L"Object" ).add ( L":" ).add ( name );
		label ( item.address, text.text ( ) );
		labelled++;

	}

	base::sort ( file.labels.data ( ), file.labels.count ( ), [ ] ( const symbol& a, const symbol& b ) { return a.address < b.address; } );

	file.notes.push ( base::text ( base::writer ( ).add ( L"Unreal Engine process memory: " ).grouped ( static_cast < uint64_t > ( names.count ( ) ) ).add ( L" FName entries from GNames at 0x" ).hex ( pool ).add ( L", " ).grouped ( static_cast < uint64_t > ( objects.count ( ) ) ).add ( L" UObjects" ).add ( array ? L" from GUObjectArray." : L"; GUObjectArray wasn't located." ).text ( ) ) );

	return true;

}