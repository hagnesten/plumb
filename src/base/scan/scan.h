#pragma once

#include "base/types/types.h"

namespace base {

	struct scanner {

		const char* at = nullptr;
		const char* end = nullptr;

	};

	void scan_spaces ( scanner& text );

	void scan_line_end ( scanner& text );

	bool scan_done ( const scanner& text );

	bool scan_line_over ( const scanner& text );

	bool scan_word ( scanner& text, const char* word );

	bool scan_real ( scanner& text, double& out );

	bool scan_float ( scanner& text, float& out );

	bool scan_int ( scanner& text, int32_t& out );

	int32_t scan_token ( scanner& text, char* out, int32_t room );

}