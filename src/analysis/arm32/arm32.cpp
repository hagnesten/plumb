#include "analysis/arm32/arm32.h"
#include "arm32/decoder/decoder.h"

bool analysis::arm32_named ( const arm32::instruction& ins, const char* base ) {

	const char* name = ins.name;
	int32_t at = 0;

	for ( ; base [ at ]; at++ ) {

		if ( name [ at ] != base [ at ] )
			return false;

	}

	if ( ins.flags && name [ at ] == 's' )
		at++;

	if ( ins.condition < 14 ) {

		const char* cond = arm32::conditions [ ins.condition ];

		if ( name [ at ] != cond [ 0 ] || name [ at + 1 ] != cond [ 1 ] )
			return false;

		at += 2;

	}

	if ( name [ at ] == '.' && ( name [ at + 1 ] == 'w' || name [ at + 1 ] == 'n' ) )
		at += 2;

	return !name [ at ];

}

bool analysis::arm32_starts ( const arm32::instruction& ins, const char* prefix ) {

	for ( int32_t i = 0; prefix [ i ]; i++ ) {

		if ( ins.name [ i ] != prefix [ i ] )
			return false;

	}

	return true;

}

uint32_t analysis::arm32_width ( const arm32::instruction& ins, bool& sign ) {

	const char* name = ins.name;
	int32_t length = 0;

	sign = false;

	while ( name [ length ] && name [ length ] != '.' )
		length++;

	if ( ins.condition < 14 )
		length -= 2;

	if ( ins.flags )
		length--;

	if ( length < 3 || name [ 2 ] != 'r' || !( ( name [ 0 ] == 'l' && name [ 1 ] == 'd' ) || ( name [ 0 ] == 's' && name [ 1 ] == 't' ) ) )
		return 32;

	int32_t at = 3;

	if ( at + 1 < length && name [ at ] == 'e' && name [ at + 1 ] == 'x' )
		at += 2;

	if ( at + 1 < length && name [ at ] == 's' && ( name [ at + 1 ] == 'b' || name [ at + 1 ] == 'h' ) ) {

		sign = true;
		at++;

	}

	if ( at >= length )
		return 32;

	if ( name [ at ] == 'b' )
		return 8;

	if ( name [ at ] == 'h' )
		return 16;

	if ( name [ at ] == 'd' )
		return 64;

	return 32;

}

uint32_t analysis::arm32_written ( const arm32::instruction& ins ) {

	uint32_t mask = 0;
	bool many = arm32_starts ( ins, "ldm" ) || arm32_starts ( ins, "pop" );

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const arm32::operand& item = ins.operands [ i ];

		if ( item.type == arm32::kind::REG && item.writeback )
			mask |= 1u << item.reg;
		else if ( item.type == arm32::kind::MEM && ( item.writeback || item.mode != arm32::addressing::OFFSET ) )
			mask |= 1u << item.reg;
		else if ( item.type == arm32::kind::LIST && many )
			mask |= item.mask;

	}

	if ( ins.control != arm32::flow::NONE )
		return mask & 0x7FFF;

	bool quiet = ( arm32_starts ( ins, "st" ) && !arm32_starts ( ins, "strex" ) && !arm32_starts ( ins, "stlex" ) ) || arm32_starts ( ins, "push" ) || arm32_starts ( ins, "vst" ) || arm32_starts ( ins, "vpush" ) || arm32_starts ( ins, "vpop" );

	quiet = quiet || arm32_named ( ins, "cmp" ) || arm32_named ( ins, "cmn" ) || arm32_named ( ins, "tst" ) || arm32_named ( ins, "teq" ) || arm32_starts ( ins, "mcr" ) || arm32_starts ( ins, "msr" ) || arm32_starts ( ins, "vmsr" ) || arm32_starts ( ins, "pld" ) || arm32_starts ( ins, "pli" ) || arm32_starts ( ins, "it" ) || many;

	if ( quiet )
		return mask & 0x7FFF;

	bool pair = arm32_starts ( ins, "ldrd" ) || arm32_starts ( ins, "ldrexd" ) || arm32_starts ( ins, "ldaexd" ) || arm32_starts ( ins, "umull" ) || arm32_starts ( ins, "smull" ) || arm32_starts ( ins, "umlal" ) || arm32_starts ( ins, "smlal" ) || arm32_starts ( ins, "umaal" ) || arm32_starts ( ins, "smlsld" ) || arm32_starts ( ins, "mrrc" );

	if ( arm32_starts ( ins, "vmov" ) && ins.count >= 2 && ins.operands [ 0 ].type == arm32::kind::REG && ins.operands [ 1 ].type == arm32::kind::REG )
		pair = true;

	int32_t found = 0;

	for ( int32_t i = 0; i < ins.count && found < ( pair ? 2 : 1 ); i++ ) {

		if ( ins.operands [ i ].type != arm32::kind::REG )
			continue;

		mask |= 1u << ins.operands [ i ].reg;
		found++;

	}

	return mask & 0x7FFF;

}

