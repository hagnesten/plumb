#include "loader/amiga/hunk/hunk.h"
#include "loader/firmware/images/images.h"

bool loader::hunk_sizes ( const uint8_t* data, uint64_t size, uint64_t& at, hunk_layout& layout ) {

	for ( int32_t guard = 0; guard < 64; guard++ ) {

		uint32_t names = image_big32 ( data, size, at );

		at += 4;

		if ( !names )
			break;

		at += static_cast < uint64_t > ( names ) * 4;

		if ( at > size )
			return false;

	}

	uint32_t table = image_big32 ( data, size, at );
	uint32_t first = image_big32 ( data, size, at + 4 );
	uint32_t last = image_big32 ( data, size, at + 8 );

	at += 12;

	if ( last < first || last - first + 1 > hunk_limit || table < last - first + 1 || at > size )
		return false;

	layout.count = last - first + 1;
	layout.first = first;

	uint64_t cursor = hunk_base;
	uint64_t image = 0;

	for ( uint32_t i = 0; i < layout.count; i++ ) {

		if ( at + 4 > size )
			return false;

		uint32_t value = image_big32 ( data, size, at );

		at += 4;

		if ( ( value >> 30 ) == 3 )
			at += 4;

		layout.length [ i ] = static_cast < uint64_t > ( value & 0x3FFFFFFF ) * 4;
		layout.address [ i ] = cursor;
		layout.image [ i ] = image;
		cursor = ( cursor + layout.length [ i ] + 7 ) & ~7ull;
		image += layout.length [ i ];

		if ( layout.length [ i ] > size * 64 + 0x100000 )
			return false;

	}

	return at <= size;

}

bool loader::hunk_relocate ( base::list < uint8_t >& image, const hunk_layout& layout, uint32_t target, uint32_t from, uint64_t offset ) {

	if ( target >= layout.count || from >= layout.count || offset + 4 > layout.length [ from ] )
		return false;

	uint64_t at = layout.image [ from ] + offset;

	if ( at + 4 > image.size ( ) )
		return false;

	uint32_t value = image_big32 ( image.data ( ), image.size ( ), at ) + static_cast < uint32_t > ( layout.address [ target ] );

	image [ static_cast < size_t > ( at ) ] = static_cast < uint8_t > ( value >> 24 );
	image [ static_cast < size_t > ( at + 1 ) ] = static_cast < uint8_t > ( value >> 16 );
	image [ static_cast < size_t > ( at + 2 ) ] = static_cast < uint8_t > ( value >> 8 );
	image [ static_cast < size_t > ( at + 3 ) ] = static_cast < uint8_t > ( value );

	return true;

}

