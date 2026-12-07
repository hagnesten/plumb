#ifdef PLUMB_HARNESS

#include "plugins/models/harness/anim_roundtrip/anim_roundtrip.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/shared/doc_gate/doc_gate.h"
#include "assets/nm_anim/nm_anim.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::anim_roundtrip_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--anim-roundtrip" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"anims", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	base::list < base::text > skeleton_paths;
	base::list < int32_t > skeleton_bones;
	int32_t skeletons = 0;
	int32_t skeletons_loaded = 0;
	int32_t listed = 0;

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmskel_c" ) )
			continue;

		skeletons++;

		base::list < uint8_t > bytes;
		assets::nm_skeleton skeleton;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_nm_skeleton ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), skeleton ) ) {

			if ( listed++ < 20 )
				append ( report, base::writer ( ).add ( L"FAIL skeleton " ).add ( entry.path.get ( ) ) );

			continue;

		}

		skeletons_loaded++;

		base::writer key;

		key.add ( entry.path.get ( ) );
		skeleton_paths.push ( base::text ( key.text ( ) ) );
		skeleton_bones.push ( skeleton.bones.count ( ) );

	}

	auto bones_of = [ & ] ( const wchar_t* path ) {

		base::writer wanted;

		wanted.add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" );

		for ( int32_t k = 0; k < skeleton_paths.count ( ); k++ )
			if ( !base::compare_folded ( skeleton_paths [ static_cast < size_t > ( k ) ].get ( ), wanted.text ( ) ) )
				return skeleton_bones [ static_cast < size_t > ( k ) ];

		return -1;

	};

	int32_t clips = 0;
	int32_t clips_loaded = 0;
	int32_t clips_good = 0;
	int32_t parts = 0;
	int32_t track_mismatch = 0;
	int64_t frames = 0;
	assets::nm_sample_check check;
	int32_t reencoded = 0;
	int64_t reencode_values = 0;
	int64_t reencode_mismatch = 0;
	int64_t pose_mismatch = 0;

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmclip_c" ) )
			continue;

		clips++;

		base::list < uint8_t > bytes;
		assets::nm_clip clip;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), clip ) ) {

			if ( listed++ < 40 )
				append ( report, base::writer ( ).add ( L"FAIL load " ).add ( entry.path.get ( ) ) );

			continue;

		}

		clips_loaded++;

		bool same_bytes = true;
		assets::editable_doc rewritten;
		assets::editable_doc original;

		assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), original );
		rewritten = original;

		int32_t data_block = assets::editable_doc_block ( rewritten, "DATA" );

		for ( const assets::nm_clip_data& part : clip.parts ) {

			assets::nm_clip_data copy = part;
			base::list < assets::nm_transform > pose;

			for ( int32_t f = 0; f < part.frames; f++ )
				if ( assets::sample_nm_part ( part, f, pose ) )
					assets::encode_nm_part ( copy, f, pose );

			for ( int32_t k = 0; k < copy.data.count ( ); k++ ) {

				if ( copy.data [ static_cast < size_t > ( k ) ] != part.data [ static_cast < size_t > ( k ) ] ) {

					reencode_mismatch++;
					same_bytes = false;

				}

			}

			reencode_values += copy.data.count ( );

			base::list < assets::nm_transform > again;
			base::list < assets::nm_transform > first;

			for ( int32_t f = 0; f < part.frames; f++ ) {

				assets::sample_nm_part ( part, f, first );
				assets::sample_nm_part ( copy, f, again );

				for ( int32_t t = 0; t < first.count ( ) && t < again.count ( ); t++ ) {

					const assets::nm_transform& a = first [ static_cast < size_t > ( t ) ];
					const assets::nm_transform& b = again [ static_cast < size_t > ( t ) ];
					const assets::nm_track& track = part.tracks [ static_cast < size_t > ( t ) ];
					float dot = math::abs ( a.rotation [ 0 ] * b.rotation [ 0 ] + a.rotation [ 1 ] * b.rotation [ 1 ] + a.rotation [ 2 ] * b.rotation [ 2 ] + a.rotation [ 3 ] * b.rotation [ 3 ] );

					if ( 1.0f - dot > 1e-6f )
						pose_mismatch++;

					for ( int32_t k = 0; k < 3; k++ )
						if ( math::abs ( a.translation [ k ] - b.translation [ k ] ) > track.length [ k ] / 65535.0f * 1.5f + 1e-6f )
							pose_mismatch++;

				}

			}

			if ( data_block >= 0 )
				assets::store_nm_part ( rewritten.blocks [ static_cast < size_t > ( data_block ) ].tree, copy );

		}

		base::list < uint8_t > saved;
		assets::editable_doc reloaded;
		assets::editable_compare compared;

		if ( data_block >= 0 )
			rewritten.blocks [ static_cast < size_t > ( data_block ) ].changed = true;

		if ( same_bytes && assets::save_editable_doc ( rewritten, saved ) && assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) && assets::compare_editable_docs ( original, reloaded, compared ) )
			reencoded++;

		bool good = true;

		for ( const assets::nm_clip_data& part : clip.parts ) {

			int32_t bones = bones_of ( part.skeleton.get ( ) );
			base::list < assets::nm_transform > previous;
			base::list < assets::nm_transform > pose;
			int64_t bad_before = check.bad_reads + check.bad_rotations;

			parts++;

			if ( bones >= 0 && bones != part.tracks.count ( ) ) {

				track_mismatch++;
				good = false;

			}

			for ( int32_t f = 0; f < part.frames; f++ ) {

				assets::sample_nm_part ( part, f, pose, &check );
				frames++;

				for ( int32_t t = 0; t < pose.count ( ) && t < previous.count ( ); t++ ) {

					if ( part.tracks [ static_cast < size_t > ( t ) ].rotation_static )
						continue;

					const float* a = pose [ static_cast < size_t > ( t ) ].rotation;
					const float* b = previous [ static_cast < size_t > ( t ) ].rotation;
					float dot = math::abs ( a [ 0 ] * b [ 0 ] + a [ 1 ] * b [ 1 ] + a [ 2 ] * b [ 2 ] + a [ 3 ] * b [ 3 ] );

					check.rotation_step += static_cast < double > ( 1.0f - base::min ( dot, 1.0f ) );
					check.rotation_steps++;

				}

				previous = pose;

			}

			if ( check.bad_reads + check.bad_rotations != bad_before )
				good = false;

		}

		if ( good )
			clips_good++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL decode " ).add ( entry.path.get ( ) ) );

	}

	const wchar_t* extensions [ 3 ] = { L".vnmclip_c", L".vnmskel_c", L".vnmgraph_c" };
	base::writer documents;

	for ( const wchar_t* extension : extensions ) {

		doc_gate::gate_totals totals;
		base::list < char > ignored;

		doc_gate::run_roundtrip ( archive_path, extension, nullptr, totals, ignored );
		documents.add ( extension ).add ( L" " ).number ( totals.identical ).add ( L" of " ).number ( totals.files ).add ( L" saved and reloaded identically; " );

	}

	double mean_step = check.rotation_steps ? check.rotation_step / static_cast < double > ( check.rotation_steps ) : 0.0;

	append ( report, base::writer ( ).add ( L"skeletons " ).number ( skeletons_loaded ).add ( L" of " ).number ( skeletons ).add ( L" loaded" ) );
	append ( report, base::writer ( ).add ( L"clips " ).number ( clips ).add ( L" loaded " ).number ( clips_loaded ).add ( L" decoded cleanly " ).number ( clips_good ).add ( L" parts " ).number ( parts ).add ( L" frames sampled " ).number ( frames ) );
	append ( report, base::writer ( ).add ( L"rotations decoded " ).number ( check.rotations ).add ( L" invalid " ).number ( check.bad_rotations ).add ( L" reads " ).number ( check.reads ).add ( L" out of range " ).number ( check.bad_reads ).add ( L" track count mismatches " ).number ( track_mismatch ) );
	append ( report, base::writer ( ).add ( L"mean rotation change between frames (1 - |dot|) " ).fixed ( mean_step * 1000000.0, 2 ).add ( L" millionths" ) );
	append ( report, base::writer ( ).add ( L"clips decoded and re-encoded to the same bytes, saved and reloaded identically " ).number ( reencoded ).add ( L" of " ).number ( clips_loaded ).add ( L"; values encoded " ).number ( reencode_values ).add ( L" differing " ).number ( reencode_mismatch ).add ( L"; re-encoded poses that decode differently (beyond one quantization step) " ).number ( pose_mismatch ) );
	append ( report, documents );
	write_text ( out_path, report );

	return true;

}

#endif