#include "fitting/export/export.h"
#include "fitting/values/values.h"
#include "base/strings/strings.h"

void fitting::put_line ( base::list < wchar_t >& out, const wchar_t* text ) {

	for ( ; text && *text; text++ )
		out.push ( *text );

	out.push ( L'\n' );

}

void fitting::class_order ( const model& m, base::list < int32_t >& order ) {

	int32_t count = m.classes.count ( );
	base::list < uint8_t > state;

	order.clear ( );
	state.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t root = 0; root < count; root++ ) {

		if ( state [ static_cast < size_t > ( root ) ] )
			continue;

		base::list < int32_t > stack;
		base::list < int32_t > cursor;

		stack.push ( root );
		cursor.push ( 0 );
		state [ static_cast < size_t > ( root ) ] = 1;

		while ( !stack.empty ( ) ) {

			int32_t at = stack.back ( );
			const klass& owner = m.classes [ static_cast < size_t > ( at ) ];
			int32_t& next = cursor.back ( );
			bool pushed = false;

			while ( next < owner.nodes.count ( ) ) {

				const node& item = owner.nodes [ static_cast < size_t > ( next++ ) ];
				bool inside = item.type == kind::INSTANCE || ( item.type == kind::ARRAY && item.element == kind::INSTANCE );
				int32_t target = item.target;

				if ( !inside || target < 0 || target >= count || state [ static_cast < size_t > ( target ) ] )
					continue;

				state [ static_cast < size_t > ( target ) ] = 1;
				stack.push ( target );
				cursor.push ( 0 );
				pushed = true;

				break;

			}

			if ( pushed )
				continue;

			state [ static_cast < size_t > ( at ) ] = 2;
			order.push ( at );
			stack.pop ( );
			cursor.pop ( );

		}

	}

}

