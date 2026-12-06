#include "decompiler/lift/described/machine/described_machine.h"
#include "decompiler/lift/described/effects/described_effects.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "isa/printer/printer.h"

void decompiler::described_machine::start_block ( ) {

	reset ( );
	test_left = -1;
	test_right = -1;
	test_size = 0;
	test_expr = -1;
	test_result = -1;
	test_sign = cpu->compare_signs ? 1 : -1;
	test_reg = -1;
	test_source = -1;
	test_made = -1;

}

void decompiler::described_machine::retreat_pres ( const dins& ins ) {

	builder& k = *b;
	uint8_t size = ins.rule && ins.rule->size && ins.rule->size < width ( ) ? ins.rule->size : width ( );

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const doperand& item = ins.ops [ i ];

		if ( item.kind != dkind::MEM || !item.pre || item.reg < 0 )
			continue;

		if ( item.step ) {

			if ( item.reg == cpu->stack )
				delta += item.step;
			else
				set_gpr ( item.reg, k.binary ( op::ADD, gpr ( item.reg ), k.constant ( item.step, width ( ) ), width ( ) ) );

		} else if ( item.reg == cpu->stack )
			delta -= size;
		else
			set_gpr ( item.reg, k.binary ( op::SUB, gpr ( item.reg ), k.constant ( size, width ( ) ), width ( ) ) );

	}

}

void decompiler::described_machine::advance_posts ( const dins& ins ) {

	builder& k = *b;
	uint8_t size = ins.rule && ins.rule->size && ins.rule->size < width ( ) ? ins.rule->size : width ( );

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const doperand& item = ins.ops [ i ];

		if ( item.kind != dkind::MEM || !item.post || item.reg < 0 )
			continue;

		if ( item.step ) {

			if ( item.reg == cpu->stack )
				delta += item.step;
			else
				set_gpr ( item.reg, k.binary ( op::ADD, gpr ( item.reg ), k.constant ( item.step, width ( ) ), width ( ) ) );

		} else if ( item.reg == cpu->stack )
			delta += size;
		else
			set_gpr ( item.reg, k.binary ( op::ADD, gpr ( item.reg ), k.constant ( size, width ( ) ), width ( ) ) );

	}

}

bool decompiler::described_machine::compare ( const dins& ins ) {

	builder& k = *b;
	const drule* rule = ins.rule;

	if ( ins.count != 2 && ins.count != 1 )
		return false;

	uint8_t size = rule->size && rule->size < width ( ) ? rule->size : width ( );
	int32_t left = value_of ( ins.ops [ 0 ], size );
	int32_t right = ins.count == 2 ? value_of ( ins.ops [ 1 ], size ) : k.constant ( 0, size );

	if ( left < 0 || right < 0 )
		return false;

	if ( rule->cond != dcond::ALWAYS ) {

		uint8_t sign = rule->sign ? SIGNED : UNSIGNED;

		if ( rule->kind == dop::TEST )
			test_expr = k.binary ( op::EQ, k.binary ( op::AND, left, right, size ), k.constant ( 0, size ), size );
		else {

			op relation = op::EQ;

			switch ( rule->cond ) {

				case dcond::NE: relation = op::NE; break;
				case dcond::LT: relation = op::LT; break;
				case dcond::LE: relation = op::LE; break;
				case dcond::GT: relation = op::GT; break;
				case dcond::GE: relation = op::GE; break;
				default: break;

			}

			test_expr = k.binary ( relation, left, right, size, relation == op::EQ || relation == op::NE ? 0 : sign );

		}

		advance_posts ( ins );

		return true;

	}

	if ( rule->kind == dop::TEST ) {

		left = k.binary ( op::AND, left, right, size );
		right = k.constant ( 0, size );

	}

	test_left = left;
	test_right = right;
	test_size = size;
	test_result = -1;
	test_sign = cpu->compare_signs ? ( rule->sign ? 1 : 0 ) : -1;
	advance_posts ( ins );

	return true;

}

