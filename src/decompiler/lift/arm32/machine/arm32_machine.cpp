#include "decompiler/lift/arm32/machine/arm32_machine.h"
#include "decompiler/lift/arm32/callees/arm32_callees.h"
#include "decompiler/lift/arm64/machine/arm64_machine.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/lift/syscalls/syscalls.h"
#include "decompiler/apis/apis.h"
#include "decompiler/prototypes/prototypes.h"
#include "arm32/printer/printer.h"
#include "base/strings/strings.h"

bool decompiler::a32_printer_name ( void* context, uint64_t address, wchar_t* out, int32_t room ) {

	return static_cast < namer* > ( context )->name ( address, true, out, room );

}

void decompiler::arm32_machine::start_block ( ) {

	reset ( );

}

int32_t decompiler::arm32_machine::gpr ( uint32_t reg ) {

	builder& k = *b;

	if ( reg == 13 )
		return k.make ( op::ADDRESS, 4, -1, -1, k.stack_var ( delta, unsized_addresses ? 0 : 4 ), POINTER );

	if ( frame && static_cast < int32_t > ( reg ) == frame_reg )
		return k.make ( op::ADDRESS, 4, -1, -1, k.stack_var ( frame_delta, unsized_addresses ? 0 : 4 ), POINTER );

	if ( reg == 15 )
		return k.constant ( static_cast < int64_t > ( now + 4 ), 4 );

	if ( reg >= 16 )
		return k.constant ( 0, 4 );

	int32_t value = family_value ( static_cast < int32_t > ( reg ) );

	if ( k.exprs [ static_cast < size_t > ( value ) ].size > 4 )
		return k.cast ( value, 4, 0 );

	return value;

}

void decompiler::arm32_machine::set_gpr ( uint32_t reg, int32_t value ) {

	builder& k = *b;

	if ( value < 0 || reg >= 15 )
		return;

	if ( reg == 13 ) {

		int64_t offset = 0;
		const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

		if ( held.kind == op::ADDRESS && held.a < 0 && held.value >= 0 && k.vars [ static_cast < size_t > ( held.value ) ].kind != var_kind::REGISTER )
			offset = k.vars [ static_cast < size_t > ( held.value ) ].offset;
		else if ( held.kind == op::ADD && held.a >= 0 && held.b >= 0 && k.exprs [ static_cast < size_t > ( held.b ) ].kind == op::CONST && k.exprs [ static_cast < size_t > ( held.a ) ].kind == op::ADDRESS && k.exprs [ static_cast < size_t > ( held.a ) ].value >= 0 )
			offset = k.vars [ static_cast < size_t > ( k.exprs [ static_cast < size_t > ( held.a ) ].value ) ].offset + k.exprs [ static_cast < size_t > ( held.b ) ].value;
		else
			return;

		delta = offset;

		return;

	}

	if ( static_cast < int32_t > ( reg ) == frame_reg )
		frame = false;

	if ( k.exprs [ static_cast < size_t > ( value ) ].size > 4 )
		value = k.cast ( value, 4, static_cast < uint8_t > ( k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ) );

	regs [ reg ] = value;
	reg_at [ reg ] = now;
	reads [ reg ] = 0;

	if ( k.exprs [ static_cast < size_t > ( value ) ].depth > 12 )
		materialize ( static_cast < int32_t > ( reg ), 0 );

}

int32_t decompiler::arm32_machine::fp_read ( const arm32::operand& item ) {

	builder& k = *b;

	if ( item.type == arm32::kind::FLOAT ) {

		uint8_t width = item.size == arm32::bank::D ? 8 : 4;

		return k.make ( op::REAL, width, -1, -1, a64_expand_float ( item.value, width ), FLOATING );

	}

	if ( item.type != arm32::kind::FP )
		return k.constant ( 0, 4 );

	if ( item.size == arm32::bank::S && item.reg < 32 ) {

		int32_t value = family_value ( static_cast < int32_t > ( 32 + item.reg ) );

		if ( k.exprs [ static_cast < size_t > ( value ) ].size != 4 || !( k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ) )
			return k.make ( op::CAST, 4, value, -1, 0, FLOATING );

		return value;

	}

	if ( item.size == arm32::bank::D && item.reg < 16 ) {

		int32_t value = family_value ( static_cast < int32_t > ( 32 + item.reg * 2 ) );

		if ( k.exprs [ static_cast < size_t > ( value ) ].size != 8 || !( k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ) )
			return k.make ( op::CAST, 8, value, -1, 0, FLOATING );

		return value;

	}

	if ( item.size == arm32::bank::D && item.reg < 32 )
		return k.var_expr ( high_var ( item.reg - 16 ), 8 );

	return k.make ( op::INTRINSIC, item.size == arm32::bank::D ? 8 : 4, -1, -1, I_FLAGS, FLOATING );

}

int32_t decompiler::arm32_machine::high_var ( uint32_t reg ) {

	builder& k = *b;

	reg &= 15;

	if ( high_vars [ reg ] < 0 ) {

		variable& item = k.vars.emplace ( );

		item.kind = var_kind::REGISTER;
		item.family = -1;
		item.size = 8;
		item.bits = FLOATING;
		high_vars [ reg ] = k.vars.count ( ) - 1;

	}

	return high_vars [ reg ];

}

void decompiler::arm32_machine::vector_block ( const arm32::instruction& ins, a32 kind ) {

	builder& k = *b;

	if ( ins.count < 2 || ins.operands [ 0 ].type != arm32::kind::REG || ins.operands [ 1 ].type != arm32::kind::VLIST ) {

		opaque ( ins, 0 );

		return;

	}

	const arm32::operand& base_reg = ins.operands [ 0 ];
	const arm32::operand& list = ins.operands [ 1 ];
	uint8_t width = list.size == arm32::bank::D ? 8 : 4;
	bool before = ins.name [ 4 ] == 'd' && ins.name [ 5 ] == 'b';
	int64_t total = static_cast < int64_t > ( list.count ) * width;
	int64_t offset = 0;
	bool on_stack = stack_of ( base_reg.reg, offset );
	int32_t address = on_stack ? -1 : gpr ( base_reg.reg );

	for ( uint32_t r = 0; r < list.count; r++ ) {

		arm32::operand reg;
		a32_place where;
		int64_t step = ( before ? -total : 0 ) + static_cast < int64_t > ( r ) * width;

		reg.type = arm32::kind::FP;
		reg.size = list.size;
		reg.reg = static_cast < uint8_t > ( list.reg + r );

		if ( on_stack ) {

			where.stack = true;
			where.slot = offset + step;

		} else
			where.address = step ? k.binary ( op::ADD, address, k.constant ( step, 4 ), 4 ) : address;

		if ( kind == a32::VLDM )
			fp_write ( reg, fetch ( where, width, FLOATING ) );
		else
			deposit ( where, width, fp_read ( reg ), ins.address );

	}

	if ( !base_reg.writeback )
		return;

	if ( base_reg.reg == 13 ) {

		delta += before ? -total : total;

		return;

	}

	set_gpr ( base_reg.reg, k.binary ( before ? op::SUB : op::ADD, on_stack ? gpr ( base_reg.reg ) : address, k.constant ( total, 4 ), 4 ) );
	materialize ( base_reg.reg, ins.address );

}

void decompiler::arm32_machine::fp_write ( const arm32::operand& item, int32_t value ) {

	builder& k = *b;

	if ( value < 0 || item.type != arm32::kind::FP )
		return;

	int32_t slot = -1;
	uint8_t width = 4;

	if ( item.size == arm32::bank::S && item.reg < 32 )
		slot = static_cast < int32_t > ( 32 + item.reg );
	else if ( item.size == arm32::bank::D && item.reg < 16 ) {

		slot = static_cast < int32_t > ( 32 + item.reg * 2 );
		width = 8;

	} else if ( item.size == arm32::bank::D && item.reg < 32 ) {

		if ( k.exprs [ static_cast < size_t > ( value ) ].size != 8 )
			value = k.make ( op::CAST, 8, value, -1, 0, FLOATING );

		flush ( ~0ull );
		emit ( stmt::ASSIGN, k.var_expr ( high_var ( item.reg - 16 ), 8 ), value, now );

		return;

	}

	if ( slot < 0 )
		return;

	if ( k.exprs [ static_cast < size_t > ( value ) ].size != width && k.exprs [ static_cast < size_t > ( value ) ].kind != op::CONST )
		value = k.make ( op::CAST, width, value, -1, 0, FLOATING );

	if ( !( k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ) && k.exprs [ static_cast < size_t > ( value ) ].kind != op::CONST )
		k.exprs [ static_cast < size_t > ( value ) ].bits |= FLOATING;

	regs [ slot ] = value;
	reg_at [ slot ] = now;
	reads [ slot ] = 0;

	if ( item.size == arm32::bank::D )
		regs [ slot + 1 ] = -1;

	if ( k.exprs [ static_cast < size_t > ( value ) ].depth > 12 )
		materialize ( slot, 0 );

}

