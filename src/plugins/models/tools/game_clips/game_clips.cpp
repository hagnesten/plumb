#include "plugins/models/tools/game_clips/game_clips.h"
#include "plugins/shared/disk/disk.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::read_archive_file ( services::archive_access& archive, const wchar_t* path, base::list < uint8_t >& out ) {

	if ( !path || !*path )
		return false;

	return archive.read_bytes ( base::writer ( ).add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" ).text ( ), out );

}

void models::map_skeleton_bones ( const assets::nm_skeleton& skeleton, const assets::model_mesh& mesh, base::list < int32_t >& map ) {

	map.clear ( );

	for ( const base::text& name : skeleton.bones ) {

		int32_t found = -1;

		for ( int32_t b = 0; b < mesh.bones.count ( ) && found < 0; b++ )
			if ( base::same_text ( mesh.bones [ static_cast < size_t > ( b ) ].name.get ( ), name.get ( ) ) )
				found = b;

		map.push ( found );

	}

}

int32_t models::editor::model_skeleton_matches ( const wchar_t* skeleton_path ) {

	services::archive_access* archive = archive_service ( );
	base::list < uint8_t > bytes;
	assets::nm_skeleton skeleton;
	base::list < int32_t > map;
	int32_t matched = 0;

	if ( !archive || !read_archive_file ( *archive, skeleton_path, bytes ) || !assets::load_nm_skeleton ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), skeleton ) )
		return 0;

	map_skeleton_bones ( skeleton, model_mesh, map );

	for ( int32_t bone : map )
		matched += bone >= 0 ? 1 : 0;

	return matched;

}

bool models::editor::model_play_game_clip ( const wchar_t* path ) {

	services::archive_access* archive = archive_service ( );
	base::list < uint8_t > bytes;
	assets::nm_clip clip;

	if ( !archive || !path || !*path )
		return false;

	if ( !disk::read_bytes_from_disk ( path, bytes ) && !read_archive_file ( *archive, path, bytes ) )
		return false;

	if ( !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), clip ) )
		return false;

	int32_t best = -1;
	int32_t best_count = 0;
	base::list < int32_t > best_map;

	for ( int32_t p = 0; p < clip.parts.count ( ); p++ ) {

		base::list < uint8_t > skeleton_bytes;
		assets::nm_skeleton skeleton;
		base::list < int32_t > map;
		int32_t count = 0;

		if ( !read_archive_file ( *archive, clip.parts [ static_cast < size_t > ( p ) ].skeleton.get ( ), skeleton_bytes ) || !assets::load_nm_skeleton ( skeleton_bytes.data ( ), static_cast < uint64_t > ( skeleton_bytes.count ( ) ), skeleton ) )
			continue;

		map_skeleton_bones ( skeleton, model_mesh, map );

		for ( int32_t bone : map )
			count += bone >= 0 ? 1 : 0;

		if ( count > best_count && map.count ( ) == clip.parts [ static_cast < size_t > ( p ) ].tracks.count ( ) ) {

			best = p;
			best_count = count;
			best_map = static_cast < base::list < int32_t >&& > ( map );

		}

	}

	if ( best < 0 )
		return false;

	model_pick_animation ( -1 );
	assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), model_game_doc );
	model_game_clip = static_cast < assets::nm_clip&& > ( clip );
	model_game_part = best;
	model_game_map = static_cast < base::list < int32_t >&& > ( best_map );
	model_game_path = base::text ( path );
	model_game_active = true;
	model_keys.clear ( );
	model_key_base_set = false;
	model_anim_playing = true;
	model_anim_time = 0.0;
	model_anim_clock = 0.0;
	model_anim_frame = -1;
	model_pose_world.clear ( );
	model_overlay_pick = -2;
	redraw ( 2 );

	return true;

}

int32_t models::editor::model_find_game_clips ( const wchar_t* filter, int32_t limit, base::list < base::text >& out, base::list < int32_t >& matched ) {

	out.clear ( );
	matched.clear ( );

	services::archive_access* archive = archive_service ( );

	if ( !archive || !archive->archive ( ) )
		return 0;

	base::list < base::text > known_paths;
	base::list < int32_t > known_counts;
	int32_t scanned = 0;

	for ( int32_t i = 0; i < archive->archive ( )->entries.count ( ) && out.count ( ) < limit && scanned < game_clip_scan_limit; i++ ) {

		const wchar_t* path = archive->archive ( )->entries [ static_cast < size_t > ( i ) ].path.get ( );

		if ( !base::ends_with_folded ( path, L".vnmclip_c" ) || ( filter && *filter && !base::contains_folded ( path, filter ) ) )
			continue;

		scanned++;

		base::list < uint8_t > bytes;
		assets::nm_clip clip;

		if ( !archive->extract ( i, bytes ) || !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), clip ) )
			continue;

		int32_t best = 0;

		for ( const assets::nm_clip_data& part : clip.parts ) {

			int32_t count = -1;

			for ( int32_t k = 0; k < known_paths.count ( ) && count < 0; k++ )
				if ( base::same_text ( known_paths [ static_cast < size_t > ( k ) ].get ( ), part.skeleton.get ( ) ) )
					count = known_counts [ static_cast < size_t > ( k ) ];

			if ( count < 0 ) {

				count = model_skeleton_matches ( part.skeleton.get ( ) );
				known_paths.push ( part.skeleton );
				known_counts.push ( count );

			}

			best = base::max ( best, count );

		}

		if ( best <= 0 || best * 2 < base::min ( model_mesh.bones.count ( ), 8 ) )
			continue;

		out.push ( base::text ( path ) );
		matched.push ( best );

	}

	return out.count ( );

}