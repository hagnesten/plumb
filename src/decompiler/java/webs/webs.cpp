#include "decompiler/java/webs/webs.h"
#include "decompiler/java/types/types.h"
#include "decompiler/java/flow/flow.h"
#include "base/strings/strings.h"

int32_t decompiler::java::find_root ( method_state& state, int32_t def ) {

	int32_t at = def;

	while ( state.defs [ static_cast < size_t > ( at ) ].parent != at )
		at = state.defs [ static_cast < size_t > ( at ) ].parent;

	while ( state.defs [ static_cast < size_t > ( def ) ].parent != at ) {

		int32_t next = state.defs [ static_cast < size_t > ( def ) ].parent;

		state.defs [ static_cast < size_t > ( def ) ].parent = at;
		def = next;

	}

	return at;

}

void decompiler::java::join_defs ( method_state& state, int32_t a, int32_t b ) {

	int32_t x = find_root ( state, a );
	int32_t y = find_root ( state, b );

	if ( x == y )
		return;

	if ( x < y )
		state.defs [ static_cast < size_t > ( y ) ].parent = x;
	else
		state.defs [ static_cast < size_t > ( x ) ].parent = y;

}

void decompiler::java::collect_defs ( method_state& state, web_sets& sets ) {

	state.defs.clear ( );
	sets.defs_of.clear ( );
	sets.defs_of.resize ( static_cast < size_t > ( state.storage_count ) );

	auto add = [ & ] ( int32_t block, int32_t step, int32_t storage ) {

		def_site& made = state.defs.emplace ( );

		made.block = block;
		made.step = step;
		made.storage = storage;
		made.parent = state.defs.count ( ) - 1;

		if ( storage >= 0 && storage < state.storage_count )
			sets.defs_of [ static_cast < size_t > ( storage ) ].push ( state.defs.count ( ) - 1 );

		return state.defs.count ( ) - 1;

	};

	if ( state.self_storage >= 0 )
		add ( -1, -1, state.self_storage );

	for ( int32_t i = 0; i < state.param_storage.count ( ); i++ )
		add ( -1, i, state.param_storage [ static_cast < size_t > ( i ) ] );

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		block& item = block_at ( state, b );

		if ( item.absorbed || !item.reachable )
			continue;

		for ( int32_t s = 0; s < item.steps.count ( ); s++ ) {

			const step& entry = item.steps [ static_cast < size_t > ( s ) ];

			if ( entry.kind != step_kind::STORE || entry.target < 0 || node_at ( state, entry.target ).kind != node_kind::STORAGE )
				continue;

			int32_t storage = static_cast < int32_t > ( node_at ( state, entry.target ).value );

			node_at ( state, entry.target ).variable = add ( b, s, storage );

		}

	}

	int32_t total = state.defs.count ( );

	sets.words = ( total + 64 ) / 64;
	sets.in.fill ( static_cast < size_t > ( state.blocks.count ( ) * sets.words ), 0 );
	sets.out.fill ( static_cast < size_t > ( state.blocks.count ( ) * sets.words ), 0 );
	sets.all.fill ( static_cast < size_t > ( state.blocks.count ( ) * sets.words ), 0 );

	for ( int32_t d = 0; d < total; d++ ) {

		const def_site& item = state.defs [ static_cast < size_t > ( d ) ];

		if ( item.block >= 0 )
			sets.all [ static_cast < size_t > ( item.block * sets.words + d / 64 ) ] |= 1ull << ( d % 64 );

	}

}