int32_t decompiler::arm32_machine::shifted ( const arm32::operand& item, int32_t value ) {

	builder& k = *b;

	if ( item.modifier == arm32::shift::NONE )
		return value;

	int32_t amount = item.shift_register ? gpr ( item.shift_reg ) : k.constant ( item.amount, 4 );

	if ( !item.shift_register && !item.amount && item.modifier != arm32::shift::RRX )
		return value;

	switch ( item.modifier ) {

		case arm32::shift::LSL:
			return k.binary ( op::SHL, value, amount, 4 );

		case arm32::shift::LSR:
			return k.binary ( op::SHR, value, amount, 4, UNSIGNED );

		case arm32::shift::ASR:
			return k.binary ( op::SHR, value, amount, 4, SIGNED );

		case arm32::shift::ROR:
			return intrinsic ( I_ROTR, 4, value, amount );

		default:
			return k.binary ( op::SHR, value, k.constant ( 1, 4 ), 4, UNSIGNED );

	}

}

int32_t decompiler::arm32_machine::source ( const arm32::instruction& ins, int32_t index ) {

	builder& k = *b;

	if ( index < 0 || index >= ins.count )
		return k.constant ( 0, 4 );

	const arm32::operand& item = ins.operands [ index ];

	switch ( item.type ) {

		case arm32::kind::REG: {

			int32_t value = item.reg == 15 ? k.constant ( static_cast < int64_t > ( ins.address + ( ins.thumb ? 4 : 8 ) ), 4 ) : gpr ( item.reg );

			return shifted ( item, value );

		}

		case arm32::kind::IMM:
			return k.constant ( static_cast < int64_t > ( static_cast < uint32_t > ( item.value ) ), 4 );

		case arm32::kind::LABEL: {

			uint64_t address = static_cast < uint64_t > ( item.value ) & 0xFFFFFFFFull;

			if ( k.file && address >= 0x1000 && k.file->section_at ( address ) >= 0 )
				return k.make ( op::CONST, 4, -1, -1, static_cast < int64_t > ( address ), POINTER );

			return k.constant ( static_cast < int64_t > ( address ), 4 );

		}

		case arm32::kind::FP:
		case arm32::kind::FLOAT:
			return fp_read ( item );

		default:
			return k.constant ( 0, 4 );

	}

}

bool decompiler::arm32_machine::stack_of ( uint32_t reg, int64_t& offset ) {

	builder& k = *b;

	if ( reg == 13 ) {

		offset = delta;

		return true;

	}

	if ( frame && static_cast < int32_t > ( reg ) == frame_reg ) {

		offset = frame_delta;

		return true;

	}

	if ( reg >= 15 || regs [ reg ] < 0 )
		return false;

	const expr& value = k.exprs [ static_cast < size_t > ( regs [ reg ] ) ];

	if ( value.kind == op::ADDRESS && value.a < 0 && value.value >= 0 && k.vars [ static_cast < size_t > ( value.value ) ].kind != var_kind::REGISTER ) {

		offset = k.vars [ static_cast < size_t > ( value.value ) ].offset;

		return true;

	}

	return false;

}

decompiler::a32_place decompiler::arm32_machine::place ( const arm32::instruction& ins, const arm32::operand& m ) {

	builder& k = *b;
	a32_place out;
	int64_t offset = 0;

	if ( m.type == arm32::kind::LABEL ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( m.value ) & 0xFFFFFFFFull;

		return out;

	}

	bool post = m.mode == arm32::addressing::POST;

	if ( m.has_index ) {

		if ( post ) {

			if ( stack_of ( m.reg, offset ) ) {

				out.stack = true;
				out.slot = offset;

				return out;

			}

			out.address = gpr ( m.reg );

			return out;

		}

		int32_t base = stack_of ( m.reg, offset ) ? k.make ( op::ADDRESS, 4, -1, -1, k.stack_var ( offset, unsized_addresses ? 0 : 4 ), POINTER ) : ( m.reg == 15 ? k.constant ( static_cast < int64_t > ( ins.address + ( ins.thumb ? 4 : 8 ) ), 4 ) : gpr ( m.reg ) );
		arm32::operand index_operand;

		index_operand.type = arm32::kind::REG;
		index_operand.reg = m.index;
		index_operand.modifier = m.modifier;
		index_operand.amount = m.amount;

		int32_t index = shifted ( index_operand, gpr ( m.index ) );
		const expr& bv = k.exprs [ static_cast < size_t > ( base ) ];
		const expr& iv = k.exprs [ static_cast < size_t > ( index ) ];

		if ( bv.kind == op::CONST && iv.kind == op::CONST && !m.subtract ) {

			out.absolute = true;
			out.target = static_cast < uint64_t > ( bv.value + iv.value ) & 0xFFFFFFFFull;

			return out;

		}

		out.address = k.binary ( m.subtract ? op::SUB : op::ADD, base, index, 4 );

		return out;

	}

	int64_t displacement = post ? 0 : m.value;

	if ( m.reg == 15 ) {

		out.absolute = true;
		out.target = ( ( ins.address + ( ins.thumb ? 4 : 8 ) ) & ( ins.thumb ? ~3ull : ~0ull ) ) + static_cast < uint64_t > ( displacement );
		out.target &= 0xFFFFFFFFull;

		return out;

	}

	if ( stack_of ( m.reg, offset ) ) {

		out.stack = true;
		out.slot = offset + displacement;

		return out;

	}

	int32_t value = gpr ( m.reg );
	const expr& known = k.exprs [ static_cast < size_t > ( value ) ];

	if ( known.kind == op::CONST && ( ( known.bits & POINTER ) || ( k.file && k.file->section_at ( static_cast < uint64_t > ( known.value + displacement ) & 0xFFFFFFFFull ) >= 0 ) ) ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( known.value + displacement ) & 0xFFFFFFFFull;

		return out;

	}

	out.address = displacement ? k.binary ( op::ADD, value, k.constant ( displacement, 4 ), 4 ) : value;

	return out;

}

int32_t decompiler::arm32_machine::place_address ( const a32_place& where ) {

	builder& k = *b;

	if ( where.stack )
		return k.make ( op::ADDRESS, 4, -1, -1, k.stack_var ( where.slot, unsized_addresses ? 0 : 4 ), POINTER );

	if ( where.absolute )
		return k.make ( op::CONST, 4, -1, -1, static_cast < int64_t > ( where.target ), POINTER );

	return where.address;

}

int32_t decompiler::arm32_machine::fetch ( const a32_place& where, uint8_t size, uint8_t bits ) {

	builder& k = *b;

	if ( where.stack ) {

		for ( int32_t i = 0; i < k.saved_offsets.count ( ); i++ ) {

			if ( k.saved_offsets [ static_cast < size_t > ( i ) ] == where.slot )
				return k.var_expr ( k.register_var ( k.saved_families [ static_cast < size_t > ( i ) ] ), size );

		}

		int32_t index = k.stack_var ( where.slot, size );

		if ( k.vars [ static_cast < size_t > ( index ) ].kind == var_kind::PARAMETER )
			k.vars [ static_cast < size_t > ( index ) ].bits |= bits & FLOATING;

		int32_t made = k.var_expr ( index, size );

		if ( ( bits & FLOATING ) && !( k.exprs [ static_cast < size_t > ( made ) ].bits & FLOATING ) )
			made = k.make ( op::CAST, size, made, -1, 0, FLOATING | POINTER );

		return made;

	}

	if ( where.absolute ) {

		int64_t known = 0;
		uint64_t offset = 0;

		if ( !( bits & FLOATING ) && size == 4 && k.file->offset_of ( where.target, offset ) && offset + 4 <= k.file->size ) {

			int32_t section = k.file->section_at ( where.target );
			bool constant_pool = section >= 0 && k.file->sections [ static_cast < size_t > ( section ) ].execute;
			bool table = k.db->got_high && where.target >= k.db->got_low && where.target < k.db->got_high;

			if ( constant_pool || table ) {

				uint64_t value = 0;

				for ( uint32_t i = 0; i < 4; i++ )
					value |= static_cast < uint64_t > ( k.file->data [ offset + i ] ) << ( big ? ( 3 - i ) * 8 : i * 8 );

				if ( value >= 0x1000 && k.file->section_at ( value ) >= 0 )
					return k.make ( op::CONST, 4, -1, -1, static_cast < int64_t > ( value ), POINTER );

				if ( constant_pool )
					return k.constant ( static_cast < int64_t > ( static_cast < uint32_t > ( value ) ), 4 );

			}

		}

		if ( ( bits & FLOATING ) && read_only_value ( where.target, size, known ) )
			return k.make ( op::REAL, size, -1, -1, known, FLOATING );

		if ( !( bits & FLOATING ) && read_only_value ( where.target, size, known ) )
			return k.constant ( known, size );

		if ( bits & FLOATING )
			k.float_globals.push ( where.target );

		return k.make ( op::GLOBAL, size, -1, -1, static_cast < int64_t > ( where.target ), bits & FLOATING );

	}

	note_field ( where.address, size, bits & FLOATING );

	return k.make ( op::LOAD, size, where.address, -1, 0, bits & FLOATING );

}

