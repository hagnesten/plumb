#include "decompiler/wasm/frame/wasm_frame.h"
#include "wasm/decoder/decoder.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

int32_t decompiler::wasm_stack_global ( const loader::wasm_image& image ) {

	int32_t count = image.global_addresses.count ( ) < image.global_types.count ( ) ? image.global_addresses.count ( ) : image.global_types.count ( );

	for ( int32_t i = 0; i < count && i < image.global_names.count ( ); i++ ) {

		if ( base::same_text ( image.global_names [ static_cast < size_t > ( i ) ].get ( ), L"__stack_pointer" ) )
			return i;

	}

	if ( count <= 0 || ( !image.global_names.empty ( ) && !image.global_names [ 0 ].empty ( ) ) )
		return -1;

	uint64_t at = image.global_types [ 0 ];
	int64_t code = 0;
	int64_t heap = 0;

	if ( !wasm::read_typed ( image.data, image.size, at, code, heap ) || code != -0x01 || at >= image.size || image.data [ at ] != 1 )
		return -1;

	return 0;

}

void decompiler::wasm_collect_reads ( const builder& b, int32_t e, uint64_t* use, const uint64_t* def ) {

	if ( e < 0 )
		return;

	const expr& item = b.exprs [ static_cast < size_t > ( e ) ];

	if ( ( item.kind == op::VAR || ( item.kind == op::ADDRESS && item.a < 0 ) ) && item.value >= 0 && item.value < b.vars.count ( ) ) {

		uint64_t bit = 1ull << ( item.value & 63 );
		size_t word = static_cast < size_t > ( item.value >> 6 );

		if ( !( def [ word ] & bit ) )
			use [ word ] |= bit;

	}

	wasm_collect_reads ( b, item.a, use, def );
	wasm_collect_reads ( b, item.b, use, def );
	wasm_collect_reads ( b, item.c, use, def );

	for ( int32_t i = 0; i < item.arg_count; i++ )
		wasm_collect_reads ( b, b.args [ static_cast < size_t > ( item.first_arg + i ) ], use, def );

}

void decompiler::wasm_drop_zeroes ( builder& b, int32_t first, int32_t count ) {

	int32_t blocks = b.code.count ( );
	size_t words = static_cast < size_t > ( ( b.vars.count ( ) + 63 ) / 64 );

	if ( blocks <= 0 || !words || count <= 0 || b.graph.blocks.count ( ) != blocks )
		return;

	size_t total = static_cast < size_t > ( blocks ) * words;
	base::list < uint64_t > use;
	base::list < uint64_t > def;
	base::list < uint64_t > live;

	use.fill ( total, 0 );
	def.fill ( total, 0 );
	live.fill ( total, 0 );

	for ( int32_t i = 0; i < blocks; i++ ) {

		const block_code& item = b.code [ static_cast < size_t > ( i ) ];
		uint64_t* u = use.data ( ) + static_cast < size_t > ( i ) * words;
		uint64_t* d = def.data ( ) + static_cast < size_t > ( i ) * words;

		if ( !item.reachable )
			continue;

		for ( int32_t s = item.first; s < item.first + item.count && s < b.statements.count ( ); s++ ) {

			const statement& line = b.statements [ static_cast < size_t > ( s ) ];

			if ( ( s >= first && s < first + count ) || line.kind == stmt::NOP || line.kind == stmt::ASM )
				continue;

			wasm_collect_reads ( b, line.right, u, d );

			if ( line.kind == stmt::ASSIGN && line.left >= 0 && b.exprs [ static_cast < size_t > ( line.left ) ].kind == op::VAR ) {

				int64_t v = b.exprs [ static_cast < size_t > ( line.left ) ].value;

				d [ static_cast < size_t > ( v >> 6 ) ] |= 1ull << ( v & 63 );

			} else
				wasm_collect_reads ( b, line.left, u, d );

		}

		wasm_collect_reads ( b, item.condition, u, d );
		wasm_collect_reads ( b, item.selector, u, d );
		wasm_collect_reads ( b, item.returned, u, d );

	}

	base::list < uint64_t > out;

	out.fill ( words, 0 );

	for ( bool moved = true; moved; ) {

		moved = false;

		for ( int32_t i = blocks - 1; i >= 0; i-- ) {

			const analysis::block& node = b.graph.blocks [ static_cast < size_t > ( i ) ];

			for ( size_t w = 0; w < words; w++ )
				out [ w ] = 0;

			for ( int32_t e = 0; e < node.out_count; e++ ) {

				int32_t to = b.graph.edges [ static_cast < size_t > ( node.first_out + e ) ].to;

				if ( to < 0 || to >= blocks )
					continue;

				for ( size_t w = 0; w < words; w++ )
					out [ w ] |= live [ static_cast < size_t > ( to ) * words + w ];

			}

			for ( size_t w = 0; w < words; w++ ) {

				size_t at = static_cast < size_t > ( i ) * words + w;
				uint64_t fresh = use [ at ] | ( out [ w ] & ~def [ at ] );

				if ( fresh != live [ at ] ) {

					live [ at ] = fresh;
					moved = true;

				}

			}

		}

	}

	for ( int32_t s = first; s < first + count && s < b.statements.count ( ); s++ ) {

		statement& line = b.statements [ static_cast < size_t > ( s ) ];

		if ( line.kind != stmt::ASSIGN || line.left < 0 || b.exprs [ static_cast < size_t > ( line.left ) ].kind != op::VAR )
			continue;

		int64_t v = b.exprs [ static_cast < size_t > ( line.left ) ].value;

		if ( !( live [ static_cast < size_t > ( v >> 6 ) ] & ( 1ull << ( v & 63 ) ) ) )
			line.kind = stmt::NOP;

	}

}

