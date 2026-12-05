#include "decompiler/lift/riscv/machine/riscv_machine.h"
#include "decompiler/lift/riscv/callees/riscv_callees.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/lift/syscalls/syscalls.h"
#include "decompiler/apis/apis.h"
#include "decompiler/prototypes/prototypes.h"
#include "riscv/printer/printer.h"
#include "base/strings/strings.h"

bool decompiler::rv_printer_name ( void* context, uint64_t address, wchar_t* out, int32_t room ) {

	return static_cast < namer* > ( context )->name ( address, true, out, room );

}

void decompiler::riscv_machine::start_block ( ) {

	reset ( );

}

uint8_t decompiler::riscv_machine::width ( ) const {

	return wide ? 8 : 4;

}

int32_t decompiler::riscv_machine::gpr ( uint32_t reg ) {

	builder& k = *b;

	if ( !reg || reg >= 32 )
		return k.constant ( 0, width ( ) );

	if ( reg == 2 )
		return k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( delta, unsized_addresses ? 0 : width ( ) ), POINTER );

	if ( reg == 8 && frame )
		return k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( frame_delta, unsized_addresses ? 0 : width ( ) ), POINTER );

	int32_t value = family_value ( static_cast < int32_t > ( reg ) );

	if ( k.exprs [ static_cast < size_t > ( value ) ].size > width ( ) )
		return k.cast ( value, width ( ), 0 );

	return value;

}

void decompiler::riscv_machine::set_gpr ( uint32_t reg, int32_t value ) {

	builder& k = *b;

	if ( value < 0 || !reg || reg >= 32 )
		return;

	if ( reg == 2 ) {

		int64_t offset = 0;
		const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

		if ( held.kind == op::ADDRESS && held.a < 0 && held.value >= 0 && k.vars [ static_cast < size_t > ( held.value ) ].kind != var_kind::REGISTER )
			offset = k.vars [ static_cast < size_t > ( held.value ) ].offset;
		else
			return;

		delta = offset;

		return;

	}

	if ( reg == 8 )
		frame = false;

	if ( k.exprs [ static_cast < size_t > ( value ) ].size > width ( ) )
		value = k.cast ( value, width ( ), static_cast < uint8_t > ( k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ) );

	regs [ reg ] = value;
	reg_at [ reg ] = now;
	reads [ reg ] = 0;

	if ( k.exprs [ static_cast < size_t > ( value ) ].depth > 12 )
		materialize ( static_cast < int32_t > ( reg ), 0 );

}

int32_t decompiler::riscv_machine::fpr ( uint32_t reg, uint8_t size ) {

	builder& k = *b;
	int32_t value = family_value ( static_cast < int32_t > ( 32 + ( reg & 31 ) ) );
	const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

	if ( held.kind == op::CAST && held.bits == ( FLOATING | POINTER ) )
		return value;

	if ( ( held.size != size || !( held.bits & FLOATING ) ) && size )
		return k.make ( op::CAST, size, value, -1, 0, FLOATING );

	return value;

}

void decompiler::riscv_machine::set_fpr ( uint32_t reg, int32_t value ) {

	builder& k = *b;

	if ( value < 0 )
		return;

	if ( !( k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ) && k.exprs [ static_cast < size_t > ( value ) ].kind != op::CONST )
		k.exprs [ static_cast < size_t > ( value ) ].bits |= FLOATING;

	int32_t slot = static_cast < int32_t > ( 32 + ( reg & 31 ) );

	regs [ slot ] = value;
	reg_at [ slot ] = now;
	reads [ slot ] = 0;

	if ( k.exprs [ static_cast < size_t > ( value ) ].depth > 12 )
		materialize ( slot, 0 );

}

bool decompiler::riscv_machine::stack_of ( uint32_t reg, int64_t& offset ) {

	builder& k = *b;

	if ( reg == 2 ) {

		offset = delta;

		return true;

	}

	if ( reg == 8 && frame ) {

		offset = frame_delta;

		return true;

	}

	if ( !reg || reg >= 32 || regs [ reg ] < 0 )
		return false;

	const expr& value = k.exprs [ static_cast < size_t > ( regs [ reg ] ) ];

	if ( value.kind == op::ADDRESS && value.a < 0 && value.value >= 0 && k.vars [ static_cast < size_t > ( value.value ) ].kind != var_kind::REGISTER ) {

		offset = k.vars [ static_cast < size_t > ( value.value ) ].offset;

		return true;

	}

	return false;

}

