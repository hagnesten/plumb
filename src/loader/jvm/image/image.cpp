#include "loader/jvm/image/image.h"
#include "loader/jvm/archive/archive.h"
#include "loader/jvm/classfile/classfile.h"
#include "loader/jvm/names/names.h"
#include "base/sort/sort.h"

bool loader::jvm::main_method ( const loader::jvm::model& source, int32_t index ) {

	const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( index ) ];

	return ( item.access & 0x0009 ) == 0x0009 && source.same ( item.owner, item.name, "main" ) && source.same ( item.owner, item.descriptor, "([Ljava/lang/String;)V" );

}

void loader::jvm::image_section_name ( const loader::jvm::model& source, int32_t owner, wchar_t* out ) {

	base::writer title;
	const wchar_t* text = nullptr;

	loader::jvm::class_title ( source, owner, title );
	text = title.text ( );

	for ( const wchar_t* at = title.text ( ); *at; at++ ) {

		if ( *at == L'.' )
			text = at + 1;

	}

	int32_t i = 0;

	for ( ; text [ i ] && i < 31; i++ )
		out [ i ] = text [ i ];

	out [ i ] = 0;

}

bool loader::jvm::parse ( binary& file ) {

	if ( !file.data || file.size < 10 )
		return false;

	const uint8_t* bytes = file.data;
	uint32_t major = ( static_cast < uint32_t > ( bytes [ 6 ] ) << 8 ) | bytes [ 7 ];
	bool single = bytes [ 0 ] == 0xCA && bytes [ 1 ] == 0xFE && bytes [ 2 ] == 0xBA && bytes [ 3 ] == 0xBE && major >= 45 && major < 128;
	bool zipped = bytes [ 0 ] == 'P' && bytes [ 1 ] == 'K' && bytes [ 2 ] == 3 && bytes [ 3 ] == 4;

	if ( !single && !zipped )
		return false;

	model* source = new model ( );
	base::list < uint64_t > starts;
	base::list < uint32_t > lengths;
	base::list < uint8_t > image;
	int32_t broken = 0;
	int32_t encrypted = 0;

	if ( single ) {

		source->data = file.data;
		source->size = file.size;
		starts.push ( 0 );
		lengths.push ( static_cast < uint32_t > ( file.size ) );

	} else {

		base::list < zip_entry > entries;
		base::list < uint8_t > unpacked;

		if ( !zip_entries ( file.data, file.size, entries ) ) {

			delete source;

			return false;

		}

		uint64_t planned = 0;

		for ( const zip_entry& item : entries ) {

			if ( zip_name_ends ( file.data, item, ".class" ) && item.size >= 24 && item.size < ( 1ull << 31 ) )
				planned += ( item.size + 15 ) & ~15ull;

		}

		if ( planned < ( 1ull << 32 ) )
			image.reserve ( static_cast < size_t > ( planned ) );

		for ( const zip_entry& item : entries ) {

			if ( !zip_name_ends ( file.data, item, ".class" ) || item.size < 24 )
				continue;

			if ( zip_encrypted ( item ) ) {

				encrypted++;

				continue;

			}

			if ( !zip_extract ( file.data, file.size, item, unpacked ) ) {

				broken++;

				continue;

			}

			uint64_t at = ( image.size ( ) + 15 ) & ~15ull;

			image.resize ( static_cast < size_t > ( at + unpacked.size ( ) ) );
			__builtin_memcpy ( image.data ( ) + at, unpacked.data ( ), unpacked.size ( ) );

			starts.push ( at );
			lengths.push ( static_cast < uint32_t > ( unpacked.size ( ) ) );

		}

		if ( starts.empty ( ) ) {

			if ( encrypted )
				file.notes.push ( base::text ( base::writer ( ).number ( encrypted ).add ( L" class entries are encrypted (ZIP encryption) and can't be read without the password." ).text ( ) ) );

			delete source;

			return false;

		}

		source->data = image.data ( );
		source->size = image.size ( );

	}

	source->base = image_base;

	for ( int32_t i = 0; i < starts.count ( ); i++ )
		source->add_class ( starts [ static_cast < size_t > ( i ) ], lengths [ static_cast < size_t > ( i ) ] );

	if ( source->classes.empty ( ) ) {

		delete source;

		return false;

	}

	source->finish ( );

	if ( zipped ) {

		file.java_image = base::move ( image );
		file.data = file.java_image.data ( );
		file.size = file.java_image.size ( );
		source->data = file.data;

	}

	file.java = source;
	file.type = single ? format::JAVA_CLASS : format::JAVA_ARCHIVE;
	file.arch = machine::JVM;
	file.base = image_base;
	file.entry = 0;
	file.sections.clear ( );
	file.functions.clear ( );

	for ( int32_t c = 0; c < source->classes.count ( ); c++ ) {

		const class_info& item = source->classes [ static_cast < size_t > ( c ) ];
		section& made = file.sections.emplace ( );

		image_section_name ( *source, c, made.name );
		made.address = image_base + item.offset;
		made.size = item.size;
		made.raw = item.size;
		made.offset = item.offset;
		made.type = kind::CODE;
		made.read = true;
		made.execute = true;

	}

	for ( int32_t index : source->by_code ) {

		const method_info& item = source->methods [ static_cast < size_t > ( index ) ];
		symbol& made = file.functions.emplace ( );
		base::writer name;
		bool entry = !file.entry && main_method ( *source, index );

		method_title ( *source, index, name );
		made.name.set ( name.text ( ) );
		made.address = image_base + item.code;
		made.type = entry ? symbol_kind::ENTRY : symbol_kind::DEBUG;

		if ( entry )
			file.entry = made.address;

	}

	base::writer line;
	const class_info& first = source->classes [ 0 ];

	if ( single ) {

		line.add ( L"Java class " );
		class_title ( *source, 0, line );
		line.add ( L", class file version " ).number ( first.major ).add ( L"." ).number ( first.minor );

		if ( first.major >= 45 )
			line.add ( L" (Java " ).number ( first.major >= 49 ? first.major - 44 : 1 ).add ( L")" );

	} else
		line.add ( L"Java archive with " ).grouped ( static_cast < uint64_t > ( source->classes.count ( ) ) ).add ( L" classes, " ).grouped ( file.size ).add ( L" bytes of class files unpacked" );

	line.add ( L": " ).grouped ( static_cast < uint64_t > ( source->methods.count ( ) ) ).add ( L" methods (" ).grouped ( static_cast < uint64_t > ( source->bodies ) ).add ( L" with code), " ).grouped ( static_cast < uint64_t > ( source->fields.count ( ) ) ).add ( L" fields" );
	file.notes.push ( base::text ( line.text ( ) ) );

	if ( broken || source->skipped )
		file.notes.push ( base::text ( base::writer ( ).number ( broken + source->skipped ).add ( L" class entries couldn't be unpacked or parsed and were skipped." ).text ( ) ) );

	if ( encrypted )
		file.notes.push ( base::text ( base::writer ( ).number ( encrypted ).add ( L" class entries are encrypted (ZIP encryption) and were skipped; they can't be read without the password." ).text ( ) ) );

	for ( const symbol& item : file.functions ) {

		if ( item.type == symbol_kind::ENTRY ) {

			file.notes.push ( base::text ( base::writer ( ).add ( L"Entry point " ).add ( item.name.get ( ) ).text ( ) ) );

			break;

		}

	}

	return true;

}

