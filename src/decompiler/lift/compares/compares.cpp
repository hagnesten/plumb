#include "decompiler/lift/compares/compares.h"

void decompiler::builder::order_compares ( ) {

	int32_t total = exprs.count ( );

	for ( int32_t i = 0; i < total; i++ ) {

		expr& node = exprs [ static_cast < size_t > ( i ) ];
		op flipped = node.kind;

		switch ( node.kind ) {

			case op::LT: flipped = op::GT; break;
			case op::GT: flipped = op::LT; break;
			case op::LE: flipped = op::GE; break;
			case op::GE: flipped = op::LE; break;
			case op::EQ: break;
			case op::NE: break;
			default: continue;

		}

		if ( node.a < 0 || node.b < 0 )
			continue;

		const expr& left = exprs [ static_cast < size_t > ( node.a ) ];
		const expr& right = exprs [ static_cast < size_t > ( node.b ) ];

		if ( left.kind != op::CONST || right.kind == op::CONST || ( left.bits & POINTER ) )
			continue;

		int32_t swap = node.a;

		node.a = node.b;
		node.b = swap;
		node.kind = flipped;

	}

}

int32_t decompiler::builder::replace_same ( int32_t e, int32_t target, int32_t with, int32_t depth ) {

	if ( e < 0 || depth > 32 )
		return e;

	if ( same ( e, target ) )
		return with;

	const expr node = exprs [ static_cast < size_t > ( e ) ];

	if ( node.kind == op::CALL || node.kind == op::INTRINSIC || node.kind == op::VAR || node.kind == op::CONST )
		return e;

	int32_t a = replace_same ( node.a, target, with, depth + 1 );
	int32_t b = replace_same ( node.b, target, with, depth + 1 );
	int32_t c = replace_same ( node.c, target, with, depth + 1 );

	if ( a == node.a && b == node.b && c == node.c )
		return e;

	int32_t made = make ( node.kind, node.size, a, b, node.value, node.bits );

	exprs [ static_cast < size_t > ( made ) ].c = c;
	exprs [ static_cast < size_t > ( made ) ].first_arg = node.first_arg;
	exprs [ static_cast < size_t > ( made ) ].arg_count = node.arg_count;
	deepen ( made );

	return made;

}

void decompiler::builder::reuse_tested ( ) {

	base::list < int32_t > writes;

	writes.fill ( vars.size ( ), 0 );

	for ( const statement& line : statements ) {

		if ( line.kind == stmt::ASSIGN && line.left >= 0 && exprs [ static_cast < size_t > ( line.left ) ].kind == op::VAR && exprs [ static_cast < size_t > ( line.left ) ].value >= 0 && exprs [ static_cast < size_t > ( line.left ) ].value < writes.count ( ) )
			writes [ static_cast < size_t > ( exprs [ static_cast < size_t > ( line.left ) ].value ) ]++;

	}

	for ( int32_t k = 0; k < code.count ( ); k++ ) {

		block_code& block = code [ static_cast < size_t > ( k ) ];

		if ( block.condition < 0 || !block.reachable )
			continue;

		bool into_loop = false;

		auto quiet = [ & ] ( int32_t at ) {

			const block_code& item = code [ static_cast < size_t > ( at ) ];

			for ( int32_t s = item.first; s < item.first + item.count && s < statements.count ( ); s++ ) {

				const statement& other = statements [ static_cast < size_t > ( s ) ];

				if ( other.kind != stmt::NOP && !( other.kind == stmt::ASSIGN && other.right >= 0 && exprs [ static_cast < size_t > ( other.right ) ].kind == op::CONST ) )
					return false;

			}

			return graph.blocks [ static_cast < size_t > ( at ) ].out_count == 1;

		};

		auto header = [ & ] ( int32_t at ) {

			base::list < uint8_t > seen;
			base::list < int32_t > work;

			seen.fill ( static_cast < size_t > ( graph.blocks.count ( ) ), 0 );
			work.push ( at );

			for ( int32_t q = 0; q < work.count ( ) && q < 4096; q++ ) {

				const analysis::block& item = graph.blocks [ static_cast < size_t > ( work [ static_cast < size_t > ( q ) ] ) ];

				for ( int32_t e = 0; e < item.out_count; e++ ) {

					int32_t next = graph.edges [ static_cast < size_t > ( item.first_out + e ) ].to;

					if ( next == at )
						return true;

					if ( next < 0 || next >= graph.blocks.count ( ) || seen [ static_cast < size_t > ( next ) ] )
						continue;

					seen [ static_cast < size_t > ( next ) ] = 1;
					work.push ( next );

				}

			}

			return false;

		};

		for ( const analysis::edge& link : graph.edges ) {

			if ( link.from != k || link.to < 0 || link.to >= graph.blocks.count ( ) || link.to >= code.count ( ) )
				continue;

			int32_t at = link.to;

			for ( int32_t hop = 0; hop < 4 && !into_loop; hop++ ) {

				if ( header ( at ) ) {

					into_loop = true;

					break;

				}

				if ( !quiet ( at ) )
					break;

				int32_t next = graph.edges [ static_cast < size_t > ( graph.blocks [ static_cast < size_t > ( at ) ].first_out ) ].to;

				if ( next < 0 || next >= code.count ( ) || next == at )
					break;

				at = next;

			}

		}

		if ( !into_loop )
			continue;

		int32_t last = -1;

		for ( int32_t s = block.first + block.count - 1; s >= block.first && s < statements.count ( ); s-- ) {

			if ( statements [ static_cast < size_t > ( s ) ].kind != stmt::NOP ) {

				last = s;

				break;

			}

		}

		if ( last < 0 )
			continue;

		const statement& line = statements [ static_cast < size_t > ( last ) ];

		if ( line.kind != stmt::ASSIGN || line.left < 0 || line.right < 0 || exprs [ static_cast < size_t > ( line.left ) ].kind != op::VAR )
			continue;

		const expr& value = exprs [ static_cast < size_t > ( line.right ) ];

		if ( value.kind != op::LOAD || ( value.bits & FLOATING ) || value.size != exprs [ static_cast < size_t > ( line.left ) ].size || writes [ static_cast < size_t > ( exprs [ static_cast < size_t > ( line.left ) ].value ) ] < 2 )
			continue;

		int32_t held = make ( op::VAR, value.size, -1, -1, exprs [ static_cast < size_t > ( line.left ) ].value, vars [ static_cast < size_t > ( exprs [ static_cast < size_t > ( line.left ) ].value ) ].bits );
		int32_t tested = replace_same ( block.condition, line.right, held, 0 );

		if ( tested != block.condition ) {

			block.untested = block.condition;
			block.condition = tested;
			vars [ static_cast < size_t > ( exprs [ static_cast < size_t > ( line.left ) ].value ) ].uses++;

		}

	}

}
