#pragma once

#include "analysis/discovery/discovery.h"
#include "arm32/instruction/instruction.h"
#include "riscv/instruction/instruction.h"
#include "mips/instruction/instruction.h"
#include "ppc/instruction/instruction.h"
#include "dalvik/instruction/instruction.h"
#include "wasm/instruction/instruction.h"
#include "isa/instruction/instruction.h"

namespace analysis {

	union machine_body {

		arm32::instruction as_arm;
		riscv::instruction as_risc;
		mips::instruction as_mips;
		ppc::instruction as_ppc;
		dalvik::instruction as_dalvik;
		wasm::instruction as_wasm;
		::isa::instruction as_table;

		machine_body ( ) : as_arm ( ) { }

	};

	struct machine_ins {

		isa cpu = isa::X86;
		uint64_t address = 0;
		uint64_t target = 0;
		uint32_t length = 0;
		uint8_t it = 0;
		x86::flow control = x86::flow::NONE;
		bool direct = false;
		bool conditional = false;
		bool delay = false;
		bool thumb = false;
		machine_body body;

		uint64_t next ( ) const {

			return address + length;

		}

		uint64_t resume ( ) const {

			return address + ( delay ? length * 2 : length );

		}

		const char* name ( ) const;

	};

	enum class reg_shape : uint8_t {

		NONE,
		INDEX,
		ELEMENT,
		ENTRY,
		OFFSET,

	};

	enum class word_kind : uint8_t {

		OTHER,
		PAD,
		END,
		END_DELAYED,
		OPEN,

	};

	struct machine_regs {

		uint64_t value [ 32 ] = { };
		uint64_t loaded [ 32 ] = { };
		uint64_t table [ 32 ] = { };
		uint64_t anchor [ 32 ] = { };
		reg_shape form [ 32 ] = { };
		uint8_t shift [ 32 ] = { };
		uint8_t width [ 32 ] = { };
		uint16_t limit [ 32 ] = { };
		uint32_t known = 0;
		uint32_t exact = 0;
		uint32_t holds = 0;
		uint32_t pinned = 0;
		uint32_t signs = 0;
		uint32_t tentative = 0;
		uint32_t pointer = 0;
		uint64_t compare = 0;
		uint32_t compare_reg = 32;
		bool compared = false;
		uint32_t bound = 0;

	};

	struct machine_effect {

		uint64_t target = 0;
		uint64_t value = 0;
		uint64_t slot = 0;
		uint64_t landing = 0;
		uint64_t stored = 0;
		uint64_t pool = 0;
		ref type = ref::READ;
		uint8_t pool_size = 0;
		bool referenced = false;
		bool valued = false;
		bool slotted = false;
		bool landed = false;
		bool landing_thumb = false;
		bool target_thumb = false;
		bool storing = false;
		bool tabled = false;
		uint32_t table_bound = 0;
		uint32_t table_limit = 0;
		uint32_t bound_taken = 0;
		uint32_t bound_fall = 0;
		jump_table table;

	};

	struct machine_pending {

		uint64_t address = 0;
		machine_regs regs;
		bool thumb = false;
		uint8_t it = 0;

	};

	template < typename kind >
	x86::flow machine_converted ( kind value ) {

		switch ( value ) {

			case kind::JUMP:
				return x86::flow::JUMP;

			case kind::BRANCH:
				return x86::flow::BRANCH;

			case kind::CALL:
				return x86::flow::CALL;

			case kind::RETURN:
				return x86::flow::RETURN;

			case kind::STOP:
				return x86::flow::STOP;

			default:
				return x86::flow::NONE;

		}

	}

	void machine_shaped ( machine_regs& regs, uint32_t to, reg_shape form, uint64_t table, uint8_t shift, uint8_t width, bool sign, uint64_t anchor, uint16_t limit );

	uint64_t machine_mask ( const database& db, uint64_t value );

	bool machine_word ( const database& db, uint64_t address, uint32_t size, uint64_t& value );

	bool machine_mode ( const database& db, uint64_t address );

	uint64_t machine_unit ( const database& db, bool thumb );

