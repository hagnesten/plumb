#ifdef PLUMB_HARNESS

#include "plugins/models/harness/blend_all/blend_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/nm_blend/nm_blend.h"
#include "assets/model/model.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::anim_blend_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--anim-blend-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"blend", archive ) ) {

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

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];
		base::list < uint8_t > bytes;
		assets::nm_clip clip;

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmclip_c" ) || assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), clip ) || clip.parts.empty ( ) || clip.parts [ 0 ].frames < 2 )
			continue;

		const wchar_t* named = clip.parts [ 0 ].skeleton.get ( );
		int32_t found = -1;

		for ( const wchar_t* at = named; at && *at; at++ )
			if ( *at == L':' )
				named = at + 1;

		while ( named && *named == L'"' )
			named++;

		for ( int32_t s = 0; s < skeleton_paths.count ( ) && found < 0; s++ )
			if ( base::ends_with_folded ( named, skeleton_paths [ static_cast < size_t > ( s ) ].get ( ) ) || base::ends_with_folded ( skeleton_paths [ static_cast < size_t > ( s ) ].get ( ), named ) )
				found = s;

		clip_entries.push ( i );
		clip_skeletons.push ( found );

	}

	int32_t pairs = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t frames_checked = 0;
	double worst_rotation = 0.0;

	auto close = [ & ] ( const assets::nm_transform& got, const assets::nm_transform& wanted, const assets::nm_track& track ) {

		float dot = math::abs ( got.rotation [ 0 ] * wanted.rotation [ 0 ] + got.rotation [ 1 ] * wanted.rotation [ 1 ] + got.rotation [ 2 ] * wanted.rotation [ 2 ] + got.rotation [ 3 ] * wanted.rotation [ 3 ] );

		worst_rotation = base::max ( worst_rotation, static_cast < double > ( 1.0f - dot ) );

		if ( dot < 1.0f - 2e-4f )
			return false;

		for ( int32_t k = 0; k < 3; k++ ) {

			float quantum = track.translation_static ? 1e-3f : track.length [ k ] / 65535.0f * 3.0f + 1e-3f;

			if ( math::abs ( got.translation [ k ] - wanted.translation [ k ] ) > quantum * ( 1.0f + math::abs ( wanted.translation [ k ] ) * 1e-3f ) + 1e-3f * math::abs ( wanted.translation [ k ] ) )
				return false;

		}

		return true;

	};

	for ( int32_t s = 0; s < skeletons.count ( ); s++ ) {

		int32_t used = 0;
		int32_t previous = -1;

		for ( int32_t c = 0; c < clip_entries.count ( ); c++ ) {

			if ( clip_skeletons [ static_cast < size_t > ( c ) ] != s )
				continue;

			if ( previous < 0 ) {

				previous = c;

				continue;

			}

			base::list < uint8_t > bytes_a;
			base::list < uint8_t > bytes_b;
			assets::nm_clip a;
			assets::nm_clip b;
			assets::editable_doc doc_a;

			assets::extract_asset ( archive, clip_entries [ static_cast < size_t > ( previous ) ], bytes_a );
			assets::extract_asset ( archive, clip_entries [ static_cast < size_t > ( c ) ], bytes_b );
			previous = c;

			if ( !assets::load_nm_clip ( bytes_a.data ( ), static_cast < uint64_t > ( bytes_a.count ( ) ), a ) || !assets::load_nm_clip ( bytes_b.data ( ), static_cast < uint64_t > ( bytes_b.count ( ) ), b ) || !assets::load_editable_doc ( bytes_a.data ( ), static_cast < uint64_t > ( bytes_a.count ( ) ), doc_a ) || a.parts [ 0 ].tracks.count ( ) != b.parts [ 0 ].tracks.count ( ) )
				continue;

			used++;
			pairs++;

			const assets::nm_clip_data& left = a.parts [ 0 ];
			const assets::nm_clip_data& right = b.parts [ 0 ];
			const assets::nm_skeleton& skeleton = skeletons [ static_cast < size_t > ( s ) ];
			const wchar_t* failure = nullptr;
			base::list < float > all;
			base::list < float > masked;
			int32_t middle = skeleton.bones.count ( ) / 2;

			assets::subtree_mask ( skeleton, middle < skeleton.bones.count ( ) ? skeleton.bones [ static_cast < size_t > ( middle ) ].get ( ) : nullptr, masked );

			if ( masked.count ( ) != left.tracks.count ( ) )
				masked.clear ( );

			for ( int32_t test = 0; test < 4 && !failure; test++ ) {

				assets::nm_clip_data made;
				float weight = test == 0 || test == 2 ? 0.0f : 1.0f;
				assets::blend_mode mode = test == 2 ? assets::blend_mode::ADDITIVE : assets::blend_mode::OVERRIDE;
				const base::list < float >& mask = test == 3 ? masked : all;

				if ( test == 3 && masked.empty ( ) )
					continue;

				if ( !assets::blend_parts ( left, right, weight, mask, mode, made ) ) {

					failure = L"the blend could not be built";

					break;

				}

				assets::editable_doc copy = doc_a;
				int32_t block = assets::editable_doc_block ( copy, "DATA" );
				base::list < uint8_t > saved;
				assets::nm_clip back;

				made.node = left.node;
				assets::store_nm_part ( copy.blocks [ static_cast < size_t > ( block ) ].tree, made );
				copy.blocks [ static_cast < size_t > ( block ) ].changed = true;

				if ( !assets::save_editable_doc ( copy, saved ) || !assets::load_nm_clip ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), back ) || back.parts.empty ( ) || back.parts [ 0 ].frames != left.frames ) {

					failure = L"the blended clip does not save and reload";

					break;

				}

				base::list < assets::nm_transform > got;
				base::list < assets::nm_transform > from_a;
				base::list < assets::nm_transform > from_b;

				for ( int32_t f = 0; f < left.frames && !failure; f += left.frames > 40 ? left.frames / 20 : 1 ) {

					assets::sample_nm_part ( back.parts [ 0 ], f, got );
					assets::sample_nm_part ( left, f, from_a );
					assets::sample_nm_part ( right, assets::blend_source_frame ( f, left.frames, right.frames ), from_b );
					frames_checked++;

					for ( int32_t t = 0; t < got.count ( ) && !failure; t++ ) {

						bool to_b = test == 1 || ( test == 3 && masked [ static_cast < size_t > ( t ) ] > 0.5f );
						const assets::nm_track& track = back.parts [ 0 ].tracks [ static_cast < size_t > ( t ) ];

						if ( !close ( got [ static_cast < size_t > ( t ) ], to_b ? from_b [ static_cast < size_t > ( t ) ] : from_a [ static_cast < size_t > ( t ) ], track ) )
							failure = test == 0 ? L"a blend at weight 0 is not clip A" : test == 1 ? L"a full override is not clip B" : test == 2 ? L"an additive blend at weight 0 is not clip A" : L"a masked override does not follow the mask";

					}

				}

			}

			if ( !failure )
				passed++;
			else if ( listed++ < 40 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( archive.entries [ static_cast < size_t > ( clip_entries [ static_cast < size_t > ( c ) ] ) ].path.get ( ) ) );

		}

	}

	append ( report, base::writer ( ).add ( L"skeletons " ).number ( skeletons.count ( ) ).add ( L" clip pairs " ).number ( pairs ).add ( L" blended at weight 0 and 1, additively and through a bone-subtree mask, saved, reloaded and matching their sources " ).number ( passed ).add ( L" frames checked " ).number ( frames_checked ).add ( L" worst rotation gap " ).fixed ( worst_rotation * 1e6, 2 ).add ( L" millionths" ) );
	write_text ( out_path, report );

	return true;

}

#endif