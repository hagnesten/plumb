#include "decompiler/jvm/classes/classes.h"
#include "decompiler/jvm/body/body.h"
#include "decompiler/java/types/types.h"
#include "decompiler/java/expressions/expressions.h"
#include "decompiler/java/pipeline/pipeline.h"
#include "decompiler/java/headers/headers.h"
#include "loader/jvm/names/names.h"
#include "loader/binary/binary.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

void decompiler::jvm::print_method_header ( java::method_state& state, java::text_sink& sink, const jvm_source& from ) {

	const loader::jvm::model& source = *from.source;
	const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( from.method ) ];
	java::signature_parts parts;
	java::method_state scratch;
	int32_t index = method_index ( source, item.owner, from.method );
	uint64_t member = from.layout.ok && index >= 0 && index < from.layout.methods.count ( ) ? from.layout.methods [ static_cast < size_t > ( index ) ] : 0;
	uint64_t body = 0;
	uint32_t length = 0;

	parts.access = item.access;
	parts.interface_owner = ( source.classes [ static_cast < size_t > ( item.owner ) ].access & 0x0200 ) != 0;
	parts.body = item.body;

	if ( member && find_attribute ( source, item.owner, member + 6, from.layout.end, "Signature", body, length ) && length >= 2 ) {

		base::writer text;

		utf8_text ( source, item.owner, source.u16 ( body ), text );

		java::method_shape shape;

		if ( text.text ( ) [ 0 ] == L'<' && java::parse_signature ( scratch, text.text ( ), shape ) && shape.type_params >= 0 )
			parts.type_params = java::text_at ( scratch, shape.type_params );

	}

	if ( member && find_attribute ( source, item.owner, member + 6, from.layout.end, "Exceptions", body, length ) && length >= 2 ) {

		uint32_t count = source.u16 ( body );

		for ( uint32_t i = 0; i < count && 2 + i * 2ull + 2 <= length; i++ )
			parts.throws.push ( class_type ( state, from, source.u16 ( body + 2 + i * 2ull ) ) );

	}

	java::print_signature ( state, sink, parts );

}

bool decompiler::jvm::print_method ( const loader::jvm::model& source, const loader::binary& file, int32_t method, java::text_sink& sink ) {

	java::method_state* state = new java::method_state ( );
	jvm_source from;
	const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( method ) ];
	bool ok = false;

	source_of ( source, file, method, from );

	if ( item.body )
		ok = build_method ( *state, source, file, method );
	else
		prepare_header ( *state, from );

	uint64_t address = state->code;

	java::sink_begin ( sink, address );
	print_method_header ( *state, sink, from );

	if ( !item.body ) {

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
	else
		java::print_failure ( sink, *state, L"bytecode", static_cast < int32_t > ( item.code_size ), address );

	sink.indent--;
	java::sink_line ( sink, L"}", syntax::PLAIN, address );

	if ( sink.out )
		java::method_counts ( *state, *sink.out );

	delete state;

	return ok;

}

void decompiler::jvm::print_constant ( const java::method_state& state, java::text_sink& sink, const jvm_source& from, uint32_t index, const java::java_type& type ) {

	const loader::jvm::model& source = *from.source;
	const loader::jvm::pool_entry* item = source.entry ( from.owner, index );

	if ( !item )
		return;

	switch ( item->tag ) {

		case loader::jvm::POOL_INTEGER: {

			int32_t value = static_cast < int32_t > ( source.u32 ( item->offset + 1 ) );

			if ( type.kind == java::type_kind::BOOLEAN ) {

				java::sink_put ( sink, value ? L"true" : L"false", syntax::KEYWORD );

				return;

			}

			if ( type.kind == java::type_kind::CHAR ) {

				java::print_char_literal ( sink, value );

				return;

			}

			base::writer shown;

			java::put_integer ( shown, value );
			java::sink_put ( sink, shown.text ( ), syntax::NUMBER );

			return;

		}

		case loader::jvm::POOL_LONG: {

			base::writer shown;
			uint64_t value = ( static_cast < uint64_t > ( source.u32 ( item->offset + 1 ) ) << 32 ) | source.u32 ( item->offset + 5 );

			java::put_integer ( shown, static_cast < int64_t > ( value ) );
			shown.add ( L'L' );
			java::sink_put ( sink, shown.text ( ), syntax::NUMBER );

			return;

		}

		case loader::jvm::POOL_FLOAT:
			java::print_real ( sink, static_cast < double > ( __builtin_bit_cast ( float, source.u32 ( item->offset + 1 ) ) ), true );
			return;

		case loader::jvm::POOL_DOUBLE:
			java::print_real ( sink, __builtin_bit_cast ( double, ( static_cast < uint64_t > ( source.u32 ( item->offset + 1 ) ) << 32 ) | source.u32 ( item->offset + 5 ) ), false );
			return;

		case loader::jvm::POOL_STRING: {

			base::writer text;

			utf8_text ( source, from.owner, item->a, text );
			java::print_string_literal ( sink, text.text ( ) );

			return;

		}

		default:
			return;

	}

}

