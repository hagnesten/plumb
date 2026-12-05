#pragma once

#include "decompiler/builder/builder.h"
#include "loader/wasm/wasm.h"

namespace decompiler {

	struct wasm_frame {

		builder* b = nullptr;
		uint64_t pointer = 0;
		base::list < uint8_t > framed;
		base::list < int64_t > offsets;
		base::list < int32_t > done;
		base::list < uint8_t > bare;
		int32_t limit = 0;
		int64_t lowest = 0;

		bool offset_of ( int32_t e, int64_t& out ) const;

		int32_t slot ( int64_t offset, uint8_t size, uint8_t bits );

		int32_t rewrite ( int32_t e );

		bool settle ( );

		bool apply ( );

		void merge_overlaps ( );

	};

	int32_t wasm_stack_global ( const loader::wasm_image& image );

	void wasm_collect_reads ( const builder& b, int32_t e, uint64_t* use, const uint64_t* def );

	void wasm_drop_zeroes ( builder& b, int32_t first, int32_t count );

	void wasm_count_uses ( const builder& b, int32_t e, base::list < int32_t >& reads, base::list < uint8_t >& addressed );

	void wasm_fold_homes ( builder& b );

	bool wasm_shadow_frame ( builder& b, const loader::wasm_image& image );

}