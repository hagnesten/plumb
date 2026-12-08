#include "plugins/models/tools/clip_files/clip_files.h"
#include "plugins/models/tools/game_clips/game_clips.h"
#include "plugins/models/tools/save/save.h"
#include "plugins/shared/disk/disk.h"
#include "base/files/files.h"
#include "base/strings/strings.h"

void models::import_game_path ( const wchar_t* source_path, base::writer& out ) {

	const wchar_t* dot = nullptr;

	for ( const wchar_t* at = source_path; at && *at; at++ ) {

		if ( *at == L'.' )
			dot = at;
		else if ( *at == L'/' || *at == L'\\' )
			dot = nullptr;

	}

	for ( const wchar_t* at = source_path; at && *at && at != dot; at++ ) {

		const wchar_t one [ 2 ] = { *at, 0 };

		out.add ( one );

	}

	out.add ( L"_import.vnmclip_c" );

}

bool models::editor::model_clip_file ( const wchar_t* op, const wchar_t* path, const wchar_t* folder, base::writer& note ) {

	services::archive_access* archive = archive_service ( );

	if ( !model_game_active || model_game_part < 0 || !archive || !path || !*path ) {

		note.add ( L"Play a game clip first and give an .smd, .glb or .dmx path." );

		return false;

	}

	const assets::nm_clip_data& part = model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ];
	base::list < uint8_t > skeleton_bytes;
	assets::nm_skeleton skeleton;

	if ( !read_archive_file ( *archive, part.skeleton.get ( ), skeleton_bytes ) || !assets::load_nm_skeleton ( skeleton_bytes.data ( ), static_cast < uint64_t > ( skeleton_bytes.count ( ) ), skeleton ) || skeleton.bones.count ( ) != part.tracks.count ( ) ) {

		note.add ( L"The clip's skeleton could not be read." );

		return false;

	}

	bool glb = base::ends_with_folded ( path, L".glb" );
	bool dmx = base::ends_with_folded ( path, L".dmx" );

	if ( ( glb || dmx ) && op && base::same_text ( op, L"export" ) ) {

		base::list < assets::nm_transform > poses;
		base::list < uint8_t > bytes;
		base::list < char > text;
		assets::dmx_document doc;
		bool written = assets::clip_poses ( part, poses );

		if ( written && glb )
			written = assets::build_motion_glb ( skeleton.bones, skeleton.parents, poses, part.frames, assets::clip_step ( part ), model_game_path.get ( ), bytes ) && disk::write_bytes ( path, bytes );
		else if ( written ) {

			assets::motion_to_dmx ( skeleton.bones, skeleton.parents, poses, part.frames, assets::clip_step ( part ), model_game_path.get ( ), doc );
			assets::write_dmx_text ( doc, text );
			written = !doc.elements.empty ( ) && files::write ( path, text.data ( ), text.count ( ) );

		}

		if ( !written ) {

			note.add ( L"Could not write " ).add ( path );

			return false;

		}

		note.add ( L"Exported " ).number ( part.frames ).add ( L" frames of " ).number ( skeleton.bones.count ( ) ).add ( L" bones to " ).add ( path );

		return true;

	}

	if ( op && base::same_text ( op, L"export" ) ) {

		base::list < float > frames;
		base::list < char > text;

		if ( !assets::clip_to_smd_frames ( part, frames ) )
			return false;

		assets::write_smd_animation ( skeleton.bones, skeleton.parents, frames, part.frames, text );

		if ( !files::write ( path, text.data ( ), text.count ( ) ) ) {

			note.add ( L"Could not write " ).add ( path );

			return false;

		}

		note.add ( L"Exported " ).number ( part.frames ).add ( L" frames of " ).number ( skeleton.bones.count ( ) ).add ( L" bones to " ).add ( path );

		return true;

	}

	base::list < char > text;
	assets::smd_scene scene;
	assets::key_motion motion;
	assets::nm_clip_data made;
	base::text problem;
	int32_t frame_count = 0;

	if ( glb || dmx ) {

		assets::dmx_document doc;
		bool read = files::read ( path, text );
		const uint8_t* data = reinterpret_cast < const uint8_t* > ( text.data ( ) );

		if ( read && glb )
			read = assets::read_glb_motion ( data, static_cast < uint64_t > ( text.count ( ) ), 0, assets::clip_step ( part ), motion, problem );
		else if ( read )
			read = assets::read_dmx ( data, static_cast < uint64_t > ( text.count ( ) ), doc, problem ) && assets::read_dmx_motion ( doc, 0, assets::clip_step ( part ), motion, problem );

		if ( !read ) {

			note.add ( glb ? L"Not a readable .glb animation: " : L"Not a readable .dmx animation: " ).add ( problem.get ( ) ? problem.get ( ) : L"unreadable" );

			return false;

		}

		frame_count = motion.frames;

	} else {

		if ( !files::read ( path, text ) || !assets::read_smd ( reinterpret_cast < const uint8_t* > ( text.data ( ) ), static_cast < uint64_t > ( text.count ( ) ), scene ) || scene.frame_count <= 0 ) {

			note.add ( L"Not a readable .smd animation." );

			return false;

		}

		frame_count = scene.frame_count;

	}

	int32_t matched = glb || dmx ? assets::motion_to_clip ( motion.names, motion.poses, motion.frames, skeleton, part, made ) : assets::smd_to_clip ( scene, skeleton, part, made );

	if ( matched <= 0 ) {

		note.add ( L"No bone of the file matches the clip's skeleton by name." );

		return false;

	}

	assets::editable_doc output = model_game_doc;
	int32_t block = assets::editable_doc_block ( output, "DATA" );
	base::writer game_path;
	base::writer out_path;
	base::list < uint8_t > bytes;
	assets::nm_clip reloaded;

	import_game_path ( model_game_path.get ( ), game_path );

	if ( block < 0 || !model_output_path ( folder, game_path.text ( ), out_path ) ) {

		note.add ( L"Give a folder to write the imported clip into." );

		return false;

	}

	made.node = part.node;
	assets::store_nm_part ( output.blocks [ static_cast < size_t > ( block ) ].tree, made );
	output.blocks [ static_cast < size_t > ( block ) ].changed = true;

	if ( !assets::save_editable_doc ( output, bytes ) || !disk::write_bytes ( out_path.text ( ), bytes ) || !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), reloaded ) || reloaded.parts.empty ( ) || reloaded.parts [ 0 ].frames != frame_count ) {

		note.add ( L"The imported clip could not be written or does not reload." );

		return false;

	}

	note.add ( L"Imported " ).number ( frame_count ).add ( L" frames, " ).number ( matched ).add ( L" of " ).number ( part.tracks.count ( ) ).add ( L" bones matched, written to " ).add ( out_path.text ( ) );

	return true;

}