	bool machine_read ( const database& db, const uint8_t* bytes, size_t size, uint64_t address, bool thumb, uint8_t it, machine_ins& out );

	uint8_t machine_it ( const database& db, const code_map& map, uint64_t offset );

	bool machine_decode ( const database& db, uint64_t address, machine_ins& out );

	bool machine_flow ( const database& db, uint64_t address, flow_step& out );

	bool machine_code ( const database& db, uint64_t address, bool thumb );

	void machine_set ( machine_regs& regs, uint32_t reg, uint64_t value, bool exact );

	void machine_clear ( machine_regs& regs, uint32_t reg );

	void machine_point ( machine_regs& regs, uint32_t reg, bool pointer );

	bool machine_pointer ( const machine_regs& regs, uint32_t reg );

	void machine_range ( machine_regs& regs, uint32_t reg, uint64_t mask );

	void machine_copy ( machine_regs& regs, uint32_t to, uint32_t from );

	bool machine_known ( const machine_regs& regs, uint32_t reg, uint64_t& value );

	void machine_shifted ( const database& db, machine_regs& regs, uint32_t to, uint32_t from, uint32_t amount );

	void machine_add ( const database& db, machine_regs& regs, uint32_t to, uint32_t left, uint32_t right, uint32_t shift, machine_effect& out );

	void machine_load ( const database& db, machine_regs& regs, uint32_t to, uint32_t base, int64_t offset, uint32_t width, bool sign, machine_effect& out );

	void machine_store ( const database& db, const machine_regs& regs, uint32_t source, uint32_t base, int64_t offset, uint32_t width, machine_effect& out );

	void machine_through ( const machine_regs& regs, uint32_t reg, int64_t offset, machine_effect& out );

	void machine_produced ( const database& db, const machine_regs& regs, uint32_t reg, machine_effect& out );

	void machine_entry ( const database& db, machine_regs& regs, uint64_t start, bool function );

	void machine_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out );

	uint32_t machine_passed ( const database& db );

	uint32_t machine_clobbered ( const database& db );

	void machine_forget ( machine_regs& regs, uint32_t mask );

	void machine_hint ( database& db, uint64_t address, bool thumb );

	void machine_mark_data ( database& db, uint64_t address, uint64_t size );

	bool machine_claim ( worker& w, uint64_t at, bool thumb, uint8_t it, machine_ins& out );

	void machine_record ( worker& w, const machine_ins& ins, const machine_effect& fx );

	void machine_offer ( worker& w, uint64_t value );

	void machine_export ( worker& w, const machine_regs& regs, uint32_t mask );

	void machine_table ( worker& w, base::list < machine_pending >& pending, const machine_regs& regs, const machine_ins& ins, const machine_effect& fx, bool thumb );

	void machine_walk ( worker& w, uint64_t seed );

	void machine_setup ( database& db, const loader::binary& file );

	void machine_seeds ( engine& e, const base::list < seed_entry >& seeds );

	word_kind machine_classify ( const database& db, const uint8_t* bytes, size_t room, bool thumb );

	bool machine_boundary ( const engine& e, const code_map& map, uint64_t offset );

	void machine_prologues ( engine& e, base::list < uint64_t >& out );

	int32_t machine_thunk ( const engine& e, uint64_t start );

	bool machine_noreturn ( const wchar_t* name );

	int32_t machine_stub ( const engine& e, uint64_t start );

	void machine_stops ( engine& e, base::list < seed_entry >& seeds );

	bool machine_stopping ( const database& db, uint64_t target );

	bool machine_replay ( const database& db, uint64_t address, machine_regs& regs, machine_ins& ins );

	bool machine_effect_at ( const database& db, uint64_t address, machine_ins& ins, machine_effect& fx );

	bool machine_branch_slot ( const database& db, uint64_t address, uint64_t& slot );

	bool machine_nop ( const machine_ins& ins );

	uint64_t machine_bridge ( const database& db, uint64_t start, uint64_t from, uint64_t stop );

	bool machine_opening ( const database& db, uint64_t address );

}
