#include "loader/crash/image/image.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

loader::crash_image& loader::crash_attach ( binary& file ) {

	if ( !file.crash )
		file.crash = new crash_image ( );

	return *file.crash;

}

void loader::crash_release ( binary& file ) {

	delete file.crash;
	file.crash = nullptr;

}

const wchar_t* loader::crash_base_name ( const wchar_t* path ) {

	const wchar_t* tail = path;

	for ( const wchar_t* at = path; at && *at; at++ ) {

		if ( *at == L'\\' || *at == L'/' )
			tail = at + 1;

	}

	return tail ? tail : L"";

}

void loader::crash_label_text ( const wchar_t* path, wchar_t* out, int32_t room ) {

	const wchar_t* tail = crash_base_name ( path );
	int32_t k = 0;

	if ( *tail >= L'0' && *tail <= L'9' && k < room - 1 )
		out [ k++ ] = L'_';

	for ( ; *tail && k < room - 1; tail++ ) {

		wchar_t c = *tail;
		bool plain = ( c >= L'a' && c <= L'z' ) || ( c >= L'A' && c <= L'Z' ) || ( c >= L'0' && c <= L'9' ) || c == L'_';

		out [ k++ ] = plain ? c : L'_';

	}

	out [ k ] = 0;

}

void loader::crash_add_label ( binary& file, const wchar_t* name, uint64_t address ) {

	if ( !name || !name [ 0 ] )
		return;

	symbol& item = file.labels.emplace ( );

	item.name.set ( name );
	item.address = address;
	item.type = symbol_kind::DEBUG;

}

void loader::crash_sort_labels ( binary& file ) {

	base::sort ( file.labels.data ( ), file.labels.count ( ), [ ] ( const symbol& a, const symbol& b ) { return a.address < b.address; } );

	int32_t kept = 0;

	for ( int32_t i = 0; i < file.labels.count ( ); i++ ) {

		if ( kept && file.labels [ static_cast < size_t > ( kept - 1 ) ].address == file.labels [ static_cast < size_t > ( i ) ].address )
			continue;

		if ( kept != i )
			file.labels [ static_cast < size_t > ( kept ) ] = base::move ( file.labels [ static_cast < size_t > ( i ) ] );

		kept++;

	}

	file.labels.resize ( static_cast < size_t > ( kept ) );

}

void loader::crash_section_name ( section& item, const wchar_t* text ) {

	int32_t k = 0;

	for ( ; text && text [ k ] && k < 31; k++ )
		item.name [ k ] = text [ k ];

	item.name [ k ] = 0;

}

int32_t loader::crash_module_at ( const crash_image& image, uint64_t address ) {

	for ( int32_t i = 0; i < image.modules.count ( ); i++ ) {

		const crash_module& item = image.modules [ static_cast < size_t > ( i ) ];

		if ( !item.unloaded && address >= item.base && address - item.base < item.size )
			return i;

	}

	return -1;

}

void loader::crash_place ( const crash_image& image, uint64_t address, base::writer& out ) {

	int32_t owner = crash_module_at ( image, address );

	if ( owner < 0 ) {

		out.add ( L"0x" ).hex ( address );

		return;

	}

	const crash_module& item = image.modules [ static_cast < size_t > ( owner ) ];

	out.add ( item.name.get ( ) ).add ( L"+0x" ).hex ( address - item.base );

}

void loader::crash_apply_layout ( crash_image& image, crash_thread& thread, const crash_layout* layout, int32_t count, const uint8_t* bytes, uint64_t room, bool big ) {

	thread.first = image.registers.count ( );
	thread.count = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		const crash_layout& slot = layout [ i ];

		if ( static_cast < uint64_t > ( slot.offset ) + slot.width > room )
			continue;

		uint64_t value = 0;

		for ( int32_t b = 0; b < slot.width; b++ ) {

			uint64_t piece = bytes [ slot.offset + b ];

			value |= big ? piece << ( ( slot.width - 1 - b ) * 8 ) : piece << ( b * 8 );

		}

		crash_register& item = image.registers.emplace ( );

		base::copy_text ( slot.name, item.name, 12 );
		item.value = value;
		item.width = slot.width;
		thread.count++;

		if ( slot.role == 1 )
			thread.pc = value;
		else if ( slot.role == 2 )
			thread.sp = value;

	}

	thread.context = thread.count > 0;

}

void loader::crash_register_notes ( binary& file, const crash_image& image, int32_t thread ) {

	if ( thread < 0 || thread >= image.threads.count ( ) )
		return;

	const crash_thread& item = image.threads [ static_cast < size_t > ( thread ) ];

	if ( !item.context )
		return;

	base::writer line;
	int32_t on_line = 0;

	for ( int32_t i = 0; i < item.count; i++ ) {

		const crash_register& value = image.registers [ static_cast < size_t > ( item.first + i ) ];

		line.add ( L"  " ).add ( value.name ).add ( L"=" ).hex ( value.value, value.width * 2 );
		on_line++;

		if ( on_line == 4 || i + 1 == item.count ) {

			file.notes.emplace ( ).set ( line.text ( ) );
			line.clear ( );
			on_line = 0;

		}

	}

	crash_vector_notes ( file, image, thread );

}