void decompiler::arm32_machine::deposit ( const a32_place& where, uint8_t size, int32_t value, uint64_t at ) {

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

		variable& item = k.vars [ static_cast < size_t > ( index ) ];

		if ( incoming.bits & FLOATING )
			item.bits |= FLOATING;

		emit ( stmt::ASSIGN, k.make ( op::VAR, item.size, -1, -1, index ), value, at );

		return;

	}

	if ( where.absolute ) {

		if ( k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING )
			k.float_globals.push ( where.target );

		emit ( stmt::ASSIGN, k.make ( op::GLOBAL, size, -1, -1, static_cast < int64_t > ( where.target ), k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ), value, at );

		return;

	}

	note_field ( where.address, size, k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING );
	emit ( stmt::STORE, k.make ( op::LOAD, size, where.address, -1, 0, k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ), value, at );

}

void decompiler::arm32_machine::writeback ( const arm32::instruction& ins, const arm32::operand& m ) {

	builder& k = *b;

	if ( m.type != arm32::kind::MEM || m.reg >= 15 )
		return;

	bool post = m.mode == arm32::addressing::POST;

	if ( !post && !m.writeback && m.mode != arm32::addressing::PRE )
		return;

	int32_t step = -1;

	if ( m.has_index ) {

		arm32::operand index_operand;

		index_operand.type = arm32::kind::REG;
		index_operand.reg = m.index;
		index_operand.modifier = m.modifier;
		index_operand.amount = m.amount;
		step = shifted ( index_operand, gpr ( m.index ) );

	} else
		step = k.constant ( m.value, 4 );

	int32_t base = gpr ( m.reg );

	if ( m.reg == 13 ) {

		if ( k.exprs [ static_cast < size_t > ( step ) ].kind == op::CONST )
			delta += m.has_index && m.subtract ? -k.exprs [ static_cast < size_t > ( step ) ].value : k.exprs [ static_cast < size_t > ( step ) ].value;

		return;

	}

	set_gpr ( m.reg, k.binary ( m.has_index && m.subtract ? op::SUB : op::ADD, base, step, 4 ) );
	materialize ( m.reg, ins.address );

}

int32_t decompiler::arm32_machine::float_test ( int32_t cond ) {

	builder& k = *b;
	int32_t a = flag_a;
	int32_t c = flag_b;
	uint8_t size = flag_size;

	switch ( cond ) {

		case 0:
			return k.binary ( op::EQ, a, c, size, FLOATING );

		case 1:
			return k.binary ( op::NE, a, c, size, FLOATING );

		case 3:
		case 4:
		case 11:
			return k.binary ( op::LT, a, c, size, FLOATING );

		case 2:
		case 5:
		case 10:
			return k.binary ( op::GE, a, c, size, FLOATING );

		case 8:
		case 12:
			return k.binary ( op::GT, a, c, size, FLOATING );

		case 9:
		case 13:
			return k.binary ( op::LE, a, c, size, FLOATING );

		case 6:
		case 7: {

			int32_t made = intrinsic ( I_UNORDERED, 1, a, c );

			return cond == 6 ? made : k.negate ( made );

		}

		default:
			return k.constant ( 1, 1 );

	}

}

int32_t decompiler::arm32_machine::test ( int32_t cond ) {

	builder& k = *b;

	if ( cond < 0 || cond >= 14 )
		return k.constant ( 1, 1 );

	if ( flag_c >= 0 ) {

		int32_t chain = flag_c;

		flag_c = -1;

		int32_t inner = test ( cond );

		flag_c = chain;

		if ( cond == chain_code )
			return k.make ( op::LAND, 1, chain, inner );

		if ( ( cond ^ 1 ) == chain_code )
			return k.make ( op::LOR, 1, k.negate ( chain ), inner );

		int32_t saved_kind = flag_kind;
		int32_t saved_a = flag_a;
		int32_t saved_b = flag_b;
		uint8_t saved_size = flag_size;

		flag_kind = outer_kind;
		flag_a = outer_a;
		flag_b = outer_b;
		flag_size = outer_size;
		flag_c = -1;

		int32_t outer = test ( cond );

		flag_kind = saved_kind;
		flag_a = saved_a;
		flag_b = saved_b;
		flag_size = saved_size;
		flag_c = chain;

		int32_t chosen = k.make ( op::TERNARY, 1, chain, inner );

		k.exprs [ static_cast < size_t > ( chosen ) ].c = outer;
		k.deepen ( chosen );

		return chosen;

	}

	if ( flag_kind == 4 )
		return float_test ( cond );

	if ( flag_kind == 2 && ( cond == 2 || cond == 3 || cond == 8 || cond == 9 ) )
		return cond == 2 || cond == 8 ? k.constant ( 0, 1 ) : ( cond == 3 ? k.constant ( 1, 1 ) : condition ( 6 ) );

	return condition ( a64_x86_codes [ cond ] );

}

void decompiler::arm32_machine::assign ( const arm32::instruction& ins, uint32_t reg, int32_t value ) {

	builder& k = *b;

	if ( value < 0 )
		return;

	if ( ins.condition < 14 && ins.control == arm32::flow::NONE && !guarded ) {

		int32_t old = gpr ( reg );
		int32_t chosen = k.make ( op::TERNARY, 4, test ( ins.condition ), value );

		k.exprs [ static_cast < size_t > ( chosen ) ].c = old;
		k.deepen ( chosen );
		value = chosen;

	}

	set_gpr ( reg, value );

}

void decompiler::arm32_machine::forget_calls ( ) {

	uint64_t clobbered = arm32_clobbered ( );

	for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

		if ( clobbered & ( 1ull << slot ) )
			regs [ slot ] = -1;

	}

	flag_kind = 0;
	flag_a = -1;
	flag_b = -1;
	flag_c = -1;

}

