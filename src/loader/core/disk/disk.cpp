#include "loader/core/disk/disk.h"
#include "loader/elf/elf.h"
#include "base/strings/strings.h"

bool loader::core_find_section ( const uint8_t* data, uint64_t size, const char* wanted, uint64_t& offset, uint64_t& length ) {

	if ( size < 52 || data [ 0 ] != 0x7F || data [ 1 ] != 'E' || data [ 2 ] != 'L' || data [ 3 ] != 'F' )
		return false;

	elf_reader r;

	r.data = data;
	r.size = size;
	r.wide = data [ 4 ] == 2;
	r.big = data [ 5 ] == 2;

	uint64_t table = r.wide ? r.u64 ( 40 ) : r.u32 ( 32 );
	uint16_t entry = r.u16 ( r.wide ? 58 : 46 );
	uint16_t count = r.u16 ( r.wide ? 60 : 48 );
	uint16_t names = r.u16 ( r.wide ? 62 : 50 );

	if ( !table || !count || names >= count || table + static_cast < uint64_t > ( entry ) * count > size )
		return false;

	uint64_t names_at = table + static_cast < uint64_t > ( names ) * entry;
	uint64_t strings = r.wide ? r.u64 ( names_at + 24 ) : r.u32 ( names_at + 16 );

	for ( uint16_t i = 0; i < count; i++ ) {

		uint64_t at = table + static_cast < uint64_t > ( i ) * entry;
		uint64_t name = strings + r.u32 ( at );
		int32_t k = 0;

		while ( wanted [ k ] && name + static_cast < uint64_t > ( k ) < size && r.u8 ( name + static_cast < uint64_t > ( k ) ) == static_cast < uint8_t > ( wanted [ k ] ) )
			k++;

		if ( wanted [ k ] || r.u8 ( name + static_cast < uint64_t > ( k ) ) )
			continue;

		offset = r.wide ? r.u64 ( at + 24 ) : r.u32 ( at + 16 );
		length = r.wide ? r.u64 ( at + 32 ) : r.u32 ( at + 20 );

		return r.u32 ( at + 4 ) != 8 && offset < size && length <= size - offset;

	}

	return false;

}

bool loader::core_disk_matches ( const crash_view& view, const crash_module& module, const binary& disk ) {

	uint8_t memory [ 64 ];
	uint64_t length = disk.wide ( ) ? 64 : 52;

	if ( disk.size < length || !view.bytes ( module.base, memory, length ) )
		return true;

	for ( uint64_t i = 0; i < length; i++ ) {

		if ( memory [ i ] != disk.data [ i ] )
			return false;

	}

	return true;

}

bool loader::core_disk_module ( binary& file, crash_module& module, base::list < crash_piece >& pieces, base::list < core_pending_symbol >& pending ) {

	base::writer path;

	if ( module.unloaded || !crash_module_file ( file, module, path ) )
		return false;

	binary disk;
	base::writer problem;
	crash_view view;

	crash_open_view ( file, view );

	if ( !disk.open ( path.text ( ), problem ) )
		return false;

	if ( ( disk.type != format::ELF32 && disk.type != format::ELF64 ) || disk.arch != file.arch || disk.crash || !core_disk_matches ( view, module, disk ) ) {

		disk.close ( );

		return false;

	}

	uint64_t bias = module.base - ( disk.base & ~0xFFFull );

	for ( int32_t i = 1; i < disk.sections.count ( ); i++ ) {

		const section& part = disk.sections [ static_cast < size_t > ( i ) ];

		if ( !part.raw || part.type == kind::EMPTY || part.type == kind::HEADER || part.offset >= disk.size )
			continue;

		uint64_t address = part.address + bias;
		uint64_t raw = base::min ( part.raw, disk.size - part.offset );
		base::list < crash_range > gaps;

		crash_gaps ( file, address, raw, gaps );

		for ( const crash_range& gap : gaps ) {

			crash_piece& made = pieces.emplace ( );
			base::writer label;
			uint64_t from = part.offset + ( gap.address - address );

			label.add ( module.name.get ( ) ).add ( L" " ).add ( part.name );
			base::copy_text ( label.text ( ), made.name, 32 );
			made.address = gap.address;
			made.bytes.resize ( static_cast < size_t > ( gap.size ) );

			for ( uint64_t k = 0; k < gap.size; k++ )
				made.bytes [ static_cast < size_t > ( k ) ] = disk.data [ from + k ];

			made.type = part.type;
			made.read = part.read;
			made.write = part.write;
			made.execute = part.execute;

		}

	}

	for ( const symbol& item : disk.functions ) {

		if ( item.name.empty ( ) || !item.address )
			continue;

		core_pending_symbol& made = pending.emplace ( );

		made.name = item.name;
		made.address = item.address + bias;
		made.code = true;
		module.symbols++;

	}

	for ( const symbol& item : disk.labels ) {

		if ( item.name.empty ( ) || !item.address )
			continue;

		core_pending_symbol& made = pending.emplace ( );

		made.name = item.name;
		made.address = item.address + bias;
		module.symbols++;

	}

	uint64_t frame_at = 0;
	uint64_t frame_size = 0;

	if ( core_find_section ( disk.data, disk.size, ".debug_frame", frame_at, frame_size ) && frame_size ) {

		module.debug_frame.resize ( static_cast < size_t > ( frame_size ) );

		for ( uint64_t k = 0; k < frame_size; k++ )
			module.debug_frame [ static_cast < size_t > ( k ) ] = disk.data [ frame_at + k ];

		module.debug_frame_bias = bias;

	}

	module.from_disk = true;
	module.disk_path.set ( path.text ( ) );
	disk.close ( );

	return true;

}

void loader::core_load_modules ( binary& file, crash_image& image ) {

	base::list < crash_piece > pieces;
	base::list < core_pending_symbol > pending;

	for ( crash_module& item : image.modules )
		core_disk_module ( file, item, pieces, pending );

	if ( !pieces.empty ( ) && !crash_splice ( file, pieces ) )
		file.notes.emplace ( ).set ( L"Module files were found next to the core, but splicing their bytes in would pass 4 GB, so only their symbols are used." );

	core_add_pending ( file, pending );

	for ( crash_module& item : image.modules ) {

		if ( !item.from_disk && !item.unloaded )
			core_memory_symbols ( file, item );

	}

	crash_unique_functions ( file );

}
