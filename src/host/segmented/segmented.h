#pragma once

#include "loader/binary/binary.h"
#include "x86/printer/printer.h"
#include "base/writer/writer.h"

namespace host {

	struct segment_names : x86::symbolizer {

		const loader::binary* file = nullptr;

		bool name ( uint64_t address, bool code, wchar_t* out, int32_t room ) override;

	};

	struct segmented_listing {

		segment_names names;
		x86::instruction history [ 8 ];
		int32_t count = 0;

		void text ( const x86::instruction& ins, base::writer& line );

		void clear ( );

	};

	void listing_address ( const loader::binary& file, uint64_t address, base::writer& line );

}