int32_t decompiler::arm32_machine::call ( const arm32::instruction& ins, uint64_t target_address ) {

	builder& k = *b;
	int32_t target = -1;
	uint64_t direct = target_address & ~1ull;

	call_void = false;
	call_float = false;

	if ( !direct && ins.count && ins.operands [ 0 ].type == arm32::kind::REG ) {

		target = gpr ( ins.operands [ 0 ].reg );

		const expr& held = k.exprs [ static_cast < size_t > ( target ) ];

		if ( held.kind == op::GLOBAL || ( held.kind == op::CONST && ( held.bits & POINTER ) ) ) {

			direct = static_cast < uint64_t > ( held.value ) & ~1ull;
			target = -1;

		}

	}

	wchar_t name [ 200 ];
	const wchar_t* declared = direct ? k.names->prototype ( direct ) : nullptr;
	int32_t count = -1;

	if ( !declared && direct && k.names->name ( direct, true, name, 200 ) ) {

		declared = api_prototype ( name );
		count = import_arguments ( name );

	}

	c_prototype* shape = nullptr;

	if ( declared ) {

		shape = new c_prototype ( );

		base::writer problem;

		if ( !parse_prototype ( declared, false, *shape, problem ) ) {

			delete shape;
			shape = nullptr;

		}

	}

	uint8_t result_size = 4;
	uint8_t result_bits = 0;

	if ( shape ) {

		call_void = shape->result_type.empty && !shape->result_type.pointer;

		if ( ( shape->result_type.bits & FLOATING ) && hard_float )
			call_float = true;
		else if ( !shape->result_type.pointer && !shape->result_type.empty && shape->result_type.size > 0 && shape->result_type.size < result_size ) {

			result_size = shape->result_type.size;
			result_bits = shape->result_type.bits & ( SIGNED | UNSIGNED );

		}

		if ( shape->result_type.size == 8 && !shape->result_type.pointer )
			result_size = 8;

	}

	int32_t made = k.make ( op::CALL, result_size, target, -1, static_cast < int64_t > ( direct ), result_bits );
	int32_t first = k.args.count ( );
	base::list < int32_t > list;
	int32_t integers = -1;
	int32_t singles = -1;

	for ( int32_t p = 0; p < 4; p++ ) {

		if ( call_mask & ( 1ull << p ) )
			integers = p;

	}

	for ( int32_t p = 0; p < 16; p++ ) {

		if ( call_mask & ( 1ull << ( 32 + p ) ) )
			singles = p;

	}

	auto stack_argument = [ & ] ( int32_t position ) {

		a32_place where;

		where.stack = true;
		where.slot = delta + position * 4;

		return fetch ( where, 4, 0 );

	};

	if ( shape ) {

		int32_t next_integer = 0;
		int32_t next_single = 0;
		int32_t next_stack = 0;

		for ( int32_t p = 0; p < shape->count; p++ ) {

			bool real = ( shape->params [ p ].bits & FLOATING ) && !shape->params [ p ].pointer && hard_float;
			bool wide = shape->params [ p ].size == 8 && !shape->params [ p ].pointer;

			if ( real ) {

				if ( wide ) {

					next_single = ( next_single + 1 ) & ~1;

					arm32::operand reg;

					reg.type = arm32::kind::FP;
					reg.size = arm32::bank::D;
					reg.reg = static_cast < uint8_t > ( next_single / 2 );
					list.push ( next_single < 16 ? fp_read ( reg ) : stack_argument ( next_stack++ ) );
					next_single += 2;

				} else {

					arm32::operand reg;

					reg.type = arm32::kind::FP;
					reg.size = arm32::bank::S;
					reg.reg = static_cast < uint8_t > ( next_single );
					list.push ( next_single < 16 ? fp_read ( reg ) : stack_argument ( next_stack++ ) );
					next_single++;

				}

			} else if ( wide ) {

				next_integer = ( next_integer + 1 ) & ~1;

				if ( next_integer < 4 ) {

					int32_t low = k.cast ( gpr ( static_cast < uint32_t > ( next_integer ) ), 8, UNSIGNED );
					int32_t high = k.binary ( op::SHL, k.cast ( gpr ( static_cast < uint32_t > ( next_integer + 1 ) ), 8, UNSIGNED ), k.constant ( 32, 8 ), 8 );

					list.push ( k.binary ( op::OR, high, low, 8 ) );
					next_integer += 2;

				} else
					list.push ( stack_argument ( next_stack++ ) );

			} else if ( next_integer < 4 )
				list.push ( gpr ( static_cast < uint32_t > ( next_integer++ ) ) );
			else
				list.push ( stack_argument ( next_stack++ ) );

		}

		if ( shape->variadic ) {

			for ( int32_t p = next_integer; p <= integers; p++ )
				list.push ( gpr ( static_cast < uint32_t > ( p ) ) );

		}

	} else {

		if ( count >= 0 && count <= 4 )
			integers = count - 1;

		for ( int32_t p = 0; p <= integers; p++ )
			list.push ( gpr ( static_cast < uint32_t > ( p ) ) );

		for ( int32_t p = 0; p <= singles; p++ ) {

			arm32::operand reg;

			reg.type = arm32::kind::FP;
			reg.size = arm32::bank::S;
			reg.reg = static_cast < uint8_t > ( p );
			list.push ( fp_read ( reg ) );

		}

	}

	delete shape;

	for ( int32_t value : list )
		k.args.push ( value );

	k.exprs [ static_cast < size_t > ( made ) ].first_arg = first;
	k.exprs [ static_cast < size_t > ( made ) ].arg_count = list.count ( );

	for ( int32_t value : list )
		k.exprs [ static_cast < size_t > ( made ) ].depth = base::max ( k.exprs [ static_cast < size_t > ( made ) ].depth, k.exprs [ static_cast < size_t > ( value ) ].depth + 1 );

	if ( target >= 0 )
		k.exprs [ static_cast < size_t > ( made ) ].depth = base::max ( k.exprs [ static_cast < size_t > ( made ) ].depth, k.exprs [ static_cast < size_t > ( target ) ].depth + 1 );

	return made;

}

void decompiler::arm32_machine::finish_call ( const arm32::instruction& ins, int32_t made ) {

	builder& k = *b;

	if ( call_void ) {

		emit ( stmt::EXPR, -1, made, ins.address );

		return;

	}

	bool integer = ( wide_live & 1 ) != 0;
	bool real = hard_float && ( wide_live & ( 1ull << 32 ) ) != 0;

	if ( real && ( call_float || !integer ) ) {

		k.exprs [ static_cast < size_t > ( made ) ].bits |= FLOATING;

		if ( k.exprs [ static_cast < size_t > ( made ) ].size < 8 && ( wide_live & ( 1ull << 33 ) ) )
			k.exprs [ static_cast < size_t > ( made ) ].size = 8;

		regs [ 32 ] = made;
		reg_at [ 32 ] = now;
		materialize ( 32, ins.address );

	} else if ( integer ) {

		if ( k.exprs [ static_cast < size_t > ( made ) ].size == 8 ) {

			regs [ 0 ] = made;
			reg_at [ 0 ] = now;
			materialize ( 0, ins.address );

			int32_t whole = regs [ 0 ] >= 0 ? regs [ 0 ] : family_value ( 0 );

			regs [ 1 ] = k.cast ( k.binary ( op::SHR, whole, k.constant ( 32, 8 ), 8, UNSIGNED ), 4, 0 );
			reg_at [ 1 ] = now;

			return;

		}

		regs [ 0 ] = made;
		reg_at [ 0 ] = now;
		materialize ( 0, ins.address );

	} else
		emit ( stmt::EXPR, -1, made, ins.address );

}

void decompiler::arm32_machine::opaque ( const arm32::instruction& ins, uint64_t def ) {

	builder& k = *b;
	wchar_t text [ 200 ];

	flush ( ~0ull );

	for ( int32_t slot = 0; slot < machine_slots; slot++ )
		materialize ( slot, ins.address );

	arm32::format_text ( ins, text, 200, k.names ? a32_printer_name : nullptr, k.names );
	k.asm_text.push ( base::text ( text ) );

	int32_t made = emit ( stmt::ASM, k.asm_text.count ( ) - 1, -1, ins.address );

	if ( made >= 0 && !( def & 0xFFFFull ) && !( def & a32_float_bits ) )
		k.statements [ static_cast < size_t > ( made ) ].target = 1;

	for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

		if ( def & ( 1ull << slot ) )
			regs [ slot ] = -1;

	}

	if ( arm32_writes_flags ( ins, arm32_kind ( ins ) ) ) {

		flag_kind = 0;
		flag_a = -1;

	}

}

void decompiler::arm32_machine::memory_op ( const arm32::instruction& ins, a32 kind ) {

	builder& k = *b;
	a32_access access = arm32_access ( ins );
	int32_t at = -1;

	for ( int32_t i = 0; i < ins.count && at < 0; i++ ) {

		if ( ins.operands [ i ].type == arm32::kind::MEM || ( ins.operands [ i ].type == arm32::kind::LABEL && ins.operands [ i ].reference ) )
			at = i;

	}

	if ( at < 1 ) {

		opaque ( ins, 0 );

		return;

	}

	const arm32::operand& m = ins.operands [ at ];
	a32_place where = place ( ins, m );
	uint8_t bits = access.sign ? SIGNED : ( access.size < 4 ? UNSIGNED : 0 );

	if ( kind == a32::LOAD ) {

		int32_t first = fetch ( where, access.size, 0 );

		if ( access.size < 4 )
			first = k.cast ( first, 4, bits );

		uint32_t rt = ins.operands [ 0 ].reg;

		if ( access.pair && at >= 2 ) {

			a32_place second = where;

			if ( second.stack )
				second.slot += 4;
			else if ( second.absolute )
				second.target += 4;
			else
				second.address = k.binary ( op::ADD, where.address, k.constant ( 4, 4 ), 4 );

			int32_t high = fetch ( second, 4, 0 );

			assign ( ins, rt, first );
			assign ( ins, ins.operands [ 1 ].reg, high );

		} else if ( rt != 15 )
			assign ( ins, rt, first );

		writeback ( ins, m );

		return;

	}

	int32_t value = source ( ins, 0 );

	if ( access.size < 4 )
		value = k.cast ( value, access.size, 0 );

	if ( ins.condition < 14 && !guarded ) {

		opaque ( ins, 0 );

		return;

	}

	deposit ( where, access.size, value, ins.address );

	if ( access.pair && at >= 2 ) {

		a32_place second = where;

		if ( second.stack )
			second.slot += 4;
		else if ( second.absolute )
			second.target += 4;
		else
			second.address = k.binary ( op::ADD, where.address, k.constant ( 4, 4 ), 4 );

		deposit ( second, 4, source ( ins, 1 ), ins.address );

	}

	writeback ( ins, m );

}

