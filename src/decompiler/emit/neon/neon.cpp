#include "decompiler/emit/neon/neon.h"
#include "decompiler/lift/arm64/neon/arm64_neon.h"
#include "decompiler/lift/arm64/vectors/arm64_vectors.h"
#include "decompiler/lift/arm64/abi/arm64_abi.h"
#include "base/writer/writer.h"

void decompiler::neon_type ( emitter& e, int32_t code ) {

	wchar_t text [ 32 ];

	a64_code_text ( code, text, 32 );
	e.out.put ( text, syntax::TYPE );

}

void decompiler::neon_arg ( emitter& e, int32_t argument, int32_t expected ) {

	builder& b = e.b;
	const expr node = b.exprs [ static_cast < size_t > ( argument ) ];
	bool single = expected && a64_code_count ( expected ) == 1;

	if ( single && node.kind == op::LOAD && node.a >= 0 && node.size == a64_code_bytes ( expected ) ) {

		e.out.put ( L"*(" );
		neon_type ( e, expected );
		e.out.put ( L" *)" );
		e.value ( node.a, 14 );

		return;

	}

	if ( single && node.kind == op::CONST && node.value == 0 && node.size >= 8 ) {

		int32_t n = 0;
		wchar_t name [ 32 ];
		int32_t shape = a64_code_shape ( expected );

		for ( const wchar_t* part = ( shape & 1 ) ? L"vdupq_n_" : L"vdup_n_"; *part; part++ )
			name [ n++ ] = *part;

		a64_suffix ( a64_code_flavor ( expected ), shape, name, n, 30 );
		name [ n ] = 0;
		e.out.put ( name, syntax::FUNCTION );
		e.out.put ( L"(" );
		e.out.put ( L"0", syntax::NUMBER );
		e.out.put ( L")" );

		return;

	}

	int32_t have = a64_value_code ( b, argument, nullptr, 0 );

	if ( single && have && have != expected && a64_code_count ( have ) == 1 ) {

		e.out.put ( L"(" );
		neon_type ( e, expected );
		e.out.put ( L")" );
		e.value ( argument, 14 );

		return;

	}

	e.value ( argument, 2 );

}

