#include "decompiler/lift/described/machine/described_machine.h"
#include "decompiler/lift/described/effects/described_effects.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "isa/printer/printer.h"

void decompiler::described_machine::start_block ( ) {

	reset ( );

}

uint8_t decompiler::described_machine::width ( ) const {

	return cpu->width;

}

uint64_t decompiler::described_machine::mask ( ) const {

	return cpu->width >= 8 ? ~0ull : ( 1ull << ( cpu->width * 8 ) ) - 1;

}

int32_t decompiler::described_machine::gpr ( int32_t reg ) {

	builder& k = *b;

	if ( reg < 0 || reg >= 64 || reg == cpu->zero )
		return k.constant ( 0, width ( ) );

	if ( reg == cpu->stack )
		return k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( delta, unsized_addresses ? 0 : width ( ) ), POINTER );

	int32_t value = family_value ( reg );

	if ( k.exprs [ static_cast < size_t > ( value ) ].size > width ( ) )
		return k.cast ( value, width ( ), 0 );

	return value;

}

void decompiler::described_machine::set_gpr ( int32_t reg, int32_t value ) {

	builder& k = *b;

	if ( value < 0 || reg < 0 || reg >= 64 || reg == cpu->zero )
		return;

	if ( reg == cpu->stack ) {

		const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

		if ( held.kind == op::ADDRESS && held.a < 0 && held.value >= 0 && k.vars [ static_cast < size_t > ( held.value ) ].kind != var_kind::REGISTER )
			delta = k.vars [ static_cast < size_t > ( held.value ) ].offset;

		return;

	}

	if ( k.exprs [ static_cast < size_t > ( value ) ].size > width ( ) )
		value = k.cast ( value, width ( ), 0 );

	regs [ reg ] = value;
	reg_at [ reg ] = now;
	reads [ reg ] = 0;

	if ( k.exprs [ static_cast < size_t > ( value ) ].depth > 12 )
		materialize ( reg, 0 );

}

bool decompiler::described_machine::stack_of ( int32_t reg, int64_t& offset ) {

	builder& k = *b;

	if ( reg == cpu->stack ) {

		offset = delta;

		return true;

	}

	if ( reg < 0 || reg >= 64 || reg == cpu->zero || regs [ reg ] < 0 )
		return false;

	const expr& value = k.exprs [ static_cast < size_t > ( regs [ reg ] ) ];

	if ( value.kind == op::ADDRESS && value.a < 0 && value.value >= 0 && k.vars [ static_cast < size_t > ( value.value ) ].kind != var_kind::REGISTER ) {

		offset = k.vars [ static_cast < size_t > ( value.value ) ].offset;

		return true;

	}

	return false;

}

decompiler::dplace decompiler::described_machine::place ( int32_t base, int64_t displacement ) {

	builder& k = *b;
	dplace out;
	int64_t offset = 0;

	if ( base == cpu->zero ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( displacement ) & mask ( );

		return out;

	}

	if ( stack_of ( base, offset ) ) {

		out.stack = true;
		out.slot = offset + displacement;

		return out;

	}

	int32_t value = gpr ( base );
	const expr& known = k.exprs [ static_cast < size_t > ( value ) ];

	if ( known.kind == op::CONST && ( ( known.bits & POINTER ) || ( k.file && k.file->section_at ( static_cast < uint64_t > ( known.value + displacement ) & mask ( ) ) >= 0 ) ) ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( known.value + displacement ) & mask ( );

		return out;

	}

	out.address = displacement ? k.binary ( op::ADD, value, k.constant ( displacement, width ( ) ), width ( ) ) : value;

	return out;

}

decompiler::dplace decompiler::described_machine::place_of ( const doperand& item ) {

	if ( item.index < 0 || item.index == cpu->zero )
		return place ( item.reg, item.value );

	if ( item.reg == cpu->zero )
		return place ( item.index, item.value );

	dplace out;
	builder& k = *b;

	out.address = k.binary ( op::ADD, gpr ( item.reg ), gpr ( item.index ), width ( ) );

	return out;

}