bool analysis::arm32_value ( const machine_regs& regs, uint64_t pc, uint32_t reg, uint64_t& value ) {

	if ( reg == 15 ) {

		value = pc;

		return true;

	}

	return machine_known ( regs, reg, value );

}

void analysis::arm32_limit ( machine_regs& regs, const arm32::instruction& ins, machine_effect& out ) {

	if ( arm32_named ( ins, "cmp" ) && ins.count >= 2 && ins.operands [ 0 ].type == arm32::kind::REG ) {

		const arm32::operand& right = ins.operands [ 1 ];
		uint64_t limit = 0;
		bool have = false;

		if ( right.type == arm32::kind::IMM && right.modifier == arm32::shift::NONE ) {

			limit = static_cast < uint64_t > ( right.value ) & 0xFFFFFFFFull;
			have = true;

		} else if ( right.type == arm32::kind::REG && right.modifier == arm32::shift::NONE )
			have = machine_known ( regs, right.reg, limit );

		regs.compared = have && ins.condition >= 14;
		regs.compare = limit;
		regs.compare_reg = 32;

		return;

	}

	if ( ins.control == arm32::flow::BRANCH && regs.compared && regs.compare < 8192 ) {

		uint32_t limit = static_cast < uint32_t > ( regs.compare );
		bool indirect = !ins.direct ( );

		switch ( ins.condition ) {

			case 8:
				out.bound_fall = limit + 1;
				break;

			case 9:
				out.bound_taken = limit + 1;
				out.table_bound = indirect ? limit + 1 : 0;
				break;

			case 2:
				out.bound_fall = limit;
				break;

			case 3:
				out.bound_taken = limit;
				out.table_bound = indirect ? limit : 0;
				break;

			default:
				break;

		}

		return;

	}

	if ( ins.flags || arm32_named ( ins, "cmn" ) || arm32_named ( ins, "tst" ) || arm32_named ( ins, "teq" ) || ins.control == arm32::flow::CALL )
		regs.compared = false;

}

void analysis::arm32_literal ( const database& db, machine_regs& regs, const machine_ins& ins, uint64_t label, uint32_t& produced, machine_effect& out ) {

	const arm32::instruction& a = ins.body.as_arm;
	bool vector = arm32_starts ( a, "vldr" );
	bool load = arm32_starts ( a, "ldr" ) || vector || arm32_starts ( a, "pl" );

	out.target = label;
	out.referenced = true;

	if ( !load ) {

		out.type = ref::ADDRESS;
		out.valued = true;
		out.value = label;

		if ( a.count && a.operands [ 0 ].type == arm32::kind::REG && a.operands [ 0 ].reg != 15 ) {

			machine_set ( regs, a.operands [ 0 ].reg, label, true );
			machine_point ( regs, a.operands [ 0 ].reg, true );
			produced |= 1u << a.operands [ 0 ].reg;

		}

		return;

	}

	bool sign = false;
	uint32_t width = arm32_width ( a, sign );

	if ( vector )
		width = a.count && a.operands [ 0 ].size == arm32::bank::D ? 64 : 32;

	out.type = ref::READ;

	if ( !arm32_starts ( a, "pl" ) ) {

		out.pool = label;
		out.pool_size = static_cast < uint8_t > ( width / 8 );

	}

	uint64_t word = 0;

	if ( vector || width != 32 || !a.count || a.operands [ 0 ].type != arm32::kind::REG || !machine_word ( db, label, 4, word ) )
		return;

	uint32_t rt = a.operands [ 0 ].reg;

	if ( rt == 15 ) {

		out.landed = true;
		out.landing = word & ~1ull;
		out.landing_thumb = ( word & 1 ) != 0;

		return;

	}

	machine_set ( regs, rt, word, true );
	machine_point ( regs, rt, true );
	produced |= 1u << rt;
	out.valued = true;
	out.value = word;

}

