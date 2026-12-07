#pragma once

#include "assets/keyvalues/keyvalues.h"

namespace assets {

	struct paint_kit {

		int32_t index = 0;
		base::text name;
		base::text display;
		base::text rarity;
		int32_t style = 0;
		float wear_min = 0.0f;
		float wear_max = 1.0f;

	};

	struct item_catalog {

		base::list < paint_kit > kits;
		base::list < base::text > pair_weapons;
		base::list < int32_t > pair_kits;
		base::list < base::text > model_paths;
		base::list < base::text > model_classes;
		base::list < base::text > token_keys;
		base::list < base::text > token_values;
		base::list < int32_t > token_order;
		bool ready = false;

	};

	extern const wchar_t* const paint_style_names [ 10 ];

	extern const uint32_t rarity_colors [ 8 ];

	bool load_catalog ( const uint8_t* items, uint64_t items_size, const uint8_t* english, uint64_t english_size, item_catalog& out );

	const wchar_t* catalog_token ( const item_catalog& catalog, const wchar_t* token );

	int32_t catalog_kit ( const item_catalog& catalog, const wchar_t* name );

	const wchar_t* catalog_weapon_for_model ( const item_catalog& catalog, const wchar_t* model );

	void catalog_kits_for_weapon ( const item_catalog& catalog, const wchar_t* weapon, base::list < int32_t >& out );

	int32_t rarity_rank ( const wchar_t* rarity );

}