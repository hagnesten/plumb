#include "decompiler/lift/x86_16/machine/real16_machine.h"
#include "decompiler/lift/x86_16/services/real16_services.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/lift/machine/machine.h"
#include "analysis/real/lookup/lookup.h"
#include "analysis/real/state/state.h"
#include "analysis/interrupts/interrupts.h"
#include "x86/printer/printer.h"

bool decompiler::real16_is_segment ( uint8_t reg ) {

	return reg >= x86::ES && reg <= x86::GS;

}

int32_t decompiler::real16_slot ( uint8_t reg ) {

	return analysis::real_slot ( reg );

}

void decompiler::real16_known ( const builder& b, int32_t e, int32_t depth, uint64_t& mask, uint64_t& value ) {

	mask = 0;
	value = 0;

	if ( e < 0 || depth > 16 )
		return;

	const expr& item = b.exprs [ static_cast < size_t > ( e ) ];
	uint64_t width = item.size >= 8 ? ~0ull : ( ( 1ull << ( item.size * 8 ) ) - 1 );
	uint64_t left_mask = 0;
	uint64_t left_value = 0;
	uint64_t right_mask = 0;
	uint64_t right_value = 0;

	switch ( item.kind ) {

		case op::CONST:
			mask = width;
			value = static_cast < uint64_t > ( item.value ) & width;
			return;

		case op::AND:
		case op::OR:
			real16_known ( b, item.a, depth + 1, left_mask, left_value );
			real16_known ( b, item.b, depth + 1, right_mask, right_value );

			if ( item.kind == op::AND ) {

				uint64_t zeros = ( left_mask & ~left_value ) | ( right_mask & ~right_value );

				mask = ( ( left_mask & right_mask ) | zeros ) & width;
				value = left_value & right_value & mask;

			} else {

				uint64_t ones = ( left_mask & left_value ) | ( right_mask & right_value );

				mask = ( ( left_mask & right_mask ) | ones ) & width;
				value = ( left_value | right_value ) & mask;

			}

			return;

		case op::SHL: {

			const expr& amount = b.exprs [ static_cast < size_t > ( item.b ) ];

			if ( amount.kind != op::CONST || amount.value < 0 || amount.value > 31 )
				return;

			real16_known ( b, item.a, depth + 1, left_mask, left_value );
			mask = ( ( left_mask << amount.value ) | ( ( 1ull << amount.value ) - 1 ) ) & width;
			value = ( left_value << amount.value ) & mask;

			return;

		}

		case op::CAST: {

			if ( item.a < 0 )
				return;

			const expr& inner = b.exprs [ static_cast < size_t > ( item.a ) ];
			uint64_t narrow = inner.size >= 8 ? ~0ull : ( ( 1ull << ( inner.size * 8 ) ) - 1 );

			real16_known ( b, item.a, depth + 1, left_mask, left_value );

			if ( inner.size < item.size && ( item.bits & UNSIGNED ) )
				left_mask |= width & ~narrow;

			mask = left_mask & width;
			value = left_value & mask;

			return;

		}

		default:
			return;

	}

}

int32_t decompiler::real16_fold ( builder& b, int32_t e ) {

	if ( e < 0 )
		return e;

	const expr& item = b.exprs [ static_cast < size_t > ( e ) ];

	if ( item.kind == op::CONST )
		return e;

	uint64_t width = item.size >= 8 ? ~0ull : ( ( 1ull << ( item.size * 8 ) ) - 1 );
	uint64_t mask = 0;
	uint64_t value = 0;

	real16_known ( b, e, 0, mask, value );

	if ( ( mask & width ) == width )
		return b.constant ( static_cast < int64_t > ( value ), item.size );

	return e;

}

void decompiler::real16_machine::reset ( ) {

	for ( int32_t i = 0; i < real16_slots; i++ )
		regs [ i ] = -1;

	delta = 0;
	bp_known = false;
	bp_delta = 0;
	flag_kind = R16F_NONE;
	flag_a = -1;
	flag_b = -1;
	flag_size = 2;
	skip_pops = 0;
	pushes.clear ( );

}

void decompiler::real16_machine::load ( const real16_entry& entry ) {

	reset ( );
	delta = entry.delta;
	bp_known = entry.bp_known;
	bp_delta = entry.bp_delta;
	flag_kind = entry.flag_kind;
	flag_a = entry.flag_a;
	flag_b = entry.flag_b;
	flag_size = entry.flag_size;

	for ( const real16_push& item : entry.pushes )
		pushes.push ( item );

}

void decompiler::real16_machine::save ( real16_entry& entry ) {

	entry.delta = delta;
	entry.known = true;
	entry.bp_known = bp_known;
	entry.bp_delta = bp_delta;
	entry.flag_kind = flag_kind;
	entry.flag_a = flag_a;
	entry.flag_b = flag_b;
	entry.flag_size = flag_size;
	entry.pushes.clear ( );

	for ( const real16_push& item : pushes )
		entry.pushes.push ( item );

}

int32_t decompiler::real16_machine::family_of ( int32_t slot ) const {

	return slot >= real16_high_slot ? real16_high_family + slot - real16_high_slot : slot;

}

int32_t decompiler::real16_machine::var_of ( int32_t slot ) {

	int32_t family = family_of ( slot );
	bool fresh = b->family_var [ family ] < 0;
	int32_t var = b->register_var ( family );

	if ( fresh )
		b->vars [ static_cast < size_t > ( var ) ].size = widths [ slot ] ? widths [ slot ] : 2;

	return var;

}

int32_t decompiler::real16_machine::emit ( stmt kind, int32_t left, int32_t right ) {

	statement& item = b->statements.emplace ( );

	item.kind = kind;
	item.left = left;
	item.right = right;
	item.address = now;

	return b->statements.count ( ) - 1;

}

int32_t decompiler::real16_machine::read_slot ( int32_t slot ) {

	if ( slot < 0 || slot >= real16_slots )
		return b->constant ( 0, 2 );

	if ( regs [ slot ] >= 0 )
		return regs [ slot ];

	return b->var_expr ( var_of ( slot ), 0 );

}

int32_t decompiler::real16_machine::read_reg ( uint8_t reg ) {

	int32_t slot = real16_slot ( reg );

	if ( slot < 0 )
		return b->constant ( 0, 2 );

	uint8_t size = x86::register_size ( reg );
	uint8_t whole = widths [ slot ] ? widths [ slot ] : 2;

	if ( real16_is_segment ( reg ) )
		size = 2;

	if ( slot < 4 && split [ slot ] ) {

		if ( analysis::real_high ( reg ) )
			return read_slot ( real16_high_slot + slot );

		if ( size == 1 )
			return read_slot ( slot );

		int32_t low = b->cast ( read_slot ( slot ), size, UNSIGNED );
		int32_t high = b->cast ( read_slot ( real16_high_slot + slot ), size, UNSIGNED );

		return real16_fold ( *b, b->binary ( op::OR, low, b->binary ( op::SHL, high, b->constant ( 8, size ), size ), size ) );

	}

	int32_t value = read_slot ( slot );
	uint64_t known_mask = 0;
	uint64_t known_value = 0;
	uint64_t wanted = analysis::real_high ( reg ) ? 0xFF00ull : ( size >= 8 ? ~0ull : ( ( 1ull << ( size * 8 ) ) - 1 ) );

	real16_known ( *b, value, 0, known_mask, known_value );

	if ( ( known_mask & wanted ) == wanted )
		return b->constant ( static_cast < int64_t > ( ( known_value & wanted ) >> ( analysis::real_high ( reg ) ? 8 : 0 ) ), size );

	if ( analysis::real_high ( reg ) )
		return b->cast ( b->binary ( op::SHR, value, b->constant ( 8, whole ), whole, UNSIGNED ), 1, 0 );

	if ( size < whole )
		return b->cast ( value, size, 0 );

	return value;

}

