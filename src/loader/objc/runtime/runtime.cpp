#include "loader/objc/runtime/runtime.h"
#include "base/strings/strings.h"

bool loader::objc_reader::bytes ( uint64_t address, uint8_t* out, uint32_t count ) const {

	uint64_t offset = 0;

	if ( !file->offset_of ( address, offset ) || offset + count > file->size )
		return false;

	for ( uint32_t i = 0; i < count; i++ )
		out [ i ] = file->data [ offset + i ];

	return true;

}

bool loader::objc_reader::u32 ( uint64_t address, uint32_t& out ) const {

	uint8_t raw [ 4 ];

	if ( !bytes ( address, raw, 4 ) )
		return false;

	out = static_cast < uint32_t > ( raw [ 0 ] ) | static_cast < uint32_t > ( raw [ 1 ] ) << 8 | static_cast < uint32_t > ( raw [ 2 ] ) << 16 | static_cast < uint32_t > ( raw [ 3 ] ) << 24;

	return true;

}

uint64_t loader::objc_reader::decode ( uint64_t raw ) const {

	if ( !wide )
		return raw >= low && raw < high ? raw : 0;

	if ( raw >= low && raw < high )
		return raw;

	uint64_t target = 0;

	if ( arm64e ) {

		if ( ( raw >> 62 ) & 1 )
			return 0;

		target = ( raw >> 63 ) ? raw & 0xFFFFFFFFull : raw & 0x7FFFFFFFFFFull;

	} else {

		if ( raw >> 63 )
			return 0;

		target = ( raw & 0xFFFFFFFFFull ) | ( ( ( raw >> 36 ) & 0xFF ) << 56 );

	}

	if ( target >= low && target < high )
		return target;

	if ( base + target >= low && base + target < high )
		return base + target;

	return 0;

}

bool loader::objc_reader::pointer ( uint64_t address, uint64_t& out ) const {

	uint8_t raw [ 8 ] = { };

	if ( !bytes ( address, raw, wide ? 8 : 4 ) )
		return false;

	uint64_t value = 0;

	for ( int32_t i = 0; i < ( wide ? 8 : 4 ); i++ )
		value |= static_cast < uint64_t > ( raw [ i ] ) << ( i * 8 );

	out = decode ( value );

	return out != 0;

}

int32_t loader::objc_reader::text ( uint64_t address, wchar_t* out, int32_t room ) const {

	uint64_t offset = 0;
	int32_t n = 0;

	if ( address && file->offset_of ( address, offset ) ) {

		while ( offset < file->size && n < room - 1 ) {

			uint8_t c = file->data [ offset++ ];

			if ( !c )
				break;

			if ( c < 0x20 || c > 0x7E ) {

				n = 0;

				break;

			}

			out [ n++ ] = static_cast < wchar_t > ( c );

		}

	}

	out [ n ] = 0;

	return n;

}

bool loader::objc_section ( const binary& file, const wchar_t* name, uint64_t& address, uint64_t& size ) {

	for ( const section& item : file.sections ) {

		const wchar_t* comma = item.name;

		while ( *comma && *comma != L',' )
			comma++;

		if ( *comma && base::same_text ( comma + 1, name ) && item.raw ) {

			address = item.address;
			size = item.raw;

			return true;

		}

	}

	return false;

}

bool loader::objc_methods ( const objc_reader& r, uint64_t list, base::list < objc_method >& out ) {

	out.clear ( );

	uint32_t flags = 0;
	uint32_t count = 0;

	if ( !list || !r.u32 ( list, flags ) || !r.u32 ( list + 4, count ) || count > 65536 )
		return false;

	bool relative = ( flags & 0x80000000u ) != 0;
	bool direct = ( flags & 0x40000000u ) != 0;
	uint64_t entry = flags & 0xFFFCu;
	uint64_t width = r.wide ? 8 : 4;

	if ( entry < ( relative ? 12u : width * 3 ) )
		return false;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint64_t at = list + 8 + i * entry;
		uint64_t name = 0;
		uint64_t imp = 0;

		if ( relative ) {

			uint32_t name_offset = 0;
			uint32_t imp_offset = 0;

			if ( !r.u32 ( at, name_offset ) || !r.u32 ( at + 8, imp_offset ) )
				return false;

			uint64_t reference = at + static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( name_offset ) ) );

			imp = imp_offset ? at + 8 + static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( imp_offset ) ) ) : 0;

			if ( direct )
				name = reference;
			else if ( !r.pointer ( reference, name ) )
				continue;

		} else {

			r.pointer ( at, name );
			r.pointer ( at + width * 2, imp );

		}

		wchar_t text [ 512 ];

		if ( !r.text ( name, text, 512 ) )
			continue;

		objc_method& made = out.emplace ( );

		made.name.set ( text );
		made.imp = r.file->arch == machine::ARM ? imp & ~1ull : imp;

	}

	return true;

}

