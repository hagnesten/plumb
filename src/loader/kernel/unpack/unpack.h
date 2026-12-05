#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"

namespace loader {

	bool gzip_member ( const uint8_t* data, uint64_t size, base::list < uint8_t >& out );

	bool bzimage_payload ( const uint8_t* data, uint64_t size, uint64_t& offset, uint64_t& length );

	bool unpack_file ( const uint8_t* data, uint64_t size, base::list < uint8_t >& out, base::writer& what );

}