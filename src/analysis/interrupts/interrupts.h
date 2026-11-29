#pragma once

#include "analysis/database/database.h"
#include "base/writer/writer.h"

namespace analysis {

	struct interrupt_name {

		uint8_t vector;
		uint16_t function;
		const wchar_t* text;

	};

	struct interrupt_service {

		uint8_t vector;
		bool by_ax;
		const wchar_t* text;

	};

	extern const interrupt_name interrupt_names [ ];

	extern const int32_t interrupt_name_count;

	extern const interrupt_service interrupt_services [ ];

	extern const int32_t interrupt_service_count;

	constexpr uint16_t interrupt_whole = 0xFFFF;

	const interrupt_service* interrupt_owner ( uint8_t vector );

	const wchar_t* interrupt_text ( uint8_t vector, int32_t function );

	bool interrupt_vector ( const x86::instruction& ins, uint8_t& vector );

	int32_t interrupt_function ( const x86::instruction* items, int32_t count, uint8_t vector );

	bool interrupt_returns ( uint8_t vector, int32_t function );

	bool interrupt_comment ( uint8_t vector, int32_t function, base::writer& out );

	int32_t interrupt_history ( const database& db, uint64_t address, x86::instruction* items, int32_t room );

	bool interrupt_note ( const database& db, const x86::instruction& ins, base::writer& out );

	struct interrupt_case {

		const uint8_t* bytes;
		int32_t count;
		const wchar_t* text;
		bool returns;

	};

	extern const uint8_t interrupt_code [ ];

	extern const interrupt_case interrupt_cases [ ];

	extern const int32_t interrupt_case_count;

	bool interrupt_check ( const interrupt_case& item );

	int32_t interrupt_self_test ( wchar_t* report, int32_t room );

}
