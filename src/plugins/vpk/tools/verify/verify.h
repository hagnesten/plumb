#pragma once

#include "plugins/vpk/core/core.h"

namespace vpk {

	constexpr uint64_t assets_verify_budget = 96ull << 20;

	constexpr uint8_t asset_status_unknown = 0;

	constexpr uint8_t asset_status_good = 1;

	constexpr uint8_t asset_status_bad = 2;

	constexpr uint8_t asset_status_missing = 3;

	constexpr int32_t verify_files_good = 0;

	constexpr int32_t verify_files_bad = 1;

	constexpr int32_t verify_files_missing = 2;

	constexpr int32_t verify_chunks_good = 3;

	constexpr int32_t verify_chunks_bad = 4;

	constexpr int32_t verify_chunks_missing = 5;

}