#include "decompiler/lift/webs/webs.h"
#include "decompiler/lift/yields/yields.h"
#include "decompiler/lift/expressions/expressions.h"
#include "decompiler/apis/apis.h"
#include "base/strings/strings.h"

decompiler::web_state::web_state ( builder& owner ) : b ( owner ) {

}

int32_t decompiler::web_state::find ( int32_t x ) {

	while ( parent [ static_cast < size_t > ( x ) ] != x ) {

		parent [ static_cast < size_t > ( x ) ] = parent [ static_cast < size_t > ( parent [ static_cast < size_t > ( x ) ] ) ];
		x = parent [ static_cast < size_t > ( x ) ];

	}

	return x;

}

void decompiler::web_state::join ( int32_t a, int32_t c ) {

	a = find ( a );
	c = find ( c );

	if ( a != c )
		parent [ static_cast < size_t > ( c > a ? c : a ) ] = c > a ? a : c;

}

void decompiler::web_state::uses_in ( int32_t e, const uint64_t* reaching, base::list < int32_t >& seen ) {

	if ( e < 0 || e >= b.exprs.count ( ) )
		return;

	for ( int32_t item : seen ) {

		if ( item == e )
			return;

	}

	seen.push ( e );

	const expr& node = b.exprs [ static_cast < size_t > ( e ) ];

	if ( ( node.kind == op::VAR || ( register_addresses && node.kind == op::ADDRESS && node.a < 0 && b.vars [ static_cast < size_t > ( var ) ].kind == var_kind::REGISTER ) ) && node.value == var ) {

		int32_t first = -1;
		int32_t reach = spoil >= 0 && node.first_arg != 1 ? spoil_end : defs.count ( ) + 1;

		for ( int32_t d = 0; d < reach; d++ ) {

			if ( !( reaching [ d / 64 ] & ( 1ull << ( d % 64 ) ) ) )
				continue;

			if ( first < 0 )
				first = d;
			else
				join ( first, d );

		}

		if ( first < 0 )
			first = 0;

		for ( int32_t i = 0; i < use_expr.count ( ); i++ ) {

			if ( use_expr [ static_cast < size_t > ( i ) ] == e ) {

				join ( use_def [ static_cast < size_t > ( i ) ], first );

				return;

			}

		}

		use_expr.push ( e );
		use_def.push ( first );

		return;

	}

	uses_in ( node.a, reaching, seen );
	uses_in ( node.b, reaching, seen );
	uses_in ( node.c, reaching, seen );

	if ( node.kind == op::CALL || node.kind == op::INTRINSIC ) {

		for ( int32_t i = 0; i < node.arg_count; i++ )
			uses_in ( b.args [ static_cast < size_t > ( node.first_arg + i ) ], reaching, seen );

	}

}

bool decompiler::web_state::defines ( const statement& line ) const {

	return line.kind == stmt::ASSIGN && line.left >= 0 && b.exprs [ static_cast < size_t > ( line.left ) ].kind == op::VAR && b.exprs [ static_cast < size_t > ( line.left ) ].value == var;

}

void decompiler::web_state::run ( ) {

	defs.clear ( );
	def_of_statement.clear ( );
	def_of_statement.fill ( b.statements.size ( ), -1 );

	for ( int32_t s = 0; s < b.statements.count ( ); s++ ) {

		if ( defines ( b.statements [ static_cast < size_t > ( s ) ] ) ) {

			def_of_statement [ static_cast < size_t > ( s ) ] = defs.count ( ) + 1;
			defs.push ( s );

		}

	}

	bool parameter = b.vars [ static_cast < size_t > ( var ) ].kind == var_kind::PARAMETER;
	int32_t family = b.vars [ static_cast < size_t > ( var ) ].family;
	bool volatile_family = call_spoils && ( family == 1 || family == 2 || ( family >= 8 && family <= 11 ) ) && ( b.vars [ static_cast < size_t > ( var ) ].kind == var_kind::REGISTER || parameter );
	int32_t blocks = b.code.count ( );
	base::list < int32_t > spoil_of_statement;
	base::list < int32_t > spoil_of_block;
	base::list < uint64_t > spoil_address;

	spoil = -1;
	spoil_end = -1;
	spoil_of_statement.fill ( b.statements.size ( ), 0 );
	spoil_of_block.fill ( static_cast < size_t > ( blocks ), 0 );

	if ( volatile_family && defs.count ( ) <= 4000 ) {

		int32_t next = defs.count ( ) + 1;

		for ( int32_t k = 0; k < blocks && next < 8000; k++ ) {

			const block_code& block = b.code [ static_cast < size_t > ( k ) ];

			for ( int32_t s = block.first; s < block.first + block.count && s < b.statements.count ( ); s++ ) {

				const statement& line = b.statements [ static_cast < size_t > ( s ) ];

				if ( line.kind == stmt::NOP || line.kind == stmt::ASM || defines ( line ) )
					continue;

				if ( has_call ( b, line.right, 0 ) || ( line.left >= 0 && has_call ( b, line.left, 0 ) ) ) {

					spoil_of_statement [ static_cast < size_t > ( s ) ] = next++;
					spoil_address.push ( line.origin ? line.origin : line.address );

				}

			}

			if ( has_call ( b, block.condition, 0 ) ) {

				spoil_of_block [ static_cast < size_t > ( k ) ] = next++;
				spoil_address.push ( b.graph.blocks [ static_cast < size_t > ( k ) ].end - 1 );

			}

		}

		if ( next > defs.count ( ) + 1 ) {

			spoil = defs.count ( ) + 1;
			spoil_end = next;

		}

	}

	bool any_spoil = spoil >= 0;

	if ( defs.count ( ) < ( any_spoil ? ( parameter ? 0 : 1 ) : ( parameter ? 1 : 2 ) ) || defs.count ( ) > 4000 )
		return;

	int32_t total = any_spoil ? spoil_end : defs.count ( ) + 1;

	words = ( total + 63 ) / 64;
	parent.clear ( );

	for ( int32_t i = 0; i < total; i++ )
		parent.push ( i );

	base::list < uint64_t > in;
	base::list < uint64_t > out;
	base::list < int32_t > last_def;

	in.fill ( static_cast < size_t > ( blocks * words ), 0 );
	out.fill ( static_cast < size_t > ( blocks * words ), 0 );
	last_def.fill ( static_cast < size_t > ( blocks ), -1 );

	for ( int32_t k = 0; k < blocks; k++ ) {

		const block_code& block = b.code [ static_cast < size_t > ( k ) ];

		for ( int32_t s = block.first; s < block.first + block.count && s < b.statements.count ( ); s++ ) {

			if ( b.statements [ static_cast < size_t > ( s ) ].kind != stmt::NOP && def_of_statement [ static_cast < size_t > ( s ) ] > 0 )
				last_def [ static_cast < size_t > ( k ) ] = def_of_statement [ static_cast < size_t > ( s ) ];
			else if ( spoil_of_statement [ static_cast < size_t > ( s ) ] > 0 )
				last_def [ static_cast < size_t > ( k ) ] = spoil_of_statement [ static_cast < size_t > ( s ) ];

		}

		if ( spoil_of_block [ static_cast < size_t > ( k ) ] > 0 )
			last_def [ static_cast < size_t > ( k ) ] = spoil_of_block [ static_cast < size_t > ( k ) ];

	}

	if ( blocks > 0 )
		in [ 0 ] |= 1ull;

	for ( int32_t round = 0; round < blocks + 4; round++ ) {

		bool changed = false;

		for ( int32_t k = 0; k < blocks; k++ ) {

			uint64_t* block_in = in.data ( ) + k * words;
			uint64_t* block_out = out.data ( ) + k * words;

			for ( const analysis::edge& link : b.graph.edges ) {

				if ( link.to != k || link.from < 0 || link.from >= blocks )
					continue;

				const uint64_t* from_out = out.data ( ) + link.from * words;

				for ( int32_t w = 0; w < words; w++ ) {

					uint64_t merged = block_in [ w ] | from_out [ w ];

					if ( merged != block_in [ w ] ) {

						block_in [ w ] = merged;
						changed = true;

					}

				}

			}

			int32_t gen = last_def [ static_cast < size_t > ( k ) ];

			for ( int32_t w = 0; w < words; w++ ) {

				uint64_t next = gen >= 0 ? ( w == gen / 64 ? 1ull << ( gen % 64 ) : 0 ) : block_in [ w ];

				if ( next != block_out [ w ] ) {

					block_out [ w ] = next;
					changed = true;

				}

			}

		}

		if ( !changed )
			break;

	}

	use_expr.clear ( );
	use_def.clear ( );

	base::list < uint64_t > reaching;
	base::list < int32_t > seen;

	reaching.fill ( static_cast < size_t > ( words ), 0 );

	int32_t returned_anchor = -1;

	for ( int32_t k = 0; k < blocks; k++ ) {

		const block_code& block = b.code [ static_cast < size_t > ( k ) ];

		for ( int32_t w = 0; w < words; w++ )
			reaching [ static_cast < size_t > ( w ) ] = in [ static_cast < size_t > ( k * words + w ) ];

		for ( int32_t s = block.first; s < block.first + block.count && s < b.statements.count ( ); s++ ) {

			const statement& line = b.statements [ static_cast < size_t > ( s ) ];

			if ( line.kind == stmt::NOP || line.kind == stmt::ASM )
				continue;

			seen.clear ( );
			uses_in ( line.right, reaching.data ( ), seen );

			if ( !defines ( line ) ) {

				uses_in ( line.left, reaching.data ( ), seen );

				int32_t spoiled = spoil_of_statement [ static_cast < size_t > ( s ) ];

				if ( spoiled > 0 ) {

					for ( int32_t w = 0; w < words; w++ )
						reaching [ static_cast < size_t > ( w ) ] = 0;

					reaching [ static_cast < size_t > ( spoiled / 64 ) ] = 1ull << ( spoiled % 64 );

				}

			} else {

				int32_t made = def_of_statement [ static_cast < size_t > ( s ) ];

				for ( int32_t w = 0; w < words; w++ )
					reaching [ static_cast < size_t > ( w ) ] = 0;

				reaching [ static_cast < size_t > ( made / 64 ) ] = 1ull << ( made % 64 );

			}

		}

		seen.clear ( );
		uses_in ( block.condition, reaching.data ( ), seen );
		uses_in ( block.selector, reaching.data ( ), seen );

		int32_t before_return = use_expr.count ( );

		uses_in ( block.returned, reaching.data ( ), seen );

		if ( joined_results && block.end == term::RETURN && block.reachable && block.returned >= 0 && b.exprs [ static_cast < size_t > ( block.returned ) ].kind == op::VAR && b.vars [ static_cast < size_t > ( var ) ].family == 0 ) {

			for ( int32_t i = before_return; i < use_expr.count ( ); i++ ) {

				if ( returned_anchor < 0 )
					returned_anchor = use_def [ static_cast < size_t > ( i ) ];
				else
					join ( returned_anchor, use_def [ static_cast < size_t > ( i ) ] );

			}

		}

	}

	base::list < int32_t > class_var;
	bool entry_used = parameter;

	class_var.fill ( static_cast < size_t > ( total ), -1 );

	for ( int32_t d : use_def )
		entry_used = entry_used || find ( d ) == find ( 0 );

	bool kept = false;

	if ( entry_used ) {

		class_var [ static_cast < size_t > ( find ( 0 ) ) ] = var;
		kept = true;

	}

	base::list < uint8_t > used_root;
	base::list < uint8_t > real_root;
	base::list < uint64_t > root_born;

	used_root.fill ( static_cast < size_t > ( total ), 0 );
	real_root.fill ( static_cast < size_t > ( total ), 0 );
	root_born.fill ( static_cast < size_t > ( total ), 0 );

	for ( int32_t d : use_def )
		used_root [ static_cast < size_t > ( find ( d ) ) ] = 1;

	for ( int32_t d = 0; d < defs.count ( ) + 1; d++ )
		real_root [ static_cast < size_t > ( find ( d ) ) ] = 1;

	for ( int32_t d = spoil >= 0 ? spoil : total; d < total; d++ ) {

		size_t root = static_cast < size_t > ( find ( d ) );
		uint64_t at = spoil_address [ static_cast < size_t > ( d - spoil ) ];

		if ( at && ( !root_born [ root ] || at < root_born [ root ] ) )
			root_born [ root ] = at;

	}

	for ( int32_t d = 1; d < total; d++ ) {

		int32_t root = find ( d );

		if ( class_var [ static_cast < size_t > ( root ) ] >= 0 )
			continue;

		if ( !real_root [ static_cast < size_t > ( root ) ] && !used_root [ static_cast < size_t > ( root ) ] )
			continue;

		if ( !kept ) {

			class_var [ static_cast < size_t > ( root ) ] = var;
			kept = true;

			continue;

		}

		variable copy = b.vars [ static_cast < size_t > ( var ) ];

		copy.uses = 0;

		if ( copy.kind == var_kind::PARAMETER ) {

			copy.kind = var_kind::REGISTER;
			copy.position = -1;

		}

		if ( !real_root [ static_cast < size_t > ( root ) ] && root_born [ static_cast < size_t > ( root ) ] && spoil_numbers )
			copy.born = root_born [ static_cast < size_t > ( root ) ];

		class_var [ static_cast < size_t > ( root ) ] = b.vars.count ( );
		b.vars.push ( copy );

	}

	for ( int32_t d = 1; d < defs.count ( ) + 1; d++ ) {

		int32_t target = class_var [ static_cast < size_t > ( find ( d ) ) ];
		const statement& line = b.statements [ static_cast < size_t > ( defs [ static_cast < size_t > ( d - 1 ) ] ) ];

		b.exprs [ static_cast < size_t > ( line.left ) ].value = target;

	}

	for ( int32_t i = 0; i < use_expr.count ( ); i++ ) {

		int32_t target = class_var [ static_cast < size_t > ( find ( use_def [ static_cast < size_t > ( i ) ] ) ) ];

		if ( target < 0 )
			target = var;

		b.exprs [ static_cast < size_t > ( use_expr [ static_cast < size_t > ( i ) ] ) ].value = target;

		if ( target != var ) {

			b.vars [ static_cast < size_t > ( target ) ].uses++;

			if ( b.vars [ static_cast < size_t > ( var ) ].uses > 0 )
				b.vars [ static_cast < size_t > ( var ) ].uses--;

		}

	}

}

