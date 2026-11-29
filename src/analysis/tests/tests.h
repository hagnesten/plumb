#pragma once

#include "analysis/database/database.h"
#include "base/writer/writer.h"

namespace analysis {

	void blob_put ( base::list < uint8_t >& image, uint64_t at, uint64_t value, int32_t size );

	void blob_bytes ( base::list < uint8_t >& image, uint64_t at, const uint8_t* bytes, int32_t count );

	void build_blob ( base::list < uint8_t >& image );

	bool has_ref ( const database& db, uint64_t target, uint64_t source, ref type );

	void blob_check ( bool ok, const wchar_t* what, int32_t& failures, int32_t& passed, base::writer& line );

	int32_t analysis_self_test ( wchar_t* report, int32_t room );

}
