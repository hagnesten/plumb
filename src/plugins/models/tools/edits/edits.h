#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr int32_t history_limit = 200;

	bool parse_edit_value ( const wchar_t* text, assets::kv3_kind kind, double& number, bool& flag );

}