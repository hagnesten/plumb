#include "wire/decode/protobuf/protobuf.h"
#include "wire/decode/reader/reader.h"
#include "wire/schema/printer/printer.h"

bool wire::proto_valid ( const uint8_t* data, int32_t size, int32_t& fields, int32_t& highest ) {

	int32_t at = 0;

	fields = 0;
	highest = 0;

	while ( at < size ) {

		int32_t field = 0;
		int32_t kind = 0;

		if ( !read_tag ( data, size, at, field, kind ) || kind == 3 || kind == 4 || kind > 5 )
			return false;

		if ( !skip_field ( data, size, at, kind ) )
			return false;

		fields++;

		if ( field > highest )
			highest = field;

	}

	return at == size && fields > 0;

}

void wire::proto_scalar ( const proto_schema* schema, const proto_field* field, int32_t kind, uint64_t value, base::writer& out ) {

	proto_type type = field ? field->type : proto_type::NONE;

	if ( kind == 0 ) {

		switch ( type ) {

			case proto_type::BOOL: out.add ( value ? L"true" : L"false" ); return;
			case proto_type::SINT32:
			case proto_type::SINT64: out.number ( static_cast < int64_t > ( value >> 1 ) ^ -static_cast < int64_t > ( value & 1 ) ); return;
			case proto_type::INT32: out.number ( static_cast < int32_t > ( value ) ); return;
			case proto_type::INT64: out.number ( static_cast < int64_t > ( value ) ); return;

			case proto_type::ENUM: {

				int32_t found = schema ? find_enum ( *schema, field->type_name.get ( ) ) : -1;

				if ( found >= 0 ) {

					for ( const proto_enum_value& item : schema->enums [ static_cast < size_t > ( found ) ].values ) {

						if ( item.number == static_cast < int32_t > ( value ) ) {

							out.add ( item.name.get ( ) ).add ( L" (" ).number ( item.number ).add ( L")" );

							return;

						}

					}

				}

				out.number ( static_cast < int32_t > ( value ) );

				return;

			}

			default: break;

		}

		if ( value > 0x7FFFFFFFFFFFFFFFull )
			out.number ( static_cast < int64_t > ( value ) );
		else
			out.grouped ( value );

		return;

	}

	if ( kind == 1 ) {

		double real = 0.0;

		__builtin_memcpy ( &real, &value, 8 );

		if ( type == proto_type::DOUBLE ) {

			out.fixed ( real, 6 );

			return;

		}

		if ( type == proto_type::SFIXED64 ) {

			out.number ( static_cast < int64_t > ( value ) );

			return;

		}

		out.add ( L"0x" ).hex ( value, 16 );

		if ( type == proto_type::NONE && real == real && ( real > 1e-6 || real < -1e-6 ) && real < 1e15 && real > -1e15 )
			out.add ( L"  double " ).fixed ( real, 6 );

		return;

	}

	uint32_t narrow = static_cast < uint32_t > ( value );
	float single = 0.0f;

	__builtin_memcpy ( &single, &narrow, 4 );

	if ( type == proto_type::FLOAT ) {

		out.fixed ( single, 6 );

		return;

	}

	if ( type == proto_type::SFIXED32 ) {

		out.number ( static_cast < int32_t > ( narrow ) );

		return;

	}

	out.add ( L"0x" ).hex ( narrow, 8 );

	if ( type == proto_type::NONE && single == single && ( single > 1e-4f || single < -1e-4f ) && single < 1e9f && single > -1e9f )
		out.add ( L"  float " ).fixed ( single, 4 );

}

