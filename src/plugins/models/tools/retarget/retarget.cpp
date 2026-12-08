#include "plugins/models/tools/retarget/retarget.h"
#include "plugins/models/tools/game_clips/game_clips.h"
#include "plugins/models/tools/save/save.h"
#include "plugins/shared/disk/disk.h"
#include "assets/nm_layout/nm_layout.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::retarget_game_path ( const wchar_t* template_path, const wchar_t* source_path, base::writer& out ) {

	const wchar_t* slash = nullptr;

	for ( const wchar_t* at = template_path; at && *at; at++ )
		if ( *at == L'/' || *at == L'\\' )
			slash = at;

	for ( const wchar_t* at = template_path; slash && at <= slash; at++ ) {

		const wchar_t one [ 2 ] = { *at, 0 };

		out.add ( one );

	}

	const wchar_t* stem = source_path;

	for ( const wchar_t* at = source_path; at && *at; at++ )
		if ( *at == L'/' || *at == L'\\' )
			stem = at + 1;

	for ( const wchar_t* at = stem; at && *at && *at != L'.'; at++ ) {

		const wchar_t one [ 2 ] = { *at, 0 };

		out.add ( one );

	}

	out.add ( L"_retargeted.vnmclip_c" );

}

bool models::editor::model_new_clip ( int32_t frames, float fps, base::writer& note ) {

	services::archive_access* archive = archive_service ( );

	if ( !model_game_active || model_game_part < 0 || !archive || frames < 2 || frames > 100000 || fps <= 0.0f ) {

		note.add ( L"Play any game clip of this model's skeleton first; it is used as the template. Give at least 2 frames." );

		return false;

	}

	assets::nm_clip_data& part = model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ];
	base::list < uint8_t > skeleton_bytes;
	assets::nm_skeleton skeleton;
	base::list < assets::nm_transform > rest;
	base::list < assets::nm_transform > poses;

	if ( read_archive_file ( *archive, part.skeleton.get ( ), skeleton_bytes ) && assets::load_nm_skeleton ( skeleton_bytes.data ( ), static_cast < uint64_t > ( skeleton_bytes.count ( ) ), skeleton ) && skeleton.reference.count ( ) == part.tracks.count ( ) )
		rest = skeleton.reference;
	else if ( !assets::sample_nm_part ( part, 0, rest ) ) {

		note.add ( L"The template clip could not be read." );

		return false;

	}

	for ( int32_t f = 0; f < frames; f++ )
		for ( const assets::nm_transform& value : rest )
			poses.push ( value );

	assets::nm_clip_data made = part;
	int32_t block = assets::editable_doc_block ( model_game_doc, "DATA" );

	if ( block < 0 || !assets::build_nm_part ( made, poses, frames ) ) {

		note.add ( L"The new clip could not be built." );

		return false;

	}

	made.duration = static_cast < float > ( frames - 1 ) / fps;
	part = static_cast < assets::nm_clip_data&& > ( made );
	assets::store_nm_part ( model_game_doc.blocks [ static_cast < size_t > ( block ) ].tree, part );
	model_game_doc.blocks [ static_cast < size_t > ( block ) ].changed = true;
	model_keys.clear ( );
	model_key_base_set = false;

	base::writer path;
	const wchar_t* slash = nullptr;

	for ( const wchar_t* at = model_game_path.get ( ); at && *at; at++ )
		if ( *at == L'/' || *at == L'\\' )
			slash = at;

	for ( const wchar_t* at = model_game_path.get ( ); slash && at <= slash; at++ ) {

		const wchar_t one [ 2 ] = { *at, 0 };

		path.add ( one );

	}

	path.add ( L"new_clip.vnmclip" );
	model_game_path = base::text ( path.text ( ) );
	model_anim_time = 0.0;
	model_anim_frame = -1;
	redraw ( 2 );
	note.add ( L"New clip " ).add ( model_game_path.get ( ) ).add ( L": " ).number ( frames ).add ( L" frames at " ).fixed ( fps, 1 ).add ( L" fps in the reference pose; key bones with model_key and save with model_clip_save" );

	return true;

}