void decompiler::real16_machine::write_reg ( uint8_t reg, int32_t value ) {

	int32_t slot = real16_slot ( reg );

	if ( slot < 0 || value < 0 )
		return;

	uint8_t size = real16_is_segment ( reg ) ? 2 : x86::register_size ( reg );
	uint8_t whole = widths [ slot ] ? widths [ slot ] : 2;

	if ( b->exprs [ static_cast < size_t > ( value ) ].size != size )
		value = b->cast ( value, size, 0 );

	if ( slot < 4 && split [ slot ] ) {

		if ( analysis::real_high ( reg ) ) {

			regs [ real16_high_slot + slot ] = value;

			return;

		}

		regs [ slot ] = b->cast ( value, 1, 0 );

		if ( size > 1 ) {

			const expr& held = b->exprs [ static_cast < size_t > ( value ) ];

			if ( held.kind == op::CONST )
				regs [ real16_high_slot + slot ] = b->constant ( ( held.value >> 8 ) & 0xFF, 1 );
			else
				regs [ real16_high_slot + slot ] = b->cast ( b->binary ( op::SHR, value, b->constant ( 8, size ), size, UNSIGNED ), 1, 0 );

		}

		return;

	}

	if ( size >= whole ) {

		regs [ slot ] = b->exprs [ static_cast < size_t > ( value ) ].size == whole ? value : b->cast ( value, whole, 0 );

		return;

	}

	int32_t old = read_slot ( slot );
	int32_t widened = b->cast ( value, whole, UNSIGNED );
	int64_t keep = 0;

	if ( analysis::real_high ( reg ) ) {

		widened = b->binary ( op::SHL, b->binary ( op::AND, widened, b->constant ( 0xFF, whole ), whole ), b->constant ( 8, whole ), whole );
		keep = whole == 4 ? 0xFFFF00FFll : 0x00FF;

	} else {

		int64_t mask = size == 1 ? 0xFF : 0xFFFF;

		widened = b->binary ( op::AND, widened, b->constant ( mask, whole ), whole );
		keep = whole == 4 ? ( 0xFFFFFFFFll & ~mask ) : ( 0xFFFF & ~mask );

	}

	regs [ slot ] = real16_fold ( *b, b->binary ( op::OR, b->binary ( op::AND, old, b->constant ( keep, whole ), whole ), widened, whole ) );

}

void decompiler::real16_machine::assign_now ( int32_t slot, int32_t value ) {

	int32_t var = var_of ( slot );

	for ( int32_t other = 0; other < real16_slots; other++ ) {

		if ( other != slot && regs [ other ] >= 0 && b->references ( regs [ other ], var, -1 ) )
			materialize ( other );

	}

	regs [ slot ] = value;
	materialize ( slot );

}

void decompiler::real16_machine::assign_result ( uint8_t reg, int32_t value ) {

	int32_t slot = real16_slot ( reg );

	if ( slot < 0 )
		return;

	if ( !( slot < 4 && split [ slot ] ) && x86::register_size ( reg ) >= ( widths [ slot ] ? widths [ slot ] : 2 ) ) {

		assign_now ( slot, value );

		return;

	}

	flush ( );
	write_reg ( reg, spill ( value ) );

}

void decompiler::real16_machine::materialize ( int32_t slot ) {

	if ( regs [ slot ] < 0 )
		return;

	int32_t var = var_of ( slot );
	int32_t source = regs [ slot ];
	const expr value = b->exprs [ static_cast < size_t > ( source ) ];

	regs [ slot ] = -1;

	if ( value.kind == op::VAR && value.value == var )
		return;

	for ( int32_t other = 0; other < real16_slots; other++ ) {

		if ( other == slot || regs [ other ] < 0 || !b->references ( regs [ other ], var, -1 ) )
			continue;

		int32_t pending = regs [ other ];
		bool cycle = b->references ( source, var_of ( other ), -1 );

		if ( cycle ) {

			variable& made = b->vars.emplace ( );
			int32_t temp = b->vars.count ( ) - 1;

			made.kind = var_kind::REGISTER;
			made.family = -1;
			made.size = b->exprs [ static_cast < size_t > ( pending ) ].size;
			made.assigned = true;
			emit ( stmt::ASSIGN, b->make ( op::VAR, made.size, -1, -1, temp ), pending );
			regs [ other ] = b->var_expr ( temp, 0 );

		} else
			materialize ( other );

	}

	int32_t replacement = b->make ( op::VAR, b->vars [ static_cast < size_t > ( var ) ].size, -1, -1, var );
	base::list < int32_t > later;

	for ( real16_push& item : pushes ) {

		if ( item.value < 0 ) {

			later.push ( -1 );

			continue;

		}

		const expr& held = b->exprs [ static_cast < size_t > ( item.value ) ];

		if ( held.kind == op::VAR && held.value == var && item.family == slot ) {

			later.push ( -1 );

			continue;

		}

		bool stale = false;
		int32_t changed = rewrite ( item.value, source, var, replacement, stale, 0 );

		if ( stale ) {

			item.value = spill ( item.value );
			item.family = -1;
			later.push ( -1 );

		} else
			later.push ( changed );

	}

	int32_t flags [ 2 ] = { flag_a, flag_b };
	int32_t flag_later [ 2 ] = { -1, -1 };

	for ( int32_t k = 0; k < 2; k++ ) {

		if ( flags [ k ] < 0 )
			continue;

		bool stale = false;
		int32_t changed = rewrite ( flags [ k ], source, var, replacement, stale, 0 );

		if ( !stale ) {

			flag_later [ k ] = changed;

			continue;

		}

		if ( k == 0 )
			flag_a = spill ( flag_a );
		else
			flag_b = spill ( flag_b );

	}

	b->vars [ static_cast < size_t > ( var ) ].assigned = true;
	b->vars [ static_cast < size_t > ( var ) ].uses++;
	assigned |= 1u << slot;
	emit ( stmt::ASSIGN, b->make ( op::VAR, b->vars [ static_cast < size_t > ( var ) ].size, -1, -1, var ), source );

	for ( int32_t i = 0; i < pushes.count ( ) && i < later.count ( ); i++ ) {

		if ( later [ static_cast < size_t > ( i ) ] >= 0 )
			pushes [ static_cast < size_t > ( i ) ].value = later [ static_cast < size_t > ( i ) ];

	}

	if ( flag_later [ 0 ] >= 0 )
		flag_a = flag_later [ 0 ];

	if ( flag_later [ 1 ] >= 0 )
		flag_b = flag_later [ 1 ];

}

