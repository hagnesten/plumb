#pragma once

#include "analysis/classes/reader/reader.h"

namespace analysis {

	struct vtable_store {

		uint64_t vtable = 0;
		uint64_t site = 0;
		int32_t function = -1;
		int32_t offset = 0;

	};

	struct vtable_shape {

		uint64_t vtable = 0;
		int32_t methods = 0;
		int32_t first = 0;
		int32_t offset = 0;

	};

	bool vtable_store_at ( const database& db, uint64_t source, uint64_t target, int32_t& offset );

	int32_t shared_slots ( const uint64_t* base, int32_t base_count, const uint64_t* derived, int32_t derived_count );

	bool base_of ( const uint64_t* base, int32_t base_count, const uint64_t* derived, int32_t derived_count );

	void find_constructor_classes ( database& db, const class_reader& reader );

}
