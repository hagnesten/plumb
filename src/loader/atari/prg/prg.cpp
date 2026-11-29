#include "loader/atari/prg/prg.h"
#include "loader/firmware/images/images.h"

bool loader::prg_parse ( binary& file ) {

	const uint8_t* data = file.data;
	uint64_t size = file.size;

	if ( size < prg_header || image_big16 ( data, size, 0 ) != 0x601A )
		return false;

	uint64_t text = image_big32 ( data, size, 2 );
	uint64_t initialized = image_big32 ( data, size, 6 );
	uint64_t zeroed = image_big32 ( data, size, 10 );
	uint64_t symbols = image_big32 ( data, size, 14 );
	uint32_t absolute = image_big16 ( data, size, 26 );

	if ( !text || prg_header + text + initialized + symbols > size || text > size || initialized > size || zeroed > 0x10000000 || image_big32 ( data, size, 18 ) )
		return false;

	base::list < uint8_t > image;

	image.resize ( static_cast < size_t > ( text + initialized ) );

	for ( uint64_t k = 0; k < text + initialized; k++ )
		image [ static_cast < size_t > ( k ) ] = data [ prg_header + k ];

	uint64_t fixups = prg_header + text + initialized + symbols;
	int32_t applied = 0;

	if ( !absolute && fixups + 4 <= size ) {

		uint64_t offset = image_big32 ( data, size, fixups );
		uint64_t at = fixups + 4;

		if ( offset ) {

			for ( int32_t guard = 0; guard < 1000000; guard++ ) {

				if ( offset + 4 <= image.size ( ) ) {

					uint32_t value = image_big32 ( image.data ( ), image.size ( ), offset ) + static_cast < uint32_t > ( prg_base );

					image [ static_cast < size_t > ( offset ) ] = static_cast < uint8_t > ( value >> 24 );
					image [ static_cast < size_t > ( offset + 1 ) ] = static_cast < uint8_t > ( value >> 16 );
					image [ static_cast < size_t > ( offset + 2 ) ] = static_cast < uint8_t > ( value >> 8 );
					image [ static_cast < size_t > ( offset + 3 ) ] = static_cast < uint8_t > ( value );
					applied++;

				}

				bool done = false;

				while ( at < size ) {

					uint8_t step = data [ at++ ];

					if ( !step ) {

						done = true;

						break;

					}

					if ( step == 1 ) {

						offset += 254;

						continue;

					}

					offset += step;

					break;

				}

				if ( done || at >= size )
					break;

			}

		}

	}

	base::list < symbol > found;

	for ( uint64_t k = 0; k + 14 <= symbols; k += 14 ) {

		uint64_t at = prg_header + text + initialized + k;
		uint32_t type = image_big16 ( data, size, at + 8 );
		uint32_t value = image_big32 ( data, size, at + 10 );
		wchar_t name [ 24 ];
		int32_t length = 0;

		for ( int32_t c = 0; c < 8 && data [ at + c ]; c++ )
			name [ length++ ] = static_cast < wchar_t > ( data [ at + c ] );

		if ( ( type & 0x0048 ) == 0x0048 && k + 28 <= symbols ) {

			for ( int32_t c = 0; c < 14 && data [ at + 14 + c ] && length < 23; c++ )
				name [ length++ ] = static_cast < wchar_t > ( data [ at + 14 + c ] );

			k += 14;

		}

		name [ length ] = 0;

		if ( !length )
			continue;

		symbol& item = found.emplace ( );

		item.name.set ( name );
		item.address = prg_base + value;
		item.type = ( type & 0x0200 ) ? symbol_kind::EXPORT : symbol_kind::DEBUG;

	}

	image_reset ( file, format::ATARI_PRG, machine::M68K );
	file.owned = base::move ( image );
	file.data = file.owned.data ( );
	file.size = file.owned.size ( );
	file.base = prg_base;
	file.code_bits = 1;
	file.entry = prg_base;

	image_section ( file, L"PRG", prg_base, 0, 0, 0, kind::HEADER );
	image_section ( file, L"text", prg_base, 0, text, text, kind::CODE );

	if ( initialized )
		image_section ( file, L"data", prg_base + text, text, initialized, initialized, kind::DATA );

	if ( zeroed )
		image_section ( file, L"bss", prg_base + text + initialized, 0, zeroed, 0, kind::EMPTY );

	image_symbol ( file, L"start", prg_base, true );

	for ( const symbol& item : found ) {

		if ( item.type == symbol_kind::EXPORT )
			image_symbol ( file, item.name.get ( ), item.address, false );
		else
			file.labels.push ( item );

	}

	return applied >= 0;

}