int32_t decompiler::real16_machine::rewrite ( int32_t e, int32_t source, int32_t var, int32_t replacement, bool& stale, int32_t depth ) {

	if ( e < 0 || depth > 48 )
		return e;

	if ( e == source || b->same ( e, source ) )
		return replacement;

	const expr item = b->exprs [ static_cast < size_t > ( e ) ];

	if ( item.kind == op::VAR ) {

		if ( item.value == var )
			stale = true;

		return e;

	}

	if ( item.arg_count ) {

		bool moved = false;
		base::list < int32_t > list;

		for ( int32_t i = 0; i < item.arg_count; i++ ) {

			int32_t old = b->args [ static_cast < size_t > ( item.first_arg + i ) ];
			int32_t made = rewrite ( old, source, var, replacement, stale, depth + 1 );

			list.push ( made );
			moved = moved || made != old;

		}

		if ( !moved )
			return e;

		int32_t copy = b->make ( item.kind, item.size, item.a, item.b, item.value, item.bits );

		b->exprs [ static_cast < size_t > ( copy ) ].c = item.c;
		b->exprs [ static_cast < size_t > ( copy ) ].first_arg = b->args.count ( );
		b->exprs [ static_cast < size_t > ( copy ) ].arg_count = item.arg_count;

		for ( int32_t made : list )
			b->args.push ( made );

		b->deepen ( copy );

		return copy;

	}

	int32_t left = rewrite ( item.a, source, var, replacement, stale, depth + 1 );
	int32_t right = rewrite ( item.b, source, var, replacement, stale, depth + 1 );
	int32_t third = rewrite ( item.c, source, var, replacement, stale, depth + 1 );

	if ( left == item.a && right == item.b && third == item.c )
		return e;

	int32_t copy = b->make ( item.kind, item.size, left, right, item.value, item.bits );

	b->exprs [ static_cast < size_t > ( copy ) ].c = third;
	b->deepen ( copy );

	return copy;

}

int32_t decompiler::real16_machine::spill ( int32_t value ) {

	variable& made = b->vars.emplace ( );
	int32_t temp = b->vars.count ( ) - 1;

	made.kind = var_kind::REGISTER;
	made.family = -1;
	made.size = b->exprs [ static_cast < size_t > ( value ) ].size;
	made.assigned = true;
	emit ( stmt::ASSIGN, b->make ( op::VAR, made.size, -1, -1, temp ), value );

	return b->var_expr ( temp, 0 );

}

void decompiler::real16_machine::flush ( ) {

	for ( int32_t slot = 0; slot < real16_slots; slot++ )
		materialize ( slot );

}

void decompiler::real16_machine::flush_loads ( ) {

	for ( int32_t slot = 0; slot < real16_slots; slot++ ) {

		if ( regs [ slot ] >= 0 && b->contains_load ( regs [ slot ] ) )
			materialize ( slot );

	}

}

int32_t decompiler::real16_machine::stack_var ( int64_t offset, uint8_t size ) {

	for ( int32_t i = 0; i < b->vars.count ( ); i++ ) {

		variable& item = b->vars [ static_cast < size_t > ( i ) ];

		if ( ( item.kind == var_kind::STACK || item.kind == var_kind::PARAMETER ) && item.family < 0 && item.offset == offset ) {

			if ( size > item.size )
				item.size = size;

			return i;

		}

	}

	variable& item = b->vars.emplace ( );

	item.kind = var_kind::STACK;
	item.offset = offset;
	item.size = size;

	return b->vars.count ( ) - 1;

}

bool decompiler::real16_machine::segment_value ( uint8_t segment, uint16_t& value ) {

	int32_t slot = real16_slot ( segment );

	if ( slot < 0 )
		return false;

	if ( regs [ slot ] >= 0 ) {

		const expr& held = b->exprs [ static_cast < size_t > ( regs [ slot ] ) ];

		if ( held.kind != op::CONST )
			return false;

		value = static_cast < uint16_t > ( held.value );

		return true;

	}

	if ( segment == x86::CS ) {

		value = static_cast < uint16_t > ( analysis::real_cs_base ( *b->db, now ) >> 4 );

		return true;

	}

	const analysis::real_regs* state = analysis::real_regs_at ( *b->db, now );

	return state && analysis::real_segment_value ( *state, segment, value );

}

int32_t decompiler::real16_machine::segment_expr ( uint8_t segment ) {

	uint16_t value = 0;

	if ( segment_value ( segment, value ) )
		return b->constant ( value, 2 );

	return read_reg ( segment );

}

int32_t decompiler::real16_machine::far_pointer ( uint8_t segment, int32_t offset ) {

	return intrinsic ( R16_MK_FP, 4, segment_expr ( segment ), offset );

}

int32_t decompiler::real16_machine::pointer_to ( uint8_t segment, int32_t offset ) {

	uint16_t value = 0;
	const expr& held = b->exprs [ static_cast < size_t > ( offset ) ];

	if ( held.kind == op::CONST && segment_value ( segment, value ) ) {

		int32_t made = b->constant ( static_cast < int64_t > ( value ) * 16 + ( held.value & 0xFFFF ), 4 );

		b->exprs [ static_cast < size_t > ( made ) ].bits |= POINTER;

		return made;

	}

	return far_pointer ( segment, offset );

}

int32_t decompiler::real16_machine::offset_expr ( const x86::operand& m ) {

	bool wide = ( m.base >= x86::EAX && m.base <= x86::EDI ) || ( m.index >= x86::EAX && m.index <= x86::EDI );
	uint8_t size = wide ? 4 : 2;
	int32_t sum = -1;

	if ( m.base != x86::NONE )
		sum = read_reg ( m.base );

	if ( m.index != x86::NONE ) {

		int32_t index = read_reg ( m.index );

		if ( m.scale > 1 )
			index = b->binary ( op::MUL, index, b->constant ( m.scale, size ), size );

		sum = sum < 0 ? index : b->binary ( op::ADD, sum, index, size );

	}

	int64_t displacement = wide ? static_cast < int64_t > ( static_cast < int32_t > ( m.value ) ) : static_cast < int64_t > ( static_cast < int16_t > ( m.value ) );

	if ( sum < 0 )
		return b->constant ( m.value & ( wide ? 0xFFFFFFFFll : 0xFFFFll ), size );

	if ( displacement )
		sum = b->binary ( op::ADD, sum, b->constant ( displacement, size ), size );

	return sum;

}

bool decompiler::real16_machine::stack_slot ( const x86::instruction& ins, const x86::operand& m, int64_t& slot ) {

	if ( m.type != x86::kind::MEM || m.index != x86::NONE )
		return false;

	uint8_t segment = analysis::real_segment_of ( ins, m );

	if ( segment != x86::SS )
		return false;

	int64_t displacement = static_cast < int64_t > ( static_cast < int16_t > ( m.value ) );

	if ( ( m.base == x86::BP || m.base == x86::EBP ) && bp_known && regs [ 5 ] < 0 ) {

		slot = bp_delta + displacement;

		return true;

	}

	if ( m.base == x86::SP || m.base == x86::ESP ) {

		slot = delta + displacement;

		return true;

	}

	return false;

}

