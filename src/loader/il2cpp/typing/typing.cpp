#include "loader/il2cpp/typing/typing.h"
#include "loader/il2cpp/binding/binding.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

bool loader::il2cpp_find_registration ( const binary& file, const il2cpp_metadata& m, il2cpp_registration& out ) {

	out = il2cpp_registration ( );

	uint32_t width = file.wide ( ) ? 8 : 4;
	uint64_t definitions = static_cast < uint64_t > ( il2cpp_type_count ( m ) );

	if ( !definitions )
		return false;

	auto word = [ & ] ( uint64_t at ) {

		uint64_t value = 0;

		for ( uint32_t i = 0; i < width; i++ )
			value |= static_cast < uint64_t > ( file.data [ at + i ] ) << ( i * 8 );

		return value;

	};

	for ( const section& item : file.sections ) {

		if ( item.execute || !item.raw || item.offset >= file.size || item.type == kind::HEADER )
			continue;

		uint64_t end = base::min ( item.offset + item.raw, file.size );
		uint64_t first = ( item.offset + width - 1 ) & ~static_cast < uint64_t > ( width - 1 );

		for ( uint64_t at = first + width * 10ull; at + width * 4ull <= end; at += width ) {

			if ( word ( at ) != definitions || word ( at + width * 2ull ) != definitions )
				continue;

			uint64_t start = at - width * 10ull;
			uint64_t type_count = word ( start + width * 6ull );
			uint64_t types = word ( start + width * 7ull );
			uint64_t offsets = word ( at + width );
			uint64_t sizes = word ( at + width * 3ull );
			uint64_t probe = 0;
			uint64_t address = 0;

			if ( !type_count || type_count > 0x1000000 || !il2cpp_read_pointer ( file, types, width, probe ) || !probe || !il2cpp_read_pointer ( file, types + ( type_count - 1 ) * width, width, probe ) || !probe )
				continue;

			if ( !il2cpp_read_pointer ( file, offsets, width, probe ) || !il2cpp_read_pointer ( file, sizes + ( definitions - 1 ) * width, width, probe ) || !file.address_of ( start, address ) )
				continue;

			out.address = address;
			out.types = types;
			out.type_count = static_cast < int32_t > ( type_count );
			out.field_offsets = offsets;
			out.sizes = sizes;
			out.definition_count = static_cast < int32_t > ( definitions );

			return true;

		}

	}

	return false;

}

bool loader::il2cpp_read_type ( const il2cpp_typing& t, uint64_t address, il2cpp_type_ref& out ) {

	out = il2cpp_type_ref ( );

	uint64_t data = 0;
	uint64_t bits = 0;

	if ( !address || !il2cpp_read_pointer ( *t.file, address, t.width, data ) || !il2cpp_read_pointer ( *t.file, address + t.width, 4, bits ) )
		return false;

	out.address = address;
	out.data = data;
	out.attrs = static_cast < uint16_t > ( bits & 0xFFFF );
	out.kind = static_cast < uint8_t > ( ( bits >> 16 ) & 0xFF );
	out.byref = ( bits >> ( t.m->version >= 29 ? 29 : 30 ) ) & 1;

	return out.kind >= IL2CPP_VOID && out.kind <= IL2CPP_MVAR;

}

bool loader::il2cpp_type_at ( const il2cpp_typing& t, int32_t index, il2cpp_type_ref& out ) {

	out = il2cpp_type_ref ( );

	uint64_t address = 0;

	if ( !t.registration.types || index < 0 || index >= t.registration.type_count || !il2cpp_read_pointer ( *t.file, t.registration.types + static_cast < uint64_t > ( index ) * t.width, t.width, address ) )
		return false;

	return il2cpp_read_type ( t, address, out );

}

