#include "analysis/machine/machine.h"
#include "analysis/arm32/arm32.h"
#include "analysis/riscv/riscv.h"
#include "analysis/mips/mips.h"
#include "analysis/ppc/ppc.h"
#include "analysis/bytecode/bytecode.h"
#include "analysis/described/described.h"
#include "arm32/decoder/decoder.h"
#include "riscv/decoder/decoder.h"
#include "mips/decoder/decoder.h"
#include "ppc/decoder/decoder.h"
#include "base/strings/strings.h"

void analysis::machine_shaped ( machine_regs& regs, uint32_t to, reg_shape form, uint64_t table, uint8_t shift, uint8_t width, bool sign, uint64_t anchor, uint16_t limit ) {

	machine_clear ( regs, to );

	if ( to >= 32 || ( ( regs.pinned >> to ) & 1 ) )
		return;

	regs.form [ to ] = form;
	regs.table [ to ] = table;
	regs.shift [ to ] = shift;
	regs.width [ to ] = width;
	regs.anchor [ to ] = anchor;
	regs.limit [ to ] = limit;

	if ( sign )
		regs.signs |= 1u << to;

}

const char* analysis::machine_ins::name ( ) const {

	switch ( cpu ) {

		case isa::ARM32:
			return body.as_arm.name;

		case isa::RISCV:
			return body.as_risc.name;

		case isa::MIPS:
			return body.as_mips.name;

		case isa::PPC:
			return body.as_ppc.name;

		case isa::DESCRIBED:
			return body.as_table.name;

		case isa::DALVIK:
			return body.as_dalvik.name ? body.as_dalvik.name : "";

		case isa::WASM:
			return body.as_wasm.name ? body.as_wasm.name : "";

		default:
			return "";

	}

}

uint64_t analysis::machine_mask ( const database& db, uint64_t value ) {

	return db.xlen == 32 ? value & 0xFFFFFFFFull : value;

}

bool analysis::machine_word ( const database& db, uint64_t address, uint32_t size, uint64_t& value ) {

	uint64_t offset = 0;

	if ( !db.file || !size || size > 8 || !db.file->offset_of ( address, offset ) || offset + size > db.file->size )
		return false;

	value = 0;

	for ( uint32_t i = 0; i < size; i++ )
		value |= static_cast < uint64_t > ( db.file->data [ offset + i ] ) << ( db.big ? ( size - 1 - i ) * 8 : i * 8 );

	return true;

}

bool analysis::machine_mode ( const database& db, uint64_t address ) {

	if ( db.cpu != isa::ARM32 || !db.file )
		return false;

	if ( db.file->type == loader::format::PE32 )
		return true;

	return db.file->thumb_at ( address );

}

uint64_t analysis::machine_unit ( const database& db, bool thumb ) {

	if ( db.cpu == isa::DESCRIBED )
		return described_unit ( db );

	return db.cpu == isa::MIPS || db.cpu == isa::PPC || ( db.cpu == isa::ARM32 && !thumb ) ? 4 : 2;

}

bool analysis::machine_read ( const database& db, const uint8_t* bytes, size_t size, uint64_t address, bool thumb, uint8_t it, machine_ins& out ) {

	out = machine_ins ( );
	out.cpu = db.cpu;
	out.address = address;
	out.thumb = thumb;

	switch ( db.cpu ) {

		case isa::ARM32: {

			arm32::instruction& a = out.body.as_arm;

			if ( !arm32::decode ( bytes, size, address, thumb ? arm32::mode::THUMB : arm32::mode::ARM, it, a ) )
				return false;

			out.length = a.length;
			out.it = a.it;
			out.control = machine_converted ( a.control );
			out.direct = a.direct ( );
			out.target = out.direct ? a.target ( ) : 0;
			out.conditional = a.condition < 14;

			return out.length != 0;

		}

		case isa::RISCV: {

			riscv::instruction& r = out.body.as_risc;

			if ( !riscv::decode ( bytes, size, address, r, db.xlen ) )
				return false;

			out.length = r.length;
			out.control = machine_converted ( r.control );
			out.direct = r.direct ( );
			out.target = out.direct ? machine_mask ( db, r.target ( ) ) : 0;
			out.conditional = out.control == x86::flow::BRANCH;

			return out.length != 0;

		}

		case isa::MIPS: {

			mips::instruction& m = out.body.as_mips;
			mips::variant mode;

			mode.wide = db.xlen == 64;
			mode.big = db.big;
			mode.release6 = db.release6;

			if ( !mips::decode ( bytes, size, address, m, mode ) )
				return false;

			out.length = 4;
			out.control = machine_converted ( m.control );
			out.direct = m.direct ( );
			out.target = out.direct ? m.target ( ) : 0;
			out.delay = m.delay;
			out.conditional = out.control == x86::flow::BRANCH;

			return true;

		}

		case isa::PPC: {

			ppc::instruction& p = out.body.as_ppc;
			ppc::variant mode;

			mode.wide = db.xlen == 64;
			mode.big = db.big;

			if ( !ppc::decode ( bytes, size, address, p, mode ) )
				return false;

			out.length = p.length;
			out.control = machine_converted ( p.control );
			out.direct = p.direct ( );
			out.target = out.direct ? ( p.control == ppc::flow::CALL ? ppc_entry ( db, p.target ( ) ) : p.target ( ) ) : 0;
			out.conditional = p.conditional;

			return true;

		}

		case isa::DESCRIBED:
			return described_read ( db, bytes, size, address, it, out );

		default:
			return false;

	}

}

uint8_t analysis::machine_it ( const database& db, const code_map& map, uint64_t offset ) {

	uint64_t chain [ 4 ];
	int32_t count = 0;
	int32_t found = -1;
	uint64_t at = offset;

	while ( count < 4 ) {

		if ( at >= 2 && bit ( map.starts, at - 2 ) )
			at -= 2;
		else if ( at >= 4 && bit ( map.starts, at - 4 ) )
			at -= 4;
		else
			break;

		chain [ count++ ] = at;

		const uint8_t* bytes = db.file->data + map.offset + at;
		uint32_t half = static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 );

		if ( ( half & 0xFF00 ) == 0xBF00 && ( half & 0x0F ) ) {

			found = count - 1;

			break;

		}

	}

	if ( found < 0 )
		return 0;

	uint8_t state = 0;
	uint64_t position = chain [ found ];

	while ( position < offset ) {

		arm32::instruction step;

		if ( !arm32::decode ( db.file->data + map.offset + position, static_cast < size_t > ( map.decodable - position ), map.start + position, arm32::mode::THUMB, state, step ) )
			return 0;

		state = step.it;
		position += step.length;

	}

	return position == offset ? state : 0;

}