bool loader::objc_class_name ( const objc_reader& r, uint64_t klass, wchar_t* out, int32_t room, uint64_t& ro, bool& meta ) {

	out [ 0 ] = 0;
	ro = 0;
	meta = false;

	uint64_t width = r.wide ? 8 : 4;
	uint64_t data = 0;
	uint32_t flags = 0;
	uint64_t name = 0;

	if ( !klass || !r.pointer ( klass + width * 4, data ) )
		return false;

	ro = data & ( r.wide ? 0x00007FFFFFFFFFF8ull : ~3ull );

	if ( !r.u32 ( ro, flags ) || !r.pointer ( ro + ( r.wide ? 24 : 16 ), name ) )
		return false;

	meta = ( flags & 1 ) != 0;

	return r.text ( name, out, room ) > 0;

}

bool loader::objc_import_name ( const binary& file, uint64_t slot, wchar_t* out, int32_t room ) {

	for ( const import& item : file.imports ) {

		if ( item.slot != slot || item.name.empty ( ) )
			continue;

		const wchar_t* text = item.name.get ( );
		static const wchar_t* const prefixes [ 4 ] = { L"_OBJC_CLASS_$_", L"OBJC_CLASS_$_", L"_OBJC_METACLASS_$_", L"OBJC_METACLASS_$_" };

		for ( const wchar_t* prefix : prefixes ) {

			int32_t length = base::text_length ( prefix );

			if ( base::starts_with ( text, base::text_length ( text ), prefix ) ) {

				text += length;

				break;

			}

		}

		base::copy_text ( text, out, room );

		return true;

	}

	return false;

}

void loader::objc_name_imp ( binary& file, uint64_t imp, const wchar_t* text ) {

	if ( !imp )
		return;

	int32_t place = file.section_at ( imp );

	if ( place < 0 || !file.sections [ static_cast < size_t > ( place ) ].execute )
		return;

	int32_t low = 0;
	int32_t high = file.functions.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( file.functions [ static_cast < size_t > ( middle ) ].address < imp )
			low = middle + 1;
		else
			high = middle;

	}

	if ( low < file.functions.count ( ) && file.functions [ static_cast < size_t > ( low ) ].address == imp ) {

		symbol& item = file.functions [ static_cast < size_t > ( low ) ];

		if ( item.name.empty ( ) )
			item.name.set ( text );

		return;

	}

	symbol made;

	made.name.set ( text );
	made.address = imp;
	made.type = symbol_kind::DEBUG;
	file.functions.insert ( static_cast < size_t > ( low ), made );

}

void loader::objc_add_label ( binary& file, uint64_t address, const wchar_t* text ) {

	int32_t low = 0;
	int32_t high = file.labels.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( file.labels [ static_cast < size_t > ( middle ) ].address < address )
			low = middle + 1;
		else
			high = middle;

	}

	if ( low < file.labels.count ( ) && file.labels [ static_cast < size_t > ( low ) ].address == address )
		return;

	symbol made;

	made.name.set ( text );
	made.address = address;
	made.type = symbol_kind::DEBUG;
	file.labels.insert ( static_cast < size_t > ( low ), made );

}