void decompiler::java::solve_reaching ( method_state& state, web_sets& sets ) {

	int32_t count = state.blocks.count ( );
	int32_t words = sets.words;
	base::list < int32_t > order;
	base::list < uint64_t > kill;
	base::list < uint64_t > gen;
	base::list < uint64_t > entry;

	kill.fill ( static_cast < size_t > ( count * words ), 0 );
	gen.fill ( static_cast < size_t > ( count * words ), 0 );
	entry.fill ( static_cast < size_t > ( words ), 0 );

	for ( int32_t d = 0; d < state.defs.count ( ); d++ ) {

		const def_site& item = state.defs [ static_cast < size_t > ( d ) ];

		if ( item.block == -1 )
			entry [ static_cast < size_t > ( d / 64 ) ] |= 1ull << ( d % 64 );

	}

	for ( int32_t b = 0; b < count; b++ ) {

		const block& item = block_at ( state, b );

		if ( item.absorbed || !item.reachable )
			continue;

		base::list < int32_t > last;

		for ( int32_t d = 0; d < state.defs.count ( ); d++ ) {

			const def_site& site = state.defs [ static_cast < size_t > ( d ) ];

			if ( site.block != b )
				continue;

			for ( int32_t other : sets.defs_of [ static_cast < size_t > ( site.storage ) ] )
				kill [ static_cast < size_t > ( b * words + other / 64 ) ] |= 1ull << ( other % 64 );

			bool replaced = false;

			for ( int32_t& have : last ) {

				if ( state.defs [ static_cast < size_t > ( have ) ].storage == site.storage ) {

					have = d;
					replaced = true;

				}

			}

			if ( !replaced )
				last.push ( d );

		}

		for ( int32_t d : last )
			gen [ static_cast < size_t > ( b * words + d / 64 ) ] |= 1ull << ( d % 64 );

	}

	for ( int32_t b = 0; b < count; b++ ) {

		if ( block_at ( state, b ).reachable && !block_at ( state, b ).absorbed )
			order.push ( b );

	}

	for ( int32_t i = 1; i < order.count ( ); i++ ) {

		for ( int32_t k = i; k > 0 && state.rank [ static_cast < size_t > ( order [ static_cast < size_t > ( k ) ] ) ] < state.rank [ static_cast < size_t > ( order [ static_cast < size_t > ( k - 1 ) ] ) ]; k-- ) {

			int32_t hold = order [ static_cast < size_t > ( k ) ];

			order [ static_cast < size_t > ( k ) ] = order [ static_cast < size_t > ( k - 1 ) ];
			order [ static_cast < size_t > ( k - 1 ) ] = hold;

		}

	}

	base::list < uint64_t > fresh;

	fresh.fill ( static_cast < size_t > ( words ), 0 );

	bool changed = true;

	for ( int32_t round = 0; changed && round < 200; round++ ) {

		changed = false;

		for ( int32_t b : order ) {

			for ( int32_t w = 0; w < words; w++ )
				fresh [ static_cast < size_t > ( w ) ] = b == 0 ? entry [ static_cast < size_t > ( w ) ] : 0;

			for ( int32_t pred : state.preds [ static_cast < size_t > ( b ) ] ) {

				bool normal = false;
				bool guarded = false;

				for ( int32_t succ : state.normal_succs [ static_cast < size_t > ( pred ) ] )
					normal = normal || succ == b;

				for ( int32_t h : state.guards [ static_cast < size_t > ( pred ) ] )
					guarded = guarded || state.handlers [ static_cast < size_t > ( h ) ].block == b;

				for ( int32_t w = 0; w < words; w++ ) {

					size_t at = static_cast < size_t > ( pred * words + w );

					if ( normal )
						fresh [ static_cast < size_t > ( w ) ] |= sets.out [ at ];

					if ( guarded )
						fresh [ static_cast < size_t > ( w ) ] |= sets.in [ at ] | sets.all [ at ];

				}

			}

			for ( int32_t w = 0; w < words; w++ ) {

				size_t at = static_cast < size_t > ( b * words + w );
				uint64_t out = gen [ at ] | ( fresh [ static_cast < size_t > ( w ) ] & ~kill [ at ] );

				if ( sets.in [ at ] != fresh [ static_cast < size_t > ( w ) ] || sets.out [ at ] != out ) {

					sets.in [ at ] = fresh [ static_cast < size_t > ( w ) ];
					sets.out [ at ] = out;
					changed = true;

				}

			}

		}

	}

}