bool analysis::machine_decode ( const database& db, uint64_t address, machine_ins& out ) {

	if ( db.bytecode ( ) )
		return bytecode_decode ( db, address, out );

	int32_t index = db.map_of ( address );

	if ( index < 0 || !db.file )
		return false;

	const code_map& map = db.maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;

	if ( offset >= map.decodable )
		return false;

	bool thumb = false;
	uint8_t it = 0;

	if ( db.cpu == isa::ARM32 ) {

		bool start = bit ( map.starts, offset );

		thumb = start ? map.thumb && bit ( map.thumb, offset ) : machine_mode ( db, address );

		if ( thumb && start )
			it = machine_it ( db, map, offset );

	}

	if ( db.cpu == isa::DESCRIBED )
		it = described_mode ( map, offset );

	uint64_t unit = machine_unit ( db, thumb );

	if ( address & ( unit - 1 ) )
		return false;

	return machine_read ( db, db.file->data + map.offset + offset, static_cast < size_t > ( map.decodable - offset ), address, thumb, it, out );

}

bool analysis::machine_flow ( const database& db, uint64_t address, flow_step& out ) {

	machine_ins ins;

	if ( !machine_decode ( db, address, ins ) )
		return false;

	out.next = ins.next ( );
	out.site = address;

	if ( ins.delay )
		return true;

	uint64_t slot_unit = db.cpu == isa::MIPS ? 4 : ( db.cpu == isa::DESCRIBED && described_delayed ( db ) ? described_unit ( db ) : 0 );

	if ( slot_unit && address >= slot_unit && db.is_start ( address - slot_unit ) ) {

		machine_ins prior;

		if ( machine_decode ( db, address - slot_unit, prior ) && prior.delay && prior.length == slot_unit ) {

			out.control = prior.control;
			out.direct = prior.direct;
			out.target = prior.target;
			out.site = prior.address;

			if ( out.control == x86::flow::CALL && prior.direct && prior.target == address + slot_unit )
				out.control = x86::flow::NONE;

			return true;

		}

	}

	out.control = ins.control;
	out.direct = ins.direct;
	out.target = ins.target;

	uint64_t other = 0;

	if ( described_fork ( ins, other ) )
		out.next = other;

	if ( ins.conditional && ( ins.control == x86::flow::RETURN || ins.control == x86::flow::JUMP ) )
		out.control = x86::flow::BRANCH;

	return true;

}

bool analysis::machine_code ( const database& db, uint64_t address, bool thumb ) {

	int32_t index = db.map_of ( address );

	if ( index < 0 )
		return false;

	const code_map& map = db.maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;
	uint64_t unit = machine_unit ( db, thumb );

	if ( offset >= map.decodable || ( address & ( unit - 1 ) ) )
		return false;

	if ( map.data && atomic_test ( map.data, offset ) )
		return false;

	return db.cpu != isa::ARM32 || db.file->mappings.empty ( ) || db.file->thumb_at ( address ) == thumb;

}

void analysis::machine_set ( machine_regs& regs, uint32_t reg, uint64_t value, bool exact ) {

	if ( reg >= 32 || ( ( regs.pinned >> reg ) & 1 ) )
		return;

	uint32_t flag = 1u << reg;

	regs.known |= flag;

	if ( exact )
		regs.exact |= flag;
	else
		regs.exact &= ~flag;

	regs.holds &= ~flag;
	regs.signs &= ~flag;
	regs.pointer &= ~flag;
	regs.value [ reg ] = value;
	regs.form [ reg ] = reg_shape::NONE;
	regs.limit [ reg ] = 0;

	if ( regs.compare_reg == reg )
		regs.compare_reg = 32;

}

void analysis::machine_point ( machine_regs& regs, uint32_t reg, bool pointer ) {

	if ( reg >= 32 || ( ( regs.pinned >> reg ) & 1 ) || !( ( regs.known >> reg ) & 1 ) )
		return;

	if ( pointer )
		regs.pointer |= 1u << reg;
	else
		regs.pointer &= ~( 1u << reg );

}

bool analysis::machine_pointer ( const machine_regs& regs, uint32_t reg ) {

	return reg < 32 && ( ( regs.pointer >> reg ) & 1 ) && ( ( regs.known >> reg ) & 1 );

}

void analysis::machine_range ( machine_regs& regs, uint32_t reg, uint64_t mask ) {

	machine_clear ( regs, reg );

	if ( reg < 32 && !( ( regs.pinned >> reg ) & 1 ) && mask < 4096 )
		regs.limit [ reg ] = static_cast < uint16_t > ( mask + 1 );

}

void analysis::machine_clear ( machine_regs& regs, uint32_t reg ) {

	if ( reg >= 32 || ( ( regs.pinned >> reg ) & 1 ) )
		return;

	uint32_t flag = ~( 1u << reg );

	regs.known &= flag;
	regs.exact &= flag;
	regs.holds &= flag;
	regs.signs &= flag;
	regs.pointer &= flag;
	regs.form [ reg ] = reg_shape::NONE;
	regs.limit [ reg ] = 0;

	if ( regs.compare_reg == reg )
		regs.compare_reg = 32;

}

void analysis::machine_copy ( machine_regs& regs, uint32_t to, uint32_t from ) {

	if ( to >= 32 || to == from || ( ( regs.pinned >> to ) & 1 ) )
		return;

	if ( from >= 32 ) {

		machine_clear ( regs, to );

		return;

	}

	uint32_t flag = 1u << to;
	uint32_t source = 1u << from;

	auto carry = [ & ] ( uint32_t& mask ) {

		mask = ( mask & ~flag ) | ( ( mask & source ) ? flag : 0 );

	};

	carry ( regs.known );
	carry ( regs.exact );
	carry ( regs.holds );
	carry ( regs.signs );
	carry ( regs.pointer );
	regs.value [ to ] = regs.value [ from ];
	regs.loaded [ to ] = regs.loaded [ from ];
	regs.table [ to ] = regs.table [ from ];
	regs.anchor [ to ] = regs.anchor [ from ];
	regs.form [ to ] = regs.form [ from ];
	regs.shift [ to ] = regs.shift [ from ];
	regs.width [ to ] = regs.width [ from ];
	regs.limit [ to ] = regs.limit [ from ];

	if ( regs.compare_reg == to )
		regs.compare_reg = 32;

}