int32_t decompiler::described_machine::place_address ( const dplace& where ) {

	builder& k = *b;

	if ( where.stack )
		return k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( where.slot, unsized_addresses ? 0 : width ( ) ), POINTER );

	if ( where.absolute )
		return k.make ( op::CONST, width ( ), -1, -1, static_cast < int64_t > ( where.target ), POINTER );

	return where.address;

}

int32_t decompiler::described_machine::fetch ( const dplace& where, uint8_t size, uint8_t bits ) {

	builder& k = *b;

	if ( where.stack ) {

		for ( int32_t i = 0; i < k.saved_offsets.count ( ); i++ ) {

			if ( k.saved_offsets [ static_cast < size_t > ( i ) ] == where.slot )
				return k.var_expr ( k.register_var ( k.saved_families [ static_cast < size_t > ( i ) ] ), size );

		}

		return k.var_expr ( k.stack_var ( where.slot, size ), size );

	}

	if ( where.absolute ) {

		int64_t known = 0;

		if ( read_only_value ( where.target, size, known ) )
			return k.constant ( known, size );

		return k.make ( op::GLOBAL, size, -1, -1, static_cast < int64_t > ( where.target ), bits );

	}

	note_field ( where.address, size, bits );

	return k.make ( op::LOAD, size, where.address, -1, 0, bits );

}

void decompiler::described_machine::deposit ( const dplace& where, uint8_t size, int32_t value, uint64_t at ) {

	builder& k = *b;

	if ( where.absolute )
		flush ( wide_live, 1, static_cast < int64_t > ( where.target ), size );
	else if ( where.stack )
		flush ( wide_live, 2, where.slot, size );
	else
		flush ( wide_live );

	if ( where.stack ) {

		const expr incoming = k.exprs [ static_cast < size_t > ( value ) ];

		if ( incoming.kind == op::VAR ) {

			const variable& origin = k.vars [ static_cast < size_t > ( incoming.value ) ];

			if ( origin.kind == var_kind::REGISTER && origin.family >= 0 && !origin.assigned && k.saved_family ( origin.family ) ) {

				k.saved_offsets.push ( where.slot );
				k.saved_families.push ( origin.family );

				return;

			}

		}

		for ( int32_t i = 0; i < k.saved_offsets.count ( ); i++ ) {

			if ( k.saved_offsets [ static_cast < size_t > ( i ) ] == where.slot ) {

				k.saved_offsets.remove_at ( static_cast < size_t > ( i ) );
				k.saved_families.remove_at ( static_cast < size_t > ( i ) );

				break;

			}

		}

		int32_t index = k.stack_var ( where.slot, size );

		protect ( index, -1, at );
		emit ( stmt::ASSIGN, k.make ( op::VAR, k.vars [ static_cast < size_t > ( index ) ].size, -1, -1, index ), value, at );

		return;

	}

	if ( where.absolute ) {

		emit ( stmt::ASSIGN, k.make ( op::GLOBAL, size, -1, -1, static_cast < int64_t > ( where.target ) ), value, at );

		return;

	}

	note_field ( where.address, size, 0 );
	emit ( stmt::STORE, k.make ( op::LOAD, size, where.address, -1, 0, 0 ), value, at );

}

int32_t decompiler::described_machine::value_of ( const doperand& item, uint8_t size ) {

	builder& k = *b;

	if ( item.kind == dkind::REG )
		return narrowed ( gpr ( item.reg ), size );

	if ( item.kind == dkind::IMM ) {

		int64_t value = item.value;

		if ( size < 8 )
			value = static_cast < int64_t > ( static_cast < uint64_t > ( value ) & ( ( 1ull << ( size * 8 ) ) - 1 ) );

		int32_t made = k.constant ( size < width ( ) && item.value < 0 ? item.value : value, size );

		if ( size == width ( ) && k.file && static_cast < uint64_t > ( value ) >= 0x1000 && k.file->section_at ( static_cast < uint64_t > ( value ) & mask ( ) ) >= 0 )
			k.exprs [ static_cast < size_t > ( made ) ].bits |= POINTER;

		return made;

	}

	if ( item.kind == dkind::MEM )
		return fetch ( place_of ( item ), size, 0 );

	return -1;

}