void analysis::arm32_memory ( const database& db, machine_regs& regs, const machine_ins& ins, uint64_t pc, uint32_t& produced, machine_effect& out ) {

	const arm32::instruction& a = ins.body.as_arm;
	int32_t slot = -1;

	for ( int32_t i = 0; i < a.count && slot < 0; i++ ) {

		if ( a.operands [ i ].type == arm32::kind::MEM )
			slot = i;

	}

	if ( slot < 0 )
		return;

	const arm32::operand& mem = a.operands [ slot ];
	bool sign = false;
	uint32_t width = arm32_width ( a, sign );
	bool table_byte = arm32_named ( a, "tbb" );
	bool table_half = arm32_named ( a, "tbh" );
	bool load = arm32_starts ( a, "ldr" ) && !arm32_starts ( a, "ldrex" );
	bool store = arm32_starts ( a, "str" ) && !arm32_starts ( a, "strex" );
	uint32_t base = mem.reg;
	uint32_t rt = a.count && a.operands [ 0 ].type == arm32::kind::REG ? a.operands [ 0 ].reg : 32;
	uint64_t base_value = 0;
	bool base_known = arm32_value ( regs, pc, base, base_value );

	if ( base == 15 && !table_byte && !table_half )
		base_value &= ~3ull;

	if ( table_byte || table_half ) {

		if ( !base_known )
			return;

		out.tabled = true;
		out.table.table = base_value;
		out.table.entry_size = table_half ? 2 : 1;
		out.table.value_bits = table_half ? 16 : 8;
		out.table.shift = 1;
		out.table.anchor = ins.address + 4;
		out.table.type = table_kind::SCALED;
		out.target = base_value;
		out.type = ref::READ;
		out.referenced = true;

		return;

	}

	if ( !load && !store ) {

		if ( base_known && !mem.has_index && ( arm32_starts ( a, "vldr" ) || arm32_starts ( a, "vstr" ) ) ) {

			out.target = ( base_value + static_cast < uint64_t > ( mem.value ) ) & 0xFFFFFFFFull;
			out.type = arm32_starts ( a, "vstr" ) ? ref::WRITE : ref::READ;
			out.referenced = true;

		}

		return;

	}

	int64_t offset = mem.value;
	bool offset_known = true;
	bool scaled = mem.modifier == arm32::shift::NONE || mem.modifier == arm32::shift::LSL;

	if ( mem.has_index ) {

		uint64_t index_value = 0;

		if ( scaled && machine_known ( regs, mem.index, index_value ) ) {

			offset = static_cast < int64_t > ( ( index_value << mem.amount ) & 0xFFFFFFFFull );

			if ( mem.subtract )
				offset = -offset;

		} else
			offset_known = false;

	}

	int64_t applied = mem.mode == arm32::addressing::POST ? 0 : offset;

	if ( !offset_known ) {

		if ( load && base_known && scaled && !mem.subtract && rt < 16 ) {

			uint32_t shift = mem.modifier == arm32::shift::LSL ? mem.amount : 0;

			if ( regs.form [ mem.index ] == reg_shape::INDEX )
				shift += regs.shift [ mem.index ];

			out.target = base_value;
			out.type = ref::READ;
			out.referenced = true;

			if ( width >= 8 && width <= 32 && ( 1u << shift ) == width / 8 ) {

				uint16_t limit = regs.limit [ mem.index ];

				if ( rt == 15 ) {

					out.tabled = true;
					out.table.table = base_value;
					out.table.entry_size = static_cast < uint8_t > ( width / 8 );
					out.table.value_bits = static_cast < uint8_t > ( width );
					out.table.signed_entries = sign;
					out.table.type = table_kind::SCALED;
					out.table_limit = limit;

				} else {

					machine_clear ( regs, rt );
					regs.form [ rt ] = reg_shape::ENTRY;
					regs.table [ rt ] = base_value;
					regs.width [ rt ] = static_cast < uint8_t > ( width );
					regs.shift [ rt ] = 0;
					regs.limit [ rt ] = limit;

					if ( sign )
						regs.signs |= 1u << rt;

					produced |= 1u << rt;

				}

			}

		}

	} else if ( load ) {

		if ( rt == 15 ) {

			if ( base_known ) {

				out.target = ( base_value + static_cast < uint64_t > ( applied ) ) & 0xFFFFFFFFull;
				out.type = ref::READ;
				out.referenced = true;
				out.slotted = true;
				out.slot = out.target;

			}

		} else if ( rt < 15 && base != 15 ) {

			machine_load ( db, regs, rt, base, applied, width, sign, out );
			produced |= 1u << rt;

		} else if ( rt < 15 && base_known ) {

			out.target = ( base_value + static_cast < uint64_t > ( applied ) ) & 0xFFFFFFFFull;
			out.type = ref::READ;
			out.referenced = true;

		}

	} else if ( rt < 16 && base != 15 )
		machine_store ( db, regs, rt, base, applied, width, out );

	if ( ( mem.writeback || mem.mode != arm32::addressing::OFFSET ) && base != 15 && base != rt ) {

		if ( base_known && offset_known ) {

			machine_set ( regs, base, ( base_value + static_cast < uint64_t > ( offset ) ) & 0xFFFFFFFFull, ( regs.exact >> base ) & 1 );
			produced |= 1u << base;

		}

	}

}