bool analysis::machine_known ( const machine_regs& regs, uint32_t reg, uint64_t& value ) {

	if ( reg >= 32 || !( ( regs.known >> reg ) & 1 ) )
		return false;

	value = regs.value [ reg ];

	return true;

}

void analysis::machine_shifted ( const database& db, machine_regs& regs, uint32_t to, uint32_t from, uint32_t amount ) {

	uint64_t value = 0;

	if ( machine_known ( regs, from, value ) ) {

		machine_set ( regs, to, machine_mask ( db, amount >= 64 ? 0 : value << amount ), true );

		return;

	}

	reg_shape form = from < 32 ? regs.form [ from ] : reg_shape::NONE;
	uint32_t prior = form == reg_shape::INDEX ? regs.shift [ from ] : 0;

	if ( ( form != reg_shape::NONE && form != reg_shape::INDEX ) || prior + amount > 8 ) {

		machine_clear ( regs, to );

		return;

	}

	machine_shaped ( regs, to, reg_shape::INDEX, 0, static_cast < uint8_t > ( prior + amount ), 0, false, 0, from < 32 ? regs.limit [ from ] : 0 );

}

void analysis::machine_add ( const database& db, machine_regs& regs, uint32_t to, uint32_t left, uint32_t right, uint32_t shift, machine_effect& out ) {

	uint64_t one = 0;
	uint64_t two = 0;
	bool first = machine_known ( regs, left, one );
	bool second = machine_known ( regs, right, two );
	reg_shape left_form = left < 32 ? regs.form [ left ] : reg_shape::NONE;
	reg_shape right_form = right < 32 ? regs.form [ right ] : reg_shape::NONE;

	if ( first && second ) {

		bool pointer = machine_pointer ( regs, left ) || machine_pointer ( regs, right );

		machine_set ( regs, to, machine_mask ( db, one + ( two << shift ) ), true );
		machine_point ( regs, to, pointer );
		machine_produced ( db, regs, to, out );

		return;

	}

	if ( first && ( right_form == reg_shape::NONE || right_form == reg_shape::INDEX ) ) {

		uint32_t total = shift + ( right_form == reg_shape::INDEX ? regs.shift [ right ] : 0 );

		machine_shaped ( regs, to, reg_shape::ELEMENT, one, static_cast < uint8_t > ( total ), 0, false, 0, right < 32 ? regs.limit [ right ] : 0 );

		return;

	}

	if ( first && right_form == reg_shape::ENTRY && !shift ) {

		machine_shaped ( regs, to, reg_shape::OFFSET, regs.table [ right ], regs.shift [ right ], regs.width [ right ], ( regs.signs >> right ) & 1, one, regs.limit [ right ] );

		return;

	}

	if ( second && ( left_form == reg_shape::NONE || left_form == reg_shape::INDEX ) ) {

		uint32_t total = left_form == reg_shape::INDEX ? regs.shift [ left ] : 0;

		machine_shaped ( regs, to, reg_shape::ELEMENT, machine_mask ( db, two << shift ), static_cast < uint8_t > ( total ), 0, false, 0, left < 32 ? regs.limit [ left ] : 0 );

		return;

	}

	if ( second && left_form == reg_shape::ENTRY ) {

		machine_shaped ( regs, to, reg_shape::OFFSET, regs.table [ left ], regs.shift [ left ], regs.width [ left ], ( regs.signs >> left ) & 1, machine_mask ( db, two << shift ), regs.limit [ left ] );

		return;

	}

	machine_clear ( regs, to );

}

void analysis::machine_load ( const database& db, machine_regs& regs, uint32_t to, uint32_t base, int64_t offset, uint32_t width, bool sign, machine_effect& out ) {

	uint64_t address = 0;
	bool known = machine_known ( regs, base, address );

	if ( !known && base < 32 && regs.form [ base ] == reg_shape::ELEMENT ) {

		uint64_t table = machine_mask ( db, regs.table [ base ] + static_cast < uint64_t > ( offset ) );
		uint32_t scale = regs.shift [ base ];

		if ( width >= 8 && width <= 64 && ( 1u << scale ) == width / 8 ) {

			out.target = table;
			out.type = ref::READ;
			out.referenced = true;
			machine_shaped ( regs, to, reg_shape::ENTRY, table, 0, static_cast < uint8_t > ( width ), sign, 0, regs.limit [ base ] );

		} else
			machine_clear ( regs, to );

		return;

	}

	if ( !known ) {

		machine_clear ( regs, to );

		return;

	}

	address = machine_mask ( db, address + static_cast < uint64_t > ( offset ) );
	out.target = address;
	out.type = ref::READ;
	out.referenced = true;
	machine_clear ( regs, to );

	if ( to >= 32 || ( ( regs.pinned >> to ) & 1 ) )
		return;

	uint64_t value = 0;

	if ( width >= 32 && db.got_high && address >= db.got_low && address < db.got_high && machine_word ( db, address, width / 8, value ) && value ) {

		if ( width == 32 && sign )
			value = static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( value ) ) );

		machine_set ( regs, to, machine_mask ( db, value ), true );
		machine_point ( regs, to, true );

		if ( db.cpu != isa::MIPS || ( value & 0xFFFF ) ) {

			out.valued = true;
			out.value = regs.value [ to ];

		}

	}

	regs.holds |= 1u << to;
	regs.loaded [ to ] = address;

}

void analysis::machine_store ( const database& db, const machine_regs& regs, uint32_t source, uint32_t base, int64_t offset, uint32_t width, machine_effect& out ) {

	uint64_t address = 0;
	uint64_t value = 0;

	if ( width >= 32 && machine_pointer ( regs, source ) && machine_known ( regs, source, value ) && value ) {

		out.storing = true;
		out.stored = value;

	}

	if ( !machine_known ( regs, base, address ) )
		return;

	out.target = machine_mask ( db, address + static_cast < uint64_t > ( offset ) );
	out.type = ref::WRITE;
	out.referenced = true;

}

