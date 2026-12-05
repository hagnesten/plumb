#include "decompiler/lift/stack/stack.h"
#include "decompiler/lift/flags/flags.h"
#include "decompiler/lift/effects/effects.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/lift/yields/yields.h"
#include "decompiler/apis/apis.h"
#include "decompiler/winstructs/winstructs.h"
#include "decompiler/literals/literals.h"
#include "x86/decoder/decoder.h"
#include "x86/printer/printer.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

void decompiler::builder::merge_stack_slots ( ) {

	if ( !merge_slots )
		return;

	int32_t total = vars.count ( );
	base::list < int32_t > owner;

	owner.fill ( static_cast < size_t > ( total ), -1 );

	for ( int32_t w = 0; w < total; w++ ) {

		const variable& part = vars [ static_cast < size_t > ( w ) ];

		if ( part.kind != var_kind::STACK || part.size == 0 || part.size > 8 )
			continue;

		for ( int32_t v = 0; v < total; v++ ) {

			const variable& whole = vars [ static_cast < size_t > ( v ) ];

			if ( v == w || whole.kind != var_kind::STACK || whole.size != 16 )
				continue;

			int64_t k = part.offset - whole.offset;

			if ( k > 0 && k + part.size <= 16 && k % part.size == 0 ) {

				owner [ static_cast < size_t > ( w ) ] = v;

				break;

			}

		}

	}

	int32_t count = exprs.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		const expr node = exprs [ static_cast < size_t > ( i ) ];

		if ( ( node.kind != op::VAR && !( node.kind == op::ADDRESS && node.a < 0 ) ) || node.value < 0 || node.value >= total )
			continue;

		int32_t v = owner [ static_cast < size_t > ( node.value ) ];

		if ( v < 0 )
			continue;

		int64_t k = vars [ static_cast < size_t > ( node.value ) ].offset - vars [ static_cast < size_t > ( v ) ].offset;
		int32_t base = make ( op::ADDRESS, 8, -1, -1, v, POINTER );
		int32_t step = make ( op::CONST, 8, -1, -1, k, 0 );

		if ( node.kind == op::VAR ) {

			int32_t where = make ( op::ADD, 8, base, step, 0, POINTER );
			expr& target = exprs [ static_cast < size_t > ( i ) ];

			target.kind = op::LOAD;
			target.a = where;
			target.b = -1;
			target.value = 0;

		} else {

			expr& target = exprs [ static_cast < size_t > ( i ) ];

			target.kind = op::ADD;
			target.a = base;
			target.b = step;
			target.value = 0;
			target.bits = POINTER;

		}

	}

	for ( statement& line : statements ) {

		if ( line.kind == stmt::ASSIGN && line.left >= 0 && exprs [ static_cast < size_t > ( line.left ) ].kind == op::LOAD )
			line.kind = stmt::STORE;

	}

}

int32_t decompiler::builder::slot_kind ( int32_t var ) const {

	return var >= 0 && var < slot_kinds.count ( ) ? slot_kinds [ static_cast < size_t > ( var ) ] : -1;

}

