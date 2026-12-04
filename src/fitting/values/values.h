#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"
#include "fitting/model/model.h"

namespace fitting {

	void format_value ( const node& item, const uint8_t* bytes, int32_t size, int32_t pointer_size, base::writer& out );

	void format_hex ( const uint8_t* bytes, int32_t size, base::writer& out );

	bool encode_value ( const node& item, const wchar_t* text, int32_t pointer_size, uint8_t* out, int32_t room, int32_t& length );

	void c_type ( const model& m, const node& item, base::writer& out );

	void c_suffix ( const node& item, base::writer& out );

	void plain_type ( const model& m, const node& item, base::writer& out );

	bool needs_math_types ( const model& m );

}
