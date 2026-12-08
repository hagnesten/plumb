#include "plugins/models/core/core.h"
#include "plugins/models/tools/studio/studio.h"
#include "plugins/models/tools/body/body.h"
#include "plugins/models/tools/paint/paint.h"
#include "assets/gltf_anim/gltf_anim.h"
#include "plugins/models/harness/roundtrip/roundtrip.h"
#include "plugins/models/harness/edit_all/edit_all.h"
#include "plugins/models/harness/anim_roundtrip/anim_roundtrip.h"
#include "plugins/models/harness/mesh_all/mesh_all.h"
#include "plugins/models/harness/skin_all/skin_all.h"
#include "plugins/models/harness/graph_all/graph_all.h"
#include "plugins/models/harness/physics_all/physics_all.h"
#include "plugins/models/harness/meshopt_all/meshopt_all.h"
#include "plugins/models/harness/skeleton_all/skeleton_all.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/murmur/murmur.h"
#include "assets/meshopt/meshopt.h"
#include "assets/meshopt_encode/meshopt_encode.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "plugins/models/tools/weights/weights.h"
#include "plugins/models/harness/weights_all/weights_all.h"
#include "assets/weights/weights.h"
#include "plugins/models/harness/hull_all/hull_all.h"
#include "plugins/models/harness/joints_all/joints_all.h"
#include "plugins/models/harness/gltf_all/gltf_all.h"
#include "plugins/models/harness/keys_all/keys_all.h"
#include "plugins/models/harness/retarget_all/retarget_all.h"
#include "plugins/models/harness/vmdl_all/vmdl_all.h"
#include "plugins/models/harness/vpk_all/vpk_all.h"
#include "plugins/models/harness/subdivide_all/subdivide_all.h"
#include "assets/sculpt/sculpt.h"
#include "plugins/models/harness/sculpt_all/sculpt_all.h"
#include "plugins/models/harness/checks_all/checks_all.h"
#include "plugins/models/harness/geometry_all/geometry_all.h"
#include "plugins/models/harness/normals_all/normals_all.h"
#include "plugins/models/harness/brush_all/brush_all.h"
#include "plugins/models/harness/import_all/import_all.h"
#include "plugins/models/harness/dmx_all/dmx_all.h"
#include "plugins/models/harness/phys_mesh_all/phys_mesh_all.h"
#include "plugins/models/harness/companion_all/companion_all.h"
#include "plugins/models/harness/rig_presets_all/rig_presets_all.h"
#include "assets/mesh_ops/mesh_ops.h"
#include "assets/normals/normals.h"
#include "plugins/models/tools/autosave/autosave.h"
#include "plugins/models/harness/interchange_all/interchange_all.h"
#include "plugins/models/harness/presets_all/presets_all.h"
#include "plugins/models/harness/decimate_all/decimate_all.h"
#include "plugins/models/harness/aim_all/aim_all.h"
#include "plugins/models/harness/events_all/events_all.h"
#include "plugins/models/harness/blend_all/blend_all.h"
#include "plugins/models/harness/curves_all/curves_all.h"
#include "plugins/models/harness/graph_edit_all/graph_edit_all.h"
#include "plugins/models/harness/uv_all/uv_all.h"
#include "plugins/models/harness/anim_import_all/anim_import_all.h"
#include "plugins/models/tools/onion/onion.h"
#include "plugins/models/tools/curves/curves.h"
#include "assets/decimate/decimate.h"
#include "plugins/models/tools/save/save.h"
#include "plugins/models/views/inspector/inspector.h"
#include "plugins/models/tools/hitbox/hitbox.h"
#include "assets/nm_anim/nm_anim.h"
#include "assets/ik/ik.h"
#include "base/math/math.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "assets/kv3_text/kv3_text.h"

const plugin::about models::plugin_about = { L"models", L"Model Editor", L"Build and edit Source 2 models, characters, weapons and animations: meshes, materials, skeletons, weights, hitboxes, physics and animation graphs, saved as .vmdl and .vmdl_c.", L"1.0", L"Plumb", icons::PERSON };

const plugin::command_info models::plugin_commands [ plugin_command_count ] = {
	{ L"Model Editor: build and edit Source 2 models and animations", L"Ctrl+Alt+M", 'M', icons::PERSON, true }
};

const plugin::about& models::editor::describe ( ) const {

	return plugin_about;

}

void models::editor::attach ( plugin::host& owner_host ) {

	bind ( owner_host, "models" );

}

int32_t models::editor::command_count ( ) const {

	return plugin_command_count;

}

const plugin::command_info* models::editor::command ( int32_t index ) const {

	return index >= 0 && index < plugin_command_count ? &plugin_commands [ index ] : nullptr;

}

void models::editor::run ( int32_t ) {

	sync ( );

	if ( !binary_loaded ( ) )
		model_alone = true;

	owner->show ( *this );
	redraw ( 2 );

}

void models::editor::draw ( math::rect area ) {

	sync ( );
	draw_model_editor ( area );

}

bool models::editor::alone ( ) const {

	return model_alone && !binary_loaded ( );

}

bool models::editor::key ( uint32_t code ) {

	if ( !owner || !owner->shown ( *this ) || !model_open )
		return false;

	sync ( );

	if ( key_control && !key_alt && ( code == 'Z' || code == 'Y' ) && !owner->editing ( ) ) {

		if ( code == 'Z' && !key_shift )
			model_undo ( );
		else
			model_redo ( );

		return true;

	}

	return false;

}