int32_t decompiler::real16_machine::address_of ( const x86::instruction& ins, const x86::operand& m ) {

	uint8_t segment = analysis::real_segment_of ( ins, m );
	int32_t offset = offset_expr ( m );

	return pointer_to ( segment, offset );

}

int32_t decompiler::real16_machine::read_memory ( const x86::instruction& ins, const x86::operand& m, uint8_t size ) {

	int64_t slot = 0;

	if ( stack_slot ( ins, m, slot ) ) {

		int32_t var = stack_var ( slot, size );

		return b->var_expr ( var, size );

	}

	int32_t address = address_of ( ins, m );
	const expr& where = b->exprs [ static_cast < size_t > ( address ) ];

	if ( where.kind == op::CONST && ( where.bits & POINTER ) )
		return b->make ( op::GLOBAL, size, -1, -1, where.value );

	return b->make ( op::LOAD, size, address );

}

void decompiler::real16_machine::write_memory ( const x86::instruction& ins, const x86::operand& m, uint8_t size, int32_t value ) {

	int64_t slot = 0;

	if ( b->exprs [ static_cast < size_t > ( value ) ].size != size )
		value = b->cast ( value, size, 0 );

	if ( stack_slot ( ins, m, slot ) ) {

		int32_t var = stack_var ( slot, size );

		for ( int32_t other = 0; other < real16_slots; other++ ) {

			if ( regs [ other ] >= 0 && b->references ( regs [ other ], var, -1 ) )
				materialize ( other );

		}

		b->vars [ static_cast < size_t > ( var ) ].assigned = true;
		emit ( stmt::ASSIGN, b->make ( op::VAR, b->vars [ static_cast < size_t > ( var ) ].size, -1, -1, var ), b->vars [ static_cast < size_t > ( var ) ].size == size ? value : b->cast ( value, b->vars [ static_cast < size_t > ( var ) ].size, 0 ) );

		return;

	}

	int32_t address = address_of ( ins, m );

	flush_loads ( );

	const expr& where = b->exprs [ static_cast < size_t > ( address ) ];

	if ( where.kind == op::CONST && ( where.bits & POINTER ) ) {

		emit ( stmt::ASSIGN, b->make ( op::GLOBAL, size, -1, -1, where.value ), value );

		return;

	}

	emit ( stmt::STORE, b->make ( op::LOAD, size, address ), value );

}

int32_t decompiler::real16_machine::read ( const x86::instruction& ins, int32_t index ) {

	const x86::operand& item = ins.operands [ index ];

	switch ( item.type ) {

		case x86::kind::REG:
			return read_reg ( item.reg );

		case x86::kind::MEM:
			return read_memory ( ins, item, item.size ? item.size : 2 );

		case x86::kind::IMM:
			return b->constant ( item.value, item.size ? item.size : 2 );

		default:
			return b->constant ( item.value, 2 );

	}

}

void decompiler::real16_machine::write ( const x86::instruction& ins, int32_t index, int32_t value ) {

	const x86::operand& item = ins.operands [ index ];

	if ( item.type == x86::kind::REG ) {

		if ( item.reg == x86::SP || item.reg == x86::ESP ) {

			const expr& held = b->exprs [ static_cast < size_t > ( value ) ];

			if ( held.kind == op::VAR && held.value == b->family_var [ 5 ] && bp_known ) {

				delta = bp_delta;
				drop_below ( delta );

			}

			return;

		}

		write_reg ( item.reg, value );

	} else if ( item.type == x86::kind::MEM )
		write_memory ( ins, item, item.size ? item.size : 2, value );

}

int32_t decompiler::real16_machine::intrinsic ( int32_t id, uint8_t size, int32_t a, int32_t c, int32_t d, int32_t e ) {

	int32_t made = b->make ( op::INTRINSIC, size, -1, -1, id );
	int32_t first = b->args.count ( );
	int32_t count = 0;
	const int32_t list [ 4 ] = { a, c, d, e };

	for ( int32_t item : list ) {

		if ( item < 0 )
			continue;

		b->args.push ( item );
		count++;

	}

	b->exprs [ static_cast < size_t > ( made ) ].first_arg = first;
	b->exprs [ static_cast < size_t > ( made ) ].arg_count = count;
	b->deepen ( made );

	return made;

}

void decompiler::real16_machine::set_flags ( int32_t kind, int32_t a, int32_t c, uint8_t size ) {

	flag_kind = kind;
	flag_a = a;
	flag_b = c;
	flag_size = size;

}

int32_t decompiler::real16_machine::condition ( int32_t code ) {

	uint8_t size = flag_size;
	int32_t zero = b->constant ( 0, size );

	if ( flag_kind == R16F_COMPARE && flag_a >= 0 && flag_b >= 0 ) {

		switch ( code ) {

			case 2:
				return b->make ( op::LT, 1, flag_a, flag_b, 0, UNSIGNED );

			case 3:
				return b->make ( op::GE, 1, flag_a, flag_b, 0, UNSIGNED );

			case 4:
				return b->make ( op::EQ, 1, flag_a, flag_b );

			case 5:
				return b->make ( op::NE, 1, flag_a, flag_b );

			case 6:
				return b->make ( op::LE, 1, flag_a, flag_b, 0, UNSIGNED );

			case 7:
				return b->make ( op::GT, 1, flag_a, flag_b, 0, UNSIGNED );

			case 8:
				return b->make ( op::LT, 1, b->binary ( op::SUB, flag_a, flag_b, size ), zero, 0, SIGNED );

			case 9:
				return b->make ( op::GE, 1, b->binary ( op::SUB, flag_a, flag_b, size ), zero, 0, SIGNED );

			case 12:
				return b->make ( op::LT, 1, flag_a, flag_b, 0, SIGNED );

			case 13:
				return b->make ( op::GE, 1, flag_a, flag_b, 0, SIGNED );

			case 14:
				return b->make ( op::LE, 1, flag_a, flag_b, 0, SIGNED );

			case 15:
				return b->make ( op::GT, 1, flag_a, flag_b, 0, SIGNED );

			default:
				break;

		}

	}

	if ( ( flag_kind == R16F_TEST || flag_kind == R16F_RESULT ) && flag_a >= 0 ) {

		int32_t subject = flag_a;

		if ( flag_kind == R16F_TEST && flag_b >= 0 && !b->same ( flag_a, flag_b ) )
			subject = b->binary ( op::AND, flag_a, flag_b, size );

		switch ( code ) {

			case 2:
				return b->constant ( 0, 1 );

			case 3:
				return b->constant ( 1, 1 );

			case 4:
			case 6:
				return b->make ( op::EQ, 1, subject, zero );

			case 5:
			case 7:
				return b->make ( op::NE, 1, subject, zero );

			case 8:
			case 12:
				return b->make ( op::LT, 1, subject, zero, 0, SIGNED );

			case 9:
			case 13:
				return b->make ( op::GE, 1, subject, zero, 0, SIGNED );

			case 14:
				return b->make ( op::LE, 1, subject, zero, 0, SIGNED );

			case 15:
				return b->make ( op::GT, 1, subject, zero, 0, SIGNED );

			default:
				break;

		}

	}

	return b->make ( op::NE, 1, intrinsic ( R16_FLAGS, 2, b->constant ( code, 1 ) ), b->constant ( 0, 2 ) );

}