void decompiler::builder::struct_slots ( ) {

	slot_kinds.clear ( );
	slot_kinds.fill ( vars.size ( ), -1 );

	if ( !stack_structs || !names || !long_mode )
		return;

	int32_t total = vars.count ( );
	bool any = false;
	c_prototype* shape = new c_prototype ( );

	for ( int32_t i = 0; i < exprs.count ( ); i++ ) {

		const expr node = exprs [ static_cast < size_t > ( i ) ];

		if ( node.kind != op::CALL || !node.value || !node.arg_count )
			continue;

		wchar_t callee [ 200 ];
		const wchar_t* api = names->prototype ( static_cast < uint64_t > ( node.value ) );

		if ( !api && names->name ( static_cast < uint64_t > ( node.value ), true, callee, 200 ) )
			api = api_prototype ( callee );

		base::writer problem;

		if ( !api || !parse_prototype ( api, long_mode, *shape, problem ) )
			continue;

		for ( int32_t k = 0; k < node.arg_count && k < shape->count; k++ ) {

			int32_t kind = slot_struct_for ( shape->types [ k ] );

			if ( kind < 0 )
				continue;

			const expr& passed = exprs [ static_cast < size_t > ( args [ static_cast < size_t > ( node.first_arg + k ) ] ) ];

			if ( passed.kind != op::ADDRESS || passed.a >= 0 || passed.value < 0 || passed.value >= total || vars [ static_cast < size_t > ( passed.value ) ].kind != var_kind::STACK )
				continue;

			if ( slot_kinds [ static_cast < size_t > ( passed.value ) ] < 0 ) {

				slot_kinds [ static_cast < size_t > ( passed.value ) ] = kind;
				any = true;

			}

		}

	}

	delete shape;

	if ( !any )
		return;

	base::list < int32_t > owner;

	owner.fill ( static_cast < size_t > ( total ), -1 );

	for ( int32_t v = 0; v < total; v++ ) {

		int32_t kind = slot_kinds [ static_cast < size_t > ( v ) ];
		const slot_struct* layout_of = slot_struct_at ( kind );

		if ( !layout_of )
			continue;

		int64_t start = vars [ static_cast < size_t > ( v ) ].offset;

		for ( int32_t w = 0; w < total; w++ ) {

			const variable& part = vars [ static_cast < size_t > ( w ) ];

			if ( part.kind == var_kind::STACK && part.offset >= start && part.offset < start + layout_of->size && slot_kinds [ static_cast < size_t > ( w ) ] < 0 )
				owner [ static_cast < size_t > ( w ) ] = v;

		}

		owner [ static_cast < size_t > ( v ) ] = v;

	}

	int32_t count = exprs.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		const expr node = exprs [ static_cast < size_t > ( i ) ];

		if ( ( node.kind != op::VAR && !( node.kind == op::ADDRESS && node.a < 0 ) ) || node.value < 0 || node.value >= total )
			continue;

		int32_t v = owner [ static_cast < size_t > ( node.value ) ];

		if ( v < 0 || ( node.kind == op::ADDRESS && node.value == v ) )
			continue;

		int64_t k = vars [ static_cast < size_t > ( node.value ) ].offset - vars [ static_cast < size_t > ( v ) ].offset;
		int32_t base = make ( op::ADDRESS, 8, -1, -1, v, POINTER );
		int32_t where = base;

		if ( k ) {

			int32_t step = make ( op::CONST, 8, -1, -1, k, 0 );

			where = make ( op::ADD, 8, base, step, 0, POINTER );

		}

		expr& target = exprs [ static_cast < size_t > ( i ) ];

		if ( node.kind == op::VAR ) {

			target.kind = op::LOAD;
			target.a = where;
			target.b = -1;
			target.value = 0;
			target.first_arg = 0;

		} else {

			const expr moved = exprs [ static_cast < size_t > ( where ) ];

			target = moved;

		}

	}

	for ( int32_t w = 0; w < total; w++ ) {

		if ( owner [ static_cast < size_t > ( w ) ] >= 0 && owner [ static_cast < size_t > ( w ) ] != w )
			vars [ static_cast < size_t > ( w ) ].size = 1;

	}

	for ( statement& line : statements ) {

		if ( line.kind == stmt::ASSIGN && line.left >= 0 && exprs [ static_cast < size_t > ( line.left ) ].kind == op::LOAD )
			line.kind = stmt::STORE;

	}

}

void decompiler::builder::inner_addresses ( ) {

	if ( !inner_stack_addresses )
		return;

	int32_t total = vars.count ( );
	base::list < int32_t > owner;
	bool any = false;

	owner.fill ( static_cast < size_t > ( total ), -1 );

	for ( int32_t w = 0; w < total; w++ ) {

		const variable& part = vars [ static_cast < size_t > ( w ) ];

		if ( part.kind != var_kind::STACK || part.size != 0 )
			continue;

		for ( int32_t v = 0; v < total; v++ ) {

			const variable& whole = vars [ static_cast < size_t > ( v ) ];

			if ( v == w || whole.kind != var_kind::STACK || whole.size == 0 )
				continue;

			if ( part.offset > whole.offset && part.offset < whole.offset + whole.size ) {

				owner [ static_cast < size_t > ( w ) ] = v;
				any = true;

				break;

			}

		}

	}

	if ( !any )
		return;

	int32_t count = exprs.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		const expr node = exprs [ static_cast < size_t > ( i ) ];

		if ( node.kind != op::ADDRESS || node.a >= 0 || node.value < 0 || node.value >= total )
			continue;

		int32_t v = owner [ static_cast < size_t > ( node.value ) ];

		if ( v < 0 )
			continue;

		int64_t k = vars [ static_cast < size_t > ( node.value ) ].offset - vars [ static_cast < size_t > ( v ) ].offset;
		int32_t base = make ( op::ADDRESS, 8, -1, -1, v, POINTER );
		int32_t step = make ( op::CONST, 8, -1, -1, k, 0 );
		expr& target = exprs [ static_cast < size_t > ( i ) ];

		target.kind = op::ADD;
		target.a = base;
		target.b = step;
		target.value = 0;
		target.bits = POINTER;

	}

	for ( int32_t w = 0; w < total; w++ ) {

		if ( owner [ static_cast < size_t > ( w ) ] >= 0 )
			vars [ static_cast < size_t > ( w ) ].size = 1;

	}

}