void decompiler::java::visit_uses ( method_state& state, int32_t tree, int32_t block, uint64_t address, const web_sets& sets, base::list < int32_t >& current, base::list < use_site >& uses ) {

	if ( tree < 0 )
		return;

	node item = node_at ( state, tree );

	if ( item.kind == node_kind::STORAGE ) {

		int32_t storage = static_cast < int32_t > ( item.value );

		if ( storage < 0 || storage >= state.storage_count )
			return;

		use_site& made = uses.emplace ( );

		made.node = tree;
		made.address = address;
		made.def = current [ static_cast < size_t > ( storage ) ];

		if ( made.def >= 0 )
			return;

		for ( int32_t d : sets.defs_of [ static_cast < size_t > ( storage ) ] ) {

			if ( !( sets.in [ static_cast < size_t > ( block * sets.words + d / 64 ) ] & ( 1ull << ( d % 64 ) ) ) )
				continue;

			if ( uses.back ( ).def < 0 )
				uses.back ( ).def = d;
			else
				join_defs ( state, uses.back ( ).def, d );

		}

		return;

	}

	visit_uses ( state, item.a, block, address, sets, current, uses );
	visit_uses ( state, item.b, block, address, sets, current, uses );
	visit_uses ( state, item.c, block, address, sets, current, uses );

	if ( item.kind == node_kind::ARRAY_LITERAL || item.kind == node_kind::CONCAT ) {

		if ( item.first >= 0 && item.first < state.groups.count ( ) ) {

			base::list < int32_t > parts = state.groups [ static_cast < size_t > ( item.first ) ];

			for ( int32_t part : parts )
				visit_uses ( state, part, block, address, sets, current, uses );

		}

		return;

	}

	for ( int32_t i = 0; i < item.count; i++ )
		visit_uses ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], block, address, sets, current, uses );

}

void decompiler::java::resolve_uses ( method_state& state, const web_sets& sets, base::list < use_site >& uses ) {

	base::list < int32_t > current;

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		if ( block_at ( state, b ).absorbed || !block_at ( state, b ).reachable )
			continue;

		current.fill ( static_cast < size_t > ( state.storage_count ), -1 );

		int32_t steps = block_at ( state, b ).steps.count ( );

		for ( int32_t s = 0; s < steps; s++ ) {

			step entry = block_at ( state, b ).steps [ static_cast < size_t > ( s ) ];

			visit_uses ( state, entry.value, b, entry.address, sets, current, uses );

			if ( entry.kind == step_kind::STORE && entry.target >= 0 ) {

				const node& target = node_at ( state, entry.target );

				if ( target.kind == node_kind::STORAGE ) {

					int32_t storage = static_cast < int32_t > ( target.value );

					if ( storage >= 0 && storage < state.storage_count )
						current [ static_cast < size_t > ( storage ) ] = target.variable;

				} else
					visit_uses ( state, entry.target, b, entry.address, sets, current, uses );

			}

		}

		const block& item = block_at ( state, b );
		uint64_t address = item.last_address;
		int32_t condition = item.condition;
		int32_t value = item.value;

		if ( item.exit == exit_kind::BRANCH )
			visit_uses ( state, condition, b, address, sets, current, uses );

		if ( item.exit == exit_kind::SWITCH || item.exit == exit_kind::RETURN || item.exit == exit_kind::THROW )
			visit_uses ( state, value, b, address, sets, current, uses );

	}

}

int32_t decompiler::java::debug_name ( const method_state& state, int32_t storage, uint64_t address, bool def, java_type& type ) {

	for ( const debug_local& item : state.debug ) {

		if ( item.storage != storage )
			continue;

		bool inside = def ? address < item.end && address + 10 >= item.start : address >= item.start && address < item.end;

		if ( inside ) {

			type = item.type;

			return item.name;

		}

	}

	return -1;

}