void fitting::header_text ( const model& m, int32_t pointer_size, const vtable_names& names, base::list < wchar_t >& out ) {

	out.clear ( );
	put_line ( out, L"#pragma once" );
	put_line ( out, L"" );
	put_line ( out, L"#include <stdint.h>" );
	put_line ( out, L"" );

	if ( needs_math_types ( m ) ) {

		put_line ( out, L"struct Vector2 { float x, y; };" );
		put_line ( out, L"struct Vector3 { float x, y, z; };" );
		put_line ( out, L"struct Vector4 { float x, y, z, w; };" );
		put_line ( out, L"struct Matrix3x3 { float m[3][3]; };" );
		put_line ( out, L"struct Matrix4x4 { float m[4][4]; };" );
		put_line ( out, L"" );

	}

	for ( const klass& owner : m.classes ) {

		base::writer line;

		line.add ( L"struct " ).add ( owner.name.get ( ) ).add ( L";" );
		put_line ( out, line.text ( ) );

	}

	put_line ( out, L"" );

	for ( int32_t c = 0; c < m.classes.count ( ); c++ ) {

		const klass& owner = m.classes [ static_cast < size_t > ( c ) ];

		for ( int32_t n = 0; n < owner.nodes.count ( ); n++ ) {

			const node& item = owner.nodes [ static_cast < size_t > ( n ) ];

			if ( item.type != kind::VTABLE )
				continue;

			base::writer line;

			line.add ( L"struct " ).add ( owner.name.get ( ) ).add ( L"_vtable" );

			if ( n )
				line.add ( L"_" ).hex ( static_cast < uint64_t > ( node_offset ( m, c, n, pointer_size ) ), 4 );

			put_line ( out, line.text ( ) );
			put_line ( out, L"{" );

			for ( int32_t e = 0; e < ( item.length > 0 ? item.length : 1 ); e++ ) {

				wchar_t name [ 200 ];
				base::writer entry;

				if ( !names.name_of || !names.name_of ( names.context, c, n, e, name, 200 ) ) {

					base::writer fallback;

					fallback.add ( L"virtual_" ).number ( e );
					base::copy_text ( fallback.text ( ), name, 200 );

				}

				entry.add ( L"\tvoid* " ).add ( name ).add ( L";" );
				put_line ( out, entry.text ( ) );

			}

			put_line ( out, L"};" );
			put_line ( out, L"" );

		}

	}

	base::list < int32_t > order;

	class_order ( m, order );

	for ( int32_t c : order ) {

		const klass& owner = m.classes [ static_cast < size_t > ( c ) ];
		base::writer head;

		head.add ( L"struct " ).add ( owner.name.get ( ) );
		put_line ( out, head.text ( ) );
		put_line ( out, L"{" );

		int32_t offset = 0;
		int32_t pad_start = -1;
		int32_t pad_size = 0;

		auto flush = [ & ] ( ) {

			if ( pad_start < 0 )
				return;

			base::writer line;

			line.add ( L"\tuint8_t pad_" ).hex ( static_cast < uint64_t > ( pad_start ), 4 ).add ( L"[" ).number ( pad_size ).add ( L"];" );
			put_line ( out, line.text ( ) );
			pad_start = -1;
			pad_size = 0;

		};

		for ( int32_t n = 0; n < owner.nodes.count ( ); n++ ) {

			const node& item = owner.nodes [ static_cast < size_t > ( n ) ];
			int32_t size = node_size ( m, item, pointer_size );

			if ( is_hex ( item.type ) && item.name.empty ( ) ) {

				if ( pad_start < 0 )
					pad_start = offset;

				pad_size += size;
				offset += size;

				continue;

			}

			flush ( );

			base::writer line;
			base::writer name;

			field_name ( item, offset, name );
			line.add ( L"\t" );

			if ( item.type == kind::VTABLE ) {

				line.add ( owner.name.get ( ) ).add ( L"_vtable" );

				if ( n )
					line.add ( L"_" ).hex ( static_cast < uint64_t > ( offset ), 4 );

				line.add ( L"*" );

			} else if ( is_hex ( item.type ) )
				line.add ( L"uint8_t" );
			else
				c_type ( m, item, line );

			line.add ( L" " ).add ( name.text ( ) );

			if ( is_hex ( item.type ) )
				line.add ( L"[" ).number ( size ).add ( L"]" );
			else
				c_suffix ( item, line );

			line.add ( L";" );

			if ( !item.comment.empty ( ) )
				line.add ( L" // " ).add ( item.comment.get ( ) );

			put_line ( out, line.text ( ) );
			offset += size;

		}

		flush ( );
		put_line ( out, L"};" );

		base::writer check;

		check.add ( L"static_assert(sizeof(" ).add ( owner.name.get ( ) ).add ( L") == 0x" ).hex ( static_cast < uint64_t > ( offset ) ).add ( L", \"" ).add ( owner.name.get ( ) ).add ( L" size\");" );
		put_line ( out, check.text ( ) );
		put_line ( out, L"" );

	}

}

void fitting::decompiler_fields ( const model& m, int32_t index, int32_t pointer_size, base::list < field_out >& out ) {

	out.clear ( );

	if ( index < 0 || index >= m.classes.count ( ) )
		return;

	const klass& owner = m.classes [ static_cast < size_t > ( index ) ];
	int32_t offset = 0;

	for ( const node& item : owner.nodes ) {

		int32_t size = node_size ( m, item, pointer_size );

		if ( !is_hex ( item.type ) || !item.name.empty ( ) ) {

			field_out& made = out.emplace ( );
			base::writer name;
			base::writer type;

			field_name ( item, offset, name );

			if ( is_hex ( item.type ) )
				type.add ( L"char[" ).number ( size ).add ( L"]" );
			else
				plain_type ( m, item, type );

			made.offset = offset;
			made.size = size;
			made.name.set ( name.text ( ) );
			made.type.set ( type.text ( ) );

		}

		offset += size;

	}

}
