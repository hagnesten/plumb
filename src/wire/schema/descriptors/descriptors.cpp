#include "wire/schema/descriptors/descriptors.h"
#include "wire/decode/reader/reader.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool wire::looks_like_proto_name ( const uint8_t* data, int32_t length ) {

	if ( length < 7 || length > 300 )
		return false;

	for ( int32_t i = 0; i < length; i++ ) {

		uint8_t c = data [ i ];

		if ( !( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) || c == '_' || c == '/' || c == '.' || c == '-' ) )
			return false;

	}

	return data [ length - 6 ] == '.' && data [ length - 5 ] == 'p' && data [ length - 4 ] == 'r' && data [ length - 3 ] == 'o' && data [ length - 2 ] == 't' && data [ length - 1 ] == 'o';

}

bool wire::parse_field_descriptor ( const uint8_t* data, int32_t size, proto_field& out ) {

	int32_t at = 0;

	while ( at < size ) {

		int32_t field = 0;
		int32_t kind = 0;

		if ( !read_tag ( data, size, at, field, kind ) )
			return false;

		uint64_t value = 0;
		int32_t start = 0;
		int32_t length = 0;

		if ( kind == 0 ) {

			if ( !read_varint ( data, size, at, value ) )
				return false;

			if ( field == 3 )
				out.number = static_cast < int32_t > ( value );
			else if ( field == 4 )
				out.label = static_cast < int32_t > ( value );
			else if ( field == 5 )
				out.type = static_cast < proto_type > ( value );
			else if ( field == 9 )
				out.oneof = static_cast < int32_t > ( value );

			continue;

		}

		if ( kind != 2 ) {

			if ( !skip_field ( data, size, at, kind ) )
				return false;

			continue;

		}

		if ( !read_span ( data, size, at, start, length ) )
			return false;

		if ( field == 1 )
			text_from_utf8 ( data + start, length, out.name );
		else if ( field == 6 )
			text_from_utf8 ( data + start, length, out.type_name );
		else if ( field == 8 ) {

			int32_t inner = 0;

			while ( inner < length ) {

				int32_t option = 0;
				int32_t option_kind = 0;

				if ( !read_tag ( data + start, length, inner, option, option_kind ) )
					break;

				if ( option == 2 && option_kind == 0 ) {

					uint64_t packed = 0;

					read_varint ( data + start, length, inner, packed );
					out.packed = packed != 0;

				} else if ( !skip_field ( data + start, length, inner, option_kind ) )
					break;

			}

		}

	}

	return out.number > 0 && !out.name.empty ( ) && static_cast < int32_t > ( out.type ) >= 1 && static_cast < int32_t > ( out.type ) <= 18;

}

bool wire::parse_enum_descriptor ( const uint8_t* data, int32_t size, const wchar_t* scope, int32_t parent, int32_t file, proto_schema& schema ) {

	proto_enum made;
	int32_t at = 0;

	made.file = file;
	made.parent = parent;

	while ( at < size ) {

		int32_t field = 0;
		int32_t kind = 0;
		int32_t start = 0;
		int32_t length = 0;

		if ( !read_tag ( data, size, at, field, kind ) )
			return false;

		if ( kind != 2 ) {

			if ( !skip_field ( data, size, at, kind ) )
				return false;

			continue;

		}

		if ( !read_span ( data, size, at, start, length ) )
			return false;

		if ( field == 1 )
			text_from_utf8 ( data + start, length, made.name );
		else if ( field == 2 ) {

			proto_enum_value& value = made.values.emplace ( );
			int32_t inner = 0;

			while ( inner < length ) {

				int32_t part = 0;
				int32_t part_kind = 0;
				int32_t s = 0;
				int32_t l = 0;
				uint64_t number = 0;

				if ( !read_tag ( data + start, length, inner, part, part_kind ) )
					return false;

				if ( part == 1 && part_kind == 2 && read_span ( data + start, length, inner, s, l ) )
					text_from_utf8 ( data + start + s, l, value.name );
				else if ( part == 2 && part_kind == 0 && read_varint ( data + start, length, inner, number ) )
					value.number = static_cast < int32_t > ( number );
				else if ( !skip_field ( data + start, length, inner, part_kind ) )
					return false;

			}

		}

	}

	if ( made.name.empty ( ) )
		return false;

	base::writer full;

	if ( scope && scope [ 0 ] )
		full.add ( scope ).add ( L"." );

	full.add ( made.name.get ( ) );
	made.full.set ( full.text ( ) );
	schema.enums.push ( base::move ( made ) );

	return true;

}