void loader::jvm::add_strings ( binary& file ) {

	if ( !file.java )
		return;

	const model& source = *file.java;
	base::list < found_string > made;

	for ( int32_t c = 0; c < source.classes.count ( ); c++ ) {

		const class_info& owner = source.classes [ static_cast < size_t > ( c ) ];

		for ( uint32_t i = 1; i < owner.pool_count; i++ ) {

			const pool_entry* item = source.entry ( c, i );
			const pool_entry* text = item && item->tag == POOL_STRING ? source.entry ( c, item->a ) : nullptr;

			if ( !text || text->tag != POOL_UTF8 || !text->a )
				continue;

			found_string& entry = made.emplace ( );

			entry.offset = text->offset + 3;
			entry.length = text->a;

		}

	}

	if ( made.empty ( ) )
		return;

	base::sort ( made.data ( ), made.count ( ), [ ] ( const found_string& a, const found_string& b ) { return a.offset < b.offset; } );

	base::list < found_string > merged;
	int32_t a = 0;
	int32_t b = 0;

	merged.reserve ( file.strings.size ( ) + made.size ( ) );

	while ( a < file.strings.count ( ) || b < made.count ( ) ) {

		if ( b < made.count ( ) && b > 0 && made [ static_cast < size_t > ( b ) ].offset == made [ static_cast < size_t > ( b - 1 ) ].offset ) {

			b++;

			continue;

		}

		if ( b >= made.count ( ) || ( a < file.strings.count ( ) && file.strings [ static_cast < size_t > ( a ) ].offset < made [ static_cast < size_t > ( b ) ].offset ) ) {

			merged.push ( file.strings [ static_cast < size_t > ( a++ ) ] );

			continue;

		}

		if ( a < file.strings.count ( ) && file.strings [ static_cast < size_t > ( a ) ].offset == made [ static_cast < size_t > ( b ) ].offset )
			a++;

		merged.push ( made [ static_cast < size_t > ( b++ ) ] );

	}

	file.strings = base::move ( merged );

}

void loader::jvm::release ( binary& file ) {

	delete file.java;
	file.java = nullptr;

}