int32_t decompiler::described_machine::narrowed ( int32_t value, uint8_t size ) {

	if ( value < 0 || size >= width ( ) )
		return value;

	return b->cast ( value, size, 0 );

}

int32_t decompiler::described_machine::branch_test ( const dins& ins ) {

	builder& k = *b;
	const drule* rule = ins.rule;

	if ( !rule || ins.count < 1 )
		return k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );

	uint8_t size = rule->size < width ( ) ? rule->size : width ( );
	uint8_t sign = rule->sign ? SIGNED : UNSIGNED;
	int32_t left = value_of ( ins.ops [ 0 ], size );
	int32_t right = rule->form == dform::ZERO_BRANCH ? k.constant ( 0, size ) : ( ins.count > 1 ? value_of ( ins.ops [ 1 ], size ) : -1 );

	if ( left < 0 || right < 0 )
		return k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );

	switch ( rule->cond ) {

		case dcond::EQ: return k.binary ( op::EQ, left, right, size );
		case dcond::NE: return k.binary ( op::NE, left, right, size );
		case dcond::LT: return k.binary ( op::LT, left, right, size, sign );
		case dcond::LE: return k.binary ( op::LE, left, right, size, sign );
		case dcond::GT: return k.binary ( op::GT, left, right, size, sign );
		case dcond::GE: return k.binary ( op::GE, left, right, size, sign );
		case dcond::TEST: return k.binary ( op::NE, k.binary ( op::AND, left, right, size ), k.constant ( 0, size ), size );
		case dcond::NOTEST: return k.binary ( op::EQ, k.binary ( op::AND, left, right, size ), k.constant ( 0, size ), size );
		default: return k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );

	}

}

void decompiler::described_machine::forget_calls ( const dins& ins ) {

	for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

		if ( described_call_clobbers ( *cpu, ins ) & ( 1ull << slot ) )
			regs [ slot ] = -1;

	}

}

int32_t decompiler::described_machine::call ( const dins& ins ) {

	builder& k = *b;
	int32_t made = -1;

	if ( ins.direct && ins.target )
		made = k.make ( op::CALL, width ( ), -1, -1, static_cast < int64_t > ( ins.target ) );
	else if ( ins.count == 1 && ins.ops [ 0 ].kind == dkind::IMM ) {

		int32_t id = -1;

		described_helper ( *cpu, ins.ops [ 0 ].value, id );

		if ( id < 0 )
			return -1;

		made = k.make ( op::INTRINSIC, width ( ), -1, -1, id );

	} else if ( ins.count == 1 && ins.ops [ 0 ].kind == dkind::REG )
		made = k.make ( op::CALL, width ( ), gpr ( ins.ops [ 0 ].reg ), -1, 0 );
	else if ( ins.count >= 2 && ins.ops [ 1 ].kind == dkind::REG ) {

		int32_t aim = gpr ( ins.ops [ 1 ].reg );

		if ( ins.count == 3 && ins.ops [ 2 ].kind == dkind::IMM && ins.ops [ 2 ].value )
			aim = k.binary ( op::ADD, aim, k.constant ( ins.ops [ 2 ].value, width ( ) ), width ( ) );

		const expr& held = k.exprs [ static_cast < size_t > ( aim ) ];

		if ( held.kind == op::CONST || held.kind == op::GLOBAL )
			made = k.make ( op::CALL, width ( ), -1, -1, held.value );
		else
			made = k.make ( op::CALL, width ( ), aim, -1, 0 );

	}
	else
		return -1;

	int32_t first = k.args.count ( );
	int32_t highest = -1;

	for ( int32_t p = 0; p < cpu->arguments; p++ ) {

		if ( call_mask & described_bit ( *cpu, cpu->first_argument + described_window ( *cpu, ins ) + p ) )
			highest = p;

	}

	base::list < int32_t > list;

	for ( int32_t p = 0; p <= highest; p++ )
		list.push ( gpr ( cpu->first_argument + described_window ( *cpu, ins ) + p ) );

	for ( int32_t value : list )
		k.args.push ( value );

	k.exprs [ static_cast < size_t > ( made ) ].first_arg = first;
	k.exprs [ static_cast < size_t > ( made ) ].arg_count = list.count ( );
	k.deepen ( made );

	return made;

}

