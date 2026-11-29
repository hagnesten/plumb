#include "decompiler/dalvik/classes/classes.h"
#include "decompiler/dalvik/body/body.h"
#include "decompiler/java/types/types.h"
#include "decompiler/java/expressions/expressions.h"
#include "decompiler/java/headers/headers.h"
#include "decompiler/java/pipeline/pipeline.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

void decompiler::dalvik::header_only ( java::method_state& state, const loader::dex_part& part, uint32_t method, uint32_t access ) {

	state.owner = dotted_class ( state, part, method_class ( part, method ) );
	state.method_name = string_of ( state, part, method_name ( part, method ) );
	state.is_static = ( access & 0x0008 ) != 0;
	state.is_ctor = java::text_is ( state, state.method_name, L"<init>" );
	state.is_init = java::text_is ( state, state.method_name, L"<clinit>" );
	proto_of ( state, part, method_proto ( part, method ), state.result, state.params );

	for ( int32_t i = 0; i < state.params.count ( ); i++ )
		state.param_names.push ( -1 );

}

bool decompiler::dalvik::print_method ( const loader::dex_image& image, const loader::binary& file, uint32_t part, uint32_t method, uint32_t access, java::text_sink& sink ) {

	java::method_state* state = new java::method_state ( );
	uint64_t item = loader::dex_method_code ( image, part, method );
	int32_t index = item ? loader::dex_method_index ( image, item ) : -1;
	bool ok = false;

	if ( index >= 0 && image.methods [ static_cast < size_t > ( index ) ].item != item )
		index = -1;

	if ( index >= 0 )
		ok = build_method ( *state, image, file, index );
	else
		header_only ( *state, image.parts [ part ], method, access );

	java::signature_parts parts;
	uint32_t def_access = 0;

	if ( index >= 0 ) {

		const loader::dex_part& owner = image.parts [ part ];

		def_access = loader::dex_u32 ( owner, class_def ( owner, image.methods [ static_cast < size_t > ( index ) ].def ) + 4 );

	} else {

		const loader::dex_part& owner = image.parts [ part ];
		uint32_t type = method_class ( owner, method );

		for ( uint32_t d = 0; d < owner.class_count; d++ ) {

			if ( loader::dex_u32 ( owner, class_def ( owner, d ) ) == type )
				def_access = loader::dex_u32 ( owner, class_def ( owner, d ) + 4 );

		}

	}

	parts.access = access;
	parts.interface_owner = ( def_access & 0x0200 ) != 0;
	parts.body = index >= 0;

	uint64_t address = index >= 0 ? image.methods [ static_cast < size_t > ( index ) ].item : 0;

	java::sink_begin ( sink, address );
	java::print_signature ( *state, sink, parts );

	if ( index < 0 ) {

		java::sink_put ( sink, L";" );
		java::sink_end ( sink );
		delete state;

		return true;

	}

	java::sink_put ( sink, L" {" );
	java::sink_end ( sink );
	sink.indent++;

	if ( ok )
		java::print_method_body ( *state, sink );
	else {

		const loader::dex_method& code = image.methods [ static_cast < size_t > ( index ) ];

		java::print_failure ( sink, *state, L"Dalvik code", static_cast < int32_t > ( code.end - code.code ), address );

	}

	sink.indent--;
	java::sink_line ( sink, L"}", syntax::PLAIN, address );

	if ( sink.out )
		java::method_counts ( *state, *sink.out );

	delete state;

	return ok;

}

void decompiler::dalvik::skip_encoded ( loader::dex_cursor& r ) {

	if ( r.at >= r.size ) {

		r.failed = true;

		return;

	}

	uint8_t head = r.data [ r.at++ ];
	uint32_t type = head & 0x1F;
	uint32_t arg = head >> 5;

	switch ( type ) {

		case 0x1C: {

			uint32_t count = r.uleb ( );

			for ( uint32_t i = 0; i < count && !r.failed && i < 0x10000; i++ )
				skip_encoded ( r );

			return;

		}

		case 0x1D: {

			r.uleb ( );

			uint32_t count = r.uleb ( );

			for ( uint32_t i = 0; i < count && !r.failed && i < 0x10000; i++ ) {

				r.uleb ( );
				skip_encoded ( r );

			}

			return;

		}

		case 0x1E:
		case 0x1F:
			return;

		default:
			r.at += arg + 1;
			return;

	}

}