bool decompiler::described_machine::stack_move ( const dins& ins ) {

	const drule* rule = ins.rule;

	if ( ins.count != 1 || cpu->stack < 0 )
		return false;

	uint8_t size = rule->size && rule->size < width ( ) ? rule->size : width ( );
	dplace slot;

	slot.stack = true;

	if ( rule->kind == dop::PUSH ) {

		int32_t value = value_of ( ins.ops [ 0 ], size );

		if ( value < 0 )
			return false;

		delta -= width ( );
		slot.slot = delta;
		deposit ( slot, size, value, ins.address );

		return true;

	}

	if ( ins.ops [ 0 ].kind != dkind::REG )
		return false;

	slot.slot = delta;

	int32_t value = fetch ( slot, size, 0 );

	delta += width ( );
	set_gpr ( ins.ops [ 0 ].reg, value );

	return true;

}

bool decompiler::described_machine::memory_target ( const dins& ins ) {

	const drule* rule = ins.rule;
	uint8_t size = rule->size && rule->size < width ( ) ? rule->size : width ( );
	constexpr int32_t scratch = machine_slots - 1;
	dplace where = place_of ( ins.ops [ 0 ] );

	regs [ scratch ] = rule->kind == dop::MOVE && rule->form == dform::TWO ? -1 : fetch ( where, size, 0 );
	reg_at [ scratch ] = now;
	reads [ scratch ] = 0;

	if ( rule->kind != dop::MOVE && regs [ scratch ] < 0 )
		return false;

	dins* copy = new dins ( ins );

	copy->ops [ 0 ].kind = dkind::REG;
	copy->ops [ 0 ].reg = scratch;
	copy->ops [ 0 ].post = false;

	if ( rule->form == dform::THREE && copy->count == 2 ) {

		copy->ops [ 2 ] = copy->ops [ 1 ];
		copy->ops [ 1 ] = copy->ops [ 0 ];
		copy->count = 3;

	}

	bool done = arithmetic ( *copy );

	delete copy;

	int32_t value = regs [ scratch ];

	regs [ scratch ] = -1;

	if ( !done || value < 0 )
		return false;

	value = narrowed ( value, size );

	int32_t before = b->statements.count ( );

	deposit ( where, size, value, ins.address );

	if ( cpu->stack_arguments > 0 && ins.ops [ 0 ].pre && ins.ops [ 0 ].reg == cpu->stack && b->statements.count ( ) > before ) {

		pushes.push ( value );
		push_stmts.push ( b->statements.count ( ) - 1 );

	}

	if ( ( cpu->alu_flags && rule->kind != dop::MOVE ) || rule->flags ) {

		test_left = value;
		test_right = b->constant ( 0, size );
		test_size = size;
		test_result = -1;
		test_sign = cpu->compare_signs ? 1 : -1;

	}

	return true;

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

	if ( known.kind == op::CONST ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( known.value + displacement ) & mask ( );

		return out;

	}

	out.address = displacement ? k.binary ( op::ADD, value, k.constant ( displacement, width ( ) ), width ( ) ) : value;

	return out;

}