void decompiler::described_machine::opaque ( const dins& ins, uint64_t def ) {

	builder& k = *b;
	wchar_t text [ 200 ];

	flush ( ~0ull );

	for ( int32_t slot = 0; slot < machine_slots; slot++ )
		materialize ( slot, ins.address );

	::isa::format_text ( ins.raw, text, 200 );
	k.asm_text.push ( base::text ( text ) );

	int32_t made = emit ( stmt::ASM, k.asm_text.count ( ) - 1, -1, ins.address );

	if ( !def )
		k.statements [ static_cast < size_t > ( made ) ].target = 1;

	for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

		if ( def & ( 1ull << slot ) )
			regs [ slot ] = -1;

	}

}

bool decompiler::described_machine::arithmetic ( const dins& ins ) {

	builder& k = *b;
	const drule* rule = ins.rule;
	uint8_t w = width ( );
	uint8_t size = rule->size < w ? rule->size : w;
	uint8_t sign = rule->sign ? SIGNED : UNSIGNED;

	auto widen = [ & ] ( int32_t value, bool signed_widen ) {

		return size < w && value >= 0 ? k.cast ( value, w, signed_widen || cpu->extend_signed ? SIGNED : UNSIGNED ) : value;

	};

	if ( ins.count < 1 || ins.ops [ 0 ].kind != dkind::REG )
		return false;

	int32_t target = ins.ops [ 0 ].reg;

	if ( rule->kind == dop::EXTRACT && ins.count == 4 && ins.ops [ 2 ].kind == dkind::IMM && ins.ops [ 3 ].kind == dkind::IMM ) {

		int64_t high = ins.ops [ 2 ].value;
		int64_t low = ins.ops [ 3 ].value;
		int64_t bits_wide = high - low + 1;

		if ( bits_wide <= 0 || high >= size * 8 )
			return false;

		int32_t source = narrowed ( value_of ( ins.ops [ 1 ], w ), size );

		if ( low )
			source = k.binary ( op::SHR, source, k.constant ( low, size ), size, UNSIGNED );

		if ( bits_wide == 8 || bits_wide == 16 || bits_wide == 32 )
			source = k.cast ( k.cast ( source, static_cast < uint8_t > ( bits_wide / 8 ), 0 ), w, UNSIGNED );
		else if ( bits_wide < 64 )
			source = k.binary ( op::AND, source, k.constant ( static_cast < int64_t > ( ( 1ull << bits_wide ) - 1 ), size ), size );

		set_gpr ( target, size < w ? k.cast ( source, w, UNSIGNED ) : source );

		return true;

	}

	if ( rule->form == dform::TWO && ins.count == 2 && rule->kind == dop::HIGH && ins.ops [ 1 ].kind == dkind::IMM ) {

		int64_t value = static_cast < int64_t > ( static_cast < int32_t > ( static_cast < uint32_t > ( ins.ops [ 1 ].value ) << ( rule->size & 31 ) ) );

		set_gpr ( target, k.constant ( value, w ) );

		return true;

	}

	if ( rule->form == dform::TWO && ins.count == 2 && ( rule->kind == dop::NEG || rule->kind == dop::NOT || rule->kind == dop::ABS ) ) {

		int32_t source = narrowed ( value_of ( ins.ops [ 1 ], w ), size );
		int32_t value = rule->kind == dop::ABS ? intrinsic ( size == 8 ? I_LLABS : I_ABS, size, source ) : k.make ( rule->kind == dop::NEG ? op::NEG : op::NOT, size, source );

		set_gpr ( target, widen ( value, false ) );

		return true;

	}

	if ( rule->kind == dop::FIELD && ins.count == 4 && ins.ops [ 2 ].kind == dkind::IMM && ins.ops [ 3 ].kind == dkind::IMM ) {

		int64_t low = ins.ops [ 2 ].value;
		int64_t bits_wide = ins.ops [ 3 ].value;
		int32_t source = value_of ( ins.ops [ 1 ], w );

		if ( bits_wide <= 0 || low + bits_wide > w * 8 )
			return false;

		if ( low )
			source = k.binary ( op::SHR, source, k.constant ( low, w ), w, UNSIGNED );

		if ( bits_wide == 8 || bits_wide == 16 || ( bits_wide == 32 && w == 8 ) )
			source = k.cast ( k.cast ( source, static_cast < uint8_t > ( bits_wide / 8 ), 0 ), w, UNSIGNED );
		else if ( bits_wide < w * 8 )
			source = k.binary ( op::AND, source, k.constant ( static_cast < int64_t > ( ( 1ull << bits_wide ) - 1 ), w ), w );

		set_gpr ( target, source );

		return true;

	}

	if ( rule->kind == dop::SEXT && ins.count == 3 && ins.ops [ 2 ].kind == dkind::IMM ) {

		int64_t kept = ins.ops [ 2 ].value + 1;
		int32_t source = value_of ( ins.ops [ 1 ], w );

		if ( kept == 8 || kept == 16 || kept == 32 )
			source = k.cast ( k.cast ( source, static_cast < uint8_t > ( kept / 8 ), 0 ), w, SIGNED );
		else if ( kept > 0 && kept < w * 8 ) {

			int32_t shift = k.constant ( w * 8 - kept, w );

			source = k.binary ( op::SHR, k.binary ( op::SHL, source, shift, w ), k.constant ( w * 8 - kept, w ), w, SIGNED );

		} else
			return false;

		set_gpr ( target, source );

		return true;

	}

	if ( rule->kind == dop::ADDX && ins.count == 3 ) {

		int32_t scaled = k.binary ( op::SHL, value_of ( ins.ops [ 1 ], w ), k.constant ( rule->size, w ), w );

		set_gpr ( target, k.binary ( rule->sign ? op::SUB : op::ADD, scaled, value_of ( ins.ops [ 2 ], w ), w ) );

		return true;

	}

	if ( rule->form == dform::TWO && ins.count == 2 && rule->kind == dop::SWAP ) {

		int32_t source = narrowed ( value_of ( ins.ops [ 1 ], w ), size );

		set_gpr ( target, widen ( intrinsic ( size == 8 ? I_BSWAP64 : ( size == 4 ? I_BSWAP32 : I_REV16 ), size, source ), false ) );

		return true;

	}

	if ( rule->form == dform::UNARY ) {

		int32_t value = -1;

		switch ( rule->kind ) {

			case dop::NOP:
				return true;

			case dop::MOVE:
				value = widen ( narrowed ( gpr ( target ), size ), false );
				break;

			case dop::NEG:
				value = widen ( k.make ( op::NEG, size, narrowed ( gpr ( target ), size ) ), false );
				break;

			case dop::NOT:
				value = widen ( k.make ( op::NOT, size, narrowed ( gpr ( target ), size ) ), false );
				break;

			case dop::SWAP:
				value = widen ( intrinsic ( size == 8 ? I_BSWAP64 : ( size == 4 ? I_BSWAP32 : I_REV16 ), size, narrowed ( gpr ( target ), size ) ), false );
				break;

			default:
				return false;

		}

		set_gpr ( target, value );

		return true;

	}

	int32_t left = -1;
	int32_t right = -1;

	if ( rule->form == dform::TWO && ins.count == 2 ) {

		left = rule->kind == dop::MOVE ? -1 : narrowed ( gpr ( target ), size );
		right = ins.ops [ 1 ].kind == dkind::REG ? gpr ( ins.ops [ 1 ].reg ) : value_of ( ins.ops [ 1 ], ins.ops [ 1 ].kind == dkind::IMM && rule->kind == dop::MOVE && size < w && !rule->sign ? size : w );

	} else if ( rule->form == dform::THREE && ins.count == 3 ) {

		left = value_of ( ins.ops [ 1 ], size );
		right = value_of ( ins.ops [ 2 ], w );

	} else
		return false;

	if ( right < 0 )
		return false;

	if ( rule->kind == dop::MOVE ) {

		int64_t offset = 0;

		if ( ins.ops [ 1 ].kind == dkind::REG && stack_of ( ins.ops [ 1 ].reg, offset ) && size == w ) {

			set_gpr ( target, k.make ( op::ADDRESS, w, -1, -1, k.stack_var ( offset, unsized_addresses ? 0 : w ), POINTER ) );

			return true;

		}

		set_gpr ( target, widen ( narrowed ( right, size ), rule->sign ) );

		return true;

	}

	if ( ( rule->kind == dop::ADD || rule->kind == dop::SUB ) && size == w && ins.ops [ ins.count - 1 ].kind == dkind::IMM ) {

		int64_t offset = 0;
		int32_t base_reg = rule->form == dform::TWO ? target : ( ins.ops [ 1 ].kind == dkind::REG ? ins.ops [ 1 ].reg : -1 );

		if ( base_reg >= 0 && stack_of ( base_reg, offset ) ) {

			int64_t moved = rule->kind == dop::SUB ? offset - ins.ops [ ins.count - 1 ].value : offset + ins.ops [ ins.count - 1 ].value;

			if ( target == cpu->stack )
				delta = moved;
			else
				set_gpr ( target, k.make ( op::ADDRESS, w, -1, -1, k.stack_var ( moved, unsized_addresses ? 0 : w ), POINTER ) );

			return true;

		}

	}

	right = narrowed ( right, size );

	if ( left < 0 )
		return false;

	if ( rule->kind == dop::SET ) {

		op test = op::LT;

		switch ( rule->cond ) {

			case dcond::LE: test = op::LE; break;
			case dcond::GT: test = op::GT; break;
			case dcond::GE: test = op::GE; break;
			case dcond::EQ: test = op::EQ; break;
			case dcond::NE: test = op::NE; break;
			default: break;

		}

		set_gpr ( target, k.cast ( k.binary ( test, left, right, size, sign ), w, UNSIGNED ) );

		return true;

	}

	if ( rule->kind == dop::NOR || rule->kind == dop::ANDN || rule->kind == dop::ORN ) {

		int32_t value = -1;

		if ( rule->kind == dop::NOR )
			value = k.make ( op::NOT, size, k.binary ( op::OR, left, right, size ) );
		else
			value = k.binary ( rule->kind == dop::ANDN ? op::AND : op::OR, left, k.make ( op::NOT, size, right ), size );

		set_gpr ( target, widen ( value, false ) );

		return true;

	}

	op kind = op::ADD;
	uint8_t bits = 0;

	switch ( rule->kind ) {

		case dop::ADD: kind = op::ADD; break;
		case dop::SUB: kind = op::SUB; break;
		case dop::AND: kind = op::AND; break;
		case dop::OR: kind = op::OR; break;
		case dop::XOR: kind = op::XOR; break;
		case dop::SHL: kind = op::SHL; break;
		case dop::SHR: kind = op::SHR; bits = UNSIGNED; break;
		case dop::SAR: kind = op::SHR; bits = SIGNED; break;
		case dop::MUL: kind = op::MUL; break;
		case dop::DIV: kind = op::DIV; bits = sign; break;
		case dop::MOD: kind = op::MOD; bits = sign; break;
		default: return false;

	}

	const expr& amount = k.exprs [ static_cast < size_t > ( right ) ];
	const expr& shifted = k.exprs [ static_cast < size_t > ( left ) ];

	if ( kind == op::SHR && amount.kind == op::CONST && shifted.kind == op::SHL && shifted.b >= 0 ) {

		const expr& inner = k.exprs [ static_cast < size_t > ( shifted.b ) ];
		int64_t kept = static_cast < int64_t > ( size ) * 8 - amount.value;

		if ( inner.kind == op::CONST && inner.value == amount.value && ( kept == 8 || kept == 16 || kept == 32 ) ) {

			int32_t source = shifted.a;

			set_gpr ( target, widen ( k.cast ( k.cast ( source, static_cast < uint8_t > ( kept / 8 ), 0 ), size, bits ), false ) );

			return true;

		}

	}

	set_gpr ( target, widen ( k.binary ( kind, left, right, size, bits ), false ) );

	return true;

}