bool decompiler::wasm_frame::offset_of ( int32_t e, int64_t& out ) const {

	if ( e < 0 )
		return false;

	const expr& item = b->exprs [ static_cast < size_t > ( e ) ];

	if ( item.kind == op::VAR && item.value >= 0 && item.value < framed.count ( ) && framed [ static_cast < size_t > ( item.value ) ] ) {

		out = offsets [ static_cast < size_t > ( item.value ) ];

		return true;

	}

	if ( item.kind == op::ADD && !( item.bits & FLOATING ) && item.b >= 0 && b->exprs [ static_cast < size_t > ( item.b ) ].kind == op::CONST && offset_of ( item.a, out ) ) {

		out += truncate ( b->exprs [ static_cast < size_t > ( item.b ) ].value, 4 );

		return true;

	}

	return false;

}

int32_t decompiler::wasm_frame::slot ( int64_t offset, uint8_t size, uint8_t bits ) {

	for ( int32_t i = 0; i < b->vars.count ( ); i++ ) {

		variable& item = b->vars [ static_cast < size_t > ( i ) ];

		if ( item.kind != var_kind::STACK || item.offset != offset )
			continue;

		if ( size > item.size ) {

			item.size = size;
			item.bits = static_cast < uint8_t > ( item.bits & ~FLOATING );

		}

		if ( size == item.size && ( bits & FLOATING ) )
			item.bits |= FLOATING;

		return i;

	}

	variable& made = b->vars.emplace ( );

	made.kind = var_kind::STACK;
	made.offset = offset;
	made.size = size;
	made.bits = static_cast < uint8_t > ( bits & FLOATING );

	if ( offset < lowest )
		lowest = offset;

	return b->vars.count ( ) - 1;

}

