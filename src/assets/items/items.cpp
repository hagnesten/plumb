#include "assets/items/items.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const uint32_t assets::rarity_colors [ 8 ] = { 0x6A6A6A, 0xB0C3D9, 0x5E98D9, 0x4B69FF, 0x8847FF, 0xD32CE6, 0xEB4B4B, 0xE4AE39 };

const wchar_t* const assets::paint_style_names [ 10 ] = { L"Unknown", L"Solid", L"Hydrographic", L"Spray", L"Anodized", L"Anodized multicolor", L"Anodized airbrushed", L"Custom", L"Patina", L"Gunsmith" };

bool assets::load_catalog ( const uint8_t* items, uint64_t items_size, const uint8_t* english, uint64_t english_size, item_catalog& out ) {

	out = item_catalog ( );

	kv_tree game;
	kv_tree language;

	if ( !parse_keyvalues ( items, items_size, game ) )
		return false;

	if ( english && english_size && parse_keyvalues ( english, english_size, language ) ) {

		const wchar_t* path [ 2 ] = { L"lang", L"Tokens" };
		int32_t tokens = kv_path ( language, 0, path, 2 );

		for ( int32_t child = tokens >= 0 ? language.nodes [ static_cast < size_t > ( tokens ) ].first : -1; child >= 0; child = language.nodes [ static_cast < size_t > ( child ) ].next ) {

			out.token_keys.push ( language.nodes [ static_cast < size_t > ( child ) ].key );
			out.token_values.push ( language.nodes [ static_cast < size_t > ( child ) ].value );

		}

		int32_t count = out.token_keys.count ( );
		base::list < int32_t > scratch;

		for ( int32_t i = 0; i < count; i++ ) {

			out.token_order.push ( i );
			scratch.push ( i );

		}

		for ( int32_t width = 1; width < count; width *= 2 ) {

			for ( int32_t left = 0; left < count; left += 2 * width ) {

				int32_t middle = base::min ( left + width, count );
				int32_t right = base::min ( left + 2 * width, count );
				int32_t a = left;
				int32_t b = middle;
				int32_t at = left;

				while ( a < middle && b < right ) {

					bool take_left = base::compare_folded ( out.token_keys [ static_cast < size_t > ( out.token_order [ static_cast < size_t > ( a ) ] ) ].get ( ), out.token_keys [ static_cast < size_t > ( out.token_order [ static_cast < size_t > ( b ) ] ) ].get ( ) ) <= 0;

					scratch [ static_cast < size_t > ( at++ ) ] = take_left ? out.token_order [ static_cast < size_t > ( a++ ) ] : out.token_order [ static_cast < size_t > ( b++ ) ];

				}

				while ( a < middle )
					scratch [ static_cast < size_t > ( at++ ) ] = out.token_order [ static_cast < size_t > ( a++ ) ];

				while ( b < right )
					scratch [ static_cast < size_t > ( at++ ) ] = out.token_order [ static_cast < size_t > ( b++ ) ];

			}

			for ( int32_t i = 0; i < count; i++ )
				out.token_order [ static_cast < size_t > ( i ) ] = scratch [ static_cast < size_t > ( i ) ];

		}

	}

	int32_t root = kv_find ( game, 0, L"items_game" );
	base::list < int32_t > kit_children;
	base::list < base::text > rarity_names;
	base::list < base::text > rarity_values;

	for ( int32_t section = root >= 0 ? game.nodes [ static_cast < size_t > ( root ) ].first : -1; section >= 0; section = game.nodes [ static_cast < size_t > ( section ) ].next ) {

		const wchar_t* name = game.nodes [ static_cast < size_t > ( section ) ].key.get ( );
		bool kit_section = !base::compare_folded ( name, L"paint_kits" );
		bool rarity_section = !base::compare_folded ( name, L"paint_kits_rarity" );

		for ( int32_t child = kit_section || rarity_section ? game.nodes [ static_cast < size_t > ( section ) ].first : -1; child >= 0; child = game.nodes [ static_cast < size_t > ( child ) ].next ) {

			if ( kit_section )
				kit_children.push ( child );
			else {

				rarity_names.push ( game.nodes [ static_cast < size_t > ( child ) ].key );
				rarity_values.push ( game.nodes [ static_cast < size_t > ( child ) ].value );

			}

		}

	}

	for ( int32_t child : kit_children ) {

		paint_kit& kit = out.kits.emplace ( );
		int64_t number = 0;
		double low = 0.0;
		double high = 1.0;
		const wchar_t* tag = kv_value ( game, child, L"description_tag" );

		base::parse_integer ( game.nodes [ static_cast < size_t > ( child ) ].key.get ( ), number );
		kit.index = static_cast < int32_t > ( number );
		kit.name.set ( kv_value ( game, child, L"name" ) );
		number = 0;
		base::parse_integer ( kv_value ( game, child, L"style" ), number );
		kit.style = static_cast < int32_t > ( number );

		if ( base::parse_real ( kv_value ( game, child, L"wear_remap_min" ), low ) )
			kit.wear_min = static_cast < float > ( low );

		if ( base::parse_real ( kv_value ( game, child, L"wear_remap_max" ), high ) )
			kit.wear_max = static_cast < float > ( high );

		const wchar_t* shown = catalog_token ( out, tag [ 0 ] == L'#' ? tag + 1 : tag );

		kit.display.set ( shown && shown [ 0 ] ? shown : kit.name.get ( ) );

		for ( int32_t r = 0; r < rarity_names.count ( ); r++ ) {

			if ( !base::compare_folded ( rarity_names [ static_cast < size_t > ( r ) ].get ( ), kit.name.get ( ) ) ) {

				kit.rarity = rarity_values [ static_cast < size_t > ( r ) ];

				break;

			}

		}

	}

	for ( int32_t i = 1; i < game.nodes.count ( ); i++ ) {

		const kv_node& node = game.nodes [ static_cast < size_t > ( i ) ];
		const wchar_t* key = node.key.get ( );

		if ( key [ 0 ] == L'[' ) {

			int32_t close = base::find_folded ( key, L"]" );

			if ( close <= 1 || !base::starts_with ( key + close + 1, 7, L"weapon_" ) )
				continue;

			base::writer kit_name;

			for ( int32_t k = 1; k < close; k++ )
				kit_name.add ( key [ k ] );

			int32_t kit = catalog_kit ( out, kit_name.text ( ) );

			if ( kit < 0 )
				continue;

			out.pair_kits.push ( kit );
			out.pair_weapons.push ( base::text ( key + close + 1 ) );

		} else if ( !base::compare_folded ( key, L"model_player" ) && node.parent > 0 ) {

			const kv_node& owner = game.nodes [ static_cast < size_t > ( node.parent ) ];
			const wchar_t* named = kv_value ( game, node.parent, L"name" );
			base::writer weapon;

			if ( named [ 0 ] )
				weapon.add ( named );
			else {

				const wchar_t* prefab = owner.key.get ( );
				int32_t cut = base::find_folded ( prefab, L"_prefab" );

				for ( int32_t k = 0; prefab [ k ] && ( cut < 0 || k < cut ); k++ )
					weapon.add ( prefab [ k ] );

			}

			out.model_paths.push ( node.value );
			out.model_classes.push ( base::text ( weapon.text ( ) ) );

		}

	}

	out.ready = !out.kits.empty ( );

	return out.ready;

}

