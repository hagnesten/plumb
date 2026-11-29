#include "decompiler/managed/classes/classes.h"
#include "decompiler/managed/headers/headers.h"
#include "decompiler/managed/types/types.h"
#include "decompiler/managed/body/body.h"
#include "decompiler/managed/entry/entry.h"
#include "decompiler/managed/attributes/attributes.h"
#include "decompiler/managed/statements/statements.h"
#include "loader/clr/names/names.h"
#include "base/reals/reals.h"

bool decompiler::managed::constant_text ( const loader::clr::model& source, uint32_t parent, base::writer& out, syntax& kind ) {

	for ( uint32_t r = 1; r <= source.rows ( loader::clr::table::CONSTANT ); r++ ) {

		if ( source.decode_coded ( loader::clr::coded::HAS_CONSTANT, source.cell ( loader::clr::table::CONSTANT, r, 1 ) ) != parent )
			continue;

		uint32_t type = source.cell ( loader::clr::table::CONSTANT, r, 0 ) & 0xFF;
		const uint8_t* at = nullptr;
		uint32_t length = 0;

		if ( !source.blob ( source.cell ( loader::clr::table::CONSTANT, r, 2 ), at, length ) )
			return false;

		uint64_t raw = 0;

		for ( uint32_t k = 0; k < length && k < 8; k++ )
			raw |= static_cast < uint64_t > ( at [ k ] ) << ( k * 8 );

		kind = syntax::NUMBER;

		switch ( type ) {

			case 0x02:
				out.add ( raw ? L"true" : L"false" );
				kind = syntax::KEYWORD;
				return true;

			case 0x03:
				out.add ( L"'" );

				if ( raw >= 0x20 && raw < 0x7F && raw != '\'' && raw != '\\' )
					out.add ( static_cast < wchar_t > ( raw ) );
				else
					out.add ( L"\\u" ).hex ( raw & 0xFFFF, 4 );

				out.add ( L"'" );
				kind = syntax::STRING;
				return true;

			case 0x04:
				put_integer ( out, static_cast < int8_t > ( raw ) );
				return true;

			case 0x05:
				out.number ( static_cast < uint8_t > ( raw ) );
				return true;

			case 0x06:
				put_integer ( out, static_cast < int16_t > ( raw ) );
				return true;

			case 0x07:
				out.number ( static_cast < uint16_t > ( raw ) );
				return true;

			case 0x08:
				put_integer ( out, static_cast < int32_t > ( raw ) );
				return true;

			case 0x09:
				out.number ( static_cast < uint32_t > ( raw ) ).add ( raw > 0x7FFFFFFF ? L"u" : L"" );
				return true;

			case 0x0A:
				put_integer ( out, static_cast < int64_t > ( raw ) );
				out.add ( L"L" );
				return true;

			case 0x0B:

				if ( raw > 0x7FFFFFFFFFFFFFFFull )
					out.add ( L"0x" ).hex ( raw );
				else
					out.number ( static_cast < int64_t > ( raw ) );

				out.add ( L"UL" );

				return true;

			case 0x0C:
			case 0x0D: {

				wchar_t digits [ 64 ];
				double value = type == 0x0C ? static_cast < double > ( __builtin_bit_cast ( float, static_cast < uint32_t > ( raw ) ) ) : __builtin_bit_cast ( double, raw );

				base::real_text ( value, type == 0x0C, digits, 64 );
				out.add ( digits );

				if ( type == 0x0C )
					out.add ( L"f" );

				return true;

			}

			case 0x0E:

				out.add ( L'"' );

				for ( uint32_t k = 0; k + 1 < length && out.size ( ) < base::writer::capacity - 16; k += 2 ) {

					wchar_t c = static_cast < wchar_t > ( at [ k ] | ( at [ k + 1 ] << 8 ) );

					if ( c == L'"' || c == L'\\' )
						out.add ( L'\\' ).add ( c );
					else if ( c == L'\n' )
						out.add ( L"\\n" );
					else if ( c == L'\r' )
						out.add ( L"\\r" );
					else if ( c == L'\t' )
						out.add ( L"\\t" );
					else if ( c < 0x20 )
						out.add ( L"\\u" ).hex ( c, 4 );
					else
						out.add ( c );

				}

				out.add ( L'"' );
				kind = syntax::STRING;

				return true;

			default:
				out.add ( L"null" );
				kind = syntax::KEYWORD;
				return true;

		}

	}

	return false;

}

