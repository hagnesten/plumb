#pragma once

#include "analysis/database/database.h"
#include "analysis/signatures/signatures.h"
#include "gauge/pointers/pointers.h"

namespace gauge {

	constexpr int32_t anchor_bytes_max = 40;

	constexpr int32_t anchor_slot_max = 10;

	constexpr int32_t anchor_per_path = 3;

	constexpr int32_t anchor_window = 10;

	enum class slot_kind : int32_t {

		RIP,
		DISPLACEMENT,

	};

	enum class anchor_state : int32_t {

		SAME,
		MOVED,
		AMBIGUOUS,
		BROKEN,

	};

	struct anchor_slot {

		slot_kind type = slot_kind::RIP;
		int32_t at = 0;
		int32_t size = 4;
		int32_t end = 0;
		int64_t value = 0;
		int32_t role = -1;

	};

	struct anchor {

		uint8_t bytes [ anchor_bytes_max ] = { };
		uint8_t fixed [ anchor_bytes_max ] = { };
		int32_t length = 0;
		int32_t slot_count = 0;
		anchor_slot slots [ anchor_slot_max ];

	};

	struct anchor_set {

		int32_t count = 0;
		anchor items [ anchor_per_path ];

	};

	struct anchor_result {

		anchor_state state = anchor_state::BROKEN;
		int32_t resolved = 0;
		int32_t tried = 0;
		uint64_t offset = 0;
		int32_t offsets [ pointer_depth_max ] = { };
		base::text why;

	};

	bool decode_at ( const loader::binary& file, uint64_t address, x86::instruction& out );

	void anchor_pattern ( const anchor& item, analysis::pattern& out );

	bool anchor_at ( const loader::binary& file, uint64_t site, uint64_t target, const pointer_path& path, anchor& out );

	bool build_anchors ( const analysis::database& db, const loader::binary& file, const pointer_path& path, anchor_set& out );

	bool read_slot ( const loader::binary& file, uint64_t hit, const anchor_slot& slot, int64_t& value );

	void resolve_anchors ( const loader::binary& file, const anchor_set& set, const pointer_path& path, anchor_result& out );

	void describe_result ( const pointer_path& before, const anchor_result& result, base::writer& out );

	void format_anchors ( const anchor_set& set, base::writer& out );

	bool parse_anchors ( const wchar_t* text, anchor_set& out );

}