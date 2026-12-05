#ifdef PLUMB_HARNESS

#include "procinfo/tests/tests.h"
#include "procinfo/native/native.h"
#include "procinfo/processes/processes.h"
#include "procinfo/threads/threads.h"
#include "procinfo/modules/modules.h"
#include "procinfo/memory/memory.h"
#include "procinfo/handles/handles.h"
#include "procinfo/environment/environment.h"
#include "loader/images/images.h"
#include "loader/pe_resources/pe_resources.h"
#include "base/inflate/inflate.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "platform/process/process.h"

void procinfo::verify ( gauge::test_tally& tally, bool ok, const wchar_t* what ) {

	if ( ok ) {

		tally.passed++;

		return;

	}

	tally.failed++;
	tally.notes.add ( L"procinfo fail " ).add ( what ).add ( L"\n" );

}

void procinfo::test_images ( gauge::test_tally& tally ) {

	uint8_t raw [ 2 * ( 1 + 2 * 4 ) ] = {
		0, 255, 0, 0, 255, 0, 255, 0, 128,
		2, 0, 0, 255, 255, 10, 10, 10, 0
	};
	base::list < uint8_t > png;

	auto put = [ & ] ( uint32_t value ) {

		png.push ( static_cast < uint8_t > ( value >> 24 ) );
		png.push ( static_cast < uint8_t > ( value >> 16 ) );
		png.push ( static_cast < uint8_t > ( value >> 8 ) );
		png.push ( static_cast < uint8_t > ( value ) );

	};

	auto chunk = [ & ] ( const char* kind, const uint8_t* body, uint32_t length ) {

		put ( length );

		for ( int32_t i = 0; i < 4; i++ )
			png.push ( static_cast < uint8_t > ( kind [ i ] ) );

		for ( uint32_t i = 0; i < length; i++ )
			png.push ( body [ i ] );

		put ( 0 );

	};

	const uint8_t signature [ 8 ] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };

	for ( uint8_t b : signature )
		png.push ( b );

	uint8_t header [ 13 ] = { 0, 0, 0, 2, 0, 0, 0, 2, 8, 6, 0, 0, 0 };

	chunk ( "IHDR", header, 13 );

	base::list < uint8_t > z;
	uint32_t adler = base::adler32 ( raw, sizeof ( raw ) );

	z.push ( 0x78 );
	z.push ( 0x01 );
	z.push ( 0x01 );
	z.push ( static_cast < uint8_t > ( sizeof ( raw ) ) );
	z.push ( 0 );
	z.push ( static_cast < uint8_t > ( ~sizeof ( raw ) ) );
	z.push ( 0xFF );

	for ( uint8_t b : raw )
		z.push ( b );

	z.push ( static_cast < uint8_t > ( adler >> 24 ) );
	z.push ( static_cast < uint8_t > ( adler >> 16 ) );
	z.push ( static_cast < uint8_t > ( adler >> 8 ) );
	z.push ( static_cast < uint8_t > ( adler ) );
	chunk ( "IDAT", z.data ( ), static_cast < uint32_t > ( z.count ( ) ) );
	chunk ( "IEND", nullptr, 0 );

	loader::picture image;

	verify ( tally, loader::decode_png ( png.data ( ), static_cast < uint64_t > ( png.count ( ) ), image ) && image.width == 2 && image.height == 2, L"png decodes" );
	verify ( tally, image.bgra.count ( ) == 16 && image.bgra [ 2 ] == 255 && image.bgra [ 0 ] == 0 && image.bgra [ 3 ] == 255 && image.bgra [ 5 ] == 255 && image.bgra [ 7 ] == 128, L"png first row" );
	verify ( tally, image.bgra.count ( ) == 16 && image.bgra [ 8 ] == 255 && image.bgra [ 10 ] == 255 && image.bgra [ 11 ] == 254 && image.bgra [ 13 ] == 9 && image.bgra [ 15 ] == 128, L"png up filter" );

	uint8_t dib [ 40 + 2 * 2 * 4 + 2 * 4 ] = { };

	dib [ 0 ] = 40;
	dib [ 4 ] = 2;
	dib [ 8 ] = 4;
	dib [ 12 ] = 1;
	dib [ 14 ] = 24;

	uint8_t dib24 [ 40 + 2 * 8 + 2 * 4 ] = { };

	__builtin_memcpy ( dib24, dib, 40 );
	dib24 [ 40 ] = 1;
	dib24 [ 41 ] = 2;
	dib24 [ 42 ] = 3;
	dib24 [ 48 ] = 9;
	dib24 [ 40 + 16 ] = 0x40;
	verify ( tally, loader::decode_dib ( dib24, sizeof ( dib24 ), true, image ) && image.width == 2 && image.height == 2, L"icon dib decodes" );
	verify ( tally, image.bgra [ 8 ] == 1 && image.bgra [ 9 ] == 2 && image.bgra [ 10 ] == 3 && image.bgra [ 11 ] == 255 && image.bgra [ 15 ] == 0, L"dib is bottom up with its mask" );
	verify ( tally, image.bgra [ 0 ] == 9, L"dib top row comes last" );

	loader::picture small;

	loader::scale_square ( image, 1, small );
	verify ( tally, small.width == 1 && small.bgra.count ( ) == 4, L"scale to one pixel" );

}