void analysis::machine_through ( const machine_regs& regs, uint32_t reg, int64_t offset, machine_effect& out ) {

	uint64_t value = 0;

	if ( reg >= 32 )
		return;

	bool known = machine_known ( regs, reg, value );

	if ( known ) {

		out.landed = true;
		out.landing = value + static_cast < uint64_t > ( offset );

	}

	if ( ( ( regs.holds >> reg ) & 1 ) && !offset ) {

		out.slotted = true;
		out.slot = regs.loaded [ reg ];

	}

	if ( !known && !offset && ( regs.form [ reg ] == reg_shape::ENTRY || regs.form [ reg ] == reg_shape::OFFSET ) && regs.width [ reg ] ) {

		out.tabled = true;
		out.table.table = regs.table [ reg ];
		out.table.entry_size = static_cast < uint8_t > ( regs.width [ reg ] / 8 );
		out.table.value_bits = regs.width [ reg ];
		out.table.signed_entries = ( ( regs.signs >> reg ) & 1 ) != 0;
		out.table.shift = regs.shift [ reg ];
		out.table.anchor = regs.form [ reg ] == reg_shape::OFFSET ? regs.anchor [ reg ] : 0;
		out.table.type = table_kind::SCALED;
		out.table_limit = regs.limit [ reg ];

	}

}

void analysis::machine_produced ( const database& db, const machine_regs& regs, uint32_t reg, machine_effect& out ) {

	uint64_t value = 0;

	if ( reg < 32 && ( ( regs.exact >> reg ) & 1 ) && machine_known ( regs, reg, value ) ) {

		out.valued = true;
		out.value = machine_mask ( db, value );

	}

}

void analysis::machine_entry ( const database& db, machine_regs& regs, uint64_t start, bool function ) {

	regs = machine_regs ( );

	if ( db.cpu == isa::RISCV || db.cpu == isa::MIPS ) {

		regs.known |= 1;
		regs.exact |= 1;
		regs.pinned |= 1;

	}

	uint32_t pointer = db.cpu == isa::RISCV ? 3 : ( db.cpu == isa::MIPS ? 28 : ( db.cpu == isa::PPC ? ( db.xlen == 64 ? 2 : 13 ) : 32 ) );

	if ( db.gp && pointer < 32 ) {

		machine_set ( regs, pointer, db.gp, true );
		regs.pinned |= 1u << pointer;

	}

	if ( function && db.cpu == isa::MIPS )
		machine_set ( regs, 25, start, true );

	if ( function && db.cpu == isa::PPC && db.xlen == 64 )
		machine_set ( regs, 12, start, true );

	if ( db.gp2 && db.cpu == isa::PPC && db.xlen == 32 ) {

		machine_set ( regs, 2, db.gp2, true );
		regs.pinned |= 1u << 2;

	}

}

void analysis::machine_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	out = machine_effect ( );

	switch ( db.cpu ) {

		case isa::ARM32:
			arm32_apply ( db, regs, ins, out );
			break;

		case isa::RISCV:
			riscv_apply ( db, regs, ins, out );
			break;

		case isa::MIPS:
			mips_apply ( db, regs, ins, out );
			break;

		case isa::PPC:
			ppc_apply ( db, regs, ins, out );
			break;

		case isa::DESCRIBED:
			described_apply ( db, regs, ins, out );
			break;

		default:
			break;

	}

}

uint32_t analysis::machine_passed ( const database& db ) {

	switch ( db.cpu ) {

		case isa::ARM32:
			return 0xFu;

		case isa::RISCV:
			return 0x3FC00u;

		case isa::MIPS:
			return 0xF0u;

		case isa::PPC:
			return 0x7F8u;

		default:
			return 0;

	}

}

uint32_t analysis::machine_clobbered ( const database& db ) {

	switch ( db.cpu ) {

		case isa::ARM32:
			return 0x500Fu;

		case isa::RISCV:
			return 0xF003FCE2u;

		case isa::MIPS:
			return 0x8300FFFEu;

		case isa::PPC:
			return 0x1FF9u;

		case isa::DESCRIBED:
			return described_clobbered ( db );

		default:
			return 0;

	}

}

void analysis::machine_forget ( machine_regs& regs, uint32_t mask ) {

	while ( mask ) {

		uint32_t reg = static_cast < uint32_t > ( __builtin_ctz ( mask ) );

		machine_clear ( regs, reg );
		mask &= mask - 1;

	}

}

void analysis::machine_hint ( database& db, uint64_t address, bool thumb ) {

	if ( !thumb || db.cpu != isa::ARM32 )
		return;

	int32_t index = db.map_of ( address );

	if ( index < 0 )
		return;

	code_map& map = db.maps [ static_cast < size_t > ( index ) ];

	if ( map.thumb && address - map.start < map.size )
		atomic_set ( map.thumb, address - map.start );

}

void analysis::machine_mark_data ( database& db, uint64_t address, uint64_t size ) {

	int32_t index = db.map_of ( address );

	if ( index < 0 )
		return;

	code_map& map = db.maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;

	if ( !map.data || offset >= map.size )
		return;

	atomic_cover ( map.data, offset, base::min ( size, map.size - offset ) );

}

bool analysis::machine_claim ( worker& w, uint64_t at, bool thumb, uint8_t it, machine_ins& out ) {

	database& db = *w.owner->db;
	int32_t index = db.map_of ( at );

	if ( index < 0 )
		return false;

	code_map& map = db.maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = at - map.start;
	uint64_t unit = machine_unit ( db, thumb );

	if ( ( at & ( unit - 1 ) ) || offset >= map.decodable || atomic_test ( map.covered, offset ) )
		return false;

	if ( map.data && atomic_test ( map.data, offset ) )
		return false;

	if ( !machine_read ( db, w.owner->file->data + map.offset + offset, static_cast < size_t > ( map.decodable - offset ), at, thumb, it, out ) )
		return false;

	if ( offset + out.length > map.decodable || any_covered ( map.covered, offset + 1, static_cast < uint64_t > ( out.length - 1 ) ) )
		return false;

	atomic_set ( map.starts, offset );
	atomic_cover ( map.covered, offset, out.length );

	if ( db.cpu == isa::DESCRIBED )
		described_mark ( map, offset, it );

	if ( thumb && map.thumb )
		atomic_set ( map.thumb, offset );

	w.decoded++;

	return true;

}

void analysis::machine_offer ( worker& w, uint64_t value ) {

	database& db = *w.owner->db;
	bool thumb = false;
	uint64_t code = value;

	if ( db.cpu == isa::ARM32 ) {

		thumb = ( value & 1 ) != 0;
		code = value & ~1ull;

	}

	if ( !machine_code ( db, code, thumb ) )
		return;

	machine_hint ( db, code, thumb );
	w.taken.push ( code );
	w.guesses.push ( code );

}

