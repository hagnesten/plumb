#pragma once

#include "analysis/discovery/discovery.h"
#include "cil/instruction/instruction.h"
#include "jvm/instruction/instruction.h"
#include "bytecode/instruction/instruction.h"

namespace analysis {

	struct managed_ins {

		isa cpu = isa::X86;
		uint64_t address = 0;
		uint64_t origin = 0;
		uint32_t length = 0;
		x86::flow control = x86::flow::NONE;
		bool direct = false;
		uint64_t target = 0;
		cil::instruction il;
		jvm::instruction java;
		bytecode::instruction script;

		bool scripted ( ) const {

			return cpu == isa::PYTHON || cpu == isa::LUA;

		}

		uint64_t next ( ) const {

			return address + length;

		}

		const char* name ( ) const;

	};

	struct managed_ref {

		uint64_t target = 0;
		ref type = ref::READ;

	};

	x86::flow cil_control ( cil::flow value );

	x86::flow jvm_control ( jvm::flow value );

	x86::flow script_control ( bytecode::flow value );

	bool script_read ( const loader::binary& file, isa cpu, uint64_t address, uint64_t origin, managed_ins& out );

	void managed_set_bit ( uint64_t* words, uint64_t index );

	bool managed_read ( const loader::binary& file, isa cpu, const uint8_t* bytes, size_t room, uint64_t address, uint64_t origin, managed_ins& out );

	bool managed_decode ( const database& db, uint64_t address, managed_ins& out );

	bool managed_flow ( const database& db, uint64_t address, flow_step& out );

	bool managed_nop ( const managed_ins& ins );

	void managed_cases ( const managed_ins& ins, base::list < uint64_t >& out );

	bool managed_switch ( const database& db, uint64_t address, base::list < uint64_t >& out );

	void managed_refs ( const loader::binary& file, const managed_ins& ins, base::list < managed_ref >& out );

	void managed_roots ( const database& db, uint64_t function, base::list < uint64_t >& out );

	bool managed_build ( database& db, const loader::binary& source, double started );

	void managed_maps ( database& db, const loader::binary& source );

	bool managed_mixed ( database& db, const loader::binary& source, double started );

	bool managed_scan ( database& db, const loader::binary& source, double started );

}