void decompiler::real16_machine::push ( int32_t value, int32_t family, bool segment ) {

	delta -= 2;

	real16_push& item = pushes.emplace ( );

	item.value = value;
	item.offset = delta;
	item.family = family;
	item.segment = segment;

}

int32_t decompiler::real16_machine::stack_value ( int64_t offset ) {

	for ( int32_t i = pushes.count ( ) - 1; i >= 0; i-- ) {

		const real16_push& item = pushes [ static_cast < size_t > ( i ) ];

		if ( item.offset != offset )
			continue;

		if ( item.value >= 0 )
			return item.value;

		if ( item.family >= 0 )
			return read_reg ( static_cast < uint8_t > ( item.family < 8 ? x86::AX + item.family : x86::ES + item.family - 8 ) );

		break;

	}

	return b->var_expr ( stack_var ( offset, 2 ), 0 );

}

void decompiler::real16_machine::drop_below ( int64_t offset ) {

	while ( !pushes.empty ( ) && pushes.back ( ).offset < offset )
		pushes.pop ( );

}

int32_t decompiler::real16_machine::pop ( int32_t family ) {

	int64_t at = delta;
	int32_t result = -2;

	if ( skip_pops > 0 ) {

		skip_pops--;
		delta += 2;
		drop_below ( delta );

		return -2;

	}

	if ( !pushes.empty ( ) && pushes.back ( ).offset == at ) {

		real16_push item = pushes.back ( );

		pushes.pop ( );

		bool unchanged = family >= 0 && regs [ family ] < 0 && !( family < 4 && split [ family ] && regs [ real16_high_slot + family ] >= 0 );

		if ( item.family >= 0 && item.family == family && unchanged )
			result = -2;
		else if ( item.value >= 0 )
			result = item.value;
		else if ( item.family >= 0 )
			result = read_reg ( static_cast < uint8_t > ( item.family < 8 ? x86::AX + item.family : x86::ES + item.family - 8 ) );
		else
			result = b->var_expr ( stack_var ( at, 2 ), 0 );

	} else
		result = b->var_expr ( stack_var ( at, 2 ), 0 );

	delta += 2;
	drop_below ( delta );

	return result;

}

int32_t decompiler::real16_machine::call ( const x86::instruction& ins, uint64_t target, int32_t callee, int32_t count, bool pascal ) {

	flush_loads ( );

	base::list < int32_t > slots;

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t offset = delta + 2 * i;
		bool segment = false;
		int32_t value = -1;

		for ( int32_t k = pushes.count ( ) - 1; k >= 0; k-- ) {

			if ( pushes [ static_cast < size_t > ( k ) ].offset == offset ) {

				segment = pushes [ static_cast < size_t > ( k ) ].segment;

				break;

			}

		}

		value = stack_value ( offset );

		if ( segment && !slots.empty ( ) ) {

			int32_t low = slots.back ( );
			const expr& high_part = b->exprs [ static_cast < size_t > ( value ) ];
			const expr& low_part = b->exprs [ static_cast < size_t > ( low ) ];

			if ( high_part.kind == op::CONST && low_part.kind == op::CONST ) {

				int32_t linear = b->constant ( ( high_part.value & 0xFFFF ) * 16 + ( low_part.value & 0xFFFF ), 4 );

				b->exprs [ static_cast < size_t > ( linear ) ].bits |= POINTER;
				slots.back ( ) = linear;

				continue;

			}

			slots.back ( ) = intrinsic ( R16_MK_FP, 4, value, low );

			continue;

		}

		slots.push ( value );

	}

	flush ( );

	int32_t made = b->make ( op::CALL, 2, callee, -1, static_cast < int64_t > ( target ) );
	int32_t first = b->args.count ( );

	for ( int32_t i = 0; i < slots.count ( ); i++ )
		b->args.push ( slots [ static_cast < size_t > ( pascal ? slots.count ( ) - 1 - i : i ) ] );

	b->exprs [ static_cast < size_t > ( made ) ].first_arg = first;
	b->exprs [ static_cast < size_t > ( made ) ].arg_count = slots.count ( );
	b->deepen ( made );

	return made;

}

void decompiler::real16_machine::interrupt ( uint8_t vector, int32_t function, bool result_used ) {

	int32_t id = real16_service_id ( vector, function );
	const real16_shape* shape = id >= 0 ? real16_find_shape ( vector, function ) : nullptr;
	int32_t list [ 4 ] = { -1, -1, -1, -1 };
	int32_t used = 0;
	uint8_t result = R16_AX;

	flush_loads ( );

	if ( id < 0 ) {

		id = R16_INT;
		list [ used++ ] = b->constant ( vector, 1 );
		list [ used++ ] = read_reg ( x86::AX );

	} else if ( shape ) {

		if ( shape->segment )
			list [ used++ ] = pointer_to ( shape->segment, read_reg ( shape->offset ) );

		for ( int32_t i = 0; i < 4 && used < 4; i++ ) {

			if ( shape->inputs [ i ] )
				list [ used++ ] = read_reg ( shape->inputs [ i ] );

		}

		result = shape->result;

	} else {

		const analysis::real_pointer_arg* pointer = nullptr;

		for ( int32_t i = 0; i < analysis::real_pointer_arg_count; i++ ) {

			if ( analysis::real_pointer_args [ i ].vector == vector && analysis::real_pointer_args [ i ].function == function )
				pointer = &analysis::real_pointer_args [ i ];

		}

		if ( pointer )
			list [ used++ ] = pointer_to ( pointer->segment, read_reg ( pointer->offset ) );

		result = R16_NONE;

	}

	int32_t made = intrinsic ( id, result == R16_AL ? 1 : 2, list [ 0 ], list [ 1 ], list [ 2 ], list [ 3 ] );

	if ( result == R16_NONE || !result_used || !analysis::interrupt_returns ( vector, function ) ) {

		flush ( );
		emit ( stmt::EXPR, -1, made );

		return;

	}

	assign_result ( result == R16_AL ? x86::AL : x86::AX, made );

}