void analysis::machine_record ( worker& w, const machine_ins& ins, const machine_effect& fx ) {

	engine& e = *w.owner;

	if ( fx.referenced && in_image ( e, fx.target ) )
		note_ref ( w, fx.target, ins.address, fx.type );

	if ( fx.valued && ( !fx.referenced || fx.value != fx.target ) && ins.control == x86::flow::NONE && in_image ( e, fx.value ) )
		note_ref ( w, fx.value, ins.address, ref::ADDRESS );

	if ( fx.pool_size )
		machine_mark_data ( *e.db, fx.pool, fx.pool_size );

	if ( fx.storing )
		machine_offer ( w, fx.stored );

}

void analysis::machine_export ( worker& w, const machine_regs& regs, uint32_t mask ) {

	while ( mask ) {

		uint32_t reg = static_cast < uint32_t > ( __builtin_ctz ( mask ) );
		uint64_t value = 0;

		mask &= mask - 1;

		if ( machine_pointer ( regs, reg ) && machine_known ( regs, reg, value ) )
			machine_offer ( w, value );

	}

}

void analysis::machine_table ( worker& w, base::list < machine_pending >& pending, const machine_regs& regs, const machine_ins& ins, const machine_effect& fx, bool thumb ) {

	engine& e = *w.owner;
	database& db = *e.db;
	jump_table table = fx.table;
	uint32_t bound = fx.table_bound ? fx.table_bound : regs.bound;

	if ( fx.table_limit && ( !bound || fx.table_limit < bound ) )
		bound = fx.table_limit;
	bool absolute = db.cpu == isa::ARM32 && !table.anchor;

	bool stubs = table.type == table_kind::STUBS;
	bool split = table.type == table_kind::SPLIT;

	table.jump = ins.address;

	if ( !stubs && !split )
		table.type = table_kind::SCALED;

	table.big_endian = db.big;
	table.thumb_bit = false;

	if ( !bound || bound > 4096 || !table.entry_size )
		return;

	uint32_t valid = 0;

	for ( uint32_t k = 0; k < bound; k++ ) {

		uint64_t destination = 0;

		if ( !table_entry ( *e.file, table, k, destination ) )
			break;

		destination = machine_mask ( db, destination );

		bool mode = absolute ? ( destination & 1 ) != 0 : thumb;

		if ( !machine_code ( db, absolute ? destination & ~1ull : destination, mode ) )
			break;

		valid++;

	}

	if ( !valid )
		return;

	table.count = valid;

	for ( uint32_t k = 0; k < valid; k++ ) {

		uint64_t destination = 0;

		table_entry ( *e.file, table, k, destination );
		destination = machine_mask ( db, destination );

		bool mode = absolute ? ( destination & 1 ) != 0 : thumb;

		if ( absolute )
			destination &= ~1ull;

		mark_label ( e, destination );
		note_ref ( w, destination, ins.address, ref::TABLE );
		machine_hint ( db, destination, mode );

		machine_pending& next = pending.emplace ( );

		next.address = destination;
		next.regs = regs;
		next.regs.bound = 0;
		next.thumb = mode;
		next.it = db.cpu == isa::DESCRIBED ? ins.it : 0;

	}

	table.thumb_bit = absolute;

	if ( !stubs )
		machine_mark_data ( db, table.table, static_cast < uint64_t > ( valid ) * table.entry_size );

	if ( split )
		machine_mark_data ( db, table.index_table, valid );

	w.found.push ( table );

}

