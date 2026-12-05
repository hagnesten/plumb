#include "loader/dos/mz/mz.h"
#include "loader/dos/segments/segments.h"

bool loader::mz_read ( const binary& file, mz_header& out ) {

	out = mz_header ( );

	if ( file.size < 0x1C )
		return false;

	uint16_t magic = file.read16 ( 0 );

	if ( magic != 0x5A4D && magic != 0x4D5A )
		return false;

	out.last_page = file.read16 ( 2 );
	out.pages = file.read16 ( 4 );
	out.relocations = file.read16 ( 6 );
	out.header_paragraphs = file.read16 ( 8 );
	out.min_alloc = file.read16 ( 10 );
	out.max_alloc = file.read16 ( 12 );
	out.ss = file.read16 ( 14 );
	out.sp = file.read16 ( 16 );
	out.checksum = file.read16 ( 18 );
	out.ip = file.read16 ( 20 );
	out.cs = file.read16 ( 22 );
	out.table = file.read16 ( 24 );
	out.overlay = file.read16 ( 26 );
	out.header_bytes = static_cast < uint64_t > ( out.header_paragraphs ) * 16;

	if ( !out.pages || out.last_page > 512 || out.header_bytes < 0x1C || out.header_bytes > file.size )
		return false;

	out.declared_end = static_cast < uint64_t > ( out.pages ) * 512 - ( out.last_page ? 512 - out.last_page : 0 );
	out.image_end = out.declared_end < file.size ? out.declared_end : file.size;

	if ( out.image_end <= out.header_bytes )
		return false;

	return true;

}

int32_t loader::mz_relocate ( binary& file, const mz_header& header, uint32_t load ) {

	uint8_t* image = file.owned.data ( );
	uint64_t module_size = header.image_end - header.header_bytes;
	int32_t applied = 0;

	for ( uint32_t i = 0; i < header.relocations; i++ ) {

		uint64_t entry = static_cast < uint64_t > ( header.table ) + static_cast < uint64_t > ( i ) * 4;

		if ( entry + 4 > file.size )
			break;

		uint64_t place = static_cast < uint64_t > ( file.read16 ( entry + 2 ) ) * 16 + file.read16 ( entry );

		if ( place + 2 > module_size )
			continue;

		uint64_t at = header.header_bytes + place;
		uint32_t value = static_cast < uint32_t > ( ( file.read16 ( at ) + load ) & 0xFFFF );

		image [ at ] = static_cast < uint8_t > ( value );
		image [ at + 1 ] = static_cast < uint8_t > ( value >> 8 );
		applied++;

		if ( value >= load && static_cast < uint64_t > ( value - load ) * 16 < module_size && file.paragraphs.count ( ) < 512 )
			real_paragraph ( file, value );

	}

	return applied;

}

bool loader::mz_data_paragraph ( const binary& file, const mz_header& header, uint32_t load, uint32_t paragraph ) {

	if ( paragraph == ( ( load + header.cs ) & 0xFFFF ) )
		return false;

	uint64_t module_size = header.image_end - header.header_bytes;
	int32_t data_votes = 0;

	for ( uint32_t i = 0; i < header.relocations; i++ ) {

		uint64_t entry = static_cast < uint64_t > ( header.table ) + static_cast < uint64_t > ( i ) * 4;

		if ( entry + 4 > file.size )
			break;

		uint64_t place = static_cast < uint64_t > ( file.read16 ( entry + 2 ) ) * 16 + file.read16 ( entry );

		if ( place + 2 > module_size )
			continue;

		uint64_t at = header.header_bytes + place;

		if ( file.read16 ( at ) != paragraph )
			continue;

		if ( place >= 3 && ( file.byte ( at - 3 ) == 0x9A || file.byte ( at - 3 ) == 0xEA ) )
			return false;

		uint8_t opcode = place >= 1 ? file.byte ( at - 1 ) : 0;

		if ( opcode < 0xB8 || opcode > 0xBF || at + 4 > file.size || file.byte ( at + 2 ) != 0x8E )
			continue;

		uint8_t modrm = file.byte ( at + 3 );
		uint8_t target = static_cast < uint8_t > ( ( modrm >> 3 ) & 7 );

		if ( ( modrm >> 6 ) == 3 && ( modrm & 7 ) == ( opcode & 7 ) && ( target == 0 || target == 2 || target == 3 ) )
			data_votes++;

	}

	return data_votes > 0;

}