int32_t loader::il2cpp_definition_of ( const il2cpp_typing& t, const il2cpp_type_ref& type ) {

	uint64_t index = ~0ull;

	if ( type.kind == IL2CPP_CLASS || type.kind == IL2CPP_VALUETYPE )
		index = type.data & 0xFFFFFFFFull;
	else if ( type.kind == IL2CPP_GENERICINST ) {

		uint64_t value = 0;

		if ( t.m->version >= 27 ) {

			il2cpp_type_ref inner;

			if ( il2cpp_read_pointer ( *t.file, type.data, t.width, value ) && il2cpp_read_type ( t, value, inner ) && ( inner.kind == IL2CPP_CLASS || inner.kind == IL2CPP_VALUETYPE ) )
				index = inner.data & 0xFFFFFFFFull;

		} else if ( il2cpp_read_pointer ( *t.file, type.data, 4, value ) )
			index = value;

	}

	return index < static_cast < uint64_t > ( il2cpp_type_count ( *t.m ) ) ? static_cast < int32_t > ( index ) : -1;

}

void loader::il2cpp_identifier ( const char* text, base::writer& out ) {

	if ( !text || !text [ 0 ] ) {

		out.add ( L"_" );

		return;

	}

	if ( text [ 0 ] >= '0' && text [ 0 ] <= '9' )
		out.add ( L'_' );

	for ( const char* at = text; *at; at++ ) {

		char c = *at;
		bool keep = ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) || c == '_';

		out.add ( keep ? static_cast < wchar_t > ( c ) : L'_' );

	}

}

void loader::il2cpp_class_name ( const il2cpp_typing& t, int32_t definition, bool space, base::writer& out ) {

	base::writer made;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		bool spaced = space && !pass;
		int32_t chain [ 8 ];
		int32_t depth = 0;

		made.clear ( );

		for ( int32_t at = definition; at >= 0 && depth < 8; ) {

			il2cpp_type_view view;
			il2cpp_type_ref outer;

			chain [ depth++ ] = at;

			if ( !il2cpp_type ( *t.m, at, view ) || view.declaring < 0 || !il2cpp_type_at ( t, view.declaring, outer ) )
				break;

			at = il2cpp_definition_of ( t, outer );

		}

		for ( int32_t k = depth - 1; k >= 0; k-- ) {

			il2cpp_type_view view;

			if ( !il2cpp_type ( *t.m, chain [ k ], view ) ) {

				made.add ( L"Unknown" );

				continue;

			}

			const char* name_space = il2cpp_string ( *t.m, view.space );

			if ( k == depth - 1 && spaced && name_space && name_space [ 0 ] ) {

				il2cpp_identifier ( name_space, made );
				made.add ( L'_' );

			}

			il2cpp_identifier ( il2cpp_string ( *t.m, view.name ), made );

			if ( k )
				made.add ( L'_' );

		}

		if ( made.size ( ) <= 45 || !space )
			break;

	}

	for ( int32_t i = 0; i < made.size ( ) && i < 45; i++ )
		out.add ( made.text ( ) [ i ] );

}

int32_t loader::il2cpp_value_size ( const il2cpp_typing& t, int32_t definition ) {

	uint64_t record = 0;
	uint64_t size = 0;

	if ( !t.registration.sizes || definition < 0 || definition >= t.registration.definition_count || !il2cpp_read_pointer ( *t.file, t.registration.sizes + static_cast < uint64_t > ( definition ) * t.width, t.width, record ) || !record || !il2cpp_read_pointer ( *t.file, record, 4, size ) )
		return -1;

	return size > t.width * 2ull && size < 0x10000000ull ? static_cast < int32_t > ( size - t.width * 2ull ) : -1;

}

bool loader::il2cpp_by_value ( const il2cpp_typing& t, const il2cpp_type_ref& type, int32_t& size ) {

	size = -1;

	if ( type.byref || ( type.kind != IL2CPP_VALUETYPE && type.kind != IL2CPP_GENERICINST ) )
		return false;

	int32_t definition = il2cpp_definition_of ( t, type );
	il2cpp_type_view view;

	if ( definition < 0 || !il2cpp_type ( *t.m, definition, view ) || ( view.bits & 2 ) || !( view.bits & 1 ) )
		return false;

	if ( type.kind == IL2CPP_VALUETYPE )
		size = il2cpp_value_size ( t, definition );

	return true;

}