int32_t decompiler::own_tree ( builder& b, int32_t e, base::list < uint8_t >& visited, int32_t limit, int32_t depth ) {

	if ( e < 0 || e >= visited.count ( ) || depth > 64 )
		return e;

	if ( visited [ static_cast < size_t > ( e ) ] ) {

		if ( b.exprs.count ( ) >= limit )
			return e;

		expr copy = b.exprs [ static_cast < size_t > ( e ) ];

		b.exprs.push ( copy );
		e = b.exprs.count ( ) - 1;
		visited.push ( 1 );

	} else
		visited [ static_cast < size_t > ( e ) ] = 1;

	expr node = b.exprs [ static_cast < size_t > ( e ) ];
	int32_t a = own_tree ( b, node.a, visited, limit, depth + 1 );
	int32_t c = own_tree ( b, node.b, visited, limit, depth + 1 );
	int32_t third = own_tree ( b, node.c, visited, limit, depth + 1 );

	if ( node.arg_count ) {

		base::list < int32_t > list;

		for ( int32_t i = 0; i < node.arg_count; i++ )
			list.push ( own_tree ( b, b.args [ static_cast < size_t > ( node.first_arg + i ) ], visited, limit, depth + 1 ) );

		node.first_arg = b.args.count ( );

		for ( int32_t item : list )
			b.args.push ( item );

	}

	node.a = a;
	node.b = c;
	node.c = third;
	b.exprs [ static_cast < size_t > ( e ) ] = node;

	return e;

}

void decompiler::builder::split_webs ( ) {

	for ( const statement& line : statements ) {

		if ( line.kind == stmt::ASM )
			return;

	}

	base::list < uint8_t > visited;
	int32_t limit = exprs.count ( ) * 4 + 1024;

	visited.fill ( exprs.size ( ), 0 );

	for ( statement& line : statements ) {

		if ( line.kind == stmt::NOP )
			continue;

		line.left = own_tree ( *this, line.left, visited, limit, 0 );
		line.right = own_tree ( *this, line.right, visited, limit, 0 );

	}

	for ( block_code& block : code ) {

		block.condition = own_tree ( *this, block.condition, visited, limit, 0 );
		block.selector = own_tree ( *this, block.selector, visited, limit, 0 );
		block.returned = own_tree ( *this, block.returned, visited, limit, 0 );

	}

	int32_t original = vars.count ( );
	web_state state ( *this );

	for ( int32_t v = 0; v < original; v++ ) {

		const variable& item = vars [ static_cast < size_t > ( v ) ];

		if ( ( item.kind != var_kind::REGISTER && item.kind != var_kind::PARAMETER ) || item.family < 0 || item.cookie || item.saved )
			continue;

		state.var = v;
		state.run ( );

	}

	coalesce_copies ( );
	coalesce_selects ( );
	substitute_known ( );
	narrow_webs ( );
	narrow_floats ( );

}

bool decompiler::float_copies = true;