bool decompiler::managed::accessor_method ( const loader::clr::model& source, int32_t method ) {

	int32_t owner = source.methods [ static_cast < size_t > ( method ) ].owner;

	for ( const loader::clr::property_info& item : source.properties ) {

		if ( item.owner == owner && ( item.getter == method || item.setter == method ) )
			return true;

	}

	for ( const loader::clr::event_info& item : source.events ) {

		if ( item.owner == owner && ( item.adder == method || item.remover == method ) )
			return true;

	}

	return false;

}

bool decompiler::managed::has_field_named ( const loader::clr::model& source, int32_t type, const char* name, const char* suffix, const char* prefix ) {

	char wanted [ 512 ];
	int32_t length = 0;
	const char* parts [ 3 ] = { prefix, name, suffix };

	for ( const char* part : parts ) {

		for ( int32_t i = 0; part && part [ i ] && length < 511; i++ )
			wanted [ length++ ] = part [ i ];

	}

	wanted [ length ] = 0;

	for ( const loader::clr::field_info& item : source.fields ) {

		if ( item.owner == type && same_text_utf8 ( source.string ( item.name ), wanted ) )
			return true;

	}

	return false;

}

bool decompiler::managed::hidden_field ( const loader::clr::model& source, int32_t field ) {

	const loader::clr::field_info& item = source.fields [ static_cast < size_t > ( field ) ];
	const char* name = source.string ( item.name );

	if ( name [ 0 ] == '<' ) {

		for ( const loader::clr::property_info& property : source.properties ) {

			if ( property.owner != item.owner )
				continue;

			const char* inner = source.string ( property.name );
			int32_t i = 0;

			while ( inner [ i ] && name [ i + 1 ] == inner [ i ] )
				i++;

			if ( !inner [ i ] && same_text_utf8 ( name + i + 1, ">k__BackingField" ) )
				return true;

		}

	}

	for ( const loader::clr::event_info& event : source.events ) {

		if ( event.owner == item.owner && same_text_utf8 ( source.string ( event.name ), name ) )
			return true;

	}

	return false;

}

void decompiler::managed::print_field ( const method_state& view, text_sink& sink, int32_t field, const method_state* values, int32_t value ) {

	const loader::clr::model& source = *view.source;
	const loader::clr::field_info& item = source.fields [ static_cast < size_t > ( field ) ];
	base::writer modifiers;
	base::writer name;
	sig_type type;
	uint64_t address = source.field_address ( item.row );
	wchar_t user [ 200 ];

	print_attributes ( view, sink, 0x04000000u | item.row, address );
	field_modifiers ( item.flags, modifiers );
	field_type ( view, item.signature, -1, type );

	if ( address && view.names && view.names->user_label ( address, user, 200 ) )
		name.add ( user );
	else
		loader::clr::put_utf8 ( name, source.string ( item.name ) );

	sink_begin ( sink, address );
	put_keyword_list ( sink, modifiers.text ( ) );
	print_type ( view, sink, type );
	sink_put ( sink, L" " );
	sink_put ( sink, name.text ( ), syntax::GLOBAL, address );

	if ( values && value >= 0 ) {

		sink_put ( sink, L" = " );
		print_node ( *values, sink, value, 1 );

	}

	if ( item.flags & 0x40 ) {

		base::writer value;
		syntax kind = syntax::NUMBER;

		if ( constant_text ( source, 0x04000000u | item.row, value, kind ) ) {

			sink_put ( sink, L" = " );
			sink_put ( sink, value.text ( ), kind );

		}

	}

	sink_put ( sink, L";" );
	sink_end ( sink );

}

