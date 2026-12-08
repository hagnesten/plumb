#include "plugins/models/tools/blend/blend.h"
#include "plugins/models/tools/game_clips/game_clips.h"
#include "plugins/models/tools/save/save.h"
#include "plugins/shared/disk/disk.h"
#include "base/strings/strings.h"

void models::blend_game_path ( const wchar_t* source_path, base::writer& out ) {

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

	out.add ( L"_blend.vnmclip_c" );

}

bool models::editor::model_blend_clip ( const wchar_t* other_path, float weight, bool additive, const wchar_t* mask_bone, const wchar_t* folder, base::writer& note ) {

	services::archive_access* archive = archive_service ( );

	if ( !model_game_active || model_game_part < 0 || !archive || !other_path || !*other_path || !folder || !*folder ) {

		note.add ( L"Play a game clip first, then give the clip to blend in and a folder." );

		return false;

	}

	const assets::nm_clip_data& source = model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ];
	base::list < uint8_t > other_bytes;
	base::list < uint8_t > skeleton_bytes;
	assets::nm_clip other;
	assets::nm_skeleton skeleton;
	base::list < float > mask;

	if ( ( !disk::read_bytes_from_disk ( other_path, other_bytes ) && !read_archive_file ( *archive, other_path, other_bytes ) ) || !assets::load_nm_clip ( other_bytes.data ( ), static_cast < uint64_t > ( other_bytes.count ( ) ), other ) || other.parts.empty ( ) ) {

		note.add ( L"The clip to blend in could not be read." );

		return false;

	}

	if ( other.parts [ 0 ].tracks.count ( ) != source.tracks.count ( ) ) {

		note.add ( L"The two clips do not share a skeleton." );

		return false;

	}

	if ( mask_bone && *mask_bone && ( !read_archive_file ( *archive, source.skeleton.get ( ), skeleton_bytes ) || !assets::load_nm_skeleton ( skeleton_bytes.data ( ), static_cast < uint64_t > ( skeleton_bytes.count ( ) ), skeleton ) || !assets::subtree_mask ( skeleton, mask_bone, mask ) || mask.count ( ) != source.tracks.count ( ) ) ) {

		note.add ( L"No bone " ).add ( mask_bone ).add ( L" in the clip's skeleton." );

		return false;

	}

	assets::nm_clip_data made;

	if ( !assets::blend_parts ( source, other.parts [ 0 ], weight, mask, additive ? assets::blend_mode::ADDITIVE : assets::blend_mode::OVERRIDE, made ) ) {

		note.add ( L"The blend could not be built." );

		return false;

	}

	assets::editable_doc output = model_game_doc;
	int32_t block = assets::editable_doc_block ( output, "DATA" );
	base::writer game_path;
	base::writer path;
	base::list < uint8_t > bytes;
	assets::nm_clip reloaded;

	blend_game_path ( model_game_path.get ( ), game_path );

	if ( block < 0 || !model_output_path ( folder, game_path.text ( ), path ) ) {

		note.add ( L"The output path could not be made." );

		return false;

	}

	made.node = source.node;
	assets::store_nm_part ( output.blocks [ static_cast < size_t > ( block ) ].tree, made );
	output.blocks [ static_cast < size_t > ( block ) ].changed = true;

	if ( !assets::save_editable_doc ( output, bytes ) || !disk::write_bytes ( path.text ( ), bytes ) || !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), reloaded ) || reloaded.parts.empty ( ) || reloaded.parts [ 0 ].frames != source.frames ) {

		note.add ( L"The blended clip could not be written or does not reload." );

		return false;

	}

	note.add ( additive ? L"Added " : L"Blended " ).fixed ( weight, 2 ).add ( L" of " ).add ( other_path );

	if ( !mask.empty ( ) )
		note.add ( L" on " ).add ( mask_bone ).add ( L" and below" );

	note.add ( L", " ).number ( source.frames ).add ( L" frames, written to " ).add ( path.text ( ) );

	return true;

}