void decompiler::builder::narrow_floats ( ) {

	int32_t total = vars.count ( );
	base::list < uint8_t > blocked;
	base::list < uint8_t > seen;

	blocked.fill ( static_cast < size_t > ( total ), 0 );
	seen.fill ( static_cast < size_t > ( total ), 0 );

	for ( int32_t v = 0; v < total; v++ ) {

		const variable& item = vars [ static_cast < size_t > ( v ) ];

		if ( item.family < 16 || item.family >= 32 || !( item.bits & FLOATING ) || item.size < 8 || ( item.kind != var_kind::REGISTER && item.kind != var_kind::PARAMETER ) )
			blocked [ static_cast < size_t > ( v ) ] = 1;

	}

	auto var_of = [ & ] ( int32_t e ) -> int32_t {

		if ( e < 0 || exprs [ static_cast < size_t > ( e ) ].kind != op::VAR )
			return -1;

		int64_t v = exprs [ static_cast < size_t > ( e ) ].value;

		return v >= 0 && v < total ? static_cast < int32_t > ( v ) : -1;

	};

	auto walk = [ & ] ( auto& self, int32_t e, int32_t depth ) -> void {

		if ( e < 0 || depth > 96 )
			return;

		const expr& node = exprs [ static_cast < size_t > ( e ) ];

		if ( node.kind == op::VAR ) {

			int32_t v = var_of ( e );

			if ( v >= 0 ) {

				seen [ static_cast < size_t > ( v ) ] = 1;

				if ( node.size != 4 )
					blocked [ static_cast < size_t > ( v ) ] = 1;

			}

			return;

		}

		if ( node.kind == op::CAST && node.size == 4 && ( node.bits & FLOATING ) && var_of ( node.a ) >= 0 ) {

			seen [ static_cast < size_t > ( var_of ( node.a ) ) ] = 1;

			return;

		}

		if ( float_copies && node.kind == op::INTRINSIC && node.size == 4 && ( node.bits & FLOATING ) ) {

			for ( int32_t i = 0; i < node.arg_count; i++ ) {

				int32_t passed = args [ static_cast < size_t > ( node.first_arg + i ) ];
				int32_t v = var_of ( passed );

				if ( v >= 0 )
					seen [ static_cast < size_t > ( v ) ] = 1;
				else
					self ( self, passed, depth + 1 );

			}

			return;

		}

		self ( self, node.a, depth + 1 );
		self ( self, node.b, depth + 1 );
		self ( self, node.c, depth + 1 );

		for ( int32_t i = 0; i < node.arg_count; i++ )
			self ( self, args [ static_cast < size_t > ( node.first_arg + i ) ], depth + 1 );

	};

	base::list < int32_t > copy_to;
	base::list < int32_t > copy_from;

	for ( const statement& line : statements ) {

		if ( line.kind == stmt::NOP || line.kind == stmt::ASM )
			continue;

		int32_t target = line.kind == stmt::ASSIGN ? var_of ( line.left ) : -1;

		if ( target >= 0 ) {

			const expr& source = exprs [ static_cast < size_t > ( line.right ) ];
			int32_t from = float_copies ? var_of ( line.right ) : -1;

			if ( from >= 0 && from != target && vars [ static_cast < size_t > ( from ) ].family >= 16 && vars [ static_cast < size_t > ( from ) ].family < 32 && ( vars [ static_cast < size_t > ( from ) ].bits & FLOATING ) && !blocked [ static_cast < size_t > ( target ) ] ) {

				copy_to.push ( target );
				copy_from.push ( from );
				seen [ static_cast < size_t > ( from ) ] = 1;

				continue;

			}

			bool constant = float_copies && ( ( source.kind == op::CONST && source.value == 0 ) || ( source.kind == op::REAL && source.size == 4 ) );

			if ( ( source.size != 4 || !( source.bits & FLOATING ) ) && !constant )
				blocked [ static_cast < size_t > ( target ) ] = 1;

		} else
			walk ( walk, line.left, 0 );

		walk ( walk, line.right, 0 );

	}

	for ( const block_code& block : code ) {

		if ( !block.reachable )
			continue;

		walk ( walk, block.condition, 0 );
		walk ( walk, block.selector, 0 );
		walk ( walk, block.returned, 0 );

	}

	for ( bool moved = true; moved; ) {

		moved = false;

		for ( int32_t k = 0; k < copy_to.count ( ); k++ ) {

			size_t to = static_cast < size_t > ( copy_to [ static_cast < size_t > ( k ) ] );
			size_t from = static_cast < size_t > ( copy_from [ static_cast < size_t > ( k ) ] );

			if ( blocked [ to ] != blocked [ from ] ) {

				blocked [ to ] = blocked [ from ] = 1;
				moved = true;

			}

		}

	}

	base::list < uint8_t > chosen;

	chosen.fill ( static_cast < size_t > ( total ), 0 );

	for ( int32_t v = 0; v < total; v++ ) {

		if ( blocked [ static_cast < size_t > ( v ) ] || !seen [ static_cast < size_t > ( v ) ] )
			continue;

		chosen [ static_cast < size_t > ( v ) ] = 1;
		vars [ static_cast < size_t > ( v ) ].size = 4;

	}

	for ( expr& node : exprs ) {

		if ( node.kind == op::VAR && node.value >= 0 && node.value < total && chosen [ static_cast < size_t > ( node.value ) ] )
			node.size = 4;

	}

	for ( expr& node : exprs ) {

		if ( node.kind != op::CAST || node.size != 4 || !( node.bits & FLOATING ) || node.a < 0 )
			continue;

		const expr inner = exprs [ static_cast < size_t > ( node.a ) ];

		if ( inner.kind == op::VAR && inner.value >= 0 && inner.value < total && chosen [ static_cast < size_t > ( inner.value ) ] )
			node = inner;

	}

}