bool models::editor::model_retarget_clip ( const wchar_t* template_path, const wchar_t* folder, base::writer& note ) {

	services::archive_access* archive = archive_service ( );

	if ( !model_game_active || model_game_part < 0 || !archive || !template_path || !*template_path || !folder || !*folder ) {

		note.add ( L"Play the source game clip first, then give a clip of the target skeleton and a folder." );

		return false;

	}

	const assets::nm_clip_data& source = model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ];
	base::list < uint8_t > source_skeleton_bytes;
	base::list < uint8_t > template_bytes;
	base::list < uint8_t > target_skeleton_bytes;
	assets::nm_skeleton source_skeleton;
	assets::nm_skeleton target_skeleton;
	assets::nm_clip target;
	assets::editable_doc target_doc;

	if ( !read_archive_file ( *archive, source.skeleton.get ( ), source_skeleton_bytes ) || !assets::load_nm_skeleton ( source_skeleton_bytes.data ( ), static_cast < uint64_t > ( source_skeleton_bytes.count ( ) ), source_skeleton ) ) {

		note.add ( L"The source clip's skeleton could not be read." );

		return false;

	}

	if ( ( !disk::read_bytes_from_disk ( template_path, template_bytes ) && !read_archive_file ( *archive, template_path, template_bytes ) ) || !assets::load_nm_clip ( template_bytes.data ( ), static_cast < uint64_t > ( template_bytes.count ( ) ), target ) || target.parts.empty ( ) || !assets::load_editable_doc ( template_bytes.data ( ), static_cast < uint64_t > ( template_bytes.count ( ) ), target_doc ) ) {

		note.add ( L"The target clip could not be read." );

		return false;

	}

	assets::retarget_map map;
	assets::nm_clip_data baked;
	int32_t pick = -1;

	for ( int32_t p = 0; p < target.parts.count ( ); p++ ) {

		assets::nm_skeleton candidate;
		assets::retarget_map candidate_map;

		target_skeleton_bytes.clear ( );

		if ( !read_archive_file ( *archive, target.parts [ static_cast < size_t > ( p ) ].skeleton.get ( ), target_skeleton_bytes ) || !assets::load_nm_skeleton ( target_skeleton_bytes.data ( ), static_cast < uint64_t > ( target_skeleton_bytes.count ( ) ), candidate ) )
			continue;

		assets::build_retarget_map ( source_skeleton, candidate, candidate_map );

		if ( pick < 0 || candidate_map.mapped > map.mapped ) {

			pick = p;
			map = candidate_map;
			target_skeleton = candidate;

		}

	}

	if ( pick < 0 ) {

		note.add ( L"The target clip's skeleton could not be read." );

		return false;

	}

	if ( map.mapped == 0 ) {

		note.add ( L"No bones of the two skeletons share a name." );

		return false;

	}

	if ( !assets::retarget_part ( source, target.parts [ static_cast < size_t > ( pick ) ], target_skeleton, map, baked ) ) {

		note.add ( L"The clip could not be retargeted onto " ).add ( target_skeleton.id.get ( ) ).add ( L"." );

		return false;

	}

	int32_t block = assets::editable_doc_block ( target_doc, "DATA" );
	base::writer game_path;
	base::writer path;
	base::list < uint8_t > bytes;

	retarget_game_path ( template_path, model_game_path.get ( ), game_path );

	if ( block < 0 || !model_output_path ( folder, game_path.text ( ), path ) ) {

		note.add ( L"The output path could not be made." );

		return false;

	}

	baked.node = target.parts [ static_cast < size_t > ( pick ) ].node;
	assets::store_nm_part ( target_doc.blocks [ static_cast < size_t > ( block ) ].tree, baked );
	target_doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

	assets::nm_clip reloaded;

	if ( !assets::save_editable_doc ( target_doc, bytes ) || !disk::write_bytes ( path.text ( ), bytes ) || !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), reloaded ) || reloaded.parts.count ( ) <= pick || reloaded.parts [ static_cast < size_t > ( pick ) ].frames != source.frames ) {

		note.add ( L"The retargeted clip could not be written or does not reload." );

		return false;

	}

	note.add ( L"Retargeted " ).number ( map.mapped ).add ( L" of " ).number ( target_skeleton.bones.count ( ) ).add ( L" bones onto " ).add ( target_skeleton.id.get ( ) ).add ( L", " ).number ( source.frames ).add ( L" frames, written to " ).add ( path.text ( ) );

	return true;

}