void decompiler::java::build_variables ( method_state& state ) {

	web_sets sets;
	base::list < use_site > uses;

	build_edges ( state );
	compute_dominators ( state );
	collect_defs ( state, sets );
	solve_reaching ( state, sets );
	resolve_uses ( state, sets, uses );

	base::list < int32_t > undefined;

	undefined.fill ( static_cast < size_t > ( state.storage_count ), -1 );

	for ( use_site& item : uses ) {

		if ( item.def >= 0 )
			continue;

		int32_t storage = static_cast < int32_t > ( node_at ( state, item.node ).value );

		if ( undefined [ static_cast < size_t > ( storage ) ] < 0 ) {

			def_site& made = state.defs.emplace ( );

			made.block = -2;
			made.storage = storage;
			made.parent = state.defs.count ( ) - 1;
			undefined [ static_cast < size_t > ( storage ) ] = state.defs.count ( ) - 1;

		}

		item.def = undefined [ static_cast < size_t > ( storage ) ];

	}

	base::list < int32_t > variable_of;

	variable_of.fill ( static_cast < size_t > ( state.defs.count ( ) ), -1 );
	state.variables.clear ( );

	auto variable_for = [ & ] ( int32_t def ) {

		int32_t root = find_root ( state, def );

		if ( variable_of [ static_cast < size_t > ( root ) ] < 0 ) {

			variable_info& made = state.variables.emplace ( );

			made.storage = state.defs [ static_cast < size_t > ( root ) ].storage;
			variable_of [ static_cast < size_t > ( root ) ] = state.variables.count ( ) - 1;

		}

		return variable_of [ static_cast < size_t > ( root ) ];

	};

	for ( int32_t d = 0; d < state.defs.count ( ); d++ ) {

		const def_site site = state.defs [ static_cast < size_t > ( d ) ];
		int32_t index = variable_for ( d );
		variable_info& item = state.variables [ static_cast < size_t > ( index ) ];

		if ( site.block == -1 ) {

			if ( site.step < 0 ) {

				item.self = true;
				item.type = state.self_type;
				item.typed = true;

			} else {

				item.parameter = true;
				item.param_index = site.step;
				item.type = state.params [ static_cast < size_t > ( site.step ) ];
				item.typed = true;

			}

			continue;

		}

		if ( site.block < 0 )
			continue;

		const step& entry = block_at ( state, site.block ).steps [ static_cast < size_t > ( site.step ) ];

		node_at ( state, entry.target ).variable = index;

		if ( !item.typed && entry.value >= 0 && !( is_constant ( node_at ( state, entry.value ) ) && node_at ( state, entry.value ).kind != node_kind::STRING && node_at ( state, entry.value ).kind != node_kind::CLASS_LITERAL ) )
			item.type = merge_type ( state, item.type, node_at ( state, entry.value ).type );

		if ( !item.address )
			item.address = entry.address;

		if ( item.name < 0 ) {

			java_type found;
			int32_t name = debug_name ( state, site.storage, entry.address, true, found );

			if ( name >= 0 ) {

				item.name = name;
				item.type = found;
				item.typed = true;
				item.named = true;

			}

		}

	}

	for ( const use_site& item : uses ) {

		int32_t index = variable_for ( item.def );
		variable_info& owner = state.variables [ static_cast < size_t > ( index ) ];

		node_at ( state, item.node ).variable = index;

		if ( owner.self || owner.parameter || owner.named )
			continue;

		java_type found;
		int32_t name = debug_name ( state, owner.storage, item.address, false, found );

		if ( name >= 0 ) {

			owner.name = name;
			owner.type = found;
			owner.typed = true;
			owner.named = true;

		}

	}

	for ( variable_info& item : state.variables ) {

		bool temp = item.storage >= 0 && item.storage < state.temporary.count ( ) && state.temporary [ static_cast < size_t > ( item.storage ) ];

		item.temporary = temp && !item.parameter && !item.self && !item.named;

		if ( item.parameter && item.param_index < state.param_names.count ( ) && state.param_names [ static_cast < size_t > ( item.param_index ) ] >= 0 ) {

			item.name = state.param_names [ static_cast < size_t > ( item.param_index ) ];
			item.named = true;

		}

		if ( item.parameter && !item.named ) {

			java_type found;
			int32_t name = debug_name ( state, item.storage, state.code, false, found );

			if ( name >= 0 ) {

				item.name = name;
				item.named = true;

				if ( found.generic >= 0 )
					item.type = found;

			}

		}

	}

	merge_storages ( state );
	count_variables ( state );

}

int32_t decompiler::java::type_family ( const java_type& type ) {

	if ( type.dims || type.kind == type_kind::OBJECT || type.kind == type_kind::NULL_TYPE )
		return 5;

	switch ( type.kind ) {

		case type_kind::UNKNOWN:
			return 0;

		case type_kind::LONG:
			return 2;

		case type_kind::FLOAT:
			return 3;

		case type_kind::DOUBLE:
			return 4;

		default:
			return 1;

	}

}