void decompiler::builder::narrow_byte_params ( uint8_t width ) {

	int32_t total = vars.count ( );
	base::list < uint8_t > state;
	base::list < int32_t > group;
	base::list < uint8_t > copy_line;

	state.fill ( static_cast < size_t > ( total ), 0 );
	group.fill ( static_cast < size_t > ( total ), -1 );
	copy_line.fill ( statements.size ( ), 0 );

	for ( int32_t v = 0; v < total; v++ )
		group [ static_cast < size_t > ( v ) ] = v;

	auto root = [ & ] ( int32_t v ) {

		while ( group [ static_cast < size_t > ( v ) ] != v )
			v = group [ static_cast < size_t > ( v ) ];

		return v;

	};

	auto plain_var = [ & ] ( int32_t e ) -> int32_t {

		while ( e >= 0 && exprs [ static_cast < size_t > ( e ) ].kind == op::CAST && !( exprs [ static_cast < size_t > ( e ) ].bits & ( SIGNED | FLOATING ) ) && exprs [ static_cast < size_t > ( e ) ].size >= 4 )
			e = exprs [ static_cast < size_t > ( e ) ].a;

		if ( e < 0 || exprs [ static_cast < size_t > ( e ) ].kind != op::VAR )
			return -1;

		int64_t v = exprs [ static_cast < size_t > ( e ) ].value;

		if ( v < 0 || v >= total )
			return -1;

		const variable& item = vars [ static_cast < size_t > ( v ) ];

		if ( ( item.kind != var_kind::PARAMETER && item.kind != var_kind::REGISTER ) || ( item.bits & FLOATING ) || item.flags || item.cookie || item.saved || item.family < 0 || item.family >= 16 )
			return -1;

		return static_cast < int32_t > ( v );

	};

	if ( narrow_copy_groups ) {

		for ( int32_t s = 0; s < statements.count ( ); s++ ) {

			const statement& line = statements [ static_cast < size_t > ( s ) ];

			if ( line.kind != stmt::ASSIGN || line.left < 0 || line.right < 0 )
				continue;

			int32_t x = plain_var ( line.left );
			int32_t y = plain_var ( line.right );

			if ( x < 0 || y < 0 || x == y || ( vars [ static_cast < size_t > ( x ) ].kind != var_kind::PARAMETER && vars [ static_cast < size_t > ( y ) ].kind != var_kind::PARAMETER ) )
				continue;

			int32_t rx = root ( x );
			int32_t ry = root ( y );

			if ( rx != ry )
				group [ static_cast < size_t > ( rx ) ] = ry;

			copy_line [ static_cast < size_t > ( s ) ] = 1;

		}

	}

	base::list < int32_t > members;

	members.fill ( static_cast < size_t > ( total ), 0 );

	for ( int32_t v = 0; v < total; v++ )
		members [ static_cast < size_t > ( root ( v ) ) ]++;

	for ( int32_t v = 0; v < total; v++ ) {

		const variable& item = vars [ static_cast < size_t > ( v ) ];
		bool grouped = narrow_copy_groups && members [ static_cast < size_t > ( root ( v ) ) ] > 1;

		if ( item.kind == var_kind::PARAMETER && item.family >= 0 && item.family < 16 && !( item.bits & FLOATING ) && item.size > width && ( !item.assigned || grouped ) )
			state [ static_cast < size_t > ( v ) ] = 1;
		else if ( grouped && item.kind == var_kind::REGISTER && item.size > width )
			state [ static_cast < size_t > ( v ) ] = 1;

	}

	auto walk = [ & ] ( auto& self, int32_t e, bool byte_view, bool widened, int32_t depth ) -> void {

		if ( e < 0 || depth > 96 )
			return;

		const expr& node = exprs [ static_cast < size_t > ( e ) ];

		if ( node.kind == op::VAR ) {

			if ( node.value < 0 || node.value >= total || !state [ static_cast < size_t > ( node.value ) ] )
				return;

			uint8_t& slot = state [ static_cast < size_t > ( node.value ) ];

			if ( node.size > width && !byte_view )
				slot = 0;
			else if ( slot && widened )
				slot = 2;

			return;

		}

		if ( node.kind == op::ADDRESS && node.a < 0 && node.value >= 0 && node.value < total )
			state [ static_cast < size_t > ( node.value ) ] = 0;

		if ( node.kind == op::CAST && node.size <= width && !( node.bits & FLOATING ) ) {

			self ( self, node.a, true, widened, depth + 1 );

			return;

		}

		bool widening = node.kind == op::CAST && node.size > width && !( node.bits & ( SIGNED | FLOATING ) ) && node.a >= 0 && exprs [ static_cast < size_t > ( node.a ) ].size <= width;
		bool low_only = byte_view && !( node.bits & FLOATING ) && ( node.kind == op::ADD || node.kind == op::SUB || node.kind == op::MUL || node.kind == op::AND || node.kind == op::OR || node.kind == op::XOR || node.kind == op::NOT || node.kind == op::NEG );

		if ( low_only ) {

			self ( self, node.a, true, false, depth + 1 );
			self ( self, node.b, true, false, depth + 1 );

			return;

		}

		self ( self, node.a, false, widening, depth + 1 );
		self ( self, node.b, false, false, depth + 1 );
		self ( self, node.c, false, false, depth + 1 );

		for ( int32_t i = 0; i < node.arg_count; i++ )
			self ( self, args [ static_cast < size_t > ( node.first_arg + i ) ], false, false, depth + 1 );

	};

	for ( const block_code& block : code ) {

		if ( !block.reachable )
			continue;

		for ( int32_t s = block.first; s < block.first + block.count && s < statements.count ( ); s++ ) {

			const statement& line = statements [ static_cast < size_t > ( s ) ];

			if ( line.kind == stmt::NOP )
				continue;

			if ( line.kind == stmt::ASM ) {

				for ( uint8_t& slot : state )
					slot = 0;

				return;

			}

			if ( copy_line [ static_cast < size_t > ( s ) ] )
				continue;

			bool direct = line.kind == stmt::ASSIGN && line.left >= 0 && exprs [ static_cast < size_t > ( line.left ) ].kind == op::VAR;

			if ( direct ) {

				int64_t target = exprs [ static_cast < size_t > ( line.left ) ].value;

				if ( target >= 0 && target < total )
					state [ static_cast < size_t > ( target ) ] = 0;

			} else
				walk ( walk, line.left, false, false, 0 );

			walk ( walk, line.right, false, false, 0 );

		}

		walk ( walk, block.condition, false, false, 0 );
		walk ( walk, block.selector, false, false, 0 );

		if ( returns_value || block.end == term::TAIL )
			walk ( walk, block.returned, false, false, 0 );

	}

	if ( narrow_copy_groups ) {

		base::list < uint8_t > verdict;
		base::list < uint8_t > has_param;

		verdict.fill ( static_cast < size_t > ( total ), 1 );
		has_param.fill ( static_cast < size_t > ( total ), 0 );

		for ( int32_t v = 0; v < total; v++ ) {

			int32_t r = root ( v );

			if ( members [ static_cast < size_t > ( r ) ] < 2 )
				continue;

			uint8_t slot = state [ static_cast < size_t > ( v ) ];

			if ( !slot )
				verdict [ static_cast < size_t > ( r ) ] = 0;
			else if ( slot == 2 && verdict [ static_cast < size_t > ( r ) ] )
				verdict [ static_cast < size_t > ( r ) ] = 2;

			if ( vars [ static_cast < size_t > ( v ) ].kind == var_kind::PARAMETER )
				has_param [ static_cast < size_t > ( r ) ] = 1;

		}

		for ( int32_t v = 0; v < total; v++ ) {

			int32_t r = root ( v );

			if ( members [ static_cast < size_t > ( r ) ] > 1 )
				state [ static_cast < size_t > ( v ) ] = has_param [ static_cast < size_t > ( r ) ] ? verdict [ static_cast < size_t > ( r ) ] : 0;

		}

	}

	bool any = false;

	for ( int32_t v = 0; v < total; v++ ) {

		uint8_t slot = state [ static_cast < size_t > ( v ) ];

		if ( !slot )
			continue;

		variable& item = vars [ static_cast < size_t > ( v ) ];

		item.size = width;
		item.bits = static_cast < uint8_t > ( ( item.bits & ~( SIGNED | UNSIGNED ) ) | ( slot == 2 ? UNSIGNED : 0 ) );
		any = true;

	}

	if ( !any )
		return;

	for ( expr& node : exprs ) {

		if ( node.kind == op::VAR && node.value >= 0 && node.value < total && state [ static_cast < size_t > ( node.value ) ] && node.size > width )
			node.size = width;

	}

	base::list < uint8_t > extended;

	sign_extended ( extended );

	for ( int32_t at = 0; at < exprs.count ( ); at++ ) {

		expr& node = exprs [ static_cast < size_t > ( at ) ];

		if ( node.kind != op::CAST || node.size != width || node.a < 0 )
			continue;

		const expr inner = exprs [ static_cast < size_t > ( node.a ) ];

		if ( inner.kind == op::VAR && inner.value >= 0 && inner.value < total && state [ static_cast < size_t > ( inner.value ) ] ) {

			bool truncated = node.size == 4 && !( node.bits & ( SIGNED | UNSIGNED ) ) && inner.first_arg == 0 && !extended [ static_cast < size_t > ( at ) ];

			node = inner;

			if ( truncated && truncated_reads )
				node.first_arg = 3;

		}

	}

}

bool decompiler::builder::indexed_once ( int32_t v ) const {

	int32_t found = 0;
	int32_t scaled = 0;

	auto walk = [ & ] ( auto& self, int32_t e, bool under_scale, int32_t depth ) -> void {

		if ( e < 0 || depth > 64 )
			return;

		const expr& node = exprs [ static_cast < size_t > ( e ) ];

		if ( node.kind == op::VAR && node.value == v ) {

			found++;

			if ( under_scale )
				scaled++;

			return;

		}

		bool scale = node.kind == op::MUL && node.b >= 0 && exprs [ static_cast < size_t > ( node.b ) ].kind == op::CONST && exprs [ static_cast < size_t > ( node.b ) ].value > 1;

		self ( self, node.a, scale, depth + 1 );
		self ( self, node.b, false, depth + 1 );
		self ( self, node.c, false, depth + 1 );

		for ( int32_t i = 0; i < node.arg_count; i++ )
			self ( self, args [ static_cast < size_t > ( node.first_arg + i ) ], false, depth + 1 );

	};

	for ( const statement& line : statements ) {

		if ( line.kind == stmt::NOP || line.kind == stmt::ASM )
			continue;

		if ( !( line.kind == stmt::ASSIGN && line.left >= 0 && exprs [ static_cast < size_t > ( line.left ) ].kind == op::VAR ) )
			walk ( walk, line.left, false, 0 );

		walk ( walk, line.right, false, 0 );

	}

	for ( const block_code& block : code ) {

		walk ( walk, block.condition, false, 0 );
		walk ( walk, block.selector, false, 0 );
		walk ( walk, block.returned, false, 0 );

	}

	return found == 1 && scaled == 1;

}

void decompiler::builder::sign_extended ( base::list < uint8_t >& marks ) const {

	marks.fill ( static_cast < size_t > ( exprs.count ( ) ), 0 );

	for ( const expr& node : exprs ) {

		if ( node.kind == op::CAST && ( node.bits & SIGNED ) && node.a >= 0 && node.a < exprs.count ( ) )
			marks [ static_cast < size_t > ( node.a ) ] = 1;

	}

}

bool decompiler::narrow_by_callee = true;

bool decompiler::narrow_copies = true;

bool decompiler::narrow_truncations = true;

bool decompiler::narrow_extra_args = true;

bool decompiler::narrow_pointer_bits = true;

