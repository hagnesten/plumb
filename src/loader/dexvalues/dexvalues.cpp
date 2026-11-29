#include "loader/dexvalues/dexvalues.h"
#include "base/reals/reals.h"
#include "base/strings/strings.h"

const wchar_t* const loader::dex_access_words [ 18 ] = { L"public", L"private", L"protected", L"static", L"final", L"synchronized", L"volatile", L"bridge", L"transient", L"varargs", L"native", L"interface", L"abstract", L"strictfp", L"synthetic", L"annotation", L"enum", L"constructor" };

const uint32_t loader::dex_access_masks [ 18 ] = { 0x1, 0x2, 0x4, 0x8, 0x10, 0x20, 0x40, 0x40, 0x80, 0x80, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x10000 };

const uint8_t loader::dex_access_scopes [ 18 ] = { 7, 7, 7, 7, 7, 4, 2, 4, 2, 4, 4, 1, 5, 4, 7, 1, 3, 4 };

bool loader::dex_value_read ( const dex_part& part, dex_cursor& r, dex_value& out, int32_t depth ) {

	out = dex_value ( );

	if ( r.failed || r.at >= r.size || depth > 32 ) {

		r.failed = true;

		return false;

	}

	out.start = r.at;

	uint8_t head = r.data [ r.at++ ];

	out.type = head & 0x1F;
	out.arg = head >> 5;

	uint32_t width = out.arg + 1u;

	switch ( out.type ) {

		case dex_value_byte:
		case dex_value_short:
		case dex_value_char:
		case dex_value_int:
		case dex_value_long:
		case dex_value_float:
		case dex_value_double:
		case dex_value_method_type:
		case dex_value_method_handle:
		case dex_value_string:
		case dex_value_type:
		case dex_value_field:
		case dex_value_method:
		case dex_value_enum: {

			uint32_t limit = 4;

			if ( out.type == dex_value_byte )
				limit = 1;
			else if ( out.type == dex_value_short || out.type == dex_value_char )
				limit = 2;
			else if ( out.type == dex_value_long || out.type == dex_value_double )
				limit = 8;

			if ( width > limit || r.at + width > r.size ) {

				r.failed = true;

				return false;

			}

			uint64_t raw = 0;

			for ( uint32_t k = 0; k < width; k++ )
				raw |= static_cast < uint64_t > ( r.data [ r.at++ ] ) << ( k * 8 );

			if ( out.type == dex_value_byte || out.type == dex_value_short || out.type == dex_value_int || out.type == dex_value_long ) {

				uint32_t shift = 64 - width * 8;

				raw = shift ? static_cast < uint64_t > ( static_cast < int64_t > ( raw << shift ) >> shift ) : raw;

			} else if ( out.type == dex_value_float )
				raw <<= ( 4 - width ) * 8;
			else if ( out.type == dex_value_double )
				raw <<= ( 8 - width ) * 8;

			out.bits = raw;
			out.index = static_cast < uint32_t > ( raw );

			return true;

		}

		case dex_value_array: {

			out.count = r.uleb ( );
			out.body = r.at;

			for ( uint32_t k = 0; k < out.count && !r.failed; k++ ) {

				dex_value inner;

				dex_value_read ( part, r, inner, depth + 1 );

			}

			return !r.failed;

		}

		case dex_value_annotation: {

			out.index = r.uleb ( );
			out.count = r.uleb ( );
			out.body = r.at;

			for ( uint32_t k = 0; k < out.count && !r.failed; k++ ) {

				dex_value inner;

				r.uleb ( );
				dex_value_read ( part, r, inner, depth + 1 );

			}

			return !r.failed;

		}

		case dex_value_null:
			return true;

		case dex_value_boolean:
			out.bits = out.arg ? 1 : 0;
			return true;

		default:
			r.failed = true;
			return false;

	}

}

int64_t loader::dex_value_integer ( const dex_value& value ) {

	return static_cast < int64_t > ( value.bits );

}

