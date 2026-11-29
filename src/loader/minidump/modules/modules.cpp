#include "loader/minidump/modules/modules.h"

bool loader::minidump_read_codeview ( const minidump_reader& r, uint32_t size, uint32_t at, crash_module& item ) {

	if ( size < 24 || !r.fits ( at, size ) || r.u32 ( at ) != 0x53445352u )
		return false;

	for ( int32_t g = 0; g < 16; g++ )
		item.guid [ g ] = r.u8 ( static_cast < uint64_t > ( at ) + 4 + static_cast < uint64_t > ( g ) );

	item.age = r.u32 ( static_cast < uint64_t > ( at ) + 20 );

	wchar_t buffer [ 260 ];
	int32_t length = 0;

	for ( uint64_t p = static_cast < uint64_t > ( at ) + 24; p < static_cast < uint64_t > ( at ) + size && length < 259; p++ ) {

		uint8_t c = r.u8 ( p );

		if ( !c )
			break;

		buffer [ length++ ] = static_cast < wchar_t > ( c );

	}

	buffer [ length ] = 0;
	item.pdb.set ( buffer );
	item.codeview = true;

	return true;

}

void loader::minidump_read_modules ( const minidump_reader& r, crash_image& image ) {

	const minidump_stream* list = r.find ( minidump_module_list );

	if ( !list || list->size < 4 )
		return;

	uint32_t count = r.u32 ( list->at );

	for ( uint32_t i = 0; i < count && i < 65536; i++ ) {

		uint64_t at = static_cast < uint64_t > ( list->at ) + 4 + static_cast < uint64_t > ( i ) * 108;

		if ( at + 108 > static_cast < uint64_t > ( list->at ) + list->size || !r.fits ( at, 108 ) )
			break;

		crash_module& item = image.modules.emplace ( );

		item.base = r.u64 ( at );
		item.size = r.u32 ( at + 8 );
		item.checksum = r.u32 ( at + 12 );
		item.stamp = r.u32 ( at + 16 );
		r.text ( r.u32 ( at + 20 ), item.path );
		item.name.set ( crash_base_name ( item.path.get ( ) ) );

		if ( r.u32 ( at + 24 ) == 0xFEEF04BDu ) {

			item.version_high = r.u32 ( at + 32 );
			item.version_low = r.u32 ( at + 36 );

		}

		minidump_read_codeview ( r, r.u32 ( at + 76 ), r.u32 ( at + 80 ), item );

	}

}

void loader::minidump_read_unloaded ( const minidump_reader& r, crash_image& image ) {

	const minidump_stream* list = r.find ( minidump_unloaded_list );

	if ( !list || list->size < 12 )
		return;

	uint32_t header = r.u32 ( list->at );
	uint32_t step = r.u32 ( static_cast < uint64_t > ( list->at ) + 4 );
	uint32_t count = r.u32 ( static_cast < uint64_t > ( list->at ) + 8 );

	if ( header < 12 || step < 24 )
		return;

	for ( uint32_t i = 0; i < count && i < 65536; i++ ) {

		uint64_t at = static_cast < uint64_t > ( list->at ) + header + static_cast < uint64_t > ( i ) * step;

		if ( at + 24 > static_cast < uint64_t > ( list->at ) + list->size || !r.fits ( at, 24 ) )
			break;

		crash_module& item = image.modules.emplace ( );

		item.base = r.u64 ( at );
		item.size = r.u32 ( at + 8 );
		item.checksum = r.u32 ( at + 12 );
		item.stamp = r.u32 ( at + 16 );
		r.text ( r.u32 ( at + 20 ), item.path );
		item.name.set ( crash_base_name ( item.path.get ( ) ) );
		item.unloaded = true;

	}

}
