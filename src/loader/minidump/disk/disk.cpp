#include "loader/minidump/disk/disk.h"
#include "loader/crash/view/view.h"
#include "base/strings/strings.h"
#include "loader/symbols/symbols.h"

bool loader::minidump_disk_matches ( const binary& disk, const crash_module& module ) {

	if ( disk.type != format::PE32 && disk.type != format::PE64 )
		return false;

	if ( module.stamp && disk.stamp != module.stamp )
		return false;

	uint32_t image_size = disk.optional_offset + 60 <= disk.size ? disk.read32 ( disk.optional_offset + 56 ) : 0;

	return !module.size || image_size == module.size;

}

void loader::minidump_relocate ( const binary& disk, uint64_t bias, uint64_t base, base::list < crash_piece >& pieces, int32_t first ) {

	if ( !bias || disk.directory_count < 6 || !disk.directories [ 5 ].address || !disk.directories [ 5 ].size )
		return;

	uint64_t at = 0;

	if ( !disk.offset_of ( disk.base + disk.directories [ 5 ].address, at ) )
		return;

	uint64_t end = base::min ( at + disk.directories [ 5 ].size, disk.size );

	auto patch = [ & ] ( uint64_t address, int32_t width, uint64_t delta ) {

		for ( int32_t p = first; p < pieces.count ( ); p++ ) {

			crash_piece& item = pieces [ static_cast < size_t > ( p ) ];

			if ( address < item.address || address - item.address + static_cast < uint64_t > ( width ) > item.bytes.size ( ) )
				continue;

			size_t k = static_cast < size_t > ( address - item.address );
			uint64_t value = 0;

			for ( int32_t b = 0; b < width; b++ )
				value |= static_cast < uint64_t > ( item.bytes [ k + static_cast < size_t > ( b ) ] ) << ( b * 8 );

			value += delta;

			for ( int32_t b = 0; b < width; b++ )
				item.bytes [ k + static_cast < size_t > ( b ) ] = static_cast < uint8_t > ( value >> ( b * 8 ) );

			return;

		}

	};

	while ( at + 8 <= end ) {

		uint32_t page = disk.read32 ( at );
		uint32_t length = disk.read32 ( at + 4 );

		if ( length < 8 || at + length > end )
			break;

		for ( uint64_t k = at + 8; k + 2 <= at + length; k += 2 ) {

			uint16_t entry = disk.read16 ( k );
			uint32_t type = entry >> 12;
			uint64_t address = base + page + ( entry & 0xFFF );

			if ( type == 10 )
				patch ( address, 8, bias );
			else if ( type == 3 )
				patch ( address, 4, bias );
			else if ( type == 2 )
				patch ( address, 2, bias & 0xFFFF );
			else if ( type == 1 )
				patch ( address, 2, ( bias >> 16 ) & 0xFFFF );

		}

		at += length;

	}

}

bool loader::minidump_wow_path ( const wchar_t* path, base::writer& out ) {

	const wchar_t* folder = L"\\system32\\";
	int32_t length = 10;

	out.clear ( );

	for ( int32_t i = 0; path [ i ]; i++ ) {

		int32_t k = 0;

		while ( k < length && path [ i + k ] && base::fold_case ( path [ i + k ] ) == folder [ k ] )
			k++;

		if ( k == length ) {

			for ( int32_t j = 0; j < i; j++ )
				out.add ( path [ j ] );

			out.add ( L"\\SysWOW64\\" ).add ( path + i + length );

			return true;

		}

	}

	return false;

}

bool loader::minidump_disk_module ( binary& file, crash_module& module, base::list < crash_piece >& pieces ) {

	base::writer path;

	if ( module.unloaded || !crash_module_file ( file, module, path ) )
		return false;

	base::list < crash_range > missing;

	crash_gaps ( file, module.base, module.size, missing );

	if ( missing.empty ( ) )
		return false;

	binary disk;
	base::writer problem;
	bool ready = disk.open ( path.text ( ), problem ) && minidump_disk_matches ( disk, module ) && disk.arch == file.arch;

	if ( !ready && file.arch == machine::X86 ) {

		base::writer other;

		disk.close ( );

		if ( minidump_wow_path ( path.text ( ), other ) && exists ( other.text ( ) ) ) {

			path.clear ( );
			path.add ( other.text ( ) );
			ready = disk.open ( path.text ( ), problem ) && minidump_disk_matches ( disk, module ) && disk.arch == file.arch;

		}

	}

	if ( !ready ) {

		disk.close ( );

		return false;

	}

	uint64_t bias = module.base - disk.base;
	int32_t first = pieces.count ( );

	for ( int32_t i = 0; i < disk.sections.count ( ); i++ ) {

		const section& part = disk.sections [ static_cast < size_t > ( i ) ];
		uint64_t extent = i ? base::max ( part.size, part.raw ) : part.raw;

		if ( !extent || part.offset >= disk.size )
			continue;

		uint64_t address = part.address + bias;
		uint64_t raw = base::min ( part.raw, disk.size - part.offset );
		base::list < crash_range > gaps;

		crash_gaps ( file, address, extent, gaps );

		for ( const crash_range& gap : gaps ) {

			crash_piece& made = pieces.emplace ( );
			base::writer label;
			uint64_t from = gap.address - address;

			label.add ( module.name.get ( ) );

			if ( i )
				label.add ( L" " ).add ( part.name );

			base::copy_text ( label.text ( ), made.name, 32 );
			made.address = gap.address;
			made.bytes.resize ( static_cast < size_t > ( gap.size ) );

			for ( uint64_t k = 0; k < gap.size; k++ )
				made.bytes [ static_cast < size_t > ( k ) ] = from + k < raw ? disk.data [ part.offset + from + k ] : 0;

			made.type = i ? part.type : kind::CONSTANT;
			made.read = true;
			made.write = i && part.write;
			made.execute = i && part.execute;

		}

	}

	minidump_relocate ( disk, bias, module.base, pieces, first );
	module.from_disk = pieces.count ( ) > first;
	module.disk_path.set ( path.text ( ) );
	disk.close ( );

	return module.from_disk;

}

void loader::minidump_load_disk ( binary& file, crash_image& image ) {

	base::list < crash_piece > pieces;

	for ( crash_module& item : image.modules )
		minidump_disk_module ( file, item, pieces );

	if ( pieces.empty ( ) )
		return;

	if ( !crash_splice ( file, pieces ) ) {

		for ( crash_module& item : image.modules )
			item.from_disk = false;

		file.notes.emplace ( ).set ( L"Module images were found on disk, but splicing them in would pass 4 GB, so they were left out." );

	}

}
