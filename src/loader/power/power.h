#pragma once

#include "base/types/types.h"
#include "loader/binary/binary.h"

namespace loader {

	struct power_name {

		uint64_t address;
		int32_t index;
		bool function;

	};

	void power_symbols ( binary& file, uint16_t machine );

	void power_relocate ( binary& file, bool wide );

	void power_plt_names ( binary& file );

	void power_table_labels ( binary& file, bool wide );

	bool power_has_symbol ( const binary& file, uint64_t address );

	int32_t power_find ( const base::list < power_name >& sorted, uint64_t address );

}