bool loader::dex_value_array_next ( const dex_part& part, dex_cursor& r, dex_value& out ) {

	return dex_value_read ( part, r, out, 1 );

}

void loader::dex_char_text ( base::writer& out, uint16_t value ) {

	out.add ( L'\'' );

	if ( value == L'\'' )
		out.add ( L"\\'" );
	else if ( value == L'\\' )
		out.add ( L"\\\\" );
	else if ( value == L'\n' )
		out.add ( L"\\n" );
	else if ( value == L'\t' )
		out.add ( L"\\t" );
	else if ( value == L'\r' )
		out.add ( L"\\r" );
	else if ( value < 0x20 || value == 0x7F || ( value >= 0xD800 && value < 0xE000 ) || value >= 0xFFFE ) {

		out.add ( L"\\u" );

		for ( int32_t k = 3; k >= 0; k-- )
			out.add ( dex_hex_digits [ ( value >> ( k * 4 ) ) & 15 ] );

	} else
		out.add ( static_cast < wchar_t > ( value ) );

	out.add ( L'\'' );

}

void loader::dex_value_text ( const dex_part& part, const dex_value& value, base::writer& out, int32_t depth ) {

	auto signed_hex = [ & ] ( int64_t number ) {

		uint64_t magnitude = static_cast < uint64_t > ( number );

		if ( number < 0 ) {

			out.add ( L'-' );
			magnitude = 0 - magnitude;

		}

		int32_t digits = 1;

		while ( digits < 16 && ( magnitude >> ( digits * 4 ) ) )
			digits++;

		out.add ( L"0x" );

		for ( int32_t k = digits - 1; k >= 0; k-- )
			out.add ( dex_hex_digits [ ( magnitude >> ( k * 4 ) ) & 15 ] );

	};

	switch ( value.type ) {

		case dex_value_byte:
			signed_hex ( dex_value_integer ( value ) );
			out.add ( L't' );
			break;

		case dex_value_short:
			signed_hex ( dex_value_integer ( value ) );
			out.add ( L's' );
			break;

		case dex_value_char:
			dex_char_text ( out, static_cast < uint16_t > ( value.bits ) );
			break;

		case dex_value_int:
			signed_hex ( dex_value_integer ( value ) );
			break;

		case dex_value_long:
			signed_hex ( dex_value_integer ( value ) );
			out.add ( L'L' );
			break;

		case dex_value_float: {

			wchar_t text [ 48 ];

			base::real_text ( static_cast < double > ( __builtin_bit_cast ( float, static_cast < uint32_t > ( value.bits ) ) ), true, text, 48 );
			out.add ( text ).add ( L'f' );

			break;

		}

		case dex_value_double: {

			wchar_t text [ 48 ];

			base::real_text ( __builtin_bit_cast ( double, value.bits ), false, text, 48 );
			out.add ( text );

			break;

		}

		case dex_value_method_type:
			dex_proto ( part, value.index, out );
			break;

		case dex_value_method_handle:
			dex_handle ( part, value.index, out );
			break;

		case dex_value_string:
			dex_string ( part, value.index, out, true );
			break;

		case dex_value_type:
			dex_type ( part, value.index, out );
			break;

		case dex_value_field:
			dex_field ( part, value.index, out );
			break;

		case dex_value_method:
			dex_method_text ( part, value.index, out );
			break;

		case dex_value_enum:
			out.add ( L".enum " );
			dex_field ( part, value.index, out );
			break;

		case dex_value_array: {

			dex_cursor r;

			r.data = part.data + part.offset;
			r.size = part.size;
			r.at = value.body;
			out.add ( L"{" );

			for ( uint32_t k = 0; k < value.count && !r.failed; k++ ) {

				dex_value inner;

				if ( !dex_value_read ( part, r, inner, depth + 1 ) )
					break;

				if ( out.size ( ) > base::writer::capacity - 64 || k >= 64 ) {

					out.add ( L", \x2026" );

					break;

				}

				out.add ( k ? L", " : L" " );
				dex_value_text ( part, inner, out, depth + 1 );

			}

			out.add ( value.count ? L" }" : L"}" );

			break;

		}

		case dex_value_annotation: {

			dex_annotation inner;

			inner.type = value.index;
			inner.count = value.count;
			inner.body = value.body;
			dex_annotation_text ( part, inner, out, depth + 1 );

			break;

		}

		case dex_value_null:
			out.add ( L"null" );
			break;

		case dex_value_boolean:
			out.add ( value.bits ? L"true" : L"false" );
			break;

		default:
			out.add ( L"?" );
			break;

	}

}

