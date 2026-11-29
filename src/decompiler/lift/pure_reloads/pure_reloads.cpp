#include "decompiler/lift/pure_reloads/pure_reloads.h"
#include "decompiler/lift/expressions/expressions.h"
#include "decompiler/lift/flags/flags.h"

bool decompiler::builder::impure ( int32_t e, int32_t depth ) const {

	if ( e < 0 || depth > 64 )
		return false;

	const expr& node = exprs [ static_cast < size_t > ( e ) ];

	if ( node.kind == op::CALL || node.kind == op::INTRINSIC || node.kind == op::SET || node.kind == op::TERNARY )
		return true;

	if ( impure ( node.a, depth + 1 ) || impure ( node.b, depth + 1 ) || impure ( node.c, depth + 1 ) )
		return true;

	for ( int32_t i = 0; i < node.arg_count; i++ ) {

		if ( impure ( args [ static_cast < size_t > ( node.first_arg + i ) ], depth + 1 ) )
			return true;

	}

	return false;

}

bool decompiler::builder::narrow_only ( int32_t v ) const {

	bool wide = false;
	int32_t found = 0;
	uint8_t full = vars [ static_cast < size_t > ( v ) ].size;

	auto walk = [ & ] ( auto& self, int32_t e, bool narrowed, int32_t depth ) -> void {

		if ( e < 0 || depth > 64 || wide )
			return;

		const expr& node = exprs [ static_cast < size_t > ( e ) ];

		if ( node.kind == op::VAR && node.value == v ) {

			found++;

			if ( !narrowed && node.size >= full )
				wide = true;

			return;

		}

		bool cut = node.kind == op::CAST && node.size < full && !( node.bits & FLOATING );

		self ( self, node.a, cut, depth + 1 );
		self ( self, node.b, false, depth + 1 );
		self ( self, node.c, false, depth + 1 );

		for ( int32_t i = 0; i < node.arg_count; i++ )
			self ( self, args [ static_cast < size_t > ( node.first_arg + i ) ], false, depth + 1 );

	};

	for ( const statement& line : statements ) {

		if ( line.kind == stmt::NOP )
			continue;

		walk ( walk, line.right, false, 0 );

	}

	for ( const block_code& block : code ) {

		walk ( walk, block.condition, false, 0 );
		walk ( walk, block.returned, false, 0 );
		walk ( walk, block.selector, false, 0 );

	}

	return found >= 2 && !wide;

}

