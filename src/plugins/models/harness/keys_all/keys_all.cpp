#ifdef PLUMB_HARNESS

#include "plugins/models/harness/keys_all/keys_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/keys/keys.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::anim_keys_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--anim-keys-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t clips = 0;
	int32_t keyed = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t frames_checked = 0;
	int64_t rotations_checked = 0;
	int64_t translations_checked = 0;
	float worst = 0.0f;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"keys", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	auto quaternion_gap = [ ] ( const float* a, const float* b ) {

		return 1.0f - math::abs ( a [ 0 ] * b [ 0 ] + a [ 1 ] * b [ 1 ] + a [ 2 ] * b [ 2 ] + a [ 3 ] * b [ 3 ] );

	};

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmclip_c" ) )
			continue;

		clips++;

		base::list < uint8_t > bytes;
		assets::nm_clip clip;
		assets::editable_doc doc;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), clip ) || clip.parts.empty ( ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		const assets::nm_clip_data& base_part = clip.parts [ 0 ];
		int32_t animated [ 2 ] = { -1, -1 };
		int32_t still = -1;

		for ( int32_t t = 0; t < base_part.tracks.count ( ); t++ ) {

			if ( !base_part.tracks [ static_cast < size_t > ( t ) ].rotation_static ) {

				if ( animated [ 0 ] < 0 )
					animated [ 0 ] = t;
				else if ( animated [ 1 ] < 0 )
					animated [ 1 ] = t;

			} else if ( still < 0 )
				still = t;

		}

		if ( animated [ 0 ] < 0 && base_part.tracks.count ( ) > 1 ) {

			animated [ 0 ] = 0;
			still = still == 0 ? 1 : still;

		}

		if ( animated [ 0 ] < 0 || base_part.frames < 2 )
			continue;

		keyed++;

		base::list < assets::key_track > keys;
		const float first [ 3 ] = { 20.0f, 0.0f, 0.0f };
		const float last [ 3 ] = { 0.0f, 0.0f, -30.0f };
		const float middle [ 3 ] = { 0.0f, 15.0f, 5.0f };
		const float still_turn [ 3 ] = { 10.0f, 0.0f, 0.0f };
		float rotation [ 4 ];

		const float first_shift [ 3 ] = { 1.0f, 0.0f, -0.5f };
		const float last_shift [ 3 ] = { 0.0f, 2.0f, 0.25f };
		const float still_shift [ 3 ] = { 0.0f, 0.0f, 1.5f };

		assets::euler_to_quaternion ( first, rotation );
		assets::set_key ( keys, animated [ 0 ], 0, rotation, first_shift );
		assets::euler_to_quaternion ( last, rotation );
		assets::set_key ( keys, animated [ 0 ], base_part.frames - 1, rotation, last_shift );

		if ( animated [ 1 ] >= 0 ) {

			assets::euler_to_quaternion ( middle, rotation );
			assets::set_key ( keys, animated [ 1 ], base_part.frames / 2, rotation );

		}

		if ( still >= 0 ) {

			const float still_end [ 3 ] = { -15.0f, 30.0f, 0.0f };
			const float still_end_shift [ 3 ] = { 0.5f, -1.0f, 0.0f };

			assets::euler_to_quaternion ( still_turn, rotation );
			assets::set_key ( keys, still, 0, rotation, still_shift );
			assets::euler_to_quaternion ( still_end, rotation );
			assets::set_key ( keys, still, base_part.frames - 1, rotation, still_end_shift );

		}

		assets::nm_clip_data baked;
		const wchar_t* failure = nullptr;

		if ( !assets::bake_keys ( base_part, keys, baked ) )
			failure = L"the keys could not be baked";

		base::list < assets::nm_transform > before;
		base::list < assets::nm_transform > after;

		for ( int32_t f = 0; !failure && f < base_part.frames; f++ ) {

			if ( !assets::sample_nm_part ( base_part, f, before ) || !assets::sample_nm_part ( baked, f, after ) || before.count ( ) != after.count ( ) ) {

				failure = L"a baked frame does not decode";

				break;

			}

			frames_checked++;

			for ( int32_t t = 0; t < before.count ( ) && !failure; t++ ) {

				float expected [ 4 ];

				for ( int32_t k = 0; k < 4; k++ )
					expected [ k ] = before [ static_cast < size_t > ( t ) ].rotation [ k ];

				for ( const assets::key_track& item : keys )
					if ( item.track == t ) {

						float turn [ 4 ];

						assets::key_rotation ( item, f, turn );
						assets::quaternion_multiply ( expected, turn, expected );

					}

				float gap = quaternion_gap ( expected, after [ static_cast < size_t > ( t ) ].rotation );

				worst = base::max ( worst, gap );
				rotations_checked++;

				if ( gap > 2e-4f )
					failure = L"a baked rotation is not the clip times the key";

				float shift [ 3 ] = { };

				for ( const assets::key_track& item : keys )
					if ( item.track == t )
						assets::key_translation ( item, f, shift );

				for ( int32_t k = 0; k < 3 && !failure; k++ ) {

					float expected_shift = before [ static_cast < size_t > ( t ) ].translation [ k ] + shift [ k ];
					float tolerance = 0.002f + ( math::abs ( baked.tracks [ static_cast < size_t > ( t ) ].length [ k ] ) + math::abs ( base_part.tracks [ static_cast < size_t > ( t ) ].length [ k ] ) ) / 32767.0f;

					translations_checked++;

					if ( math::abs ( after [ static_cast < size_t > ( t ) ].translation [ k ] - expected_shift ) > tolerance )
						failure = L"a baked translation is not the clip plus the key";

				}

			}

		}

		if ( !failure ) {

			int32_t block = assets::editable_doc_block ( doc, "DATA" );
			base::list < uint8_t > saved;
			assets::nm_clip reloaded;

			if ( block < 0 )
				failure = L"the clip has no DATA block";
			else {

				assets::store_nm_part ( doc.blocks [ static_cast < size_t > ( block ) ].tree, baked );
				doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

				if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_nm_clip ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || reloaded.parts.empty ( ) )
					failure = L"the keyed clip does not reload";

			}

			for ( int32_t f = 0; !failure && f < baked.frames; f++ ) {

				if ( !assets::sample_nm_part ( baked, f, before ) || !assets::sample_nm_part ( reloaded.parts [ 0 ], f, after ) ) {

					failure = L"a reloaded frame does not decode";

					break;

				}

				for ( int32_t t = 0; t < before.count ( ) && t < after.count ( ) && !failure; t++ ) {

					if ( quaternion_gap ( before [ static_cast < size_t > ( t ) ].rotation, after [ static_cast < size_t > ( t ) ].rotation ) > 1e-6f )
						failure = L"the reloaded clip differs from the baked one";

					for ( int32_t k = 0; k < 3 && !failure; k++ )
						if ( math::abs ( before [ static_cast < size_t > ( t ) ].translation [ k ] - after [ static_cast < size_t > ( t ) ].translation [ k ] ) > 1e-4f * base::max ( 1.0f, math::abs ( before [ static_cast < size_t > ( t ) ].translation [ k ] ) ) )
							failure = L"a reloaded translation differs from the baked one";

				}

			}

		}

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"clips " ).number ( clips ).add ( L" keyed (two bones over three keys, one still bone over two; clips without motion get keys on still bones) " ).number ( keyed ).add ( L" every frame equal to the clip times the slerped rotation key plus the lerped translation key, saved and reloaded identically " ).number ( passed ).add ( L" frames " ).number ( frames_checked ).add ( L" rotations " ).number ( rotations_checked ).add ( L" translation values " ).number ( translations_checked ).add ( L" worst gap (1 - |dot|) " ).fixed ( worst * 1000000.0f, 2 ).add ( L" millionths" ) );
	write_text ( out_path, report );

	return true;

}

#endif