void decompiler::managed::print_enum_body ( const method_state& view, text_sink& sink, int32_t type ) {

	const loader::clr::model& source = *view.source;
	int64_t expected = 0;

	for ( const loader::clr::field_info& item : source.fields ) {

		if ( item.owner != type || !( item.flags & 0x40 ) )
			continue;

		base::writer name;
		base::writer value;
		syntax kind = syntax::NUMBER;

		loader::clr::put_utf8 ( name, source.string ( item.name ) );
		sink_begin ( sink, 0 );
		sink_put ( sink, name.text ( ), syntax::GLOBAL );

		if ( constant_text ( source, 0x04000000u | item.row, value, kind ) ) {

			int64_t number = 0;
			const wchar_t* text = value.text ( );
			bool negative = text [ 0 ] == L'-';
			bool plain = true;

			for ( int32_t i = negative ? 1 : 0; text [ i ]; i++ ) {

				if ( text [ i ] >= L'0' && text [ i ] <= L'9' )
					number = number * 10 + ( text [ i ] - L'0' );
				else if ( text [ i ] != L'L' && text [ i ] != L'U' && text [ i ] != L'u' )
					plain = false;

			}

			number = negative ? -number : number;

			if ( !plain || number != expected ) {

				sink_put ( sink, L" = " );
				sink_put ( sink, value.text ( ), kind );

			}

			expected = number + 1;

		}

		sink_put ( sink, L"," );
		sink_end ( sink );

	}

}

void decompiler::managed::print_property ( const method_state& view, text_sink& sink, int32_t property ) {

	const loader::clr::model& source = *view.source;
	const loader::clr::property_info& item = source.properties [ static_cast < size_t > ( property ) ];
	method_shape shape;
	base::writer modifiers;
	base::writer name;
	int32_t lead = item.getter >= 0 ? item.getter : item.setter;
	const uint8_t* at = nullptr;
	uint32_t length = 0;

	if ( source.blob ( item.signature, at, length ) && length )
		read_shape_at ( view, at, at + length, -1, shape );

	if ( lead >= 0 )
		method_modifiers ( source, lead, modifiers );

	loader::clr::put_utf8 ( name, source.string ( item.name ) );

	bool automatic = has_field_named ( source, item.owner, source.string ( item.name ), ">k__BackingField", "<" );
	uint64_t address = lead >= 0 && source.methods [ static_cast < size_t > ( lead ) ].body ? source.methods [ static_cast < size_t > ( lead ) ].code : 0;

	print_attributes ( view, sink, 0x17000000u | item.row, address );
	sink_begin ( sink, address );
	put_keyword_list ( sink, modifiers.text ( ) );
	print_type ( view, sink, shape.result );
	sink_put ( sink, L" " );

	if ( shape.count > 0 ) {

		sink_put ( sink, L"this", syntax::KEYWORD );
		sink_put ( sink, L"[" );

		for ( int32_t i = 0; i < shape.count; i++ ) {

			base::writer param;

			if ( i )
				sink_put ( sink, L", " );

			print_type ( view, sink, shape.params [ i ] );

			if ( lead < 0 || !param_name ( source, lead, i + 1, param ) )
				param.add ( L"A_" ).number ( i );

			sink_put ( sink, L" " );
			sink_put ( sink, param.text ( ), syntax::PARAMETER );

		}

		sink_put ( sink, L"]" );

	} else
		sink_put ( sink, name.text ( ), syntax::GLOBAL, address );

	if ( automatic ) {

		sink_put ( sink, L" { " );

		if ( item.getter >= 0 ) {

			sink_put ( sink, L"get", syntax::KEYWORD );
			sink_put ( sink, L"; " );

		}

		if ( item.setter >= 0 ) {

			sink_put ( sink, L"set", syntax::KEYWORD );
			sink_put ( sink, L"; " );

		}

		sink_put ( sink, L"}" );
		sink_end ( sink );

		return;

	}

	sink_end ( sink );
	sink_line ( sink, L"{", syntax::PLAIN, address );
	sink.indent++;

	int32_t accessors [ 2 ] = { item.getter, item.setter };

	for ( int32_t k = 0; k < 2; k++ ) {

		int32_t method = accessors [ k ];

		if ( method < 0 )
			continue;

		const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( method ) ];

		sink_begin ( sink, info.body ? info.code : 0 );
		sink_put ( sink, k == 0 ? L"get" : L"set", syntax::KEYWORD, info.body ? info.code : 0 );

		if ( !info.body ) {

			sink_put ( sink, L";" );
			sink_end ( sink );

			continue;

		}

		sink_end ( sink );
		print_method_body ( source, *view.file, method, sink, view.names );

	}

	sink.indent--;
	sink_line ( sink, L"}", syntax::PLAIN, address );

}