void loader::mz_sections ( binary& file, const mz_header& header, uint32_t load ) {

	uint64_t module_size = header.image_end - header.header_bytes;
	uint64_t start = static_cast < uint64_t > ( load ) * 16;
	uint64_t end = start + module_size;
	bool mapped_header = header.header_bytes <= start;
	uint64_t header_address = mapped_header ? start - header.header_bytes : start;

	real_section ( file, L"header", -1, header_address, mapped_header ? header.header_bytes : 0, 0, mapped_header ? header.header_bytes : 0, kind::HEADER );
	file.base = header_address;
	file.header_size = static_cast < uint32_t > ( header.header_bytes );

	int32_t number = 0;

	for ( int32_t i = 0; i < file.paragraphs.count ( ); i++ ) {

		uint64_t from = static_cast < uint64_t > ( file.paragraphs [ static_cast < size_t > ( i ) ] ) * 16;

		if ( from < start || from >= end )
			continue;

		uint64_t to = end;

		for ( int32_t k = i + 1; k < file.paragraphs.count ( ); k++ ) {

			uint64_t next = static_cast < uint64_t > ( file.paragraphs [ static_cast < size_t > ( k ) ] ) * 16;

			if ( next > from ) {

				to = next < end ? next : end;

				break;

			}

		}

		bool data = mz_data_paragraph ( file, header, load, file.paragraphs [ static_cast < size_t > ( i ) ] );

		real_section ( file, L"seg", number++, from, to - from, header.header_bytes + ( from - start ), to - from, data ? kind::DATA : kind::CODE );

	}

	uint64_t extra = static_cast < uint64_t > ( header.min_alloc ) * 16;
	uint64_t stack_top = static_cast < uint64_t > ( load + header.ss ) * 16 + header.sp;

	if ( stack_top > end + extra && stack_top - end < 0x100000 )
		extra = ( ( stack_top - end ) + 15 ) & ~15ull;

	if ( extra ) {

		real_section ( file, L"bss", -1, ( end + 15 ) & ~15ull, extra, 0, 0, kind::EMPTY );

		if ( ( end & 15 ) == 0 )
			real_paragraph ( file, static_cast < uint32_t > ( end >> 4 ) );

	}

	real_paragraph ( file, load + header.ss );

}

void loader::mz_notes ( binary& file, const mz_header& header, uint32_t load, int32_t applied ) {

	base::writer line;

	line.add ( L"DOS MZ executable. Load module of " ).grouped ( header.image_end - header.header_bytes ).add ( L" bytes loaded at segment " ).hex ( load, 4 ).add ( L"h after a header of " ).grouped ( header.header_bytes ).add ( L" bytes." );
	real_note ( file, line );
	line.clear ( );
	line.add ( L"Entry CS:IP " ).hex ( ( load + header.cs ) & 0xFFFF, 4 ).add ( L":" ).hex ( header.ip, 4 ).add ( L" (file value " ).hex ( header.cs, 4 ).add ( L":" ).hex ( header.ip, 4 ).add ( L"), stack SS:SP " ).hex ( ( load + header.ss ) & 0xFFFF, 4 ).add ( L":" ).hex ( header.sp, 4 ).add ( L"." );
	real_note ( file, line );
	line.clear ( );
	line.add ( L"Relocations: " ).number ( applied ).add ( L" of " ).number ( header.relocations ).add ( L" applied for load segment " ).hex ( load, 4 ).add ( L"h. Extra memory: minimum " ).grouped ( static_cast < uint64_t > ( header.min_alloc ) * 16 ).add ( L" bytes, maximum " ).grouped ( static_cast < uint64_t > ( header.max_alloc ) * 16 ).add ( L" bytes." );
	real_note ( file, line );

	if ( header.declared_end > file.size ) {

		line.clear ( );
		line.add ( L"The header declares " ).grouped ( header.declared_end ).add ( L" bytes but the file holds only " ).grouped ( file.size ).add ( L"; the image is truncated." );
		real_note ( file, line );

	}

	if ( header.image_end < file.size ) {

		line.clear ( );
		line.add ( L"Overlay data: " ).grouped ( file.size - header.image_end ).add ( L" bytes at file offset " ).hex ( header.image_end ).add ( L"h, not loaded." );

		if ( header.overlay )
			line.add ( L" Overlay number " ).number ( header.overlay ).add ( L"." );

		real_note ( file, line );

	}

	if ( file.paragraphs.count ( ) > 1 ) {

		line.clear ( );
		line.add ( L"Segments found from the entry point and relocations: " ).number ( file.paragraphs.count ( ) ).add ( L"." );
		real_note ( file, line );

	}

}

bool loader::mz_parse ( binary& file ) {

	mz_header header;

	if ( !mz_read ( file, header ) )
		return false;

	uint32_t load = mz_load_segment;

	real_start ( file, format::MZ, 16 );
	real_own ( file );
	real_paragraph ( file, load );

	if ( static_cast < uint64_t > ( header.cs ) * 16 < header.image_end - header.header_bytes )
		real_paragraph ( file, ( load + header.cs ) & 0xFFFF );

	int32_t applied = mz_relocate ( file, header, load );

	mz_sections ( file, header, load );

	file.entry = static_cast < uint64_t > ( ( load + header.cs ) & 0xFFFF ) * 16 + header.ip;

	symbol& start = file.functions.emplace ( );

	start.name.set ( L"start" );
	start.address = file.entry;
	start.type = symbol_kind::ENTRY;

	mz_notes ( file, header, load, applied );

	return true;

}