void analysis::machine_walk ( worker& w, uint64_t seed ) {

	engine& e = *w.owner;
	database& db = *e.db;
	base::list < machine_pending > pending;
	uint32_t passed = machine_passed ( db );
	uint32_t clobbered = machine_clobbered ( db );
	machine_pending& first = pending.emplace ( );
	int32_t seed_map = db.map_of ( seed );

	first.address = seed;
	first.thumb = db.cpu == isa::ARM32 && seed_map >= 0 && db.maps [ static_cast < size_t > ( seed_map ) ].thumb && atomic_test ( db.maps [ static_cast < size_t > ( seed_map ) ].thumb, seed - db.maps [ static_cast < size_t > ( seed_map ) ].start );
	machine_entry ( db, first.regs, seed, true );

	if ( db.cpu == isa::DESCRIBED && seed_map >= 0 )
		first.it = described_mode ( db.maps [ static_cast < size_t > ( seed_map ) ], seed - db.maps [ static_cast < size_t > ( seed_map ) ].start );

	while ( !pending.empty ( ) ) {

		machine_pending item = pending.back ( );
		machine_regs& regs = item.regs;
		uint64_t at = item.address;
		bool thumb = item.thumb;
		uint8_t it = item.it;

		pending.pop ( );

		for ( ;; ) {

			machine_ins ins;

			if ( !machine_claim ( w, at, thumb, it, ins ) )
				break;

			machine_effect fx;

			machine_apply ( db, regs, ins, fx );
			machine_record ( w, ins, fx );
			it = ins.it;

			uint64_t resume = ins.next ( );

			if ( ins.delay ) {

				machine_ins slot;
				machine_effect slot_fx;
				bool fetched = machine_claim ( w, ins.next ( ), thumb, 0, slot );

				if ( !fetched ) {

					int32_t index = db.map_of ( ins.next ( ) );

					if ( index >= 0 ) {

						const code_map& map = db.maps [ static_cast < size_t > ( index ) ];
						uint64_t offset = ins.next ( ) - map.start;

						fetched = offset < map.decodable && machine_read ( db, e.file->data + map.offset + offset, static_cast < size_t > ( map.decodable - offset ), ins.next ( ), false, 0, slot );

					}

				}

				if ( fetched && slot.control == x86::flow::NONE ) {

					machine_apply ( db, regs, slot, slot_fx );
					machine_record ( w, slot, slot_fx );

				}

				resume = ins.resume ( );

			}

			bool stop = false;

			switch ( ins.control ) {

				case x86::flow::CALL:

					machine_export ( w, regs, passed );

					if ( ins.direct ) {

						uint64_t target = ins.target;

						if ( target != resume && db.map_of ( target ) >= 0 ) {

							note_ref ( w, target, ins.address, ref::CALL );
							machine_hint ( db, target, fx.target_thumb );

							if ( db.cpu == isa::DESCRIBED && ins.it ) {

								code_map& callee = db.maps [ static_cast < size_t > ( db.map_of ( target ) ) ];

								described_mark ( callee, target - callee.start, ins.it );

							}

							w.calls.push ( target );

						}

						if ( !db.stops.empty ( ) && machine_stopping ( db, target ) )
							stop = true;

					} else {

						int32_t import = fx.slotted ? slot_import ( e, fx.slot ) : -1;

						if ( import >= 0 ) {

							note_ref ( w, fx.slot, ins.address, ref::CALL );

							if ( machine_noreturn ( e.file->imports [ static_cast < size_t > ( import ) ].name.get ( ) ) )
								stop = true;

						} else if ( fx.landed && machine_code ( db, fx.landing, fx.landing_thumb ) ) {

							note_ref ( w, fx.landing, ins.address, ref::CALL );
							machine_hint ( db, fx.landing, fx.landing_thumb );
							w.calls.push ( fx.landing );

							if ( !db.stops.empty ( ) && machine_stopping ( db, fx.landing ) )
								stop = true;

						}

					}

					machine_forget ( regs, clobbered );
					regs.compared = false;

					break;

				case x86::flow::JUMP:
				case x86::flow::BRANCH: {

					ref kind = ins.control == x86::flow::JUMP ? ref::JUMP : ref::BRANCH;

					if ( ins.direct ) {

						uint64_t target = ins.target;

						if ( db.map_of ( target ) >= 0 ) {

							note_ref ( w, target, ins.address, kind );
							mark_label ( e, target );
							machine_hint ( db, target, fx.target_thumb );

							machine_pending& next = pending.emplace ( );

							next.address = target;
							next.regs = regs;
							next.thumb = db.cpu == isa::ARM32 && fx.target_thumb;
							next.it = db.cpu == isa::DESCRIBED ? ins.it : 0;

							if ( fx.bound_taken )
								next.regs.bound = fx.bound_taken;

						}

					} else {

						int32_t import = fx.slotted ? slot_import ( e, fx.slot ) : -1;

						if ( import >= 0 )
							note_ref ( w, fx.slot, ins.address, ref::JUMP );
						else if ( fx.tabled )
							machine_table ( w, pending, regs, ins, fx, thumb );
						else if ( fx.landed && machine_code ( db, fx.landing, fx.landing_thumb ) ) {

							note_ref ( w, fx.landing, ins.address, ref::JUMP );
							mark_label ( e, fx.landing );
							machine_hint ( db, fx.landing, fx.landing_thumb );

							machine_pending& next = pending.emplace ( );

							next.address = fx.landing;
							next.regs = regs;
							next.thumb = fx.landing_thumb;
							next.it = db.cpu == isa::DESCRIBED ? ins.it : 0;

						}

					}

					if ( ins.control == x86::flow::BRANCH || ins.conditional ) {

						if ( fx.bound_fall )
							regs.bound = fx.bound_fall;

					} else
						stop = true;

					uint64_t other = 0;

					if ( described_fork ( ins, other ) ) {

						if ( db.map_of ( other ) >= 0 ) {

							note_ref ( w, other, ins.address, ref::BRANCH );
							mark_label ( e, other );

							machine_pending& next = pending.emplace ( );

							next.address = other;
							next.regs = regs;
							next.it = ins.it;

						}

						stop = true;

					}

					break;

				}

				case x86::flow::RETURN:
					stop = !ins.conditional;
					break;

				case x86::flow::STOP:
					stop = true;
					break;

				default:
					break;

			}

			if ( stop )
				break;

			at = resume;

		}

	}

}

void analysis::machine_setup ( database& db, const loader::binary& file ) {

	db.big = file.big_endian ( );
	db.xlen = file.wide ( ) ? 64 : 32;
	db.release6 = db.cpu == isa::MIPS && ( ( file.machine_flags >> 28 ) == 9 || ( file.machine_flags >> 28 ) == 10 );
	db.gp = db.cpu == isa::ARM32 ? 0 : file.global_pointer;
	db.gp2 = db.cpu == isa::PPC ? file.small_data2 : 0;

	for ( const loader::section& item : file.sections ) {

		if ( base::same_text ( item.name, L".got" ) ) {

			db.got_low = item.address;
			db.got_high = item.address + base::max ( item.size, item.raw );

		}

	}

	if ( db.cpu == isa::PPC )
		ppc_tables ( db, file );

	if ( db.cpu == isa::RISCV && !db.gp && file.entry ) {

		machine_regs regs;
		uint64_t at = file.entry;

		machine_entry ( db, regs, at, true );

		for ( int32_t k = 0; k < 12; k++ ) {

			uint64_t offset = 0;
			uint64_t value = 0;
			machine_ins ins;
			machine_effect fx;

			if ( !file.offset_of ( at, offset ) || !machine_read ( db, file.data + offset, static_cast < size_t > ( file.size - offset ), at, false, 0, ins ) )
				break;

			machine_apply ( db, regs, ins, fx );

			if ( ( ( regs.exact >> 3 ) & 1 ) && machine_known ( regs, 3, value ) ) {

				db.gp = value;

				break;

			}

			if ( ins.control != x86::flow::NONE )
				break;

			at = ins.next ( );

		}

	}

	for ( code_map& map : db.maps ) {

		map.data = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );

		if ( db.cpu == isa::ARM32 )
			map.thumb = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );

		if ( db.cpu == isa::DESCRIBED && described_modal ( db ) ) {

			map.modes [ 0 ] = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );
			map.modes [ 1 ] = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );

		}

	}

	if ( db.cpu != isa::ARM32 )
		return;

	for ( int32_t i = 0; i < file.mappings.count ( ); i++ ) {

		const loader::mapping& item = file.mappings [ static_cast < size_t > ( i ) ];

		if ( item.kind != 'd' )
			continue;

		uint64_t end = ~0ull;

		for ( int32_t k = i + 1; k < file.mappings.count ( ) && end == ~0ull; k++ ) {

			if ( file.mappings [ static_cast < size_t > ( k ) ].address > item.address )
				end = file.mappings [ static_cast < size_t > ( k ) ].address;

		}

		for ( code_map& map : db.maps ) {

			uint64_t from = base::max ( item.address, map.start );
			uint64_t to = base::min ( end, map.start + map.size );

			if ( from < to )
				atomic_cover ( map.data, from - map.start, to - from );

		}

	}

}

void analysis::machine_seeds ( engine& e, const base::list < seed_entry >& seeds ) {

	database& db = *e.db;

	if ( db.cpu != isa::ARM32 )
		return;

	for ( const seed_entry& seed : seeds )
		machine_hint ( db, seed.address, machine_mode ( db, seed.address ) );

}