void decompiler::real16_machine::string_op ( const x86::instruction& ins ) {

	bool repeat = ( ins.prefixes & ( x86::REP | x86::REPNE ) ) != 0;
	bool word = ins.name == mnemonic::movsw || ins.name == mnemonic::stosw || ins.name == mnemonic::lodsw || ins.name == mnemonic::scasw || ins.name == mnemonic::cmpsw;
	uint8_t size = word ? 2 : 1;
	uint8_t source_segment = ins.segment ? ins.segment : x86::DS;
	int32_t step = b->constant ( size, 2 );

	if ( repeat ) {

		flush_loads ( );

		int32_t target = far_pointer ( x86::ES, read_reg ( x86::DI ) );
		int32_t source = far_pointer ( source_segment, read_reg ( x86::SI ) );
		int32_t count = read_reg ( x86::CX );
		int32_t made = -1;

		switch ( ins.name ) {

			case mnemonic::movsb:
				made = intrinsic ( R16_MEMCPY, 4, target, source, count );
				break;

			case mnemonic::movsw:
				made = intrinsic ( R16_MOVSW, 4, target, source, count );
				break;

			case mnemonic::stosb:
				made = intrinsic ( R16_MEMSET, 4, target, read_reg ( x86::AL ), count );
				break;

			case mnemonic::stosw:
				made = intrinsic ( R16_STOSW, 4, target, read_reg ( x86::AX ), count );
				break;

			case mnemonic::scasb:
				made = intrinsic ( R16_SCASB, 2, target, read_reg ( x86::AL ), count );
				break;

			case mnemonic::scasw:
				made = intrinsic ( R16_SCASW, 2, target, read_reg ( x86::AX ), count );
				break;

			case mnemonic::cmpsb:
				made = intrinsic ( R16_CMPSB, 2, target, source, count );
				break;

			case mnemonic::cmpsw:
				made = intrinsic ( R16_CMPSW, 2, target, source, count );
				break;

			default:
				unhandled ( ins );
				return;

		}

		bool scan = ins.name == mnemonic::scasb || ins.name == mnemonic::scasw || ins.name == mnemonic::cmpsb || ins.name == mnemonic::cmpsw;

		if ( scan ) {

			flush ( );
			assign_result ( x86::CX, made );
			set_flags ( R16F_RESULT, read_reg ( x86::CX ), -1, 2 );

			return;

		}

		flush ( );
		emit ( stmt::EXPR, -1, made );

		int32_t moved = b->binary ( op::MUL, read_reg ( x86::CX ), step, 2 );

		if ( ins.name != mnemonic::stosb && ins.name != mnemonic::stosw )
			regs [ 6 ] = b->binary ( op::ADD, read_reg ( x86::SI ), moved, 2 );

		regs [ 7 ] = b->binary ( op::ADD, read_reg ( x86::DI ), moved, 2 );
		write_reg ( x86::CX, b->constant ( 0, 2 ) );

		return;

	}

	int32_t source_place = far_pointer ( source_segment, read_reg ( x86::SI ) );
	int32_t target_place = far_pointer ( x86::ES, read_reg ( x86::DI ) );
	bool uses_source = ins.name == mnemonic::movsb || ins.name == mnemonic::movsw || ins.name == mnemonic::lodsb || ins.name == mnemonic::lodsw || ins.name == mnemonic::cmpsb || ins.name == mnemonic::cmpsw;
	bool uses_target = ins.name == mnemonic::movsb || ins.name == mnemonic::movsw || ins.name == mnemonic::stosb || ins.name == mnemonic::stosw || ins.name == mnemonic::scasb || ins.name == mnemonic::scasw || ins.name == mnemonic::cmpsb || ins.name == mnemonic::cmpsw;

	switch ( ins.name ) {

		case mnemonic::lodsb:
		case mnemonic::lodsw:
			write_reg ( word ? x86::AX : x86::AL, b->make ( op::LOAD, size, source_place ) );
			break;

		case mnemonic::stosb:
		case mnemonic::stosw:
			flush_loads ( );
			emit ( stmt::STORE, b->make ( op::LOAD, size, target_place ), read_reg ( word ? x86::AX : x86::AL ) );
			break;

		case mnemonic::movsb:
		case mnemonic::movsw:
			flush_loads ( );
			emit ( stmt::STORE, b->make ( op::LOAD, size, target_place ), b->make ( op::LOAD, size, source_place ) );
			break;

		case mnemonic::scasb:
		case mnemonic::scasw:
			set_flags ( R16F_COMPARE, read_reg ( word ? x86::AX : x86::AL ), b->make ( op::LOAD, size, target_place ), size );
			break;

		case mnemonic::cmpsb:
		case mnemonic::cmpsw:
			set_flags ( R16F_COMPARE, b->make ( op::LOAD, size, source_place ), b->make ( op::LOAD, size, target_place ), size );
			break;

		default:
			unhandled ( ins );
			return;

	}

	if ( uses_source )
		regs [ 6 ] = b->binary ( op::ADD, read_reg ( x86::SI ), step, 2 );

	if ( uses_target )
		regs [ 7 ] = b->binary ( op::ADD, read_reg ( x86::DI ), step, 2 );

}

void decompiler::real16_machine::unhandled ( const x86::instruction& ins ) {

	wchar_t text [ 200 ];
	namer_bridge names_bridge;

	names_bridge.target = b->names;
	flush ( );
	x86::format_text ( ins, text, 200, &names_bridge, 0 );
	b->asm_text.push ( base::text ( text ) );
	emit ( stmt::ASM, b->asm_text.count ( ) - 1, -1 );

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const x86::operand& item = ins.operands [ i ];

		if ( item.type == x86::kind::REG && ( item.access & x86::WRITE ) && real16_slot ( item.reg ) >= 0 )
			var_of ( real16_slot ( item.reg ) );

	}

	flag_kind = R16F_NONE;

}