void decompiler::builder::narrow_webs ( ) {

	int32_t total = vars.count ( );
	base::list < uint8_t > widest;
	base::list < uint8_t > blocked;
	base::list < uint8_t > defined;

	widest.fill ( static_cast < size_t > ( total ), 0 );
	blocked.fill ( static_cast < size_t > ( total ), 0 );
	defined.fill ( static_cast < size_t > ( total ), 0 );

	for ( int32_t v = 0; v < total; v++ ) {

		const variable& item = vars [ static_cast < size_t > ( v ) ];
		bool candidate = ( item.kind == var_kind::REGISTER || item.kind == var_kind::PARAMETER ) && item.family >= 0 && item.family < 16 && !item.cookie && !item.saved && !( item.bits & FLOATING ) && ( narrow_pointer_bits || !( item.bits & POINTER ) ) && item.size == 8;

		if ( !candidate )
			blocked [ static_cast < size_t > ( v ) ] = 1;

	}

	base::list < uint8_t > sign_only;
	base::list < int32_t > wide_uses;

	sign_only.fill ( static_cast < size_t > ( total ), 0 );

	base::list < int32_t > wide_count;
	base::list < int32_t > narrow_count;

	wide_count.fill ( static_cast < size_t > ( total ), 0 );
	narrow_count.fill ( static_cast < size_t > ( total ), 0 );

	if ( sext_narrowing ) {

		base::list < uint8_t > other_def;

		other_def.fill ( static_cast < size_t > ( total ), 0 );

		for ( const statement& line : statements ) {

			if ( line.kind != stmt::ASSIGN || line.left < 0 || exprs [ static_cast < size_t > ( line.left ) ].kind != op::VAR )
				continue;

			int64_t v = exprs [ static_cast < size_t > ( line.left ) ].value;

			if ( v < 0 || v >= total )
				continue;

			const expr* source = line.right >= 0 ? &exprs [ static_cast < size_t > ( line.right ) ] : nullptr;
			bool widened = source && source->kind == op::CAST && ( source->bits & SIGNED ) && !( source->bits & ( FLOATING | POINTER ) ) && source->size == 8 && source->a >= 0 && exprs [ static_cast < size_t > ( source->a ) ].size == 4 && !( exprs [ static_cast < size_t > ( source->a ) ].bits & FLOATING );

			if ( widened )
				sign_only [ static_cast < size_t > ( v ) ] = 1;
			else
				other_def [ static_cast < size_t > ( v ) ] = 1;

		}

		for ( int32_t v = 0; v < total; v++ ) {

			if ( other_def [ static_cast < size_t > ( v ) ] || vars [ static_cast < size_t > ( v ) ].kind != var_kind::REGISTER )
				sign_only [ static_cast < size_t > ( v ) ] = 0;

		}

	}

	auto note_use = [ & ] ( int32_t child, int32_t width ) {

		if ( child < 0 || child >= exprs.count ( ) )
			return;

		const expr& node = exprs [ static_cast < size_t > ( child ) ];

		if ( node.kind != op::VAR || node.value < 0 || node.value >= total )
			return;

		size_t v = static_cast < size_t > ( node.value );

		if ( width <= 0 && node.size < vars [ v ].size && node.size <= 4 )
			width = node.size;

		if ( ( width <= 0 || width > 4 ) && sign_only [ v ] && node.size == 8 ) {

			wide_uses.push ( child );
			wide_count [ v ]++;
			widest [ v ] = static_cast < uint8_t > ( base::max ( static_cast < int32_t > ( widest [ v ] ), 4 ) );

			return;

		}

		if ( width > 0 && width <= 4 )
			narrow_count [ v ]++;

		if ( width <= 0 || width > 4 )
			blocked [ v ] = 1;
		else
			widest [ v ] = static_cast < uint8_t > ( base::max ( static_cast < int32_t > ( widest [ v ] ), width ) );

	};

	for ( int32_t v = 0; v < total; v++ ) {

		const variable& item = vars [ static_cast < size_t > ( v ) ];

		if ( item.kind != var_kind::PARAMETER || item.position < 0 || item.position >= 4 || ( item.bits & FLOATING ) )
			continue;

		uint8_t width = spill_widths [ item.position ];

		if ( width > 0 && width <= 4 ) {

			narrow_count [ static_cast < size_t > ( v ) ]++;
			widest [ static_cast < size_t > ( v ) ] = static_cast < uint8_t > ( base::max ( static_cast < int32_t > ( widest [ static_cast < size_t > ( v ) ] ), static_cast < int32_t > ( width ) ) );

		}

	}

	base::list < uint8_t > visited;

	visited.fill ( static_cast < size_t > ( exprs.count ( ) ), 0 );

	auto walk = [ & ] ( auto& self, int32_t e, int32_t depth, int32_t limit ) -> void {

		if ( e < 0 || e >= exprs.count ( ) || depth > 96 || visited [ static_cast < size_t > ( e ) ] )
			return;

		visited [ static_cast < size_t > ( e ) ] = 1;

		const expr& node = exprs [ static_cast < size_t > ( e ) ];
		bool low_bits = !( node.bits & FLOATING ) && ( node.kind == op::ADD || node.kind == op::SUB || node.kind == op::MUL || node.kind == op::AND || node.kind == op::OR || node.kind == op::XOR || node.kind == op::NOT || node.kind == op::NEG || node.kind == op::SHL );
		int32_t inner = node.kind == op::CAST ? ( node.size <= 4 && !( node.bits & FLOATING ) ? node.size : 0 ) : ( low_bits ? limit : 0 );

		if ( widened_arith_uses && node.kind == op::CAST && !inner && !( node.bits & ( FLOATING | SIGNED ) ) && node.a >= 0 && exprs [ static_cast < size_t > ( node.a ) ].size <= 4 && !( exprs [ static_cast < size_t > ( node.a ) ].bits & FLOATING ) && exprs [ static_cast < size_t > ( node.a ) ].kind != op::VAR )
			inner = exprs [ static_cast < size_t > ( node.a ) ].size;

		if ( widened_arith_uses && low_bits && node.size <= 4 && ( !limit || limit > node.size ) )
			inner = node.size;

		if ( node.kind == op::VAR )
			return;

		if ( node.kind == op::CAST )
			note_use ( node.a, node.size );
		else {

			note_use ( node.a, inner );
			note_use ( node.b, inner );
			note_use ( node.c, inner );

			c_prototype shape;
			bool shaped = false;

			if ( node.kind == op::CALL && node.value && names ) {

				wchar_t callee [ 200 ];
				const wchar_t* api = names->prototype ( static_cast < uint64_t > ( node.value ) );

				if ( !api && names->name ( static_cast < uint64_t > ( node.value ), true, callee, 200 ) )
					api = api_prototype ( callee );

				base::writer problem;

				shaped = api && parse_prototype ( api, long_mode, shape, problem );

			}

			for ( int32_t i = 0; i < node.arg_count; i++ ) {

				int32_t width = 0;

				if ( shaped && i >= shape.count && !shape.variadic && narrow_extra_args )
					continue;

				if ( shaped && i < shape.count && !shape.params [ i ].pointer && !( shape.params [ i ].bits & FLOATING ) && shape.params [ i ].size > 0 && shape.params [ i ].size <= 4 )
					width = shape.params [ i ].size;
				else if ( !shaped && narrow_by_callee && node.kind == op::CALL && node.value && db && i < 4 ) {

					int32_t read = callee_argument_width ( *db, static_cast < uint64_t > ( node.value ), i, 0 );

					if ( read > 0 && read <= 4 )
						width = read;

				}

				note_use ( args [ static_cast < size_t > ( node.first_arg + i ) ], width );

			}

		}

		self ( self, node.a, depth + 1, inner );
		self ( self, node.b, depth + 1, inner );
		self ( self, node.c, depth + 1, inner );

		for ( int32_t i = 0; i < node.arg_count; i++ )
			self ( self, args [ static_cast < size_t > ( node.first_arg + i ) ], depth + 1, 0 );

	};

	base::list < int32_t > trunc_to;
	base::list < int32_t > trunc_from;
	base::list < uint8_t > trunc_width;

	auto truncating = [ & ] ( const statement& line, int32_t& to, int32_t& from ) {

		if ( !narrow_truncations || line.kind != stmt::ASSIGN || line.left < 0 || line.right < 0 )
			return false;

		const expr& left = exprs [ static_cast < size_t > ( line.left ) ];
		const expr& source = exprs [ static_cast < size_t > ( line.right ) ];

		if ( left.kind != op::VAR || left.value < 0 || left.value >= total || source.kind != op::CAST || source.a < 0 || source.size > 4 || ( source.bits & ( FLOATING | POINTER ) ) )
			return false;

		const expr& inner = exprs [ static_cast < size_t > ( source.a ) ];

		if ( inner.kind != op::VAR || inner.value < 0 || inner.value >= total || inner.value == left.value || inner.size <= source.size || ( inner.bits & FLOATING ) )
			return false;

		to = static_cast < int32_t > ( left.value );
		from = static_cast < int32_t > ( inner.value );

		return !blocked [ static_cast < size_t > ( to ) ] && !blocked [ static_cast < size_t > ( from ) ];

	};

	for ( const statement& line : statements ) {

		if ( line.kind == stmt::NOP || line.kind == stmt::ASM )
			continue;

		int32_t to = -1;
		int32_t from = -1;

		if ( truncating ( line, to, from ) ) {

			trunc_to.push ( to );
			trunc_from.push ( from );
			trunc_width.push ( exprs [ static_cast < size_t > ( line.right ) ].size );

			continue;

		}

		walk ( walk, line.left, 0, 0 );
		walk ( walk, line.right, 0, 0 );

	}

	for ( const block_code& block : code ) {

		walk ( walk, block.condition, 0, 0 );
		walk ( walk, block.selector, 0, 0 );
		walk ( walk, block.returned, 0, 0 );

	}

	base::list < int32_t > copy_to;
	base::list < int32_t > copy_from;

	for ( const statement& line : statements ) {

		if ( line.kind == stmt::NOP )
			continue;

		bool defines = line.kind == stmt::ASSIGN && line.left >= 0 && exprs [ static_cast < size_t > ( line.left ) ].kind == op::VAR;
		int32_t trunc_target = -1;
		int32_t trunc_source = -1;

		if ( truncating ( line, trunc_target, trunc_source ) ) {

			defined [ static_cast < size_t > ( trunc_target ) ] = 1;

			continue;

		}

		if ( defines ) {

			int64_t v = exprs [ static_cast < size_t > ( line.left ) ].value;

			if ( v >= 0 && v < total && line.right >= 0 && narrow_copies && exprs [ static_cast < size_t > ( line.right ) ].kind == op::VAR && exprs [ static_cast < size_t > ( line.right ) ].value >= 0 && exprs [ static_cast < size_t > ( line.right ) ].value < total && exprs [ static_cast < size_t > ( line.right ) ].value != v && !blocked [ static_cast < size_t > ( v ) ] && !( widened_arith_uses && exprs [ static_cast < size_t > ( line.right ) ].size < exprs [ static_cast < size_t > ( line.left ) ].size ) ) {

				defined [ static_cast < size_t > ( v ) ] = 1;
				copy_to.push ( static_cast < int32_t > ( v ) );
				copy_from.push ( static_cast < int32_t > ( exprs [ static_cast < size_t > ( line.right ) ].value ) );

				continue;

			}

			if ( v >= 0 && v < total && line.right >= 0 ) {

				const expr& source = exprs [ static_cast < size_t > ( line.right ) ];
				uint8_t size = source.kind == op::CALL || source.kind == op::CONST ? 1 : source.size;

				if ( source.kind == op::CAST && source.a >= 0 && exprs [ static_cast < size_t > ( source.a ) ].size < source.size && !( source.bits & ( FLOATING | POINTER ) ) && !( exprs [ static_cast < size_t > ( source.a ) ].bits & FLOATING ) )
					size = exprs [ static_cast < size_t > ( source.a ) ].size;

				defined [ static_cast < size_t > ( v ) ] = 1;

				if ( source.kind == op::CONST && ( source.value > 0x7FFFFFFFll || source.value < -0x80000000ll ) )
					blocked [ static_cast < size_t > ( v ) ] = 1;

				if ( size > 4 || ( source.bits & ( POINTER | FLOATING ) ) )
					blocked [ static_cast < size_t > ( v ) ] = 1;
				else
					widest [ static_cast < size_t > ( v ) ] = base::max ( widest [ static_cast < size_t > ( v ) ], size );

			}

		} else
			note_use ( line.left, 0 );

		if ( widened_arith_uses && defines && db && line.right >= 0 && exprs [ static_cast < size_t > ( line.right ) ].kind == op::VAR && exprs [ static_cast < size_t > ( line.right ) ].value != exprs [ static_cast < size_t > ( line.left ) ].value && exprs [ static_cast < size_t > ( line.right ) ].value >= 0 && exprs [ static_cast < size_t > ( line.right ) ].value < total && !( vars [ static_cast < size_t > ( exprs [ static_cast < size_t > ( line.right ) ].value ) ].bits & FLOATING ) ) {

			x86::instruction ins;
			uint64_t at = line.origin ? line.origin : line.address;

			if ( at && db->decode ( at, ins ) && ins.name == x86::mnemonic::mov && ins.count == 2 && ins.operands [ 0 ].type == x86::kind::REG && ins.operands [ 1 ].type == x86::kind::REG && ins.operands [ 0 ].size == 4 && ins.operands [ 1 ].size == 4 )
				continue;

		}

		note_use ( line.right, 0 );

	}

	for ( const block_code& block : code ) {

		note_use ( block.condition, 0 );
		note_use ( block.selector, 0 );
		if ( block.reachable )
			note_use ( block.returned, returns_value && !returns_float && return_size && return_size <= 4 ? return_size : 0 );

	}

	for ( bool moved = true; moved; ) {

		moved = false;

		for ( int32_t k = 0; k < copy_to.count ( ); k++ ) {

			size_t to = static_cast < size_t > ( copy_to [ static_cast < size_t > ( k ) ] );
			size_t from = static_cast < size_t > ( copy_from [ static_cast < size_t > ( k ) ] );

			if ( blocked [ to ] != blocked [ from ] && !( widened_arith_uses && blocked [ to ] && !blocked [ from ] ) ) {

				blocked [ to ] = blocked [ from ] = 1;
				moved = true;

			}

			uint8_t wide = base::max ( widest [ to ], widest [ from ] );

			if ( widest [ to ] != wide || widest [ from ] != wide ) {

				widest [ to ] = widest [ from ] = wide;
				moved = true;

			}

		}

		for ( int32_t k = 0; k < trunc_to.count ( ); k++ ) {

			size_t to = static_cast < size_t > ( trunc_to [ static_cast < size_t > ( k ) ] );
			size_t from = static_cast < size_t > ( trunc_from [ static_cast < size_t > ( k ) ] );
			uint8_t width = trunc_width [ static_cast < size_t > ( k ) ];
			uint8_t through = blocked [ to ] || !widest [ to ] ? width : base::min ( widest [ to ], width );

			if ( through > widest [ from ] ) {

				widest [ from ] = through;
				moved = true;

			}

		}

	}

	for ( int32_t k = 0; k < trunc_to.count ( ); k++ ) {

		size_t to = static_cast < size_t > ( trunc_to [ static_cast < size_t > ( k ) ] );

		if ( !blocked [ to ] && !widest [ to ] )
			widest [ to ] = trunc_width [ static_cast < size_t > ( k ) ];

	}

	base::list < uint8_t > chosen;

	chosen.fill ( static_cast < size_t > ( total ), 0 );

	for ( int32_t v = 0; v < total; v++ ) {

		uint8_t width = widest [ static_cast < size_t > ( v ) ];

		if ( blocked [ static_cast < size_t > ( v ) ] || !width )
			continue;

		if ( vars [ static_cast < size_t > ( v ) ].kind == var_kind::REGISTER && !defined [ static_cast < size_t > ( v ) ] )
			continue;

		if ( width == 3 )
			width = 4;

		if ( wide_count [ static_cast < size_t > ( v ) ] && ( wide_count [ static_cast < size_t > ( v ) ] >= narrow_count [ static_cast < size_t > ( v ) ] || width != 4 ) )
			continue;

		chosen [ static_cast < size_t > ( v ) ] = width;
		vars [ static_cast < size_t > ( v ) ].size = width;

	}

	for ( int32_t use : wide_uses ) {

		expr inner = exprs [ static_cast < size_t > ( use ) ];

		if ( inner.kind != op::VAR || inner.size != 8 || inner.value < 0 || inner.value >= total || chosen [ static_cast < size_t > ( inner.value ) ] != 4 )
			continue;

		inner.size = 4;
		exprs.push ( inner );

		expr& widened = exprs [ static_cast < size_t > ( use ) ];

		widened.kind = op::CAST;
		widened.size = 8;
		widened.bits = SIGNED;
		widened.a = exprs.count ( ) - 1;
		widened.b = -1;
		widened.c = -1;
		widened.value = 0;

	}

	for ( expr& node : exprs ) {

		if ( node.kind == op::VAR && node.value >= 0 && node.value < total && chosen [ static_cast < size_t > ( node.value ) ] )
			node.size = chosen [ static_cast < size_t > ( node.value ) ];

	}

	base::list < uint8_t > extended;

	sign_extended ( extended );

	for ( int32_t at = 0; at < exprs.count ( ); at++ ) {

		expr& node = exprs [ static_cast < size_t > ( at ) ];

		if ( node.kind != op::CAST || node.a < 0 )
			continue;

		const expr inner = exprs [ static_cast < size_t > ( node.a ) ];

		if ( inner.kind != op::VAR || inner.value < 0 || inner.value >= total || !chosen [ static_cast < size_t > ( inner.value ) ] || inner.size != node.size || ( node.bits & ( FLOATING | POINTER ) ) )
			continue;

		uint8_t bits = node.bits;
		bool truncated = node.size == 4 && !( bits & ( SIGNED | UNSIGNED ) ) && inner.first_arg == 0 && !extended [ static_cast < size_t > ( at ) ];

		node = inner;

		if ( truncated && truncated_reads )
			node.first_arg = 3;

		if ( bits & ( SIGNED | UNSIGNED ) )
			node.bits = static_cast < uint8_t > ( ( node.bits & ~( SIGNED | UNSIGNED ) ) | ( bits & ( SIGNED | UNSIGNED ) ) );

	}

	for ( statement& line : statements ) {

		if ( line.kind != stmt::ASSIGN || line.left < 0 || line.right < 0 )
			continue;

		const expr& left = exprs [ static_cast < size_t > ( line.left ) ];

		if ( left.kind != op::VAR || left.value < 0 || left.value >= total || !chosen [ static_cast < size_t > ( left.value ) ] )
			continue;

		const expr& source = exprs [ static_cast < size_t > ( line.right ) ];

		if ( source.kind == op::CAST && source.a >= 0 && exprs [ static_cast < size_t > ( source.a ) ].size == left.size && !( source.bits & ( FLOATING | POINTER ) ) )
			line.right = source.a;

	}

}