int32_t decompiler::wasm_frame::rewrite ( int32_t e ) {

	if ( e < 0 || e >= limit )
		return e;

	if ( done [ static_cast < size_t > ( e ) ] != -2 )
		return done [ static_cast < size_t > ( e ) ];

	int64_t at = 0;
	int32_t made = e;

	if ( offset_of ( e, at ) )
		made = b->make ( op::ADDRESS, 4, -1, -1, slot ( at, 0, 0 ), POINTER );
	else {

		expr item = b->exprs [ static_cast < size_t > ( e ) ];

		if ( item.kind == op::LOAD && offset_of ( item.a, at ) ) {

			int32_t v = slot ( at, item.size, item.bits );
			const variable& shape = b->vars [ static_cast < size_t > ( v ) ];

			made = b->make ( op::VAR, shape.size, -1, -1, v, shape.bits );
			b->vars [ static_cast < size_t > ( v ) ].uses++;

			if ( shape.size != item.size || ( shape.bits & FLOATING ) != ( item.bits & FLOATING ) )
				made = b->make ( op::CAST, item.size, made, -1, 0, item.bits );

		} else {

			int32_t a = rewrite ( item.a );
			int32_t c = rewrite ( item.c );
			int32_t right = rewrite ( item.b );
			bool changed = a != item.a || right != item.b || c != item.c;
			base::list < int32_t > list;

			for ( int32_t i = 0; i < item.arg_count; i++ ) {

				int32_t original = b->args [ static_cast < size_t > ( item.first_arg + i ) ];
				int32_t value = rewrite ( original );

				list.push ( value );

				if ( value != original )
					changed = true;

			}

			if ( changed ) {

				item.a = a;
				item.b = right;
				item.c = c;

				if ( item.arg_count ) {

					item.first_arg = b->args.count ( );

					for ( int32_t value : list )
						b->args.push ( value );

				}

				b->exprs.push ( item );
				made = b->exprs.count ( ) - 1;
				b->deepen ( made );

			}

		}

	}

	done [ static_cast < size_t > ( e ) ] = made;

	return made;

}

bool decompiler::wasm_frame::settle ( ) {

	int32_t total = b->vars.count ( );

	framed.fill ( static_cast < size_t > ( total ), 0 );
	offsets.fill ( static_cast < size_t > ( total ), 0 );

	auto source = [ & ] ( int32_t e, int64_t& out ) {

		if ( e < 0 )
			return false;

		const expr& item = b->exprs [ static_cast < size_t > ( e ) ];

		if ( item.kind == op::GLOBAL && static_cast < uint64_t > ( item.value ) == pointer ) {

			out = 0;

			return true;

		}

		if ( item.kind == op::ADD && item.a >= 0 && item.b >= 0 && b->exprs [ static_cast < size_t > ( item.a ) ].kind == op::GLOBAL && static_cast < uint64_t > ( b->exprs [ static_cast < size_t > ( item.a ) ].value ) == pointer && b->exprs [ static_cast < size_t > ( item.b ) ].kind == op::CONST ) {

			out = truncate ( b->exprs [ static_cast < size_t > ( item.b ) ].value, 4 );

			return true;

		}

		return offset_of ( e, out );

	};

	for ( int32_t round = 0; round < 8; round++ ) {

		base::list < uint8_t > seen;
		base::list < uint8_t > failed;
		base::list < int64_t > found;

		seen.fill ( static_cast < size_t > ( total ), 0 );
		failed.fill ( static_cast < size_t > ( total ), 0 );
		found.fill ( static_cast < size_t > ( total ), 0 );

		for ( const block_code& block : b->code ) {

			for ( int32_t s = block.first; s < block.first + block.count && s < b->statements.count ( ); s++ ) {

				const statement& line = b->statements [ static_cast < size_t > ( s ) ];

				if ( line.kind != stmt::ASSIGN || line.left < 0 || b->exprs [ static_cast < size_t > ( line.left ) ].kind != op::VAR )
					continue;

				int32_t v = static_cast < int32_t > ( b->exprs [ static_cast < size_t > ( line.left ) ].value );

				if ( v < 0 || v >= total || b->vars [ static_cast < size_t > ( v ) ].kind != var_kind::REGISTER || failed [ static_cast < size_t > ( v ) ] )
					continue;

				int64_t at = 0;

				if ( !source ( line.right, at ) || ( seen [ static_cast < size_t > ( v ) ] && found [ static_cast < size_t > ( v ) ] != at ) ) {

					failed [ static_cast < size_t > ( v ) ] = 1;

					continue;

				}

				seen [ static_cast < size_t > ( v ) ] = 1;
				found [ static_cast < size_t > ( v ) ] = at;

			}

		}

		bool changed = false;

		for ( int32_t v = 0; v < total; v++ ) {

			uint8_t now = seen [ static_cast < size_t > ( v ) ] && !failed [ static_cast < size_t > ( v ) ] ? 1 : 0;

			if ( now != framed [ static_cast < size_t > ( v ) ] || ( now && offsets [ static_cast < size_t > ( v ) ] != found [ static_cast < size_t > ( v ) ] ) )
				changed = true;

			framed [ static_cast < size_t > ( v ) ] = now;
			offsets [ static_cast < size_t > ( v ) ] = now ? found [ static_cast < size_t > ( v ) ] : 0;

		}

		if ( !changed )
			break;

	}

	bool any = false;

	for ( uint8_t flag : framed )
		any = any || flag;

	if ( !any )
		return false;

	for ( int32_t v = 0; v < total; v++ ) {

		if ( framed [ static_cast < size_t > ( v ) ] && offsets [ static_cast < size_t > ( v ) ] < lowest )
			lowest = offsets [ static_cast < size_t > ( v ) ];

	}

	auto raw = [ & ] ( auto& self, int32_t e, int32_t depth ) -> bool {

		if ( e < 0 || depth > 64 )
			return false;

		const expr& item = b->exprs [ static_cast < size_t > ( e ) ];

		if ( item.kind == op::GLOBAL && static_cast < uint64_t > ( item.value ) == pointer )
			return true;

		if ( self ( self, item.a, depth + 1 ) || self ( self, item.b, depth + 1 ) || self ( self, item.c, depth + 1 ) )
			return true;

		for ( int32_t i = 0; i < item.arg_count; i++ ) {

			if ( self ( self, b->args [ static_cast < size_t > ( item.first_arg + i ) ], depth + 1 ) )
				return true;

		}

		return false;

	};

	for ( const block_code& block : b->code ) {

		for ( int32_t s = block.first; s < block.first + block.count && s < b->statements.count ( ); s++ ) {

			const statement& line = b->statements [ static_cast < size_t > ( s ) ];

			if ( line.kind == stmt::NOP || line.kind == stmt::ASM )
				continue;

			const expr* target = line.left >= 0 ? &b->exprs [ static_cast < size_t > ( line.left ) ] : nullptr;
			bool frame_def = line.kind == stmt::ASSIGN && target && target->kind == op::VAR && target->value >= 0 && target->value < total && framed [ static_cast < size_t > ( target->value ) ];
			bool pointer_set = line.kind == stmt::ASSIGN && target && target->kind == op::GLOBAL && static_cast < uint64_t > ( target->value ) == pointer;
			int64_t at = 0;

			if ( pointer_set && !offset_of ( line.right, at ) )
				return false;

			if ( frame_def || pointer_set )
				continue;

			if ( raw ( raw, line.left, 0 ) || raw ( raw, line.right, 0 ) )
				return false;

		}

		if ( raw ( raw, block.condition, 0 ) || raw ( raw, block.selector, 0 ) || raw ( raw, block.returned, 0 ) )
			return false;

	}

	return true;

}