bool loader::dex_annotation_body ( const dex_part& part, dex_cursor& r, dex_annotation& out ) {

	out.type = r.uleb ( );
	out.count = r.uleb ( );
	out.body = r.at;

	return !r.failed && out.count < 0x10000;

}

bool loader::dex_annotation_read ( const dex_part& part, uint32_t offset, dex_annotation& out ) {

	out = dex_annotation ( );

	uint64_t at = dex_data ( part, offset );

	if ( !at || at >= part.size )
		return false;

	dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = at + 1;
	out.offset = at;
	out.visibility = r.data [ at ];

	return dex_annotation_body ( part, r, out );

}

bool loader::dex_element_next ( const dex_part& part, dex_cursor& r, uint32_t& name, dex_value& value ) {

	name = r.uleb ( );

	return !r.failed && dex_value_read ( part, r, value, 1 );

}

bool loader::dex_element_find ( const dex_part& part, const dex_annotation& item, const wchar_t* name, dex_value& value ) {

	dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = item.body;

	for ( uint32_t k = 0; k < item.count; k++ ) {

		uint32_t key = 0;

		if ( !dex_element_next ( part, r, key, value ) )
			return false;

		if ( dex_string_is ( part, key, name ) )
			return true;

	}

	return false;

}

void loader::dex_annotation_text ( const dex_part& part, const dex_annotation& item, base::writer& out, int32_t depth ) {

	dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = item.body;
	out.add ( L"@" );
	dex_type ( part, item.type, out );
	out.add ( L"(" );

	for ( uint32_t k = 0; k < item.count; k++ ) {

		uint32_t name = 0;
		dex_value value;

		if ( depth > 16 || !dex_element_next ( part, r, name, value ) )
			break;

		out.add ( k ? L", " : L" " );
		dex_string ( part, name, out, false );
		out.add ( L" = " );
		dex_value_text ( part, value, out, depth + 1 );

	}

	out.add ( item.count ? L" )" : L")" );

}

void loader::dex_annotation_set ( const dex_part& part, uint32_t offset, base::list < dex_annotation >& out ) {

	out.clear ( );

	uint64_t at = dex_data ( part, offset );

	if ( !at || at + 4 > part.size )
		return;

	uint32_t count = dex_u32 ( part, at );

	for ( uint32_t k = 0; k < count && k < 4096 && at + 8 + k * 4ull <= part.size; k++ ) {

		dex_annotation item;

		if ( dex_annotation_read ( part, dex_u32 ( part, at + 4 + k * 4ull ), item ) )
			out.push ( item );

	}

}

void loader::dex_annotation_refs ( const dex_part& part, uint32_t offset, base::list < uint32_t >& sets ) {

	sets.clear ( );

	uint64_t at = dex_data ( part, offset );

	if ( !at || at + 4 > part.size )
		return;

	uint32_t count = dex_u32 ( part, at );

	for ( uint32_t k = 0; k < count && k < 256 && at + 8 + k * 4ull <= part.size; k++ )
		sets.push ( dex_u32 ( part, at + 4 + k * 4ull ) );

}