bool decompiler::described_machine::atomic ( const dins& ins ) {

	builder& k = *b;
	const drule* rule = ins.rule;

	if ( ins.count != 2 || ins.ops [ 0 ].kind != dkind::MEM || ins.ops [ 1 ].kind != dkind::REG )
		return false;

	uint8_t size = rule->size < width ( ) ? rule->size : width ( );
	int32_t address = place_address ( place_of ( ins.ops [ 0 ] ) );
	int32_t value = narrowed ( gpr ( ins.ops [ 1 ].reg ), size );
	int32_t made = -1;
	int32_t landing = ins.ops [ 1 ].reg;

	flush ( ~0ull );

	if ( rule->kind == dop::XADD )
		made = intrinsic ( I_XADD, size, address, value );
	else if ( rule->kind == dop::XCHG )
		made = intrinsic ( I_XCHG, size, address, value );
	else if ( rule->kind == dop::OR || rule->kind == dop::AND || rule->kind == dop::XOR )
		made = intrinsic ( rule->kind == dop::OR ? I_INTERLOCKED_OR : ( rule->kind == dop::AND ? I_INTERLOCKED_AND : I_INTERLOCKED_XOR ), size, address, value );
	else if ( rule->kind == dop::CMPXCHG ) {

		made = intrinsic ( I_CMPXCHG, size, address, value, narrowed ( gpr ( cpu->result ), size ) );
		landing = cpu->result;

	} else
		return false;

	if ( !rule->fetch || !( wide_live & described_bit ( *cpu, landing ) ) ) {

		emit ( stmt::EXPR, -1, made, ins.address );

		if ( rule->fetch )
			regs [ landing ] = -1;

		return true;

	}

	regs [ landing ] = size < width ( ) ? k.cast ( made, width ( ), UNSIGNED ) : made;
	reg_at [ landing ] = now;
	reads [ landing ] = 0;
	materialize ( landing, ins.address );

	return true;

}

