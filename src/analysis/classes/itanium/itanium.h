#pragma once

#include "analysis/classes/reader/reader.h"

namespace analysis {

	bool itanium_type_name ( const char* raw, wchar_t* out, int32_t room );

	bool itanium_type_info ( const class_reader& reader, uint64_t typeinfo, wchar_t* out, int32_t room );

	void itanium_bases ( const class_reader& reader, uint64_t typeinfo, database& db, class_info& item );

	void find_itanium_classes ( database& db, const class_reader& reader );

}