bool decompiler::select_params = true;

bool decompiler::select_inside = true;

bool decompiler::joined_params = true;

void decompiler::builder::coalesce_selects ( ) {

	base::list < int32_t > reads;

	reads.fill ( vars.size ( ), 0 );

	auto count = [ & ] ( auto& self, int32_t e, int32_t depth ) -> void {

		if ( e < 0 || depth > 96 )
			return;

		const expr& node = exprs [ static_cast < size_t > ( e ) ];

		if ( ( node.kind == op::VAR || ( node.kind == op::ADDRESS && node.a < 0 ) ) && node.value >= 0 && node.value < reads.count ( ) )
			reads [ static_cast < size_t > ( node.value ) ] += node.kind == op::ADDRESS ? 100 : 1;

		self ( self, node.a, depth + 1 );
		self ( self, node.b, depth + 1 );
		self ( self, node.c, depth + 1 );

		for ( int32_t i = 0; i < node.arg_count; i++ )
			self ( self, args [ static_cast < size_t > ( node.first_arg + i ) ], depth + 1 );

	};

	for ( const statement& line : statements ) {

		if ( line.kind == stmt::NOP || line.kind == stmt::ASM )
			continue;

		if ( !( line.kind == stmt::ASSIGN && line.left >= 0 && exprs [ static_cast < size_t > ( line.left ) ].kind == op::VAR ) )
			count ( count, line.left, 0 );

		count ( count, line.right, 0 );

	}

	for ( const block_code& block : code ) {

		count ( count, block.condition, 0 );
		count ( count, block.selector, 0 );
		count ( count, block.returned, 0 );

	}

	auto holds = [ & ] ( auto& self, int32_t e, int64_t var, int32_t depth ) -> bool {

		if ( e < 0 || depth > 96 )
			return false;

		const expr& node = exprs [ static_cast < size_t > ( e ) ];

		if ( ( node.kind == op::VAR || node.kind == op::ADDRESS ) && node.value == var )
			return true;

		if ( self ( self, node.a, var, depth + 1 ) || self ( self, node.b, var, depth + 1 ) || self ( self, node.c, var, depth + 1 ) )
			return true;

		for ( int32_t i = 0; i < node.arg_count; i++ ) {

			if ( self ( self, args [ static_cast < size_t > ( node.first_arg + i ) ], var, depth + 1 ) )
				return true;

		}

		return false;

	};

	auto line_reads = [ & ] ( int32_t s, int64_t var ) -> bool {

		const statement& other = statements [ static_cast < size_t > ( s ) ];

		if ( other.kind == stmt::NOP || other.kind == stmt::ASM )
			return false;

		if ( holds ( holds, other.right, var, 0 ) )
			return true;

		return !( other.kind == stmt::ASSIGN && other.left >= 0 && exprs [ static_cast < size_t > ( other.left ) ].kind == op::VAR ) && holds ( holds, other.left, var, 0 );

	};

	auto read_after = [ & ] ( int64_t var, int32_t index ) -> bool {

		int32_t blocks = code.count ( );
		int32_t home = -1;

		for ( int32_t k = 0; k < blocks && home < 0; k++ ) {

			if ( index >= code [ static_cast < size_t > ( k ) ].first && index < code [ static_cast < size_t > ( k ) ].first + code [ static_cast < size_t > ( k ) ].count )
				home = k;

		}

		if ( home < 0 )
			return true;

		base::list < uint8_t > reach;
		base::list < int32_t > work;

		reach.fill ( static_cast < size_t > ( blocks ), 0 );
		work.push ( home );

		while ( !work.empty ( ) ) {

			int32_t at = work [ work.size ( ) - 1 ];

			work.pop ( );

			for ( const analysis::edge& link : graph.edges ) {

				if ( link.from != at || link.to < 0 || link.to >= blocks || reach [ static_cast < size_t > ( link.to ) ] )
					continue;

				reach [ static_cast < size_t > ( link.to ) ] = 1;
				work.push ( link.to );

			}

		}

		for ( int32_t k = 0; k < blocks; k++ ) {

			const block_code& block = code [ static_cast < size_t > ( k ) ];

			if ( k != home && !reach [ static_cast < size_t > ( k ) ] )
				continue;

			for ( int32_t s = block.first; s < block.first + block.count && s < statements.count ( ); s++ ) {

				if ( k == home && s <= index && !reach [ static_cast < size_t > ( k ) ] )
					continue;

				if ( s != index && line_reads ( s, var ) )
					return true;

			}

			if ( holds ( holds, block.condition, var, 0 ) || holds ( holds, block.selector, var, 0 ) || holds ( holds, block.returned, var, 0 ) )
				return true;

		}

		return false;

	};

	for ( const statement& line : statements ) {

		if ( line.kind != stmt::ASSIGN || line.left < 0 || line.right < 0 || exprs [ static_cast < size_t > ( line.left ) ].kind != op::VAR )
			continue;

		const expr& select = exprs [ static_cast < size_t > ( line.right ) ];

		if ( select.kind != op::TERNARY || select.c < 0 )
			continue;

		int32_t arm = select.c;

		while ( arm >= 0 && exprs [ static_cast < size_t > ( arm ) ].kind == op::CAST )
			arm = exprs [ static_cast < size_t > ( arm ) ].a;

		if ( arm < 0 || exprs [ static_cast < size_t > ( arm ) ].kind != op::VAR )
			continue;

		int64_t into = exprs [ static_cast < size_t > ( line.left ) ].value;
		int64_t from = exprs [ static_cast < size_t > ( arm ) ].value;

		if ( into == from || into < 0 || from < 0 || into >= vars.count ( ) || from >= vars.count ( ) )
			continue;

		const variable& a = vars [ static_cast < size_t > ( into ) ];
		const variable& b = vars [ static_cast < size_t > ( from ) ];

		if ( select_params && b.kind == var_kind::PARAMETER && a.kind == var_kind::REGISTER && a.family == b.family && a.family >= 0 && a.size == b.size && !a.cookie && !( ( a.bits ^ b.bits ) & FLOATING ) ) {

			base::list < int32_t > local;

			local.fill ( vars.size ( ), 0 );

			auto inside = [ & ] ( auto& self, int32_t e, int32_t depth ) -> void {

				if ( e < 0 || depth > 96 )
					return;

				const expr& node = exprs [ static_cast < size_t > ( e ) ];

				if ( node.kind == op::VAR && node.value >= 0 && node.value < local.count ( ) )
					local [ static_cast < size_t > ( node.value ) ]++;

				self ( self, node.a, depth + 1 );
				self ( self, node.b, depth + 1 );
				self ( self, node.c, depth + 1 );

			};

			inside ( inside, line.right, 0 );

			bool written = false;

			for ( const statement& other : statements ) {

				if ( other.kind == stmt::ASSIGN && other.left >= 0 && exprs [ static_cast < size_t > ( other.left ) ].kind == op::VAR && exprs [ static_cast < size_t > ( other.left ) ].value == from )
					written = true;

			}

			int32_t writes_into = 0;

			for ( const statement& other : statements ) {

				if ( other.kind == stmt::ASSIGN && other.left >= 0 && exprs [ static_cast < size_t > ( other.left ) ].kind == op::VAR && exprs [ static_cast < size_t > ( other.left ) ].value == into )
					writes_into++;

			}

			bool joined = joined_params && !read_after ( from, static_cast < int32_t > ( &line - statements.data ( ) ) );

			if ( !written && writes_into == 1 && ( joined || local [ static_cast < size_t > ( from ) ] == reads [ static_cast < size_t > ( from ) ] ) ) {

				for ( expr& node : exprs ) {

					if ( node.kind == op::VAR && node.value == into )
						node.value = from;

				}

				reads [ static_cast < size_t > ( from ) ] += reads [ static_cast < size_t > ( into ) ];
				reads [ static_cast < size_t > ( into ) ] = 0;

			}

			continue;

		}

		if ( reads [ static_cast < size_t > ( from ) ] != 1 ) {

			if ( !select_inside || reads [ static_cast < size_t > ( from ) ] > 4 )
				continue;

			int32_t local = 0;

			auto inside = [ & ] ( auto& self, int32_t e, int32_t depth ) -> void {

				if ( e < 0 || depth > 96 )
					return;

				const expr& node = exprs [ static_cast < size_t > ( e ) ];

				if ( node.kind == op::VAR && node.value == from )
					local++;

				self ( self, node.a, depth + 1 );
				self ( self, node.b, depth + 1 );
				self ( self, node.c, depth + 1 );

			};

			inside ( inside, line.right, 0 );

			if ( local != reads [ static_cast < size_t > ( from ) ] )
				continue;

		}

		if ( a.kind != var_kind::REGISTER || b.kind != var_kind::REGISTER || a.family != b.family || a.family < 0 || a.size != b.size || a.cookie || b.cookie )
			continue;

		for ( expr& node : exprs ) {

			if ( node.kind == op::VAR && node.value == from )
				node.value = into;

		}

		reads [ static_cast < size_t > ( from ) ] = 0;

	}

}