bool wire::parse_message_descriptor ( const uint8_t* data, int32_t size, const wchar_t* scope, int32_t parent, int32_t file, proto_schema& schema ) {

	int32_t at = 0;
	int32_t index = schema.messages.count ( );

	schema.messages.emplace ( );
	schema.messages [ static_cast < size_t > ( index ) ].file = file;
	schema.messages [ static_cast < size_t > ( index ) ].parent = parent;

	base::text name;

	while ( at < size ) {

		int32_t field = 0;
		int32_t kind = 0;
		int32_t start = 0;
		int32_t length = 0;

		if ( !read_tag ( data, size, at, field, kind ) )
			return false;

		if ( kind != 2 ) {

			if ( !skip_field ( data, size, at, kind ) )
				return false;

			continue;

		}

		if ( !read_span ( data, size, at, start, length ) )
			return false;

		if ( field == 1 ) {

			text_from_utf8 ( data + start, length, name );
			schema.messages [ static_cast < size_t > ( index ) ].name.set ( name.get ( ) );

			base::writer full;

			if ( scope && scope [ 0 ] )
				full.add ( scope ).add ( L"." );

			full.add ( name.get ( ) );
			schema.messages [ static_cast < size_t > ( index ) ].full.set ( full.text ( ) );

		} else if ( field == 2 ) {

			proto_field made;

			if ( !parse_field_descriptor ( data + start, length, made ) )
				return false;

			schema.messages [ static_cast < size_t > ( index ) ].fields.push ( base::move ( made ) );

		} else if ( field == 3 || field == 4 ) {

			base::text own;

			own.set ( schema.messages [ static_cast < size_t > ( index ) ].full.get ( ) );

			bool ok = field == 3 ? parse_message_descriptor ( data + start, length, own.get ( ), index, file, schema ) : parse_enum_descriptor ( data + start, length, own.get ( ), index, file, schema );

			if ( !ok )
				return false;

		} else if ( field == 7 ) {

			int32_t inner = 0;

			while ( inner < length ) {

				int32_t option = 0;
				int32_t option_kind = 0;
				uint64_t flag = 0;

				if ( !read_tag ( data + start, length, inner, option, option_kind ) )
					break;

				if ( option == 7 && option_kind == 0 && read_varint ( data + start, length, inner, flag ) )
					schema.messages [ static_cast < size_t > ( index ) ].map_entry = flag != 0;
				else if ( !skip_field ( data + start, length, inner, option_kind ) )
					break;

			}

		} else if ( field == 8 ) {

			base::text oneof;
			int32_t inner = 0;
			int32_t s = 0;
			int32_t l = 0;
			int32_t part = 0;
			int32_t part_kind = 0;

			while ( inner < length && read_tag ( data + start, length, inner, part, part_kind ) ) {

				if ( part == 1 && part_kind == 2 && read_span ( data + start, length, inner, s, l ) )
					text_from_utf8 ( data + start + s, l, oneof );
				else if ( !skip_field ( data + start, length, inner, part_kind ) )
					break;

			}

			schema.messages [ static_cast < size_t > ( index ) ].oneofs.push ( base::move ( oneof ) );

		}

	}

	return !name.empty ( );

}

bool wire::parse_service_descriptor ( const uint8_t* data, int32_t size, int32_t file, proto_schema& schema ) {

	proto_service made;
	int32_t at = 0;

	made.file = file;

	while ( at < size ) {

		int32_t field = 0;
		int32_t kind = 0;
		int32_t start = 0;
		int32_t length = 0;

		if ( !read_tag ( data, size, at, field, kind ) )
			return false;

		if ( kind != 2 ) {

			if ( !skip_field ( data, size, at, kind ) )
				return false;

			continue;

		}

		if ( !read_span ( data, size, at, start, length ) )
			return false;

		if ( field == 1 )
			text_from_utf8 ( data + start, length, made.name );
		else if ( field == 2 ) {

			proto_method& method = made.methods.emplace ( );
			int32_t inner = 0;

			while ( inner < length ) {

				int32_t part = 0;
				int32_t part_kind = 0;
				int32_t s = 0;
				int32_t l = 0;
				uint64_t flag = 0;

				if ( !read_tag ( data + start, length, inner, part, part_kind ) )
					return false;

				if ( part_kind == 2 && part <= 3 && read_span ( data + start, length, inner, s, l ) )
					text_from_utf8 ( data + start + s, l, part == 1 ? method.name : ( part == 2 ? method.input : method.output ) );
				else if ( part_kind == 0 && ( part == 5 || part == 6 ) && read_varint ( data + start, length, inner, flag ) ) {

					if ( part == 5 )
						method.client_streaming = flag != 0;
					else
						method.server_streaming = flag != 0;

				} else if ( !skip_field ( data + start, length, inner, part_kind ) )
					return false;

			}

		}

	}

	if ( made.name.empty ( ) )
		return false;

	schema.services.push ( base::move ( made ) );

	return true;

}