bool decompiler::wasm_frame::apply ( ) {

	limit = b->exprs.count ( );
	done.fill ( static_cast < size_t > ( limit ), -2 );

	for ( int32_t e = 0; e < limit; e++ ) {

		const expr item = b->exprs [ static_cast < size_t > ( e ) ];
		int64_t at = 0;

		if ( item.kind == op::LOAD && offset_of ( item.a, at ) )
			slot ( at, item.size, item.bits );

	}

	for ( block_code& block : b->code ) {

		for ( int32_t s = block.first; s < block.first + block.count && s < b->statements.count ( ); s++ ) {

			statement& line = b->statements [ static_cast < size_t > ( s ) ];

			if ( line.kind == stmt::NOP || line.kind == stmt::ASM )
				continue;

			const expr target = line.left >= 0 ? b->exprs [ static_cast < size_t > ( line.left ) ] : expr ( );

			if ( line.kind == stmt::ASSIGN && line.left >= 0 && ( ( target.kind == op::VAR && target.value >= 0 && target.value < framed.count ( ) && framed [ static_cast < size_t > ( target.value ) ] ) || ( target.kind == op::GLOBAL && static_cast < uint64_t > ( target.value ) == pointer ) ) ) {

				line.kind = stmt::NOP;

				continue;

			}

			int64_t at = 0;

			if ( line.kind == stmt::STORE && line.left >= 0 && target.kind == op::LOAD && offset_of ( target.a, at ) ) {

				int32_t v = slot ( at, target.size, target.bits );
				const variable& shape = b->vars [ static_cast < size_t > ( v ) ];
				int32_t value = rewrite ( line.right );

				line.kind = stmt::ASSIGN;
				line.left = b->make ( op::VAR, shape.size, -1, -1, v, shape.bits );
				line.right = value;
				b->vars [ static_cast < size_t > ( v ) ].uses++;

				continue;

			}

			if ( line.kind == stmt::STORE && line.left >= 0 && target.kind == op::LOAD ) {

				int32_t where = rewrite ( target.a );

				if ( where != target.a )
					line.left = b->make ( op::LOAD, target.size, where, -1, 0, target.bits );

			} else
				line.left = rewrite ( line.left );

			line.right = rewrite ( line.right );

		}

		block.condition = rewrite ( block.condition );
		block.selector = rewrite ( block.selector );
		block.returned = rewrite ( block.returned );

	}

	bare.fill ( static_cast < size_t > ( b->vars.count ( ) ), 0 );

	for ( int32_t v = 0; v < b->vars.count ( ); v++ ) {

		variable& item = b->vars [ static_cast < size_t > ( v ) ];

		if ( item.kind == var_kind::STACK && item.size == 0 ) {

			item.size = 4;
			bare [ static_cast < size_t > ( v ) ] = 1;

		}

	}

	merge_overlaps ( );
	b->deepest = lowest;

	return true;

}