int32_t decompiler::builder::stack_var ( int64_t offset, uint8_t size ) {

	for ( int32_t i = 0; i < vars.count ( ); i++ ) {

		variable& item = vars [ static_cast < size_t > ( i ) ];

		if ( item.kind == var_kind::STACK && item.offset == offset ) {

			if ( size > item.size )
				item.size = size;

			return i;

		}

	}

	if ( ppc ) {

		variable& item = vars.emplace ( );
		int64_t area = ppc_abi == 0 ? 8 : ( ppc_abi == 1 ? 48 : 32 );
		int64_t unit = ppc_abi == 0 ? 4 : 8;

		item.kind = var_kind::STACK;
		item.offset = offset;
		item.size = size;

		if ( offset >= area && ( ( offset - area ) % unit ) == 0 && ( ppc_abi == 0 || ( offset - area ) / unit >= 8 ) ) {

			item.kind = var_kind::PARAMETER;
			item.position = static_cast < int32_t > ( ( offset - area ) / unit ) + ( ppc_abi == 0 ? 8 : 0 );
			params = base::max ( params, item.position + 1 );

		}

		return vars.count ( ) - 1;

	}

	if ( mips ) {

		variable& item = vars.emplace ( );
		int64_t unit = mips_wide ? 8 : 4;
		int64_t first = mips_wide ? 0 : 16;

		item.kind = var_kind::STACK;
		item.offset = offset;
		item.size = size;

		if ( offset >= first && ( offset % unit ) == 0 ) {

			item.kind = var_kind::PARAMETER;
			item.position = mips_wide ? static_cast < int32_t > ( offset / unit ) + 8 : static_cast < int32_t > ( offset / unit );
			params = base::max ( params, item.position + 1 );

		}

		return vars.count ( ) - 1;

	}

	if ( described ) {

		variable& item = vars.emplace ( );
		int64_t unit = long_mode ? 8 : 4;

		item.kind = var_kind::STACK;
		item.offset = offset;
		item.size = size;

		if ( described_stack_arguments > 0 && offset >= described_stack_arguments && ( ( offset - described_stack_arguments ) % unit ) == 0 ) {

			item.kind = var_kind::PARAMETER;
			item.position = static_cast < int32_t > ( ( offset - described_stack_arguments ) / unit );
			params = base::max ( params, item.position + 1 );

		}

		return vars.count ( ) - 1;

	}

	if ( riscv ) {

		variable& item = vars.emplace ( );
		int64_t unit = long_mode ? 8 : 4;

		item.kind = var_kind::STACK;
		item.offset = offset;
		item.size = size;

		if ( offset >= 0 && ( offset % unit ) == 0 ) {

			item.kind = var_kind::PARAMETER;
			item.position = static_cast < int32_t > ( offset / unit ) + 8;
			params = base::max ( params, item.position + 1 );

		}

		return vars.count ( ) - 1;

	}

	if ( arm32 ) {

		variable& item = vars.emplace ( );

		item.kind = var_kind::STACK;
		item.offset = offset;
		item.size = size;

		if ( offset >= 0 && ( offset & 3 ) == 0 ) {

			item.kind = var_kind::PARAMETER;
			item.position = static_cast < int32_t > ( offset / 4 ) + 4;
			params = base::max ( params, item.position + 1 );

		}

		return vars.count ( ) - 1;

	}

	if ( arm64 ) {

		variable& item = vars.emplace ( );

		item.kind = var_kind::STACK;
		item.offset = offset;
		item.size = size;

		if ( offset >= 0 && ( offset & 7 ) == 0 ) {

			item.kind = var_kind::PARAMETER;
			item.position = static_cast < int32_t > ( offset / 8 ) + 8;
			params = base::max ( params, item.position + 1 );

		}

		return vars.count ( ) - 1;

	}

	if ( long_mode && system_v && offset >= 8 && ( offset & 7 ) == 0 ) {

		variable& item = vars.emplace ( );

		item.kind = var_kind::PARAMETER;
		item.offset = offset;
		item.size = size;
		item.position = static_cast < int32_t > ( ( offset - 8 ) / 8 ) + 6;
		params = base::max ( params, item.position + 1 );

		return vars.count ( ) - 1;

	}

	if ( long_mode && offset >= 8 && offset <= 32 && ( offset & 7 ) == 0 ) {

		static const int32_t homes [ 4 ] = { 1, 2, 8, 9 };
		int32_t position = static_cast < int32_t > ( offset / 8 ) - 1;
		int32_t family = homes [ position ];

		if ( !( home_local & ( 1u << position ) ) && ( entry_live & ( ( 1u << family ) | ( 1u << ( 16 + position ) ) ) ) )
			return register_var ( ( entry_live & ( 1u << family ) ) ? family : 16 + position );

	}

	variable& item = vars.emplace ( );

	item.kind = var_kind::STACK;
	item.offset = offset;
	item.size = size;

	if ( user_located && ( ( long_mode && offset >= 0x28 ) || ( !long_mode && offset >= 4 ) ) ) {

		for ( int32_t i = 0; i < prototype.count; i++ ) {

			int32_t place = stack_place ( prototype, i, long_mode );

			if ( place >= 0 && place + ( long_mode ? 8 : 4 ) == offset ) {

				item.kind = var_kind::PARAMETER;
				item.position = i;
				params = base::max ( params, i + 1 );

			}

		}

	} else if ( ( long_mode && offset >= 0x28 ) || ( !long_mode && offset >= 4 ) ) {

		item.kind = var_kind::PARAMETER;
		item.position = long_mode ? static_cast < int32_t > ( ( offset - 0x28 ) / 8 ) + 4 : static_cast < int32_t > ( ( offset - 4 ) / 4 );
		params = base::max ( params, item.position + 1 );

	}

	return vars.count ( ) - 1;

}