int32_t wire::parse_file_descriptor ( const uint8_t* data, int32_t size, proto_schema& schema ) {

	static const int8_t kinds [ 15 ] = { -1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 2, -1, 0 };
	int32_t at = 0;
	int32_t file = schema.files.count ( );
	int32_t messages = schema.messages.count ( );
	int32_t enums = schema.enums.count ( );
	int32_t services = schema.services.count ( );
	proto_file made;
	bool named = false;
	bool content = false;

	while ( at < size ) {

		int32_t before = at;
		int32_t field = 0;
		int32_t kind = 0;

		if ( !read_tag ( data, size, at, field, kind ) || field > 14 || kinds [ field ] < 0 || ( kinds [ field ] != kind && !( field == 10 || field == 11 ) ) || ( field == 1 && named ) ) {

			at = before;

			break;

		}

		if ( kind != 2 ) {

			if ( !skip_field ( data, size, at, kind ) ) {

				at = before;

				break;

			}

			continue;

		}

		int32_t start = 0;
		int32_t length = 0;

		if ( !read_span ( data, size, at, start, length ) ) {

			at = before;

			break;

		}

		bool ok = true;
		int32_t messages_before = schema.messages.count ( );
		int32_t enums_before = schema.enums.count ( );

		if ( field == 1 ) {

			if ( !looks_like_proto_name ( data + start, length ) )
				return 0;

			text_from_utf8 ( data + start, length, made.name );
			named = true;

		} else if ( !named )
			return 0;
		else if ( field == 2 )
			text_from_utf8 ( data + start, length, made.package );
		else if ( field == 3 ) {

			base::text& dependency = made.dependencies.emplace ( );

			text_from_utf8 ( data + start, length, dependency );

		} else if ( field == 4 ) {

			ok = parse_message_descriptor ( data + start, length, made.package.get ( ), -1, file, schema );
			content = content || ok;

		} else if ( field == 5 ) {

			ok = parse_enum_descriptor ( data + start, length, made.package.get ( ), -1, file, schema );
			content = content || ok;

		} else if ( field == 6 ) {

			ok = parse_service_descriptor ( data + start, length, file, schema );
			content = content || ok;

		} else if ( field == 12 )
			text_from_utf8 ( data + start, length, made.syntax );

		if ( !ok ) {

			while ( schema.messages.count ( ) > messages_before )
				schema.messages.remove_at ( static_cast < size_t > ( schema.messages.count ( ) - 1 ) );

			while ( schema.enums.count ( ) > enums_before )
				schema.enums.remove_at ( static_cast < size_t > ( schema.enums.count ( ) - 1 ) );

			at = before;

			break;

		}

	}

	if ( !named || ( !content && made.dependencies.empty ( ) ) ) {

		while ( schema.messages.count ( ) > messages )
			schema.messages.remove_at ( static_cast < size_t > ( schema.messages.count ( ) - 1 ) );

		while ( schema.enums.count ( ) > enums )
			schema.enums.remove_at ( static_cast < size_t > ( schema.enums.count ( ) - 1 ) );

		while ( schema.services.count ( ) > services )
			schema.services.remove_at ( static_cast < size_t > ( schema.services.count ( ) - 1 ) );

		return 0;

	}

	made.size = static_cast < uint64_t > ( at );
	schema.files.push ( base::move ( made ) );

	return at;

}

int32_t wire::find_descriptors ( const uint8_t* image, uint64_t size, proto_schema& schema ) {

	int32_t found = 0;

	for ( uint64_t p = 0; p + 9 < size; p++ ) {

		if ( image [ p ] != 0x0A || image [ p + 1 ] < 7 || image [ p + 1 ] > 0x7F || p + 2 + image [ p + 1 ] > size )
			continue;

		if ( !looks_like_proto_name ( image + p + 2, image [ p + 1 ] ) )
			continue;

		base::text name;

		text_from_utf8 ( image + p + 2, image [ p + 1 ], name );

		bool seen = false;

		for ( const proto_file& item : schema.files )
			seen = seen || base::same_text ( item.name.get ( ), name.get ( ) );

		if ( seen )
			continue;

		uint64_t room = size - p;
		int32_t limit = room > 0x7FFFFFF0ull ? 0x7FFFFFF0 : static_cast < int32_t > ( room );
		int32_t used = parse_file_descriptor ( image + p, limit, schema );

		if ( used <= 0 )
			continue;

		schema.files.back ( ).offset = p;
		found++;
		p += static_cast < uint64_t > ( used ) - 1;

	}

	return found;

}