void decompiler::described_machine::step ( const dins& ins, uint64_t live_after, uint64_t def ) {

	builder& k = *b;
	const drule* rule = ins.rule;

	now = ins.address;
	wide_live = live_after;

	if ( described_is_call ( ins ) ) {

		flush ( ~0ull );

		int32_t made = call ( ins );

		if ( made < 0 ) {

			opaque ( ins, def );
			forget_calls ( ins );

			return;

		}

		forget_calls ( ins );

		int32_t result = cpu->result + described_window ( *cpu, ins );

		if ( live_after & described_bit ( *cpu, result ) ) {

			regs [ result ] = made;
			reg_at [ result ] = now;
			reads [ result ] = 0;
			materialize ( result, ins.address );

		} else
			emit ( stmt::EXPR, -1, made, ins.address );

		return;

	}

	if ( !rule ) {

		opaque ( ins, def );

		return;

	}

	switch ( rule->form ) {

		case dform::MEMORY_LOAD: {

			if ( ins.count != 2 || ins.ops [ 0 ].kind != dkind::REG || ( ins.ops [ 1 ].kind != dkind::MEM && ins.ops [ 1 ].kind != dkind::IMM ) )
				break;

			uint8_t size = rule->size;
			dplace where;

			if ( ins.ops [ 1 ].kind == dkind::IMM ) {

				where.absolute = true;
				where.target = static_cast < uint64_t > ( ins.ops [ 1 ].value ) & mask ( );

			} else
				where = place_of ( ins.ops [ 1 ] );

			int32_t value = fetch ( where, size, 0 );

			if ( size < width ( ) )
				value = k.cast ( value, width ( ), rule->sign ? SIGNED : UNSIGNED );

			set_gpr ( ins.ops [ 0 ].reg, value );

			return;

		}

		case dform::MEMORY_STORE: {

			if ( rule->kind != dop::STORE ) {

				if ( atomic ( ins ) )
					return;

				break;

			}

			if ( ins.count != 2 || ins.ops [ 0 ].kind != dkind::MEM )
				break;

			uint8_t size = rule->size;
			int32_t value = value_of ( ins.ops [ 1 ], size );

			if ( value < 0 )
				break;

			deposit ( place_of ( ins.ops [ 0 ] ), size, value, ins.address );

			return;

		}

		case dform::COMPARE_BRANCH:
		case dform::ZERO_BRANCH:
		case dform::TARGET:
		case dform::NONE:
			return;

		default:

			if ( arithmetic ( ins ) )
				return;

			break;

	}

	opaque ( ins, def );

}