bool decompiler::dalvik::print_encoded ( java::method_state& state, java::text_sink& sink, const loader::dex_part& part, loader::dex_cursor& r, const java::java_type& type ) {

	if ( r.at >= r.size ) {

		r.failed = true;

		return false;

	}

	uint8_t head = r.data [ r.at ];
	uint32_t kind = head & 0x1F;
	uint32_t arg = head >> 5;

	if ( kind == 0x1C || kind == 0x1D || kind == 0x15 || kind == 0x16 || kind == 0x19 || kind == 0x1A || kind == 0x1B ) {

		skip_encoded ( r );

		return false;

	}

	r.at++;

	uint64_t raw = 0;
	uint32_t width = kind == 0x1E || kind == 0x1F ? 0 : arg + 1;

	for ( uint32_t b = 0; b < width && r.at < r.size; b++ )
		raw |= static_cast < uint64_t > ( r.data [ r.at++ ] ) << ( b * 8 );

	int32_t shift = 64 - static_cast < int32_t > ( width ) * 8;
	int64_t sign = width && shift > 0 ? static_cast < int64_t > ( raw << shift ) >> shift : static_cast < int64_t > ( raw );

	java::sink_put ( sink, L" = " );

	switch ( kind ) {

		case 0x00:
		case 0x02:
		case 0x04:
		case 0x06: {

			if ( type.kind == java::type_kind::BOOLEAN ) {

				java::sink_put ( sink, sign ? L"true" : L"false", syntax::KEYWORD );

				return true;

			}

			if ( type.kind == java::type_kind::CHAR ) {

				java::print_char_literal ( sink, sign );

				return true;

			}

			base::writer shown;

			java::put_integer ( shown, sign );

			if ( kind == 0x06 )
				shown.add ( L'L' );

			java::sink_put ( sink, shown.text ( ), syntax::NUMBER );

			return true;

		}

		case 0x03:
			java::print_char_literal ( sink, static_cast < int64_t > ( raw ) );
			return true;

		case 0x10:
			java::print_real ( sink, static_cast < double > ( __builtin_bit_cast ( float, static_cast < uint32_t > ( raw << ( 32 - width * 8 ) ) ) ), true );
			return true;

		case 0x11:
			java::print_real ( sink, __builtin_bit_cast ( double, raw << ( 64 - width * 8 ) ), false );
			return true;

		case 0x17: {

			base::writer text;

			loader::dex_string ( part, static_cast < uint32_t > ( raw ), text, false );
			java::print_string_literal ( sink, text.text ( ) );

			return true;

		}

		case 0x18: {

			java::java_type literal = type_of ( state, part, static_cast < uint32_t > ( raw ) );

			java::print_type ( state, sink, literal );
			java::sink_put ( sink, L"." );
			java::sink_put ( sink, L"class", syntax::KEYWORD );

			return true;

		}

		case 0x1E:
			java::sink_put ( sink, L"null", syntax::KEYWORD );
			return true;

		case 0x1F:
			java::sink_put ( sink, arg ? L"true" : L"false", syntax::KEYWORD );
			return true;

		default:
			java::sink_put ( sink, L"?" );
			return true;

	}

}

void decompiler::dalvik::print_class_line ( java::method_state& state, java::text_sink& sink, const loader::dex_part& part, uint32_t def ) {

	uint64_t at = class_def ( part, def );
	uint32_t access = loader::dex_u32 ( part, at + 4 );
	uint32_t parent = loader::dex_u32 ( part, at + 8 );
	uint32_t faces = loader::dex_u32 ( part, at + 12 );
	bool interface_kind = ( access & 0x0200 ) != 0;
	bool annotation = ( access & 0x2000 ) != 0;
	bool enumeration = ( access & 0x4000 ) != 0;
	uint32_t shown_access = access & 0x0FFF;

	if ( interface_kind )
		shown_access &= ~0x0400u;

	if ( enumeration )
		shown_access &= ~0x0010u;

	java::sink_begin ( sink, 0 );
	java::print_access ( sink, shown_access & ~0x0020u, false, false );
	java::sink_put ( sink, annotation ? L"@interface" : ( interface_kind ? L"interface" : ( enumeration ? L"enum" : L"class" ) ), syntax::KEYWORD );
	java::sink_put ( sink, L" " );

	base::writer name;

	java::simple_name ( java::text_at ( state, state.owner ), name );
	java::sink_put ( sink, name.text ( ), syntax::TYPE );

	if ( parent != 0xFFFFFFFFu && !interface_kind ) {

		java::java_type type = type_of ( state, part, parent );

		if ( !java::is_object_class ( state, type ) && !( enumeration && java::is_class_named ( state, type, L"java.lang.Enum" ) ) && !java::is_class_named ( state, type, L"java.lang.Record" ) ) {

			java::sink_put ( sink, L" " );
			java::sink_put ( sink, L"extends", syntax::KEYWORD );
			java::sink_put ( sink, L" " );
			java::print_type ( state, sink, type );

		}

	}

	uint64_t list = loader::dex_data ( part, faces );

	if ( faces && list && list + 4 <= part.size ) {

		uint32_t count = loader::dex_u32 ( part, list );

		for ( uint32_t i = 0; i < count && i < 256; i++ ) {

			if ( !i ) {

				java::sink_put ( sink, L" " );
				java::sink_put ( sink, interface_kind ? L"extends" : L"implements", syntax::KEYWORD );
				java::sink_put ( sink, L" " );

			} else
				java::sink_put ( sink, L", " );

			java::print_type ( state, sink, type_of ( state, part, loader::dex_u16 ( part, list + 4 + i * 2ull ) ) );

		}

	}

	java::sink_put ( sink, L" {" );
	java::sink_end ( sink );

}

