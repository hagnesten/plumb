#include "plugins/models/tools/graph/graph.h"
#include "plugins/models/tools/game_clips/game_clips.h"
#include "plugins/shared/disk/disk.h"
#include "base/strings/strings.h"

bool models::editor::model_open_graph ( const wchar_t* path ) {

	services::archive_access* archive = archive_service ( );
	base::list < uint8_t > bytes;
	assets::nm_graph loaded;

	if ( !archive || !path || !*path )
		return false;

	if ( !disk::read_bytes_from_disk ( path, bytes ) && !read_archive_file ( *archive, path, bytes ) )
		return false;

	if ( !assets::load_nm_graph ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), model_graph_doc ) )
		return false;

	model_graph = static_cast < assets::nm_graph&& > ( loaded );
	model_graph_children.clear ( );

	for ( int32_t slot : model_graph.referenced_slots ) {

		assets::nm_graph& child = model_graph_children.emplace ( );
		base::list < uint8_t > child_bytes;
		const wchar_t* child_path = slot >= 0 && slot < model_graph.resources.count ( ) ? model_graph.resources [ static_cast < size_t > ( slot ) ].get ( ) : nullptr;

		if ( child_path && read_archive_file ( *archive, child_path, child_bytes ) && !assets::load_nm_graph ( child_bytes.data ( ), static_cast < uint64_t > ( child_bytes.count ( ) ), child ) )
			child = assets::nm_graph ( );

	}

	model_graph_pick = -1;
	model_graph_fields_node = -1;
	model_graph_path = base::text ( path );
	model_graph_open = true;
	model_graph_clip = -1;
	assets::default_graph_values ( model_graph, model_graph_values );
	model_graph_values.referenced = &model_graph_children;

	for ( int32_t k = 0; k < graph_field_limit; k++ )
		set_field_text ( model_graph_fields [ k ], L"" );

	model_drive_graph ( );

	return true;

}

bool models::editor::model_set_graph_value ( const wchar_t* parameter, const wchar_t* value ) {

	if ( !model_graph_open || !parameter )
		return false;

	for ( int32_t p = 0; p < model_graph.parameters.count ( ); p++ ) {

		if ( !base::same_text ( model_graph.parameters [ static_cast < size_t > ( p ) ].get ( ), parameter ) )
			continue;

		const wchar_t* kind = model_graph.parameter_kinds [ static_cast < size_t > ( p ) ].get ( );
		double number = 0.0;

		if ( base::contains_folded ( kind, L"Bool" ) )
			number = value && ( base::same_text ( value, L"true" ) || base::same_text ( value, L"1" ) ) ? 1.0 : 0.0;
		else if ( value )
			base::parse_real ( value, number );

		model_graph_values.text [ static_cast < size_t > ( p ) ] = base::text ( value ? value : L"" );
		model_graph_values.numbers [ static_cast < size_t > ( p ) ] = number;

		if ( p < graph_field_limit )
			set_field_text ( model_graph_fields [ p ], value ? value : L"" );

		model_drive_graph ( );

		return true;

	}

	return false;

}

bool models::editor::model_drive_graph ( ) {

	if ( !model_graph_open )
		return false;

	int32_t clip = assets::evaluate_nm_graph ( model_graph, model_graph_values, model_graph_active );
	const wchar_t* clip_path = assets::graph_clip_path ( model_graph, model_graph_values, clip );

	redraw ( 2 );

	if ( clip == model_graph_clip && model_game_active )
		return true;

	model_graph_clip = clip;

	return clip_path && model_play_game_clip ( clip_path );

}