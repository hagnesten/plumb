#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	extern const wchar_t* const input_extensions [ 10 ];

	int32_t input_match ( const database& data, const wchar_t* path );

	bool find_input ( const database& data, const wchar_t* database_path, base::writer& found, base::writer& report );

}