bool decompiler::ghost_param_copies = true;

bool decompiler::ghost_float_copies = false;

bool decompiler::register_param_ghosts = true;

bool decompiler::preserved_ghosts = true;

bool decompiler::reads_var ( const builder& b, int32_t e, int64_t var, int32_t depth ) {

	if ( e < 0 || depth > 96 )
		return false;

	const expr& node = b.exprs [ static_cast < size_t > ( e ) ];

	if ( ( node.kind == op::VAR || node.kind == op::ADDRESS ) && node.value == var )
		return true;

	if ( reads_var ( b, node.a, var, depth + 1 ) || reads_var ( b, node.b, var, depth + 1 ) || reads_var ( b, node.c, var, depth + 1 ) )
		return true;

	for ( int32_t i = 0; i < node.arg_count; i++ ) {

		if ( reads_var ( b, b.args [ static_cast < size_t > ( node.first_arg + i ) ], var, depth + 1 ) )
			return true;

	}

	return false;

}

bool decompiler::read_later ( const builder& b, int64_t var, uint64_t after ) {

	for ( const statement& line : b.statements ) {

		if ( line.kind == stmt::NOP || line.kind == stmt::ASM || line.address <= after )
			continue;

		if ( reads_var ( b, line.right, var, 0 ) )
			return true;

		if ( !( line.kind == stmt::ASSIGN && line.left >= 0 && b.exprs [ static_cast < size_t > ( line.left ) ].kind == op::VAR ) && reads_var ( b, line.left, var, 0 ) )
			return true;

	}

	for ( int32_t k = 0; k < b.code.count ( ) && k < b.graph.blocks.count ( ); k++ ) {

		const block_code& block = b.code [ static_cast < size_t > ( k ) ];

		if ( b.graph.blocks [ static_cast < size_t > ( k ) ].end - 1 <= after )
			continue;

		if ( reads_var ( b, block.condition, var, 0 ) || reads_var ( b, block.selector, var, 0 ) || reads_var ( b, block.returned, var, 0 ) )
			return true;

	}

	return false;

}

