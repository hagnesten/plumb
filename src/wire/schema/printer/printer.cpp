#include "wire/schema/printer/printer.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void wire::short_type ( const proto_schema& schema, int32_t file, const wchar_t* type_name, base::writer& out ) {

	const wchar_t* name = type_name [ 0 ] == L'.' ? type_name + 1 : type_name;

	if ( file >= 0 && file < schema.files.count ( ) ) {

		const wchar_t* package = schema.files [ static_cast < size_t > ( file ) ].package.get ( );
		int32_t length = base::text_length ( package );

		if ( length && base::starts_with ( name, base::text_length ( name ), package ) && name [ length ] == L'.' )
			name += length + 1;

	}

	out.add ( name );

}

void wire::write_field ( const proto_schema& schema, int32_t file, const proto_field& field, bool proto3, int32_t indent, base::text& out ) {

	base::writer line;

	for ( int32_t i = 0; i < indent; i++ )
		line.add ( L"  " );

	int32_t entry = field.type == proto_type::MESSAGE ? find_message ( schema, field.type_name.get ( ) ) : -1;

	if ( entry >= 0 && schema.messages [ static_cast < size_t > ( entry ) ].map_entry && field.label == 3 ) {

		const proto_field* key = message_field ( schema, entry, 1 );
		const proto_field* value = message_field ( schema, entry, 2 );

		line.add ( L"map<" );

		if ( key )
			line.add ( proto_type_name ( key->type ) );

		line.add ( L", " );

		if ( value && ( value->type == proto_type::MESSAGE || value->type == proto_type::ENUM ) )
			short_type ( schema, file, value->type_name.get ( ), line );
		else if ( value )
			line.add ( proto_type_name ( value->type ) );

		line.add ( L"> " );

	} else {

		if ( field.label == 3 )
			line.add ( L"repeated " );
		else if ( field.label == 2 )
			line.add ( L"required " );
		else if ( !proto3 && field.oneof < 0 )
			line.add ( L"optional " );

		if ( field.type == proto_type::MESSAGE || field.type == proto_type::ENUM || field.type == proto_type::GROUP )
			short_type ( schema, file, field.type_name.get ( ), line );
		else
			line.add ( proto_type_name ( field.type ) );

		line.add ( L" " );

	}

	line.add ( field.name.get ( ) ).add ( L" = " ).number ( field.number );

	if ( field.packed && !proto3 )
		line.add ( L" [packed = true]" );

	line.add ( L";\n" );
	out.append ( line.text ( ) );

}

void wire::write_enum ( const proto_schema& schema, int32_t index, int32_t indent, base::text& out ) {

	const proto_enum& item = schema.enums [ static_cast < size_t > ( index ) ];
	base::writer line;

	for ( int32_t i = 0; i < indent; i++ )
		line.add ( L"  " );

	line.add ( L"enum " ).add ( item.name.get ( ) ).add ( L" {\n" );
	out.append ( line.text ( ) );

	for ( const proto_enum_value& value : item.values ) {

		line.clear ( );

		for ( int32_t i = 0; i <= indent; i++ )
			line.add ( L"  " );

		line.add ( value.name.get ( ) ).add ( L" = " ).number ( value.number ).add ( L";\n" );
		out.append ( line.text ( ) );

	}

	line.clear ( );

	for ( int32_t i = 0; i < indent; i++ )
		line.add ( L"  " );

	line.add ( L"}\n" );
	out.append ( line.text ( ) );

}