void decompiler::jvm::print_field ( java::method_state& state, java::text_sink& sink, const jvm_source& from, int32_t field ) {

	const loader::jvm::model& source = *from.source;
	const loader::jvm::field_info& item = source.fields [ static_cast < size_t > ( field ) ];
	const loader::jvm::class_info& owner = source.classes [ static_cast < size_t > ( item.owner ) ];
	int32_t index = field - owner.first_field;
	uint64_t member = from.layout.ok && index >= 0 && index < from.layout.fields.count ( ) ? from.layout.fields [ static_cast < size_t > ( index ) ] : 0;
	bool interface_owner = ( owner.access & 0x0200 ) != 0;
	base::writer shape;

	utf8_text ( source, item.owner, item.descriptor, shape );

	java::java_type type = descriptor_type ( state, shape.text ( ) );
	uint64_t body = 0;
	uint32_t length = 0;

	if ( member && find_attribute ( source, item.owner, member + 6, from.layout.end, "Signature", body, length ) && length >= 2 ) {

		base::writer text;
		base::writer shown;

		utf8_text ( source, item.owner, source.u16 ( body ), text );

		const wchar_t* at = text.text ( );

		java::signature_type ( state, at, text.text ( ) + text.size ( ), shown );
		type.generic = java::add_text ( state, shown.text ( ) );

	}

	java::sink_begin ( sink, 0 );
	java::print_access ( sink, interface_owner ? static_cast < uint16_t > ( item.access & ~0x0019 ) : item.access, false, interface_owner );
	java::print_type ( state, sink, type );
	java::sink_put ( sink, L" " );
	java::sink_put ( sink, java::text_at ( state, pool_text ( state, from, item.name, false ) ), syntax::GLOBAL );

	if ( member && find_attribute ( source, item.owner, member + 6, from.layout.end, "ConstantValue", body, length ) && length >= 2 ) {

		java::sink_put ( sink, L" = " );
		print_constant ( state, sink, from, source.u16 ( body ), type );

	}

	java::sink_put ( sink, L";" );
	java::sink_end ( sink );

}

void decompiler::jvm::print_class_line ( java::method_state& state, java::text_sink& sink, const jvm_source& from ) {

	const loader::jvm::model& source = *from.source;
	const loader::jvm::class_info& item = source.classes [ static_cast < size_t > ( from.owner ) ];
	bool interface_kind = ( item.access & 0x0200 ) != 0;
	bool annotation = ( item.access & 0x2000 ) != 0;
	bool enumeration = ( item.access & 0x4000 ) != 0;
	uint16_t access = item.access;

	if ( interface_kind )
		access = static_cast < uint16_t > ( access & ~0x0400 );

	if ( enumeration )
		access = static_cast < uint16_t > ( access & ~0x0010 );

	java::sink_begin ( sink, 0 );
	java::print_access ( sink, static_cast < uint16_t > ( access & ~0x0020 ), false, false );
	java::sink_put ( sink, annotation ? L"@interface" : ( interface_kind ? L"interface" : ( enumeration ? L"enum" : L"class" ) ), syntax::KEYWORD );
	java::sink_put ( sink, L" " );

	base::writer shown;

	java::simple_name ( java::text_at ( state, state.owner ), shown );
	java::sink_put ( sink, shown.text ( ), syntax::TYPE );

	base::writer super_text;
	base::list < base::text > interfaces;
	uint64_t body = 0;
	uint32_t length = 0;
	bool generic = false;

	if ( from.layout.ok && find_attribute ( source, from.owner, from.layout.attributes, from.layout.end, "Signature", body, length ) && length >= 2 ) {

		base::writer text;

		utf8_text ( source, from.owner, source.u16 ( body ), text );

		const wchar_t* at = text.text ( );
		const wchar_t* end = at + text.size ( );
		base::writer params;

		java::type_parameters ( state, at, end, params );
		java::sink_put ( sink, params.text ( ), syntax::TYPE );

		if ( at < end ) {

			java::java_type parent = java::signature_type ( state, at, end, super_text );

			if ( java::is_object_class ( state, parent ) || ( enumeration && java::is_class_named ( state, parent, L"java.lang.Enum" ) ) || java::is_class_named ( state, parent, L"java.lang.Record" ) )
				super_text.clear ( );

			while ( at < end ) {

				base::writer face;
				const wchar_t* before = at;

				java::signature_type ( state, at, end, face );

				if ( at == before )
					break;

				interfaces.push ( base::text ( face.text ( ) ) );

			}

			generic = true;

		}

	}

	if ( !generic ) {

		if ( item.super_class ) {

			java::java_type parent = class_type ( state, from, item.super_class );

			if ( !java::is_object_class ( state, parent ) && !( enumeration && java::is_class_named ( state, parent, L"java.lang.Enum" ) ) && !java::is_class_named ( state, parent, L"java.lang.Record" ) )
				java::simple_name ( java::text_at ( state, parent.name ), super_text );

		}

		for ( uint32_t i = 0; i < item.interface_count; i++ ) {

			java::java_type face = class_type ( state, from, source.u16 ( item.interfaces + i * 2ull ) );
			base::writer text;

			java::simple_name ( java::text_at ( state, face.name ), text );
			interfaces.push ( base::text ( text.text ( ) ) );

		}

	}

	if ( super_text.size ( ) && !interface_kind ) {

		java::sink_put ( sink, L" " );
		java::sink_put ( sink, L"extends", syntax::KEYWORD );
		java::sink_put ( sink, L" " );
		java::sink_put ( sink, super_text.text ( ), syntax::TYPE );

	}

	if ( !interfaces.empty ( ) && !annotation ) {

		java::sink_put ( sink, L" " );
		java::sink_put ( sink, interface_kind ? L"extends" : L"implements", syntax::KEYWORD );
		java::sink_put ( sink, L" " );

		for ( int32_t i = 0; i < interfaces.count ( ); i++ ) {

			if ( i )
				java::sink_put ( sink, L", " );

			java::sink_put ( sink, interfaces [ static_cast < size_t > ( i ) ].get ( ), syntax::TYPE );

		}

	}

	java::sink_put ( sink, L" {" );
	java::sink_end ( sink );

	if ( item.super_class ) {

		java::java_type parent = class_type ( state, from, item.super_class );
		java::text_sink quiet = sink;
		result scratch;

		quiet.out = &scratch;
		quiet.open = false;
		java::print_type ( state, quiet, parent );

	}

	for ( uint32_t i = 0; i < item.interface_count; i++ ) {

		java::java_type face = class_type ( state, from, source.u16 ( item.interfaces + i * 2ull ) );
		java::text_sink quiet = sink;
		result scratch;

		quiet.out = &scratch;
		quiet.open = false;
		java::print_type ( state, quiet, face );

	}

}