void decompiler::real16_machine::step ( const x86::instruction& ins, bool result_used, int32_t arg_count, bool callee_pascal ) {

	const x86::operand& first = ins.operands [ 0 ];
	const x86::operand& second = ins.operands [ 1 ];
	uint8_t size = first.size ? first.size : 2;

	now = ins.address;

	switch ( ins.name ) {

		case mnemonic::nop:
		case mnemonic::cld:
		case mnemonic::clc:
		case mnemonic::stc:
		case mnemonic::cmc:
		case mnemonic::fwait:
			return;

		case mnemonic::mov:
		case mnemonic::movzx:
		case mnemonic::movsx: {

			int32_t value = read ( ins, 1 );

			if ( ins.name != mnemonic::mov )
				value = b->cast ( value, size, ins.name == mnemonic::movsx ? SIGNED : UNSIGNED );

			write ( ins, 0, value );

			if ( first.type == x86::kind::REG && first.reg == x86::BP && second.type == x86::kind::REG && ( second.reg == x86::SP || second.reg == x86::ESP ) ) {

				bp_known = true;
				bp_delta = delta;
				regs [ 5 ] = -1;

			}

			return;

		}

		case mnemonic::lea: {

			int64_t slot = 0;

			if ( stack_slot ( ins, second, slot ) ) {

				int32_t var = stack_var ( slot, 1 );

				write ( ins, 0, b->make ( op::ADDRESS, 2, -1, -1, var ) );

				return;

			}

			write ( ins, 0, offset_expr ( second ) );

			return;

		}

		case mnemonic::xchg: {

			if ( first.type == x86::kind::REG && second.type == x86::kind::REG && first.reg == second.reg )
				return;

			int32_t left = read ( ins, 0 );
			int32_t right = read ( ins, 1 );

			write ( ins, 0, right );
			write ( ins, 1, left );

			return;

		}

		case mnemonic::add:
		case mnemonic::sub:
		case mnemonic::and_:
		case mnemonic::or_:
		case mnemonic::xor_:
		case mnemonic::adc:
		case mnemonic::sbb: {

			if ( first.type == x86::kind::REG && ( first.reg == x86::SP || first.reg == x86::ESP ) && second.type == x86::kind::IMM ) {

				int64_t amount = static_cast < int64_t > ( static_cast < int16_t > ( second.value ) );

				delta += ins.name == mnemonic::add ? amount : -amount;
				drop_below ( delta );

				return;

			}

			int32_t left = read ( ins, 0 );
			int32_t right = read ( ins, 1 );
			bool same_reg = first.type == x86::kind::REG && second.type == x86::kind::REG && first.reg == second.reg;

			if ( same_reg && ( ins.name == mnemonic::xor_ || ins.name == mnemonic::sub ) ) {

				write ( ins, 0, b->constant ( 0, size ) );
				set_flags ( R16F_RESULT, b->constant ( 0, size ), -1, size );

				return;

			}

			if ( same_reg && ( ins.name == mnemonic::or_ || ins.name == mnemonic::and_ ) ) {

				set_flags ( R16F_TEST, left, left, size );

				return;

			}

			op kind = ins.name == mnemonic::add || ins.name == mnemonic::adc ? op::ADD : ( ins.name == mnemonic::sub || ins.name == mnemonic::sbb ? op::SUB : ( ins.name == mnemonic::and_ ? op::AND : ( ins.name == mnemonic::or_ ? op::OR : op::XOR ) ) );
			int32_t result = b->binary ( kind, left, right, size );

			if ( ins.name == mnemonic::adc || ins.name == mnemonic::sbb )
				result = b->binary ( kind, result, intrinsic ( R16_CARRY, size ), size );

			write ( ins, 0, result );

			if ( kind == op::SUB && ins.name == mnemonic::sub )
				set_flags ( R16F_COMPARE, left, right, size );
			else
				set_flags ( R16F_RESULT, result, -1, size );

			return;

		}

		case mnemonic::cmp:
			set_flags ( R16F_COMPARE, read ( ins, 0 ), read ( ins, 1 ), size );
			return;

		case mnemonic::test:
			set_flags ( R16F_TEST, read ( ins, 0 ), read ( ins, 1 ), size );
			return;

		case mnemonic::not_:
			write ( ins, 0, b->make ( op::NOT, size, read ( ins, 0 ) ) );
			return;

		case mnemonic::neg: {

			int32_t result = b->make ( op::NEG, size, read ( ins, 0 ) );

			write ( ins, 0, result );
			set_flags ( R16F_RESULT, result, -1, size );

			return;

		}

		case mnemonic::inc:
		case mnemonic::dec: {

			int32_t result = b->binary ( ins.name == mnemonic::inc ? op::ADD : op::SUB, read ( ins, 0 ), b->constant ( 1, size ), size );

			write ( ins, 0, result );
			set_flags ( R16F_RESULT, result, -1, size );

			return;

		}

		case mnemonic::shl:
		case mnemonic::shr:
		case mnemonic::sar:
		case mnemonic::rol:
		case mnemonic::ror: {

			int32_t value = read ( ins, 0 );
			int32_t amount = ins.count > 1 ? b->cast ( read ( ins, 1 ), size, 0 ) : b->constant ( 1, size );
			int32_t result = -1;

			if ( ins.name == mnemonic::rol || ins.name == mnemonic::ror )
				result = intrinsic ( ins.name == mnemonic::rol ? R16_ROTL : R16_ROTR, size, value, amount );
			else
				result = b->binary ( ins.name == mnemonic::shl ? op::SHL : op::SHR, value, amount, size, ins.name == mnemonic::sar ? SIGNED : ( ins.name == mnemonic::shr ? UNSIGNED : 0 ) );

			write ( ins, 0, result );
			set_flags ( R16F_RESULT, result, -1, size );

			return;

		}

		case mnemonic::cbw:
			write_reg ( x86::AX, b->cast ( read_reg ( x86::AL ), 2, SIGNED ) );
			return;

		case mnemonic::cwd: {

			int32_t value = read_reg ( x86::AX );

			write_reg ( x86::DX, b->binary ( op::SHR, value, b->constant ( 15, 2 ), 2, SIGNED ) );

			return;

		}

		case mnemonic::mul:
		case mnemonic::imul: {

			bool sign = ins.name == mnemonic::imul;

			if ( ins.count >= 2 ) {

				int32_t left = ins.count == 3 ? read ( ins, 1 ) : read ( ins, 0 );
				int32_t right = ins.count == 3 ? read ( ins, 2 ) : read ( ins, 1 );

				write ( ins, 0, b->binary ( op::MUL, left, right, size, SIGNED ) );

				return;

			}

			int32_t source = read ( ins, 0 );

			if ( size == 1 ) {

				int32_t product = b->binary ( op::MUL, b->cast ( read_reg ( x86::AL ), 2, sign ? SIGNED : UNSIGNED ), b->cast ( source, 2, sign ? SIGNED : UNSIGNED ), 2, sign ? SIGNED : UNSIGNED );

				write_reg ( x86::AX, product );

				return;

			}

			int32_t product = b->binary ( op::MUL, b->cast ( read_reg ( x86::AX ), 4, sign ? SIGNED : UNSIGNED ), b->cast ( source, 4, sign ? SIGNED : UNSIGNED ), 4, sign ? SIGNED : UNSIGNED );

			write_reg ( x86::AX, b->cast ( product, 2, 0 ) );
			write_reg ( x86::DX, b->cast ( b->binary ( op::SHR, product, b->constant ( 16, 4 ), 4, UNSIGNED ), 2, 0 ) );

			return;

		}

		case mnemonic::div:
		case mnemonic::idiv: {

			uint8_t bits = ins.name == mnemonic::idiv ? SIGNED : UNSIGNED;
			int32_t divisor = read ( ins, 0 );

			if ( size == 1 ) {

				int32_t dividend = read_reg ( x86::AX );
				int32_t wide = b->cast ( divisor, 2, bits );
				int32_t quotient = b->make ( op::DIV, 2, dividend, wide, 0, bits );
				int32_t remainder = b->make ( op::MOD, 2, dividend, wide, 0, bits );

				write_reg ( x86::AX, b->binary ( op::OR, b->binary ( op::AND, quotient, b->constant ( 0xFF, 2 ), 2 ), b->binary ( op::SHL, b->binary ( op::AND, remainder, b->constant ( 0xFF, 2 ), 2 ), b->constant ( 8, 2 ), 2 ), 2 ) );

				return;

			}

			int32_t high = b->cast ( read_reg ( x86::DX ), 4, UNSIGNED );
			int32_t low = b->cast ( read_reg ( x86::AX ), 4, UNSIGNED );
			int32_t dividend = b->binary ( op::OR, b->binary ( op::SHL, high, b->constant ( 16, 4 ), 4 ), low, 4 );
			const expr& top = b->exprs [ static_cast < size_t > ( high ) ];

			if ( top.kind == op::CONST && top.value == 0 )
				dividend = low;

			int32_t wide = b->cast ( divisor, 4, bits );
			int32_t quotient = b->cast ( b->make ( op::DIV, 4, dividend, wide, 0, bits ), 2, 0 );
			int32_t remainder = b->cast ( b->make ( op::MOD, 4, dividend, wide, 0, bits ), 2, 0 );

			write_reg ( x86::AX, quotient );
			write_reg ( x86::DX, remainder );

			return;

		}

		case mnemonic::push: {

			if ( first.type == x86::kind::REG ) {

				int32_t slot = real16_slot ( first.reg );
				bool segment = real16_is_segment ( first.reg );
				int32_t value = segment ? segment_expr ( first.reg ) : read_reg ( first.reg );

				if ( slot >= 0 && regs [ slot ] < 0 && !( slot < 4 && split [ slot ] && regs [ real16_high_slot + slot ] >= 0 ) )
					push ( value, slot, segment );
				else
					push ( value, -1, segment );

				return;

			}

			push ( b->cast ( read ( ins, 0 ), 2, 0 ), -1, false );

			return;

		}

		case mnemonic::pop: {

			int32_t family = first.type == x86::kind::REG ? real16_slot ( first.reg ) : -1;
			int32_t value = pop ( family );

			if ( value == -2 ) {

				if ( first.type == x86::kind::REG && first.reg == x86::BP )
					bp_known = false;

				return;

			}

			write ( ins, 0, value );

			if ( first.type == x86::kind::REG && first.reg == x86::BP )
				bp_known = false;

			return;

		}

		case mnemonic::pusha:

			for ( int32_t i = 0; i < 8; i++ )
				push ( -1, i, false );

			return;

		case mnemonic::popa:

			for ( int32_t i = 0; i < 8; i++ ) {

				delta += 2;
				drop_below ( delta );

			}

			return;

		case mnemonic::pushf:
		case mnemonic::pushfd:
			push ( intrinsic ( R16_FLAGS, 2, b->constant ( 16, 1 ) ), -1, false );
			return;

		case mnemonic::popf:
		case mnemonic::popfd:
			delta += 2;
			drop_below ( delta );
			flag_kind = R16F_NONE;
			return;

		case mnemonic::les:
		case mnemonic::lds:
		case mnemonic::lss: {

			uint8_t segment = ins.name == mnemonic::les ? x86::ES : ( ins.name == mnemonic::lds ? x86::DS : x86::SS );
			x86::operand high = second;
			int32_t offset = read_memory ( ins, second, 2 );

			high.value += 2;

			int32_t selector = read_memory ( ins, high, 2 );

			write ( ins, 0, offset );
			write_reg ( segment, selector );

			return;

		}

		case mnemonic::leave:

			if ( bp_known ) {

				delta = bp_delta;
				drop_below ( delta );

			}

			pop ( 5 );
			bp_known = false;

			return;

		case mnemonic::enter:
			push ( -1, 5, false );
			bp_known = true;
			bp_delta = delta;
			delta -= static_cast < int64_t > ( first.value & 0xFFFF );
			return;

		case mnemonic::cli:
			flush ( );
			emit ( stmt::EXPR, -1, intrinsic ( R16_DISABLE, 2 ) );
			return;

		case mnemonic::sti:
			flush ( );
			emit ( stmt::EXPR, -1, intrinsic ( R16_ENABLE, 2 ) );
			return;

		case mnemonic::hlt:
			flush ( );
			emit ( stmt::EXPR, -1, intrinsic ( R16_HALT, 2 ) );
			return;

		case mnemonic::in: {

			int32_t port = b->cast ( read ( ins, 1 ), 2, UNSIGNED );

			flush ( );
			assign_result ( first.reg, intrinsic ( first.size == 1 ? R16_INBYTE : R16_INWORD, first.size == 1 ? 1 : 2, port ) );

			return;

		}

		case mnemonic::out: {

			int32_t port = b->cast ( read ( ins, 0 ), 2, UNSIGNED );
			int32_t value = read ( ins, 1 );

			flush ( );
			emit ( stmt::EXPR, -1, intrinsic ( second.size == 1 ? R16_OUTBYTE : R16_OUTWORD, 2, port, value ) );

			return;

		}

		case mnemonic::movsb:
		case mnemonic::movsw:
		case mnemonic::stosb:
		case mnemonic::stosw:
		case mnemonic::lodsb:
		case mnemonic::lodsw:
		case mnemonic::scasb:
		case mnemonic::scasw:
		case mnemonic::cmpsb:
		case mnemonic::cmpsw:
			string_op ( ins );
			return;

		case mnemonic::xlatb: {

			uint8_t segment = ins.segment ? ins.segment : x86::DS;
			int32_t offset = b->binary ( op::ADD, read_reg ( x86::BX ), b->cast ( read_reg ( x86::AL ), 2, UNSIGNED ), 2 );

			write_reg ( x86::AL, b->make ( op::LOAD, 1, far_pointer ( segment, offset ) ) );

			return;

		}

		case mnemonic::int_:
		case mnemonic::int3:
		case mnemonic::into: {

			uint8_t vector = ins.name == mnemonic::int3 ? 3 : ( ins.name == mnemonic::into ? 4 : static_cast < uint8_t > ( first.value ) );
			const analysis::interrupt_service* owner = analysis::interrupt_owner ( vector );
			int32_t function = -1;
			uint32_t known = 0;
			int32_t source = owner && owner->by_ax ? read_reg ( x86::AX ) : read_reg ( x86::AH );
			const expr& held = b->exprs [ static_cast < size_t > ( source ) ];
			const analysis::real_regs* state = analysis::real_regs_at ( *b->db, ins.address );

			if ( held.kind == op::CONST )
				function = static_cast < int32_t > ( held.value & ( owner && owner->by_ax ? 0xFFFF : 0xFF ) );
			else if ( state && analysis::real_get ( *state, owner && owner->by_ax ? x86::AX : x86::AH, known ) )
				function = static_cast < int32_t > ( known );

			interrupt ( vector, function, result_used );

			return;

		}

		case mnemonic::call:
		case mnemonic::callf: {

			uint64_t target = 0;
			int32_t callee = -1;

			if ( ins.direct ( ) )
				target = ins.target ( );
			else if ( first.type == x86::kind::PTR )
				analysis::real_far ( first, target );
			else
				callee = read ( ins, 0 );

			if ( first.type == x86::kind::PTR )
				analysis::real_far ( first, target );

			int32_t made = call ( ins, target, callee, arg_count, callee_pascal );

			if ( callee_pascal ) {

				delta += 2 * static_cast < int64_t > ( arg_count );
				drop_below ( delta );

			}

			if ( result_used )
				assign_result ( x86::AX, made );
			else
				emit ( stmt::EXPR, -1, made );

			flag_kind = R16F_NONE;

			return;

		}

		default:
			break;

	}

	if ( ins.control == x86::flow::BRANCH || ins.control == x86::flow::JUMP || ins.control == x86::flow::RETURN || ins.control == x86::flow::STOP )
		return;

	unhandled ( ins );

}
