#pragma once

#include "decompiler/dalvik/lift/lift.h"

namespace decompiler::dalvik {

	void prepare_header ( java::method_state& state, const dex_source& from );

	bool decode_code ( java::method_state& state, dex_sim& sim );

	void read_tries ( java::method_state& state, dex_sim& sim );

	void build_blocks ( java::method_state& state, dex_sim& sim );

	bool lift_blocks ( java::method_state& state, dex_sim& sim );

	bool prepare_method ( java::method_state& state, const loader::dex_image& image, const loader::binary& file, int32_t method );

	bool build_method ( java::method_state& state, const loader::dex_image& image, const loader::binary& file, int32_t method );

}