bool models::editor::script ( const wchar_t* word, const wchar_t* rest ) {

	sync ( );

	if ( base::same_text ( word, L"modelopen" ) ) {

		services::archive_access* archive = archive_service ( );
		int32_t entry = archive && rest ? archive->find ( rest ) : -1;

		if ( entry >= 0 )
			open_model_entry ( entry );

		return true;

	}

	if ( base::same_text ( word, L"modelsave" ) ) {

		if ( rest && *rest )
			set_field_text ( model_save_folder, rest );

		model_save ( model_save_folder.text );

		return true;

	}

	if ( base::same_text ( word, L"modeleffect" ) ) {

		if ( rest && *rest )
			model_play_effect ( outline_pick, rest );
		else
			model_stop_effect ( );

		return true;

	}

	if ( base::same_text ( word, L"modelanim" ) ) {

		model_pick_animation ( rest && *rest ? model_clip_index ( rest ) : -1 );

		return true;

	}

	if ( base::same_text ( word, L"modelframe" ) && rest ) {

		double frame = 0.0;
		base::text clip_name;
		int32_t clip_frames = 0;
		float clip_fps = 30.0f;
		bool clip_loops = true;

		if ( model_current_clip ( clip_name, clip_frames, clip_fps, clip_loops ) && base::parse_real ( rest, frame ) ) {

			model_anim_playing = false;
			model_anim_time = frame / static_cast < double > ( clip_fps );
			advance_model_animation ( );

		}

		return true;

	}

	if ( base::same_text ( word, L"modelgameclip" ) ) {

		if ( rest && *rest )
			model_play_game_clip ( rest );
		else
			model_pick_animation ( -1 );

		return true;

	}

	if ( base::same_text ( word, L"modelmovephysics" ) && rest ) {

		plugin::words line = { rest };
		wchar_t parts [ 4 ] [ 32 ] = { };
		double values [ 4 ] = { 0.0, 0.0, 0.0, 1.0 };

		for ( int32_t k = 0; k < 4; k++ ) {

			line.next ( parts [ k ], 32 );

			if ( parts [ k ] [ 0 ] )
				base::parse_real ( parts [ k ], values [ k ] );

		}

		float offset [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };

		return model_transform_physics ( outline_pick, offset, static_cast < float > ( values [ 3 ] ) ) || true;

	}

	const wchar_t* skeleton_words [ 6 ] = { L"modelrenamebone", L"modeladdbone", L"modelreparent", L"modelremovebone", L"modelbindpose", L"modelattach" };

	for ( int32_t op = 0; op < 6; op++ ) {

		if ( !base::same_text ( word, skeleton_words [ op ] ) || !rest )
			continue;

		plugin::words line = { rest };
		wchar_t first [ 128 ] = { };
		wchar_t second [ 128 ] = { };
		wchar_t part [ 32 ] = { };
		float values [ 6 ] = { };
		int32_t given = 0;

		line.next ( first, 128 );

		if ( op != 3 && op != 4 )
			line.next ( second, 128 );

		if ( ( op == 1 || op == 2 ) && base::same_text ( second, L"-" ) )
			second [ 0 ] = 0;

		for ( ; given < 6; given++ ) {

			double value = 0.0;

			part [ 0 ] = 0;
			line.next ( part, 32 );

			if ( !part [ 0 ] || !base::parse_real ( part, value ) )
				break;

			values [ given ] = static_cast < float > ( value );

		}

		base::writer note;

		model_skeleton_edit ( op, first, second, values, given > 3 && given < 6 ? 3 : given, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( ( base::same_text ( word, L"modelexport" ) || base::same_text ( word, L"modelimport" ) ) && rest ) {

		base::writer note;

		if ( base::same_text ( word, L"modelexport" ) )
			model_export_file ( rest, note );
		else
			model_import_file ( rest, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( ( base::same_text ( word, L"modelcompanion" ) || base::same_text ( word, L"modelviewmodel" ) ) && rest ) {

		wchar_t parts [ 3 ] [ 400 ] = { };
		const wchar_t* at = rest;
		base::writer note;

		for ( int32_t k = 0; k < 3 && *at; k++ ) {

			int32_t n = 0;

			while ( *at == L' ' )
				at++;

			while ( *at && *at != L' ' && n < 399 )
				parts [ k ] [ n++ ] = *at++;

		}

		if ( base::same_text ( word, L"modelviewmodel" ) && ( base::same_text ( parts [ 0 ], L"fire" ) || base::same_text ( parts [ 0 ], L"reload" ) || base::same_text ( parts [ 0 ], L"draw" ) || base::same_text ( parts [ 0 ], L"inspect" ) || base::same_text ( parts [ 0 ], L"idle" ) ) )
			model_viewmodel_action ( parts [ 0 ], parts [ 1 ], note );
		else if ( base::same_text ( word, L"modelviewmodel" ) )
			model_viewmodel_pair ( parts [ 0 ], parts [ 1 ], note );
		else
			model_companion_op ( parts [ 0 ], parts [ 1 ], parts [ 2 ], note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelphysmesh" ) && rest ) {

		wchar_t parts [ 2 ] [ 32 ] = { };
		const wchar_t* at = rest;
		base::writer note;
		double row = -1.0;

		for ( int32_t k = 0; k < 2 && *at; k++ ) {

			int32_t n = 0;

			while ( *at == L' ' )
				at++;

			while ( *at && *at != L' ' && n < 31 )
				parts [ k ] [ n++ ] = *at++;

		}

		base::parse_real ( parts [ 0 ], row );
		model_physics_mesh ( static_cast < int32_t > ( row ), base::same_text ( parts [ 1 ], L"selection" ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelimportmesh" ) && rest ) {

		wchar_t parts [ 4 ] [ 400 ] = { };
		const wchar_t* at = rest;
		base::writer note;
		double mesh = 0.0;
		double call = 0.0;

		for ( int32_t k = 0; k < 4 && *at; k++ ) {

			int32_t n = 0;

			while ( *at == L' ' )
				at++;

			while ( *at && *at != L' ' && n < 399 )
				parts [ k ] [ n++ ] = *at++;

		}

		if ( parts [ 1 ] [ 0 ] )
			base::parse_real ( parts [ 1 ], mesh );

		if ( parts [ 2 ] [ 0 ] )
			base::parse_real ( parts [ 2 ], call );

		model_import_mesh ( parts [ 0 ], static_cast < int32_t > ( mesh ), static_cast < int32_t > ( call ), !base::same_text ( parts [ 3 ], L"noskeleton" ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelgeometry" ) && rest ) {

		wchar_t parts [ 3 ] [ 32 ] = { };
		const wchar_t* at = rest;
		base::writer note;
		double amount = 0.0;
		double depth = 1.0;

		for ( int32_t k = 0; k < 3 && *at; k++ ) {

			int32_t n = 0;

			while ( *at == L' ' )
				at++;

			while ( *at && *at != L' ' && n < 31 )
				parts [ k ] [ n++ ] = *at++;

		}

		amount = base::same_text ( parts [ 0 ], L"weld" ) ? 0.01 : base::same_text ( parts [ 0 ], L"inset" ) || base::same_text ( parts [ 0 ], L"bevel" ) ? 0.25 : base::same_text ( parts [ 0 ], L"mirror" ) ? 1.0 : 2.0;

		if ( parts [ 1 ] [ 0 ] )
			base::parse_real ( parts [ 1 ], amount );

		if ( parts [ 2 ] [ 0 ] )
			base::parse_real ( parts [ 2 ], depth );

		model_geometry_op ( parts [ 0 ], static_cast < float > ( amount ), static_cast < float > ( depth ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modeldiff" ) || base::same_text ( word, L"modelchecks" ) ) {

		base::writer report;
		const wchar_t* last = nullptr;

		if ( base::same_text ( word, L"modeldiff" ) )
			model_diff_report ( report );
		else
			model_check_report ( report );

		last = report.text ( );

		for ( const wchar_t* at = report.text ( ); *at; at++ )
			if ( *at == L'\n' )
				last = at + 1;

		model_save_note = base::text ( last );

		return true;

	}

	if ( base::same_text ( word, L"modelview" ) && rest ) {

		base::writer note;

		model_set_view ( rest, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modeldecimate" ) && rest ) {

		plugin::words line = { rest };
		wchar_t which [ 32 ] = { };
		wchar_t share [ 32 ] = { };
		double keep = 0.5;
		int64_t mesh = -1;
		base::writer note;

		line.next ( which, 32 );
		line.next ( share, 32 );

		if ( !base::same_text ( which, L"all" ) )
			base::parse_integer ( which, mesh );

		base::parse_real ( share, keep );
		model_decimate ( static_cast < int32_t > ( mesh ), static_cast < float > ( keep ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelsculptmode" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t fields [ 5 ] [ 32 ] = { };

		for ( int32_t k = 0; k < 5; k++ )
			line.next ( fields [ k ], 32 );

		model_sculpt_on = !base::same_text ( fields [ 0 ], L"off" );

		for ( int32_t k = 0; k < assets::sculpt_brush_count; k++ )
			if ( base::same_text ( fields [ 1 ], assets::sculpt_brush_names [ k ] ) )
				model_sculpt_brush = k;

		if ( fields [ 2 ] [ 0 ] )
			base::copy_text ( fields [ 2 ], model_sculpt_radius_field.text, 32 );

		model_sculpt_radius_field.length = base::text_length ( model_sculpt_radius_field.text );
		model_sculpt_radius_field.caret = model_sculpt_radius_field.length;
		model_sculpt_radius_field.anchor = model_sculpt_radius_field.length;

		if ( fields [ 3 ] [ 0 ] )
			base::copy_text ( fields [ 3 ], model_sculpt_strength_field.text, 32 );

		model_sculpt_strength_field.length = base::text_length ( model_sculpt_strength_field.text );
		model_sculpt_strength_field.caret = model_sculpt_strength_field.length;
		model_sculpt_strength_field.anchor = model_sculpt_strength_field.length;

		model_sculpt_mirror = fields [ 4 ] [ 0 ] == L'x' ? 0 : fields [ 4 ] [ 0 ] == L'y' ? 1 : fields [ 4 ] [ 0 ] == L'z' ? 2 : -1;
		model_save_note = base::text ( model_sculpt_on ? L"Sculpt mode on" : L"Sculpt mode off" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( word, L"modelsculpt" ) && rest ) {

		plugin::words line = { rest };
		wchar_t brush [ 32 ] = { };
		wchar_t fields [ 5 ] [ 32 ] = { };
		base::writer note;

		line.next ( brush, 32 );

		for ( int32_t k = 0; k < 5; k++ )
			line.next ( fields [ k ], 32 );

		double radius = 1.0;
		double strength = 0.5;
		int64_t mesh = 0;
		int64_t call = 0;

		base::parse_real ( fields [ 0 ], radius );
		base::parse_real ( fields [ 1 ], strength );
		base::parse_integer ( fields [ 3 ], mesh );
		base::parse_integer ( fields [ 4 ], call );
		model_sculpt ( static_cast < int32_t > ( mesh ), static_cast < int32_t > ( call ), brush, line.cursor, static_cast < float > ( radius ), static_cast < float > ( strength ), fields [ 2 ], L"", false, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelsubdivide" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t field [ 32 ] = { };
		int64_t values [ 3 ] = { 0, 0, 1 };
		base::writer note;

		for ( int32_t k = 0; k < 3; k++ ) {

			field [ 0 ] = 0;
			line.next ( field, 32 );

			if ( field [ 0 ] )
				base::parse_integer ( field, values [ k ] );

		}

		model_subdivide ( static_cast < int32_t > ( values [ 0 ] ), static_cast < int32_t > ( values [ 1 ] ), static_cast < int32_t > ( values [ 2 ] ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelnew" ) || base::same_text ( word, L"modelpreset" ) ) {

		wchar_t kind [ 64 ] = { };
		const wchar_t* at = rest ? rest : L"";
		int32_t length = 0;
		base::writer note;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && length < 63 )
			kind [ length++ ] = *at++;

		while ( *at == L' ' )
			at++;

		if ( base::same_text ( word, L"modelnew" ) )
			model_new_from_template ( kind, at, note );
		else
			model_preset ( kind, at, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelautosave" ) || base::same_text ( word, L"modelrestore" ) || ( base::same_text ( word, L"modelab" ) && rest ) ) {

		base::writer note;

		if ( base::same_text ( word, L"modelautosave" ) )
			model_autosave ( rest, note );
		else if ( base::same_text ( word, L"modelrestore" ) )
			model_restore ( rest, note );
		else
			model_ab_op ( rest, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelvpk" ) && rest ) {

		base::writer note;

		model_save_vpk ( rest, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelvmdl" ) && rest ) {

		base::writer note;

		model_export_vmdl ( rest, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelfork" ) && rest ) {

		base::writer note;

		model_fork ( rest, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelbrowse" ) ) {

		model_browsing = true;
		set_field_text ( model_browse_field, rest ? rest : L"" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( word, L"modelturntable" ) && rest ) {

		plugin::words line = { rest };
		wchar_t path [ 260 ] = { };
		wchar_t part [ 32 ] = { };
		double frames = 72.0;
		base::writer note;

		line.next ( path, 260 );
		line.next ( part, 32 );

		if ( part [ 0 ] )
			base::parse_real ( part, frames );

		model_turntable_begin ( path, static_cast < int32_t > ( frames ), base::ends_with_folded ( path, L".mp4" ), note );

		return true;

	}

	if ( base::same_text ( word, L"modelbody" ) && rest ) {

		plugin::words line = { rest };
		wchar_t spec [ 260 ] = { };
		wchar_t part [ 64 ] = { };
		int32_t mesh = 0;
		int32_t call = 0;
		bool only = false;
		float margin = 0.02f;
		base::writer note;

		line.next ( spec, 260 );

		while ( line.next ( part, 64 ) ) {

			wchar_t* split = part;

			while ( *split && *split != L'=' )
				split++;

			if ( !*split )
				continue;

			*split++ = 0;

			double value = 0.0;

			base::parse_real ( split, value );

			if ( base::same_text ( part, L"mesh" ) )
				mesh = static_cast < int32_t > ( value );
			else if ( base::same_text ( part, L"call" ) )
				call = static_cast < int32_t > ( value );
			else if ( base::same_text ( part, L"only" ) )
				only = value != 0.0 || base::same_text ( split, L"true" );
			else if ( base::same_text ( part, L"margin" ) )
				margin = static_cast < float > ( value );

		}

		model_body ( spec, mesh, call, only, margin, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelpaint" ) && rest ) {

		plugin::words line = { rest };
		wchar_t spec [ 260 ] = { };
		wchar_t part [ 64 ] = { };
		int32_t mesh = 0;
		int32_t call = 0;
		int32_t size = paint_default_size;
		bool fresh = false;
		base::writer note;

		line.next ( spec, 260 );

		while ( line.next ( part, 64 ) ) {

			wchar_t* split = part;

			while ( *split && *split != L'=' )
				split++;

			if ( !*split )
				continue;

			*split++ = 0;

			double value = 0.0;

			base::parse_real ( split, value );

			if ( base::same_text ( part, L"mesh" ) )
				mesh = static_cast < int32_t > ( value );
			else if ( base::same_text ( part, L"call" ) )
				call = static_cast < int32_t > ( value );
			else if ( base::same_text ( part, L"size" ) )
				size = static_cast < int32_t > ( value );
			else if ( base::same_text ( part, L"fresh" ) )
				fresh = value != 0.0 || base::same_text ( split, L"true" );

		}

		model_paint ( spec, mesh, call, size, fresh, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelrender" ) && rest ) {

		plugin::words line = { rest };
		wchar_t path [ 260 ] = { };
		wchar_t part [ 1024 ] = { };
		studio_request request;
		base::writer note;

		line.next ( path, 260 );

		while ( line.next ( part, 1024 ) ) {

			wchar_t* split = part;

			while ( *split && *split != L'=' )
				split++;

			if ( !*split )
				continue;

			*split++ = 0;

			double value = 0.0;
			bool number = base::parse_real ( split, value );
			int32_t whole = static_cast < int32_t > ( value );
			float real = static_cast < float > ( value );

			if ( base::same_text ( part, L"width" ) && number )
				request.width = whole;
			else if ( base::same_text ( part, L"height" ) && number )
				request.height = whole;
			else if ( base::same_text ( part, L"samples" ) && number )
				request.samples = whole;
			else if ( base::same_text ( part, L"bounces" ) && number )
				request.bounces = whole;
			else if ( base::same_text ( part, L"frames" ) && number )
				request.frames = whole;
			else if ( base::same_text ( part, L"first" ) && number )
				request.first_frame = whole;
			else if ( base::same_text ( part, L"step" ) && number )
				request.frame_step = whole;
			else if ( base::same_text ( part, L"yaw" ) && number )
				request.yaw = real;
			else if ( base::same_text ( part, L"pitch" ) && number )
				request.pitch = real;
			else if ( base::same_text ( part, L"zoom" ) && number )
				request.zoom = real;
			else if ( base::same_text ( part, L"turn" ) && number )
				request.turn = real;
			else if ( base::same_text ( part, L"field" ) && number )
				request.field = real;
			else if ( base::same_text ( part, L"exposure" ) && number )
				request.exposure = real;
			else if ( base::same_text ( part, L"focus" ) && number )
				request.focus = real;
			else if ( base::same_text ( part, L"theme" ) )
				request.light = base::same_text ( split, L"light" );
			else if ( base::same_text ( part, L"animate" ) )
				request.animate = base::same_text ( split, L"true" ) || base::same_text ( split, L"1" );
			else if ( base::same_text ( part, L"denoise" ) )
				request.denoise = !( base::same_text ( split, L"false" ) || base::same_text ( split, L"0" ) );
			else if ( base::same_text ( part, L"finishes" ) )
				request.finishes = base::text ( split );

		}

		model_render ( path, request, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelcamera" ) && rest ) {

		plugin::words line = { rest };
		wchar_t mode [ 32 ] = { };
		wchar_t part [ 32 ] = { };
		double fov = 68.0;

		line.next ( mode, 32 );
		line.next ( part, 32 );

		if ( part [ 0 ] )
			base::parse_real ( part, fov );

		bool viewmodel = base::same_text ( mode, L"viewmodel" );

		if ( viewmodel && model_viewmodel_camera )
			model_set_viewmodel_camera ( false, static_cast < float > ( fov ) );

		model_set_viewmodel_camera ( viewmodel, static_cast < float > ( fov ) );

		return true;

	}

	if ( base::same_text ( word, L"modelnewclip" ) && rest ) {

		plugin::words line = { rest };
		wchar_t part [ 32 ] = { };
		double frames = 0.0;
		double fps = 30.0;
		base::writer note;

		line.next ( part, 32 );
		base::parse_real ( part, frames );
		part [ 0 ] = 0;
		line.next ( part, 32 );

		if ( part [ 0 ] )
			base::parse_real ( part, fps );

		model_new_clip ( static_cast < int32_t > ( frames ), static_cast < float > ( fps ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelretarget" ) && rest ) {

		plugin::words line = { rest };
		wchar_t template_path [ 260 ] = { };
		wchar_t folder [ 260 ] = { };
		base::writer note;

		line.next ( template_path, 260 );
		line.next ( folder, 260 );
		model_retarget_clip ( template_path, folder, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelkey" ) && rest ) {

		plugin::words line = { rest };
		wchar_t bone [ 128 ] = { };
		wchar_t part [ 32 ] = { };
		double numbers [ 7 ] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
		base::writer note;

		line.next ( bone, 128 );

		for ( int32_t k = 0; k < 7; k++ ) {

			part [ 0 ] = 0;
			line.next ( part, 32 );

			if ( part [ 0 ] )
				base::parse_real ( part, numbers [ k ] );

		}

		const float degrees [ 3 ] = { static_cast < float > ( numbers [ 1 ] ), static_cast < float > ( numbers [ 2 ] ), static_cast < float > ( numbers [ 3 ] ) };

		const float shift [ 3 ] = { static_cast < float > ( numbers [ 4 ] ), static_cast < float > ( numbers [ 5 ] ), static_cast < float > ( numbers [ 6 ] ) };

		if ( base::same_text ( bone, L"clear" ) )
			model_clear_keys ( -1, -1, note );
		else
			model_set_key ( model_bone_index ( bone ), static_cast < int32_t > ( numbers [ 0 ] ), degrees, shift, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelragdoll" ) ) {

		double seconds = 2.0;
		base::writer note;

		if ( rest && *rest )
			base::parse_real ( rest, seconds );

		model_ragdoll ( static_cast < float > ( seconds ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modeljoint" ) && rest ) {

		plugin::words line = { rest };
		wchar_t op [ 32 ] = { };
		float values [ 3 ] = { };
		double numbers [ 3 ] = { -1.0, -1.0, -1.0 };
		base::writer note;

		line.next ( op, 32 );

		for ( int32_t k = 0; k < 3; k++ ) {

			wchar_t part [ 32 ] = { };

			line.next ( part, 32 );

			if ( part [ 0 ] )
				base::parse_real ( part, numbers [ k ] );

		}

		if ( base::same_text ( op, L"limits" ) ) {

			wchar_t part [ 32 ] = { };
			double twist_max = 30.0;

			line.next ( part, 32 );

			if ( part [ 0 ] )
				base::parse_real ( part, twist_max );

			values [ 0 ] = static_cast < float > ( numbers [ 1 ] / 57.2957795 );
			values [ 1 ] = static_cast < float > ( numbers [ 2 ] / 57.2957795 );
			values [ 2 ] = static_cast < float > ( twist_max / 57.2957795 );

		}

		bool adding = base::same_text ( op, L"add" );

		model_joint_edit ( op, static_cast < int32_t > ( numbers [ 0 ] ), adding ? static_cast < int32_t > ( numbers [ 0 ] ) : -1, adding ? static_cast < int32_t > ( numbers [ 1 ] ) : -1, values, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelhull" ) ) {

		base::writer note;

		model_hull_edit ( outline_pick, rest && base::same_text ( rest, L"selection" ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelweights" ) && rest ) {

		plugin::words line = { rest };
		wchar_t op_text [ 32 ] = { };
		wchar_t bone_text [ 128 ] = { };
		wchar_t number [ 32 ] = { };
		double amount = 0.25;
		int32_t op = -1;

		line.next ( op_text, 32 );

		for ( int32_t k = 0; k < 8; k++ )
			if ( base::same_text ( op_text, models::weight_op_names [ k ] ) )
				op = k;

		if ( op <= 2 || op == 7 )
			line.next ( bone_text, 128 );

		if ( op <= 2 ) {

			line.next ( number, 32 );

			if ( number [ 0 ] )
				base::parse_real ( number, amount );

		}

		base::writer note;
		int32_t source = 0;

		if ( op == 7 && bone_text [ 0 ] ) {

			double mesh_number = 0.0;

			base::parse_real ( bone_text, mesh_number );
			source = static_cast < int32_t > ( mesh_number );

		}

		if ( op >= 0 )
			model_weight_op ( op, op <= 2 ? model_bone_index ( bone_text ) : -1, static_cast < float > ( amount ), source, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelbuffers" ) ) {

		base::writer report;

		model_buffer_report ( report );

		const wchar_t* last = report.text ( );

		for ( const wchar_t* at = report.text ( ); *at; at++ )
			if ( *at == L'\n' )
				last = at + 1;

		model_save_note = base::text ( last );

		return true;

	}

	if ( base::same_text ( word, L"modelmove" ) && rest ) {

		plugin::words line = { rest };
		wchar_t parts [ 5 ] [ 32 ] = { };
		double values [ 5 ] = { 0.0, 0.0, 0.0, 0.0, 1.0 };

		for ( int32_t k = 0; k < 5; k++ ) {

			line.next ( parts [ k ], 32 );

			if ( parts [ k ] [ 0 ] )
				base::parse_real ( parts [ k ], values [ k ] );

		}

		float offset [ 3 ] = { static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ), static_cast < float > ( values [ 3 ] ) };

		model_transform_mesh ( static_cast < int32_t > ( values [ 0 ] ), offset, static_cast < float > ( values [ 4 ] ) );

		return true;

	}

	if ( base::same_text ( word, L"modelselect" ) && rest ) {

		plugin::words line = { rest };
		wchar_t rule [ 32 ] = { };
		wchar_t number [ 32 ] = { };
		double value = 0.0;

		line.next ( rule, 32 );
		line.next ( number, 32 );
		base::parse_real ( number, value );

		if ( base::same_text ( rule, L"clear" ) ) {

			model_selection.clear ( );
			redraw ( 2 );

		} else
			model_select_rule ( rule, value, base::same_text ( rule, L"grow" ) );

		return true;

	}

	if ( ( base::same_text ( word, L"modelik" ) || base::same_text ( word, L"modellookat" ) ) && rest ) {

		plugin::words line = { rest };
		wchar_t bone [ 128 ] = { };
		wchar_t parts [ 3 ] [ 32 ] = { };
		double values [ 3 ] = { };

		line.next ( bone, 128 );

		for ( int32_t k = 0; k < 3; k++ ) {

			line.next ( parts [ k ], 32 );
			base::parse_real ( parts [ k ], values [ k ] );

		}

		float source [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };
		float view [ 3 ] = { };

		source_to_view ( source, view );

		return model_solve_ik ( model_bone_index ( bone ), view, base::same_text ( word, L"modellookat" ) ) || true;

	}

	if ( base::same_text ( word, L"modelclipfile" ) && rest ) {

		plugin::words line = { rest };
		wchar_t op [ 32 ] = { };
		wchar_t path [ 260 ] = { };
		wchar_t folder [ 260 ] = { };
		base::writer note;

		line.next ( op, 32 );
		line.next ( path, 260 );
		line.next ( folder, 260 );
		model_clip_file ( op, path, folder, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modeluv" ) && rest ) {

		plugin::words line = { rest };
		wchar_t op [ 32 ] = { };
		wchar_t parts [ 3 ] [ 32 ] = { };
		int64_t mesh = 0;
		int64_t call = 0;
		double margin = 0.02;
		base::writer note;

		line.next ( op, 32 );

		for ( int32_t k = 0; k < 3; k++ )
			line.next ( parts [ k ], 32 );

		base::parse_integer ( parts [ 0 ], mesh );
		base::parse_integer ( parts [ 1 ], call );

		if ( parts [ 2 ] [ 0 ] )
			base::parse_real ( parts [ 2 ], margin );

		if ( base::same_text ( op, L"off" ) )
			model_uv_mesh = -1;
		else if ( base::same_text ( op, L"unwrap" ) )
			model_unwrap ( static_cast < int32_t > ( mesh ), static_cast < int32_t > ( call ), static_cast < float > ( margin ), note );
		else {

			model_uv_mesh = static_cast < int32_t > ( mesh );
			model_uv_call = static_cast < int32_t > ( call );
			model_uv_revision = -1;

		}

		model_save_note = base::text ( note.text ( ) );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( word, L"modelgraphedit" ) && rest ) {

		plugin::words line = { rest };
		wchar_t op [ 32 ] = { };
		wchar_t first [ 128 ] = { };
		wchar_t second [ 260 ] = { };
		wchar_t third [ 260 ] = { };
		base::writer note;
		int64_t number = -1;

		line.next ( op, 32 );
		line.next ( first, 128 );
		line.next ( second, 260 );
		line.next ( third, 260 );
		base::parse_integer ( first, number );

		if ( base::same_text ( op, L"pick" ) ) {

			model_graph_pick = base::same_text ( first, L"clip" ) ? model_graph_clip : static_cast < int32_t > ( number );
			model_graph_fields_node = -1;
			redraw ( 2 );

		}
		else if ( base::same_text ( op, L"set" ) )
			model_graph_set_field ( static_cast < int32_t > ( number ), second, third, note );
		else if ( base::same_text ( op, L"resource" ) )
			model_graph_set_resource ( static_cast < int32_t > ( number ), second, note );
		else if ( base::same_text ( op, L"save" ) )
			model_save_graph ( first, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelcurve" ) && rest ) {

		plugin::words line = { rest };
		wchar_t bone [ 128 ] = { };
		wchar_t parts [ 3 ] [ 32 ] = { };
		base::writer note;

		line.next ( bone, 128 );

		for ( int32_t k = 0; k < 3; k++ )
			line.next ( parts [ k ], 32 );

		if ( base::same_text ( bone, L"off" ) )
			model_curve_bone = -1;
		else if ( parts [ 0 ] [ 0 ] ) {

			int64_t frame = 0;
			int64_t channel = 0;
			double degrees = 0.0;

			base::parse_integer ( parts [ 0 ], frame );
			base::parse_integer ( parts [ 1 ], channel );
			base::parse_real ( parts [ 2 ], degrees );
			model_curve_bone = model_bone_index ( bone );
			model_set_curve ( model_curve_bone, static_cast < int32_t > ( frame ), static_cast < int32_t > ( channel ), static_cast < float > ( degrees ), note );

		}
		else {

			model_curve_bone = model_bone_index ( bone );
			note.add ( model_curve_bone >= 0 ? L"Curves of " : L"No bone " ).add ( bone );

		}

		model_save_note = base::text ( note.text ( ) );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( word, L"modelonion" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t step_text [ 32 ] = { };
		wchar_t count_text [ 32 ] = { };
		int64_t step = 0;
		int64_t count = model_onion_count;
		base::writer note;

		line.next ( step_text, 32 );
		line.next ( count_text, 32 );
		base::parse_integer ( step_text, step );

		if ( count_text [ 0 ] )
			base::parse_integer ( count_text, count );

		model_set_onion ( static_cast < int32_t > ( step ), static_cast < int32_t > ( count ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelblend" ) && rest ) {

		plugin::words line = { rest };
		wchar_t path [ 260 ] = { };
		wchar_t weight_text [ 32 ] = { };
		wchar_t mode [ 32 ] = { };
		wchar_t mask [ 128 ] = { };
		wchar_t folder [ 260 ] = { };
		double weight = 0.5;
		base::writer note;

		line.next ( path, 260 );
		line.next ( weight_text, 32 );
		line.next ( mode, 32 );
		line.next ( mask, 128 );
		line.next ( folder, 260 );
		base::parse_real ( weight_text, weight );
		model_blend_clip ( path, static_cast < float > ( weight ), base::same_text ( mode, L"additive" ), base::same_text ( mask, L"-" ) ? nullptr : mask, folder, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelrootmotion" ) || base::same_text ( word, L"modelevent" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t parts [ 4 ] [ 64 ] = { };
		double values [ 3 ] = { };
		base::writer note;

		line.next ( op, 32 );

		for ( int32_t k = 0; k < 4; k++ )
			line.next ( parts [ k ], 64 );

		if ( base::same_text ( word, L"modelrootmotion" ) ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				values [ k ] = base::same_text ( op, L"scale" ) ? 1.0 : 0.0;

				if ( parts [ k ] [ 0 ] )
					base::parse_real ( parts [ k ], values [ k ] );

			}

			float factors [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };

			model_root_motion ( op [ 0 ] ? op : L"report", factors, note );

		}
		else {

			int64_t index = -1;
			double start = 0.0;
			double duration = 0.0;
			bool adding = base::same_text ( op, L"add" );

			if ( !adding )
				base::parse_integer ( parts [ 0 ], index );

			base::parse_real ( parts [ 1 ], start );
			base::parse_real ( parts [ 2 ], duration );
			model_clip_events ( op [ 0 ] ? op : L"list", static_cast < int32_t > ( index ), adding ? parts [ 0 ] : nullptr, static_cast < float > ( start ), static_cast < float > ( duration ), note );

		}

		const wchar_t* last = note.text ( );

		for ( const wchar_t* at = note.text ( ); *at; at++ )
			if ( *at == L'\n' )
				last = at + 1;

		model_save_note = base::text ( last );

		return true;

	}

	if ( base::same_text ( word, L"modelaim" ) && rest ) {

		plugin::words line = { rest };
		wchar_t bone [ 128 ] = { };
		wchar_t chain_text [ 32 ] = { };
		wchar_t parts [ 3 ] [ 32 ] = { };
		wchar_t attachment [ 128 ] = { };
		double values [ 3 ] = { };
		int64_t chain = 3;
		base::writer note;

		line.next ( bone, 128 );
		line.next ( chain_text, 32 );
		base::parse_integer ( chain_text, chain );

		for ( int32_t k = 0; k < 3; k++ ) {

			line.next ( parts [ k ], 32 );
			base::parse_real ( parts [ k ], values [ k ] );

		}

		line.next ( attachment, 128 );

		float source [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };
		float view [ 3 ] = { };

		source_to_view ( source, view );
		model_solve_aim ( model_bone_index ( bone ), static_cast < int32_t > ( chain ), attachment, view, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelcliprotate" ) && rest ) {

		plugin::words line = { rest };
		wchar_t bone [ 128 ] = { };
		wchar_t parts [ 4 ] [ 32 ] = { };
		double values [ 4 ] = { };

		line.next ( bone, 128 );

		for ( int32_t k = 0; k < 4; k++ ) {

			line.next ( parts [ k ], 32 );
			base::parse_real ( parts [ k ], values [ k ] );

		}

		float axis [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };

		return model_rotate_clip_bone ( model_bone_index ( bone ), axis, static_cast < float > ( values [ 3 ] ) ) || true;

	}

	if ( base::same_text ( word, L"modelclipsave" ) && rest ) {

		base::writer note;

		model_save_clip ( rest, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelgraph" ) && rest )
		return model_open_graph ( rest ) || true;

	if ( base::same_text ( word, L"modelgraphset" ) && rest ) {

		plugin::words line = { rest };
		wchar_t name [ 128 ] = { };

		line.next ( name, 128 );

		while ( line.cursor && *line.cursor == L' ' )
			line.cursor++;

		return model_set_graph_value ( name, line.cursor ? line.cursor : L"" ) || true;

	}

	if ( base::same_text ( word, L"modelbind" ) && rest )
		return model_bind_selection ( model_bone_index ( rest ) ) >= 0;

	if ( base::same_text ( word, L"modeldeletefaces" ) )
		return model_delete_faces ( ) >= 0;

	if ( base::same_text ( word, L"modelmovesel" ) && rest ) {

		plugin::words line = { rest };
		wchar_t parts [ 4 ] [ 32 ] = { };
		double values [ 4 ] = { 0.0, 0.0, 0.0, 1.0 };

		for ( int32_t k = 0; k < 4; k++ ) {

			line.next ( parts [ k ], 32 );

			if ( parts [ k ] [ 0 ] )
				base::parse_real ( parts [ k ], values [ k ] );

		}

		float offset [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };

		model_move_selection ( offset, static_cast < float > ( values [ 3 ] ) );

		return true;

	}

	if ( base::same_text ( word, L"modelfit" ) )
		return model_fit_hitbox ( outline_pick ) || true;

	if ( base::same_text ( word, L"modelundo" ) )
		return model_undo ( ) || true;

	if ( base::same_text ( word, L"modelredo" ) )
		return model_redo ( ) || true;

	if ( base::same_text ( word, L"modelset" ) && rest && outline_pick >= 0 && outline_pick < model_outline.count ( ) ) {

		plugin::words line = { rest };
		wchar_t key_name [ 128 ] = { };
		const assets::outline_item& picked = model_outline [ static_cast < size_t > ( outline_pick ) ];

		line.next ( key_name, 128 );

		while ( line.cursor && *line.cursor == L' ' )
			line.cursor++;

		if ( picked.block >= 0 && picked.node >= 0 ) {

			const assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( picked.block ) ].tree;
			int32_t found = -1;
			base::list < int32_t > stack;

			stack.push ( picked.node );

			while ( !stack.empty ( ) && found < 0 ) {

				int32_t at = stack [ static_cast < size_t > ( stack.count ( ) - 1 ) ];

				stack.pop ( );

				if ( tree.items [ static_cast < size_t > ( at ) ].keyed && base::same_text ( tree.items [ static_cast < size_t > ( at ) ].key.get ( ), key_name ) )
					found = at;

				for ( int32_t child : tree.items [ static_cast < size_t > ( at ) ].children )
					stack.push ( child );

			}

			if ( found >= 0 )
				model_set_value ( picked.block, found, line.cursor ? line.cursor : L"", base::writer ( ).add ( L"Set " ).add ( key_name ).text ( ) );

		}

		return true;

	}

	if ( base::same_text ( word, L"modelpick" ) ) {

		const wchar_t* kinds [ ] = { L"group", L"mesh", L"material", L"body", L"lod", L"bone", L"attachment", L"hitboxset", L"hitbox", L"physics", L"animation", L"sequence" };
		int32_t wanted = -1;
		const wchar_t* name_part = rest;

		for ( int32_t k = 0; rest && k < static_cast < int32_t > ( sizeof ( kinds ) / sizeof ( kinds [ 0 ] ) ); k++ ) {

			int32_t length = base::text_length ( kinds [ k ] );

			if ( base::starts_with ( rest, base::text_length ( rest ), kinds [ k ] ) && rest [ length ] == L':' ) {

				wanted = k;
				name_part = rest + length + 1;

			}

		}

		for ( int32_t r = 0; name_part && r < model_outline.count ( ); r++ ) {

			if ( model_outline [ static_cast < size_t > ( r ) ].kind != assets::outline_kind::GROUP && ( wanted < 0 || static_cast < int32_t > ( model_outline [ static_cast < size_t > ( r ) ].kind ) == wanted ) && base::same_text ( model_outline [ static_cast < size_t > ( r ) ].name.get ( ), name_part ) ) {

				outline_pick = r;
				break;

			}

		}

		return true;

	}

	return false;

}

int32_t models::editor::self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"models fail " ).add ( what ).add ( L"\n" );

	};

	wchar_t name [ 5 ] = { };

	assets::fourcc_text ( 0x41544144u, name );
	verify ( name [ 0 ] == L'D' && name [ 3 ] == L'A' && name [ 4 ] == 0, L"block names read as four letters" );

	{

		bool packed_ok = true;
		bool pair_ok = true;
		float worst = 0.0f;

		for ( int32_t i = 0; i < 400; i++ ) {

			float a = static_cast < float > ( i ) * 0.7853981f * 0.37f;
			float b = static_cast < float > ( i ) * 0.1234567f;
			float s1 = 0.0f;
			float c1 = 1.0f;
			float s2 = 0.0f;
			float c2 = 1.0f;

			math::sin_cos ( a, s1, c1 );
			math::sin_cos ( b * 3.0f - 1.5f, s2, c2 );

			float normal [ 3 ] = { c1 * c2, s1 * c2, s2 };
			float first [ 3 ] = { };
			float second [ 3 ] = { };
			float tangent [ 3 ] = { };
			float out_normal [ 3 ] = { };
			float out_tangent [ 3 ] = { };
			float out_sign = 1.0f;

			assets::tangent_basis ( normal, first, second );

			for ( int32_t k = 0; k < 3; k++ )
				tangent [ k ] = first [ k ] * 0.6f + second [ k ] * 0.8f;

			assets::decode_packed_frame ( assets::encode_packed_frame ( normal, tangent, i & 1 ? -1.0f : 1.0f ), out_normal, out_tangent, out_sign );

			float dot = normal [ 0 ] * out_normal [ 0 ] + normal [ 1 ] * out_normal [ 1 ] + normal [ 2 ] * out_normal [ 2 ];
			float tangent_dot = tangent [ 0 ] * out_tangent [ 0 ] + tangent [ 1 ] * out_tangent [ 1 ] + tangent [ 2 ] * out_tangent [ 2 ];

			worst = base::max ( worst, 1.0f - dot );
			packed_ok = packed_ok && dot > 0.99999f - 0.00005f && tangent_dot > 0.999f && out_sign == ( i & 1 ? -1.0f : 1.0f );

			uint8_t pair [ 2 ] = { 128, 200 };
			float back [ 3 ] = { };

			assets::encode_compressed_pair ( normal, pair [ 0 ], pair [ 1 ] );
			assets::decode_compressed_pair ( pair [ 0 ], pair [ 1 ], back );
			pair_ok = pair_ok && normal [ 0 ] * back [ 0 ] + normal [ 1 ] * back [ 1 ] + normal [ 2 ] * back [ 2 ] > 0.998f && pair [ 1 ] >= 128 && assets::compressed_pair_canonical ( pair [ 0 ], pair [ 1 ] );

		}

		verify ( packed_ok, L"packed 32-bit normals and tangents survive an encode and decode" );
		verify ( pair_ok, L"8-bit compressed normals survive an encode and decode and keep the tangent sign" );

		uint32_t stored = 0x0006EB03u;
		float n1 [ 3 ] = { };
		float t1 [ 3 ] = { };
		float n2 [ 3 ] = { };
		float t2 [ 3 ] = { };
		float sign1 = 1.0f;
		float sign2 = 1.0f;

		assets::decode_packed_frame ( stored, n1, t1, sign1 );
		assets::decode_packed_frame ( assets::encode_packed_frame ( n1, t1, sign1 ), n2, t2, sign2 );
		verify ( math::abs ( n1 [ 0 ] - n2 [ 0 ] ) + math::abs ( n1 [ 1 ] - n2 [ 1 ] ) + math::abs ( n1 [ 2 ] - n2 [ 2 ] ) < 1e-4f && sign1 == sign2, L"a packed normal on the octahedron's fold encodes back to the same normal" );

	}

	{

		assets::topology_mesh cube;
		const float corners [ 24 ] = { 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1 };
		const uint32_t faces [ 36 ] = { 0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 1, 2, 6, 1, 6, 5, 2, 3, 7, 2, 7, 6, 3, 0, 4, 3, 4, 7 };
		base::list < uint8_t > top;
		base::list < uint8_t > two;
		base::list < uint8_t > all_vertices;
		assets::topology_edit edit;
		base::text problem;

		for ( float value : corners )
			cube.positions.push ( value );

		for ( uint32_t value : faces )
			cube.triangles.push ( value );

		cube.vertex_count = 8;

		for ( int32_t f = 0; f < 12; f++ ) {

			top.push ( f == 2 || f == 3 ? 1 : 0 );
			two.push ( f == 0 || f == 2 ? 1 : 0 );

		}

		verify ( assets::outward_sign ( cube ) > 0.0f, L"cube faces point outward" );
		verify ( assets::extrude_faces ( cube, top, 2.0f, 0.0f, true, edit ) == 2 + 8 && edit.sources.count ( ) == 4 && edit.triangles.count ( ) == 36 + 24, L"extruding the cube top adds four vertices and eight wall triangles" );

		bool raised = edit.positions.count ( ) == 12;

		for ( int32_t k = 0; raised && k < 4; k++ )
			raised = edit.positions [ static_cast < size_t > ( k * 3 + 2 ) ] == 3.0f;

		verify ( raised, L"the extruded top sits two units above the cube" );
		verify ( assets::extrude_faces ( cube, top, 0.0f, 1.0f, true, edit ) > 0 && edit.positions.count ( ) == 12 && math::abs ( edit.positions [ 0 ] - 0.5f ) < 1e-5f && math::abs ( edit.positions [ 1 ] - 0.5f ) < 1e-5f, L"a full inset pulls the top's corners to its center" );
		verify ( assets::extrude_faces ( cube, top, 0.0f, 0.0f, false, edit ) == 2 && edit.triangles.count ( ) == 36 && edit.sources.count ( ) == 4, L"split detaches the top onto four new vertices" );
		verify ( assets::mirror_faces ( cube, 0, edit ) == 12 && edit.sources.count ( ) == 8 && edit.positions [ 3 ] == -1.0f && edit.triangles.count ( ) == 72, L"mirror copies the cube across x" );
		verify ( assets::flip_faces ( cube, top, edit ) == 2 && edit.triangles [ 7 ] == 6 && edit.triangles [ 8 ] == 5, L"flip reverses the top's winding" );

		all_vertices.fill ( 8, 0 );
		all_vertices [ 4 ] = 1;
		all_vertices [ 5 ] = 1;
		verify ( assets::weld_vertices ( cube, all_vertices, 1.5f, edit ) == 1 && edit.triangles.count ( ) < 36, L"welding two top corners drops the triangles between them" );
		verify ( assets::bridge_faces ( cube, two, edit, problem ) == 6 && edit.triangles.count ( ) == 30 + 18, L"bridging the bottom and top joins them with six triangles" );

	}

	assets::editable_doc saved_model = model;
	doc_history::history saved_steps = model_steps;
	int32_t root = -1;

	model = assets::editable_doc ( );
	model_steps.clear ( );

	assets::editable_block& block = model.blocks.emplace ( );

	block.fourcc = 0x41544144u;
	block.structured = true;
	block.tree.items.emplace ( ).kind = assets::kv3_kind::OBJECT;
	block.tree.items [ 0 ].id = block.tree.next_id++;
	root = 0;
	block.tree.root = root;

	int32_t name_item = assets::tree_add ( block.tree, root, -1, assets::kv3_kind::STRING, L"m_name" );
	int32_t mass_item = assets::tree_add ( block.tree, root, -1, assets::kv3_kind::REAL, L"m_flMass" );
	int32_t flag_item = assets::tree_add ( block.tree, root, -1, assets::kv3_kind::BOOLEAN, L"m_bFlag" );

	assets::tree_set_string ( block.tree, name_item, L"test.vmdl" );
	assets::tree_set_number ( block.tree, mass_item, 2.0 );

	base::list < char > original;
	base::list < char > edited;
	base::list < char > undone;
	base::list < char > redone;

	assets::kv3_write_text ( model.blocks [ 0 ].tree, original );

	bool set_ok = model_set_value ( 0, mass_item, L"3*4", L"Set mass" ) && model_set_value ( 0, name_item, L"renamed.vmdl", L"Rename" ) && model_set_value ( 0, flag_item, L"true", L"Flag" );

	assets::kv3_write_text ( model.blocks [ 0 ].tree, edited );

	bool value_ok = model.blocks [ 0 ].tree.items [ static_cast < size_t > ( mass_item ) ].real == 12.0 && base::same_text ( model.blocks [ 0 ].tree.items [ static_cast < size_t > ( name_item ) ].text.get ( ), L"renamed.vmdl" );
	bool rejected = !model_set_value ( 0, mass_item, L"2*", L"Broken" );

	while ( model_undo ( ) ) { }

	assets::kv3_write_text ( model.blocks [ 0 ].tree, undone );

	while ( model_redo ( ) ) { }

	assets::kv3_write_text ( model.blocks [ 0 ].tree, redone );

	auto same = [ ] ( const base::list < char >& a, const base::list < char >& b ) {

		if ( a.count ( ) != b.count ( ) )
			return false;

		for ( int32_t k = 0; k < a.count ( ); k++ )
			if ( a [ static_cast < size_t > ( k ) ] != b [ static_cast < size_t > ( k ) ] )
				return false;

		return true;

	};

	verify ( set_ok && value_ok && rejected && model_steps.steps.count ( ) == 3, L"fields take typed values and sums, broken input is refused, and each edit is one history step" );
	verify ( same ( original, undone ) && same ( edited, redone ), L"undoing every edit restores the model exactly and redoing restores the edits exactly" );

	base::writer negative;

	model_set_value ( 0, mass_item, L"-2.5", L"Minus" );
	kv3_value_text ( model.blocks [ 0 ].tree, mass_item, negative );
	verify ( base::same_text ( negative.text ( ), L"-2.500" ) && model_set_value ( 0, mass_item, negative.text ( ), L"Again" ) && model.blocks [ 0 ].tree.items [ static_cast < size_t > ( mass_item ) ].real == -2.5, L"negative values show with a plain minus and type back unchanged" );

	bool saved_open = model_open;
	base::list < char > a_text;
	base::list < char > b_text;
	base::list < char > shown;
	base::writer ab_note;

	model_open = true;
	assets::kv3_write_text ( model.blocks [ 0 ].tree, a_text );

	int32_t a_steps = model_steps.steps.count ( );
	bool marked = model_ab_op ( L"mark", ab_note );

	model_set_value ( 0, mass_item, L"99", L"After mark" );
	assets::kv3_write_text ( model.blocks [ 0 ].tree, b_text );

	bool swapped = model_ab_op ( L"swap", ab_note );

	assets::kv3_write_text ( model.blocks [ 0 ].tree, shown );

	bool shows_mark = swapped && model_ab_showing && same ( shown, a_text ) && model_steps.steps.count ( ) == a_steps;
	bool back_again = model_ab_op ( L"swap", ab_note );

	shown.clear ( );
	assets::kv3_write_text ( model.blocks [ 0 ].tree, shown );

	bool shows_edit = back_again && !model_ab_showing && same ( shown, b_text ) && model_steps.steps.count ( ) == a_steps + 1 && model_undo ( );

	model_ab_op ( L"clear", ab_note );
	verify ( marked && shows_mark && shows_edit && !model_ab_set && !model_ab_op ( L"swap", ab_note ), L"A/B marks a state, swaps to it and back exactly, each side keeps its own undo history, and swapping needs a mark" );

	base::writer side;
	base::writer refused;

	autosave_note_path ( L"C:\\a.b\\model-autosave.vmdl_c", side );
	verify ( base::same_text ( side.text ( ), L"C:\\a.b\\model-autosave.txt" ) && !model_autosave_file ( refused ) && !model_autosave ( nullptr, refused ), L"autosave keeps the game path in a .txt beside the file and never writes user settings in headless runs" );

	base::list < uint8_t > shared;
	assets::editable_doc shared_doc;

	model.path = base::text ( L"models/test/edited.vmdl_c" );
	model_set_value ( 0, mass_item, L"7", L"Shared" );

	bool shared_ok = edited_model ( L"Models/Test/Edited.vmdl", shared ) && assets::load_editable_doc ( shared.data ( ), static_cast < uint64_t > ( shared.count ( ) ), shared_doc ) && shared_doc.blocks.count ( ) == model.blocks.count ( );

	base::list < uint8_t > through_archive;
	services::archive_access* particle_source = archive_service ( );
	bool archive_ok = particle_source && particle_source->read_bytes ( L"models/test/edited.vmdl_c", through_archive ) && through_archive.count ( ) == shared.count ( );

	for ( size_t i = 0; archive_ok && i < shared.count ( ); i++ )
		archive_ok = through_archive [ i ] == shared [ i ];

	shared.clear ( );
	verify ( shared_ok && !edited_model ( L"models/test/other.vmdl", shared ), L"the edited model is handed to other tools at its game path, with or without _c, and no other path" );
	verify ( archive_ok, L"the archive service the Particle Editor and VPK Browser read models through returns the edited model's bytes at its game path" );

	model_open = saved_open;
	model = saved_model;
	model_steps = saved_steps;

	float turned [ 16 ] = { 0, 0, -2, 0, 0, 2, 0, 0, 2, 0, 0, 0, 5, -3, 7, 1 };
	float undone_matrix [ 16 ] = { };
	float point [ 3 ] = { 1.5f, -2.0f, 4.0f };
	float moved [ 3 ] = { };
	float back [ 3 ] = { };

	bool inverted = invert_affine ( turned, undone_matrix );

	stage::transform_point ( turned, point, moved );
	stage::transform_point ( undone_matrix, moved, back );
	verify ( inverted && math::abs ( back [ 0 ] - point [ 0 ] ) < 1e-4f && math::abs ( back [ 1 ] - point [ 1 ] ) < 1e-4f && math::abs ( back [ 2 ] - point [ 2 ] ) < 1e-4f, L"bone matrices invert exactly, so vertices map back into bone space" );

	float low [ 3 ] = { -1.0f, -1.0f, 0.0f };
	float high [ 3 ] = { 1.0f, 1.0f, 10.0f };
	float end_a [ 3 ] = { };
	float end_b [ 3 ] = { };
	float radius = 0.0f;

	fit_capsule ( low, high, end_a, end_b, radius );
	verify ( radius == 1.0f && end_a [ 2 ] == 1.0f && end_b [ 2 ] == 9.0f && end_a [ 0 ] == 0.0f && end_b [ 1 ] == 0.0f, L"a fitted capsule runs along the longest side and its caps stay inside the bounds" );

	float decoded [ 4 ] = { };
	uint16_t encoded_x = static_cast < uint16_t > ( static_cast < int32_t > ( ( 0.6f - assets::nm_quaternion_low ) / assets::nm_quaternion_range * 32767.0f + 0.5f ) | 0x8000 );
	uint16_t encoded_zero = static_cast < uint16_t > ( static_cast < int32_t > ( ( 0.0f - assets::nm_quaternion_low ) / assets::nm_quaternion_range * 32767.0f + 0.5f ) );
	bool decoded_ok = assets::decode_nm_quaternion ( encoded_x, static_cast < uint16_t > ( encoded_zero | 0x8000 ), encoded_zero, decoded );
	float broken [ 4 ] = { };
	bool broken_ok = assets::decode_nm_quaternion ( 0x7FFF, 0x7FFF, 0x7FFF, broken );

	verify ( decoded_ok && !broken_ok && math::abs ( decoded [ 0 ] - 0.6f ) < 0.0002f && math::abs ( decoded [ 1 ] ) < 0.0002f && math::abs ( decoded [ 3 ] - 0.8f ) < 0.0002f, L"48-bit clip rotations decode with the largest component rebuilt, and impossible ones are flagged" );

	assets::nm_clip_data part;
	assets::nm_track& track = part.tracks.emplace ( );
	base::list < assets::nm_transform > sampled;

	part.frames = 2;
	part.frame_offsets.push ( 0 );
	part.frame_offsets.push ( 6 );
	track.rotation_static = false;
	track.translation_static = false;
	track.start [ 0 ] = 1.0f;
	track.length [ 0 ] = 10.0f;
	track.start [ 3 ] = 1.0f;

	const uint16_t values [ 12 ] = { encoded_x, static_cast < uint16_t > ( encoded_zero | 0x8000 ), encoded_zero, 0, 0, 0, static_cast < uint16_t > ( encoded_zero | 0x8000 ), static_cast < uint16_t > ( encoded_zero | 0x8000 ), encoded_zero, 65535, 0, 0 };

	for ( uint16_t value : values )
		part.data.push ( value );

	bool first_ok = assets::sample_nm_part ( part, 0, sampled ) && math::abs ( sampled [ 0 ].translation [ 0 ] - 1.0f ) < 0.0001f && math::abs ( sampled [ 0 ].rotation [ 0 ] - 0.6f ) < 0.0002f;
	bool second_ok = assets::sample_nm_part ( part, 1, sampled ) && math::abs ( sampled [ 0 ].translation [ 0 ] - 11.0f ) < 0.0001f && math::abs ( sampled [ 0 ].rotation [ 3 ] - 1.0f ) < 0.0002f && sampled [ 0 ].scale == 1.0f;
	part.frame_offsets [ 1 ] = 9;

	verify ( first_ok && second_ok && !assets::sample_nm_part ( part, 1, sampled ), L"clip tracks read rotation then translation at each frame's offset, scale ranges apply, and reads past the data fail" );

	part.frame_offsets [ 1 ] = 6;

	const float euler_in [ 3 ] = { 33.0f, -51.0f, 117.0f };
	float euler_quaternion [ 4 ] = { };
	float euler_out [ 3 ] = { };
	float wanted_curve [ 3 ] = { 12.0f, -40.0f, 75.0f };
	float curve_key [ 3 ] = { };
	float key_quaternion [ 4 ] = { };
	float composed [ 4 ] = { };
	float wanted_quaternion [ 4 ] = { };

	assets::euler_to_quaternion ( euler_in, euler_quaternion );
	assets::quaternion_to_euler ( euler_quaternion, euler_out );

	bool curve_ok = curve_key_for ( part, 0, 1, wanted_curve, curve_key ) && assets::sample_nm_part ( part, 1, sampled );

	assets::euler_to_quaternion ( curve_key, key_quaternion );
	assets::quaternion_multiply ( sampled [ 0 ].rotation, key_quaternion, composed );
	assets::euler_to_quaternion ( wanted_curve, wanted_quaternion );

	float curve_dot = math::abs ( composed [ 0 ] * wanted_quaternion [ 0 ] + composed [ 1 ] * wanted_quaternion [ 1 ] + composed [ 2 ] * wanted_quaternion [ 2 ] + composed [ 3 ] * wanted_quaternion [ 3 ] );

	verify ( math::abs ( euler_out [ 0 ] - euler_in [ 0 ] ) < 0.01f && math::abs ( euler_out [ 1 ] - euler_in [ 1 ] ) < 0.01f && math::abs ( euler_out [ 2 ] - euler_in [ 2 ] ) < 0.01f && curve_ok && curve_dot > 0.99999f, L"Euler angles round-trip through quaternions, and a curve key turns the clip's rotation into exactly the wanted angles" );

	assets::model_mesh chain;
	base::list < float > chain_world;

	for ( int32_t b = 0; b < 3; b++ ) {

		assets::model_bone& link = chain.bones.emplace ( );

		link.parent = b - 1;

		for ( int32_t k = 0; k < 16; k++ )
			link.world [ k ] = ( k % 5 == 0 ) ? 1.0f : 0.0f;

		link.world [ 12 ] = static_cast < float > ( b ) * 10.0f;

		for ( int32_t k = 0; k < 16; k++ )
			chain_world.push ( link.world [ k ] );

	}

	auto distance = [ & ] ( int32_t a, int32_t b ) {

		float d [ 3 ] = { chain_world [ static_cast < size_t > ( a * 16 + 12 ) ] - chain_world [ static_cast < size_t > ( b * 16 + 12 ) ], chain_world [ static_cast < size_t > ( a * 16 + 13 ) ] - chain_world [ static_cast < size_t > ( b * 16 + 13 ) ], chain_world [ static_cast < size_t > ( a * 16 + 14 ) ] - chain_world [ static_cast < size_t > ( b * 16 + 14 ) ] };

		return math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

	};

	const float reachable [ 3 ] = { 12.0f, 8.0f, 0.0f };
	float reached [ 3 ] = { };
	bool solved = assets::solve_two_bone ( chain, chain_world, 2, reachable, reached );

	verify ( solved && math::abs ( reached [ 0 ] - 12.0f ) < 0.01f && math::abs ( reached [ 1 ] - 8.0f ) < 0.01f && math::abs ( reached [ 2 ] ) < 0.01f && math::abs ( distance ( 0, 1 ) - 10.0f ) < 0.01f && math::abs ( distance ( 1, 2 ) - 10.0f ) < 0.01f, L"two-bone IK puts the end on a reachable target and keeps both bone lengths" );

	const float far_away [ 3 ] = { 0.0f, 50.0f, 0.0f };

	solved = assets::solve_two_bone ( chain, chain_world, 2, far_away, reached );
	verify ( solved && math::abs ( reached [ 0 ] ) < 0.05f && math::abs ( reached [ 1 ] - 20.0f ) < 0.05f && math::abs ( distance ( 1, 2 ) - 10.0f ) < 0.01f, L"an unreachable target straightens the chain toward it" );

	const float look_target [ 3 ] = { 0.0f, 20.0f, 30.0f };
	const float forward [ 3 ] = { 1.0f, 0.0f, 0.0f };
	bool looked = assets::solve_look_at ( chain, chain_world, 2, look_target, forward );
	const float* m = chain_world.data ( ) + 32;
	float toward [ 3 ] = { look_target [ 0 ] - m [ 12 ], look_target [ 1 ] - m [ 13 ], look_target [ 2 ] - m [ 14 ] };
	float toward_length = math::sqrt ( toward [ 0 ] * toward [ 0 ] + toward [ 1 ] * toward [ 1 ] + toward [ 2 ] * toward [ 2 ] );
	float facing_dot = ( m [ 0 ] * toward [ 0 ] + m [ 1 ] * toward [ 1 ] + m [ 2 ] * toward [ 2 ] ) / toward_length;

	verify ( looked && facing_dot > 0.9999f, L"look-at turns the bone's forward axis onto the target" );

	base::list < int32_t > ghosts;
	bool ghosts_ok = true;

	onion_frames ( 1, 30, 3, 2, true, ghosts );
	ghosts_ok = ghosts.count ( ) == 4 && ghosts [ 0 ] == 28 && ghosts [ 1 ] == 4 && ghosts [ 2 ] == 25 && ghosts [ 3 ] == 7;
	onion_frames ( 1, 30, 3, 2, false, ghosts );
	ghosts_ok = ghosts_ok && ghosts.count ( ) == 2 && ghosts [ 0 ] == 4 && ghosts [ 1 ] == 7;
	onion_frames ( 5, 30, 0, 2, true, ghosts );
	verify ( ghosts_ok && ghosts.empty ( ), L"onion skin picks ghost frames each way, wraps looping clips, clips the ends of one-shot clips, and step 0 shows none" );

	chain_world.clear ( );

	for ( const assets::model_bone& link : chain.bones )
		for ( int32_t k = 0; k < 16; k++ )
			chain_world.push ( link.world [ k ] );

	const float muzzle [ 3 ] = { 5.0f, 0.0f, 0.0f };
	const float aim_target [ 3 ] = { -5.0f, 30.0f, 12.0f };
	float aim_off = 1.0f;
	bool aimed = assets::solve_aim ( chain, chain_world, 2, 3, muzzle, forward, aim_target, &aim_off );

	verify ( aimed && aim_off < 0.0002f && math::abs ( distance ( 0, 1 ) - 10.0f ) < 0.01f && math::abs ( distance ( 1, 2 ) - 10.0f ) < 0.01f, L"aim IK turns a three-bone chain until a muzzle ahead of its last bone points at the target, keeping bone lengths" );

	assets::bone_transform posed;
	const float turn [ 3 ] = { 20.0f, -35.0f, 110.0f };
	float posed_matrix [ 12 ];
	float posed_inverse [ 12 ];
	float posed_product [ 12 ];
	assets::bone_transform posed_back;
	bool transform_ok = true;

	posed.position [ 0 ] = 3.0f;
	posed.position [ 1 ] = -7.5f;
	posed.position [ 2 ] = 12.0f;
	posed.scale = 1.25f;
	assets::euler_to_quaternion ( turn, posed.rotation );
	assets::transform_to_matrix ( posed, posed_matrix );
	transform_ok = assets::matrix_invert ( posed_matrix, posed_inverse );
	assets::matrix_multiply ( posed_inverse, posed_matrix, posed_product );
	assets::matrix_to_transform ( posed_matrix, posed_back );

	for ( int32_t k = 0; k < 12 && transform_ok; k++ )
		transform_ok = math::abs ( posed_product [ k ] - ( k % 5 == 0 ? 1.0f : 0.0f ) ) < 0.0001f;

	float rotation_dot = 0.0f;

	for ( int32_t k = 0; k < 4; k++ )
		rotation_dot += posed.rotation [ k ] * posed_back.rotation [ k ];

	transform_ok = transform_ok && math::abs ( math::abs ( rotation_dot ) - 1.0f ) < 0.0001f && math::abs ( posed_back.scale - 1.25f ) < 0.0001f && math::abs ( posed_back.position [ 1 ] + 7.5f ) < 0.0001f;

	verify ( transform_ok, L"bone transforms turn into matrices and back, and a matrix times its inverse is the identity" );

	assets::vertex_weights blend;
	bool weights_ok = true;

	blend.bones [ 0 ] = 3;
	blend.bones [ 1 ] = 5;
	blend.bones [ 2 ] = 8;
	blend.bones [ 3 ] = 9;
	blend.weights [ 0 ] = 0.4f;
	blend.weights [ 1 ] = 0.3f;
	blend.weights [ 2 ] = 0.2f;
	blend.weights [ 3 ] = 0.1f;
	assets::set_weight ( blend, 12, 0.5f );
	weights_ok = math::abs ( assets::weight_of ( blend, 12 ) - 0.5f ) < 1.0f / 255.0f && math::abs ( assets::weight_sum ( blend ) - 1.0f ) < 0.0001f && assets::weight_of ( blend, 9 ) == 0.0f;
	assets::add_weight ( blend, 3, -1.0f );
	weights_ok = weights_ok && assets::weight_of ( blend, 3 ) == 0.0f && math::abs ( assets::weight_sum ( blend ) - 1.0f ) < 0.0001f;

	int32_t bytes_sum = 0;

	for ( int32_t k = 0; k < 4; k++ )
		bytes_sum += static_cast < int32_t > ( blend.weights [ k ] * 255.0f + 0.5f );

	verify ( weights_ok && bytes_sum == 255, L"set keeps the bone at its weight with three others, removing a bone renormalizes, and 8-bit weights sum to 255" );

	const uint8_t murmur_text [ 5 ] = { 'h', 'e', 'l', 'l', 'o' };

	verify ( base::murmur2 ( murmur_text, 5, 0 ) == 0xE56129CBu && base::murmur2_lower ( L"HeLLo", 0 ) == 0xE56129CBu, L"MurmurHash2 matches the reference value and lower-cases names" );

	base::list < uint8_t > grid_vertices;
	base::list < uint32_t > grid_indices;
	uint32_t seed = 12345;

	for ( int32_t v = 0; v < 700; v++ )
		for ( int32_t k = 0; k < 16; k++ ) {

			seed = seed * 1664525u + 1013904223u;
			grid_vertices.push ( static_cast < uint8_t > ( k < 8 ? v * ( k + 1 ) : seed >> 24 ) );

		}

	for ( uint32_t row = 0; row < 20; row++ )
		for ( uint32_t column = 0; column < 30; column++ ) {

			uint32_t at = row * 31 + column;
			const uint32_t quad [ 6 ] = { at, at + 1, at + 31, at + 1, at + 32, at + 31 };

			for ( uint32_t value : quad )
				grid_indices.push ( value );

		}

	for ( int32_t t = 0; t < 90; t++ ) {

		seed = seed * 1664525u + 1013904223u;
		grid_indices.push ( seed % 651 );
		grid_indices.push ( ( seed >> 10 ) % 651 );
		grid_indices.push ( ( seed >> 20 ) % 651 );

	}

	grid_indices.push ( 0 );
	grid_indices.push ( 1 );
	grid_indices.push ( 2 );

	bool codec_ok = true;
	base::list < uint8_t > packed;
	base::list < uint8_t > unpacked_vertices;
	base::list < uint32_t > unpacked_indices;

	for ( int32_t version = 0; version < 2 && codec_ok; version++ ) {

		assets::encode_vertices ( grid_vertices.data ( ), 700, 16, version, packed );
		codec_ok = assets::decode_vertices ( packed.data ( ), static_cast < uint64_t > ( packed.count ( ) ), 700, 16, unpacked_vertices ) && unpacked_vertices.count ( ) == grid_vertices.count ( ) && packed.count ( ) < grid_vertices.count ( );

		for ( int32_t k = 0; codec_ok && k < grid_vertices.count ( ); k++ )
			codec_ok = unpacked_vertices [ static_cast < size_t > ( k ) ] == grid_vertices [ static_cast < size_t > ( k ) ];

	}

	verify ( codec_ok, L"the meshopt vertex encoder decodes back byte for byte and smaller than the plain buffer in both versions" );

	codec_ok = true;

	for ( int32_t version = 0; version < 2 && codec_ok; version++ ) {

		assets::encode_indices ( grid_indices.data ( ), grid_indices.count ( ), version, packed );
		codec_ok = assets::decode_indices ( packed.data ( ), static_cast < uint64_t > ( packed.count ( ) ), grid_indices.count ( ), unpacked_indices ) && unpacked_indices.count ( ) == grid_indices.count ( ) && packed.count ( ) < grid_indices.count ( ) * 2 && assets::same_triangles ( grid_indices.data ( ), unpacked_indices.data ( ), grid_indices.count ( ) );

	}

	verify ( codec_ok, L"the meshopt index encoder decodes back to the same triangles with their winding, smaller than plain, in both versions" );

	base::list < float > sheet;
	base::list < uint32_t > sheet_faces;

	for ( int32_t y = 0; y <= 10; y++ )
		for ( int32_t x = 0; x <= 10; x++ ) {

			sheet.push ( static_cast < float > ( x ) );
			sheet.push ( static_cast < float > ( y ) );
			sheet.push ( 0.0f );

		}

	for ( uint32_t y = 0; y < 10; y++ )
		for ( uint32_t x = 0; x < 10; x++ ) {

			uint32_t at = y * 11 + x;
			const uint32_t quad [ 6 ] = { at, at + 1, at + 11, at + 1, at + 12, at + 11 };

			for ( uint32_t value : quad )
				sheet_faces.push ( value );

		}

	int32_t open_before = assets::boundary_edge_count ( sheet_faces );
	assets::decimate_result reduced;
	bool reduced_ok = assets::decimate_indices ( sheet.data ( ), 121, sheet_faces, 0.25f, reduced );

	verify ( reduced_ok && reduced.triangles_before == 200 && reduced.triangles_after <= 50 && reduced.max_error < 1e-4 && assets::boundary_edge_count ( sheet_faces ) == open_before && reduced.locked == 40, L"decimating a flat sheet to a quarter keeps its border, opens no hole and adds no error" );

	assets::key_channel cubic;
	assets::key_channel stepped;
	float cubic_out [ 4 ] = { };
	float stepped_out [ 4 ] = { };
	float node_turn [ 4 ] = { };
	const float cubic_values [ 6 ] = { 0.0f, 0.0f, 2.0f, 0.0f, 1.0f, 0.0f };
	const float node_matrix [ 16 ] = { 0.0f, 2.0f, 0.0f, 0.0f, -2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };

	cubic.mode = assets::key_mode_cubic;
	cubic.width = 1;
	stepped.mode = assets::key_mode_step;
	stepped.width = 1;

	for ( int32_t k = 0; k < 2; k++ ) {

		cubic.times.push ( static_cast < float > ( k ) );
		stepped.times.push ( static_cast < float > ( k ) );
		stepped.values.push ( static_cast < float > ( k ) );

	}

	for ( float value : cubic_values )
		cubic.values.push ( value );

	assets::sample_key_channel ( cubic, 0.5f, cubic_out );
	assets::sample_key_channel ( stepped, 0.9f, stepped_out );
	assets::rotation_matrix_quaternion ( node_matrix, node_turn );

	verify ( math::abs ( cubic_out [ 0 ] - 0.75f ) < 1e-5f && stepped_out [ 0 ] == 0.0f && math::abs ( node_turn [ 2 ] - 0.70710678f ) < 1e-5f && math::abs ( node_turn [ 3 ] - 0.70710678f ) < 1e-5f && math::abs ( node_turn [ 0 ] ) + math::abs ( node_turn [ 1 ] ) < 1e-5f, L"glTF cubic and step channels sample by the spec and a scaled node matrix gives its rotation" );

	base::writer studio_why;
	bool studio_ok = studio_self_test ( studio_why );

	verify ( studio_ok, studio_ok ? L"" : studio_why.text ( ) );

	base::writer body_why;
	bool body_ok = body_self_test ( body_why );

	verify ( body_ok, body_ok ? L"" : body_why.text ( ) );

	base::writer paint_why;
	bool paint_ok = paint_self_test ( paint_why );

	verify ( paint_ok, paint_ok ? L"" : paint_why.text ( ) );

	notes.add ( L"models: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );

	int32_t length = 0;

	for ( const wchar_t* at = notes.text ( ); *at && length < room - 1; at++ )
		report [ length++ ] = *at;

	report [ length ] = 0;

	return failed;

}

bool models::editor::harness ( ) {

#ifdef PLUMB_HARNESS

	return owner && ( harness::model_roundtrip_mode ( *owner ) || harness::model_edit_all_mode ( *owner ) || harness::anim_roundtrip_mode ( *owner ) || harness::model_mesh_all_mode ( *owner ) || harness::model_skin_all_mode ( *owner ) || harness::model_graph_all_mode ( *owner ) || harness::model_physics_all_mode ( *owner ) || harness::model_meshopt_all_mode ( *owner ) || harness::model_skeleton_all_mode ( *owner ) || harness::model_weights_all_mode ( *owner ) || harness::model_hull_all_mode ( *owner ) || harness::model_joints_all_mode ( *owner ) || harness::model_gltf_all_mode ( *owner ) || harness::anim_keys_all_mode ( *owner ) || harness::anim_retarget_all_mode ( *owner ) || harness::model_vmdl_all_mode ( *owner ) || harness::model_vpk_all_mode ( *owner ) || harness::model_checks_all_mode ( *owner ) || harness::model_geometry_all_mode ( *owner ) || harness::model_normals_all_mode ( *owner ) || harness::model_brush_all_mode ( *owner ) || harness::model_import_all_mode ( *owner ) || harness::model_dmx_all_mode ( *owner ) || harness::model_phys_mesh_all_mode ( *owner ) || harness::model_interchange_all_mode ( *owner ) || harness::model_presets_all_mode ( *owner ) || harness::model_decimate_all_mode ( *owner ) || harness::model_aim_all_mode ( *owner ) || harness::anim_events_all_mode ( *owner ) || harness::anim_blend_all_mode ( *owner ) || harness::model_companion_all_mode ( *owner ) || harness::model_rig_presets_all_mode ( *owner ) || harness::anim_curves_all_mode ( *owner ) || harness::model_graph_edit_all_mode ( *owner ) || harness::model_uv_all_mode ( *owner ) || harness::anim_import_all_mode ( *owner ) || harness::model_subdivide_all_mode ( *owner ) || harness::model_sculpt_all_mode ( *owner ) );

#else

	return false;

#endif

}

plugin::tool* models::create ( uint32_t version ) {

	return version == plugin::api_version ? new editor ( ) : nullptr;

}