bool loader::dex_class_read ( const dex_part& part, uint32_t def, dex_class_def& out ) {

	out = dex_class_def ( );

	if ( def >= part.class_count )
		return false;

	uint64_t at = part.class_defs + def * 32ull;

	out.type = dex_u32 ( part, at );
	out.access = dex_u32 ( part, at + 4 );
	out.super = dex_u32 ( part, at + 8 );
	out.interfaces = dex_u32 ( part, at + 12 );
	out.source = dex_u32 ( part, at + 16 );
	out.annotations = dex_u32 ( part, at + 20 );
	out.data = dex_u32 ( part, at + 24 );
	out.statics = dex_u32 ( part, at + 28 );

	return true;

}

bool loader::dex_directory_read ( const dex_part& part, uint32_t def, dex_directory& out ) {

	out = dex_directory ( );

	dex_class_def info;

	if ( !dex_class_read ( part, def, info ) )
		return false;

	uint64_t at = dex_data ( part, info.annotations );

	if ( !at || at + 16 > part.size )
		return false;

	out.class_set = dex_u32 ( part, at );

	uint32_t fields = dex_u32 ( part, at + 4 );
	uint32_t methods = dex_u32 ( part, at + 8 );
	uint32_t parameters = dex_u32 ( part, at + 12 );
	uint64_t item = at + 16;

	if ( static_cast < uint64_t > ( fields ) + methods + parameters > ( part.size - item ) / 8 )
		return false;

	auto take = [ & ] ( uint32_t count, base::list < dex_member_set >& into ) {

		for ( uint32_t k = 0; k < count; k++ ) {

			dex_member_set& made = into.emplace ( );

			made.index = dex_u32 ( part, item );
			made.offset = dex_u32 ( part, item + 4 );
			item += 8;

		}

	};

	take ( fields, out.fields );
	take ( methods, out.methods );
	take ( parameters, out.parameters );

	return true;

}

void loader::dex_class_members ( const dex_part& part, uint32_t def, base::list < dex_member_def >& out ) {

	out.clear ( );

	dex_class_def info;

	if ( !dex_class_read ( part, def, info ) )
		return;

	uint64_t at = dex_data ( part, info.data );

	if ( !at || at >= part.size )
		return;

	dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = at;

	uint32_t counts [ 4 ];

	for ( int32_t k = 0; k < 4; k++ )
		counts [ k ] = r.uleb ( );

	for ( uint8_t group = 0; group < 4 && !r.failed; group++ ) {

		uint32_t index = 0;

		for ( uint32_t k = 0; k < counts [ group ] && !r.failed; k++ ) {

			dex_member_def& made = out.emplace ( );

			index += r.uleb ( );
			made.index = index;
			made.access = r.uleb ( );
			made.code = group >= 2 ? r.uleb ( ) : 0;
			made.group = group;

		}

	}

}

void loader::dex_type_list ( const dex_part& part, uint32_t offset, base::list < uint32_t >& out ) {

	out.clear ( );

	uint64_t at = dex_data ( part, offset );

	if ( !at || at + 4 > part.size )
		return;

	uint32_t count = dex_u32 ( part, at );

	for ( uint32_t k = 0; k < count && k < 65536 && at + 6 + k * 2ull <= part.size; k++ )
		out.push ( dex_u16 ( part, at + 4 + k * 2ull ) );

}

bool loader::dex_static_value ( const dex_part& part, uint32_t def, uint32_t ordinal, dex_value& out ) {

	out = dex_value ( );

	dex_class_def info;

	if ( !dex_class_read ( part, def, info ) )
		return false;

	uint64_t at = dex_data ( part, info.statics );

	if ( !at || at >= part.size )
		return false;

	dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = at;

	uint32_t count = r.uleb ( );

	if ( r.failed || ordinal >= count )
		return false;

	for ( uint32_t k = 0; k <= ordinal; k++ ) {

		if ( !dex_value_read ( part, r, out, 1 ) )
			return false;

	}

	return true;

}

