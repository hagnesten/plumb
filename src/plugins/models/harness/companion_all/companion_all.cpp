#ifdef PLUMB_HARNESS

#include "plugins/models/harness/companion_all/companion_all.h"
#include "plugins/models/tools/companions/companions.h"
#include "plugins/shared/harness/harness.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_companion_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-companion-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	assets::model_mesh arms;
	base::text problem;
	int32_t gloves = 0;
	int32_t gloves_ok = 0;
	int32_t weapons = 0;
	int32_t weapons_ok = 0;
	int32_t variants = 0;
	int32_t variants_ok = 0;
	int32_t listed = 0;
	double weight_total = 0.0;
	double weight_matched = 0.0;
	float worst_bind = 0.0f;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"companions", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	auto load = [ & ] ( const wchar_t* path, assets::model_mesh& out ) {

		for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

			if ( !base::same_text ( archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), path ) )
				continue;

			base::list < uint8_t > bytes;

			return assets::extract_asset ( archive, i, bytes ) && assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), out, problem );

		}

		return false;

	};

	if ( !load ( base::writer ( ).add ( models::companion_arms_path ).add ( L"_c" ).text ( ), arms ) ) {

		append ( report, base::writer ( ).add ( L"FAIL the first-person arms do not load" ) );
		write_text ( out_path, report );

		return true;

	}

	int32_t wpn = -1;

	for ( int32_t b = 0; b < arms.bones.count ( ); b++ )
		if ( base::same_text ( arms.bones [ static_cast < size_t > ( b ) ].name.get ( ), L"wpn" ) )
			wpn = b;

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const wchar_t* path = archive.entries [ static_cast < size_t > ( i ) ].path.get ( );
		bool glove = base::find_folded ( path, L"agents/models/shared/arms/glove_" ) == 0 && assets::ends_with_folded ( path, L".vmdl_c" ) && !base::contains_folded ( path, L"collision" );
		bool weapon = base::find_folded ( path, L"weapons/models/" ) == 0 && base::contains_folded ( path, L"/weapon_" ) && assets::ends_with_folded ( path, L".vmdl_c" ) && !base::contains_folded ( path, L"_mag" ) && !base::contains_folded ( path, L"/shared/" );
		bool variant = base::find_folded ( path, L"agents/models/" ) == 0 && base::contains_folded ( path, L"_variant" ) && assets::ends_with_folded ( path, L".vmdl_c" );

		if ( !glove && !weapon && !variant )
			continue;

		assets::model_mesh piece;

		if ( !load ( path, piece ) )
			continue;

		const wchar_t* failure = nullptr;

		if ( variant ) {

			wchar_t base_path [ 400 ] = { };
			int32_t cut = base::find_folded ( path, L"_variant" );

			for ( int32_t k = 0; k < cut && k < 390; k++ )
				base_path [ k ] = path [ k ];

			base::copy_text ( L".vmdl_c", base_path + base::min ( cut, 390 ), 9 );

			assets::model_mesh base_model;

			if ( !load ( base_path, base_model ) )
				continue;

			variants++;

			models::model_companion made;
			int32_t matched = models::companion_bone_map ( base_model, piece, L"", made.bones );

			if ( matched * 10 < piece.bones.count ( ) * 9 )
				failure = L"an agent variant shares fewer than nine in ten bones with its base agent";
			else
				variants_ok++;

		} else if ( glove ) {

			gloves++;

			models::model_companion made;

			made.mesh = piece;
			made.matched = models::companion_bone_map ( arms, piece, L"", made.bones );

			double total = 0.0;
			double matched_weight = 0.0;

			for ( const assets::model_vertex& vertex : piece.vertices ) {

				for ( int32_t k = 0; k < 4; k++ ) {

					if ( vertex.weights [ k ] <= 0.0f || vertex.bones [ k ] >= piece.bones.count ( ) )
						continue;

					const wchar_t* name = piece.bones [ vertex.bones [ k ] ].name.get ( );
					bool found = false;

					for ( const assets::model_bone& bone : arms.bones )
						found = found || base::same_text ( bone.name.get ( ), name );

					total += vertex.weights [ k ];
					matched_weight += found ? vertex.weights [ k ] : 0.0;

				}

			}

			weight_total += total;
			weight_matched += matched_weight;

			float worst = 0.0f;

			for ( int32_t c = 0; c < piece.bones.count ( ); c++ ) {

				int32_t target = made.bones [ static_cast < size_t > ( c ) ];

				if ( target < 0 || !base::same_text ( arms.bones [ static_cast < size_t > ( target ) ].name.get ( ), piece.bones [ static_cast < size_t > ( c ) ].name.get ( ) ) )
					continue;

				for ( int32_t k = 12; k < 15; k++ )
					worst = base::max ( worst, math::abs ( arms.bones [ static_cast < size_t > ( target ) ].world [ k ] - piece.bones [ static_cast < size_t > ( c ) ].world [ k ] ) );

			}

			worst_bind = base::max ( worst_bind, worst );

			assets::model_mesh display;
			base::list < models::model_companion > list;

			list.push ( made );
			models::build_display_mesh ( arms, list, display );

			if ( display.vertices.count ( ) != arms.vertices.count ( ) + piece.vertices.count ( ) || display.indices.count ( ) != arms.indices.count ( ) + piece.indices.count ( ) )
				failure = L"the combined mesh lost vertices or indices";
			else if ( total <= 0.0 || matched_weight < total * 0.999 )
				failure = L"some of the glove's skin weight is on bones the arms do not have";
			else if ( worst > 0.05f )
				failure = L"the glove's bind pose differs from the arms' on a shared bone";
			else
				gloves_ok++;

			if ( listed++ < 20 )
				append ( report, base::writer ( ).add ( path ).add ( L": " ).number ( made.matched ).add ( L" of " ).number ( piece.bones.count ( ) ).add ( L" bones on the arms, weight on them " ).fixed ( total > 0.0 ? matched_weight / total * 100.0 : 0.0, 2 ).add ( L"%, worst bind gap " ).fixed ( worst, 4 ) );

		} else {

			weapons++;

			models::model_companion made;

			made.mesh = piece;
			made.attach = base::text ( L"wpn" );
			made.matched = models::companion_bone_map ( arms, piece, L"wpn", made.bones );

			assets::model_mesh display;
			base::list < models::model_companion > list;

			list.push ( made );
			models::build_display_mesh ( arms, list, display );

			float gap = 1e30f;

			for ( int32_t v = arms.vertices.count ( ); v < display.vertices.count ( ); v++ ) {

				const float* p = display.vertices [ static_cast < size_t > ( v ) ].position;
				float d = 0.0f;

				for ( int32_t k = 0; k < 3; k++ )
					d += ( p [ k ] - arms.bones [ static_cast < size_t > ( wpn ) ].world [ 12 + k ] ) * ( p [ k ] - arms.bones [ static_cast < size_t > ( wpn ) ].world [ 12 + k ] );

				gap = base::min ( gap, math::sqrt ( d ) );

			}

			bool all_on_wpn = true;

			for ( int32_t v = arms.vertices.count ( ); v < display.vertices.count ( ); v++ )
				for ( int32_t k = 0; k < 4; k++ )
					if ( display.vertices [ static_cast < size_t > ( v ) ].weights [ k ] > 0.0f && display.vertices [ static_cast < size_t > ( v ) ].bones [ k ] != wpn )
						all_on_wpn = false;

			if ( wpn < 0 )
				failure = L"the arms have no wpn bone";
			else if ( display.vertices.count ( ) != arms.vertices.count ( ) + piece.vertices.count ( ) )
				failure = L"the combined mesh lost vertices";
			else if ( !all_on_wpn )
				failure = L"a weapon vertex is not on the wpn bone";
			else if ( gap > 40.0f )
				failure = L"the weapon does not sit at the wpn bone";
			else
				weapons_ok++;

		}

		if ( failure && listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( path ) );

	}

	append ( report, base::writer ( ).add ( L"gloves merged onto the first-person arms by bone name " ).number ( gloves_ok ).add ( L" of " ).number ( gloves ).add ( L" (weight on shared bones " ).fixed ( weight_total > 0.0 ? weight_matched / weight_total * 100.0 : 0.0, 3 ).add ( L"%, worst bind gap " ).fixed ( worst_bind, 4 ).add ( L" units); weapons on the wpn bone " ).number ( weapons_ok ).add ( L" of " ).number ( weapons ).add ( L"; agent variants sharing their base agent's skeleton " ).number ( variants_ok ).add ( L" of " ).number ( variants ) );
	write_text ( out_path, report );

	return true;

}

#endif