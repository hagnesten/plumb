#pragma once

#include "python/interpreter/interpreter.h"

namespace python {

	bool same_identity ( const value& a, const value& b );

	const entry* find_text ( const table& map, const str_object* key );

}