decompiler::rv_place decompiler::riscv_machine::place ( uint32_t base, int64_t displacement ) {

	builder& k = *b;
	rv_place out;
	int64_t offset = 0;
	uint64_t mask = wide ? ~0ull : 0xFFFFFFFFull;

	if ( !base ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( displacement ) & mask;

		return out;

	}

	if ( stack_of ( base, offset ) ) {

		out.stack = true;
		out.slot = offset + displacement;

		return out;

	}

	int32_t value = gpr ( base );
	const expr& known = k.exprs [ static_cast < size_t > ( value ) ];

	if ( known.kind == op::CONST && ( ( known.bits & POINTER ) || ( k.file && k.file->section_at ( static_cast < uint64_t > ( known.value + displacement ) & mask ) >= 0 ) ) ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( known.value + displacement ) & mask;

		return out;

	}

	out.address = displacement ? k.binary ( op::ADD, value, k.constant ( displacement, width ( ) ), width ( ) ) : value;

	return out;

}

int32_t decompiler::riscv_machine::place_address ( const rv_place& where ) {

	builder& k = *b;

	if ( where.stack )
		return k.make ( op::ADDRESS, width ( ), -1, -1, k.stack_var ( where.slot, unsized_addresses ? 0 : width ( ) ), POINTER );

	if ( where.absolute )
		return k.make ( op::CONST, width ( ), -1, -1, static_cast < int64_t > ( where.target ), POINTER );

	return where.address;

}