bool loader::il2cpp_c_type ( const il2cpp_typing& t, const il2cpp_type_ref& type, base::writer& out, int32_t depth ) {

	static const wchar_t* const primitives [ ] = { nullptr, L"void", L"bool", L"uint16_t", L"int8_t", L"uint8_t", L"int16_t", L"uint16_t", L"int32_t", L"uint32_t", L"int64_t", L"uint64_t", L"float", L"double" };
	static const wchar_t* const systems [ ] = { nullptr, nullptr, L"System_Boolean", L"System_Char", L"System_SByte", L"System_Byte", L"System_Int16", L"System_UInt16", L"System_Int32", L"System_UInt32", L"System_Int64", L"System_UInt64", L"System_Single", L"System_Double", L"System_String" };

	if ( depth > 4 ) {

		out.add ( L"void*" );

		return true;

	}

	if ( type.kind >= IL2CPP_VOID && type.kind <= IL2CPP_R8 )
		out.add ( primitives [ type.kind ] );
	else if ( type.kind == IL2CPP_STRING )
		out.add ( L"System_String_o*" );
	else if ( type.kind == IL2CPP_I )
		out.add ( L"intptr_t" );
	else if ( type.kind == IL2CPP_U )
		out.add ( L"uintptr_t" );
	else if ( type.kind == IL2CPP_OBJECT || type.kind == IL2CPP_VAR || type.kind == IL2CPP_MVAR || type.kind == IL2CPP_TYPEDBYREF )
		out.add ( L"Il2CppObject*" );
	else if ( type.kind == IL2CPP_FNPTR )
		out.add ( L"void*" );
	else if ( type.kind == IL2CPP_ARRAY )
		out.add ( L"Il2CppArray*" );
	else if ( type.kind == IL2CPP_PTR ) {

		il2cpp_type_ref inner;

		if ( il2cpp_read_type ( t, type.data, inner ) && il2cpp_c_type ( t, inner, out, depth + 1 ) )
			out.add ( L"*" );
		else
			out.add ( L"void*" );

	} else if ( type.kind == IL2CPP_SZARRAY ) {

		il2cpp_type_ref inner;
		int32_t definition = -1;

		if ( !il2cpp_read_type ( t, type.data, inner ) )
			out.add ( L"Il2CppArray*" );
		else if ( inner.kind < sizeof ( systems ) / sizeof ( systems [ 0 ] ) && systems [ inner.kind ] )
			out.add ( systems [ inner.kind ] ).add ( L"_array*" );
		else if ( inner.kind == IL2CPP_OBJECT )
			out.add ( L"System_Object_array*" );
		else if ( inner.kind == IL2CPP_I || inner.kind == IL2CPP_U )
			out.add ( inner.kind == IL2CPP_I ? L"System_IntPtr_array*" : L"System_UIntPtr_array*" );
		else if ( ( definition = il2cpp_definition_of ( t, inner ) ) >= 0 ) {

			il2cpp_class_name ( t, definition, true, out );
			out.add ( L"_array*" );

		} else
			out.add ( L"Il2CppArray*" );

	} else if ( type.kind == IL2CPP_CLASS || type.kind == IL2CPP_VALUETYPE || type.kind == IL2CPP_GENERICINST ) {

		int32_t definition = il2cpp_definition_of ( t, type );
		il2cpp_type_view view;

		if ( definition < 0 || !il2cpp_type ( *t.m, definition, view ) )
			return false;

		il2cpp_type_ref element;

		if ( ( view.bits & 2 ) && type.kind == IL2CPP_VALUETYPE ) {

			if ( !il2cpp_type_at ( t, view.element, element ) || element.kind < IL2CPP_BOOLEAN || element.kind > IL2CPP_U8 || !il2cpp_c_type ( t, element, out, depth + 1 ) )
				out.add ( L"int32_t" );

		} else {

			il2cpp_class_name ( t, definition, true, out );
			out.add ( ( view.bits & 1 ) ? L"_o" : L"_o*" );

		}

	} else
		return false;

	if ( type.byref )
		out.add ( L"*" );

	return true;

}

bool loader::il2cpp_method_name ( const il2cpp_typing& t, int32_t definition, int32_t method, base::writer& out ) {

	il2cpp_method_view view;

	if ( !il2cpp_method ( *t.m, method, view ) )
		return false;

	base::writer made;

	il2cpp_class_name ( t, definition, false, made );
	made.add ( L"__" );
	il2cpp_identifier ( il2cpp_string ( *t.m, view.name ), made );

	for ( int32_t i = 0; i < made.size ( ) && i < 63; i++ )
		out.add ( made.text ( ) [ i ] );

	return true;

}