void analysis::arm32_arithmetic ( const database& db, machine_regs& regs, const machine_ins& ins, uint64_t pc, uint32_t& produced, machine_effect& out ) {

	const arm32::instruction& a = ins.body.as_arm;

	if ( ins.control != x86::flow::NONE && !ins.direct ) {

		uint32_t through = 32;

		if ( ( arm32_starts ( a, "bx" ) || arm32_starts ( a, "blx" ) ) && a.count && a.operands [ 0 ].type == arm32::kind::REG )
			through = a.operands [ 0 ].reg;
		else if ( arm32_named ( a, "mov" ) && a.count == 2 && a.operands [ 1 ].type == arm32::kind::REG && a.operands [ 1 ].modifier == arm32::shift::NONE )
			through = a.operands [ 1 ].reg;
		else if ( arm32_named ( a, "add" ) && a.count == 3 && a.operands [ 1 ].type == arm32::kind::REG && a.operands [ 2 ].type == arm32::kind::REG && !a.operands [ 2 ].shift_register && ( a.operands [ 2 ].modifier == arm32::shift::NONE || a.operands [ 2 ].modifier == arm32::shift::LSL ) ) {

			machine_effect scratch;

			machine_add ( db, regs, 16, a.operands [ 1 ].reg, a.operands [ 2 ].reg, a.operands [ 2 ].amount, scratch );
			through = 16;

		}

		if ( through < 32 && through != 14 ) {

			machine_through ( regs, through, 0, out );

			if ( out.landed ) {

				out.landing_thumb = ( out.landing & 1 ) != 0;
				out.landing &= ~1ull;

			}

		}

		machine_clear ( regs, 16 );

		return;

	}

	if ( !a.count || a.operands [ 0 ].type != arm32::kind::REG || a.operands [ 0 ].reg == 15 )
		return;

	uint32_t rd = a.operands [ 0 ].reg;
	int32_t count = a.count;

	if ( arm32_named ( a, "ubfx" ) && count == 4 && a.operands [ 3 ].type == arm32::kind::IMM && a.operands [ 3 ].value > 0 && a.operands [ 3 ].value < 12 ) {

		machine_range ( regs, rd, ( 1ull << a.operands [ 3 ].value ) - 1 );
		produced |= 1u << rd;

		return;

	}

	if ( arm32_named ( a, "uxtb" ) && count == 2 && a.operands [ 1 ].type == arm32::kind::REG && a.operands [ 1 ].modifier == arm32::shift::NONE ) {

		machine_range ( regs, rd, 0xFF );
		produced |= 1u << rd;

		return;

	}

	if ( arm32_named ( a, "and" ) && count >= 2 && a.operands [ count - 1 ].type == arm32::kind::IMM ) {

		uint32_t source = count >= 3 && a.operands [ 1 ].type == arm32::kind::REG ? a.operands [ 1 ].reg : rd;
		uint64_t mask = static_cast < uint64_t > ( a.operands [ count - 1 ].value ) & 0xFFFFFFFFull;
		uint64_t value = 0;

		if ( count > 3 || a.operands [ count - 1 ].modifier != arm32::shift::NONE )
			return;

		if ( machine_known ( regs, source, value ) )
			machine_set ( regs, rd, value & mask, true );
		else
			machine_range ( regs, rd, mask );

		produced |= 1u << rd;

		return;

	}
	uint32_t rotation = 0;

	if ( count >= 3 && a.operands [ count - 1 ].type == arm32::kind::IMM && a.operands [ count - 2 ].type == arm32::kind::IMM ) {

		rotation = static_cast < uint32_t > ( a.operands [ count - 1 ].value ) & 31;
		count--;

	}

	arm32::operand rotated = count >= 2 ? a.operands [ count - 1 ] : arm32::operand ( );

	if ( rotated.type == arm32::kind::IMM && rotation )
		rotated.value = static_cast < int64_t > ( arm32::rotate_right ( static_cast < uint32_t > ( rotated.value ), rotation ) );

	const arm32::operand* second = count >= 2 ? ( count == 2 ? &rotated : &a.operands [ 1 ] ) : nullptr;
	const arm32::operand* third = count >= 3 ? ( count == 3 ? &rotated : &a.operands [ 2 ] ) : nullptr;

	auto produce = [ & ] ( uint64_t value ) {

		machine_set ( regs, rd, value & 0xFFFFFFFFull, true );
		produced |= 1u << rd;

	};

	if ( arm32_named ( a, "movw" ) && second && second->type == arm32::kind::IMM ) {

		produce ( static_cast < uint64_t > ( second->value ) & 0xFFFF );

		return;

	}

	if ( arm32_named ( a, "movt" ) && second && second->type == arm32::kind::IMM ) {

		uint64_t low = 0;

		if ( !machine_known ( regs, rd, low ) )
			return;

		produce ( ( low & 0xFFFF ) | ( ( static_cast < uint64_t > ( second->value ) & 0xFFFF ) << 16 ) );
		machine_point ( regs, rd, true );
		machine_produced ( db, regs, rd, out );

		return;

	}

	if ( ( arm32_named ( a, "mov" ) || arm32_named ( a, "mvn" ) ) && count == 2 ) {

		bool invert = arm32_named ( a, "mvn" );

		if ( second->type == arm32::kind::IMM && second->modifier == arm32::shift::NONE ) {

			uint64_t value = static_cast < uint64_t > ( second->value );

			produce ( invert ? ~value : value );

			return;

		}

		if ( second->type != arm32::kind::REG || invert || second->shift_register )
			return;

		if ( second->modifier == arm32::shift::NONE ) {

			machine_copy ( regs, rd, second->reg );
			produced |= 1u << rd;

		} else if ( second->modifier == arm32::shift::LSL ) {

			machine_shifted ( db, regs, rd, second->reg, second->amount );
			produced |= 1u << rd;

		}

		return;

	}

	if ( arm32_named ( a, "lsl" ) ) {

		if ( count == 3 && second->type == arm32::kind::REG && third->type == arm32::kind::IMM )
			machine_shifted ( db, regs, rd, second->reg, static_cast < uint32_t > ( third->value ) & 31 );
		else if ( count == 2 && second->type == arm32::kind::IMM )
			machine_shifted ( db, regs, rd, rd, static_cast < uint32_t > ( second->value ) & 31 );
		else
			return;

		produced |= 1u << rd;

		return;

	}

	bool add = arm32_named ( a, "add" ) || arm32_named ( a, "addw" );
	bool sub = arm32_named ( a, "sub" ) || arm32_named ( a, "subw" );
	bool orr = arm32_named ( a, "orr" );

	if ( !add && !sub && !orr )
		return;

	uint32_t left = rd;
	const arm32::operand* right = second;

	if ( count >= 3 ) {

		if ( second->type != arm32::kind::REG || second->modifier != arm32::shift::NONE )
			return;

		left = second->reg;
		right = third;

	}

	if ( !right )
		return;

	if ( right->type == arm32::kind::IMM && right->modifier == arm32::shift::NONE ) {

		uint64_t base = 0;
		uint64_t amount = static_cast < uint64_t > ( right->value );

		if ( !machine_known ( regs, left, base ) ) {

			if ( add && !amount ) {

				machine_copy ( regs, rd, left );
				produced |= 1u << rd;

			}

			return;

		}

		bool pointer = !orr && machine_pointer ( regs, left );

		produce ( orr ? ( base | amount ) : ( sub ? base - amount : base + amount ) );
		machine_point ( regs, rd, pointer );

		if ( !orr )
			machine_produced ( db, regs, rd, out );

		return;

	}

	if ( right->type != arm32::kind::REG || right->shift_register || orr )
		return;

	if ( right->modifier != arm32::shift::NONE && right->modifier != arm32::shift::LSL )
		return;

	if ( sub ) {

		uint64_t one = 0;
		uint64_t two = 0;

		if ( right->modifier == arm32::shift::NONE && machine_known ( regs, left, one ) && machine_known ( regs, right->reg, two ) )
			produce ( one - two );

		return;

	}

	machine_add ( db, regs, rd, left, right->reg, right->modifier == arm32::shift::LSL ? right->amount : 0, out );
	produced |= 1u << rd;

}

