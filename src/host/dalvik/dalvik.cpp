#ifdef PLUMB_HARNESS

#include "host/dalvik/dalvik.h"
#include "host/bytecode/bytecode.h"
#include "analysis/bytecode/bytecode.h"
#include "loader/dexlines/dexlines.h"

void host::dalvik_text_line ( base::list < char >& out, uint64_t address, const wchar_t* text, const wchar_t* note, uint8_t depth ) {

	base::writer line;

	line.hex ( address ).add ( L"|" );

	for ( uint8_t k = 0; k < depth; k++ )
		line.add ( L"    " );

	line.add ( text );

	if ( note && note [ 0 ] )
		line.add ( L"  " ).add ( note );

	bytecode_emit ( out, line );

}

void host::dalvik_head_text ( const analysis::database& db, uint64_t function, base::list < char >& out ) {

	if ( db.cpu != analysis::isa::DALVIK || !db.file || !db.file->dex )
		return;

	base::list < loader::dex_line > lines;

	loader::dex_head_lines ( *db.file->dex, function, lines );

	for ( const loader::dex_line& item : lines )
		dalvik_text_line ( out, function, item.text.get ( ), item.note.get ( ), item.depth );

}

void host::dalvik_event_text ( const analysis::database& db, uint64_t address, base::list < char >& out ) {

	if ( db.cpu != analysis::isa::DALVIK || !db.file || !db.file->dex )
		return;

	const analysis::bytecode_event* first = nullptr;
	int32_t count = analysis::bytecode_events_at ( db, address, first );
	int32_t part = loader::dex_part_at ( *db.file->dex, address );

	if ( part < 0 )
		return;

	for ( int32_t i = 0; i < count; i++ ) {

		loader::dex_debug_event event;
		base::writer text;
		base::writer note;

		event.reg = first [ i ].reg;
		event.value = first [ i ].value;
		event.type = first [ i ].type;
		event.signature = first [ i ].signature;
		event.kind = static_cast < loader::dex_event_kind > ( first [ i ].kind );
		loader::dex_event_text ( db.file->dex->parts [ static_cast < size_t > ( part ) ], event, text, note );
		dalvik_text_line ( out, address, text.text ( ), note.text ( ), 0 );

	}

}

void host::dalvik_class_text ( const analysis::database& db, base::list < char >& out ) {

	if ( db.cpu != analysis::isa::DALVIK || !db.file || !db.file->dex )
		return;

	const loader::dex_image& image = *db.file->dex;

	for ( uint32_t p = 0; p < image.parts.size ( ); p++ ) {

		const loader::dex_part& part = image.parts [ p ];
		base::list < uint8_t > seen;

		seen.fill ( part.class_count, 0 );

		for ( const loader::dex_head& item : image.heads ) {

			if ( item.part == p && item.def < seen.size ( ) )
				seen [ item.def ] = 1;

		}

		for ( uint32_t c = 0; c < part.class_count; c++ ) {

			if ( seen [ c ] )
				continue;

			base::list < loader::dex_line > lines;
			base::writer line;
			uint64_t address = part.offset + part.class_defs + c * 32ull;

			loader::dex_class_lines ( part, c, lines );
			bytecode_emit ( out, line );
			line.hex ( address ).add ( L" <" );
			loader::dex_type ( part, loader::dex_u32 ( part, part.class_defs + c * 32ull ), line );
			line.add ( L">:" );
			bytecode_emit ( out, line );

			for ( const loader::dex_line& item : lines )
				dalvik_text_line ( out, address, item.text.get ( ), item.note.get ( ), item.depth );

		}

	}

}

#endif