decompiler::dplace decompiler::described_machine::place_of ( const doperand& item ) {

	if ( item.reg < 0 ) {

		dplace out;

		out.absolute = true;
		out.target = static_cast < uint64_t > ( item.value ) & mask ( );

		return out;

	}

	if ( item.index < 0 || item.index == cpu->zero )
		return place ( item.reg, item.value );

	if ( item.reg == cpu->zero )
		return place ( item.index, item.value );

	dplace out;
	builder& k = *b;

	out.address = k.binary ( op::ADD, gpr ( item.reg ), gpr ( item.index ), width ( ) );

	if ( item.value )
		out.address = k.binary ( op::ADD, out.address, k.constant ( item.value, width ( ) ), width ( ) );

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

	if ( where.absolute && ( !k.file || k.file->section_at ( where.target ) < 0 ) ) {

		int32_t pointer = k.make ( op::CONST, width ( ), -1, -1, static_cast < int64_t > ( where.target ), UNSIGNED );

		return k.make ( op::LOAD, size, pointer, -1, 0, bits );

	}

	if ( where.absolute ) {

		int64_t known = 0;

		if ( read_only_value ( where.target, size, known ) )
			return k.constant ( known, size );

		int32_t index = k.file->section_at ( where.target );
		uint64_t offset = 0;

		if ( index >= 0 && !k.file->sections [ static_cast < size_t > ( index ) ].write && ( size == 2 || size == 4 || size == 8 ) && k.file->offset_of ( where.target, offset ) && offset + size <= k.file->size ) {

			uint64_t raw = size == 2 ? k.file->read16 ( offset ) : ( size == 4 ? k.file->read32 ( offset ) : k.file->read64 ( offset ) );
			int32_t made = k.constant ( static_cast < int64_t > ( raw ), size );

			if ( raw >= 0x100 && k.file->section_at ( raw ) >= 0 )
				k.exprs [ static_cast < size_t > ( made ) ].bits |= POINTER;

			return made;

		}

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

	if ( where.absolute && ( !k.file || k.file->section_at ( where.target ) < 0 ) ) {

		emit ( stmt::STORE, k.make ( op::LOAD, size, k.make ( op::CONST, width ( ), -1, -1, static_cast < int64_t > ( where.target ), UNSIGNED ), -1, 0, 0 ), value, at );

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
		else if ( size == width ( ) && size <= 2 && static_cast < uint64_t > ( value ) >= 0x100 )
			k.exprs [ static_cast < size_t > ( made ) ].value = value;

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

	if ( rule && rule->form == dform::FLAG_BRANCH && ( rule->cond == dcond::FLAG || rule->cond == dcond::NOFLAG ) ) {

		if ( test_expr < 0 )
			return k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );

		return rule->cond == dcond::FLAG ? test_expr : k.negate ( test_expr );

	}

	if ( rule && rule->form == dform::FLAG_BRANCH ) {

		if ( test_left < 0 || test_right < 0 )
			return k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );

		if ( test_reg >= 0 && test_left == test_made && regs [ test_reg ] == test_source ) {

			int32_t inner = test_source;

			while ( inner >= 0 && k.exprs [ static_cast < size_t > ( inner ) ].kind == op::CAST )
				inner = k.exprs [ static_cast < size_t > ( inner ) ].a;

			op made = inner >= 0 ? k.exprs [ static_cast < size_t > ( inner ) ].kind : op::CONST;

			if ( made == op::ADD || made == op::SUB ) {

				flush ( wide_live | described_bit ( *cpu, test_reg ) );
				materialize ( test_reg, now );
				test_left = narrowed ( gpr ( test_reg ), test_size ? test_size : width ( ) );

			}

		}

		uint8_t size = test_size ? test_size : width ( );
		uint8_t flag_sign = test_sign >= 0 ? ( test_sign ? SIGNED : UNSIGNED ) : ( rule->sign ? SIGNED : UNSIGNED );
		int32_t left = test_left;
		int32_t right = test_right;

		switch ( rule->cond ) {

			case dcond::EQ: return test_result >= 0 ? k.binary ( op::EQ, test_result, k.constant ( 0, size ), size ) : k.binary ( op::EQ, left, right, size );
			case dcond::NE: return test_result >= 0 ? k.binary ( op::NE, test_result, k.constant ( 0, size ), size ) : k.binary ( op::NE, left, right, size );
			case dcond::LT: return k.binary ( op::LT, left, right, size, flag_sign );
			case dcond::LE: return k.binary ( op::LE, left, right, size, flag_sign );
			case dcond::GT: return k.binary ( op::GT, left, right, size, flag_sign );
			case dcond::GE: return k.binary ( op::GE, left, right, size, flag_sign );
			case dcond::MINUS:
			case dcond::PLUS: {

				const expr& zero = k.exprs [ static_cast < size_t > ( right ) ];
				int32_t value = zero.kind == op::CONST && zero.value == 0 ? left : k.binary ( op::SUB, left, right, size );

				return k.binary ( rule->cond == dcond::MINUS ? op::LT : op::GE, value, k.constant ( 0, size ), size, SIGNED );

			}

			default: return k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );

		}

	}

	if ( !rule || ins.count < 1 )
		return k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );

	if ( rule->form == dform::ZERO_BRANCH && rule->kind == dop::BRANCH && ( rule->cond == dcond::EQ || rule->cond == dcond::NE ) && ins.ops [ 0 ].kind == dkind::REG ) {

		int32_t inner = gpr ( ins.ops [ 0 ].reg );

		while ( inner >= 0 && k.exprs [ static_cast < size_t > ( inner ) ].kind == op::CAST )
			inner = k.exprs [ static_cast < size_t > ( inner ) ].a;

		op made = inner >= 0 ? k.exprs [ static_cast < size_t > ( inner ) ].kind : op::CONST;

		if ( ( made >= op::EQ && made <= op::GE ) || made == op::LNOT )
			return rule->cond == dcond::NE ? inner : k.negate ( inner );

	}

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
		case dcond::MASKED: {

			int64_t code = ins.count > 2 && ins.ops [ 2 ].kind == dkind::IMM ? ins.ops [ 2 ].value : 0;
			op relation = code == 8 ? op::EQ : ( code == 6 ? op::NE : ( code == 4 ? op::LT : ( code == 2 ? op::GT : ( code == 10 ? op::GE : op::LE ) ) ) );

			if ( code != 8 && code != 6 && code != 4 && code != 2 && code != 10 && code != 12 )
				return k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );

			return k.binary ( relation, left, right, size, relation == op::EQ || relation == op::NE ? 0 : sign );

		}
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

	} else if ( ins.count == 1 && ( ins.ops [ 0 ].kind == dkind::REG || ( ins.ops [ 0 ].kind == dkind::MEM && !ins.ops [ 0 ].value && ins.ops [ 0 ].index < 0 && ins.ops [ 0 ].reg >= 0 ) ) ) {

		int32_t aim = gpr ( ins.ops [ 0 ].reg );
		const expr& held = k.exprs [ static_cast < size_t > ( aim ) ];

		if ( held.kind == op::CONST )
			made = k.make ( op::CALL, width ( ), -1, -1, held.value );
		else
			made = k.make ( op::CALL, width ( ), aim, -1, 0 );

	}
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

	if ( cpu->stack_arguments > 0 ) {

		int32_t taken = 0;

		for ( int32_t i = pushes.count ( ) - 1; i >= 0; i-- ) {

			k.args.push ( pushes [ static_cast < size_t > ( i ) ] );
			taken++;

			if ( push_stmts [ static_cast < size_t > ( i ) ] >= 0 )
				k.statements [ static_cast < size_t > ( push_stmts [ static_cast < size_t > ( i ) ] ) ].kind = stmt::NOP;

		}

		pushes.clear ( );
		push_stmts.clear ( );
		k.exprs [ static_cast < size_t > ( made ) ].first_arg = first;
		k.exprs [ static_cast < size_t > ( made ) ].arg_count = taken;
		k.deepen ( made );

		return made;

	}

	int32_t window = described_window ( *cpu, ins );
	uint64_t used = described_used_arguments ( *cpu, call_mask, window );
	base::list < int32_t > list;

	for ( int32_t p = 0; p < cpu->arguments; p++ ) {

		if ( used & described_bit ( *cpu, described_argument ( *cpu, p ) + window ) )
			list.push ( gpr ( described_argument ( *cpu, p ) + window ) );

	}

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

	if ( rule->form == dform::THREE && ins.count == 3 && rule->kind == dop::HIGH && ins.ops [ 1 ].kind == dkind::IMM ) {

		int64_t high = static_cast < int64_t > ( static_cast < int32_t > ( static_cast < uint32_t > ( ins.ops [ 1 ].value ) << ( rule->amount & 31 ) ) );
		int32_t base_value = value_of ( ins.ops [ 2 ], w );

		if ( base_value < 0 )
			return false;

		set_gpr ( target, k.binary ( op::ADD, base_value, k.constant ( high, w ), w ) );

		return true;

	}

	if ( rule->form == dform::TWO && ins.count == 2 && rule->kind == dop::HIGH && ins.ops [ 1 ].kind == dkind::IMM ) {

		uint32_t shifted = static_cast < uint32_t > ( ins.ops [ 1 ].value ) << ( rule->size & 31 );
		int64_t value = w <= 4 ? static_cast < int64_t > ( shifted ) : static_cast < int64_t > ( static_cast < int32_t > ( shifted ) );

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

			case dop::CLEAR:
				value = k.constant ( 0, w );
				break;

			case dop::MOVE:
				value = widen ( narrowed ( gpr ( target ), size ), rule->sign );
				break;

			case dop::SAR:
			case dop::SHR:
			case dop::SHL:
				value = widen ( k.binary ( rule->kind == dop::SHL ? op::SHL : op::SHR, narrowed ( gpr ( target ), size ), k.constant ( rule->amount ? rule->amount : 1, size ), size, rule->kind == dop::SAR ? SIGNED : ( rule->kind == dop::SHR ? UNSIGNED : 0 ) ), false );
				break;

			case dop::NEG:
				value = widen ( k.make ( op::NEG, size, narrowed ( gpr ( target ), size ) ), false );
				break;

			case dop::NOT:
				value = widen ( k.make ( op::NOT, size, narrowed ( gpr ( target ), size ) ), false );
				break;

			case dop::ADD:
			case dop::SUB:
				value = widen ( k.binary ( rule->kind == dop::ADD ? op::ADD : op::SUB, narrowed ( gpr ( target ), size ), k.constant ( rule->amount ? rule->amount : 1, size ), size ), false );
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
		right = ins.ops [ 1 ].kind == dkind::REG ? gpr ( ins.ops [ 1 ].reg ) : value_of ( ins.ops [ 1 ], ( ins.ops [ 1 ].kind == dkind::IMM && rule->kind == dop::MOVE && size < w && !rule->sign ) || ins.ops [ 1 ].kind == dkind::MEM ? size : w );

	} else if ( rule->form == dform::THREE && ins.count == 3 ) {

		left = value_of ( ins.ops [ 1 ], size );
		right = value_of ( ins.ops [ 2 ], ins.ops [ 2 ].kind == dkind::MEM ? size : w );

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

	if ( ( kind == op::AND || kind == op::OR || kind == op::XOR ) && k.exprs [ static_cast < size_t > ( right ) ].kind == op::CONST && size < 8 ) {

		int64_t raw = k.exprs [ static_cast < size_t > ( right ) ].value & static_cast < int64_t > ( ( 1ull << ( size * 8 ) ) - 1 );

		if ( raw & static_cast < int64_t > ( 1ull << ( size * 8 - 1 ) ) )
			right = k.make ( op::CONST, size, -1, -1, raw, UNSIGNED );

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

	retreat_pres ( ins );

	if ( rule->kind == dop::NOP && rule->form != dform::NONE ) {

		advance_posts ( ins );

		return;

	}

	if ( rule->kind == dop::LEA && ins.count == 2 && ins.ops [ 0 ].kind == dkind::REG && ins.ops [ 1 ].kind == dkind::MEM ) {

		int32_t address = place_address ( place_of ( ins.ops [ 1 ] ) );
		const expr& held = k.exprs [ static_cast < size_t > ( address ) ];

		if ( ins.ops [ 0 ].reg == cpu->stack ) {

			if ( held.kind == op::ADDRESS && held.a < 0 && held.value >= 0 && k.vars [ static_cast < size_t > ( held.value ) ].kind != var_kind::REGISTER )
				delta = k.vars [ static_cast < size_t > ( held.value ) ].offset;

			return;

		}

		set_gpr ( ins.ops [ 0 ].reg, address );

		return;

	}

	if ( ( rule->kind == dop::STM || rule->kind == dop::LM ) && ins.count == 3 && ins.ops [ 0 ].kind == dkind::REG && ins.ops [ 1 ].kind == dkind::REG && ins.ops [ 2 ].kind == dkind::MEM ) {

		int32_t limit = cpu->register_count;
		int32_t step_index = 0;

		for ( int32_t r = ins.ops [ 0 ].reg, n = 0; n < limit; r = ( r + 1 ) % limit, n++ ) {

			doperand slot = ins.ops [ 2 ];

			slot.value += static_cast < int64_t > ( step_index ) * width ( );
			step_index++;

			if ( rule->kind == dop::STM ) {

				if ( r != cpu->stack )
					deposit ( place_of ( slot ), width ( ), gpr ( r ), ins.address );

			} else if ( r != cpu->stack )
				set_gpr ( r, fetch ( place_of ( slot ), width ( ), 0 ) );

			if ( r == ins.ops [ 1 ].reg )
				break;

		}

		return;

	}

	if ( rule->kind == dop::PEA && ins.count == 1 && ins.ops [ 0 ].kind == dkind::MEM ) {

		int32_t address = place_address ( place_of ( ins.ops [ 0 ] ) );
		dplace slot;
		int32_t before = k.statements.count ( );

		delta -= width ( );
		slot.stack = true;
		slot.slot = delta;
		deposit ( slot, width ( ), address, ins.address );

		if ( cpu->stack_arguments > 0 && k.statements.count ( ) > before ) {

			pushes.push ( address );
			push_stmts.push ( k.statements.count ( ) - 1 );

		}

		return;

	}

	if ( rule->kind == dop::LINK && ins.count == 2 && ins.ops [ 0 ].kind == dkind::REG && ins.ops [ 1 ].kind == dkind::IMM ) {

		dplace slot;

		delta -= width ( );
		slot.stack = true;
		slot.slot = delta;
		deposit ( slot, width ( ), gpr ( ins.ops [ 0 ].reg ), ins.address );
		regs [ ins.ops [ 0 ].reg ] = k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( delta, unsized_addresses ? 0 : width ( ) ), POINTER );
		reg_at [ ins.ops [ 0 ].reg ] = now;
		reads [ ins.ops [ 0 ].reg ] = 0;
		delta += ins.ops [ 1 ].value;

		return;

	}

	if ( rule->kind == dop::UNLK && ins.count == 1 && ins.ops [ 0 ].kind == dkind::REG ) {

		int64_t offset = 0;
		dplace slot;

		if ( stack_of ( ins.ops [ 0 ].reg, offset ) )
			delta = offset;

		slot.stack = true;
		slot.slot = delta;

		int32_t value = fetch ( slot, width ( ), 0 );

		delta += width ( );
		regs [ ins.ops [ 0 ].reg ] = -1;
		set_gpr ( ins.ops [ 0 ].reg, value );

		return;

	}

	if ( rule->kind == dop::MOVEM && ins.count == 2 ) {

		int32_t list = ins.ops [ 0 ].kind == dkind::LIST ? 0 : ( ins.ops [ 1 ].kind == dkind::LIST ? 1 : -1 );
		const doperand& memory = ins.ops [ 1 - ( list < 0 ? 0 : list ) ];
		uint8_t size = rule->size && rule->size < width ( ) ? rule->size : width ( );

		if ( list >= 0 && memory.kind == dkind::MEM && memory.reg == cpu->stack && ( memory.pre || memory.post ) ) {

			uint64_t mask = static_cast < uint64_t > ( ins.ops [ list ].value );
			dplace slot;

			slot.stack = true;

			if ( memory.pre ) {

				delta += size;

				for ( int32_t r = 63; r >= 0; r-- ) {

					if ( !( ( mask >> r ) & 1 ) )
						continue;

					delta -= size;
					slot.slot = delta;
					deposit ( slot, size, gpr ( r ), ins.address );

				}

			} else {

				for ( int32_t r = 0; r < 64; r++ ) {

					if ( !( ( mask >> r ) & 1 ) )
						continue;

					slot.slot = delta;

					int32_t value = fetch ( slot, size, 0 );

					delta += size;
					set_gpr ( r, value );

				}

			}

			return;

		}

		opaque ( ins, def );

		return;

	}

	if ( rule->kind == dop::SAVE ) {

		int32_t frame_reg = cpu->stack + 16;
		int64_t amount = ins.count == 3 && ins.ops [ 2 ].kind == dkind::IMM ? ins.ops [ 2 ].value : 0;

		if ( frame_reg < machine_slots ) {

			regs [ frame_reg ] = k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( delta, unsized_addresses ? 0 : width ( ) ), POINTER );
			reg_at [ frame_reg ] = now;
			reads [ frame_reg ] = 0;

		}

		delta += amount;

		return;

	}

	if ( rule->kind == dop::RESTORE ) {

		if ( ins.count == 3 && ins.ops [ 0 ].kind == dkind::REG ) {

			int32_t left = value_of ( ins.ops [ 1 ], width ( ) );
			int32_t right = value_of ( ins.ops [ 2 ], width ( ) );
			int32_t target = ins.ops [ 0 ].reg;

			if ( target >= 8 && target < 16 )
				target += 16;

			if ( left >= 0 && right >= 0 )
				set_gpr ( target, k.binary ( op::ADD, left, right, width ( ) ) );

		}

		return;

	}

	if ( rule->flags && rule->kind == dop::SUB && rule->form == dform::THREE && ins.count == 3 ) {

		uint8_t size = rule->size && rule->size < width ( ) ? rule->size : width ( );

		test_left = value_of ( ins.ops [ 1 ], size );
		test_right = value_of ( ins.ops [ 2 ], size );
		test_size = size;
		test_result = -1;
		test_sign = cpu->compare_signs ? 1 : -1;

		if ( ins.ops [ 0 ].kind == dkind::REG && ins.ops [ 0 ].reg == cpu->zero )
			return;

		if ( arithmetic ( ins ) ) {

			if ( ins.ops [ 0 ].kind == dkind::REG )
				test_result = narrowed ( gpr ( ins.ops [ 0 ].reg ), size );

			return;

		}

		opaque ( ins, def );

		return;

	}

	if ( rule->kind == dop::DT && ins.count == 1 && ins.ops [ 0 ].kind == dkind::REG ) {

		uint8_t size = width ( );
		int32_t value = k.binary ( op::SUB, gpr ( ins.ops [ 0 ].reg ), k.constant ( 1, size ), size );

		set_gpr ( ins.ops [ 0 ].reg, value );
		test_expr = k.binary ( op::EQ, gpr ( ins.ops [ 0 ].reg ), k.constant ( 0, size ), size );

		return;

	}

	if ( rule->kind == dop::MOVT && ins.count == 1 && ins.ops [ 0 ].kind == dkind::REG ) {

		if ( test_expr < 0 ) {

			opaque ( ins, def );

			return;

		}

		set_gpr ( ins.ops [ 0 ].reg, k.cast ( test_expr, width ( ), UNSIGNED ) );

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
			advance_posts ( ins );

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
			advance_posts ( ins );

			return;

		}

		case dform::ZERO_BRANCH: {

			if ( ( rule->kind != dop::ADD && rule->kind != dop::SUB ) || ins.count < 1 )
				return;

			drule counter = *rule;
			dins step = ins;

			counter.form = dform::UNARY;
			step.rule = &counter;
			step.count = 1;
			flush ( wide_live );

			if ( step.ops [ 0 ].kind == dkind::MEM ? memory_target ( step ) : arithmetic ( step ) ) {

				if ( step.ops [ 0 ].kind == dkind::REG )
					materialize ( step.ops [ 0 ].reg, ins.address );

				return;

			}

			break;

		}

		case dform::COMPARE_BRANCH:
		case dform::FLAG_BRANCH:
		case dform::TARGET:
		case dform::NONE:
			return;

		default: {

			if ( rule->kind == dop::CMP || rule->kind == dop::TEST ) {

				if ( compare ( ins ) )
					return;

				break;

			}

			if ( rule->kind == dop::PUSH || rule->kind == dop::POP ) {

				if ( stack_move ( ins ) ) {

					advance_posts ( ins );

					return;

				}

				break;

			}

			if ( rule->kind == dop::XOR && rule->form == dform::THREE && ins.count == 3 && ins.ops [ 0 ].kind == dkind::REG && ins.ops [ 1 ].kind == dkind::REG && ins.ops [ 2 ].kind == dkind::REG && ins.ops [ 1 ].reg == ins.ops [ 2 ].reg ) {

				set_gpr ( ins.ops [ 0 ].reg, k.constant ( 0, width ( ) ) );

				return;

			}

			if ( ins.count > 0 && ins.ops [ 0 ].kind == dkind::MEM && ( rule->form == dform::TWO || rule->form == dform::UNARY || ( rule->form == dform::THREE && ins.count == 2 ) ) ) {

				if ( memory_target ( ins ) ) {

					advance_posts ( ins );

					return;

				}

				break;

			}

			if ( arithmetic ( ins ) ) {

				advance_posts ( ins );

				bool sets = rule->kind != dop::MOVE && rule->kind != dop::NOP && rule->kind != dop::SWAP && rule->kind != dop::HIGH;

				if ( ( ( cpu->alu_flags && sets ) || rule->flags || ins.sets_flags ) && ins.count > 0 && ins.ops [ 0 ].kind == dkind::REG ) {

					uint8_t size = rule->size && rule->size < width ( ) ? rule->size : width ( );

					test_source = gpr ( ins.ops [ 0 ].reg );
					test_left = narrowed ( test_source, size );
					test_right = k.constant ( 0, size );
					test_size = size;
					test_result = -1;
					test_sign = cpu->compare_signs ? 1 : -1;
					test_reg = ins.ops [ 0 ].reg;
					test_made = test_left;

				}

				return;

			}

			break;

		}

	}

	opaque ( ins, def );

}