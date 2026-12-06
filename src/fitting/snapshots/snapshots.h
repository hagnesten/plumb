#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "fitting/model/model.h"
#include "gauge/source/source.h"

namespace fitting {

	constexpr int32_t snapshot_limit = 64;

	constexpr int32_t snapshot_bytes_limit = 4096;

	struct snapshot_item {

		base::text label;
		uint64_t address = 0;
		int32_t class_index = -1;
		base::list < uint8_t > bytes;
		double time = 0.0;

	};

	struct snapshot_timeline {

		base::list < snapshot_item > items;

	};

	struct field_change {

		int32_t offset = 0;
		int32_t size = 4;
		kind type = kind::HEX32;
		uint64_t before = 0;
		uint64_t after = 0;
		int32_t steps = 0;
		int32_t ups = 0;
		int32_t downs = 0;
		base::text name;
		base::text hint;

	};

	bool take_snapshot ( snapshot_timeline& line, const gauge::source& from, uint64_t address, int32_t length, int32_t class_index, const wchar_t* label, double time );

	uint32_t read_word ( const base::list < uint8_t >& bytes, int32_t offset );

	uint64_t read_quad ( const base::list < uint8_t >& bytes, int32_t offset );

	float float_from_bits ( uint32_t bits );

	bool float_pair ( uint32_t a, uint32_t b );

	bool plausible_pointer ( uint64_t value );

	int32_t bit_count ( uint32_t value );

	void name_change ( field_change& item );

	void diff_timeline ( const snapshot_timeline& line, int32_t first, int32_t last, base::list < field_change >& out );

	void describe_change ( const field_change& item, base::writer& before, base::writer& after, base::writer& delta );

	bool apply_changes ( model& m, int32_t class_index, const base::list < field_change >& changes, int32_t pointer_size );

}