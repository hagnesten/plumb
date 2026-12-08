#ifdef PLUMB_HARNESS

#include "plugins/models/harness/anim_import_all/anim_import_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/anim_import/anim_import.h"
#include "assets/gltf_anim/gltf_anim.h"
#include "assets/dmx_anim/dmx_anim.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/model/model.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::anim_import_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--anim-import-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"anim import", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	base::list < assets::nm_skeleton > skeletons;
	base::list < base::text > skeleton_paths;

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];
		base::list < uint8_t > bytes;
		assets::nm_skeleton skeleton;

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmskel_c" ) || assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_nm_skeleton ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), skeleton ) )
			continue;

		base::writer path;
		const wchar_t* full = entry.path.get ( );
		int32_t length = base::text_length ( full );

		for ( int32_t k = 0; k + 2 < length; k++ ) {

			const wchar_t one [ 2 ] = { full [ k ], 0 };

			path.add ( one );

		}

		skeletons.push ( static_cast < assets::nm_skeleton&& > ( skeleton ) );
		skeleton_paths.push ( base::text ( path.text ( ) ) );

	}

	int32_t clips = 0;
	int32_t tested = 0;
	int32_t passed = 0;
	int32_t saved_ok = 0;
	int32_t listed = 0;
	int64_t frames_checked = 0;
	int64_t smd_bytes = 0;
	int64_t glb_bytes = 0;
	int32_t glb_passed = 0;
	double worst = 0.0;
	double worst_glb = 0.0;
	double worst_dmx = 0.0;
	int32_t dmx_passed = 0;
	int32_t dmx_text_passed = 0;
	int64_t dmx_bytes = 0;
	int64_t dmx_text_bytes = 0;

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmclip_c" ) )
			continue;

		clips++;

		base::list < uint8_t > bytes;
		assets::nm_clip clip;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), clip ) || clip.parts.empty ( ) || clip.parts [ 0 ].frames < 1 )
			continue;

		const assets::nm_clip_data& part = clip.parts [ 0 ];
		const wchar_t* named = part.skeleton.get ( );
		int32_t found = -1;

		for ( const wchar_t* at = named; at && *at; at++ )
			if ( *at == L':' )
				named = at + 1;

		while ( named && *named == L'"' )
			named++;

		for ( int32_t s = 0; s < skeleton_paths.count ( ) && found < 0; s++ )
			if ( base::ends_with_folded ( named, skeleton_paths [ static_cast < size_t > ( s ) ].get ( ) ) || base::ends_with_folded ( skeleton_paths [ static_cast < size_t > ( s ) ].get ( ), named ) )
				found = s;

		if ( found < 0 || skeletons [ static_cast < size_t > ( found ) ].bones.count ( ) != part.tracks.count ( ) )
			continue;

		tested++;

		const assets::nm_skeleton& skeleton = skeletons [ static_cast < size_t > ( found ) ];
		base::list < float > frames;
		base::list < char > text;
		assets::smd_scene scene;
		assets::nm_clip_data made;
		const wchar_t* failure = nullptr;

		if ( !assets::clip_to_smd_frames ( part, frames ) )
			failure = L"the clip could not be sampled";
		else {

			assets::write_smd_animation ( skeleton.bones, skeleton.parents, frames, part.frames, text );
			smd_bytes += text.count ( );

			if ( !assets::read_smd ( reinterpret_cast < const uint8_t* > ( text.data ( ) ), static_cast < uint64_t > ( text.count ( ) ), scene ) || scene.frame_count != part.frames || scene.bad_lines )
				failure = L"the .smd animation does not read back";
			else if ( assets::smd_to_clip ( scene, skeleton, part, made ) != part.tracks.count ( ) )
				failure = L"not every bone was matched by name";

		}

		base::list < assets::nm_transform > got;
		base::list < assets::nm_transform > wanted;

		auto compare = [ & ] ( const assets::nm_clip_data& imported, double& gap ) {

			for ( int32_t f = 0; !failure && f < part.frames; f += part.frames > 60 ? part.frames / 30 : 1 ) {

				assets::sample_nm_part ( imported, f, got );
				assets::sample_nm_part ( part, f, wanted );
				frames_checked++;

				for ( int32_t t = 0; t < got.count ( ) && !failure; t++ ) {

					const float* a = got [ static_cast < size_t > ( t ) ].rotation;
					const float* b = wanted [ static_cast < size_t > ( t ) ].rotation;
					float dot = math::abs ( a [ 0 ] * b [ 0 ] + a [ 1 ] * b [ 1 ] + a [ 2 ] * b [ 2 ] + a [ 3 ] * b [ 3 ] );
					const assets::nm_track& track = imported.tracks [ static_cast < size_t > ( t ) ];

					gap = base::max ( gap, static_cast < double > ( 1.0f - dot ) );

					if ( dot < 1.0f - 2e-4f )
						failure = L"an imported rotation differs";

					for ( int32_t k = 0; k < 3 && !failure; k++ ) {

						float quantum = track.translation_static ? 1e-3f : track.length [ k ] / 65535.0f * 3.0f + 1e-3f;
						float wanted_value = wanted [ static_cast < size_t > ( t ) ].translation [ k ];

						if ( math::abs ( got [ static_cast < size_t > ( t ) ].translation [ k ] - wanted_value ) > quantum + 1e-4f * math::abs ( wanted_value ) )
							failure = L"an imported translation differs";

					}

				}

			}

		};

		if ( !failure )
			compare ( made, worst );

		if ( !failure ) {

			base::list < assets::nm_transform > poses;
			base::list < uint8_t > glb;
			assets::key_motion motion;
			assets::nm_clip_data from_glb;
			base::text problem;

			bool written = assets::clip_poses ( part, poses ) && assets::build_motion_glb ( skeleton.bones, skeleton.parents, poses, part.frames, assets::clip_step ( part ), entry.path.get ( ), glb );

			glb_bytes += glb.count ( );

			if ( !written )
				failure = L"the .glb animation could not be written";
			else if ( !assets::read_glb_motion ( glb.data ( ), static_cast < uint64_t > ( glb.count ( ) ), 0, assets::clip_step ( part ), motion, problem ) || motion.frames != part.frames || motion.names.count ( ) != part.tracks.count ( ) )
				failure = L"the .glb animation does not read back with the same frames";
			else if ( assets::motion_to_clip ( motion.names, motion.poses, motion.frames, skeleton, part, from_glb ) != part.tracks.count ( ) )
				failure = L"not every .glb node was matched by name";
			else {

				compare ( from_glb, worst_glb );

				if ( !failure )
					glb_passed++;

			}

			assets::dmx_document doc;
			base::list < uint8_t > binary;
			base::list < char > text_dmx;
			bool as_text = tested % 10 == 0;

			if ( !failure ) {

				assets::motion_to_dmx ( skeleton.bones, skeleton.parents, poses, part.frames, assets::clip_step ( part ), entry.path.get ( ), doc );

				if ( as_text ) {

					assets::write_dmx_text ( doc, text_dmx );
					dmx_text_bytes += text_dmx.count ( );

				} else {

					assets::write_dmx_binary ( doc, binary );
					dmx_bytes += binary.count ( );

				}

			}

			assets::dmx_document back;
			assets::key_motion dmx_motion;
			assets::nm_clip_data from_dmx;
			const uint8_t* dmx_data = as_text ? reinterpret_cast < const uint8_t* > ( text_dmx.data ( ) ) : binary.data ( );
			uint64_t dmx_size = as_text ? static_cast < uint64_t > ( text_dmx.count ( ) ) : static_cast < uint64_t > ( binary.count ( ) );

			if ( !failure && ( doc.elements.empty ( ) || !assets::read_dmx ( dmx_data, dmx_size, back, problem ) || !assets::read_dmx_motion ( back, 0, assets::clip_step ( part ), dmx_motion, problem ) || dmx_motion.frames != part.frames || dmx_motion.names.count ( ) != part.tracks.count ( ) ) )
				failure = L"the .dmx animation does not read back with the same frames";
			else if ( !failure && assets::motion_to_clip ( dmx_motion.names, dmx_motion.poses, dmx_motion.frames, skeleton, part, from_dmx ) != part.tracks.count ( ) )
				failure = L"not every .dmx joint was matched by name";
			else if ( !failure ) {

				compare ( from_dmx, worst_dmx );

				if ( !failure ) {

					dmx_passed++;
					dmx_text_passed += as_text ? 1 : 0;

				}

			}

		}

		if ( !failure && tested % 10 == 0 ) {

			assets::editable_doc doc;
			base::list < uint8_t > saved;
			assets::nm_clip back;

			if ( assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) ) {

				int32_t block = assets::editable_doc_block ( doc, "DATA" );

				made.node = part.node;
				assets::store_nm_part ( doc.blocks [ static_cast < size_t > ( block ) ].tree, made );
				doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

				if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_nm_clip ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), back ) || back.parts.empty ( ) || back.parts [ 0 ].frames != part.frames )
					failure = L"the imported clip does not save and reload";
				else
					saved_ok++;

			}

		}

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"clips " ).number ( clips ).add ( L" on a known skeleton " ).number ( tested ).add ( L" exported as .smd animations, read back, imported by bone name and matching every sampled frame " ).number ( passed ).add ( L" saved and reloaded (every 10th) " ).number ( saved_ok ).add ( L" frames checked " ).number ( frames_checked ).add ( L" worst rotation gap " ).fixed ( worst * 1e6, 2 ).add ( L" millionths smd bytes " ).number ( smd_bytes ) );
	append ( report, base::writer ( ).add ( L"clips " ).number ( tested ).add ( L" also exported as .glb animations, read back, resampled, imported by node name and matching every sampled frame " ).number ( glb_passed ).add ( L" worst rotation gap " ).fixed ( worst_glb * 1e6, 2 ).add ( L" millionths glb bytes " ).number ( glb_bytes ) );
	append ( report, base::writer ( ).add ( L"clips " ).number ( tested ).add ( L" also exported as .dmx animations (binary 5, every 10th as keyvalues2), read back, resampled, imported by joint name and matching every sampled frame " ).number ( dmx_passed ).add ( L" of them keyvalues2 " ).number ( dmx_text_passed ).add ( L" worst rotation gap " ).fixed ( worst_dmx * 1e6, 2 ).add ( L" millionths binary bytes " ).number ( dmx_bytes ).add ( L" text bytes " ).number ( dmx_text_bytes ) );
	write_text ( out_path, report );

	return true;

}

#endif