void decompiler::wasm_frame::merge_overlaps ( ) {

	int32_t total = b->vars.count ( );
	base::list < int32_t > slots;
	base::list < int32_t > owner;

	owner.fill ( static_cast < size_t > ( total ), -1 );

	for ( int32_t v = 0; v < total; v++ ) {

		if ( b->vars [ static_cast < size_t > ( v ) ].kind == var_kind::STACK )
			slots.push ( v );

	}

	base::sort ( slots.data ( ), slots.count ( ), [ & ] ( int32_t x, int32_t y ) { return b->vars [ static_cast < size_t > ( x ) ].offset < b->vars [ static_cast < size_t > ( y ) ].offset; } );

	bool any = false;

	for ( int32_t i = 0; i < slots.count ( ); ) {

		int32_t first = slots [ static_cast < size_t > ( i ) ];
		int64_t start = b->vars [ static_cast < size_t > ( first ) ].offset;
		int64_t end = start + ( bare [ static_cast < size_t > ( first ) ] ? 0 : b->vars [ static_cast < size_t > ( first ) ].size );
		int32_t k = i + 1;

		while ( k < slots.count ( ) && b->vars [ static_cast < size_t > ( slots [ static_cast < size_t > ( k ) ] ) ].offset < end ) {

			int32_t w = slots [ static_cast < size_t > ( k ) ];
			const variable& next = b->vars [ static_cast < size_t > ( w ) ];
			int64_t reach = next.offset + ( bare [ static_cast < size_t > ( w ) ] ? 0 : next.size );

			if ( reach > end )
				end = reach;

			k++;

		}

		if ( end - start < b->vars [ static_cast < size_t > ( first ) ].size )
			end = start + b->vars [ static_cast < size_t > ( first ) ].size;

		if ( k - i > 1 && end - start <= 255 ) {

			for ( int32_t m = i; m < k; m++ )
				owner [ static_cast < size_t > ( slots [ static_cast < size_t > ( m ) ] ) ] = first;

			b->vars [ static_cast < size_t > ( first ) ].size = static_cast < uint8_t > ( end - start );
			b->vars [ static_cast < size_t > ( first ) ].bits = 0;
			any = true;

		}

		i = k;

	}

	if ( !any )
		return;

	int32_t count = b->exprs.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		const expr node = b->exprs [ static_cast < size_t > ( i ) ];

		if ( ( node.kind != op::VAR && !( node.kind == op::ADDRESS && node.a < 0 ) ) || node.value < 0 || node.value >= total )
			continue;

		int32_t v = owner [ static_cast < size_t > ( node.value ) ];

		if ( v < 0 || ( node.kind == op::ADDRESS && node.value == v ) )
			continue;

		int64_t k = b->vars [ static_cast < size_t > ( node.value ) ].offset - b->vars [ static_cast < size_t > ( v ) ].offset;
		int32_t where = b->make ( op::ADDRESS, 4, -1, -1, v, POINTER );

		if ( k )
			where = b->make ( op::ADD, 4, where, b->constant ( k, 4 ), 0, POINTER );

		expr& target = b->exprs [ static_cast < size_t > ( i ) ];

		if ( node.kind == op::VAR ) {

			target.kind = op::LOAD;
			target.a = where;
			target.b = -1;
			target.value = 0;
			target.first_arg = 0;
			target.arg_count = 0;

		} else
			target = b->exprs [ static_cast < size_t > ( where ) ];

	}

	for ( statement& line : b->statements ) {

		if ( line.kind == stmt::ASSIGN && line.left >= 0 && b->exprs [ static_cast < size_t > ( line.left ) ].kind == op::LOAD )
			line.kind = stmt::STORE;

	}

}