void decompiler::managed::print_event ( const method_state& view, text_sink& sink, int32_t index ) {

	const loader::clr::model& source = *view.source;
	const loader::clr::event_info& item = source.events [ static_cast < size_t > ( index ) ];
	base::writer modifiers;
	base::writer name;
	uint64_t address = item.adder >= 0 && source.methods [ static_cast < size_t > ( item.adder ) ].body ? source.methods [ static_cast < size_t > ( item.adder ) ].code : 0;

	if ( item.adder >= 0 )
		method_modifiers ( source, item.adder, modifiers );

	loader::clr::put_utf8 ( name, source.string ( item.name ) );
	print_attributes ( view, sink, 0x14000000u | item.row, address );
	sink_begin ( sink, address );
	put_keyword_list ( sink, modifiers.text ( ) );
	sink_put ( sink, L"event ", syntax::KEYWORD );

	if ( item.type )
		print_token_type ( view, sink, item.type );

	sink_put ( sink, L" " );
	sink_put ( sink, name.text ( ), syntax::GLOBAL, address );

	bool field_like = has_field_named ( source, item.owner, source.string ( item.name ), "", "" );

	if ( field_like ) {

		sink_put ( sink, L";" );
		sink_end ( sink );

		return;

	}

	sink_end ( sink );
	sink_line ( sink, L"{", syntax::PLAIN, address );
	sink.indent++;

	int32_t accessors [ 2 ] = { item.adder, item.remover };

	for ( int32_t k = 0; k < 2; k++ ) {

		int32_t method = accessors [ k ];

		if ( method < 0 )
			continue;

		const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( method ) ];

		sink_line ( sink, k == 0 ? L"add" : L"remove", syntax::KEYWORD, info.body ? info.code : 0 );

		if ( info.body )
			print_method_body ( source, *view.file, method, sink, view.names );

	}

	sink.indent--;
	sink_line ( sink, L"}", syntax::PLAIN, address );

}

void decompiler::managed::print_method_member ( const method_state& view, text_sink& sink, int32_t method ) {

	print_member ( *view.source, *view.file, method, sink, view.names, true );

}

void decompiler::managed::print_delegate ( const method_state& view, text_sink& sink, int32_t type ) {

	const loader::clr::model& source = *view.source;
	int32_t invoke = -1;

	for ( int32_t m = 0; m < source.methods.count ( ); m++ ) {

		if ( source.methods [ static_cast < size_t > ( m ) ].owner == type && same_text_utf8 ( source.string ( source.methods [ static_cast < size_t > ( m ) ].name ), "Invoke" ) )
			invoke = m;

	}

	base::writer modifiers;

	print_attributes ( view, sink, 0x02000000u | static_cast < uint32_t > ( type + 1 ), 0 );
	type_modifiers ( source, type, modifiers );
	modifiers.add ( L" " );
	sink_begin ( sink, 0 );
	put_keyword_list ( sink, modifiers.text ( ) );

	if ( invoke >= 0 ) {

		method_state head;

		prepare_method ( head, source, *view.file, invoke );
		head.names = view.names;
		print_type ( head, sink, head.result );
		sink_put ( sink, L" " );
		print_type_name ( view, sink, type );
		print_params ( head, sink, invoke );

	} else
		print_type_name ( view, sink, type );

	sink_put ( sink, L";" );
	sink_end ( sink );

}