const wchar_t* assets::catalog_token ( const item_catalog& catalog, const wchar_t* token ) {

	int32_t low = 0;
	int32_t high = catalog.token_order.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		int32_t index = catalog.token_order [ static_cast < size_t > ( middle ) ];
		int32_t order = base::compare_folded ( catalog.token_keys [ static_cast < size_t > ( index ) ].get ( ), token );

		if ( !order )
			return catalog.token_values [ static_cast < size_t > ( index ) ].get ( );

		if ( order < 0 )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

int32_t assets::catalog_kit ( const item_catalog& catalog, const wchar_t* name ) {

	for ( int32_t i = 0; i < catalog.kits.count ( ); i++ ) {

		if ( !base::compare_folded ( catalog.kits [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return i;

	}

	return -1;

}

const wchar_t* assets::catalog_weapon_for_model ( const item_catalog& catalog, const wchar_t* model ) {

	for ( int32_t i = 0; i < catalog.model_paths.count ( ); i++ ) {

		const wchar_t* path = catalog.model_paths [ static_cast < size_t > ( i ) ].get ( );
		int32_t length = base::text_length ( path );
		bool same = true;

		for ( int32_t k = 0; k < length && same; k++ )
			same = base::fold_case ( path [ k ] ) == base::fold_case ( model [ k ] );

		if ( same && ( !model [ length ] || model [ length ] == L'_' ) && base::starts_with ( catalog.model_classes [ static_cast < size_t > ( i ) ].get ( ), 7, L"weapon_" ) )
			return catalog.model_classes [ static_cast < size_t > ( i ) ].get ( );

	}

	return nullptr;

}

void assets::catalog_kits_for_weapon ( const item_catalog& catalog, const wchar_t* weapon, base::list < int32_t >& out ) {

	out.clear ( );

	for ( int32_t p = 0; p < catalog.pair_kits.count ( ); p++ ) {

		if ( base::compare_folded ( catalog.pair_weapons [ static_cast < size_t > ( p ) ].get ( ), weapon ) )
			continue;

		int32_t kit = catalog.pair_kits [ static_cast < size_t > ( p ) ];
		bool seen = false;

		for ( int32_t existing : out )
			seen = seen || existing == kit;

		if ( !seen )
			out.push ( kit );

	}

}

int32_t assets::rarity_rank ( const wchar_t* rarity ) {

	const wchar_t* order [ 8 ] = { L"default", L"common", L"uncommon", L"rare", L"mythical", L"legendary", L"ancient", L"immortal" };

	for ( int32_t i = 0; i < 8; i++ ) {

		if ( !base::compare_folded ( rarity, order [ i ] ) )
			return i;

	}

	return 0;

}