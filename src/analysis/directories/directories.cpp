#include "analysis/directories/directories.h"
#include "base/strings/strings.h"

const uint32_t analysis::guard_wide_fields [ 4 ] = { 0x80, 0xA0, 0xB0, 0x108 };

const uint32_t analysis::guard_narrow_fields [ 4 ] = { 0x50, 0x68, 0x70, 0xA4 };

bool analysis::read_rva ( const loader::binary& file, uint64_t address, uint32_t& value ) {

	uint64_t offset = 0;

	if ( !file.offset_of ( address, offset ) || offset + 4 > file.size )
		return false;

	value = file.read32 ( offset );

	return true;

}

bool analysis::read_wide ( const loader::binary& file, uint64_t address, bool wide, uint64_t& value ) {

	uint64_t offset = 0;

	if ( !file.offset_of ( address, offset ) || offset + ( wide ? 8 : 4 ) > file.size )
		return false;

	value = wide ? file.read64 ( offset ) : file.read32 ( offset );

	return true;

}

void analysis::directory_ref ( engine& e, uint64_t target, uint64_t source, base::list < xref >& found ) {

	xref item;

	if ( in_image ( e, target ) && e.db->make_ref ( target, source, ref::DIRECTORY, item ) )
		found.push ( item );

}

void analysis::runtime_refs ( engine& e, uint64_t entry, base::list < xref >& found, base::list < uint64_t >& infos ) {

	const loader::binary& file = *e.file;
	uint32_t begin = 0;
	uint32_t end = 0;
	uint32_t unwind = 0;

	if ( !read_rva ( file, entry, begin ) || !read_rva ( file, entry + 4, end ) || !read_rva ( file, entry + 8, unwind ) || !begin )
		return;

	directory_ref ( e, file.base + begin, entry, found );

	if ( end > begin )
		directory_ref ( e, file.base + end, entry, found );

	if ( !unwind )
		return;

	directory_ref ( e, file.base + ( unwind & ~1u ), entry, found );

	if ( !( unwind & 1 ) )
		infos.push ( file.base + unwind );

}

bool analysis::c_specific_handler ( engine& e, uint64_t handler ) {

	x86::instruction ins;
	uint64_t slot = 0;

	if ( !e.db->decode ( handler, ins ) || ins.control != x86::flow::JUMP || !ins.memory_target ( slot ) )
		return false;

	int32_t import = slot_import ( e, slot );

	return import >= 0 && base::same_text ( e.file->imports [ static_cast < size_t > ( import ) ].name.get ( ), L"__C_specific_handler" );

}

void analysis::scope_refs ( engine& e, uint64_t table, base::list < xref >& found, base::list < uint64_t >& code ) {

	const loader::binary& file = *e.file;
	uint32_t count = 0;

	if ( !read_rva ( file, table, count ) || count > 4096 )
		return;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint64_t entry = table + 4 + static_cast < uint64_t > ( i ) * 16;
		uint32_t fields [ 4 ] = { };
		bool ok = true;

		for ( int32_t k = 0; k < 4 && ok; k++ )
			ok = read_rva ( file, entry + static_cast < uint64_t > ( k ) * 4, fields [ k ] );

		if ( !ok )
			return;

		for ( int32_t k = 0; k < 4; k++ ) {

			if ( fields [ k ] <= 1 )
				continue;

			uint64_t target = file.base + fields [ k ];

			directory_ref ( e, target, entry, found );

			if ( k == 2 && e.db->map_of ( target ) >= 0 )
				code.push ( target );

		}

	}

}

void analysis::unwind_refs ( engine& e, uint64_t info, base::list < xref >& found, base::list < uint64_t >& code, base::list < uint64_t >& handlers, base::list < uint64_t >& chained ) {

	const loader::binary& file = *e.file;
	uint32_t head = 0;

	if ( !read_rva ( file, info, head ) )
		return;

	uint32_t flags = ( head & 0xFF ) >> 3;
	uint32_t codes = ( head >> 16 ) & 0xFF;
	uint64_t after = info + 4 + static_cast < uint64_t > ( ( codes + 1 ) & ~1u ) * 2;

	if ( flags & 4 ) {

		runtime_refs ( e, after, found, chained );

		return;

	}

	if ( !( flags & 3 ) )
		return;

	uint32_t handler = 0;

	if ( !read_rva ( file, after, handler ) || !handler )
		return;

	uint64_t target = file.base + handler;

	directory_ref ( e, target, after, found );

	if ( e.db->map_of ( target ) < 0 )
		return;

	handlers.push ( target );
	code.push ( target );

	if ( c_specific_handler ( e, target ) )
		scope_refs ( e, after + 4, found, code );

}

void analysis::exception_refs ( engine& e, base::list < xref >& found, base::list < uint64_t >& code, base::list < uint64_t >& handlers ) {

	const loader::binary& file = *e.file;

	if ( !e.long_mode || e.arm || e.db->cpu != isa::X86 || file.directory_count < 4 || !file.directories [ 3 ].address )
		return;

	uint64_t table = file.base + file.directories [ 3 ].address;
	uint32_t count = file.directories [ 3 ].size / 12;
	base::list < uint64_t > infos;

	for ( uint32_t i = 0; i < count; i++ )
		runtime_refs ( e, table + static_cast < uint64_t > ( i ) * 12, found, infos );

	for ( int32_t depth = 0; depth < 32 && !infos.empty ( ); depth++ ) {

		base::list < uint64_t > chained;

		unique_addresses ( infos );

		for ( uint64_t info : infos )
			unwind_refs ( e, info, found, code, handlers, chained );

		infos = base::move ( chained );

	}

	unique_addresses ( code );
	unique_addresses ( handlers );

}

void analysis::guard_table ( engine& e, uint64_t table, uint64_t count, uint32_t stride, base::list < xref >& found ) {

	if ( !table || !count || count > 0x1000000 )
		return;

	uint64_t step = 4 + static_cast < uint64_t > ( stride );

	for ( uint64_t i = 0; i < count; i++ ) {

		uint64_t entry = table + i * step;
		uint32_t value = 0;

		if ( !read_rva ( *e.file, entry, value ) )
			return;

		if ( value )
			directory_ref ( e, e.file->base + value, entry, found );

	}

}

void analysis::guard_refs ( engine& e, base::list < xref >& found ) {

	const loader::binary& file = *e.file;

	if ( e.arm || e.sixteen || e.db->cpu != isa::X86 || ( file.type != loader::format::PE32 && file.type != loader::format::PE64 ) || file.directory_count < 11 || !file.directories [ 10 ].address )
		return;

	uint64_t config = file.base + file.directories [ 10 ].address;
	uint32_t size = 0;
	bool wide = e.long_mode;
	uint32_t pointer = wide ? 8 : 4;

	if ( !read_rva ( file, config, size ) )
		return;

	uint32_t flags_at = wide ? 0x90 : 0x58;
	uint32_t flags = 0;

	if ( size < flags_at + 4 || !read_rva ( file, config + flags_at, flags ) )
		return;

	uint32_t stride = flags >> 28;

	for ( int32_t k = 0; k < 4; k++ ) {

		uint32_t at = wide ? guard_wide_fields [ k ] : guard_narrow_fields [ k ];
		uint64_t table = 0;
		uint64_t count = 0;

		if ( size < at + pointer * 2 || !read_wide ( file, config + at, wide, table ) || !read_wide ( file, config + at + pointer, wide, count ) )
			continue;

		guard_table ( e, table, count, stride, found );

	}

}