bool decompiler::managed::generated_name ( const char* name ) {

	return name && name [ 0 ] == '<';

}

void decompiler::managed::print_whole_type ( const loader::clr::model& source, const loader::binary& file, int32_t type, text_sink& sink, int32_t depth, decompiler::namer* names ) {

	method_state view;

	view.source = &source;
	view.file = &file;
	view.owner = type;
	view.names = names;

	type_shape shape = shape_of_type ( source, type );

	if ( shape == type_shape::DELEGATE ) {

		print_delegate ( view, sink, type );

		return;

	}

	method_state* inits = nullptr;

	for ( int32_t m = 0; m < source.methods.count ( ) && !inits; m++ ) {

		const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( m ) ];

		if ( info.owner != type || !info.body || ( info.flags & 0x10 ) || !same_text_utf8 ( source.string ( info.name ), ".ctor" ) )
			continue;

		bool ok = false;
		method_state* run = run_member ( source, file, m, names, ok );

		if ( ok && !run->field_inits.empty ( ) )
			inits = run;
		else
			delete run;

	}

	print_attributes ( view, sink, 0x02000000u | static_cast < uint32_t > ( type + 1 ), 0 );
	sink_begin ( sink, 0 );
	print_type_header ( view, sink, type );
	sink_end ( sink );
	sink_line ( sink, L"{", syntax::PLAIN, 0 );
	sink.indent++;

	if ( shape == type_shape::ENUM ) {

		print_enum_body ( view, sink, type );
		sink.indent--;
		sink_line ( sink, L"}", syntax::PLAIN, 0 );
		delete inits;

		return;

	}

	bool spaced = false;
	auto gap = [ & ] ( ) {

		if ( spaced )
			sink_blank ( sink, 0 );

		spaced = true;

	};

	bool fields = false;

	for ( int32_t f = 0; f < source.fields.count ( ); f++ ) {

		if ( source.fields [ static_cast < size_t > ( f ) ].owner != type || hidden_field ( source, f ) )
			continue;

		int32_t value = -1;

		for ( int32_t k = 0; inits && k < inits->field_inits.count ( ) && value < 0; k++ ) {

			const cs_statement& item = inits->statements [ static_cast < size_t > ( inits->field_inits [ static_cast < size_t > ( k ) ] ) ];

			if ( inits->nodes [ static_cast < size_t > ( item.step.target ) ].member.field == f )
				value = item.step.value;

		}

		print_field ( view, sink, f, inits, value );
		fields = true;

	}

	spaced = fields;

	for ( int32_t e = 0; e < source.events.count ( ); e++ ) {

		if ( source.events [ static_cast < size_t > ( e ) ].owner != type )
			continue;

		gap ( );
		print_event ( view, sink, e );

	}

	for ( int32_t p = 0; p < source.properties.count ( ); p++ ) {

		if ( source.properties [ static_cast < size_t > ( p ) ].owner != type )
			continue;

		gap ( );
		print_property ( view, sink, p );

	}

	for ( int32_t m = 0; m < source.methods.count ( ); m++ ) {

		if ( source.methods [ static_cast < size_t > ( m ) ].owner != type || accessor_method ( source, m ) || ( generated_name ( source.string ( source.methods [ static_cast < size_t > ( m ) ].name ) ) && !generated_name ( source.string ( source.types [ static_cast < size_t > ( type ) ].name ) ) ) )
			continue;

		gap ( );
		print_method_member ( view, sink, m );

	}

	for ( int32_t t = 0; t < source.types.count ( ) && depth < 16; t++ ) {

		if ( source.types [ static_cast < size_t > ( t ) ].enclosing != type || generated_name ( source.string ( source.types [ static_cast < size_t > ( t ) ].name ) ) )
			continue;

		gap ( );
		print_whole_type ( source, file, t, sink, depth + 1, names );

	}

	sink.indent--;
	sink_line ( sink, L"}", syntax::PLAIN, 0 );
	delete inits;

}