void decompiler::dalvik::print_class ( const loader::dex_image& image, const loader::binary& file, uint32_t part_index, uint32_t def, result& out, dex_counts& counts ) {

	const loader::dex_part& part = image.parts [ part_index ];
	java::method_state* state = new java::method_state ( );
	base::list < base::text > imports;
	base::list < class_member > members;
	result body;
	java::text_sink sink;
	uint64_t at = class_def ( part, def );
	uint32_t type = loader::dex_u32 ( part, at );
	uint32_t access = loader::dex_u32 ( part, at + 4 );
	uint32_t values = loader::dex_u32 ( part, at + 28 );

	state->owner = dotted_class ( *state, part, type );
	sink.out = &body;
	sink.imports = &imports;
	print_class_line ( *state, sink, part, def );
	sink.indent++;
	class_members ( part, def, members );

	loader::dex_cursor statics;
	uint32_t static_count = 0;

	statics.data = part.data + part.offset;
	statics.size = part.size;
	statics.at = loader::dex_data ( part, values );

	if ( values && statics.at )
		static_count = statics.uleb ( );

	bool enumeration = ( access & 0x4000 ) != 0;
	uint32_t static_seen = 0;
	base::writer constants;
	int32_t listed = 0;

	for ( const class_member& member : members ) {

		if ( member.method || !enumeration || !( member.access & 0x4000 ) )
			continue;

		if ( listed++ )
			constants.add ( L", " );

		loader::dex_string ( part, loader::dex_u32 ( part, part.field_ids + member.index * 8ull + 4 ), constants, false );

	}

	if ( listed ) {

		constants.add ( L';' );
		java::sink_line ( sink, constants.text ( ), syntax::GLOBAL, 0 );

	}

	for ( const class_member& member : members ) {

		if ( member.method )
			continue;

		bool is_static = ( member.access & 0x0008 ) != 0;
		bool shown = !( member.access & 0x1000 ) && !( enumeration && ( member.access & 0x4000 ) );
		uint64_t field = part.field_ids + member.index * 8ull;
		java::java_type field_type = type_of ( *state, part, loader::dex_u16 ( part, field + 2 ) );

		if ( shown ) {

			java::sink_begin ( sink, 0 );
			java::print_access ( sink, member.access & 0x0FFF, false, false );
			java::print_type ( *state, sink, field_type );
			java::sink_put ( sink, L" " );

			base::writer name;

			loader::dex_string ( part, loader::dex_u32 ( part, field + 4 ), name, false );
			java::sink_put ( sink, name.text ( ), syntax::GLOBAL );

		}

		if ( is_static && static_seen < static_count && !statics.failed ) {

			static_seen++;

			if ( shown )
				print_encoded ( *state, sink, part, statics, field_type );
			else
				skip_encoded ( statics );

		}

		if ( shown ) {

			java::sink_put ( sink, L";" );
			java::sink_end ( sink );

		}

	}

	for ( const class_member& member : members ) {

		if ( !member.method || ( member.access & 0x1000 ) )
			continue;

		if ( body.lines.count ( ) > 1 )
			java::sink_blank ( sink, 0 );

		counts.methods += member.code ? 1 : 0;

		if ( !print_method ( image, file, part_index, member.index, member.access, sink ) && member.code )
			counts.failed++;

	}

	sink.indent--;
	java::sink_line ( sink, L"}", syntax::PLAIN, 0 );

	java::text_sink head;
	result top;
	base::writer package;

	head.out = &top;

	if ( java::package_of ( java::text_at ( *state, state->owner ), package ) ) {

		java::sink_begin ( head, 0 );
		java::sink_put ( head, L"package", syntax::KEYWORD );
		java::sink_put ( head, L" " );
		java::sink_put ( head, package.text ( ) );
		java::sink_put ( head, L";" );
		java::sink_end ( head );
		java::sink_blank ( head, 0 );

	}

	base::sort ( imports.data ( ), imports.count ( ), [ ] ( const base::text& a, const base::text& b ) { return base::compare_folded ( a.get ( ), b.get ( ) ) < 0; } );

	for ( const base::text& entry : imports ) {

		java::sink_begin ( head, 0 );
		java::sink_put ( head, L"import", syntax::KEYWORD );
		java::sink_put ( head, L" " );
		java::sink_put ( head, entry.get ( ) );
		java::sink_put ( head, L";" );
		java::sink_end ( head );

	}

	if ( !imports.empty ( ) )
		java::sink_blank ( head, 0 );

	java::append_result ( out, top, 0 );
	java::append_result ( out, body, 0 );
	delete state;

}