void analysis::arm32_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	const arm32::instruction& a = ins.body.as_arm;
	uint64_t pc = ins.address + ( ins.thumb ? 4 : 8 );
	bool conditional = a.condition < 14;

	if ( !conditional && regs.tentative ) {

		machine_forget ( regs, regs.tentative );
		regs.tentative = 0;

	}

	regs.value [ 15 ] = pc;
	regs.known |= 1u << 15;
	regs.exact |= 1u << 15;
	regs.pointer |= 1u << 15;
	regs.holds &= ~( 1u << 15 );
	regs.form [ 15 ] = reg_shape::NONE;

	arm32_limit ( regs, a, out );

	if ( ins.direct )
		out.target_thumb = arm32_starts ( a, "blx" ) ? !ins.thumb : ins.thumb;

	uint32_t written = arm32_written ( a );
	uint32_t produced = 0;
	int32_t label = -1;
	bool memory = false;

	for ( int32_t i = 0; i < a.count; i++ ) {

		if ( a.operands [ i ].type == arm32::kind::LABEL && a.operands [ i ].reference && label < 0 )
			label = i;

		memory = memory || a.operands [ i ].type == arm32::kind::MEM;

	}

	if ( label >= 0 )
		arm32_literal ( db, regs, ins, static_cast < uint64_t > ( a.operands [ label ].value ) & 0xFFFFFFFFull, produced, out );
	else if ( memory )
		arm32_memory ( db, regs, ins, pc, produced, out );
	else
		arm32_arithmetic ( db, regs, ins, pc, produced, out );

	produced &= 0x7FFF;
	machine_forget ( regs, written & ~produced );

	if ( conditional )
		regs.tentative |= produced;

	regs.known &= ~( 1u << 15 );
	regs.exact &= ~( 1u << 15 );
	regs.pointer &= ~( 1u << 15 );

}

