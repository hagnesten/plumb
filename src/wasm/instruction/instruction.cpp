#include "wasm/instruction/instruction.h"

bool wasm::instruction::direct ( ) const {

	return resolved && control != flow::NONE && control != flow::RETURN && control != flow::STOP;

}

const char* wasm::value_name ( int64_t code ) {

	switch ( code ) {

		case -0x01:
			return "i32";

		case -0x02:
			return "i64";

		case -0x03:
			return "f32";

		case -0x04:
			return "f64";

		case -0x05:
			return "v128";

		case -0x08:
			return "i8";

		case -0x09:
			return "i16";

		case -0x0C:
			return "nullexnref";

		case -0x0D:
			return "nullfuncref";

		case -0x0E:
			return "nullexternref";

		case -0x0F:
			return "nullref";

		case -0x10:
			return "funcref";

		case -0x11:
			return "externref";

		case -0x12:
			return "anyref";

		case -0x13:
			return "eqref";

		case -0x14:
			return "i31ref";

		case -0x15:
			return "structref";

		case -0x16:
			return "arrayref";

		case -0x17:
			return "exnref";

		case -0x19:
			return "stringref";

		case -0x1A:
			return "stringview_wtf8";

		case -0x1E:
			return "stringview_wtf16";

		case -0x1F:
			return "stringview_iter";

		case -0x40:
			return "";

		default:
			return nullptr;

	}

}