bool decompiler::neon_value ( emitter& e, int32_t index, int32_t parent ) {

	builder& b = e.b;
	const expr item = b.exprs [ static_cast < size_t > ( index ) ];

	if ( item.kind != op::INTRINSIC )
		return false;

	int32_t id = static_cast < int32_t > ( item.value );

	if ( !arm64_memory_intrinsic ( id ) && ( id < arm64_vector_base || id >= arm64_vector_base + 128 * arm64_vector_slots ) )
		return false;

	a64_signature shape;

	if ( !a64_sign ( b, index, nullptr, shape, 0 ) )
		return false;

	auto arg = [ & ] ( int32_t i ) {

		return b.args [ static_cast < size_t > ( item.first_arg + i ) ];

	};

	if ( shape.memory ) {

		switch ( shape.op ) {

			case a64_op_member: {

				if ( item.arg_count != 2 )
					break;

				e.value ( arg ( 0 ), 16 );
				e.out.put ( L".val[" );
				e.out.put ( base::writer ( ).number ( b.exprs [ static_cast < size_t > ( arg ( 1 ) ) ].value ).text ( ), syntax::NUMBER );
				e.out.put ( L"]" );

				return true;

			}

			case a64_op_pack: {

				int32_t tuple = -1;
				bool whole = item.arg_count == shape.count;

				for ( int32_t i = 0; i < item.arg_count && whole; i++ ) {

					const expr& part = b.exprs [ static_cast < size_t > ( arg ( i ) ) ];
					int32_t op = 0;
					int32_t count = 0;
					int32_t flavor = 0;
					int32_t form = 0;

					whole = part.kind == op::INTRINSIC && part.arg_count == 2 && a64_memory_parts ( static_cast < int32_t > ( part.value ), op, count, flavor, form ) && op == a64_op_member;

					if ( !whole )
						break;

					int32_t from = b.args [ static_cast < size_t > ( part.first_arg ) ];
					const expr& which = b.exprs [ static_cast < size_t > ( b.args [ static_cast < size_t > ( part.first_arg + 1 ) ] ) ];

					whole = b.exprs [ static_cast < size_t > ( from ) ].kind == op::VAR && which.value == i && ( tuple < 0 || b.exprs [ static_cast < size_t > ( from ) ].value == b.exprs [ static_cast < size_t > ( tuple ) ].value ) && a64_value_code ( b, from, nullptr, 0 ) == shape.result;
					tuple = from;

				}

				if ( whole && tuple >= 0 ) {

					e.value ( tuple, parent );

					return true;

				}

				e.out.put ( L"(" );
				neon_type ( e, shape.result );
				e.out.put ( L"){ { " );

				for ( int32_t i = 0; i < item.arg_count; i++ ) {

					if ( i )
						e.out.put ( L", " );

					neon_arg ( e, arg ( i ), shape.params [ i ] );

				}

				e.out.put ( L" } }" );

				return true;

			}

			case a64_op_vload:

				if ( parent > 14 )
					e.out.put ( L"(" );

				e.out.put ( L"*(" );
				neon_type ( e, shape.result );
				e.out.put ( L" *)" );
				e.value ( arg ( 0 ), 14 );

				if ( parent > 14 )
					e.out.put ( L")" );

				return true;

			case a64_op_vstore:

				e.out.put ( L"*(" );
				neon_type ( e, shape.params [ 1 ] );
				e.out.put ( L" *)" );
				e.value ( arg ( 0 ), 14 );
				e.out.put ( L" = ", syntax::OPERATOR );
				neon_arg ( e, arg ( 1 ), shape.params [ 1 ] );

				return true;

			case a64_op_pair:

				e.out.put ( L"__PAIR128__", syntax::FUNCTION );
				e.out.put ( L"(" );
				e.value ( arg ( 0 ), 2 );
				e.out.put ( L", " );
				e.value ( arg ( 1 ), 2 );
				e.out.put ( L")" );

				return true;

			case a64_op_high: {

				const expr& whole = b.exprs [ static_cast < size_t > ( arg ( 0 ) ) ];

				if ( whole.kind == op::VAR ) {

					wchar_t name [ 64 ];

					e.var_name ( static_cast < int32_t > ( whole.value ), name );
					e.out.put ( L"*((" );
					e.out.put ( L"_QWORD", syntax::TYPE );
					e.out.put ( L" *)&" );
					e.out.put ( name, syntax::LOCAL );
					e.out.put ( L" + " );
					e.out.put ( L"1", syntax::NUMBER );
					e.out.put ( L")" );

				} else {

					e.out.put ( L"(" );
					e.out.put ( L"unsigned __int64", syntax::TYPE );
					e.out.put ( L")(" );
					e.value ( arg ( 0 ), 11 );
					e.out.put ( L" >> ", syntax::OPERATOR );
					e.out.put ( L"64", syntax::NUMBER );
					e.out.put ( L")" );

				}

				return true;

			}

			case a64_op_hfa: {

				wchar_t name [ 48 ];

				a64_hfa_name ( 1 << ( shape.shape >> 1 ), shape.count, name, 48 );
				e.out.put ( L"(" );
				e.out.put ( name, syntax::TYPE );
				e.out.put ( L"){ " );

				for ( int32_t i = 0; i < item.arg_count; i++ ) {

					if ( i )
						e.out.put ( L", " );

					e.value ( arg ( i ), 2 );

				}

				e.out.put ( L" }" );

				return true;

			}

			case a64_op_zero: {

				int32_t n = 0;
				wchar_t name [ 32 ];

				for ( const wchar_t* part = ( shape.shape & 1 ) ? L"vdupq_n_" : L"vdup_n_"; *part; part++ )
					name [ n++ ] = *part;

				a64_suffix ( shape.flavor, shape.shape, name, n, 30 );
				name [ n ] = 0;
				e.out.put ( name, syntax::FUNCTION );
				e.out.put ( L"(" );
				e.out.put ( L"0", syntax::NUMBER );
				e.out.put ( L")" );

				return true;

			}

			case a64_op_field:

				if ( item.arg_count != 2 )
					break;

				e.value ( arg ( 0 ), 16 );
				e.out.put ( base::writer ( ).add ( L".f" ).number ( b.exprs [ static_cast < size_t > ( arg ( 1 ) ) ].value ).text ( ) );

				return true;

			case a64_op_recast:

				if ( parent > 14 )
					e.out.put ( L"(" );

				e.out.put ( L"(" );
				neon_type ( e, shape.result );
				e.out.put ( L")" );
				e.value ( arg ( 0 ), 14 );

				if ( parent > 14 )
					e.out.put ( L")" );

				return true;

			default:
				break;

		}

	}

	e.out.put ( shape.name, syntax::FUNCTION );
	e.out.put ( L"(" );

	int32_t printed = 0;

	for ( int32_t k = 0; k < item.arg_count; k++ ) {

		int32_t i = k < 8 ? shape.order [ k ] : k;

		if ( i == shape.skip || i >= item.arg_count )
			continue;

		if ( printed++ )
			e.out.put ( L", " );

		neon_arg ( e, arg ( i ), i < 8 ? shape.params [ i ] : 0 );

	}

	e.out.put ( L")" );

	return true;

}
