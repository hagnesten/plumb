#include "loader/minidump/dump/dump.h"
#include "loader/minidump/threads/threads.h"
#include "loader/minidump/modules/modules.h"
#include "loader/minidump/memory/memory.h"
#include "loader/minidump/exception/exception.h"
#include "loader/minidump/system/system.h"
#include "loader/minidump/images/images.h"
#include "loader/minidump/disk/disk.h"
#include "loader/crash/unwind/walk/walk.h"

bool loader::minidump_parse ( binary& file ) {

	minidump_reader r;

	if ( !minidump_read_directory ( file.data, file.size, r ) )
		return false;

	crash_image& image = crash_attach ( file );
	base::list < minidump_range > ranges;
	base::list < minidump_region > regions;
	base::writer handles;

	file.type = format::MINIDUMP;
	file.arch = machine::UNKNOWN;
	file.stamp = r.stamp;
	minidump_read_system ( r, file, image );
	file.wide_layout = file.arch == machine::X64 || file.arch == machine::ARM64;
	minidump_read_modules ( r, image );
	minidump_read_unloaded ( r, image );
	minidump_read_threads ( r, file.arch, image );
	minidump_read_exception ( r, file.arch, image );
	minidump_read_misc ( r, image );
	minidump_read_handles ( r, image, handles );
	minidump_read_comments ( r, image );
	minidump_read_ranges ( r, ranges );
	minidump_read_regions ( r, regions );

	uint64_t lowest = ranges.empty ( ) ? 0 : ranges [ 0 ].address;
	section& head = file.sections.emplace ( );

	crash_section_name ( head, L"MDMP" );
	head.type = kind::HEADER;
	head.read = true;
	head.address = lowest;

	minidump_map_memory ( file, image, ranges, regions );
	crash_sort_sections ( file );
	crash_name_sections ( file, image, false );

	if ( !image.modules.empty ( ) && !image.modules [ 0 ].unloaded ) {

		const crash_module& main = image.modules [ 0 ];

		file.base = main.base;
		image.process.set ( main.name.get ( ) );

		if ( main.codeview ) {

			file.debug_path.set ( main.pdb.get ( ) );

			for ( int32_t g = 0; g < 16; g++ )
				file.debug_guid [ g ] = main.guid [ g ];

			file.debug_age = main.age;
			file.debug_known = true;

		}

	} else
		file.base = lowest;

	minidump_load_disk ( file, image );

	for ( int32_t i = 0; i < image.modules.count ( ); i++ ) {

		crash_module& item = image.modules [ static_cast < size_t > ( i ) ];

		if ( item.unloaded )
			continue;

		for ( int32_t s = 1; s < file.sections.count ( ) && !item.present; s++ ) {

			const section& piece = file.sections [ static_cast < size_t > ( s ) ];

			item.present = piece.raw && piece.address >= item.base && piece.address - item.base < item.size;

		}

		minidump_read_image ( file, image, i, i == 0 );
		crash_add_label ( file, item.name.get ( ), item.base );

	}

	crash_unique_functions ( file );

	if ( image.has_exception )
		file.entry = image.fault_address;
	else if ( !image.threads.empty ( ) )
		file.entry = image.threads [ 0 ].pc;

	crash_sort_labels ( file );
	minidump_notes ( file, image, handles );
	crash_walk_all ( file );

	return true;

}