bool loader::hunk_parse ( binary& file ) {

	const uint8_t* data = file.data;
	uint64_t size = file.size;
	uint64_t at = 4;
	hunk_layout* layout = new hunk_layout ( );

	if ( size < 32 || image_big32 ( data, size, 0 ) != hunk_header || !hunk_sizes ( data, size, at, *layout ) ) {

		delete layout;

		return false;

	}

	uint64_t total = layout->image [ layout->count - 1 ] + layout->length [ layout->count - 1 ];
	base::list < uint8_t > image;
	base::list < symbol > found;
	uint32_t index = 0;
	bool broken = false;

	image.resize ( static_cast < size_t > ( total ) );

	for ( size_t k = 0; k < image.size ( ); k++ )
		image [ k ] = 0;

	while ( at + 4 <= size && index < layout->count && !broken ) {

		uint32_t type = image_big32 ( data, size, at ) & 0x3FFFFFFF;

		at += 4;

		switch ( type ) {

			case hunk_code:
			case hunk_data:
			case hunk_bss: {

				uint64_t length = static_cast < uint64_t > ( image_big32 ( data, size, at ) ) * 4;

				at += 4;
				layout->type [ index ] = type;

				if ( type == hunk_bss )
					break;

				for ( uint64_t k = 0; k < length && k < layout->length [ index ] && at + k < size; k++ )
					image [ static_cast < size_t > ( layout->image [ index ] + k ) ] = data [ at + k ];

				at += length;

				break;

			}

			case hunk_reloc32:
			case hunk_relreloc32:

				for ( int32_t guard = 0; guard < 4096; guard++ ) {

					uint32_t count = image_big32 ( data, size, at );

					if ( !count ) {

						at += 4;

						break;

					}

					uint32_t target = image_big32 ( data, size, at + 4 ) - layout->first;

					at += 8;

					for ( uint32_t k = 0; k < count && at + 4 <= size; k++, at += 4 ) {

						if ( type == hunk_reloc32 )
							hunk_relocate ( image, *layout, target, index, image_big32 ( data, size, at ) );

					}

					if ( at > size )
						broken = true;

				}

				break;

			case hunk_reloc32short:
			case hunk_drel32: {

				uint64_t begin = at;

				for ( int32_t guard = 0; guard < 4096; guard++ ) {

					uint32_t count = image_big16 ( data, size, at );

					at += 2;

					if ( !count )
						break;

					uint32_t target = image_big16 ( data, size, at ) - layout->first;

					at += 2;

					for ( uint32_t k = 0; k < count && at + 2 <= size; k++, at += 2 )
						hunk_relocate ( image, *layout, target, index, image_big16 ( data, size, at ) );

				}

				if ( ( at - begin ) & 2 )
					at += 2;

				break;

			}

			case hunk_symbol:

				for ( int32_t guard = 0; guard < 100000; guard++ ) {

					uint32_t longs = image_big32 ( data, size, at ) & 0x00FFFFFF;

					at += 4;

					if ( !longs || at + longs * 4 + 4 > size )
						break;

					wchar_t name [ 128 ];
					int32_t length = 0;

					for ( uint32_t k = 0; k < longs * 4 && length < 127; k++ ) {

						uint8_t c = data [ at + k ];

						if ( !c )
							break;

						name [ length++ ] = static_cast < wchar_t > ( c );

					}

					name [ length ] = 0;
					at += longs * 4;

					symbol& item = found.emplace ( );

					item.name.set ( name );
					item.address = layout->address [ index ] + image_big32 ( data, size, at );
					item.type = layout->type [ index ] == hunk_code ? symbol_kind::EXPORT : symbol_kind::DEBUG;
					at += 4;

				}

				break;

			case hunk_debug:
			case 0x3E8:
				at += static_cast < uint64_t > ( image_big32 ( data, size, at ) ) * 4 + 4;
				break;

			case hunk_end:
				index++;
				break;

			default:
				broken = true;
				break;

		}

	}

	if ( !index ) {

		delete layout;

		return false;

	}

	image_reset ( file, format::AMIGA_HUNK, machine::M68K );
	file.owned = base::move ( image );
	file.data = file.owned.data ( );
	file.size = file.owned.size ( );
	file.base = hunk_base;

	image_section ( file, L"HUNK", hunk_base, 0, 0, 0, kind::HEADER );

	for ( uint32_t i = 0; i < layout->count; i++ ) {

		base::writer name;
		uint32_t type = layout->type [ i ];

		name.add ( type == hunk_code ? L"code_" : ( type == hunk_bss ? L"bss_" : L"data_" ) ).number ( static_cast < int64_t > ( i ) );

		if ( type == hunk_bss )
			image_section ( file, name.text ( ), layout->address [ i ], 0, layout->length [ i ], 0, kind::EMPTY );
		else
			image_section ( file, name.text ( ), layout->address [ i ], layout->image [ i ], layout->length [ i ], layout->length [ i ], type == hunk_code ? kind::CODE : kind::DATA );

		if ( type == hunk_code && !file.entry )
			file.entry = layout->address [ i ];

	}

	image_symbol ( file, L"start", file.entry, true );

	for ( const symbol& item : found ) {

		if ( item.type == symbol_kind::EXPORT )
			image_symbol ( file, item.name.get ( ), item.address, false );
		else
			file.labels.push ( item );

	}

	delete layout;

	return true;

}