void decompiler::builder::coalesce_copies ( ) {

	base::list < int32_t > writes;

	writes.fill ( vars.size ( ), 0 );

	for ( const statement& line : statements ) {

		if ( line.kind == stmt::ASSIGN && line.left >= 0 && exprs [ static_cast < size_t > ( line.left ) ].kind == op::VAR ) {

			int64_t target = exprs [ static_cast < size_t > ( line.left ) ].value;

			if ( target >= 0 && target < writes.count ( ) )
				writes [ static_cast < size_t > ( target ) ]++;

		}

	}

	for ( statement& line : statements ) {

		if ( line.kind != stmt::ASSIGN || line.left < 0 || line.right < 0 )
			continue;

		const expr& left = exprs [ static_cast < size_t > ( line.left ) ];
		expr right = exprs [ static_cast < size_t > ( line.right ) ];
		expr widening = right;
		bool widened = false;

		if ( widened_param_copies && right.kind == op::CAST && right.a >= 0 && right.size == 8 && !( right.bits & ( FLOATING | POINTER ) ) ) {

			int32_t inner = right.a;

			while ( inner >= 0 && exprs [ static_cast < size_t > ( inner ) ].kind == op::CAST && !( exprs [ static_cast < size_t > ( inner ) ].bits & ( FLOATING | POINTER ) ) && exprs [ static_cast < size_t > ( inner ) ].size == 4 )
				inner = exprs [ static_cast < size_t > ( inner ) ].a;

			if ( inner >= 0 && exprs [ static_cast < size_t > ( inner ) ].kind == op::VAR && exprs [ static_cast < size_t > ( right.a ) ].size == 4 ) {

				right = exprs [ static_cast < size_t > ( inner ) ];
				widened = true;

			}

		} else if ( widened_param_copies && right.kind == op::VAR && right.size == 4 && left.size == 8 && !( right.bits & FLOATING ) ) {

			widening.kind = op::CAST;
			widening.size = 8;
			widening.bits = 0;
			widening.a = line.right;
			widened = true;

		} else if ( truncated_param_copies && right.kind == op::CAST && right.size == 4 && left.size == 8 && right.a >= 0 && exprs [ static_cast < size_t > ( right.a ) ].kind == op::VAR && exprs [ static_cast < size_t > ( right.a ) ].size == 8 && !( right.bits & ( FLOATING | POINTER ) ) && !( exprs [ static_cast < size_t > ( right.a ) ].bits & FLOATING ) && indexed_once ( static_cast < int32_t > ( left.value ) ) ) {

			widening.kind = op::CAST;
			widening.size = 8;
			widening.bits = 0;
			widening.a = line.right;
			right = exprs [ static_cast < size_t > ( right.a ) ];
			widened = true;

		}

		if ( left.kind != op::VAR || right.kind != op::VAR || left.value == right.value )
			continue;

		int32_t copy = static_cast < int32_t > ( left.value );
		int32_t source = static_cast < int32_t > ( right.value );

		if ( copy < 0 || source < 0 || copy >= vars.count ( ) || source >= vars.count ( ) )
			continue;

		const variable& into = vars [ static_cast < size_t > ( copy ) ];
		const variable& from = vars [ static_cast < size_t > ( source ) ];

		if ( into.kind != var_kind::REGISTER || into.cookie || into.saved || writes [ static_cast < size_t > ( copy ) ] < 1 )
			continue;

		bool reassigned = writes [ static_cast < size_t > ( copy ) ] != 1;

		if ( reassigned && ( !reassigned_param_copies || widened ) )
			continue;

		if ( from.kind != var_kind::PARAMETER || writes [ static_cast < size_t > ( source ) ] != 0 || ( widened ? ( into.size != 8 || ( into.bits & FLOATING ) || ( from.bits & FLOATING ) ) : ( into.size != from.size || ( into.bits & FLOATING ) != ( from.bits & FLOATING ) ) ) )
			continue;

		if ( ( widened && dying_widened_copies ) || reassigned ) {

			bool other_reads = false;

			for ( const statement& other : statements ) {

				if ( &other == &line || other.kind == stmt::NOP || other.kind == stmt::ASM )
					continue;

				if ( ( other.right >= 0 && mentions ( *this, other.right, source, 0 ) ) || ( other.left >= 0 && exprs [ static_cast < size_t > ( other.left ) ].kind != op::VAR && mentions ( *this, other.left, source, 0 ) ) )
					other_reads = true;

			}

			for ( const block_code& block : code ) {

				if ( ( block.condition >= 0 && mentions ( *this, block.condition, source, 0 ) ) || ( block.returned >= 0 && mentions ( *this, block.returned, source, 0 ) ) || ( block.selector >= 0 && mentions ( *this, block.selector, source, 0 ) ) )
					other_reads = true;

			}

			if ( other_reads )
				continue;

		}

		if ( into.family == 0 ) {

			bool returned = false;

			for ( const block_code& block : code ) {

				if ( block.end == term::RETURN && block.returned >= 0 && exprs [ static_cast < size_t > ( block.returned ) ].kind == op::VAR && exprs [ static_cast < size_t > ( block.returned ) ].value == copy )
					returned = true;

			}

			if ( returned )
				continue;

		}

		line.kind = stmt::NOP;

		int32_t family = vars [ static_cast < size_t > ( copy ) ].family;
		bool preserved = family == 3 || family == 5 || family == 6 || family == 7 || ( family >= 12 && family < 16 );
		uint64_t copied_at = line.origin ? line.origin : line.address;
		bool dies = copied_at != function && !read_later ( *this, source, copied_at );

		if ( ghost_param_copies && ( ghost_float_copies || family < 16 ) && ( !long_mode || !register_param_ghosts || from.position < 4 ) && ( !preserved_ghosts || preserved || dies || !long_mode ) ) {

			vars [ static_cast < size_t > ( copy ) ].ghost = true;
			vars [ static_cast < size_t > ( copy ) ].born = line.origin ? line.origin : line.address;

		}

		if ( widened ) {

			int32_t total = exprs.count ( );

			for ( int32_t e = 0; e < total; e++ ) {

				if ( exprs [ static_cast < size_t > ( e ) ].kind != op::VAR || exprs [ static_cast < size_t > ( e ) ].value != copy )
					continue;

				exprs.push ( right );

				int32_t leaf = exprs.count ( ) - 1;
				expr narrow = exprs [ static_cast < size_t > ( widening.a ) ];

				if ( narrow.kind == op::CAST ) {

					narrow.a = leaf;
					exprs.push ( narrow );
					leaf = exprs.count ( ) - 1;

				}

				expr& node = exprs [ static_cast < size_t > ( e ) ];

				node.kind = op::CAST;
				node.size = 8;
				node.bits = widening.bits;
				node.a = leaf;
				node.b = -1;
				node.c = -1;
				node.value = 0;

			}

		} else {

			for ( expr& node : exprs ) {

				if ( node.kind == op::VAR && node.value == copy )
					node.value = source;

			}

		}

		vars [ static_cast < size_t > ( source ) ].uses += vars [ static_cast < size_t > ( copy ) ].uses;
		vars [ static_cast < size_t > ( copy ) ].uses = 0;
		writes [ static_cast < size_t > ( copy ) ] = 0;

	}

}