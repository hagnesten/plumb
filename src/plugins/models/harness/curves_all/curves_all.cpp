#ifdef PLUMB_HARNESS

#include "plugins/models/harness/curves_all/curves_all.h"
#include "plugins/models/tools/curves/curves.h"
#include "plugins/shared/harness/harness.h"
#include "assets/keys/keys.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "assets/model/model.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::anim_curves_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--anim-curves-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t clips = 0;
	int32_t tested = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	double worst = 0.0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"curves", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmclip_c" ) )
			continue;

		clips++;

		base::list < uint8_t > bytes;
		assets::nm_clip clip;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), clip ) || clip.parts.empty ( ) || clip.parts [ 0 ].frames < 3 || clip.parts [ 0 ].tracks.empty ( ) )
			continue;

		const assets::nm_clip_data& part = clip.parts [ 0 ];
		int32_t track = part.tracks.count ( ) / 2;
		int32_t frame = part.frames / 2;
		base::list < float > values;
		const wchar_t* failure = nullptr;

		tested++;

		if ( !models::curve_values ( part, track, values ) || values.count ( ) != part.frames * 3 ) {

			failure = L"the curves could not be read";

		} else {

			float wanted [ 3 ] = { values [ static_cast < size_t > ( frame * 3 ) ] + 20.0f, values [ static_cast < size_t > ( frame * 3 + 1 ) ], values [ static_cast < size_t > ( frame * 3 + 2 ) ] };
			float key_degrees [ 3 ] = { };
			float key [ 4 ] = { };
			base::list < assets::key_track > keys;
			assets::nm_clip_data baked;
			base::list < assets::nm_transform > pose;
			float wanted_q [ 4 ] = { };

			if ( !models::curve_key_for ( part, track, frame, wanted, key_degrees ) )
				failure = L"no key could be made";
			else {

				assets::euler_to_quaternion ( key_degrees, key );
				assets::set_key ( keys, track, frame, key, nullptr );

				if ( !assets::bake_keys ( part, keys, baked ) || !assets::sample_nm_part ( baked, frame, pose ) || track >= pose.count ( ) )
					failure = L"the keyed curve could not be baked";
				else {

					assets::euler_to_quaternion ( wanted, wanted_q );

					const float* got = pose [ static_cast < size_t > ( track ) ].rotation;
					float dot = math::abs ( got [ 0 ] * wanted_q [ 0 ] + got [ 1 ] * wanted_q [ 1 ] + got [ 2 ] * wanted_q [ 2 ] + got [ 3 ] * wanted_q [ 3 ] );

					worst = base::max ( worst, static_cast < double > ( 1.0f - dot ) );

					if ( dot < 1.0f - 2e-4f )
						failure = L"the baked curve does not reach the dragged value";

				}

			}

		}

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"clips " ).number ( clips ).add ( L" with three or more frames " ).number ( tested ).add ( L" with one channel of a middle bone's curve raised 20 degrees at the middle frame, keyed, baked and reaching that value " ).number ( passed ).add ( L" worst gap " ).fixed ( worst * 1e6, 2 ).add ( L" millionths" ) );
	write_text ( out_path, report );

	return true;

}

#endif