int32_t wire::decode_protobuf_into ( const uint8_t* data, int32_t size, int32_t offset, int32_t depth, const proto_schema* schema, int32_t message, decoded& out ) {

	int32_t at = 0;
	int32_t count = 0;

	while ( at < size ) {

		int32_t begin = at;
		int32_t field = 0;
		int32_t kind = 0;

		if ( !read_tag ( data, size, at, field, kind ) )
			break;

		const proto_field* known = schema ? message_field ( *schema, message, field ) : nullptr;
		base::writer label;
		base::writer value;

		if ( known )
			label.add ( known->name.get ( ) ).add ( L" (" ).number ( field ).add ( L")" );
		else
			label.add ( L"field " ).number ( field );

		count++;

		if ( kind == 0 || kind == 1 || kind == 5 ) {

			uint64_t number = 0;

			if ( kind == 0 ) {

				if ( !read_varint ( data, size, at, number ) )
					break;

			} else {

				int32_t width = kind == 1 ? 8 : 4;

				if ( at + width > size )
					break;

				number = width == 8 ? load_u64 ( data + at, false ) : load_u32 ( data + at, false );
				at += width;

			}

			proto_scalar ( schema, known, kind, number, value );
			add_node ( out, depth, label.text ( ), value.text ( ), offset + begin, at - begin );

			continue;

		}

		int32_t start = 0;
		int32_t length = 0;

		if ( kind != 2 || !read_span ( data, size, at, start, length ) )
			break;

		const uint8_t* inner = data + start;
		int32_t fields = 0;
		int32_t highest = 0;
		bool as_message = false;
		bool as_text = false;
		int32_t nested = -1;

		if ( known ) {

			if ( known->type == proto_type::MESSAGE || known->type == proto_type::GROUP ) {

				as_message = true;
				nested = find_message ( *schema, known->type_name.get ( ) );

			} else if ( known->type == proto_type::STRING )
				as_text = true;

		} else if ( length > 0 && depth < decode_depth && proto_valid ( inner, length, fields, highest ) && highest < 100000 && !( mostly_text ( inner, length ) && length > 3 && valid_utf8 ( inner, length ) && fields * 3 < length ) )
			as_message = true;
		else if ( valid_utf8 ( inner, length ) && mostly_text ( inner, length ) )
			as_text = true;

		if ( as_message && depth < decode_depth ) {

			base::writer summary;

			if ( known && known->type_name.size ( ) )
				short_type ( *schema, -1, known->type_name.get ( ), summary );
			else
				summary.add ( L"message" );

			summary.add ( L", " ).number ( length ).add ( length == 1 ? L" byte" : L" bytes" );

			int32_t slot = out.nodes.count ( );

			add_node ( out, depth, label.text ( ), summary.text ( ), offset + begin, at - begin );

			int32_t made = decode_protobuf_into ( inner, length, offset + start, depth + 1, schema, nested, out );

			if ( !made && length )
				out.nodes [ static_cast < size_t > ( slot ) ].value.set ( L"empty or not a message" );

			continue;

		}

		if ( known && known->packed && known->type != proto_type::STRING && known->type != proto_type::BYTES ) {

			int32_t p = 0;

			value.add ( L"[" );

			while ( p < length ) {

				uint64_t item = 0;

				if ( known->type == proto_type::FLOAT || known->type == proto_type::FIXED32 || known->type == proto_type::SFIXED32 ) {

					if ( p + 4 > length )
						break;

					item = load_u32 ( inner + p, false );
					p += 4;
					proto_scalar ( schema, known, 5, item, value );

				} else if ( known->type == proto_type::DOUBLE || known->type == proto_type::FIXED64 || known->type == proto_type::SFIXED64 ) {

					if ( p + 8 > length )
						break;

					item = load_u64 ( inner + p, false );
					p += 8;
					proto_scalar ( schema, known, 1, item, value );

				} else {

					if ( !read_varint ( inner, length, p, item ) )
						break;

					proto_scalar ( schema, known, 0, item, value );

				}

				if ( p < length )
					value.add ( L", " );

			}

			value.add ( L"]" );

		} else if ( as_text )
			quote_bytes ( inner, length, value );
		else {

			value.number ( length ).add ( length == 1 ? L" byte: " : L" bytes: " );
			hex_bytes ( inner, length, value );

		}

		add_node ( out, depth, label.text ( ), value.text ( ), offset + begin, at - begin );

	}

	return count;

}

bool wire::decode_protobuf ( const uint8_t* data, int32_t size, const proto_schema* schema, int32_t message, decoded& out ) {

	int32_t fields = 0;
	int32_t highest = 0;

	out.kind = format::PROTOBUF;
	out.nodes.clear ( );

	if ( !proto_valid ( data, size, fields, highest ) )
		return false;

	if ( schema && message >= 0 ) {

		base::writer title;

		title.add ( schema->messages [ static_cast < size_t > ( message ) ].full.get ( ) );
		add_node ( out, 0, L"message", title.text ( ), 0, size );
		decode_protobuf_into ( data, size, 0, 1, schema, message, out );

	} else
		decode_protobuf_into ( data, size, 0, 0, schema, -1, out );

	out.score = 30 + ( fields > 20 ? 20 : fields ) - ( highest > 1000 ? 30 : ( highest > 100 ? 10 : 0 ) ) + ( schema && message >= 0 ? 30 : 0 ) - ( mostly_text ( data, size ) && valid_utf8 ( data, size ) ? 40 : 0 );

	return true;

}

int32_t wire::match_message ( const proto_schema& schema, const uint8_t* data, int32_t size ) {

	int32_t best = -1;
	int32_t best_score = 0;

	for ( int32_t m = 0; m < schema.messages.count ( ); m++ ) {

		if ( schema.messages [ static_cast < size_t > ( m ) ].map_entry )
			continue;

		int32_t at = 0;
		int32_t score = 0;
		bool ok = true;

		while ( at < size && ok ) {

			int32_t field = 0;
			int32_t kind = 0;

			if ( !read_tag ( data, size, at, field, kind ) || !skip_field ( data, size, at, kind ) ) {

				ok = false;

				break;

			}

			const proto_field* known = message_field ( schema, m, field );

			if ( !known ) {

				score -= 3;

				continue;

			}

			proto_type type = known->type;
			int32_t expected = type == proto_type::DOUBLE || type == proto_type::FIXED64 || type == proto_type::SFIXED64 ? 1 : ( type == proto_type::FLOAT || type == proto_type::FIXED32 || type == proto_type::SFIXED32 ? 5 : ( type == proto_type::STRING || type == proto_type::BYTES || type == proto_type::MESSAGE ? 2 : 0 ) );

			score += expected == kind || ( kind == 2 && known->label == 3 ) ? 4 : -4;

		}

		if ( ok && score > best_score ) {

			best_score = score;
			best = m;

		}

	}

	return best;

}