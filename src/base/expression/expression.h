#pragma once

#include "base/types/types.h"

namespace base {

	struct expression_reader {

		const wchar_t* at = nullptr;
		bool ok = true;
		int32_t depth = 0;

	};

	constexpr int32_t expression_depth_limit = 64;

	bool evaluate ( const wchar_t* text, double& out );

	void expression_space ( expression_reader& reader );

	double expression_sum ( expression_reader& reader );

	double expression_product ( expression_reader& reader );

	double expression_factor ( expression_reader& reader );

	double expression_number ( expression_reader& reader );

}