void decompiler::builder::reload_pure_loads ( ) {

	int32_t total = vars.count ( );

	for ( const statement& line : statements ) {

		if ( line.kind == stmt::STORE || line.kind == stmt::ASM )
			return;

		if ( line.kind != stmt::NOP && ( impure ( line.right, 0 ) || impure ( line.left, 0 ) ) )
			return;

		if ( line.kind == stmt::ASSIGN && line.left >= 0 && exprs [ static_cast < size_t > ( line.left ) ].kind != op::VAR )
			return;

	}

	base::list < int32_t > writes;
	base::list < int32_t > def_line;

	writes.fill ( static_cast < size_t > ( total ), 0 );
	def_line.fill ( static_cast < size_t > ( total ), -1 );

	for ( int32_t s = 0; s < statements.count ( ); s++ ) {

		const statement& line = statements [ static_cast < size_t > ( s ) ];

		if ( line.kind != stmt::ASSIGN || line.left < 0 )
			continue;

		int64_t v = exprs [ static_cast < size_t > ( line.left ) ].value;

		if ( v >= 0 && v < total ) {

			writes [ static_cast < size_t > ( v ) ]++;
			def_line [ static_cast < size_t > ( v ) ] = s;

		}

	}

	base::list < int32_t > line_block;

	line_block.fill ( statements.size ( ), -1 );

	for ( int32_t k = 0; k < code.count ( ); k++ ) {

		const block_code& block = code [ static_cast < size_t > ( k ) ];

		if ( impure ( block.condition, 0 ) || impure ( block.returned, 0 ) || impure ( block.selector, 0 ) )
			return;

		for ( int32_t s = block.first; s < block.first + block.count && s < statements.count ( ); s++ )
			line_block [ static_cast < size_t > ( s ) ] = k;

	}

	for ( int32_t v = 0; v < total; v++ ) {

		const variable& item = vars [ static_cast < size_t > ( v ) ];

		if ( item.kind != var_kind::REGISTER || writes [ static_cast < size_t > ( v ) ] != 1 || item.cookie || item.saved || ( item.bits & FLOATING ) )
			continue;

		int32_t s = def_line [ static_cast < size_t > ( v ) ];
		const statement& line = statements [ static_cast < size_t > ( s ) ];
		int32_t source = line.right;

		if ( source < 0 )
			continue;

		const expr* loaded = &exprs [ static_cast < size_t > ( source ) ];

		if ( loaded->kind == op::LOAD && narrow_reloads && narrow_only ( v ) ) {

		} else if ( loaded->kind != op::CAST || loaded->a < 0 || ( loaded->bits & ( FLOATING | SIGNED ) ) )
			continue;
		else
			loaded = &exprs [ static_cast < size_t > ( loaded->a ) ];

		if ( loaded->kind != op::LOAD || ( loaded->bits & FLOATING ) || loaded->a < 0 )
			continue;

		base::list < int32_t > inside;

		inside.fill ( static_cast < size_t > ( total ), 0 );
		count_vars ( *this, source, inside, 0 );

		bool steady = true;

		for ( int32_t w = 0; w < total && steady; w++ ) {

			if ( inside [ static_cast < size_t > ( w ) ] && ( writes [ static_cast < size_t > ( w ) ] > 1 || ( writes [ static_cast < size_t > ( w ) ] == 1 && vars [ static_cast < size_t > ( w ) ].kind == var_kind::PARAMETER ) || w == v ) )
				steady = false;

		}

		if ( !steady )
			continue;

		int32_t home = line_block [ static_cast < size_t > ( s ) ];
		int32_t near_uses = 0;
		int32_t far_uses = 0;
		base::list < int32_t > seen;

		auto tally = [ & ] ( int32_t e, int32_t block ) {

			seen.clear ( );
			seen.fill ( static_cast < size_t > ( total ), 0 );
			count_vars ( *this, e, seen, 0 );

			int32_t n = seen [ static_cast < size_t > ( v ) ];

			if ( block == home )
				near_uses += n;
			else
				far_uses += n;

		};

		for ( int32_t t = 0; t < statements.count ( ); t++ ) {

			const statement& other = statements [ static_cast < size_t > ( t ) ];

			if ( other.kind == stmt::NOP || t == s )
				continue;

			tally ( other.right, line_block [ static_cast < size_t > ( t ) ] );

		}

		for ( int32_t k = 0; k < code.count ( ); k++ ) {

			tally ( code [ static_cast < size_t > ( k ) ].condition, k );
			tally ( code [ static_cast < size_t > ( k ) ].returned, k );
			tally ( code [ static_cast < size_t > ( k ) ].selector, k );

		}

		if ( near_uses > 1 || far_uses < 1 || near_uses + far_uses < 2 )
			continue;

		for ( int32_t t = 0; t < statements.count ( ); t++ ) {

			statement& other = statements [ static_cast < size_t > ( t ) ];

			if ( other.kind != stmt::NOP && t != s && other.right >= 0 )
				other.right = substitute ( *this, other.right, v, source, 0 );

		}

		for ( block_code& block : code ) {

			if ( block.condition >= 0 )
				block.condition = substitute ( *this, block.condition, v, source, 0 );

			if ( block.returned >= 0 )
				block.returned = substitute ( *this, block.returned, v, source, 0 );

			if ( block.selector >= 0 )
				block.selector = substitute ( *this, block.selector, v, source, 0 );

		}

		statements [ static_cast < size_t > ( s ) ].kind = stmt::NOP;

	}

}