void decompiler::arm32_machine::block_op ( const arm32::instruction& ins, a32 kind ) {

	builder& k = *b;
	uint32_t mask = 0;
	uint32_t base = 13;
	bool writes_back = true;
	bool before = kind == a32::PUSH;

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const arm32::operand& item = ins.operands [ i ];

		if ( item.type == arm32::kind::LIST )
			mask = item.mask;
		else if ( item.type == arm32::kind::REG && ( kind == a32::LDM || kind == a32::STM ) && i == 0 ) {

			base = item.reg;
			writes_back = item.writeback;

		}

	}

	if ( kind == a32::STM && ins.name [ 3 ] == ( 'd' ) && ( ins.name [ 4 ] == 'b' ) )
		before = true;

	if ( kind == a32::STM && ins.name [ 3 ] == 'f' && ins.name [ 4 ] == 'd' )
		before = true;

	int32_t count = 0;

	for ( uint32_t r = 0; r < 16; r++ )
		count += ( mask >> r ) & 1;

	bool storing = kind == a32::PUSH || kind == a32::STM;

	if ( ins.condition < 14 && !guarded ) {

		opaque ( ins, 0 );

		return;

	}

	if ( base == 13 ) {

		int64_t start = before ? delta - count * 4 : delta;
		int32_t position = 0;

		for ( uint32_t r = 0; r < 16; r++ ) {

			if ( !( ( mask >> r ) & 1 ) )
				continue;

			a32_place where;

			where.stack = true;
			where.slot = start + position * 4;
			position++;

			if ( storing )
				deposit ( where, 4, r == 15 ? k.constant ( 0, 4 ) : gpr ( r ), ins.address );
			else if ( r < 15 ) {

				int32_t value = fetch ( where, 4, 0 );

				regs [ r ] = value;
				reg_at [ r ] = now;
				reads [ r ] = 0;

				if ( static_cast < int32_t > ( r ) == frame_reg )
					frame = false;

			}

		}

		if ( writes_back )
			delta = before ? start : delta + count * 4;

		return;

	}

	int32_t address = gpr ( base );
	int32_t position = 0;

	for ( uint32_t r = 0; r < 16; r++ ) {

		if ( !( ( mask >> r ) & 1 ) )
			continue;

		a32_place where;

		where.address = position ? k.binary ( op::ADD, address, k.constant ( before ? ( position - count ) * 4 : position * 4, 4 ), 4 ) : ( before ? k.binary ( op::SUB, address, k.constant ( count * 4, 4 ), 4 ) : address );
		position++;

		if ( storing )
			deposit ( where, 4, gpr ( r ), ins.address );
		else if ( r < 15 )
			set_gpr ( r, fetch ( where, 4, 0 ) );

	}

	if ( writes_back ) {

		set_gpr ( base, k.binary ( before ? op::SUB : op::ADD, address, k.constant ( count * 4, 4 ), 4 ) );
		materialize ( static_cast < int32_t > ( base ), ins.address );

	}

}

