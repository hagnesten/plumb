#pragma once

#include "loader/binary/binary.h"

namespace host {

	void bytecode_emit ( base::list < char >& out, const base::writer& line );

	bool bytecode_listing ( const loader::binary& file, base::list < char >& out, uint64_t& decoded, uint64_t& bad, uint64_t& bytes );

}