void decompiler::java::merge_storages ( method_state& state ) {

	int32_t count = state.variables.count ( );
	base::list < int32_t > target;
	base::list < int32_t > family;

	target.fill ( static_cast < size_t > ( count ), -1 );
	family.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t v = 0; v < count; v++ )
		family [ static_cast < size_t > ( v ) ] = type_family ( state.variables [ static_cast < size_t > ( v ) ].type );

	for ( const def_site& site : state.defs ) {

		if ( site.block < 0 || site.step < 0 )
			continue;

		const step& entry = block_at ( state, site.block ).steps [ static_cast < size_t > ( site.step ) ];

		if ( entry.target < 0 || entry.value < 0 )
			continue;

		int32_t variable = node_at ( state, entry.target ).variable;
		const node& value = node_at ( state, entry.value );

		if ( variable < 0 || variable >= count || family [ static_cast < size_t > ( variable ) ] || ( value.flags & node_raw ) )
			continue;

		if ( value.kind == node_kind::INT )
			family [ static_cast < size_t > ( variable ) ] = 1;
		else if ( value.kind == node_kind::LONG )
			family [ static_cast < size_t > ( variable ) ] = 2;
		else if ( value.kind == node_kind::FLOAT )
			family [ static_cast < size_t > ( variable ) ] = 3;
		else if ( value.kind == node_kind::DOUBLE )
			family [ static_cast < size_t > ( variable ) ] = 4;
		else if ( value.kind == node_kind::NULL_REF )
			family [ static_cast < size_t > ( variable ) ] = 5;

	}

	for ( int32_t v = 0; v < count; v++ ) {

		const variable_info& item = state.variables [ static_cast < size_t > ( v ) ];

		if ( item.temporary || item.self || target [ static_cast < size_t > ( v ) ] >= 0 )
			continue;

		for ( int32_t w = v + 1; w < count; w++ ) {

			variable_info& other = state.variables [ static_cast < size_t > ( w ) ];

			if ( other.temporary || other.self || other.parameter || other.storage != item.storage || target [ static_cast < size_t > ( w ) ] >= 0 )
				continue;

			if ( item.named != other.named || ( item.named && !same_text_at ( state, item.name, other.name ) ) )
				continue;

			int32_t a = family [ static_cast < size_t > ( v ) ];
			int32_t b = family [ static_cast < size_t > ( w ) ];

			if ( a && b && a != b )
				continue;

			if ( !a )
				family [ static_cast < size_t > ( v ) ] = b;

			if ( a == 5 && b == 5 && !same_type ( state, item.type, other.type ) && !is_object_class ( state, item.type ) && !is_object_class ( state, other.type ) && item.named )
				continue;

			target [ static_cast < size_t > ( w ) ] = v;
			state.variables [ static_cast < size_t > ( v ) ].type = merge_type ( state, state.variables [ static_cast < size_t > ( v ) ].type, other.type );

			if ( !state.variables [ static_cast < size_t > ( v ) ].address )
				state.variables [ static_cast < size_t > ( v ) ].address = other.address;

		}

	}

	for ( node& item : state.nodes ) {

		if ( item.kind == node_kind::STORAGE && item.variable >= 0 && item.variable < count && target [ static_cast < size_t > ( item.variable ) ] >= 0 )
			item.variable = target [ static_cast < size_t > ( item.variable ) ];

	}

}