analysis::word_kind analysis::machine_classify ( const database& db, const uint8_t* bytes, size_t room, bool thumb ) {

	switch ( db.cpu ) {

		case isa::ARM32:
			return arm32_classify ( bytes, room, thumb );

		case isa::RISCV:
			return riscv_classify ( bytes, room );

		case isa::MIPS:
			return mips_classify ( db, bytes, room );

		case isa::PPC:
			return ppc_classify ( db, bytes, room );

		case isa::DESCRIBED:
			return described_classify ( db, bytes, room );

		default:
			return word_kind::OTHER;

	}

}

bool analysis::machine_boundary ( const engine& e, const code_map& map, uint64_t offset ) {

	const database& db = *e.db;

	if ( !offset || atomic_test ( map.covered, offset - 1 ) )
		return true;

	if ( map.data && atomic_test ( map.data, offset ) )
		return false;

	const uint8_t* bytes = e.file->data + map.offset + offset;

	for ( uint64_t back = 2; back <= 8; back *= 2 ) {

		if ( offset < back || ( ( db.cpu == isa::MIPS || db.cpu == isa::PPC ) && back == 2 ) )
			continue;

		word_kind kind = machine_classify ( db, bytes - back, static_cast < size_t > ( back ), back == 2 );

		if ( back < 8 && ( kind == word_kind::END || kind == word_kind::PAD ) )
			return true;

		if ( kind == word_kind::END_DELAYED && back == ( db.cpu == isa::DESCRIBED ? described_unit ( db ) * 2 : 8 ) )
			return true;

	}

	return false;

}

void analysis::machine_prologues ( engine& e, base::list < uint64_t >& out ) {

	database& db = *e.db;

	for ( const code_map& map : db.maps ) {

		uint64_t offset = 0;

		while ( offset < map.decodable ) {

			if ( atomic_test ( map.covered, offset ) ) {

				uint64_t end = db.covered_end ( map.start + offset, map.start + map.decodable );

				offset = end - map.start;

				continue;

			}

			uint64_t gap_end = db.uncovered_end ( map.start + offset, map.start + map.decodable ) - map.start;
			bool thumb = machine_mode ( db, map.start + offset );
			uint64_t unit = machine_unit ( db, thumb );
			bool fresh = true;
			bool later = false;

			for ( uint64_t at = ( offset + unit - 1 ) & ~( unit - 1 ); at + unit <= gap_end; at += unit ) {

				if ( map.data && atomic_test ( map.data, at ) ) {

					fresh = true;
					later = false;

					continue;

				}

				word_kind kind = db.cpu == isa::DESCRIBED ? described_scan ( db, e.file->data + map.offset + at, static_cast < size_t > ( gap_end - at ) ) : machine_classify ( db, e.file->data + map.offset + at, static_cast < size_t > ( gap_end - at ), thumb );

				if ( kind == word_kind::PAD ) {

					fresh = true;
					later = false;

					continue;

				}

				if ( fresh && kind == word_kind::OPEN ) {

					machine_hint ( db, map.start + at, thumb );
					out.push ( map.start + at );

				}

				fresh = later || kind == word_kind::END;
				later = kind == word_kind::END_DELAYED;

			}

			offset = gap_end;

		}

	}

}

int32_t analysis::machine_thunk ( const engine& e, uint64_t start ) {

	const database& db = *e.db;
	machine_regs regs;
	uint64_t at = start;

	if ( db.cpu == isa::PPC && ( db.xlen == 32 || db.gp ) ) {

		int32_t found = ppc_stub_import ( e, start );

		if ( found >= 0 )
			return found;

	}

	machine_entry ( db, regs, start, true );

	for ( int32_t k = 0; k < 6; k++ ) {

		machine_ins ins;
		machine_effect fx;

		if ( !machine_decode ( db, at, ins ) )
			return -1;

		machine_apply ( db, regs, ins, fx );

		if ( ins.control == x86::flow::JUMP && !ins.direct )
			return fx.slotted ? slot_import ( e, fx.slot ) : -1;

		if ( ins.control != x86::flow::NONE )
			return -1;

		at = ins.next ( );

	}

	return -1;

}

bool analysis::machine_noreturn ( const wchar_t* name ) {

	static const wchar_t* const list [ ] = { L"__stack_chk_fail", L"__assert_fail", L"__assert_func", L"__cxa_throw", L"__cxa_rethrow", L"__cxa_bad_cast", L"__cxa_pure_virtual", L"_Unwind_Resume", L"pthread_exit", L"__libc_start_main", L"__chk_fail", L"__fortify_fail", L"err", L"errx", L"verr", L"verrx", L"siglongjmp", L"_longjmp", L"__longjmp_chk", L"_ZSt9terminatev" };

	if ( is_noreturn_name ( name ) )
		return true;

	if ( !name || !name [ 0 ] )
		return false;

	for ( const wchar_t* item : list ) {

		if ( base::same_text ( item, name ) )
			return true;

	}

	return false;

}

int32_t analysis::machine_stub ( const engine& e, uint64_t start ) {

	const database& db = *e.db;
	machine_regs regs;
	uint64_t at = start;

	machine_entry ( db, regs, start, true );

	for ( int32_t k = 0; k < 4; k++ ) {

		uint64_t offset = 0;
		machine_ins ins;
		machine_effect fx;
		int32_t index = db.map_of ( at );

		if ( index < 0 || !e.file->offset_of ( at, offset ) )
			return -1;

		const code_map& map = db.maps [ static_cast < size_t > ( index ) ];

		if ( at - map.start >= map.decodable || !machine_read ( db, e.file->data + offset, static_cast < size_t > ( map.decodable - ( at - map.start ) ), at, false, 0, ins ) )
			return -1;

		machine_apply ( db, regs, ins, fx );

		if ( ins.control == x86::flow::JUMP && !ins.direct )
			return fx.slotted ? slot_import ( e, fx.slot ) : -1;

		if ( ins.control != x86::flow::NONE )
			return -1;

		at = ins.next ( );

	}

	return -1;

}