void loader::dex_default_text ( const dex_part& part, uint32_t field, base::writer& out ) {

	base::writer type;

	if ( field < part.field_count )
		dex_type ( part, dex_u16 ( part, part.field_ids + field * 8ull + 2 ), type );

	wchar_t lead = type.text ( ) [ 0 ];

	if ( lead == L'L' || lead == L'[' )
		out.add ( L"null" );
	else if ( lead == L'Z' )
		out.add ( L"false" );
	else if ( lead == L'F' )
		out.add ( L"0.0f" );
	else if ( lead == L'D' )
		out.add ( L"0.0" );
	else if ( lead == L'J' )
		out.add ( L"0x0L" );
	else if ( lead == L'C' )
		out.add ( L"'\\u0000'" );
	else
		out.add ( L"0x0" );

}

bool loader::dex_string_is ( const dex_part& part, uint32_t index, const wchar_t* text ) {

	base::writer value;

	if ( index >= part.string_count )
		return false;

	dex_string ( part, index, value, false );

	return base::same_text ( value.text ( ), text );

}

bool loader::dex_type_is ( const dex_part& part, uint32_t index, const wchar_t* text ) {

	base::writer value;

	if ( index >= part.type_count )
		return false;

	dex_type ( part, index, value );

	return base::same_text ( value.text ( ), text );

}

const wchar_t* loader::dex_visibility_name ( uint8_t visibility ) {

	switch ( visibility ) {

		case 0:
			return L"build";

		case 1:
			return L"runtime";

		case 2:
			return L"system";

		default:
			return L"unknown";

	}

}

void loader::dex_access_text ( uint32_t flags, uint32_t what, base::writer& out ) {

	uint32_t scope = 1u << what;
	bool first = true;

	for ( int32_t k = 0; k < 18; k++ ) {

		if ( !( flags & dex_access_masks [ k ] ) || !( dex_access_scopes [ k ] & scope ) )
			continue;

		if ( !first )
			out.add ( L" " );

		out.add ( dex_access_words [ k ] );
		first = false;

	}

}

void loader::dex_join_strings ( const dex_part& part, const dex_value& array, base::writer& out ) {

	dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = array.body;

	for ( uint32_t k = 0; k < array.count; k++ ) {

		dex_value inner;

		if ( !dex_value_read ( part, r, inner, 1 ) )
			break;

		if ( inner.type == dex_value_string )
			dex_string ( part, inner.index, out, false );

	}

}

void loader::dex_list_values ( const dex_part& part, const dex_value& array, base::writer& out, const wchar_t* gap ) {

	dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = array.body;

	for ( uint32_t k = 0; k < array.count; k++ ) {

		dex_value inner;

		if ( !dex_value_read ( part, r, inner, 1 ) || out.size ( ) > base::writer::capacity - 64 )
			break;

		if ( k )
			out.add ( gap );

		if ( inner.type == dex_value_string )
			dex_string ( part, inner.index, out, false );
		else
			dex_value_text ( part, inner, out, 1 );

	}

}