bool loader::il2cpp_prototype ( const il2cpp_typing& t, int32_t definition, int32_t method, base::writer& out ) {

	static const char* const reserved [ ] = { "method", "__this", "__return", "int", "char", "short", "long", "float", "double", "void", "signed", "unsigned", "const", "struct", "class", "enum", "union", "volatile", "auto", "register", "bool", "_Bool", "restrict" };

	il2cpp_method_view view;

	if ( !il2cpp_method ( *t.m, method, view ) )
		return false;

	base::writer name;
	base::writer result;
	base::writer list;
	il2cpp_type_ref type;
	int32_t size = -1;
	int32_t count = 0;
	bool typed = t.registration.types != 0;

	il2cpp_method_name ( t, definition, method, name );

	if ( !typed || !il2cpp_type_at ( t, view.returns, type ) || !il2cpp_c_type ( t, type, result, 0 ) ) {

		result.clear ( );
		result.add ( L"intptr_t" );

	} else if ( il2cpp_by_value ( t, type, size ) && size > 0 && size != 1 && size != 2 && size != 4 && size != 8 ) {

		result.add ( L"*" );
		list.add ( result.text ( ) ).add ( L" __return" );
		count++;

	}

	if ( !( view.flags & 0x10 ) ) {

		if ( count )
			list.add ( L", " );

		il2cpp_class_name ( t, definition, true, list );
		list.add ( L"_o* __this" );
		count++;

	}

	for ( int32_t k = 0; k < view.parameter_count; k++ ) {

		il2cpp_parameter_view parameter;
		base::writer text;

		if ( !il2cpp_parameter ( *t.m, view.parameter_start + k, parameter ) )
			return false;

		if ( !typed || !il2cpp_type_at ( t, parameter.type, type ) || !il2cpp_c_type ( t, type, text, 0 ) ) {

			text.clear ( );
			text.add ( L"intptr_t" );

		} else if ( il2cpp_by_value ( t, type, size ) && size > 0 && size != 1 && size != 2 && size != 4 && size != 8 )
			text.add ( L"*" );

		base::writer label;
		const char* given = il2cpp_string ( *t.m, parameter.name );

		if ( given && given [ 0 ] )
			il2cpp_identifier ( given, label );
		else
			label.add ( L"arg" ).number ( k );

		bool clash = false;

		for ( const char* word : reserved )
			clash = clash || ( given && base::same_text ( given, word ) );

		if ( clash )
			label.add ( L"_" );

		if ( count )
			list.add ( L", " );

		list.add ( text.text ( ) ).add ( L" " );

		for ( int32_t i = 0; i < label.size ( ) && i < 48; i++ )
			list.add ( label.text ( ) [ i ] );

		count++;

	}

	if ( count )
		list.add ( L", " );

	list.add ( L"const MethodInfo* method" );
	count++;

	if ( count > 16 || list.size ( ) + name.size ( ) + result.size ( ) + 8 >= base::writer::capacity )
		return false;

	out.add ( result.text ( ) ).add ( L" " ).add ( name.text ( ) ).add ( L"(" ).add ( list.text ( ) ).add ( L")" );

	return true;

}