void analysis::machine_stops ( engine& e, base::list < seed_entry >& seeds ) {

	database& db = *e.db;
	const loader::binary& file = *e.file;

	for ( const loader::symbol& item : file.functions ) {

		if ( machine_noreturn ( item.name.get ( ) ) )
			db.stops.push ( item.address );

	}

	for ( const loader::section& item : file.sections ) {

		bool stubs = item.name [ 0 ] == L'.' && item.name [ 1 ] == L'p' && item.name [ 2 ] == L'l' && item.name [ 3 ] == L't';

		if ( item.type != loader::kind::CODE || !item.raw || !stubs || db.cpu == isa::MIPS )
			continue;

		uint64_t unit = 4;
		uint64_t end = item.address + base::min ( item.raw, item.size ? item.size : item.raw );

		for ( uint64_t at = item.address; at + unit <= end; at += unit ) {

			int32_t import = machine_stub ( e, at );

			if ( import < 0 || machine_stub ( e, at + unit ) == import )
				continue;

			seed_entry seed = { at, 0, FROM_SYMBOLS };

			seeds.push ( seed );

			if ( machine_noreturn ( file.imports [ static_cast < size_t > ( import ) ].name.get ( ) ) )
				db.stops.push ( at );

		}

	}

	unique_addresses ( db.stops );

}

bool analysis::machine_stopping ( const database& db, uint64_t target ) {

	int32_t low = 0;
	int32_t high = db.stops.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t value = db.stops [ static_cast < size_t > ( middle ) ];

		if ( value == target )
			return true;

		if ( value < target )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return false;

}

bool analysis::machine_replay ( const database& db, uint64_t address, machine_regs& regs, machine_ins& ins ) {

	if ( !machine_decode ( db, address, ins ) )
		return false;

	uint64_t from = address;

	for ( int32_t k = 0; k < 16 && db.function_starting ( from ) < 0; k++ ) {

		if ( !from || !db.is_covered ( from - 1 ) )
			break;

		uint64_t prior = db.instruction_at ( from - 1 );
		machine_ins step;

		if ( prior >= from || !db.is_start ( prior ) || !machine_decode ( db, prior, step ) )
			break;

		if ( ( step.control == x86::flow::JUMP || step.control == x86::flow::RETURN || step.control == x86::flow::STOP ) && !step.conditional )
			break;

		from = prior;

	}

	machine_entry ( db, regs, from, db.function_starting ( from ) >= 0 );

	uint32_t clobbered = machine_clobbered ( db );
	bool pending_clobber = false;

	for ( uint64_t at = from; at < address; ) {

		machine_ins step;
		machine_effect fx;

		if ( !machine_decode ( db, at, step ) )
			break;

		machine_apply ( db, regs, step, fx );

		if ( pending_clobber ) {

			machine_forget ( regs, clobbered );
			pending_clobber = false;

		}

		if ( step.control == x86::flow::CALL ) {

			if ( step.delay )
				pending_clobber = true;
			else
				machine_forget ( regs, clobbered );

		}

		at = step.next ( );

	}

	return true;

}

bool analysis::machine_effect_at ( const database& db, uint64_t address, machine_ins& ins, machine_effect& fx ) {

	if ( db.bytecode ( ) )
		return bytecode_effect ( db, address, ins, fx );

	machine_regs regs;

	if ( !machine_replay ( db, address, regs, ins ) )
		return false;

	machine_apply ( db, regs, ins, fx );

	return true;

}

bool analysis::machine_branch_slot ( const database& db, uint64_t address, uint64_t& slot ) {

	machine_ins ins;
	machine_effect fx;

	if ( !machine_effect_at ( db, address, ins, fx ) || ins.direct || ( ins.control != x86::flow::CALL && ins.control != x86::flow::JUMP ) || !fx.slotted )
		return false;

	slot = fx.slot;

	return true;

}

uint64_t analysis::machine_bridge ( const database& db, uint64_t start, uint64_t from, uint64_t stop ) {

	int32_t index = db.map_of ( from );

	if ( index < 0 || from >= stop || !db.file )
		return from;

	const code_map& map = db.maps [ static_cast < size_t > ( index ) ];
	uint64_t at = from;

	while ( at < stop && at - from < 0x4000 && at - map.start < map.size && !bit ( map.covered, at - map.start ) )
		at++;

	if ( at >= stop || at - map.start >= map.size || !bit ( map.covered, at - map.start ) )
		return from;

	uint64_t run_end = db.covered_end ( at, stop );
	int32_t low = 0;
	int32_t high = db.refs.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( db.ref_target ( db.refs [ static_cast < size_t > ( middle ) ] ) < at )
			low = middle + 1;
		else
			high = middle;

	}

	for ( int32_t i = low; i < db.refs.count ( ); i++ ) {

		const xref& item = db.refs [ static_cast < size_t > ( i ) ];
		uint64_t target = db.ref_target ( item );
		uint64_t source = db.ref_source ( item );

		if ( target >= run_end )
			break;

		if ( ( item.type == ref::BRANCH || item.type == ref::JUMP || item.type == ref::TABLE ) && source >= start && source < from )
			return at;

	}

	return from;

}

bool analysis::machine_opening ( const database& db, uint64_t address ) {

	int32_t index = db.map_of ( address );

	if ( index < 0 )
		return false;

	const code_map& map = db.maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;

	if ( !offset || !bit ( map.covered, offset - 1 ) || ( map.data && bit ( map.data, offset - 1 ) ) )
		return true;

	uint64_t prior = db.instruction_at ( address - 1 );
	machine_ins ins;

	if ( prior >= address || !machine_decode ( db, prior, ins ) )
		return true;

	uint64_t slot_unit = db.cpu == isa::MIPS ? 4 : ( db.cpu == isa::DESCRIBED && described_delayed ( db ) ? described_unit ( db ) : 0 );

	if ( slot_unit && prior >= slot_unit && db.is_start ( prior - slot_unit ) ) {

		machine_ins branch;

		if ( machine_decode ( db, prior - slot_unit, branch ) && branch.delay && !branch.conditional && ( branch.control == x86::flow::JUMP || branch.control == x86::flow::RETURN ) )
			return true;

	}

	if ( ( ins.control == x86::flow::JUMP || ins.control == x86::flow::RETURN || ins.control == x86::flow::STOP ) && !ins.conditional && !ins.delay )
		return true;

	if ( ins.control == x86::flow::CALL && ins.direct && !db.stops.empty ( ) && machine_stopping ( db, ins.target ) )
		return true;

	return machine_nop ( ins );

}

bool analysis::machine_nop ( const machine_ins& ins ) {

	const char* name = ins.name ( );

	return name [ 0 ] == 'n' && name [ 1 ] == 'o' && name [ 2 ] == 'p' && ( !name [ 3 ] || name [ 3 ] == '.' );

}