int32_t loader::objc_apply ( binary& file, objc_counts& counts ) {

	counts = objc_counts ( );

	if ( file.type != format::MACHO32 && file.type != format::MACHO64 )
		return 0;

	objc_reader r;

	r.file = &file;
	r.wide = file.wide ( );
	r.arm64e = file.macho_cpu == 0x0100000Cu && ( file.macho_subtype & 0xFF ) == 2;
	r.low = file.low ( );
	r.high = file.high ( );
	r.base = file.base;

	uint64_t width = r.wide ? 8 : 4;
	uint64_t address = 0;
	uint64_t size = 0;
	base::list < objc_method > methods;
	wchar_t name [ 256 ];
	wchar_t owner [ 256 ];

	auto name_all = [ & ] ( uint64_t list, const wchar_t* who, wchar_t sign ) {

		if ( !objc_methods ( r, list, methods ) )
			return;

		for ( const objc_method& item : methods ) {

			base::writer text;

			text.add ( sign ).add ( L"[" ).add ( who ).add ( L" " ).add ( item.name.get ( ) ).add ( L"]" );
			objc_name_imp ( file, item.imp, text.text ( ) );
			counts.methods++;

		}

	};

	if ( objc_section ( file, L"__objc_classlist", address, size ) ) {

		for ( uint64_t at = address; at + width <= address + size; at += width ) {

			uint64_t klass = 0;
			uint64_t ro = 0;
			bool meta = false;

			if ( !r.pointer ( at, klass ) || !objc_class_name ( r, klass, name, 256, ro, meta ) )
				continue;

			counts.classes++;
			objc_add_label ( file, klass, base::writer ( ).add ( L"_OBJC_CLASS_$_" ).add ( name ).text ( ) );

			uint64_t list = 0;

			if ( r.pointer ( ro + ( r.wide ? 32 : 20 ), list ) )
				name_all ( list, name, L'-' );

			uint64_t isa = 0;
			uint64_t meta_ro = 0;

			if ( r.pointer ( klass, isa ) && objc_class_name ( r, isa, owner, 256, meta_ro, meta ) && meta ) {

				objc_add_label ( file, isa, base::writer ( ).add ( L"_OBJC_METACLASS_$_" ).add ( name ).text ( ) );

				if ( r.pointer ( meta_ro + ( r.wide ? 32 : 20 ), list ) )
					name_all ( list, name, L'+' );

			}

		}

	}

	if ( objc_section ( file, L"__objc_catlist", address, size ) ) {

		for ( uint64_t at = address; at + width <= address + size; at += width ) {

			uint64_t category = 0;
			uint64_t text = 0;
			uint64_t klass = 0;
			wchar_t label [ 256 ];

			if ( !r.pointer ( at, category ) || !r.pointer ( category, text ) || !r.text ( text, label, 256 ) )
				continue;

			uint64_t ro = 0;
			bool meta = false;

			if ( !( r.pointer ( category + width, klass ) && objc_class_name ( r, klass, owner, 256, ro, meta ) ) && !objc_import_name ( file, category + width, owner, 256 ) )
				base::copy_text ( L"?", owner, 256 );

			base::writer who;

			who.add ( owner ).add ( L"(" ).add ( label ).add ( L")" );
			counts.categories++;

			uint64_t list = 0;

			if ( r.pointer ( category + width * 2, list ) )
				name_all ( list, who.text ( ), L'-' );

			if ( r.pointer ( category + width * 3, list ) )
				name_all ( list, who.text ( ), L'+' );

		}

	}

	if ( objc_section ( file, L"__objc_selrefs", address, size ) ) {

		for ( uint64_t at = address; at + width <= address + size; at += width ) {

			uint64_t text = 0;

			if ( !r.pointer ( at, text ) || !r.text ( text, name, 256 ) )
				continue;

			objc_add_label ( file, at, base::writer ( ).add ( L"selRef_" ).add ( name ).text ( ) );
			counts.selectors++;

		}

	}

	static const wchar_t* const references [ 2 ] = { L"__objc_classrefs", L"__objc_superrefs" };

	for ( int32_t k = 0; k < 2; k++ ) {

		if ( !objc_section ( file, references [ k ], address, size ) )
			continue;

		for ( uint64_t at = address; at + width <= address + size; at += width ) {

			uint64_t klass = 0;
			uint64_t ro = 0;
			bool meta = false;

			if ( !( r.pointer ( at, klass ) && objc_class_name ( r, klass, name, 256, ro, meta ) ) && !objc_import_name ( file, at, name, 256 ) )
				continue;

			objc_add_label ( file, at, base::writer ( ).add ( k ? L"superRef_" : L"classRef_" ).add ( name ).text ( ) );
			counts.references++;

		}

	}

	if ( counts.classes || counts.categories || counts.selectors ) {

		base::writer line;

		line.add ( L"Objective-C: " ).number ( counts.classes ).add ( counts.classes == 1 ? L" class, " : L" classes, " ).number ( counts.categories ).add ( counts.categories == 1 ? L" category, " : L" categories, " ).number ( counts.methods ).add ( counts.methods == 1 ? L" method, " : L" methods, " ).number ( counts.selectors ).add ( counts.selectors == 1 ? L" selector reference." : L" selector references." );
		file.notes.push ( base::text ( line.text ( ) ) );

	}

	return counts.methods;

}