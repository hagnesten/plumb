#include "loader/minidump/memory/memory.h"
#include "base/sort/sort.h"

void loader::minidump_read_ranges ( const minidump_reader& r, base::list < minidump_range >& out ) {

	const minidump_stream* full = r.find ( minidump_memory64_list );

	if ( full && full->size >= 16 ) {

		uint64_t count = r.u64 ( full->at );
		uint64_t cursor = r.u64 ( static_cast < uint64_t > ( full->at ) + 8 );

		for ( uint64_t i = 0; i < count && i < 0x100000; i++ ) {

			uint64_t at = static_cast < uint64_t > ( full->at ) + 16 + i * 16;

			if ( at + 16 > static_cast < uint64_t > ( full->at ) + full->size )
				break;

			minidump_range item;

			item.address = r.u64 ( at );
			item.size = r.u64 ( at + 8 );
			item.offset = cursor;
			cursor += item.size;

			if ( !item.size || !r.fits ( item.offset, item.size ) )
				continue;

			out.push ( item );

		}

	}

	const minidump_stream* list = r.find ( minidump_memory_list );

	if ( list && list->size >= 4 ) {

		uint32_t count = r.u32 ( list->at );

		for ( uint32_t i = 0; i < count && i < 0x100000; i++ ) {

			uint64_t at = static_cast < uint64_t > ( list->at ) + 4 + static_cast < uint64_t > ( i ) * 16;

			if ( at + 16 > static_cast < uint64_t > ( list->at ) + list->size )
				break;

			minidump_range item;

			item.address = r.u64 ( at );
			item.size = r.u32 ( at + 8 );
			item.offset = r.u32 ( at + 12 );

			if ( !item.size || !r.fits ( item.offset, item.size ) )
				continue;

			bool covered = false;

			for ( const minidump_range& other : out )
				covered = covered || ( item.address >= other.address && item.address + item.size <= other.address + other.size );

			if ( !covered )
				out.push ( item );

		}

	}

	base::sort ( out.data ( ), out.count ( ), [ ] ( const minidump_range& a, const minidump_range& b ) { return a.address < b.address; } );

	int32_t kept = 0;

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		minidump_range item = out [ static_cast < size_t > ( i ) ];

		if ( kept ) {

			const minidump_range& last = out [ static_cast < size_t > ( kept - 1 ) ];
			uint64_t end = last.address + last.size;

			if ( item.address < end ) {

				uint64_t skip = end - item.address;

				if ( skip >= item.size )
					continue;

				item.address += skip;
				item.offset += skip;
				item.size -= skip;

			}

		}

		out [ static_cast < size_t > ( kept++ ) ] = item;

	}

	out.resize ( static_cast < size_t > ( kept ) );

}

void loader::minidump_read_regions ( const minidump_reader& r, base::list < minidump_region >& out ) {

	const minidump_stream* list = r.find ( minidump_memory_info_list );

	if ( !list || list->size < 16 )
		return;

	uint32_t header = r.u32 ( list->at );
	uint32_t step = r.u32 ( static_cast < uint64_t > ( list->at ) + 4 );
	uint64_t count = r.u64 ( static_cast < uint64_t > ( list->at ) + 8 );

	if ( header < 16 || step < 48 )
		return;

	for ( uint64_t i = 0; i < count && i < 0x100000; i++ ) {

		uint64_t at = static_cast < uint64_t > ( list->at ) + header + i * step;

		if ( at + 48 > static_cast < uint64_t > ( list->at ) + list->size )
			break;

		minidump_region item;

		item.address = r.u64 ( at );
		item.size = r.u64 ( at + 24 );
		item.state = r.u32 ( at + 32 );
		item.protect = r.u32 ( at + 36 );
		item.type = r.u32 ( at + 40 );

		if ( item.size )
			out.push ( item );

	}

	base::sort ( out.data ( ), out.count ( ), [ ] ( const minidump_region& a, const minidump_region& b ) { return a.address < b.address; } );

}

loader::kind loader::minidump_kind_of ( uint32_t protect, bool& read, bool& write, bool& execute ) {

	uint32_t access = protect & 0xFF;

	execute = access == 0x10 || access == 0x20 || access == 0x40 || access == 0x80;
	write = access == 0x04 || access == 0x08 || access == 0x40 || access == 0x80;
	read = access != 0x01 && access != 0x10 && access != 0;

	if ( execute )
		return kind::CODE;

	return write ? kind::DATA : kind::CONSTANT;

}

int32_t loader::minidump_region_at ( const base::list < minidump_region >& regions, uint64_t address ) {

	int32_t low = 0;
	int32_t high = regions.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const minidump_region& item = regions [ static_cast < size_t > ( middle ) ];

		if ( address < item.address )
			high = middle - 1;
		else if ( address - item.address >= item.size )
			low = middle + 1;
		else
			return middle;

	}

	return -1;

}

void loader::minidump_add_section ( binary& file, const minidump_range& range, uint64_t address, uint64_t length, uint32_t protect, bool known, const crash_image& image ) {

	section& item = file.sections.emplace ( );

	crash_section_name ( item, L"memory" );
	item.address = address;
	item.size = length;
	item.raw = length;
	item.offset = range.offset + ( address - range.address );
	item.flags = protect;

	if ( known )
		item.type = minidump_kind_of ( protect, item.read, item.write, item.execute );
	else {

		bool inside = crash_module_at ( image, address ) >= 0;

		item.read = true;
		item.write = !inside;
		item.execute = inside;
		item.type = inside ? kind::CODE : kind::DATA;

	}

}

void loader::minidump_map_memory ( binary& file, crash_image& image, const base::list < minidump_range >& ranges, const base::list < minidump_region >& regions ) {

	for ( const minidump_range& range : ranges ) {

		uint64_t cursor = range.address;
		uint64_t end = range.address + range.size;

		image.memory_bytes += range.size;
		image.memory_ranges++;

		while ( cursor < end && file.sections.count ( ) < 200000 ) {

			int32_t owner = minidump_region_at ( regions, cursor );
			uint64_t stop = end;
			uint32_t protect = 0;
			bool known = owner >= 0;

			if ( known ) {

				const minidump_region& region = regions [ static_cast < size_t > ( owner ) ];

				stop = base::min ( end, region.address + region.size );
				protect = region.protect;

			} else {

				for ( const minidump_region& region : regions ) {

					if ( region.address > cursor ) {

						stop = base::min ( end, region.address );

						break;

					}

				}

			}

			if ( stop <= cursor )
				stop = end;

			minidump_add_section ( file, range, cursor, stop - cursor, protect, known, image );
			cursor = stop;

		}

	}

}