bool decompiler::arm32_machine::float_op ( const arm32::instruction& ins, a32 kind ) {

	builder& k = *b;

	if ( ins.condition < 14 && !guarded )
		return false;

	auto width_of = [ & ] ( const arm32::operand& item ) -> uint8_t {

		return item.size == arm32::bank::D ? 8 : 4;

	};

	switch ( kind ) {

		case a32::VLDR:
		case a32::VSTR: {

			if ( ins.count < 2 || ins.operands [ 0 ].type != arm32::kind::FP )
				return false;

			a32_place where = place ( ins, ins.operands [ 1 ] );
			uint8_t width = width_of ( ins.operands [ 0 ] );

			if ( kind == a32::VLDR )
				fp_write ( ins.operands [ 0 ], fetch ( where, width, FLOATING ) );
			else
				deposit ( where, width, fp_read ( ins.operands [ 0 ] ), ins.address );

			return true;

		}

		case a32::VMOV: {

			if ( ins.count == 2 ) {

				const arm32::operand& to = ins.operands [ 0 ];
				const arm32::operand& from = ins.operands [ 1 ];

				if ( to.type == arm32::kind::FP && ( from.type == arm32::kind::FP || from.type == arm32::kind::FLOAT ) ) {

					fp_write ( to, fp_read ( from ) );

					return true;

				}

				if ( to.type == arm32::kind::FP && from.type == arm32::kind::IMM && to.size != arm32::bank::Q ) {

					uint64_t lane = static_cast < uint64_t > ( from.value ) & 0xFFFFFFFFull;
					uint64_t bits = to.size == arm32::bank::D ? ( lane << 32 ) | lane : lane;

					if ( ins.name [ 6 ] == '6' )
						bits = static_cast < uint64_t > ( from.value );

					fp_write ( to, k.make ( op::REAL, to.size == arm32::bank::D ? 8 : 4, -1, -1, static_cast < int64_t > ( bits ), FLOATING ) );

					return true;

				}

				if ( to.type == arm32::kind::FP && from.type == arm32::kind::REG && to.size == arm32::bank::S ) {

					fp_write ( to, k.make ( op::CAST, 4, gpr ( from.reg ), -1, 0, FLOATING | POINTER ) );

					return true;

				}

				if ( to.type == arm32::kind::REG && from.type == arm32::kind::FP && from.size == arm32::bank::S ) {

					int32_t held = fp_read ( from );
					const expr& wrapped = k.exprs [ static_cast < size_t > ( held ) ];

					if ( wrapped.kind == op::CAST && wrapped.bits == ( FLOATING | POINTER ) && wrapped.a >= 0 && !( k.exprs [ static_cast < size_t > ( wrapped.a ) ].bits & FLOATING ) )
						set_gpr ( to.reg, wrapped.a );
					else
						set_gpr ( to.reg, k.make ( op::CAST, 4, held, -1, 0, POINTER ) );

					return true;

				}

			}

			if ( ins.count == 3 && ins.operands [ 0 ].type == arm32::kind::FP && ins.operands [ 0 ].size == arm32::bank::D && ins.operands [ 1 ].type == arm32::kind::REG && ins.operands [ 2 ].type == arm32::kind::REG ) {

				int32_t low = k.cast ( gpr ( ins.operands [ 1 ].reg ), 8, UNSIGNED );
				int32_t high = k.binary ( op::SHL, k.cast ( gpr ( ins.operands [ 2 ].reg ), 8, UNSIGNED ), k.constant ( 32, 8 ), 8 );

				fp_write ( ins.operands [ 0 ], k.make ( op::CAST, 8, k.binary ( op::OR, high, low, 8 ), -1, 0, FLOATING | POINTER ) );

				return true;

			}

			if ( ins.count == 3 && ins.operands [ 0 ].type == arm32::kind::REG && ins.operands [ 1 ].type == arm32::kind::REG && ins.operands [ 2 ].type == arm32::kind::FP && ins.operands [ 2 ].size == arm32::bank::D ) {

				int32_t whole = k.make ( op::CAST, 8, fp_read ( ins.operands [ 2 ] ), -1, 0, POINTER );

				set_gpr ( ins.operands [ 0 ].reg, k.cast ( whole, 4, 0 ) );
				set_gpr ( ins.operands [ 1 ].reg, k.cast ( k.binary ( op::SHR, whole, k.constant ( 32, 8 ), 8, UNSIGNED ), 4, 0 ) );

				return true;

			}

			return false;

		}

		case a32::VADD:
		case a32::VSUB:
		case a32::VMUL:
		case a32::VDIV: {

			if ( ins.count < 2 || ins.operands [ 0 ].type != arm32::kind::FP )
				return false;

			const arm32::operand& to = ins.operands [ 0 ];
			int32_t left = fp_read ( ins.count == 3 ? ins.operands [ 1 ] : to );
			int32_t right = fp_read ( ins.operands [ ins.count == 3 ? 2 : 1 ] );
			op kind_op = kind == a32::VADD ? op::ADD : ( kind == a32::VSUB ? op::SUB : ( kind == a32::VMUL ? op::MUL : op::DIV ) );

			fp_write ( to, k.binary ( kind_op, left, right, width_of ( to ), FLOATING ) );

			return true;

		}

		case a32::VMLA:
		case a32::VMLS: {

			if ( ins.count != 3 || ins.operands [ 0 ].type != arm32::kind::FP || ins.operands [ 0 ].size == arm32::bank::Q )
				return false;

			const arm32::operand& to = ins.operands [ 0 ];
			uint8_t width = width_of ( to );
			int32_t product = k.binary ( op::MUL, fp_read ( ins.operands [ 1 ] ), fp_read ( ins.operands [ 2 ] ), width, FLOATING );

			fp_write ( to, k.binary ( kind == a32::VMLA ? op::ADD : op::SUB, fp_read ( to ), product, width, FLOATING ) );

			return true;

		}

		case a32::VNEG:
		case a32::VABS:
		case a32::VSQRT: {

			if ( ins.count != 2 || ins.operands [ 0 ].type != arm32::kind::FP )
				return false;

			const arm32::operand& to = ins.operands [ 0 ];
			uint8_t width = width_of ( to );
			int32_t value = fp_read ( ins.operands [ 1 ] );

			if ( kind == a32::VNEG )
				value = k.make ( op::NEG, width, value, -1, 0, FLOATING );
			else
				value = intrinsic ( kind == a32::VABS ? ( width == 8 ? I_FABS : I_FABSF ) : ( width == 8 ? I_SQRT : I_SQRTF ), width, value );

			k.exprs [ static_cast < size_t > ( value ) ].bits |= FLOATING;
			fp_write ( to, value );

			return true;

		}

		case a32::VCMP: {

			if ( ins.count < 2 || ins.operands [ 0 ].type != arm32::kind::FP )
				return false;

			int32_t left = fp_read ( ins.operands [ 0 ] );
			int32_t right = ins.operands [ 1 ].type == arm32::kind::IMM || ins.operands [ 1 ].type == arm32::kind::FLOAT ? k.make ( op::REAL, width_of ( ins.operands [ 0 ] ), -1, -1, 0, FLOATING ) : fp_read ( ins.operands [ 1 ] );

			set_flags ( 4, left, right, width_of ( ins.operands [ 0 ] ) );

			return true;

		}

		case a32::VMRS:
			return true;

		case a32::VCVT: {

			if ( ins.count < 2 || ins.operands [ 0 ].type != arm32::kind::FP || ins.operands [ 1 ].type != arm32::kind::FP )
				return false;

			const char* name = ins.name;
			const char* first = nullptr;
			const char* second = nullptr;

			for ( int32_t i = 0; name [ i ]; i++ ) {

				if ( name [ i ] == '.' ) {

					if ( !first )
						first = name + i + 1;
					else if ( !second )
						second = name + i + 1;

				}

			}

			if ( !first || !second )
				return false;

			const arm32::operand& to = ins.operands [ 0 ];
			int32_t value = fp_read ( ins.operands [ 1 ] );
			bool from_float = second [ 0 ] == 'f';
			bool to_float = first [ 0 ] == 'f';
			uint8_t width = width_of ( to );

			if ( !from_float ) {

				const expr& wrapped = k.exprs [ static_cast < size_t > ( value ) ];

				if ( wrapped.kind == op::CAST && wrapped.bits == ( FLOATING | POINTER ) && wrapped.a >= 0 && !( k.exprs [ static_cast < size_t > ( wrapped.a ) ].bits & FLOATING ) )
					value = k.cast ( wrapped.a, 4, second [ 0 ] == 's' ? SIGNED : UNSIGNED );
				else
					value = k.make ( op::CAST, 4, value, -1, 0, ( second [ 0 ] == 's' ? SIGNED : UNSIGNED ) | POINTER );

			}

			if ( to_float )
				value = k.make ( op::CAST, width, value, -1, 0, FLOATING );
			else {

				value = k.make ( op::CAST, 4, value, -1, 0, first [ 0 ] == 's' ? SIGNED : UNSIGNED );
				value = k.make ( op::CAST, 4, value, -1, 0, FLOATING | POINTER );

			}

			fp_write ( to, value );

			return true;

		}

		case a32::VPUSH:
		case a32::VPOP: {

			if ( !ins.count || ins.operands [ 0 ].type != arm32::kind::VLIST )
				return false;

			const arm32::operand& list = ins.operands [ 0 ];
			uint8_t width = list.size == arm32::bank::D ? 8 : 4;
			int64_t start = kind == a32::VPUSH ? delta - list.count * width : delta;

			for ( uint32_t r = 0; r < list.count; r++ ) {

				arm32::operand reg;
				a32_place where;

				reg.type = arm32::kind::FP;
				reg.size = list.size;
				reg.reg = static_cast < uint8_t > ( list.reg + r );
				where.stack = true;
				where.slot = start + r * width;

				if ( kind == a32::VPUSH )
					deposit ( where, width, fp_read ( reg ), ins.address );
				else
					fp_write ( reg, fetch ( where, width, FLOATING ) );

			}

			delta = kind == a32::VPUSH ? start : delta + list.count * width;

			return true;

		}

		default:
			return false;

	}

}

