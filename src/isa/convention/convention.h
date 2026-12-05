#pragma once

#include "isa/instruction/instruction.h"

namespace isa {

	struct argument_register {

		const char* name;
		int8_t slot;

	};

	struct calling_convention {

		const char* name = nullptr;
		const argument_register* registers = nullptr;
		int32_t count = 0;
		const char* const* slot_names = nullptr;
		int32_t slots = 0;
		const char* result = nullptr;
		bool destination_first = true;

	};

	struct argument_scan {

		uint32_t used = 0;
		uint32_t written = 0;
		int32_t scanned = 0;
		bool stopped = false;

	};

	int32_t register_slot ( const calling_convention& cc, const char* token, int32_t length );

	bool move_class ( const char* name );

	bool reads_only ( const char* name );

	bool saves_registers ( const char* name );

	void note_operand ( const calling_convention& cc, const char* text, bool write, argument_scan& scan );

	void scan_algebraic ( const calling_convention& cc, const instruction& ins, argument_scan& scan );

	void scan_instruction ( const calling_convention& cc, const instruction& ins, argument_scan& scan );

	void infer_arguments ( const description& cpu, const calling_convention& cc, const uint8_t* bytes, size_t size, uint64_t address, argument_scan& out );

	int32_t argument_count ( const argument_scan& scan );

}