bool loader::dex_system_text ( const dex_part& part, const dex_annotation& item, base::writer& out ) {

	base::writer type;
	dex_value value;

	dex_type ( part, item.type, type );

	const wchar_t* name = type.text ( );

	if ( !base::starts_with ( name, type.size ( ), L"Ldalvik/annotation/" ) )
		return false;

	if ( base::same_text ( name, L"Ldalvik/annotation/Signature;" ) && dex_element_find ( part, item, L"value", value ) && value.type == dex_value_array ) {

		out.add ( L"generic signature " );
		dex_join_strings ( part, value, out );

		return true;

	}

	if ( base::same_text ( name, L"Ldalvik/annotation/Throws;" ) && dex_element_find ( part, item, L"value", value ) && value.type == dex_value_array ) {

		out.add ( L"throws " );
		dex_list_values ( part, value, out, L", " );

		return true;

	}

	if ( base::same_text ( name, L"Ldalvik/annotation/InnerClass;" ) ) {

		dex_value flags;

		if ( dex_element_find ( part, item, L"name", value ) && value.type == dex_value_string ) {

			out.add ( L"inner class " );
			dex_string ( part, value.index, out, false );

		} else
			out.add ( L"anonymous inner class" );

		if ( dex_element_find ( part, item, L"accessFlags", flags ) && flags.type == dex_value_int && flags.bits ) {

			out.add ( L", " );
			dex_access_text ( static_cast < uint32_t > ( flags.bits ), 0, out );

		}

		return true;

	}

	if ( base::same_text ( name, L"Ldalvik/annotation/EnclosingMethod;" ) && dex_element_find ( part, item, L"value", value ) ) {

		out.add ( L"declared inside " );
		dex_value_text ( part, value, out, 1 );

		return true;

	}

	if ( base::same_text ( name, L"Ldalvik/annotation/EnclosingClass;" ) && dex_element_find ( part, item, L"value", value ) ) {

		out.add ( L"declared inside " );
		dex_value_text ( part, value, out, 1 );

		return true;

	}

	if ( base::same_text ( name, L"Ldalvik/annotation/MemberClasses;" ) && dex_element_find ( part, item, L"value", value ) && value.type == dex_value_array ) {

		out.add ( L"member classes " );
		dex_list_values ( part, value, out, L", " );

		return true;

	}

	if ( base::same_text ( name, L"Ldalvik/annotation/MethodParameters;" ) && dex_element_find ( part, item, L"names", value ) && value.type == dex_value_array ) {

		dex_value flags;
		dex_cursor names;
		dex_cursor masks;
		bool masked = dex_element_find ( part, item, L"accessFlags", flags ) && flags.type == dex_value_array;

		names.data = part.data + part.offset;
		names.size = part.size;
		names.at = value.body;
		masks = names;
		masks.at = masked ? flags.body : 0;
		out.add ( L"parameters " );

		for ( uint32_t k = 0; k < value.count; k++ ) {

			dex_value entry;
			dex_value mask;

			if ( !dex_value_read ( part, names, entry, 1 ) )
				break;

			if ( k )
				out.add ( L", " );

			if ( masked && k < flags.count && dex_value_read ( part, masks, mask, 1 ) && mask.bits ) {

				dex_access_text ( static_cast < uint32_t > ( mask.bits ), 1, out );
				out.add ( L" " );

			}

			if ( entry.type == dex_value_string )
				dex_string ( part, entry.index, out, false );
			else
				out.add ( L"(unnamed)" );

		}

		return true;

	}

	if ( base::same_text ( name, L"Ldalvik/annotation/AnnotationDefault;" ) && dex_element_find ( part, item, L"value", value ) ) {

		out.add ( L"defaults " );
		dex_value_text ( part, value, out, 1 );

		return true;

	}

	if ( base::same_text ( name, L"Ldalvik/annotation/SourceDebugExtension;" ) && dex_element_find ( part, item, L"value", value ) ) {

		out.add ( L"source debug extension " );
		dex_value_text ( part, value, out, 1 );

		return true;

	}

	if ( base::same_text ( name, L"Ldalvik/annotation/NestHost;" ) && dex_element_find ( part, item, L"host", value ) ) {

		out.add ( L"nest host " );
		dex_value_text ( part, value, out, 1 );

		return true;

	}

	if ( ( base::same_text ( name, L"Ldalvik/annotation/NestMembers;" ) && dex_element_find ( part, item, L"classes", value ) ) || ( base::same_text ( name, L"Ldalvik/annotation/PermittedSubclasses;" ) && dex_element_find ( part, item, L"value", value ) ) ) {

		out.add ( name [ 19 ] == L'N' ? L"nest members " : L"permitted subclasses " );

		if ( value.type == dex_value_array )
			dex_list_values ( part, value, out, L", " );
		else
			dex_value_text ( part, value, out, 1 );

		return true;

	}

	if ( base::same_text ( name, L"Ldalvik/annotation/Record;" ) && dex_element_find ( part, item, L"componentNames", value ) && value.type == dex_value_array ) {

		out.add ( L"record components " );
		dex_list_values ( part, value, out, L", " );

		return true;

	}

	return false;

}
