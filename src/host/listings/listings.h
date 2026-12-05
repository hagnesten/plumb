#pragma once

#include "loader/binary/binary.h"
#include "cil/printer/printer.h"
#include "base/writer/writer.h"

namespace host {

	struct metadata_names : cil::resolver {

		const loader::binary* file = nullptr;

		bool token ( const cil::instruction& ins, wchar_t* out, int32_t room ) override;

	};

	bool managed_listing ( const loader::binary& file, base::list < char >& out, uint64_t& decoded, uint64_t& bad, uint64_t& bytes );

	void listing_emit ( base::list < char >& out, const base::writer& line );

	void listing_pad ( base::writer& line, int32_t column );

	void listing_il_label ( base::writer& line, uint32_t offset );

	void listing_cil_method ( const loader::binary& file, int32_t index, base::list < char >& out, uint64_t& decoded, uint64_t& bad, uint64_t& bytes );

	void listing_jvm_method ( const loader::binary& file, int32_t index, base::list < char >& out, uint64_t& decoded, uint64_t& bad, uint64_t& bytes );

	void listing_script_function ( const loader::binary& file, int32_t index, base::list < char >& out, uint64_t& decoded, uint64_t& bad, uint64_t& bytes );

}