void decompiler::java::count_variables ( method_state& state ) {

	for ( variable_info& item : state.variables ) {

		item.defs = 0;
		item.uses = 0;

	}

	auto count_tree = [ & ] ( auto& self, int32_t tree ) -> void {

		if ( tree < 0 )
			return;

		const node& item = node_at ( state, tree );

		if ( item.kind == node_kind::STORAGE ) {

			if ( item.variable >= 0 && item.variable < state.variables.count ( ) )
				state.variables [ static_cast < size_t > ( item.variable ) ].uses++;

			return;

		}

		self ( self, item.a );
		self ( self, item.b );
		self ( self, item.c );

		if ( item.kind == node_kind::ARRAY_LITERAL || item.kind == node_kind::CONCAT ) {

			if ( item.first >= 0 && item.first < state.groups.count ( ) ) {

				for ( int32_t part : state.groups [ static_cast < size_t > ( item.first ) ] )
					self ( self, part );

			}

			return;

		}

		for ( int32_t i = 0; i < item.count; i++ )
			self ( self, state.arguments [ static_cast < size_t > ( item.first + i ) ] );

	};

	for ( const block& item : state.blocks ) {

		if ( item.absorbed || !item.reachable )
			continue;

		for ( const step& entry : item.steps ) {

			count_tree ( count_tree, entry.value );

			if ( entry.target < 0 )
				continue;

			const node& target = node_at ( state, entry.target );

			if ( entry.kind == step_kind::STORE && target.kind == node_kind::STORAGE ) {

				if ( target.variable >= 0 && target.variable < state.variables.count ( ) )
					state.variables [ static_cast < size_t > ( target.variable ) ].defs++;

			} else
				count_tree ( count_tree, entry.target );

		}

		if ( item.exit == exit_kind::BRANCH )
			count_tree ( count_tree, item.condition );

		if ( item.exit == exit_kind::SWITCH || item.exit == exit_kind::RETURN || item.exit == exit_kind::THROW )
			count_tree ( count_tree, item.value );

	}

}

void decompiler::java::name_variables ( method_state& state ) {

	base::list < int32_t > taken;

	auto used = [ & ] ( const wchar_t* text ) {

		for ( int32_t offset : taken ) {

			if ( text_is ( state, offset, text ) )
				return true;

		}

		return false;

	};

	for ( variable_info& item : state.variables ) {

		if ( item.self ) {

			item.name = add_text ( state, L"this" );
			item.named = true;

		}

		if ( item.named && item.name >= 0 )
			taken.push ( item.name );

	}

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( variable_info& item : state.variables ) {

			if ( ( item.named && item.name >= 0 ) || item.parameter != ( pass == 0 ) )
				continue;

			base::writer stem;

			base_name ( state, item.type, stem );

			base::writer shown;

			shown.add ( stem.text ( ) );

			for ( int32_t k = 2; used ( shown.text ( ) ) && k < 10000; k++ ) {

				shown.clear ( );
				shown.add ( stem.text ( ) ).number ( k );

			}

			item.name = add_text ( state, shown.text ( ) );
			taken.push ( item.name );

		}

	}

}

bool decompiler::java::name_visible ( const method_state& state, const wchar_t* text, int32_t skip ) {

	for ( int32_t i = 0; i < state.variables.count ( ); i++ ) {

		const variable_info& item = state.variables [ static_cast < size_t > ( i ) ];

		if ( i != skip && item.name >= 0 && base::same_text ( text_at ( state, item.name ), text ) )
			return true;

	}

	return state.outer && name_visible ( *state.outer, text, -1 );

}

void decompiler::java::separate_lambda_names ( method_state& state ) {

	for ( method_state* child : state.children ) {

		for ( int32_t i = 0; i < child->variables.count ( ); i++ ) {

			variable_info& item = child->variables [ static_cast < size_t > ( i ) ];

			if ( item.self || item.name < 0 || ( item.parameter && item.param_index < child->captured ) )
				continue;

			if ( !name_visible ( state, text_at ( *child, item.name ), -1 ) )
				continue;

			const wchar_t* old = text_at ( *child, item.name );
			int32_t keep = 0;
			base::writer stem;
			base::writer shown;

			while ( old [ keep ] )
				keep++;

			while ( keep > 1 && old [ keep - 1 ] >= L'0' && old [ keep - 1 ] <= L'9' )
				keep--;

			for ( int32_t c = 0; c < keep; c++ )
				stem.add ( old [ c ] );

			for ( int32_t k = 2; k < 10000; k++ ) {

				shown.clear ( );
				shown.add ( stem.text ( ) ).number ( k );

				if ( !name_visible ( *child, shown.text ( ), i ) )
					break;

			}

			item.name = add_text ( *child, shown.text ( ) );

		}

		separate_lambda_names ( *child );

	}

}