void procinfo::test_resources ( gauge::test_tally& tally ) {

	wchar_t self [ 600 ];
	base::list < char > bytes;

	platform::executable_path ( self, 600 );

	bool readable = files::read_limited ( self, bytes, 256ll * 1024 * 1024 );

	verify ( tally, readable, L"read our own executable" );

	loader::pe_view view;
	base::list < loader::resource_entry > entries;

#if defined ( _WIN32 )

	bool opened = readable && loader::open_pe ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) ), view );

	verify ( tally, opened && view.wide, L"open our own PE" );
	verify ( tally, opened && loader::list_resources ( view, entries ) >= 2, L"list resources" );

	loader::picture icon;

	verify ( tally, loader::best_icon ( view, entries, 32, icon ) && icon.width >= 16 && icon.width == icon.height, L"our icon decodes" );

	base::list < char > manifest;

	verify ( tally, loader::read_manifest ( view, entries, manifest ) && manifest.count ( ) > 20, L"our manifest" );

	base::list < char > system;
	base::list < loader::resource_entry > system_entries;
	loader::pe_view system_view;
	loader::version_data version;

	if ( files::read ( L"C:\\Windows\\System32\\kernel32.dll", system ) ) {

		bool parsed = loader::open_pe ( reinterpret_cast < const uint8_t* > ( system.data ( ) ), static_cast < uint64_t > ( system.count ( ) ), system_view ) && loader::list_resources ( system_view, system_entries ) > 0;

		verify ( tally, parsed && loader::read_version ( system_view, system_entries, version ) && version.fixed && version.file [ 0 ] >= 6, L"kernel32 version numbers" );

		base::text company;

		verify ( tally, loader::version_value ( version, L"CompanyName", company ) && base::compare_folded ( company.get ( ), L"Microsoft Corporation" ) == 0, L"kernel32 company name" );

	}

#endif

}

void procinfo::test_self ( gauge::test_tally& tally ) {

	uint32_t self = current_process ( );
	base::list < process_row > processes;
	process_row found;

	list_processes ( processes, false );
	verify ( tally, processes.count ( ) > 3 && find_process ( processes, self, found ) && !found.name.empty ( ) && found.threads >= 1, L"process list has us" );

	base::text path;

	verify ( tally, process_path ( self, path ) && path.size ( ) > 4, L"our image path" );
	verify ( tally, process_bits ( self ) == 64, L"we are 64-bit" );

	base::list < thread_row > threads;

	verify ( tally, list_threads ( self, threads ) >= 1, L"our threads" );

#if defined ( _WIN32 )

	bool stacks = false;
	bool starts = false;

	for ( const thread_row& item : threads ) {

		stacks = stacks || ( item.stack_base > item.stack_limit && item.stack_limit );
		starts = starts || item.start;

	}

	verify ( tally, stacks && starts, L"thread stacks and start addresses" );

#endif

	base::list < module_row > modules;
	bool exe = false;

	list_modules ( self, modules, true );

	for ( const module_row& item : modules )
		exe = exe || base::compare_folded ( item.name.get ( ), leaf_name ( path.get ( ) ) ) == 0;

	verify ( tally, modules.count ( ) >= 1 && exe, L"modules include our executable" );

#if defined ( _WIN32 )

	bool versioned = false;

	for ( const module_row& item : modules )
		versioned = versioned || ( base::compare_folded ( item.name.get ( ), L"kernel32.dll" ) == 0 && !item.version.empty ( ) );

	verify ( tally, versioned, L"kernel32 module has a version" );

#endif

	base::list < region_row > regions;
	bool image = false;

	list_regions ( self, regions );

	for ( const region_row& area : regions )
		image = image || ( base::same_text ( area.type.get ( ), L"Image" ) && !area.owner.empty ( ) );

	verify ( tally, regions.count ( ) > 10 && image, L"memory map with image owners" );

	base::list < heap_row > heaps;

	list_heaps ( self, heaps );
	heap_sizes ( heaps, regions );
	annotate_regions ( regions, threads, heaps, modules );

#if defined ( _WIN32 )

	verify ( tally, heaps.count ( ) >= 1 && heaps [ 0 ].size > 0, L"heaps with sizes" );

	bool stack_owner = false;

	for ( const region_row& area : regions )
		stack_owner = stack_owner || base::starts_with ( area.owner.get ( ), area.owner.size ( ), L"Stack of thread" );

	verify ( tally, stack_owner, L"stacks labelled in the memory map" );

#endif

	base::list < handle_row > handles;

	verify ( tally, list_handles ( self, handles ) > 0, L"our handles" );

#if defined ( _WIN32 )

	bool named_file = false;

	for ( const handle_row& item : handles )
		named_file = named_file || ( base::same_text ( item.type.get ( ), L"File" ) && !item.name.empty ( ) ) || ( base::same_text ( item.type.get ( ), L"Key" ) && !item.name.empty ( ) );

	verify ( tally, named_file, L"handles carry types and names" );

#endif

	environment_info environment;

	verify ( tally, read_environment ( self, environment ) && !environment.command.empty ( ) && !environment.image.empty ( ), L"command line and image" );
	verify ( tally, environment.variables.count ( ) > 3, L"environment variables" );

	base::list < base::text > split;
	const wchar_t block [ ] = { L'A', L'=', L'1', 0, L'B', L'=', L'2', 0, 0 };

	split_block ( block, 9, split );
	verify ( tally, split.count ( ) == 2 && base::same_text ( split [ 1 ].get ( ), L"B=2" ), L"split an environment block" );

}

int32_t procinfo::self_test ( wchar_t* report, int32_t room ) {

	gauge::test_tally tally;

	test_images ( tally );
	test_resources ( tally );
	test_self ( tally );

	base::writer line;

	line.add ( tally.notes.text ( ) ).add ( L"procinfo: " ).number ( tally.passed ).add ( L" passed, " ).number ( tally.failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return tally.failed;

}

#endif