void loader::minidump_notes ( binary& file, const crash_image& image, const base::writer& handles ) {

	base::writer line;
	int32_t loaded = 0;
	int32_t unloaded = 0;
	int32_t mapped = 0;
	int32_t present = 0;

	for ( const crash_module& item : image.modules ) {

		loaded += item.unloaded ? 0 : 1;
		unloaded += item.unloaded ? 1 : 0;
		mapped += item.mapped ? 1 : 0;
		present += item.present ? 1 : 0;

	}

	line.add ( L"Windows minidump" );

	if ( !image.process.empty ( ) )
		line.add ( L" of " ).add ( image.process.get ( ) );

	if ( image.process_id )
		line.add ( L" (process " ).number ( image.process_id ).add ( L")" );

	line.add ( L", " ).add ( file.machine_name ( ) ).add ( L", " ).number ( image.threads.count ( ) ).add ( image.threads.count ( ) == 1 ? L" thread, " : L" threads, " ).number ( loaded ).add ( loaded == 1 ? L" module, " : L" modules, " ).number ( image.memory_ranges ).add ( L" memory ranges with " ).grouped ( image.memory_bytes ).add ( L" bytes." );
	file.notes.emplace ( ).set ( line.text ( ) );
	line.clear ( );

	int32_t current = image.faulting;

	if ( image.has_exception )
		minidump_describe_exception ( image, line );
	else {

		current = image.threads.empty ( ) ? -1 : 0;
		line.add ( L"No exception record. The current address is the first thread's instruction pointer." );

	}

	file.notes.emplace ( ).set ( line.text ( ) );
	line.clear ( );

	if ( current >= 0 ) {

		const crash_thread& item = image.threads [ static_cast < size_t > ( current ) ];

		line.add ( image.has_exception ? L"Faulting thread 0x" : L"Thread 0x" ).hex ( item.id );

		if ( item.context ) {

			line.add ( L" at " );
			crash_place ( image, item.pc, line );

		}

		line.add ( item.context ? L", registers:" : L" has no saved registers." );
		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );
		crash_register_notes ( file, image, current );

	}

	if ( image.threads.count ( ) > 1 ) {

		line.add ( L"Threads:" );

		for ( int32_t i = 0; i < image.threads.count ( ) && i < 12; i++ ) {

			const crash_thread& item = image.threads [ static_cast < size_t > ( i ) ];

			line.add ( i ? L", 0x" : L" 0x" ).hex ( item.id );

			if ( item.context ) {

				line.add ( L" at " );
				crash_place ( image, item.pc, line );

			}

		}

		line.add ( image.threads.count ( ) > 12 ? L", ..." : L"." );
		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );

	}

	if ( image.os_major ) {

		line.add ( L"Windows " ).number ( image.os_major ).add ( L"." ).number ( image.os_minor ).add ( L"." ).number ( image.os_build );

		if ( image.processors )
			line.add ( L", " ).number ( image.processors ).add ( image.processors == 1 ? L" processor" : L" processors" );

		if ( !image.build.empty ( ) )
			line.add ( L", " ).add ( image.build.get ( ) );

		line.add ( L"." );
		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );

	}

	if ( !image.modules.empty ( ) && !image.modules [ 0 ].unloaded ) {

		const crash_module& main = image.modules [ 0 ];

		if ( main.from_disk )
			line.add ( L"Image bytes of " ).add ( main.name.get ( ) ).add ( L" that the dump lacks were read from " ).add ( main.disk_path.get ( ) ).add ( L", relocated to its dumped base and analyzed there." );
		else if ( main.mapped )
			line.add ( L"The image of " ).add ( main.name.get ( ) ).add ( L" is in the dump with its headers, so it is disassembled and analyzed in place." );
		else if ( main.present )
			line.add ( L"Code of " ).add ( main.name.get ( ) ).add ( L" is in the dump without its headers, so it is analyzed from the dumped bytes." );
		else
			line.add ( L"The dump holds no image bytes for " ).add ( main.name.get ( ) ).add ( L". Open the module itself to analyze its code." );

		if ( loaded > 1 )
			line.add ( L" Memory of " ).number ( present ).add ( L" of " ).number ( loaded ).add ( L" modules is present, " ).number ( mapped ).add ( L" with headers." );

		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );

		if ( main.codeview && !main.pdb.empty ( ) ) {

			line.add ( main.name.get ( ) ).add ( L" was built with " ).add ( main.pdb.get ( ) ).add ( L", age " ).number ( main.age ).add ( L"." );
			file.notes.emplace ( ).set ( line.text ( ) );
			line.clear ( );

		}

	}

	int32_t from_disk = 0;

	for ( const crash_module& item : image.modules ) {

		if ( !item.from_disk )
			continue;

		line.add ( from_disk ? L", " : L"Image bytes missing from the dump were read from disk for: " ).add ( item.name.get ( ) );
		from_disk++;

		if ( line.size ( ) > 1500 ) {

			line.add ( L", ..." );

			break;

		}

	}

	if ( from_disk ) {

		line.add ( L"." );
		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );

	}

	if ( unloaded ) {

		line.add ( L"Unloaded modules:" );

		int32_t shown = 0;

		for ( const crash_module& item : image.modules ) {

			if ( !item.unloaded || shown >= 10 )
				continue;

			line.add ( shown ? L", " : L" " ).add ( item.name.get ( ) );
			shown++;

		}

		line.add ( unloaded > 10 ? L", ..." : L"." );
		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );

	}

	if ( handles.size ( ) )
		file.notes.emplace ( ).set ( handles.text ( ) );

	for ( const base::text& item : image.comments ) {

		line.add ( L"Comment: " ).add ( item.get ( ) );
		file.notes.emplace ( ).set ( line.text ( ) );
		line.clear ( );

	}

}