void loader::crash_begin_vectors ( crash_image& image, crash_thread& thread ) {

	thread.first_vector = image.vectors.count ( );
	thread.vector_count = 0;

}

void loader::crash_add_vector ( crash_image& image, crash_thread& thread, const wchar_t* name, int32_t number, const uint8_t* bytes, uint8_t width, uint8_t kind ) {

	if ( thread.first_vector + thread.vector_count != image.vectors.count ( ) )
		crash_begin_vectors ( image, thread );

	crash_vector& item = image.vectors.emplace ( );
	base::writer label;

	label.add ( name );

	if ( number >= 0 )
		label.number ( number );

	base::copy_text ( label.text ( ), item.name, 12 );
	item.width = static_cast < uint8_t > ( base::min ( static_cast < int32_t > ( width ), 64 ) );
	item.kind = kind;

	for ( int32_t i = 0; i < item.width; i++ )
		item.bytes [ i ] = bytes ? bytes [ i ] : 0;

	thread.vector_count++;

}

const loader::crash_vector* loader::crash_vector_named ( const crash_image& image, int32_t thread, const wchar_t* name ) {

	if ( thread < 0 || thread >= image.threads.count ( ) )
		return nullptr;

	const crash_thread& item = image.threads [ static_cast < size_t > ( thread ) ];

	for ( int32_t i = 0; i < item.vector_count; i++ ) {

		const crash_vector& value = image.vectors [ static_cast < size_t > ( item.first_vector + i ) ];

		if ( base::same_text ( value.name, name ) )
			return &value;

	}

	return nullptr;

}

void loader::crash_vector_text ( const crash_vector& item, base::writer& out ) {

	for ( int32_t i = item.width - 1; i >= 0; i-- ) {

		out.hex ( item.bytes [ i ], 2 );

		if ( item.kind == 0 && i && ( i % 8 ) == 0 )
			out.add ( L'_' );

	}

}

void loader::crash_vector_notes ( binary& file, const crash_image& image, int32_t thread ) {

	if ( thread < 0 || thread >= image.threads.count ( ) )
		return;

	const crash_thread& item = image.threads [ static_cast < size_t > ( thread ) ];
	base::writer line;
	int32_t on_line = 0;

	for ( int32_t i = 0; i < item.vector_count; i++ ) {

		const crash_vector& value = image.vectors [ static_cast < size_t > ( item.first_vector + i ) ];
		int32_t per_line = value.width > 16 ? 1 : ( value.width > 8 ? 2 : 4 );

		if ( on_line && ( on_line >= per_line || line.size ( ) > 1800 ) ) {

			file.notes.emplace ( ).set ( line.text ( ) );
			line.clear ( );
			on_line = 0;

		}

		line.add ( L"  " ).add ( value.name ).add ( L"=" );
		crash_vector_text ( value, line );
		on_line++;

	}

	if ( on_line )
		file.notes.emplace ( ).set ( line.text ( ) );

}

void loader::crash_symbol_notes ( binary& file, const crash_image& image ) {

	base::writer line;
	int32_t on_line = 0;

	for ( const crash_module& item : image.modules ) {

		if ( item.unloaded || ( !item.symbols && !item.from_disk ) )
			continue;

		if ( !on_line )
			line.add ( L"Symbols:" );

		line.add ( on_line ? L", " : L" " ).add ( item.name.get ( ) ).add ( L" " ).grouped ( static_cast < uint64_t > ( item.symbols ) );

		if ( item.from_disk )
			line.add ( L" from " ).add ( item.disk_path.get ( ) );
		else
			line.add ( L" from memory" );

		on_line++;

		if ( on_line == 6 || line.size ( ) > 1500 ) {

			line.add ( L"." );
			file.notes.emplace ( ).set ( line.text ( ) );
			line.clear ( );
			on_line = 0;

		}

	}

	if ( on_line ) {

		line.add ( L"." );
		file.notes.emplace ( ).set ( line.text ( ) );

	}

}

void loader::crash_sort_sections ( binary& file ) {

	if ( file.sections.count ( ) < 3 )
		return;

	base::sort ( file.sections.data ( ) + 1, file.sections.count ( ) - 1, [ ] ( const section& a, const section& b ) { return a.address < b.address; } );

}

void loader::crash_name_sections ( binary& file, const crash_image& image, bool decimal ) {

	for ( int32_t i = 1; i < file.sections.count ( ); i++ ) {

		section& item = file.sections [ static_cast < size_t > ( i ) ];
		int32_t owner = crash_module_at ( image, item.address );

		if ( owner >= 0 ) {

			crash_section_name ( item, image.modules [ static_cast < size_t > ( owner ) ].name.get ( ) );

			continue;

		}

		for ( const crash_thread& thread : image.threads ) {

			uint64_t low = item.address;
			uint64_t high = item.address + base::max ( item.size, item.raw );
			bool holds = ( thread.sp >= low && thread.sp < high ) || ( thread.stack_size && thread.stack >= low && thread.stack < high );

			if ( !holds )
				continue;

			base::writer label;

			label.add ( L"stack " );

			if ( decimal )
				label.number ( thread.id );
			else
				label.hex ( thread.id );

			crash_section_name ( item, label.text ( ) );

			break;

		}

	}

}