analysis::word_kind analysis::arm32_classify ( const uint8_t* bytes, size_t room, bool thumb ) {

	if ( thumb ) {

		if ( room < 2 )
			return word_kind::OTHER;

		uint32_t half = static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 );
		uint32_t next = room >= 4 ? static_cast < uint32_t > ( bytes [ 2 ] ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 8 ) : 0;

		if ( !half || half == 0xBF00 || half == 0x46C0 )
			return word_kind::PAD;

		if ( half == 0x4770 || ( half & 0xFF00 ) == 0xBD00 || ( half == 0xE8BD && ( next & 0x8000 ) ) )
			return word_kind::END;

		if ( ( half & 0xFF00 ) == 0xB500 || ( half == 0xE92D && ( next & 0x4000 ) ) )
			return word_kind::OPEN;

		return word_kind::OTHER;

	}

	if ( room < 4 )
		return word_kind::OTHER;

	uint32_t word = static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 24 );

	if ( !word || word == 0xE320F000u || word == 0xE1A00000u )
		return word_kind::PAD;

	if ( word == 0xE12FFF1Eu || ( word & 0xFFFF8000u ) == 0xE8BD8000u || word == 0xE49DF004u )
		return word_kind::END;

	if ( ( word & 0xFFFF4000u ) == 0xE92D4000u )
		return word_kind::OPEN;

	return word_kind::OTHER;

}