bool decompiler::arm32_machine::integer_op ( const arm32::instruction& ins, a32 kind ) {

	builder& k = *b;

	if ( !ins.count )
		return false;

	const arm32::operand& first = ins.operands [ 0 ];
	uint32_t rd = first.type == arm32::kind::REG ? first.reg : 16;
	bool two = ins.count == 2;
	int32_t left = -1;
	int32_t right = -1;

	auto operands_two = [ & ] ( ) {

		left = two ? gpr ( rd ) : source ( ins, 1 );
		right = source ( ins, two ? 1 : 2 );

	};

	auto finish = [ & ] ( int32_t value, int32_t flag_kind_value, int32_t fa, int32_t fb ) {

		if ( ins.flags && ins.condition >= 14 )
			set_flags ( flag_kind_value, fa, fb, 4 );

		assign ( ins, rd, value );

	};

	switch ( kind ) {

		case a32::MOV: {

			int32_t value = source ( ins, 1 );

			if ( rd == 15 )
				return true;

			if ( rd == 13 ) {

				set_gpr ( 13, value );

				return true;

			}

			if ( ins.count == 2 && ins.operands [ 1 ].type == arm32::kind::REG && ins.operands [ 1 ].reg == 13 && ( rd == 7 || rd == 11 ) && !ins.flags ) {

				frame = true;
				frame_delta = delta;
				frame_reg = static_cast < int32_t > ( rd );

				return true;

			}

			finish ( value, 2, value, value );

			return true;

		}

		case a32::MVN: {

			int32_t value = k.make ( op::NOT, 4, source ( ins, 1 ) );

			finish ( value, 2, value, value );

			return true;

		}

		case a32::MOVW:
			assign ( ins, rd, source ( ins, 1 ) );
			return true;

		case a32::MOVT: {

			int32_t low = k.binary ( op::AND, gpr ( rd ), k.constant ( 0xFFFF, 4 ), 4 );
			int32_t high = k.constant ( static_cast < int64_t > ( ( static_cast < uint64_t > ( ins.operands [ 1 ].value ) & 0xFFFF ) << 16 ), 4 );
			int32_t value = k.binary ( op::OR, high, low, 4 );
			const expr& folded = k.exprs [ static_cast < size_t > ( value ) ];

			if ( folded.kind == op::CONST && k.file && static_cast < uint64_t > ( folded.value ) >= 0x1000 && k.file->section_at ( static_cast < uint64_t > ( folded.value ) & 0xFFFFFFFFull ) >= 0 )
				k.exprs [ static_cast < size_t > ( value ) ].bits |= POINTER;

			assign ( ins, rd, value );

			return true;

		}

		case a32::ADR:
			assign ( ins, rd, source ( ins, 1 ) );
			return true;

		case a32::ADD:
		case a32::SUB: {

			uint32_t rn = two ? rd : ( ins.operands [ 1 ].type == arm32::kind::REG ? ins.operands [ 1 ].reg : 16 );
			int32_t amount = source ( ins, two ? 1 : 2 );
			const expr& known = k.exprs [ static_cast < size_t > ( amount ) ];
			int64_t offset = 0;

			if ( rd == 13 && rn == 13 && known.kind == op::CONST ) {

				delta += kind == a32::ADD ? known.value : -known.value;

				return true;

			}

			if ( rd == 13 && rn != 13 && stack_of ( rn, offset ) && known.kind == op::CONST ) {

				delta = offset + ( kind == a32::ADD ? known.value : -known.value );

				return true;

			}

			if ( ( rd == 7 || rd == 11 ) && rn == 13 && known.kind == op::CONST && kind == a32::ADD && !ins.flags ) {

				frame = true;
				frame_delta = delta + known.value;
				frame_reg = static_cast < int32_t > ( rd );

				return true;

			}

			if ( rn < 15 && stack_of ( rn, offset ) && known.kind == op::CONST && !ins.flags ) {

				int64_t moved = offset + ( kind == a32::ADD ? known.value : -known.value );

				assign ( ins, rd, k.make ( op::ADDRESS, 4, -1, -1, k.stack_var ( moved, unsized_addresses ? 0 : 4 ), POINTER ) );

				return true;

			}

			operands_two ( );

			int32_t value = k.binary ( kind == a32::ADD ? op::ADD : op::SUB, left, right, 4 );
			const expr& folded = k.exprs [ static_cast < size_t > ( value ) ];

			if ( folded.kind == op::CONST && k.file && static_cast < uint64_t > ( folded.value ) >= 0x1000 && k.file->section_at ( static_cast < uint64_t > ( folded.value ) & 0xFFFFFFFFull ) >= 0 )
				k.exprs [ static_cast < size_t > ( value ) ].bits |= POINTER;

			if ( kind == a32::SUB )
				finish ( value, 1, left, right );
			else
				finish ( value, 3, value, -1 );

			if ( ins.flags && ( ins.condition >= 14 || guarded ) )
				flag_result = value;

			return true;

		}

		case a32::RSB: {

			operands_two ( );

			const expr& zero = k.exprs [ static_cast < size_t > ( right ) ];
			int32_t value = zero.kind == op::CONST && zero.value == 0 ? k.make ( op::NEG, 4, left ) : k.binary ( op::SUB, right, left, 4 );

			finish ( value, 1, right, left );

			return true;

		}

		case a32::ADC:
		case a32::SBC: {

			operands_two ( );

			int32_t carry = k.cast ( test ( 2 ), 4, UNSIGNED );
			int32_t value = kind == a32::ADC ? k.binary ( op::ADD, k.binary ( op::ADD, left, right, 4 ), carry, 4 ) : k.binary ( op::SUB, k.binary ( op::SUB, left, right, 4 ), k.binary ( op::SUB, k.constant ( 1, 4 ), carry, 4 ), 4 );

			finish ( value, 3, value, -1 );

			return true;

		}

		case a32::AND:
		case a32::ORR:
		case a32::EOR:
		case a32::BIC:
		case a32::ORN: {

			operands_two ( );

			if ( kind == a32::BIC || kind == a32::ORN )
				right = k.make ( op::NOT, 4, right );

			int32_t value = k.binary ( kind == a32::AND || kind == a32::BIC ? op::AND : ( kind == a32::EOR ? op::XOR : op::OR ), left, right, 4 );

			finish ( value, 2, value, value );

			return true;

		}

		case a32::CMP:
			set_flags ( 1, source ( ins, 0 ), source ( ins, 1 ), 4 );
			return true;

		case a32::CMN:
			set_flags ( 1, source ( ins, 0 ), k.make ( op::NEG, 4, source ( ins, 1 ) ), 4 );
			return true;

		case a32::TST:
			set_flags ( 2, source ( ins, 0 ), source ( ins, 1 ), 4 );
			return true;

		case a32::TEQ: {

			int32_t value = k.binary ( op::XOR, source ( ins, 0 ), source ( ins, 1 ), 4 );

			set_flags ( 2, value, value, 4 );

			return true;

		}

		case a32::LSL:
		case a32::LSR:
		case a32::ASR:
		case a32::ROR: {

			operands_two ( );

			int32_t value = kind == a32::LSL ? k.binary ( op::SHL, left, right, 4 ) : ( kind == a32::LSR ? k.binary ( op::SHR, left, right, 4, UNSIGNED ) : ( kind == a32::ASR ? k.binary ( op::SHR, left, right, 4, SIGNED ) : intrinsic ( I_ROTR, 4, left, right ) ) );

			finish ( value, 2, value, value );

			return true;

		}

		case a32::MUL: {

			operands_two ( );

			int32_t value = k.binary ( op::MUL, left, right, 4 );

			finish ( value, 2, value, value );

			return true;

		}

		case a32::MLA:
		case a32::MLS: {

			if ( ins.count != 4 )
				return false;

			int32_t product = k.binary ( op::MUL, source ( ins, 1 ), source ( ins, 2 ), 4 );
			int32_t value = kind == a32::MLA ? k.binary ( op::ADD, product, source ( ins, 3 ), 4 ) : k.binary ( op::SUB, source ( ins, 3 ), product, 4 );

			finish ( value, 2, value, value );

			return true;

		}

		case a32::UMULL:
		case a32::SMULL:
		case a32::UMLAL:
		case a32::SMLAL: {

			if ( ins.count != 4 || ins.operands [ 1 ].type != arm32::kind::REG )
				return false;

			uint8_t sign = kind == a32::SMULL || kind == a32::SMLAL ? SIGNED : UNSIGNED;
			int32_t product = k.binary ( op::MUL, k.cast ( source ( ins, 2 ), 8, sign ), k.cast ( source ( ins, 3 ), 8, sign ), 8, sign );

			if ( kind == a32::UMLAL || kind == a32::SMLAL ) {

				int32_t low = k.cast ( gpr ( rd ), 8, UNSIGNED );
				int32_t high = k.binary ( op::SHL, k.cast ( gpr ( ins.operands [ 1 ].reg ), 8, UNSIGNED ), k.constant ( 32, 8 ), 8 );

				product = k.binary ( op::ADD, product, k.binary ( op::OR, high, low, 8 ), 8 );

			}

			assign ( ins, rd, k.cast ( product, 4, 0 ) );
			assign ( ins, ins.operands [ 1 ].reg, k.cast ( k.binary ( op::SHR, product, k.constant ( 32, 8 ), 8, UNSIGNED ), 4, 0 ) );

			return true;

		}

		case a32::SDIV:
		case a32::UDIV: {

			operands_two ( );
			assign ( ins, rd, k.binary ( op::DIV, left, right, 4, kind == a32::SDIV ? SIGNED : UNSIGNED ) );

			return true;

		}

		case a32::CLZ:
			assign ( ins, rd, intrinsic ( I_CLZ, 4, source ( ins, 1 ) ) );
			return true;

		case a32::REV:
			assign ( ins, rd, intrinsic ( I_BSWAP32, 4, source ( ins, 1 ) ) );
			return true;

		case a32::REV16:
			assign ( ins, rd, intrinsic ( I_REV16, 4, source ( ins, 1 ) ) );
			return true;

		case a32::RBIT:
			assign ( ins, rd, intrinsic ( I_RBIT, 4, source ( ins, 1 ) ) );
			return true;

		case a32::UXTB:
		case a32::UXTH:
		case a32::SXTB:
		case a32::SXTH: {

			uint8_t width = kind == a32::UXTB || kind == a32::SXTB ? 1 : 2;
			uint8_t sign = kind == a32::SXTB || kind == a32::SXTH ? SIGNED : UNSIGNED;

			assign ( ins, rd, k.cast ( k.cast ( source ( ins, 1 ), width, 0 ), 4, sign ) );

			return true;

		}

		case a32::UXTAB:
		case a32::UXTAH:
		case a32::SXTAB:
		case a32::SXTAH: {

			if ( ins.count < 3 )
				return false;

			uint8_t width = kind == a32::UXTAB || kind == a32::SXTAB ? 1 : 2;
			uint8_t sign = kind == a32::SXTAB || kind == a32::SXTAH ? SIGNED : UNSIGNED;
			int32_t extended = k.cast ( k.cast ( source ( ins, 2 ), width, 0 ), 4, sign );

			assign ( ins, rd, k.binary ( op::ADD, source ( ins, 1 ), extended, 4 ) );

			return true;

		}

		case a32::UBFX:
		case a32::SBFX: {

			if ( ins.count != 4 )
				return false;

			int64_t low = ins.operands [ 2 ].value;
			int64_t width = ins.operands [ 3 ].value;
			int32_t value = source ( ins, 1 );

			if ( kind == a32::UBFX ) {

				value = low ? k.binary ( op::SHR, value, k.constant ( low, 4 ), 4, UNSIGNED ) : value;
				value = width < 32 ? k.binary ( op::AND, value, k.constant ( static_cast < int64_t > ( ( 1ull << width ) - 1 ), 4 ), 4 ) : value;

			} else {

				value = k.binary ( op::SHL, value, k.constant ( 32 - low - width, 4 ), 4 );
				value = k.binary ( op::SHR, value, k.constant ( 32 - width, 4 ), 4, SIGNED );

			}

			assign ( ins, rd, value );

			return true;

		}

		case a32::BFI:
		case a32::BFC: {

			int32_t lsb_index = kind == a32::BFI ? 2 : 1;

			if ( ins.count != lsb_index + 2 )
				return false;

			int64_t low = ins.operands [ lsb_index ].value;
			int64_t width = ins.operands [ lsb_index + 1 ].value;
			uint64_t field = ( ( width >= 32 ? 0xFFFFFFFFull : ( 1ull << width ) - 1 ) << low ) & 0xFFFFFFFFull;
			int32_t kept = k.binary ( op::AND, gpr ( rd ), k.constant ( static_cast < int64_t > ( ~field & 0xFFFFFFFFull ), 4 ), 4 );
			int32_t value = kept;

			if ( kind == a32::BFI ) {

				int32_t inserted = k.binary ( op::AND, k.binary ( op::SHL, source ( ins, 1 ), k.constant ( low, 4 ), 4 ), k.constant ( static_cast < int64_t > ( field ), 4 ), 4 );

				value = k.binary ( op::OR, kept, inserted, 4 );

			}

			assign ( ins, rd, value );

			return true;

		}

		default:
			return false;

	}

}

