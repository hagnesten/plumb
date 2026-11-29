#pragma once

#include "decompiler/java/model/model.h"

namespace decompiler::java {

	struct copy_match {

		base::list < int32_t > mapped;
		int32_t end_block = -1;
		int32_t end_step = -1;
		bool failed = false;

	};

	void protected_set ( const method_state& state, int32_t handler, base::list < uint8_t >& out );

	void group_regions ( method_state& state );

	bool rethrow_of ( const method_state& state, const block& item, int32_t variable );

	bool match_copy ( method_state& state, int32_t f, int32_t fi, int32_t x, int32_t xi, int32_t variable, copy_match& match );

	bool strip_finally ( method_state& state, int32_t region );

	void process_finally ( method_state& state );

	void dominated_set ( const method_state& state, int32_t head, base::list < uint8_t >& out );

	void build_scopes ( method_state& state );

}
