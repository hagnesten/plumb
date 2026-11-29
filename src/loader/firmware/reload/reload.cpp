#include "loader/firmware/reload/reload.h"
#include "loader/firmware/vectors/vectors.h"
#include "loader/hex/hex.h"
#include "loader/wasm/wasm.h"
#include "loader/dex/dex.h"
#include "loader/clr/image/image.h"
#include "loader/jvm/image/image.h"
#include "loader/crash/image/image.h"
#include "base/sort/sort.h"

void loader::raw_place_section ( binary& file, const wchar_t* name, uint64_t address, uint64_t offset, uint64_t length, bool code ) {

	section& item = file.sections.emplace ( );

	crash_section_name ( item, name );
	item.address = address;
	item.offset = offset;
	item.size = length;
	item.raw = length;
	item.read = true;
	item.write = !code;
	item.execute = code;
	item.type = code ? kind::CODE : kind::DATA;

}

int32_t loader::raw_cortex_handlers ( binary& file ) {

	if ( file.sections.count ( ) < 2 )
		return 0;

	hex_image view;

	for ( int32_t i = 1; i < file.sections.count ( ); i++ ) {

		const section& item = file.sections [ static_cast < size_t > ( i ) ];
		hex_run& run = view.runs.emplace ( );
		uint64_t take = base::min ( item.raw, static_cast < uint64_t > ( 0x400 ) );

		run.address = item.address;
		run.offset = view.bytes.size ( );
		run.size = take;

		for ( uint64_t k = 0; k < take; k++ )
			view.bytes.push ( file.byte ( item.offset + k ) );

	}

	int32_t vectors = hex_cortex_vectors ( view );

	if ( !vectors )
		return 0;

	uint64_t low = view.runs [ 0 ].address;
	wchar_t scratch [ 32 ];
	bool ok = false;

	mapping& table = file.mappings.emplace ( );

	table.address = low;
	table.kind = 'd';

	mapping& code = file.mappings.emplace ( );

	code.address = low + static_cast < uint64_t > ( vectors ) * 4;
	code.kind = 't';

	for ( int32_t v = 1; v < vectors; v++ ) {

		uint32_t target = hex_read_le32 ( view, low + static_cast < uint64_t > ( v ) * 4, ok );
		const wchar_t* label = hex_vector_name ( v, scratch );

		if ( !ok || !target || !label )
			continue;

		bool seen = false;

		for ( const symbol& existing : file.functions )
			seen = seen || existing.address == ( target & ~1u );

		if ( seen )
			continue;

		symbol& item = file.functions.emplace ( );

		item.name.set ( label );
		item.address = target & ~1u;
		item.type = v == 1 ? symbol_kind::ENTRY : symbol_kind::EXPORT;

	}

	file.entry = hex_read_le32 ( view, low + 4, ok ) & ~1u;

	return vectors;

}

bool loader::binary::reload_raw ( const raw_options& options ) {

	if ( !loaded ( ) || !data || !size )
		return false;

	bool decoded = type == format::INTEL_HEX || type == format::SREC;
	base::list < section > runs;
	uint64_t old_entry = entry;

	if ( decoded ) {

		for ( const section& item : sections ) {

			if ( item.raw && item.type != kind::HEADER )
				runs.push ( item );

		}

	}

	wasm_release ( *this );
	dex_release ( *this );
	clr::release ( *this );
	jvm::release ( *this );
	crash_release ( *this );

	if ( !decoded && region.data ) {

		data = region.data;
		size = region.size;
		owned.clear ( );
		java_image.clear ( );

	}

	sections.clear ( );
	labels.clear ( );
	notes.clear ( );
	modules.clear ( );
	imports.clear ( );
	exports.clear ( );
	functions.clear ( );
	mappings.clear ( );
	strings.clear ( );
	pe_offset = 0;
	optional_offset = 0;
	optional_size = 0;
	header_size = 0;
	subsystem = 0;
	characteristics = 0;
	dll_flags = 0;
	stamp = 0;
	dll = false;
	directory_count = 0;
	debug_path.set ( L"" );
	debug_known = false;
	debug_age = 0;
	symbol_file.set ( L"" );
	macho_cpu = 0;
	macho_subtype = 0;
	global_pointer = 0;
	small_data2 = 0;
	machine_flags = 0;
	thumb_entry = false;
	code_bits = options.bits;
	paragraphs.clear ( );
	elf_type = 0;
	elf_machine = 0;

	if ( !decoded )
		type = format::RAW;

	arch = options.has_arch ? options.arch : machine::UNKNOWN;
	elf_big = options.big;
	wide_layout = options.wide;

	uint64_t lowest = decoded && !runs.empty ( ) ? runs [ 0 ].address : 0;
	uint64_t shift = decoded && options.has_base ? options.base - lowest : 0;
	bool code = arch != machine::UNKNOWN;

	base = decoded ? lowest + shift : options.base;

	section& head = sections.emplace ( );

	crash_section_name ( head, decoded ? L"HEX" : L"RAW" );
	head.address = base;
	head.type = kind::HEADER;
	head.read = true;

	if ( decoded ) {

		for ( int32_t i = 0; i < runs.count ( ); i++ ) {

			const section& run = runs [ static_cast < size_t > ( i ) ];
			base::writer label;

			label.add ( L"segment" ).number ( i );
			raw_place_section ( *this, label.text ( ), run.address + shift, run.offset, run.raw, code );

		}

	} else
		raw_place_section ( *this, code ? L"code" : L"file", base, 0, size, code );

	entry = 0;

	if ( options.thumb ) {

		thumb_entry = true;

		if ( !raw_cortex_handlers ( *this ) ) {

			mapping& start = mappings.emplace ( );

			start.address = base;
			start.kind = 't';

		}

	}

	if ( code && !options.thumb )
		raw_vectors ( *this );

	if ( options.has_entry )
		entry = options.entry;
	else if ( !entry )
		entry = decoded && old_entry ? old_entry + shift : base;

	if ( code ) {

		bool seen = false;

		for ( const symbol& existing : functions )
			seen = seen || existing.address == entry;

		if ( !seen ) {

			symbol& start = functions.emplace ( );

			start.name.set ( L"start" );
			start.address = entry;
			start.type = symbol_kind::ENTRY;

		}

	}

	if ( !mappings.empty ( ) )
		base::sort ( mappings.data ( ), mappings.count ( ), [ ] ( const mapping& a, const mapping& b ) { return a.address < b.address; } );

	raw_options shown = options;
	base::writer line;

	shown.base = base;
	shown.entry = entry;
	shown.has_entry = true;
	line.add ( L"Loaded as raw " );
	raw_options_text ( shown, line );
	line.add ( code ? L". Code is disassembled and analyzed from the entry." : L". No processor chosen, so the bytes show as data." );
	note ( line.text ( ) );

	scan_strings ( );

	return true;

}