void decompiler::arm32_machine::step ( const arm32::instruction& ins, a32 kind, uint64_t live_after, uint64_t def ) {

	now = ins.address;
	wide_live = live_after;

	switch ( kind ) {

		case a32::IT:
		case a32::NOP:
		case a32::BARRIER:
			return;

		case a32::LOAD:
		case a32::STORE: {

			a32_access access = arm32_access ( ins );

			if ( access.exclusive && kind == a32::LOAD && ins.count >= 2 && ins.operands [ ins.count - 1 ].type == arm32::kind::MEM && ( ins.condition >= 14 || guarded ) ) {

				builder& k = *b;
				int32_t address = place_address ( place ( ins, ins.operands [ ins.count - 1 ] ) );

				flush ( ~0ull );

				if ( access.pair && ins.count >= 3 ) {

					variable& made = k.vars.emplace ( );

					made.kind = var_kind::REGISTER;
					made.family = -1;
					made.size = 8;

					int32_t temp = k.vars.count ( ) - 1;

					emit ( stmt::ASSIGN, k.var_expr ( temp, 8 ), intrinsic ( I_LDREXD, 8, address ), ins.address );

					int32_t value = k.var_expr ( temp, 8 );

					set_gpr ( ins.operands [ 0 ].reg, k.cast ( value, 4, 0 ) );
					materialize ( ins.operands [ 0 ].reg, ins.address );
					set_gpr ( ins.operands [ 1 ].reg, k.cast ( k.binary ( op::SHR, value, k.constant ( 32, 8 ), 8, UNSIGNED ), 4, 0 ) );

				} else {

					int32_t value = intrinsic ( I_LDREX, access.size, address );

					set_gpr ( ins.operands [ 0 ].reg, access.size < 4 ? k.cast ( value, 4, UNSIGNED ) : value );
					materialize ( ins.operands [ 0 ].reg, ins.address );

				}

				return;

			}

			if ( access.exclusive ) {

				opaque ( ins, def );

				return;

			}

			memory_op ( ins, kind );

			return;

		}

		case a32::PUSH:
		case a32::POP:
		case a32::LDM:
		case a32::STM:
			block_op ( ins, kind );
			return;

		case a32::VLDM:
		case a32::VSTM:

			if ( ins.condition < 14 && !guarded )
				opaque ( ins, def );
			else
				vector_block ( ins, kind );

			return;

		case a32::BL:
		case a32::BLX: {

			flush ( ~0ull );

			int32_t made = call ( ins, ins.direct ( ) ? ins.target ( ) : 0 );

			forget_calls ( );
			finish_call ( ins, made );

			return;

		}

		case a32::SVC: {

			builder& k = *b;

			flush ( ~0ull );

			int32_t number = family_value ( 7 );
			const expr& held = k.exprs [ static_cast < size_t > ( number ) ];
			int32_t args = 0;
			int32_t id = held.kind == op::CONST && k.file && k.file->type == loader::format::ELF32 ? table_syscall_id ( 0, held.value, args ) : -1;

			if ( id < 0 ) {

				opaque ( ins, def );

				return;

			}

			int32_t made = k.make ( op::INTRINSIC, 4, -1, -1, id, 0 );
			int32_t first_arg = k.args.count ( );
			int32_t taken = args < 7 ? args : 7;

			for ( int32_t i = 0; i < taken; i++ )
				k.args.push ( gpr ( static_cast < uint32_t > ( i ) ) );

			k.exprs [ static_cast < size_t > ( made ) ].first_arg = first_arg;
			k.exprs [ static_cast < size_t > ( made ) ].arg_count = taken;
			k.deepen ( made );

			if ( live_after & 1 ) {

				regs [ 0 ] = made;
				reg_at [ 0 ] = now;
				materialize ( 0, ins.address );

			} else {

				emit ( stmt::EXPR, -1, made, ins.address );
				regs [ 0 ] = -1;

			}

			return;

		}

		default:
			break;

	}

	if ( ins.control != arm32::flow::NONE )
		return;

	if ( kind == a32::OTHER && arm32_base_is ( ins, "mrc" ) && ins.count >= 6 && ins.operands [ 0 ].type == arm32::kind::COPROC && ins.operands [ 0 ].value == 15 && ins.operands [ 2 ].type == arm32::kind::REG && ins.operands [ 3 ].value == 13 && ins.operands [ 4 ].value == 0 && ins.operands [ 5 ].value == 3 ) {

		assign ( ins, ins.operands [ 2 ].reg, intrinsic ( I_THREAD_POINTER, 4, -1 ) );

		return;

	}

	if ( kind == a32::OTHER && ins.name [ 0 ] == 's' && ins.name [ 1 ] == 't' && ins.name [ 2 ] == 'r' && ins.name [ 3 ] == 'e' && ins.name [ 4 ] == 'x' && ins.count >= 3 && ins.operands [ ins.count - 1 ].type == arm32::kind::MEM && ( ins.condition >= 14 || guarded ) ) {

		builder& k = *b;
		bool pair = ins.name [ 5 ] == 'd';
		int32_t address = place_address ( place ( ins, ins.operands [ ins.count - 1 ] ) );
		int32_t value = source ( ins, 1 );

		if ( pair && ins.count >= 4 ) {

			int32_t high = k.binary ( op::SHL, k.cast ( source ( ins, 2 ), 8, UNSIGNED ), k.constant ( 32, 8 ), 8 );

			value = k.binary ( op::OR, high, k.cast ( value, 8, UNSIGNED ), 8 );

		}

		flush ( ~0ull );
		set_gpr ( ins.operands [ 0 ].reg, intrinsic ( pair ? I_STREXD : I_STREX, 4, value, address ) );
		materialize ( ins.operands [ 0 ].reg, ins.address );

		return;

	}

	if ( ( kind == a32::CMP || kind == a32::CMN || kind == a32::TST || kind == a32::TEQ ) && ins.condition < 14 ) {

		int32_t chain = test ( ins.condition );

		outer_kind = flag_kind;
		outer_a = flag_a;
		outer_b = flag_b;
		outer_size = flag_size;
		integer_op ( ins, kind );
		flag_c = chain;
		chain_code = ins.condition;

		return;

	}

	if ( integer_op ( ins, kind ) )
		return;

	if ( float_op ( ins, kind ) )
		return;

	opaque ( ins, def );

}