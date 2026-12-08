#ifdef PLUMB_HARNESS

#include "plugins/models/harness/retarget_all/retarget_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/retarget/retarget.h"
#include "assets/nm_layout/nm_layout.h"
#include "assets/keys/keys.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::anim_retarget_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--anim-retarget-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"retarget", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	base::list < assets::nm_skeleton > skeletons;
	base::list < base::text > skeleton_paths;
	base::list < int32_t > clip_entries;
	base::list < int32_t > clip_skeletons;

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmskel_c" ) )
			continue;

		base::list < uint8_t > bytes;
		assets::nm_skeleton skeleton;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_nm_skeleton ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), skeleton ) )
			continue;

		skeletons.push ( static_cast < assets::nm_skeleton&& > ( skeleton ) );

		base::writer path;
		const wchar_t* full = entry.path.get ( );
		int32_t length = base::text_length ( full );

		for ( int32_t k = 0; k + 2 < length; k++ ) {

			const wchar_t one [ 2 ] = { full [ k ], 0 };

			path.add ( one );

		}

		skeleton_paths.push ( base::text ( path.text ( ) ) );

	}

	auto skeleton_of = [ & ] ( const wchar_t* path ) {

		const wchar_t* clean = path;

		for ( const wchar_t* at = path; at && *at; at++ )
			if ( *at == L':' )
				clean = at + 1;

		while ( clean && *clean == L'"' )
			clean++;

		for ( int32_t s = 0; s < skeleton_paths.count ( ); s++ ) {

			const wchar_t* known = skeleton_paths [ static_cast < size_t > ( s ) ].get ( );

			if ( base::ends_with_folded ( clean, known ) || base::ends_with_folded ( known, clean ) )
				return s;

		}

		return -1;

	};

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmclip_c" ) )
			continue;

		base::list < uint8_t > bytes;
		assets::nm_clip clip;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), clip ) || clip.parts.empty ( ) )
			continue;

		clip_entries.push ( i );
		clip_skeletons.push ( skeleton_of ( clip.parts [ 0 ].skeleton.get ( ) ) );

	}

	int32_t clips = clip_entries.count ( );
	int32_t with_skeleton = 0;
	int32_t self_passed = 0;
	int32_t cross_runs = 0;
	int32_t cross_passed = 0;
	int32_t listed = 0;
	int64_t frames_checked = 0;
	float worst = 0.0f;
	int32_t new_clips = 0;
	int32_t new_passed = 0;
	base::list < bool > crossed;

	for ( int32_t s = 0; s < skeletons.count ( ); s++ )
		crossed.push ( false );

	auto gap = [ ] ( const float* a, const float* b ) {

		return 1.0f - math::abs ( a [ 0 ] * b [ 0 ] + a [ 1 ] * b [ 1 ] + a [ 2 ] * b [ 2 ] + a [ 3 ] * b [ 3 ] );

	};

	for ( int32_t c = 0; c < clips; c++ ) {

		int32_t skeleton = clip_skeletons [ static_cast < size_t > ( c ) ];

		if ( skeleton < 0 )
			continue;

		int32_t template_clip = -1;

		for ( int32_t o = 0; o < clips && template_clip < 0; o++ )
			if ( o != c && clip_skeletons [ static_cast < size_t > ( o ) ] == skeleton )
				template_clip = o;

		if ( template_clip < 0 )
			template_clip = c;

		base::list < uint8_t > source_bytes;
		base::list < uint8_t > template_bytes;
		assets::nm_clip source;
		assets::nm_clip target;
		assets::editable_doc template_doc;
		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( clip_entries [ static_cast < size_t > ( c ) ] ) ];

		if ( !assets::extract_asset ( archive, clip_entries [ static_cast < size_t > ( c ) ], source_bytes ) || !assets::load_nm_clip ( source_bytes.data ( ), static_cast < uint64_t > ( source_bytes.count ( ) ), source ) || !assets::extract_asset ( archive, clip_entries [ static_cast < size_t > ( template_clip ) ], template_bytes ) || !assets::load_nm_clip ( template_bytes.data ( ), static_cast < uint64_t > ( template_bytes.count ( ) ), target ) || !assets::load_editable_doc ( template_bytes.data ( ), static_cast < uint64_t > ( template_bytes.count ( ) ), template_doc ) )
			continue;

		const assets::nm_skeleton& bones = skeletons [ static_cast < size_t > ( skeleton ) ];

		if ( source.parts [ 0 ].tracks.count ( ) != bones.bones.count ( ) || target.parts [ 0 ].tracks.count ( ) != bones.bones.count ( ) )
			continue;

		with_skeleton++;

		assets::retarget_map self_map;
		assets::nm_clip_data baked;
		const wchar_t* failure = nullptr;

		assets::build_retarget_map ( bones, bones, self_map );

		if ( self_map.mapped != bones.bones.count ( ) || !assets::retarget_part ( source.parts [ 0 ], target.parts [ 0 ], bones, self_map, baked ) )
			failure = L"self retarget failed";

		base::list < assets::nm_transform > a;
		base::list < assets::nm_transform > b;

		for ( int32_t f = 0; !failure && f < source.parts [ 0 ].frames; f++ ) {

			if ( !assets::sample_nm_part ( source.parts [ 0 ], f, a ) || !assets::sample_nm_part ( baked, f, b ) || a.count ( ) != b.count ( ) ) {

				failure = L"a retargeted frame does not decode";

				break;

			}

			frames_checked++;

			for ( int32_t t = 0; t < a.count ( ) && !failure; t++ ) {

				float g = gap ( a [ static_cast < size_t > ( t ) ].rotation, b [ static_cast < size_t > ( t ) ].rotation );

				worst = base::max ( worst, g );

				if ( g > 2e-4f )
					failure = L"a self-retargeted rotation differs";

				for ( int32_t k = 0; k < 3 && !failure; k++ )
					if ( math::abs ( a [ static_cast < size_t > ( t ) ].translation [ k ] - b [ static_cast < size_t > ( t ) ].translation [ k ] ) > 0.002f + ( math::abs ( baked.tracks [ static_cast < size_t > ( t ) ].length [ k ] ) + math::abs ( source.parts [ 0 ].tracks [ static_cast < size_t > ( t ) ].length [ k ] ) ) / 32767.0f )
						failure = L"a self-retargeted translation differs";

			}

		}

		if ( !failure ) {

			int32_t block = assets::editable_doc_block ( template_doc, "DATA" );
			base::list < uint8_t > saved;
			assets::nm_clip reloaded;

			baked.node = target.parts [ 0 ].node;

			if ( block < 0 )
				failure = L"template has no DATA block";
			else {

				assets::store_nm_part ( template_doc.blocks [ static_cast < size_t > ( block ) ].tree, baked );
				template_doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

				if ( !assets::save_editable_doc ( template_doc, saved ) || !assets::load_nm_clip ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || reloaded.parts.empty ( ) || reloaded.parts [ 0 ].frames != baked.frames )
					failure = L"the retargeted clip does not reload with its frame count";

			}

			for ( int32_t f = 0; !failure && f < baked.frames; f++ ) {

				if ( !assets::sample_nm_part ( baked, f, a ) || !assets::sample_nm_part ( reloaded.parts [ 0 ], f, b ) ) {

					failure = L"a reloaded retargeted frame does not decode";

					break;

				}

				for ( int32_t t = 0; t < a.count ( ) && t < b.count ( ) && !failure; t++ )
					if ( gap ( a [ static_cast < size_t > ( t ) ].rotation, b [ static_cast < size_t > ( t ) ].rotation ) > 1e-6f )
						failure = L"the reloaded retargeted clip differs";

			}

		}

		if ( !failure )
			self_passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

		if ( failure || crossed [ static_cast < size_t > ( skeleton ) ] )
			continue;

		crossed [ static_cast < size_t > ( skeleton ) ] = true;

		base::list < assets::nm_transform > reference;

		if ( bones.reference.count ( ) == target.parts [ 0 ].tracks.count ( ) )
			reference = bones.reference;
		else
			assets::sample_nm_part ( target.parts [ 0 ], 0, reference );

		if ( reference.count ( ) == target.parts [ 0 ].tracks.count ( ) && !reference.empty ( ) ) {

			base::list < assets::nm_transform > rest;
			assets::nm_clip_data fresh = target.parts [ 0 ];
			const wchar_t* fresh_failure = nullptr;

			for ( int32_t f = 0; f < 30; f++ )
				for ( const assets::nm_transform& value : reference )
					rest.push ( value );

			new_clips++;

			if ( !assets::build_nm_part ( fresh, rest, 30 ) )
				fresh_failure = L"a new clip could not be built";

			for ( int32_t f = 0; !fresh_failure && f < 30; f += 7 ) {

				if ( !assets::sample_nm_part ( fresh, f, b ) || b.count ( ) != reference.count ( ) ) {

					fresh_failure = L"a new clip frame does not decode";

					break;

				}

				for ( int32_t t = 0; t < b.count ( ) && !fresh_failure; t++ ) {

					if ( gap ( b [ static_cast < size_t > ( t ) ].rotation, reference [ static_cast < size_t > ( t ) ].rotation ) > 1e-6f )
						fresh_failure = L"a new clip bone is not in the reference pose";

					for ( int32_t k = 0; k < 3 && !fresh_failure; k++ )
						if ( b [ static_cast < size_t > ( t ) ].translation [ k ] != reference [ static_cast < size_t > ( t ) ].translation [ k ] )
							fresh_failure = L"a new clip bone is not at its reference position";

				}

			}

			base::list < assets::key_track > keys;
			assets::nm_clip_data keyed;
			const float turn [ 3 ] = { 0.0f, 0.0f, 35.0f };
			float rotation [ 4 ];

			assets::euler_to_quaternion ( turn, rotation );
			assets::set_key ( keys, 0, 29, rotation );

			if ( b.count ( ) > 1 )
				assets::set_key ( keys, b.count ( ) - 1, 15, rotation );

			if ( !fresh_failure && !assets::bake_keys ( fresh, keys, keyed ) )
				fresh_failure = L"keys on a new clip could not be baked";

			if ( !fresh_failure && ( !assets::sample_nm_part ( keyed, 29, b ) || b.empty ( ) ) )
				fresh_failure = L"a keyed new clip does not decode";

			if ( !fresh_failure ) {

				float expected [ 4 ];

				assets::quaternion_multiply ( reference [ 0 ].rotation, rotation, expected );

				if ( gap ( expected, b [ 0 ].rotation ) > 2e-4f )
					fresh_failure = L"a key on a new clip did not land";

			}

			if ( !fresh_failure ) {

				assets::editable_doc fresh_doc;
				base::list < uint8_t > saved;
				assets::nm_clip reloaded;
				int32_t block = -1;

				if ( !assets::load_editable_doc ( template_bytes.data ( ), static_cast < uint64_t > ( template_bytes.count ( ) ), fresh_doc ) || ( block = assets::editable_doc_block ( fresh_doc, "DATA" ) ) < 0 )
					fresh_failure = L"template could not be reopened";
				else {

					keyed.node = target.parts [ 0 ].node;
					keyed.duration = 29.0f / 30.0f;
					assets::store_nm_part ( fresh_doc.blocks [ static_cast < size_t > ( block ) ].tree, keyed );
					fresh_doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

					if ( !assets::save_editable_doc ( fresh_doc, saved ) || !assets::load_nm_clip ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || reloaded.parts.empty ( ) || reloaded.parts [ 0 ].frames != 30 )
						fresh_failure = L"a new clip does not reload with 30 frames";

				}

			}

			if ( !fresh_failure )
				new_passed++;
			else if ( listed++ < 40 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( fresh_failure ).add ( L" " ).add ( skeleton_paths [ static_cast < size_t > ( skeleton ) ].get ( ) ) );

		}

		for ( int32_t other = 0; other < skeletons.count ( ); other++ ) {

			if ( other == skeleton )
				continue;

			assets::retarget_map cross_map;
			const assets::nm_skeleton& goal = skeletons [ static_cast < size_t > ( other ) ];

			assets::build_retarget_map ( bones, goal, cross_map );

			if ( cross_map.mapped < 8 || goal.bones.count ( ) == 0 )
				continue;

			int32_t goal_clip = -1;

			for ( int32_t o = 0; o < clips && goal_clip < 0; o++ )
				if ( clip_skeletons [ static_cast < size_t > ( o ) ] == other )
					goal_clip = o;

			base::list < uint8_t > goal_bytes;
			assets::nm_clip goal_template;
			assets::nm_clip_data moved;

			if ( goal_clip < 0 || !assets::extract_asset ( archive, clip_entries [ static_cast < size_t > ( goal_clip ) ], goal_bytes ) || !assets::load_nm_clip ( goal_bytes.data ( ), static_cast < uint64_t > ( goal_bytes.count ( ) ), goal_template ) || goal_template.parts [ 0 ].tracks.count ( ) != goal.bones.count ( ) )
				continue;

			cross_runs++;

			const wchar_t* cross_failure = nullptr;

			if ( !assets::retarget_part ( source.parts [ 0 ], goal_template.parts [ 0 ], goal, cross_map, moved ) || moved.frames != source.parts [ 0 ].frames )
				cross_failure = L"cross-skeleton retarget failed";

			for ( int32_t f = 0; !cross_failure && f < moved.frames; f++ ) {

				if ( !assets::sample_nm_part ( source.parts [ 0 ], f, a ) || !assets::sample_nm_part ( moved, f, b ) ) {

					cross_failure = L"a cross-retargeted frame does not decode";

					break;

				}

				for ( int32_t t = 0; t < b.count ( ) && !cross_failure; t++ ) {

					int32_t s = cross_map.source [ static_cast < size_t > ( t ) ];

					for ( int32_t k = 0; k < 4 && !cross_failure; k++ )
						if ( b [ static_cast < size_t > ( t ) ].rotation [ k ] != b [ static_cast < size_t > ( t ) ].rotation [ k ] )
							cross_failure = L"a cross-retargeted rotation is not a number";

					if ( !cross_failure && s >= 0 && gap ( a [ static_cast < size_t > ( s ) ].rotation, b [ static_cast < size_t > ( t ) ].rotation ) > 2e-4f )
						cross_failure = L"a mapped bone did not get the source rotation";

				}

			}

			if ( !cross_failure )
				cross_passed++;
			else if ( listed++ < 40 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( cross_failure ).add ( L" " ).add ( entry.path.get ( ) ).add ( L" onto " ).add ( skeleton_paths [ static_cast < size_t > ( other ) ].get ( ) ) );

		}

	}

	int32_t used_skeletons = 0;

	for ( bool used : crossed )
		used_skeletons += used ? 1 : 0;

	append ( report, base::writer ( ).add ( L"skeletons used by clips " ).number ( used_skeletons ) );
	append ( report, base::writer ( ).add ( L"clips " ).number ( clips ).add ( L" on a known skeleton " ).number ( with_skeleton ).add ( L" retargeted onto another clip of the same skeleton with every frame matching and saved and reloaded with the source frame count " ).number ( self_passed ).add ( L" frames " ).number ( frames_checked ).add ( L" worst rotation gap " ).fixed ( worst * 1000000.0f, 2 ).add ( L" millionths; skeletons " ).number ( skeletons.count ( ) ).add ( L" cross-skeleton retargets (at least 8 bones shared by name) " ).number ( cross_runs ).add ( L" with every mapped bone carrying the source rotation " ).number ( cross_passed ).add ( L"; new 30-frame clips from the reference pose " ).number ( new_clips ).add ( L" decoding to the reference, keyed, saved and reloaded " ).number ( new_passed ) );
	write_text ( out_path, report );

	return true;

}

#endif