int32_t loader::il2cpp_records ( const il2cpp_typing& t, base::list < declared_record >& out ) {

	out.clear ( );

	if ( !t.registration.field_offsets || !t.registration.types )
		return 0;

	int32_t header = static_cast < int32_t > ( t.width * 2 );

	for ( int32_t definition = 0; definition < t.registration.definition_count; definition++ ) {

		il2cpp_type_view view;

		if ( !il2cpp_type ( *t.m, definition, view ) || view.generic >= 0 || ( view.flags & 0x20 ) || ( view.bits & 2 ) )
			continue;

		bool value = ( view.bits & 1 ) != 0;
		int32_t chain [ 32 ];
		int32_t depth = 0;

		for ( int32_t at = definition; at >= 0 && depth < 32; ) {

			il2cpp_type_view step;
			il2cpp_type_ref parent;

			chain [ depth++ ] = at;

			if ( value || !il2cpp_type ( *t.m, at, step ) || step.parent < 0 || !il2cpp_type_at ( t, step.parent, parent ) )
				break;

			at = il2cpp_definition_of ( t, parent );

		}

		declared_record record;

		for ( int32_t k = depth - 1; k >= 0; k-- ) {

			il2cpp_type_view step;
			uint64_t offsets = 0;

			if ( !il2cpp_type ( *t.m, chain [ k ], step ) || !step.field_count || !il2cpp_read_pointer ( *t.file, t.registration.field_offsets + static_cast < uint64_t > ( chain [ k ] ) * t.width, t.width, offsets ) || !offsets )
				continue;

			for ( int32_t f = 0; f < step.field_count; f++ ) {

				il2cpp_field_view field;
				il2cpp_type_ref type;
				uint64_t raw = 0;

				if ( !il2cpp_field ( *t.m, step.field_start + f, field ) || !il2cpp_type_at ( t, field.type, type ) || ( type.attrs & 0x10 ) || !il2cpp_read_pointer ( *t.file, offsets + static_cast < uint64_t > ( f ) * 4, 4, raw ) )
					continue;

				int32_t offset = static_cast < int32_t > ( static_cast < uint32_t > ( raw ) ) - ( value ? header : 0 );

				if ( offset < ( value ? 0 : header ) || offset > 0x1000000 )
					continue;

				declared_field& made = record.fields.emplace ( );
				base::writer text;
				base::writer label;

				if ( !il2cpp_c_type ( t, type, text, 0 ) )
					text.add ( L"void*" );

				il2cpp_identifier ( il2cpp_string ( *t.m, field.name ), label );
				made.offset = offset;
				made.name.set ( label.text ( ) );
				made.type.set ( text.text ( ) );

			}

		}

		if ( record.fields.empty ( ) )
			continue;

		base::sort ( record.fields.data ( ), record.fields.count ( ), [ ] ( const declared_field& a, const declared_field& b ) { return a.offset < b.offset; } );

		int32_t size = il2cpp_value_size ( t, definition );

		record.size = size > 0 ? size + ( value ? 0 : header ) : 0;

		for ( int32_t i = 0; i < record.fields.count ( ); i++ ) {

			declared_field& item = record.fields [ static_cast < size_t > ( i ) ];
			int32_t next = i + 1 < record.fields.count ( ) ? record.fields [ static_cast < size_t > ( i + 1 ) ].offset : record.size;

			item.size = next > item.offset ? next - item.offset : static_cast < int32_t > ( t.width );

		}

		if ( !value ) {

			declared_field klass;
			declared_field monitor;

			klass.offset = 0;
			klass.size = static_cast < int32_t > ( t.width );
			klass.name.set ( L"klass" );
			klass.type.set ( L"Il2CppClass*" );
			monitor.offset = static_cast < int32_t > ( t.width );
			monitor.size = static_cast < int32_t > ( t.width );
			monitor.name.set ( L"monitor" );
			monitor.type.set ( L"void*" );
			record.fields.insert ( 0, monitor );
			record.fields.insert ( 0, klass );

		}

		base::writer name;

		il2cpp_class_name ( t, definition, true, name );
		name.add ( L"_o" );
		record.name.set ( name.text ( ) );
		out.push ( base::move ( record ) );

	}

	base::sort ( out.data ( ), out.count ( ), [ ] ( const declared_record& a, const declared_record& b ) {

		const wchar_t* x = a.name.get ( );
		const wchar_t* y = b.name.get ( );

		while ( *x && *x == *y ) {

			x++;
			y++;

		}

		return *x < *y;

	} );

	int32_t kept = 0;

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		if ( kept && base::same_text ( out [ static_cast < size_t > ( kept - 1 ) ].name.get ( ), out [ static_cast < size_t > ( i ) ].name.get ( ) ) )
			continue;

		if ( kept != i )
			out [ static_cast < size_t > ( kept ) ] = base::move ( out [ static_cast < size_t > ( i ) ] );

		kept++;

	}

	out.resize ( static_cast < size_t > ( kept ) );

	return out.count ( );

}