int32_t decompiler::riscv_machine::fetch ( const rv_place& where, uint8_t size, uint8_t bits ) {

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

		if ( !( bits & FLOATING ) && size == width ( ) && k.db->got_high && where.target >= k.db->got_low && where.target < k.db->got_high && k.file->offset_of ( where.target, offset ) && offset + size <= k.file->size ) {

			uint64_t value = 0;

			for ( uint32_t i = 0; i < size; i++ )
				value |= static_cast < uint64_t > ( k.file->data [ offset + i ] ) << ( i * 8 );

			if ( value >= 0x1000 && k.file->section_at ( value ) >= 0 )
				return k.make ( op::CONST, size, -1, -1, static_cast < int64_t > ( value ), POINTER );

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

void decompiler::riscv_machine::deposit ( const rv_place& where, uint8_t size, int32_t value, uint64_t at ) {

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

int32_t decompiler::riscv_machine::branch_test ( const riscv::instruction& ins ) {

	builder& k = *b;
	rv_fields f = riscv_fields ( ins );
	int32_t left = gpr ( f.rs1 );
	int32_t right = gpr ( f.rs2 );
	uint8_t w = width ( );

	switch ( f.funct3 ) {

		case 0: return k.binary ( op::EQ, left, right, w );
		case 1: return k.binary ( op::NE, left, right, w );
		case 4: return k.binary ( op::LT, left, right, w, SIGNED );
		case 5: return k.binary ( op::GE, left, right, w, SIGNED );
		case 6: return k.binary ( op::LT, left, right, w, UNSIGNED );
		case 7: return k.binary ( op::GE, left, right, w, UNSIGNED );
		default: return k.make ( op::INTRINSIC, 1, -1, -1, I_FLAGS );

	}

}

void decompiler::riscv_machine::forget_calls ( ) {

	uint64_t clobbered = riscv_clobbered ( );

	for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

		if ( clobbered & ( 1ull << slot ) )
			regs [ slot ] = -1;

	}

}

int32_t decompiler::riscv_machine::call ( const riscv::instruction& ins, uint64_t target_address ) {

	builder& k = *b;
	int32_t target = -1;
	uint64_t direct = target_address;
	rv_fields f = riscv_fields ( ins );

	call_void = false;
	call_float = false;

	if ( !direct ) {

		target = gpr ( f.rs1 );

		if ( f.imm_i )
			target = k.binary ( op::ADD, target, k.constant ( f.imm_i, width ( ) ), width ( ) );

		const expr& held = k.exprs [ static_cast < size_t > ( target ) ];

		if ( held.kind == op::GLOBAL || held.kind == op::CONST ) {

			direct = static_cast < uint64_t > ( held.value ) & ( wide ? ~0ull : 0xFFFFFFFFull );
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

		if ( !parse_prototype ( declared, wide, *shape, problem ) ) {

			delete shape;
			shape = nullptr;

		}

	}

	uint8_t result_size = width ( );
	uint8_t result_bits = 0;

	if ( shape ) {

		call_void = shape->result_type.empty && !shape->result_type.pointer;

		if ( shape->result_type.bits & FLOATING )
			call_float = true;
		else if ( !shape->result_type.pointer && !shape->result_type.empty && shape->result_type.size > 0 && shape->result_type.size < result_size ) {

			result_size = shape->result_type.size;
			result_bits = shape->result_type.bits & ( SIGNED | UNSIGNED );

		}

	}

	int32_t made = k.make ( op::CALL, result_size, target, -1, static_cast < int64_t > ( direct ), result_bits );
	int32_t first = k.args.count ( );
	base::list < int32_t > list;
	int32_t integers = -1;
	int32_t floats = -1;

	for ( int32_t p = 0; p < 8; p++ ) {

		if ( call_mask & ( 1ull << ( 10 + p ) ) )
			integers = p;

		if ( call_mask & ( 1ull << ( 42 + p ) ) )
			floats = p;

	}

	if ( shape ) {

		int32_t next_integer = 0;
		int32_t next_float = 0;

		for ( int32_t p = 0; p < shape->count; p++ ) {

			bool real = ( shape->params [ p ].bits & FLOATING ) && !shape->params [ p ].pointer;
			uint8_t size = shape->params [ p ].size == 4 ? 4 : 8;

			if ( real && next_float < 8 )
				list.push ( fpr ( static_cast < uint32_t > ( 10 + next_float++ ), size ) );
			else if ( next_integer < 8 )
				list.push ( gpr ( static_cast < uint32_t > ( 10 + next_integer++ ) ) );
			else
				list.push ( k.constant ( 0, width ( ) ) );

		}

		if ( shape->variadic ) {

			for ( int32_t p = next_integer; p <= integers; p++ )
				list.push ( gpr ( static_cast < uint32_t > ( 10 + p ) ) );

		}

	} else {

		if ( count >= 0 && count <= 8 )
			integers = count - 1;

		for ( int32_t p = 0; p <= integers; p++ )
			list.push ( gpr ( static_cast < uint32_t > ( 10 + p ) ) );

		for ( int32_t p = 0; p <= floats; p++ )
			list.push ( fpr ( static_cast < uint32_t > ( 10 + p ), 8 ) );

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

void decompiler::riscv_machine::finish_call ( const riscv::instruction& ins, int32_t made ) {

	builder& k = *b;

	if ( call_void ) {

		emit ( stmt::EXPR, -1, made, ins.address );

		return;

	}

	bool integer = ( wide_live & ( 1ull << 10 ) ) != 0;
	bool real = ( wide_live & ( 1ull << 42 ) ) != 0;

	if ( real && ( call_float || !integer ) ) {

		k.exprs [ static_cast < size_t > ( made ) ].bits |= FLOATING;

		if ( !call_float )
			k.exprs [ static_cast < size_t > ( made ) ].size = 8;

		regs [ 42 ] = made;
		reg_at [ 42 ] = now;
		materialize ( 42, ins.address );

	} else if ( integer ) {

		regs [ 10 ] = made;
		reg_at [ 10 ] = now;
		materialize ( 10, ins.address );

	} else
		emit ( stmt::EXPR, -1, made, ins.address );

}

void decompiler::riscv_machine::opaque ( const riscv::instruction& ins, uint64_t def ) {

	builder& k = *b;
	wchar_t text [ 200 ];

	flush ( ~0ull );

	for ( int32_t slot = 0; slot < machine_slots; slot++ )
		materialize ( slot, ins.address );

	riscv::format_text ( ins, text, 200, k.names ? rv_printer_name : nullptr, k.names );
	k.asm_text.push ( base::text ( text ) );

	int32_t made = emit ( stmt::ASM, k.asm_text.count ( ) - 1, -1, ins.address );

	if ( !def )
		k.statements [ static_cast < size_t > ( made ) ].target = 1;

	for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

		if ( def & ( 1ull << slot ) )
			regs [ slot ] = -1;

	}

}

bool decompiler::riscv_machine::integer_op ( const riscv::instruction& ins, rv kind ) {

	builder& k = *b;
	rv_fields f = riscv_fields ( ins );
	uint8_t w = width ( );
	bool word = kind == rv::ALU_IMM_WORD || kind == rv::ALU_WORD;
	uint32_t shift_mask = word || !wide ? 31 : 63;

	auto narrow = [ & ] ( int32_t value ) {

		return word && wide ? k.cast ( k.cast ( value, 4, 0 ), 8, SIGNED ) : value;

	};

	auto low = [ & ] ( int32_t value ) {

		return word && wide ? k.cast ( value, 4, 0 ) : value;

	};

	switch ( kind ) {

		case rv::LUI:
			set_gpr ( f.rd, k.constant ( wide ? f.imm_u : static_cast < int64_t > ( static_cast < uint32_t > ( f.imm_u ) ), w ) );
			return true;

		case rv::AUIPC: {

			uint64_t value = ( ins.address + static_cast < uint64_t > ( f.imm_u ) ) & ( wide ? ~0ull : 0xFFFFFFFFull );
			int32_t made = k.constant ( static_cast < int64_t > ( value ), w );

			if ( k.file && value >= 0x1000 && k.file->section_at ( value ) >= 0 )
				k.exprs [ static_cast < size_t > ( made ) ].bits |= POINTER;

			set_gpr ( f.rd, made );

			return true;

		}

		case rv::ALU_IMM:
		case rv::ALU_IMM_WORD: {

			int64_t offset = 0;
			int32_t source = -1;
			int32_t value = -1;
			uint8_t ow = word && wide ? 4 : w;

			if ( !word && f.funct3 == 0 && f.rd == 2 && f.rs1 == 2 ) {

				delta += f.imm_i;

				return true;

			}

			if ( !word && f.funct3 == 0 && f.rd == 8 && f.rs1 == 2 ) {

				frame = true;
				frame_delta = delta + f.imm_i;

				return true;

			}

			if ( !word && f.funct3 == 0 && f.rs1 && stack_of ( f.rs1, offset ) ) {

				set_gpr ( f.rd, k.make ( op::ADDRESS, w, -1, -1, k.stack_var ( offset + f.imm_i, unsized_addresses ? 0 : w ), POINTER ) );

				return true;

			}

			source = gpr ( f.rs1 );

			switch ( f.funct3 ) {

				case 0:

					value = f.imm_i ? k.binary ( op::ADD, low ( source ), k.constant ( f.imm_i, ow ), ow ) : low ( source );

					if ( !word ) {

						const expr& folded = k.exprs [ static_cast < size_t > ( value ) ];

						if ( folded.kind == op::CONST && k.file && static_cast < uint64_t > ( folded.value ) >= 0x1000 && k.file->section_at ( static_cast < uint64_t > ( folded.value ) ) >= 0 )
							k.exprs [ static_cast < size_t > ( value ) ].bits |= POINTER;

					}

					break;

				case 1:
					value = k.binary ( op::SHL, low ( source ), k.constant ( f.imm_i & shift_mask, ow ), ow );
					break;

				case 2:
					value = k.cast ( k.binary ( op::LT, source, k.constant ( f.imm_i, w ), w, SIGNED ), w, UNSIGNED );
					break;

				case 3:
					value = f.imm_i == 1 ? k.binary ( op::EQ, source, k.constant ( 0, w ), w ) : k.binary ( op::LT, source, k.constant ( f.imm_i, w ), w, UNSIGNED );
					value = k.cast ( value, w, UNSIGNED );
					break;

				case 4:
					value = f.imm_i == -1 ? k.make ( op::NOT, w, source ) : k.binary ( op::XOR, source, k.constant ( f.imm_i, w ), w );
					break;

				case 5:
					value = k.binary ( op::SHR, low ( source ), k.constant ( f.imm_i & shift_mask, ow ), ow, ( ( f.imm_i >> 10 ) & 1 ) ? SIGNED : UNSIGNED );
					break;

				case 6:
					value = k.binary ( op::OR, source, k.constant ( f.imm_i, w ), w );
					break;

				case 7:

					if ( f.imm_i == 0xFF )
						value = k.cast ( k.cast ( source, 1, 0 ), w, UNSIGNED );
					else
						value = k.binary ( op::AND, source, k.constant ( f.imm_i, w ), w );

					break;

			}

			if ( value < 0 )
				return false;

			set_gpr ( f.rd, narrow ( value ) );

			return true;

		}

		case rv::ALU:
		case rv::ALU_WORD: {

			int32_t left = gpr ( f.rs1 );
			int32_t right = gpr ( f.rs2 );
			uint8_t ow = word && wide ? 4 : w;
			int32_t value = -1;

			if ( f.funct7 == 0 || f.funct7 == 0x20 ) {

				switch ( f.funct3 ) {

					case 0:

						if ( f.funct7 == 0x20 )
							value = f.rs1 ? k.binary ( op::SUB, low ( left ), low ( right ), ow ) : k.make ( op::NEG, ow, low ( right ) );
						else
							value = k.binary ( op::ADD, low ( left ), low ( right ), ow );

						break;

					case 1:
						value = k.binary ( op::SHL, low ( left ), right, ow );
						break;

					case 2:
						value = k.cast ( k.binary ( op::LT, left, right, w, SIGNED ), w, UNSIGNED );
						break;

					case 3:
						value = k.cast ( f.rs1 ? k.binary ( op::LT, left, right, w, UNSIGNED ) : k.binary ( op::NE, right, k.constant ( 0, w ), w ), w, UNSIGNED );
						break;

					case 4:
						value = k.binary ( op::XOR, left, right, w );
						break;

					case 5:
						value = k.binary ( op::SHR, low ( left ), right, ow, f.funct7 == 0x20 ? SIGNED : UNSIGNED );
						break;

					case 6:
						value = k.binary ( op::OR, left, right, w );
						break;

					case 7:
						value = k.binary ( op::AND, left, right, w );
						break;

				}

			} else if ( f.funct7 == 1 ) {

				switch ( f.funct3 ) {

					case 0:
						value = k.binary ( op::MUL, low ( left ), low ( right ), ow );
						break;

					case 1:
						value = intrinsic ( I_MULH, w, left, right );
						break;

					case 3:
						value = intrinsic ( I_UMULH, w, left, right );
						break;

					case 4:
					case 5:
						value = k.binary ( op::DIV, low ( left ), low ( right ), ow, f.funct3 == 4 ? SIGNED : UNSIGNED );
						break;

					case 6:
					case 7:
						value = k.binary ( op::MOD, low ( left ), low ( right ), ow, f.funct3 == 6 ? SIGNED : UNSIGNED );
						break;

					default:
						break;

				}

			}

			if ( value < 0 )
				return false;

			set_gpr ( f.rd, narrow ( value ) );

			return true;

		}

		default:
			return false;

	}

}

bool decompiler::riscv_machine::float_op ( const riscv::instruction& ins, rv kind ) {

	builder& k = *b;
	rv_fields f = riscv_fields ( ins );
	uint8_t size = ( f.funct7 & 3 ) == 1 ? 8 : 4;

	switch ( kind ) {

		case rv::FP_LOAD:
		case rv::FP_STORE: {

			uint8_t width_bytes = f.funct3 == 3 ? 8 : 4;

			if ( kind == rv::FP_LOAD )
				set_fpr ( f.rd, fetch ( place ( f.rs1, f.imm_i ), width_bytes, FLOATING ) );
			else
				deposit ( place ( f.rs1, f.imm_s ), width_bytes, fpr ( f.rs2, width_bytes ), ins.address );

			return true;

		}

		case rv::FP_FUSED: {

			int32_t product = k.binary ( op::MUL, fpr ( f.rs1, size ), fpr ( f.rs2, size ), size, FLOATING );
			int32_t addend = fpr ( f.rs3, size );
			int32_t value = -1;
			uint32_t which = ( f.opcode >> 2 ) & 3;

			if ( which == 0 )
				value = k.binary ( op::ADD, product, addend, size, FLOATING );
			else if ( which == 1 )
				value = k.binary ( op::SUB, product, addend, size, FLOATING );
			else if ( which == 2 )
				value = k.binary ( op::SUB, addend, product, size, FLOATING );
			else
				value = k.make ( op::NEG, size, k.binary ( op::ADD, product, addend, size, FLOATING ), -1, 0, FLOATING );

			set_fpr ( f.rd, value );

			return true;

		}

		case rv::FP_OP:
			break;

		default:
			return false;

	}

	uint32_t group = f.funct7 >> 2;
	int32_t value = -1;

	switch ( group ) {

		case 0x00:
		case 0x01:
		case 0x02:
		case 0x03:
			value = k.binary ( group == 0 ? op::ADD : ( group == 1 ? op::SUB : ( group == 2 ? op::MUL : op::DIV ) ), fpr ( f.rs1, size ), fpr ( f.rs2, size ), size, FLOATING );
			break;

		case 0x0B:
			value = intrinsic ( size == 8 ? I_SQRT : I_SQRTF, size, fpr ( f.rs1, size ) );
			k.exprs [ static_cast < size_t > ( value ) ].bits |= FLOATING;
			break;

		case 0x04:

			if ( f.rs1 == f.rs2 ) {

				value = fpr ( f.rs1, size );

				if ( f.funct3 == 1 )
					value = k.make ( op::NEG, size, value, -1, 0, FLOATING );
				else if ( f.funct3 == 2 ) {

					value = intrinsic ( size == 8 ? I_FABS : I_FABSF, size, value );
					k.exprs [ static_cast < size_t > ( value ) ].bits |= FLOATING;

				}

			}

			break;

		case 0x05:
			value = intrinsic ( f.funct3 ? ( size == 8 ? I_FMAX : I_FMAXF ) : ( size == 8 ? I_FMIN : I_FMINF ), size, fpr ( f.rs1, size ), fpr ( f.rs2, size ) );
			k.exprs [ static_cast < size_t > ( value ) ].bits |= FLOATING;
			break;

		case 0x08:
			value = k.make ( op::CAST, size, fpr ( f.rs1, size == 8 ? 4 : 8 ), -1, 0, FLOATING );
			break;

		case 0x14: {

			op kind_op = f.funct3 == 2 ? op::EQ : ( f.funct3 == 1 ? op::LT : op::LE );

			set_gpr ( f.rd, k.cast ( k.binary ( kind_op, fpr ( f.rs1, size ), fpr ( f.rs2, size ), size, FLOATING ), width ( ), UNSIGNED ) );

			return true;

		}

		case 0x18: {

			uint8_t to = f.rs2 >= 2 ? 8 : 4;
			uint8_t sign = ( f.rs2 & 1 ) ? UNSIGNED : SIGNED;
			int32_t made = k.make ( op::CAST, to, fpr ( f.rs1, size ), -1, 0, sign );

			set_gpr ( f.rd, to < width ( ) ? k.cast ( made, width ( ), SIGNED ) : made );

			return true;

		}

		case 0x1A: {

			uint8_t from = f.rs2 >= 2 ? 8 : 4;
			uint8_t sign = ( f.rs2 & 1 ) ? UNSIGNED : SIGNED;
			int32_t source = k.cast ( gpr ( f.rs1 ), from, sign );

			value = k.make ( op::CAST, size, source, -1, 0, FLOATING );

			break;

		}

		case 0x1C:

			if ( f.funct3 == 0 ) {

				set_gpr ( f.rd, k.make ( op::CAST, size, fpr ( f.rs1, size ), -1, 0, POINTER ) );

				return true;

			}

			return false;

		case 0x1E: {

			int32_t source = gpr ( f.rs1 );
			const expr& held = k.exprs [ static_cast < size_t > ( source ) ];

			if ( held.kind == op::CONST )
				value = k.make ( op::REAL, size, -1, -1, size == 4 ? static_cast < int64_t > ( static_cast < uint32_t > ( held.value ) ) : held.value, FLOATING );
			else
				value = k.make ( op::CAST, size, size < width ( ) ? k.cast ( source, size, 0 ) : source, -1, 0, FLOATING | POINTER );

			break;

		}

		default:
			break;

	}

	if ( value < 0 )
		return false;

	set_fpr ( f.rd, value );

	return true;

}

void decompiler::riscv_machine::system_call ( const riscv::instruction& ins, uint64_t live_after, uint64_t def ) {

	builder& k = *b;

	flush ( ~0ull );

	int32_t number = family_value ( 17 );
	const expr& held = k.exprs [ static_cast < size_t > ( number ) ];
	const syscall_entry* entry = held.kind == op::CONST && k.file && ( k.file->type == loader::format::ELF64 || k.file->type == loader::format::ELF32 ) ? arm64_syscall ( held.value ) : nullptr;

	if ( !entry ) {

		opaque ( ins, def );

		return;

	}

	int32_t made = k.make ( op::INTRINSIC, width ( ), -1, -1, arm64_syscall_base + held.value, 0 );
	int32_t first_arg = k.args.count ( );
	int32_t taken = entry->count < 6 ? entry->count : 6;

	for ( int32_t i = 0; i < taken; i++ )
		k.args.push ( gpr ( static_cast < uint32_t > ( 10 + i ) ) );

	k.exprs [ static_cast < size_t > ( made ) ].first_arg = first_arg;
	k.exprs [ static_cast < size_t > ( made ) ].arg_count = taken;
	k.deepen ( made );

	if ( live_after & ( 1ull << 10 ) ) {

		regs [ 10 ] = made;
		reg_at [ 10 ] = now;
		materialize ( 10, ins.address );

	} else {

		emit ( stmt::EXPR, -1, made, ins.address );
		regs [ 10 ] = -1;

	}

}

void decompiler::riscv_machine::step ( const riscv::instruction& ins, rv kind, uint64_t live_after, uint64_t def ) {

	builder& k = *b;
	rv_fields f = riscv_fields ( ins );

	now = ins.address;
	wide_live = live_after;

	switch ( kind ) {

		case rv::FENCE:
			return;

		case rv::LOAD: {

			static const uint8_t sizes [ 8 ] = { 1, 2, 4, 8, 1, 2, 4, 8 };
			uint8_t size = sizes [ f.funct3 ];
			int32_t value = fetch ( place ( f.rs1, f.imm_i ), size, 0 );

			if ( size < width ( ) )
				value = k.cast ( value, width ( ), f.funct3 < 4 ? SIGNED : UNSIGNED );

			set_gpr ( f.rd, value );

			return;

		}

		case rv::STORE: {

			static const uint8_t sizes [ 4 ] = { 1, 2, 4, 8 };
			uint8_t size = sizes [ f.funct3 & 3 ];
			int32_t value = gpr ( f.rs2 );

			if ( size < width ( ) )
				value = k.cast ( value, size, 0 );

			deposit ( place ( f.rs1, f.imm_s ), size, value, ins.address );

			return;

		}

		case rv::JAL:
		case rv::JALR: {

			if ( !riscv_is_call ( ins, kind ) )
				return;

			flush ( ~0ull );

			int32_t made = call ( ins, kind == rv::JAL ? ins.target ( ) : 0 );

			forget_calls ( );
			finish_call ( ins, made );

			return;

		}

		case rv::SYSTEM:

			if ( !f.funct3 && !f.imm_i ) {

				system_call ( ins, live_after, def );

				return;

			}

			if ( !f.funct3 && f.imm_i == 1 ) {

				emit ( stmt::EXPR, -1, intrinsic ( I_DEBUGBREAK, 4, -1 ), ins.address );

				return;

			}

			opaque ( ins, def );

			return;

		case rv::BRANCH:
			return;

		default:
			break;

	}

	if ( integer_op ( ins, kind ) || float_op ( ins, kind ) )
		return;

	opaque ( ins, def );

}