void decompiler::wasm_count_uses ( const builder& b, int32_t e, base::list < int32_t >& reads, base::list < uint8_t >& addressed ) {

	if ( e < 0 )
		return;

	const expr& item = b.exprs [ static_cast < size_t > ( e ) ];

	if ( item.kind == op::VAR && item.value >= 0 && item.value < reads.count ( ) )
		reads [ static_cast < size_t > ( item.value ) ]++;

	if ( item.kind == op::ADDRESS && item.a < 0 && item.value >= 0 && item.value < addressed.count ( ) )
		addressed [ static_cast < size_t > ( item.value ) ] = 1;

	wasm_count_uses ( b, item.a, reads, addressed );
	wasm_count_uses ( b, item.b, reads, addressed );
	wasm_count_uses ( b, item.c, reads, addressed );

	for ( int32_t i = 0; i < item.arg_count; i++ )
		wasm_count_uses ( b, b.args [ static_cast < size_t > ( item.first_arg + i ) ], reads, addressed );

}

void decompiler::wasm_fold_homes ( builder& b ) {

	int32_t total = b.vars.count ( );

	if ( b.code.empty ( ) || b.code [ 0 ].preds > 0 )
		return;

	for ( const block_code& block : b.code ) {

		int32_t previous = -1;

		for ( int32_t s = block.first; s < block.first + block.count && s < b.statements.count ( ); s++ ) {

			statement& line = b.statements [ static_cast < size_t > ( s ) ];

			if ( line.kind == stmt::NOP )
				continue;

			bool copy = line.kind == stmt::ASSIGN && line.left >= 0 && line.right >= 0 && b.exprs [ static_cast < size_t > ( line.left ) ].kind == op::VAR && b.exprs [ static_cast < size_t > ( line.right ) ].kind == op::VAR;

			if ( copy && previous >= 0 ) {

				const statement& before = b.statements [ static_cast < size_t > ( previous ) ];

				if ( b.exprs [ static_cast < size_t > ( before.left ) ].value == b.exprs [ static_cast < size_t > ( line.right ) ].value && b.exprs [ static_cast < size_t > ( before.right ) ].value == b.exprs [ static_cast < size_t > ( line.left ) ].value && b.exprs [ static_cast < size_t > ( line.left ) ].size == b.exprs [ static_cast < size_t > ( before.right ) ].size && b.exprs [ static_cast < size_t > ( before.left ) ].size == b.exprs [ static_cast < size_t > ( before.right ) ].size ) {

					line.kind = stmt::NOP;

					continue;

				}

			}

			previous = copy ? s : -1;

		}

	}

	base::list < int32_t > reads;
	base::list < int32_t > defs;
	base::list < uint8_t > addressed;
	base::list < int32_t > home;

	reads.fill ( static_cast < size_t > ( total ), 0 );
	defs.fill ( static_cast < size_t > ( total ), 0 );
	addressed.fill ( static_cast < size_t > ( total ), 0 );
	home.fill ( static_cast < size_t > ( total ), -1 );

	for ( const block_code& block : b.code ) {

		for ( int32_t s = block.first; s < block.first + block.count && s < b.statements.count ( ); s++ ) {

			const statement& line = b.statements [ static_cast < size_t > ( s ) ];

			if ( line.kind == stmt::NOP || line.kind == stmt::ASM )
				continue;

			if ( line.kind == stmt::ASSIGN && line.left >= 0 && b.exprs [ static_cast < size_t > ( line.left ) ].kind == op::VAR )
				defs [ static_cast < size_t > ( b.exprs [ static_cast < size_t > ( line.left ) ].value ) ]++;
			else
				wasm_count_uses ( b, line.left, reads, addressed );

			wasm_count_uses ( b, line.right, reads, addressed );

		}

		wasm_count_uses ( b, block.condition, reads, addressed );
		wasm_count_uses ( b, block.selector, reads, addressed );
		wasm_count_uses ( b, block.returned, reads, addressed );

	}

	const block_code& entry = b.code [ 0 ];
	base::list < uint8_t > touched;
	bool any = false;

	touched.fill ( static_cast < size_t > ( total ), 0 );

	for ( int32_t s = entry.first; s < entry.first + entry.count && s < b.statements.count ( ); s++ ) {

		statement& line = b.statements [ static_cast < size_t > ( s ) ];

		if ( line.kind == stmt::NOP )
			continue;

		if ( line.kind == stmt::ASM )
			break;

		const expr* target = line.left >= 0 ? &b.exprs [ static_cast < size_t > ( line.left ) ] : nullptr;
		const expr* source = line.right >= 0 ? &b.exprs [ static_cast < size_t > ( line.right ) ] : nullptr;

		if ( line.kind == stmt::ASSIGN && target && source && target->kind == op::VAR && source->kind == op::VAR ) {

			int32_t v = static_cast < int32_t > ( target->value );
			int32_t p = static_cast < int32_t > ( source->value );
			const variable& slot = b.vars [ static_cast < size_t > ( v ) ];
			const variable& param = b.vars [ static_cast < size_t > ( p ) ];
			bool overlapped = false;

			for ( int32_t k = 0; k < total && !overlapped; k++ ) {

				const variable& near = b.vars [ static_cast < size_t > ( k ) ];

				if ( k != v && near.kind == var_kind::STACK && near.offset < slot.offset + slot.size && slot.offset < near.offset + near.size )
					overlapped = true;

			}

			if ( slot.kind == var_kind::STACK && param.kind == var_kind::PARAMETER && slot.size == param.size && ( slot.bits & FLOATING ) == ( param.bits & FLOATING ) && !addressed [ static_cast < size_t > ( v ) ] && !overlapped && !touched [ static_cast < size_t > ( v ) ] && !touched [ static_cast < size_t > ( p ) ] && defs [ static_cast < size_t > ( p ) ] == 0 && reads [ static_cast < size_t > ( p ) ] == 1 && home [ static_cast < size_t > ( v ) ] < 0 ) {

				home [ static_cast < size_t > ( v ) ] = p;
				line.kind = stmt::NOP;
				touched [ static_cast < size_t > ( p ) ] = 1;
				any = true;

				continue;

			}

		}

		auto mark = [ & ] ( auto& self, int32_t e ) -> void {

			if ( e < 0 )
				return;

			const expr& node = b.exprs [ static_cast < size_t > ( e ) ];

			if ( ( node.kind == op::VAR || ( node.kind == op::ADDRESS && node.a < 0 ) ) && node.value >= 0 && node.value < total )
				touched [ static_cast < size_t > ( node.value ) ] = 1;

			self ( self, node.a );
			self ( self, node.b );
			self ( self, node.c );

			for ( int32_t i = 0; i < node.arg_count; i++ )
				self ( self, b.args [ static_cast < size_t > ( node.first_arg + i ) ] );

		};

		mark ( mark, line.left );
		mark ( mark, line.right );

	}

	if ( !any )
		return;

	for ( expr& node : b.exprs ) {

		if ( node.kind != op::VAR || node.value < 0 || node.value >= total || home [ static_cast < size_t > ( node.value ) ] < 0 )
			continue;

		const variable& param = b.vars [ static_cast < size_t > ( home [ static_cast < size_t > ( node.value ) ] ) ];

		node.value = home [ static_cast < size_t > ( node.value ) ];
		node.size = param.size;
		node.bits = param.bits;

	}

}

bool decompiler::wasm_shadow_frame ( builder& b, const loader::wasm_image& image ) {

	int32_t index = wasm_stack_global ( image );

	if ( index < 0 || index >= image.global_addresses.count ( ) )
		return false;

	wasm_frame state;

	state.b = &b;
	state.pointer = image.global_addresses [ static_cast < size_t > ( index ) ];

	if ( !state.settle ( ) || !state.apply ( ) )
		return false;

	wasm_fold_homes ( b );

	return true;

}