bool decompiler::jvm::hidden_method ( const loader::jvm::model& source, int32_t method ) {

	const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( method ) ];

	return ( item.access & 0x1000 ) != 0;

}

void decompiler::jvm::print_class ( const loader::jvm::model& source, const loader::binary& file, int32_t owner, result& out, class_counts& counts ) {

	java::method_state* state = new java::method_state ( );
	jvm_source from;
	base::list < base::text > imports;
	result body;
	java::text_sink sink;
	const loader::jvm::class_info& item = source.classes [ static_cast < size_t > ( owner ) ];

	from.source = &source;
	from.file = &file;
	from.owner = owner;
	from.base = file.base;
	read_layout ( source, owner, from.layout );

	base::writer name;

	loader::jvm::class_title ( source, owner, name );
	state->owner = java::add_text ( *state, name.text ( ) );
	sink.out = &body;
	sink.imports = &imports;
	print_class_line ( *state, sink, from );
	sink.indent++;

	bool enumeration = ( item.access & 0x4000 ) != 0;
	int32_t shown_fields = 0;

	if ( enumeration ) {

		base::writer constants;
		int32_t total = 0;

		for ( int32_t f = 0; f < item.field_count; f++ ) {

			const loader::jvm::field_info& field = source.fields [ static_cast < size_t > ( item.first_field + f ) ];

			if ( !( field.access & 0x4000 ) )
				continue;

			if ( total++ )
				constants.add ( L", " );

			loader::jvm::put_utf8 ( source, owner, field.name, constants, false );

		}

		if ( total ) {

			constants.add ( L';' );
			java::sink_line ( sink, constants.text ( ), syntax::GLOBAL, 0 );
			shown_fields++;

		}

	}

	for ( int32_t f = 0; f < item.field_count; f++ ) {

		const loader::jvm::field_info& field = source.fields [ static_cast < size_t > ( item.first_field + f ) ];

		if ( ( field.access & 0x1000 ) || ( enumeration && ( field.access & 0x4000 ) ) )
			continue;

		shown_fields++;
		print_field ( *state, sink, from, item.first_field + f );

	}

	for ( int32_t m = 0; m < item.method_count; m++ ) {

		int32_t method = item.first_method + m;

		if ( hidden_method ( source, method ) )
			continue;

		if ( !body.lines.empty ( ) && body.lines.count ( ) > 1 )
			java::sink_blank ( sink, 0 );

		counts.methods += source.methods [ static_cast < size_t > ( method ) ].body ? 1 : 0;

		if ( !print_method ( source, file, method, sink ) && source.methods [ static_cast < size_t > ( method ) ].body )
			counts.failed++;

	}

	sink.indent--;
	java::sink_line ( sink, L"}", syntax::PLAIN, 0 );

	java::text_sink head;
	result top;

	head.out = &top;

	base::writer package;

	if ( java::package_of ( name.text ( ), package ) ) {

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