void wire::write_message ( const proto_schema& schema, int32_t index, bool proto3, int32_t indent, base::text& out ) {

	const proto_message& item = schema.messages [ static_cast < size_t > ( index ) ];
	base::writer line;

	for ( int32_t i = 0; i < indent; i++ )
		line.add ( L"  " );

	line.add ( L"message " ).add ( item.name.get ( ) ).add ( L" {\n" );
	out.append ( line.text ( ) );

	for ( const proto_field& field : item.fields ) {

		if ( field.oneof < 0 || ( proto3 && field.oneof >= 0 && item.oneofs.count ( ) > field.oneof && item.oneofs [ static_cast < size_t > ( field.oneof ) ].get ( ) [ 0 ] == L'_' ) )
			write_field ( schema, item.file, field, proto3, indent + 1, out );

	}

	for ( int32_t o = 0; o < item.oneofs.count ( ); o++ ) {

		if ( item.oneofs [ static_cast < size_t > ( o ) ].get ( ) [ 0 ] == L'_' )
			continue;

		line.clear ( );

		for ( int32_t i = 0; i <= indent; i++ )
			line.add ( L"  " );

		line.add ( L"oneof " ).add ( item.oneofs [ static_cast < size_t > ( o ) ].get ( ) ).add ( L" {\n" );
		out.append ( line.text ( ) );

		for ( const proto_field& field : item.fields ) {

			if ( field.oneof == o )
				write_field ( schema, item.file, field, true, indent + 2, out );

		}

		line.clear ( );

		for ( int32_t i = 0; i <= indent; i++ )
			line.add ( L"  " );

		line.add ( L"}\n" );
		out.append ( line.text ( ) );

	}

	for ( int32_t i = 0; i < schema.messages.count ( ); i++ ) {

		if ( schema.messages [ static_cast < size_t > ( i ) ].parent == index && !schema.messages [ static_cast < size_t > ( i ) ].map_entry )
			write_message ( schema, i, proto3, indent + 1, out );

	}

	for ( int32_t i = 0; i < schema.enums.count ( ); i++ ) {

		if ( schema.enums [ static_cast < size_t > ( i ) ].parent == index )
			write_enum ( schema, i, indent + 1, out );

	}

	line.clear ( );

	for ( int32_t i = 0; i < indent; i++ )
		line.add ( L"  " );

	line.add ( L"}\n" );
	out.append ( line.text ( ) );

}

void wire::write_proto ( const proto_schema& schema, int32_t file, base::text& out ) {

	out.set ( L"" );

	if ( file < 0 || file >= schema.files.count ( ) )
		return;

	const proto_file& item = schema.files [ static_cast < size_t > ( file ) ];
	bool proto3 = base::same_text ( item.syntax.get ( ), L"proto3" );
	base::writer line;

	line.add ( L"syntax = \"" ).add ( proto3 ? L"proto3" : ( item.syntax.empty ( ) ? L"proto2" : item.syntax.get ( ) ) ).add ( L"\";\n\n" );
	out.append ( line.text ( ) );

	if ( !item.package.empty ( ) ) {

		line.clear ( );
		line.add ( L"package " ).add ( item.package.get ( ) ).add ( L";\n\n" );
		out.append ( line.text ( ) );

	}

	for ( const base::text& dependency : item.dependencies ) {

		line.clear ( );
		line.add ( L"import \"" ).add ( dependency.get ( ) ).add ( L"\";\n" );
		out.append ( line.text ( ) );

	}

	if ( !item.dependencies.empty ( ) )
		out.append ( L"\n" );

	bool first = true;

	for ( int32_t i = 0; i < schema.messages.count ( ); i++ ) {

		const proto_message& message = schema.messages [ static_cast < size_t > ( i ) ];

		if ( message.file != file || message.parent >= 0 )
			continue;

		if ( !first )
			out.append ( L"\n" );

		write_message ( schema, i, proto3, 0, out );
		first = false;

	}

	for ( int32_t i = 0; i < schema.enums.count ( ); i++ ) {

		const proto_enum& entry = schema.enums [ static_cast < size_t > ( i ) ];

		if ( entry.file != file || entry.parent >= 0 )
			continue;

		if ( !first )
			out.append ( L"\n" );

		write_enum ( schema, i, 0, out );
		first = false;

	}

	for ( const proto_service& service : schema.services ) {

		if ( service.file != file )
			continue;

		if ( !first )
			out.append ( L"\n" );

		line.clear ( );
		line.add ( L"service " ).add ( service.name.get ( ) ).add ( L" {\n" );
		out.append ( line.text ( ) );

		for ( const proto_method& method : service.methods ) {

			line.clear ( );
			line.add ( L"  rpc " ).add ( method.name.get ( ) ).add ( L" (" ).add ( method.client_streaming ? L"stream " : L"" );
			short_type ( schema, file, method.input.get ( ), line );
			line.add ( L") returns (" ).add ( method.server_streaming ? L"stream " : L"" );
			short_type ( schema, file, method.output.get ( ), line );
			line.add ( L");\n" );
			out.append ( line.text ( ) );

		}

		out.append ( L"}\n" );
		first = false;

	}

}