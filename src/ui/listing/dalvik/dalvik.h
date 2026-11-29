#pragma once

#include "ui/core/app/app.h"
#include "analysis/machine/machine.h"
#include "analysis/bytecode/bytecode.h"
#include "loader/dexlines/dexlines.h"
#include "base/writer/writer.h"

namespace ui {

	struct dalvik_head_cache {

		const analysis::database* db = nullptr;
		uint64_t function = 0;
		bool filled = false;
		base::list < loader::dex_line > lines;

	};

	extern dalvik_head_cache dalvik_heads;

	constexpr int32_t dalvik_directive_remark = 3;

	constexpr int32_t dalvik_head_remark = 4;

	bool dalvik_listing ( const app& owner );

	int32_t bytecode_head_rows ( const app& owner, int32_t function );

	void bytecode_splits ( const app& owner, uint64_t from, uint64_t to, base::list < uint64_t >& splits );

	int32_t bytecode_directive_rows ( const app& owner, uint64_t address );

	const loader::dex_part* dalvik_part ( const app& owner, uint64_t address );

	void dalvik_compose ( const wchar_t* text, const wchar_t* note, uint8_t depth, uint64_t target, const row_columns& cols, row_line& out );

	bool dalvik_remark ( const app& owner, uint64_t address, int32_t kind, uint32_t sub, const row_columns& cols, row_line& out );

	void dalvik_summary ( const app& owner, uint64_t function, base::writer& out );

	void dalvik_register_names ( const app& owner, uint64_t address, const analysis::machine_ins& ins, base::writer& out );

	bool dalvik_core_note ( const app& owner, uint64_t address, const analysis::machine_ins& ins, base::writer& out, tone& color, uint64_t& target );

	bool dalvik_note ( const app& owner, uint64_t address, const analysis::machine_ins& ins, base::writer& out, tone& color, uint64_t& target );

	void dalvik_event_line ( const loader::dex_part& part, const analysis::bytecode_event& item, base::writer& text, base::writer& note );

}
