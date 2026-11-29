#pragma once

#include "loader/binary/binary.h"
#include "cil/printer/printer.h"

namespace host {

	struct metadata_names : cil::resolver {

		const loader::binary* file = nullptr;

		bool token ( const cil::instruction& ins, wchar_t* out, int32_t room ) override;

	};

	bool managed_listing ( const loader::binary& file, base::list < char >& out, uint64_t& decoded, uint64_t& bad, uint64_t& bytes );

}
