#include "plugins/particles/core/core.h"
#include "plugins/particles/harness/schema/schema.h"
#include "plugins/particles/harness/edit/edit.h"
#include "plugins/particles/harness/models_all/models_all.h"
#include "platform/keys/keys.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/panorama/panorama.h"
#include "plugins/particles/tools/document/document.h"
#include "plugins/particles/tools/edits/edits.h"
#include "plugins/particles/views/curve/curve.h"
#include "plugins/particles/views/gradient/gradient.h"
#include "plugins/particles/views/texture/texture.h"
#include "plugins/particles/views/start/start.h"
#include "plugins/particles/views/viewport/viewport.h"
#include "plugins/particles/tools/templates/templates.h"
#include "plugins/particles/tools/mcp/mcp.h"
#include "plugins/particles/tools/import/import.h"
#include "plugins/particles/tools/presets/presets.h"
#include "base/expression/expression.h"
#include "base/deflate/deflate.h"
#include "base/inflate/inflate.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"
#include "render/video_tests/video_tests.h"

const plugin::about particles::plugin_about = { L"particles", L"Particle Editor", L"Build and edit Source 2 particle effects: open or import game systems, edit modules with a typed inspector and module library, add child systems and preview them live, with full undo.", L"1.0", L"Plumb", icons::STAR };

const plugin::command_info particles::plugin_commands [ plugin_command_count ] = {
	{ L"Particle Editor: build and edit Source 2 particle effects", L"Ctrl+Alt+K", 'K', icons::STAR, true }
};

const plugin::about& particles::editor::describe ( ) const {

	return plugin_about;

}

void particles::editor::attach ( plugin::host& owner_host ) {

	bind ( owner_host, "particles" );
	editor_stage.kit = this;

}

void particles::editor::detach ( ) {

	editor_alone = false;

}

int32_t particles::editor::command_count ( ) const {

	return plugin_command_count;

}

const plugin::command_info* particles::editor::command ( int32_t index ) const {

	return index >= 0 && index < plugin_command_count ? &plugin_commands [ index ] : nullptr;

}

void particles::editor::run ( int32_t ) {

	sync ( );
	show_particle_editor ( );

}

void particles::editor::draw ( math::rect area ) {

	sync ( );
	editor_stage.source = archive_service ( );
	draw_particle_editor ( area );

}

bool particles::editor::alone ( ) const {

	return editor_alone && !binary_loaded ( );

}

bool particles::editor::wants_scene ( ) const {

	return scene_wanted;

}

void particles::editor::render_scene ( ) {

	if ( !scene_wanted )
		return;

	scene_wanted = false;
	sync ( );
	editor_stage.render ( editor_scene, editor_player, editor_camera, preview_frame, editor_backdrop_color ( ) );
	editor_export_capture ( );

}

void particles::editor::lost_device ( ) {

	editor_stage.uploaded = -1;

}

bool particles::editor::key ( uint32_t code ) {

	if ( !editor_showing ( ) )
		return false;

	sync ( );

	if ( focused ( editor_library_query ) && ( code == keys::UP || code == keys::DOWN ) ) {

		editor_library_pick = base::max ( editor_library_pick + ( code == keys::UP ? -1 : 1 ), 0 );
		editor_library_keyed = true;

		return true;

	}

	if ( editor_typing && code == keys::TAB && !key_control && !key_alt ) {

		editor_tab_move = key_shift ? -1 : 1;
		redraw ( 2 );

		return true;

	}

	if ( key_control && !key_alt && ( code == 'Z' || code == 'Y' ) && !owner->editing ( ) ) {

		editor_go ( code == 'Z' && !key_shift ? editor_effect.at - 1 : editor_effect.at + 1 );

		return true;

	}

	if ( !owner->editing ( ) && !key_alt ) {

		bool handled = true;

		if ( key_control && code == 'N' )
			editor_start_open = !editor_start_open;
		else if ( key_control && code == 'I' )
			editor_import_open = !editor_import_open;
		else if ( key_control && code == 'L' )
			editor_tree_mode = editor_tree_mode ? 0 : 1;
		else if ( key_control && code == 'F' ) {

			editor_tree_mode = 1;
			focus ( make_id ( "editor_library_query" ), editor_library_query, true );

		}
		else if ( key_control && code == 'S' ) {

			editor_save_open = true;

			if ( editor_save_folder_field.length ) {

				int32_t written = editor_save_folder ( editor_save_folder_field.text );

				editor_save_note = base::text ( written < 0 ? L"Some files could not be written." : base::writer ( ).add ( L"Saved " ).number ( written ).add ( L" files." ).text ( ) );

			} else
				editor_save_note = base::text ( L"Type the folder to save into first." );

		} else if ( key_control )
			handled = false;
		else if ( code == keys::SPACE ) {

			editor_player.playing = !editor_player.playing;
			editor_player.clock = clock;

		} else if ( code == keys::HOME || code == 'R' )
			editor_seek ( 0.0f );
		else if ( code == keys::OEM_COMMA )
			editor_step_frame ( -1 );
		else if ( code == keys::OEM_PERIOD )
			editor_step_frame ( 1 );
		else if ( code == 'F' )
			editor_frame_camera ( );
		else
			handled = false;

		if ( handled )
			return true;

	}

	if ( !owner->editing ( ) && !key_alt && editor_number_hover && ( code == keys::UP || code == keys::DOWN ) ) {

		editor_number_nudge = ( code == keys::UP ? 1.0 : -1.0 ) * ( key_shift ? 0.1 : ( key_control ? 10.0 : 1.0 ) );
		redraw ( 2 );

		return true;

	}

	if ( owner->editing ( ) || !editor_item )
		return false;

	if ( key_control && !key_alt && code == 'C' )
		editor_copy_module ( );
	else if ( key_control && !key_alt && code == 'V' )
		editor_paste_module ( );
	else if ( key_control && !key_alt && code == 'D' )
		editor_duplicate_module ( );
	else if ( !key_control && !key_alt && code == keys::DELETE_KEY )
		editor_delete_selected ( );
	else if ( key_alt && !key_control && ( code == keys::UP || code == keys::DOWN ) )
		editor_move_module ( code == keys::UP ? -1 : 1 );
	else
		return false;

	return true;

}

bool particles::editor::script ( const wchar_t* word, const wchar_t* rest ) {

	sync ( );
	editor_stage.source = archive_service ( );

	plugin::words line = { rest };

	if ( base::same_text ( word, L"editor" ) ) {

		wchar_t which [ 64 ];

		line.next ( which, 64 );

		if ( base::same_text ( which, L"pick" ) )
			editor_open_entry ( archive_pick ( ) );
		else {

			show_particle_editor ( );

			if ( base::same_text ( which, L"new" ) )
				editor_new_effect ( );

		}

	} else if ( base::same_text ( word, L"edititem" ) ) {

		int32_t wanted = static_cast < int32_t > ( line.whole ( ) );
		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t seen = 0;

		editor_item = 0;

		for ( int32_t s = 0; s <= assets::schema_section_count; s++ ) {

			int32_t list = assets::tree_child ( tree, tree.root, s < assets::schema_section_count ? assets::schema_section_keys [ s ] : L"m_Children" );

			for ( int32_t i = 0; list >= 0 && i < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); i++ )
				if ( seen++ == wanted )
					editor_item = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ] ) ].id;

		}

	} else if ( base::same_text ( word, L"editlibrary" ) ) {

		wchar_t query [ 200 ] = { };

		line.next ( query, 200 );
		editor_tree_mode = 1;
		set_field_text ( editor_library_query, base::same_text ( query, L"-" ) ? L"" : query );

	} else if ( base::same_text ( word, L"editadd" ) ) {

		wchar_t name [ 200 ] = { };

		line.next ( name, 200 );
		editor_add_module ( name );

	} else if ( base::same_text ( word, L"editlink" ) ) {

		wchar_t key_name [ 200 ] = { };

		line.next ( key_name, 200 );

		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t picked = editor_item ? assets::tree_find_id ( tree, editor_item ) : -1;
		int32_t found = picked >= 0 ? assets::tree_child ( tree, picked, key_name ) : -1;

		if ( found >= 0 && !editor_vector_linked ( tree.items [ static_cast < size_t > ( found ) ].id ) )
			editor_vector_links.push ( tree.items [ static_cast < size_t > ( found ) ].id );

	} else if ( base::same_text ( word, L"editeyedrop" ) ) {

		wchar_t key_name [ 200 ] = { };

		line.next ( key_name, 200 );

		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t picked = editor_item ? assets::tree_find_id ( tree, editor_item ) : -1;
		int32_t found = picked >= 0 ? assets::tree_child ( tree, picked, key_name ) : -1;

		editor_eyedrop = found >= 0 ? tree.items [ static_cast < size_t > ( found ) ].id : 0;

	} else if ( base::same_text ( word, L"edittype" ) ) {

		int32_t index = static_cast < int32_t > ( line.whole ( ) );

		if ( index >= 0 && index < editor_number_last.count ( ) )
			editor_tab_target = editor_number_last [ static_cast < size_t > ( index ) ];

	} else if ( base::same_text ( word, L"editwarning" ) ) {

		editor_warning_jump = static_cast < int32_t > ( line.whole ( ) );

	} else if ( base::same_text ( word, L"editstandin" ) ) {

		editor_set_stand_in ( static_cast < int32_t > ( line.whole ( ) ) );

	} else if ( base::same_text ( word, L"editforkall" ) ) {

		editor_fork_all ( );

	} else if ( base::same_text ( word, L"editsavewhole" ) ) {

		editor_save_whole = !editor_save_whole;

	} else if ( base::same_text ( word, L"editsavepreset" ) ) {

		editor_save_user_preset ( );

	} else if ( base::same_text ( word, L"edittree" ) ) {

		editor_tree_mode = 0;

	} else if ( base::same_text ( word, L"editsample" ) ) {

		double sampled [ 3 ] = { };
		float fx = static_cast < float > ( line.number ( ) );
		float fy = static_cast < float > ( line.number ( ) );
		math::vec2 at ( editor_preview_area.x + editor_preview_area.w * fx, editor_preview_area.y + editor_preview_area.h * fy );

		if ( editor_sample_color ( editor_preview_area, at, 100000.0f, sampled ) )
			editor_eyedrop_apply ( sampled );

	} else if ( base::same_text ( word, L"editenum" ) ) {

		wchar_t key_name [ 200 ] = { };

		line.next ( key_name, 200 );

		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t picked = editor_item ? assets::tree_find_id ( tree, editor_item ) : tree.root;
		int32_t found = assets::tree_child ( tree, picked, key_name );

		editor_enum_open = found >= 0 ? tree.items [ static_cast < size_t > ( found ) ].id : 0;

	} else if ( base::same_text ( word, L"editcolor" ) || base::same_text ( word, L"editreset" ) ) {

		wchar_t key_name [ 200 ] = { };

		line.next ( key_name, 200 );

		assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t picked = editor_item ? assets::tree_find_id ( tree, editor_item ) : tree.root;
		int32_t found = assets::tree_child ( tree, picked, key_name );

		if ( base::same_text ( word, L"editcolor" ) )
			editor_color_open = found >= 0 ? tree.items [ static_cast < size_t > ( found ) ].id : 0;
		else if ( found >= 0 ) {

			const assets::schema_class* owner = editor_item ? assets::schema_find ( editor_schema, assets::tree_string ( tree, picked, L"_class" ) ) : assets::schema_find ( editor_schema, L"CParticleSystemDefinition" );
			const assets::schema_param* param = assets::schema_find_param ( owner, key_name );

			if ( param && editor_reset_value ( tree, found, *param ) )
				editor_changed ( base::writer ( ).add ( L"Reset " ).add ( param->label.get ( ) ).text ( ), 0 );

		}

	} else if ( base::same_text ( word, L"editstop" ) || base::same_text ( word, L"editkey" ) ) {

		int32_t wanted = static_cast < int32_t > ( line.whole ( ) );
		bool stops = base::same_text ( word, L"editstop" );
		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t picked = editor_item ? assets::tree_find_id ( tree, editor_item ) : tree.root;
		base::list < int32_t > pending;

		if ( picked >= 0 )
			pending.push ( picked );

		while ( !pending.empty ( ) ) {

			int32_t next = pending [ 0 ];

			pending.remove_at ( 0 );

			if ( assets::tree_child ( tree, next, stops ? L"m_Stops" : L"m_spline" ) >= 0 ) {

				if ( stops ) {

					editor_stop_owner = tree.items [ static_cast < size_t > ( next ) ].id;
					editor_stop = wanted;

				} else {

					editor_curve_owner = tree.items [ static_cast < size_t > ( next ) ].id;
					editor_curve_key = wanted;

				}

				break;

			}

			for ( int32_t child : tree.items [ static_cast < size_t > ( next ) ].children )
				if ( tree.items [ static_cast < size_t > ( child ) ].alive )
					pending.push ( child );

		}

	} else if ( base::same_text ( word, L"edittexture" ) ) {

		wchar_t query [ 200 ] = { };

		line.next ( query, 200 );

		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t picked = editor_item ? assets::tree_find_id ( tree, editor_item ) : tree.root;
		base::list < int32_t > pending;

		editor_texture_open = 0;

		if ( picked >= 0 )
			pending.push ( picked );

		while ( !pending.empty ( ) && !editor_texture_open ) {

			int32_t next = pending [ 0 ];

			pending.remove_at ( 0 );

			if ( editor_texture_field ( tree.items [ static_cast < size_t > ( next ) ] ) )
				editor_texture_open = tree.items [ static_cast < size_t > ( next ) ].id;

			for ( int32_t child : tree.items [ static_cast < size_t > ( next ) ].children )
				if ( tree.items [ static_cast < size_t > ( child ) ].alive )
					pending.push ( child );

		}

		set_field_text ( editor_texture_query, base::same_text ( query, L"-" ) ? L"" : query );

	} else if ( base::same_text ( word, L"edittexturepick" ) ) {

		int32_t wanted = static_cast < int32_t > ( line.whole ( ) );
		assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t target = editor_texture_open ? assets::tree_find_id ( tree, editor_texture_open ) : -1;

		editor_texture_filter ( );

		if ( target >= 0 && wanted >= 0 && wanted < editor_texture_rows.count ( ) ) {

			const wchar_t* path = archive_path ( editor_texture_rows [ static_cast < size_t > ( wanted ) ] );
			base::writer value;

			for ( int32_t k = 0; k + 2 < base::text_length ( path ); k++ )
				value.add ( path [ k ] );

			assets::tree_set_string ( tree, target, value.text ( ) );
			editor_changed ( L"Set Texture", 0 );

		}

	} else if ( base::same_text ( word, L"editscroll" ) ) {

		editor_inspector_scroll.target = static_cast < float > ( line.number ( ) );
		editor_inspector_scroll.offset = editor_inspector_scroll.target;

	} else if ( base::same_text ( word, L"editcp" ) ) {

		int32_t cp = base::clamp ( static_cast < int32_t > ( line.whole ( ) ), 0, assets::particle_control_limit - 1 );

		for ( int32_t i = 0; i < 3; i++ )
			editor_control_base [ cp ] [ i ] = static_cast < float > ( line.number ( ) );

		editor_control_pick = cp;
		editor_control_tick ( );

	} else if ( base::same_text ( word, L"editmotion" ) ) {

		int32_t cp = base::clamp ( static_cast < int32_t > ( line.whole ( ) ), 0, assets::particle_control_limit - 1 );

		editor_control_motion [ cp ] = base::clamp ( static_cast < int32_t > ( line.whole ( ) ), 0, static_cast < int32_t > ( assets::control_motion::COUNT ) - 1 );
		editor_control_pick = cp;

	} else if ( base::same_text ( word, L"editpick" ) ) {

		float fx = static_cast < float > ( line.number ( ) );
		float fy = static_cast < float > ( line.number ( ) );

		editor_pick_particle ( editor_preview_area, math::vec2 ( editor_preview_area.x + editor_preview_area.w * fx, editor_preview_area.y + editor_preview_area.h * fy ), editor_preview_area.w );

	} else if ( base::same_text ( word, L"editimport" ) ) {

		wchar_t query [ 200 ] = { };

		line.next ( query, 200 );
		editor_import_open = true;
		set_field_text ( editor_import_query, base::same_text ( query, L"-" ) ? L"" : query );

	} else if ( base::same_text ( word, L"editimportcontents" ) || base::same_text ( word, L"editimportindex" ) ) {

		editor_import_contents = editor_import_contents || base::same_text ( word, L"editimportcontents" );
		editor_import_scan ( );

		while ( editor_import_indexed < editor_import_entries.count ( ) )
			editor_import_scan ( );

	} else if ( base::same_text ( word, L"editimportpick" ) ) {

		int32_t wanted = static_cast < int32_t > ( line.whole ( ) );

		editor_import_scan ( );
		editor_import_filter ( );

		if ( wanted >= 0 && wanted < editor_import_rows.count ( ) )
			editor_import_pick = editor_import_entries [ static_cast < size_t > ( editor_import_rows [ static_cast < size_t > ( wanted ) ] ) ];

	} else if ( base::same_text ( word, L"editimportlink" ) )
		editor_import_link ( editor_import_pick );
	else if ( base::same_text ( word, L"editimportfork" ) )
		editor_import_fork ( editor_import_pick );
	else if ( base::same_text ( word, L"editimportmerge" ) )
		editor_import_merge ( editor_import_pick );
	else if ( base::same_text ( word, L"editforklinked" ) )
		editor_fork_linked ( static_cast < int32_t > ( line.whole ( ) ) );
	else if ( base::same_text ( word, L"editexport" ) ) {

		wchar_t kind [ 16 ] = { };
		wchar_t target [ 256 ] = { };

		line.next ( kind, 16 );
		line.next ( target, 256 );
		editor_export_begin ( base::same_text ( kind, L"mp4" ) ? 1 : ( base::same_text ( kind, L"apng" ) ? 2 : 0 ), target );

	} else if ( base::same_text ( word, L"editset" ) ) {

		wchar_t key_name [ 200 ] = { };

		line.next ( key_name, 200 );

		double value = line.number ( );
		assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t picked = editor_item ? assets::tree_find_id ( tree, editor_item ) : tree.root;
		int32_t found = picked >= 0 ? assets::tree_child ( tree, picked, key_name ) : -1;

		if ( found < 0 && picked >= 0 && !editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked )
			found = assets::tree_add ( tree, picked, -1, assets::kv3_kind::REAL, key_name );

		if ( found >= 0 && !editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked ) {

			assets::tree_set_number ( tree, found, value );
			editor_changed ( base::writer ( ).add ( L"Set " ).add ( key_name ).text ( ), 0 );

		}

	} else if ( base::same_text ( word, L"editvector" ) ) {

		wchar_t key_name [ 200 ] = { };

		line.next ( key_name, 200 );

		double values [ 3 ] = { line.number ( ), line.number ( ), line.number ( ) };
		assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t picked = editor_item ? assets::tree_find_id ( tree, editor_item ) : tree.root;
		int32_t found = picked >= 0 ? assets::tree_child ( tree, picked, key_name ) : -1;

		if ( found < 0 && picked >= 0 && !editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked ) {

			found = assets::tree_add ( tree, picked, -1, assets::kv3_kind::ARRAY, key_name );

			for ( int32_t k = 0; k < 3; k++ )
				assets::tree_add ( tree, found, -1, assets::kv3_kind::REAL, nullptr );

		}

		if ( found >= 0 && tree.items [ static_cast < size_t > ( found ) ].children.count ( ) == 3 && !editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked ) {

			for ( int32_t k = 0; k < 3; k++ )
				assets::tree_set_number ( tree, tree.items [ static_cast < size_t > ( found ) ].children [ static_cast < size_t > ( k ) ], values [ k ] );

			editor_changed ( base::writer ( ).add ( L"Set " ).add ( key_name ).text ( ), 0 );

		}

	} else if ( base::same_text ( word, L"editendcap" ) )
		editor_set_stop ( static_cast < float > ( line.number ( ) ) );
	else if ( base::same_text ( word, L"editstart" ) )
		editor_start_open = !editor_start_open;
	else if ( base::same_text ( word, L"edittemplate" ) )
		editor_new_template ( static_cast < int32_t > ( line.whole ( ) ) );
	else if ( base::same_text ( word, L"editchecks" ) )
		editor_checks_open = !editor_checks_open;
	else if ( base::same_text ( word, L"editab" ) )
		editor_ab_toggle ( );
	else if ( base::same_text ( word, L"editpreset" ) )
		editor_apply_preset ( static_cast < int32_t > ( line.whole ( ) ) );
	else if ( base::same_text ( word, L"editgrid" ) )
		editor_grid = !editor_grid;
	else if ( base::same_text ( word, L"editstats" ) )
		editor_stats = !editor_stats;
	else if ( base::same_text ( word, L"editadvanced" ) )
		editor_advanced_open = !editor_advanced_open;
	else if ( base::same_text ( word, L"editunset" ) )
		editor_unset_open = !editor_unset_open;
	else if ( base::same_text ( word, L"edithistory" ) )
		editor_history = !editor_history;
	else if ( base::same_text ( word, L"editbackdrop" ) )
		editor_backdrop = ( editor_backdrop + 1 ) % 4;
	else if ( base::same_text ( word, L"editsystem" ) ) {

		editor_system = base::clamp ( static_cast < int32_t > ( line.whole ( ) ), 0, editor_effect.systems.count ( ) - 1 );
		editor_item = 0;

	} else if ( base::same_text ( word, L"editmute" ) ) {

		int32_t s = static_cast < int32_t > ( line.whole ( ) );

		editor_muted.resize ( static_cast < size_t > ( editor_effect.systems.count ( ) ) );

		if ( s >= 0 && s < editor_muted.count ( ) )
			editor_muted [ static_cast < size_t > ( s ) ] = editor_muted [ static_cast < size_t > ( s ) ] ? 0 : 1;

	} else if ( base::same_text ( word, L"editsolo" ) ) {

		int32_t s = static_cast < int32_t > ( line.whole ( ) );

		editor_solo = editor_solo == s ? -1 : s;

	} else if ( base::same_text ( word, L"editmove" ) )
		editor_move_module ( static_cast < int32_t > ( line.whole ( ) ) );
	else if ( base::same_text ( word, L"editcopy" ) )
		editor_copy_module ( );
	else if ( base::same_text ( word, L"editpaste" ) )
		editor_paste_module ( );
	else if ( base::same_text ( word, L"editduplicate" ) )
		editor_duplicate_module ( );
	else if ( base::same_text ( word, L"editdelete" ) )
		editor_delete_selected ( );
	else if ( base::same_text ( word, L"edittoggle" ) )
		editor_toggle_module ( editor_item );
	else if ( base::same_text ( word, L"editchild" ) )
		editor_new_child ( );
	else if ( base::same_text ( word, L"editundo" ) )
		editor_go ( editor_effect.at - 1 );
	else if ( base::same_text ( word, L"editsavepane" ) )
		editor_save_open = !editor_save_open;
	else if ( base::same_text ( word, L"editseek" ) ) {

		editor_player.playing = false;
		editor_seek ( static_cast < float > ( line.number ( ) ) );

	} else if ( base::same_text ( word, L"editdelay" ) ) {

		int32_t child = static_cast < int32_t > ( line.whole ( ) );
		float seconds = static_cast < float > ( line.number ( ) );

		for ( int32_t i = 0; i < editor_scene.instances.count ( ); i++ )
			if ( editor_scene.instances [ static_cast < size_t > ( i ) ].parent == 0 && editor_scene.instances [ static_cast < size_t > ( i ) ].child == child ) {

				editor_set_child_delay ( i, seconds );

				break;

			}

	} else if ( base::same_text ( word, L"editstep" ) )
		editor_step_frame ( static_cast < int32_t > ( line.whole ( ) ) );
	else if ( base::same_text ( word, L"editplay" ) ) {

		editor_player.playing = !editor_player.playing;
		editor_player.clock = clock;

	} else if ( base::same_text ( word, L"editloop" ) ) {

		editor_loop_in = static_cast < float > ( line.number ( ) );
		editor_loop_out = static_cast < float > ( line.number ( ) );

	} else if ( base::same_text ( word, L"editonion" ) ) {

		editor_onion = !editor_onion;
		editor_stage.ghosts.clear ( );
		editor_ghost_next = editor_scene.time;

	} else if ( base::same_text ( word, L"edittimeline" ) )
		editor_timeline = !editor_timeline;
	else if ( base::same_text ( word, L"editpane" ) || base::same_text ( word, L"editpanesize" ) ) {

		wchar_t name [ 32 ] = { };
		char key [ 32 ] = { };
		bool sizing = base::same_text ( word, L"editpanesize" );

		line.next ( name, 32 );

		for ( int32_t i = 0; i < 31 && name [ i ]; i++ )
			key [ i ] = static_cast < char > ( name [ i ] );

		editor_layout_setup ( );

		int32_t index = layout::find ( editor_dock, key );

		if ( index >= 0 && sizing )
			layout::set_slot_thickness ( editor_dock, editor_dock.panes [ index ].side, editor_dock.panes [ index ].slot, static_cast < float > ( line.number ( ) ) );
		else if ( index >= 0 ) {

			layout::drop where;

			where.side = static_cast < layout::edge > ( base::clamp ( static_cast < int32_t > ( line.whole ( ) ), 0, static_cast < int32_t > ( layout::edge::COUNT ) - 1 ) );
			where.slot = static_cast < int32_t > ( line.whole ( ) );
			where.valid = true;
			layout::move_pane ( editor_dock, index, where );

		}

	} else if ( base::same_text ( word, L"editoverlay" ) )
		editor_overlay = base::clamp ( static_cast < int32_t > ( line.whole ( ) ), 0, editor_overlay_count - 1 );
	else if ( base::same_text ( word, L"editpanereset" ) ) {

		editor_layout_setup ( );
		layout::reset ( editor_dock );

	}
	else if ( base::same_text ( word, L"editspeed" ) )
		editor_player.speed = base::clamp ( static_cast < float > ( line.number ( ) ), 0.05f, 4.0f );
	else if ( base::same_text ( word, L"editsnapshot" ) )
		editor_snapshot = editor_effect.systems;
	else if ( base::same_text ( word, L"editcompare" ) ) {

		int32_t same = 0;
		int32_t compared = 0;
		base::writer first;

		for ( const assets::effect_system& saved : editor_snapshot ) {

			if ( saved.linked )
				continue;

			int32_t now = assets::effect_find_system ( editor_effect, saved.path.get ( ) );

			compared++;

			if ( now < 0 ) {

				if ( !first.size ( ) )
					first.add ( L"missing " ).add ( saved.path.get ( ) );

				continue;

			}

			const assets::kv3_tree& reloaded = editor_effect.systems [ static_cast < size_t > ( now ) ].tree;

			if ( assets::kv3_trees_equal ( saved.tree, saved.tree.root, reloaded, reloaded.root, false, first ) )
				same++;

		}

		editor_save_note = base::text ( base::writer ( ).add ( L"Reloaded " ).number ( same ).add ( L" of " ).number ( compared ).add ( L" saved systems identically" ).add ( first.size ( ) ? L"; first difference: " : L"" ).add ( first.text ( ) ).text ( ) );
		log ( same == compared ? plugin::note::GOOD : plugin::note::FAIL, editor_save_note.get ( ) );

	}
	else if ( base::same_text ( word, L"editsave" ) ) {

		wchar_t folder [ 256 ] = { };

		line.next ( folder, 256 );
		set_field_text ( editor_save_folder_field, folder );

		int32_t written = editor_save_folder ( folder );

		editor_save_note = base::text ( base::writer ( ).add ( L"Saved " ).number ( written ).add ( L" files." ).text ( ) );

	} else if ( base::same_text ( word, L"editsavevpk" ) ) {

		wchar_t path [ 256 ] = { };

		line.next ( path, 256 );
		editor_save_vpk ( path );

	} else if ( base::same_text ( word, L"editopenfile" ) ) {

		wchar_t path [ 256 ] = { };

		line.next ( path, 256 );
		editor_open_file ( path );

	}
	else
		return false;

	return true;

}

int32_t particles::editor::self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"particles fail " ).add ( what ).add ( L"\n" );

	};

	auto snapshot = [ & ] ( base::list < wchar_t >& out ) {

		out.clear ( );

		for ( const assets::effect_system& system : editor_effect.systems ) {

			assets::kv3_document written;

			assets::tree_to_document ( system.tree, written );
			assets::kv3_text ( written, 0, 0, out );
			out.push ( L'#' );

		}

	};

	auto same = [ ] ( const base::list < wchar_t >& a, const base::list < wchar_t >& b ) {

		if ( a.count ( ) != b.count ( ) )
			return false;

		for ( int32_t i = 0; i < a.count ( ); i++ )
			if ( a [ static_cast < size_t > ( i ) ] != b [ static_cast < size_t > ( i ) ] )
				return false;

		return true;

	};

	auto module_at = [ & ] ( const wchar_t* key, int32_t index ) -> int32_t {

		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t list = assets::tree_child ( tree, tree.root, key );

		return list >= 0 && index < tree.items [ static_cast < size_t > ( list ) ].children.count ( ) ? tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( index ) ] : -1;

	};

	auto class_at = [ & ] ( const wchar_t* key, int32_t index ) {

		return assets::tree_string ( editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree, module_at ( key, index ), L"_class" );

	};

	editor_load_schema ( );
	editor_new_effect ( );

	base::list < wchar_t > start;
	base::list < wchar_t > now;

	snapshot ( start );

	const assets::kv3_tree& first = editor_effect.systems [ 0 ].tree;

	editor_item = first.items [ static_cast < size_t > ( module_at ( L"m_Operators", 1 ) ) ].id;
	editor_move_module ( -1 );
	verify ( base::same_text ( class_at ( L"m_Operators", 0 ), L"C_OP_BasicMovement" ) && base::same_text ( class_at ( L"m_Operators", 1 ), L"C_OP_Decay" ), L"moving a module up swaps it with the one above" );

	editor_duplicate_module ( );
	verify ( base::same_text ( class_at ( L"m_Operators", 1 ), L"C_OP_BasicMovement" ) && editor_effect.systems [ 0 ].tree.items [ static_cast < size_t > ( editor_selected ( ) ) ].parent == assets::tree_child ( editor_effect.systems [ 0 ].tree, editor_effect.systems [ 0 ].tree.root, L"m_Operators" ), L"duplicating puts the copy right after the module and selects it" );

	editor_toggle_module ( editor_item );
	verify ( assets::tree_number ( editor_effect.systems [ 0 ].tree, editor_selected ( ), L"m_bDisableOperator", 0.0 ) > 0.5, L"disabling a module writes m_bDisableOperator" );

	editor_copy_module ( );
	editor_new_child ( );
	verify ( editor_effect.systems.count ( ) == 2 && assets::effect_find_system ( editor_effect, editor_effect.systems [ 1 ].path.get ( ) ) == 1, L"a new child system is added and referenced by the parent" );

	editor_system = 1;
	editor_item = editor_effect.systems [ 1 ].tree.items [ static_cast < size_t > ( module_at ( L"m_Operators", 0 ) ) ].id;
	editor_paste_module ( );
	verify ( base::same_text ( class_at ( L"m_Operators", 1 ), L"C_OP_BasicMovement" ), L"a module copied in one system pastes into another" );

	editor_system = 0;
	editor_item = editor_effect.systems [ 0 ].tree.items [ static_cast < size_t > ( module_at ( L"m_Children", 0 ) ) ].id;
	editor_delete_selected ( );
	verify ( editor_effect.systems.count ( ) == 1, L"deleting the only reference to a child system removes that system" );

	editor_go ( editor_effect.at - 1 );
	verify ( editor_effect.systems.count ( ) == 2, L"undo brings a deleted child system back" );

	editor_go ( 0 );
	snapshot ( now );
	verify ( same ( now, start ), L"undoing every module and child edit restores the new effect exactly" );

	auto positions = [ & ] ( base::list < float >& out ) {

		out.clear ( );

		for ( const assets::particle_instance& instance : editor_scene.instances )
			for ( const assets::particle& item : instance.particles )
				for ( int32_t i = 0; i < 3; i++ )
					out.push ( item.position [ i ] );

	};

	base::list < float > first_run;
	base::list < float > second_run;
	base::list < float > stepped;

	editor_seek ( 1.25f );
	positions ( first_run );
	editor_seek ( 0.4f );
	editor_seek ( 1.25f );
	positions ( second_run );
	editor_seek ( 1.25f - assets::particle_step * 10.0f );

	for ( int32_t i = 0; i < 10; i++ )
		editor_step_frame ( 1 );

	positions ( stepped );

	bool replay = !first_run.empty ( ) && first_run.count ( ) == second_run.count ( ) && first_run.count ( ) == stepped.count ( );

	for ( int32_t i = 0; replay && i < first_run.count ( ); i++ )
		replay = first_run [ static_cast < size_t > ( i ) ] == second_run [ static_cast < size_t > ( i ) ] && first_run [ static_cast < size_t > ( i ) ] == stepped [ static_cast < size_t > ( i ) ];

	verify ( replay, L"seeking and frame stepping replay the same particles every time" );

	auto mean_x = [ & ] ( ) {

		float sum = 0.0f;
		int32_t count = 0;

		for ( const assets::particle_instance& instance : editor_scene.instances )
			for ( const assets::particle& item : instance.particles ) {

				sum += item.position [ 0 ];
				count++;

			}

		return count ? sum / static_cast < float > ( count ) : 0.0f;

	};

	float before_x = mean_x ( );

	editor_control_base [ 0 ] [ 0 ] = 500.0f;
	editor_control_tick ( );
	editor_seek ( 1.25f );

	float after_x = mean_x ( );

	verify ( after_x - before_x > 450.0f && after_x - before_x < 550.0f, L"moving control point 0 moves where particles spawn" );

	editor_control_motion [ 0 ] = static_cast < int32_t > ( assets::control_motion::ORBIT );
	editor_control_tick ( );
	editor_seek ( 1.25f );
	positions ( first_run );
	editor_seek ( 0.3f );
	editor_seek ( 1.25f );
	positions ( second_run );

	bool orbit_replay = !first_run.empty ( ) && first_run.count ( ) == second_run.count ( );

	for ( int32_t i = 0; orbit_replay && i < first_run.count ( ); i++ )
		orbit_replay = first_run [ static_cast < size_t > ( i ) ] == second_run [ static_cast < size_t > ( i ) ];

	verify ( orbit_replay && math::abs ( editor_scene.control [ 0 ] [ 0 ] - 500.0f ) > 1.0f, L"an orbiting control point moves and still replays the same particles" );

	editor_control_motion [ 0 ] = 0;
	editor_control_base [ 0 ] [ 0 ] = 0.0f;
	editor_control_tick ( );

	editor_solo = 1;
	editor_rebuild ( true );
	editor_apply_visibility ( );
	verify ( editor_scene.entries.count ( ) >= 1 && editor_scene.entries [ 0 ].hidden, L"solo hides every other system in the preview" );
	editor_solo = -1;

	auto literal = [ ] ( float value ) {

		assets::particle_float input;

		input.value = value;

		return input;

	};

	auto test_system = [ & ] ( assets::particle_system& out, int32_t count ) {

		out = assets::particle_system ( );
		out.lifespan = 5.0f;

		assets::particle_op& burst = out.emitters.emplace ( );

		burst.kind = assets::particle_kind::EMIT_INSTANT;
		burst.inputs [ 0 ] = literal ( static_cast < float > ( count ) );

		assets::particle_op& decay = out.operators.emplace ( );

		decay.kind = assets::particle_kind::OP_DECAY;

	};

	auto run = [ & ] ( assets::particle_scene& scene, float seconds ) {

		assets::reset_particle_scene ( scene );

		while ( scene.time + assets::particle_step * 0.5f < seconds )
			assets::step_particle_scene ( scene, assets::particle_step );

	};

	assets::particle_scene sim;
	assets::particle_entry& sim_entry = sim.entries.emplace ( );

	test_system ( sim_entry.system, 4 );

	assets::particle_op& expression = sim_entry.system.operators.emplace ( );

	expression.kind = assets::particle_kind::OP_EXPRESSION;
	expression.field = 3;
	expression.second = static_cast < int32_t > ( assets::scalar_expression::MULTIPLY );
	expression.inputs [ 0 ] = literal ( 2.0f );
	expression.inputs [ 1 ] = literal ( 3.0f );

	assets::particle_op& tint = sim_entry.system.initializers.emplace ( );

	tint.kind = assets::particle_kind::INIT_VECTOR;
	tint.field = 6;
	tint.stops = 2;
	tint.gradient [ 1 ] [ 0 ] = 1.0f;
	tint.gradient [ 1 ] [ 1 ] = tint.gradient [ 1 ] [ 2 ] = tint.gradient [ 1 ] [ 3 ] = 1.0f;
	tint.inputs [ 2 ] = literal ( 0.25f );
	tint.scalars [ 7 ] = 1.0f;
	run ( sim, 0.2f );

	bool expressed = assets::live_particles ( sim ) == 4;

	for ( const assets::particle& item : sim.instances [ 0 ].particles )
		expressed = expressed && math::abs ( item.radius - 6.0f ) < 1e-4f && math::abs ( item.color [ 0 ] - 0.25f ) < 1e-4f;

	verify ( expressed, L"scalar expressions write their field and gradient inputs colour new particles" );

	assets::particle_op& cap = sim_entry.system.operators.emplace ( );

	cap.kind = assets::particle_kind::OP_END_CAP_DECAY;
	sim.stop_time = 0.5f;
	run ( sim, 0.4f );

	int32_t before_stop = assets::live_particles ( sim );

	run ( sim, 0.6f );
	verify ( before_stop == 4 && assets::live_particles ( sim ) == 0, L"stopping the effect runs end-cap decay" );

	sim.stop_time = -1.0f;

	assets::particle_op& cull = sim_entry.system.operators.emplace ( );
	assets::particle_op& lift = sim_entry.system.initializers.emplace ( );

	cull.kind = assets::particle_kind::OP_PLANE_CULL;
	cull.vectors [ 0 ] [ 2 ] = 1.0f;
	cull.scalars [ 0 ] = 10.0f;
	lift.kind = assets::particle_kind::INIT_OFFSET;
	lift.vectors [ 0 ] [ 2 ] = lift.vectors [ 1 ] [ 2 ] = -20.0f;
	run ( sim, 0.2f );
	verify ( assets::live_particles ( sim ) == 0, L"plane cull removes particles further behind the plane than its offset" );

	assets::particle_scene family;
	assets::particle_entry& parent_entry = family.entries.emplace ( );
	assets::particle_entry& child_entry = family.entries.emplace ( );

	test_system ( parent_entry.system, 3 );
	test_system ( child_entry.system, 3 );
	parent_entry.path.set ( L"parent.vpcf" );
	child_entry.path.set ( L"child.vpcf" );
	parent_entry.system.children.emplace ( ).path.set ( L"child.vpcf" );

	assets::particle_op& place = parent_entry.system.initializers.emplace ( );
	assets::particle_op& inherit = child_entry.system.initializers.emplace ( );

	place.kind = assets::particle_kind::INIT_OFFSET;
	place.vectors [ 0 ] [ 0 ] = place.vectors [ 1 ] [ 0 ] = 77.0f;
	inherit.kind = assets::particle_kind::INIT_INHERIT;
	inherit.field = 0;
	run ( family, 0.2f );

	bool inherited = family.instances.count ( ) == 2 && family.instances [ 1 ].particles.count ( ) == 3;

	for ( int32_t k = 0; inherited && k < family.instances [ 1 ].particles.count ( ); k++ )
		inherited = math::abs ( family.instances [ 1 ].particles [ static_cast < size_t > ( k ) ].position [ 0 ] - 77.0f ) < 1e-3f;

	verify ( inherited, L"children inherit positions from their parent's particles" );

	int32_t lively_templates = 0;
	base::writer dull_templates;

	for ( int32_t kind = 0; kind < template_count; kind++ ) {

		assets::particle_effect made;
		assets::particle_scene played;

		build_template ( static_cast < effect_template > ( kind ), template_files [ kind ], made );
		assets::effect_scene ( made, played, true );
		played.control_motion [ 0 ] = template_motions [ kind ];

		int32_t peak = 0;

		assets::reset_particle_scene ( played );

		for ( int32_t step = 0; step < 90; step++ ) {

			assets::step_particle_scene ( played, assets::particle_step );
			peak = base::max ( peak, assets::live_particles ( played ) );

		}

		if ( peak > 0 && ( kind != static_cast < int32_t > ( effect_template::EXPLOSION ) || played.instances.count ( ) == 4 ) )
			lively_templates++;
		else
			dull_templates.add ( template_names [ kind ] ).add ( L" " );

	}

	verify ( lively_templates == template_count, base::writer ( ).add ( L"every template makes live particles within 1.5 seconds; dull: " ).add ( dull_templates.text ( ) ).text ( ) );

	editor_new_template ( static_cast < int32_t > ( effect_template::EXPLOSION ) );

	int32_t template_systems = editor_effect.systems.count ( );

	editor_ab_toggle ( );
	editor_apply_preset ( 0 );
	editor_ab_toggle ( );

	bool showing_stored = editor_ab_showing;
	int32_t stored_ops = editor_scene.entries.empty ( ) ? 0 : editor_scene.entries [ 0 ].system.operators.count ( );

	editor_ab_toggle ( );

	int32_t current_ops = editor_scene.entries.empty ( ) ? 0 : editor_scene.entries [ 0 ].system.operators.count ( );

	verify ( template_systems == 4 && showing_stored && stored_ops + 1 == current_ops && !editor_ab_showing, L"the explosion template has four systems and A/B swaps the preview between the stored and current effect" );
	editor_ab.clear ( );
	editor_ab_showing = false;

	editor_new_template ( static_cast < int32_t > ( effect_template::SMOKE ) );

	assets::kv3_tree& muted_tree = editor_effect.systems [ 0 ].tree;
	int32_t emitter_list = assets::tree_child ( muted_tree, muted_tree.root, L"m_Emitters" );
	uint32_t emitter_id = emitter_list >= 0 && !muted_tree.items [ static_cast < size_t > ( emitter_list ) ].children.empty ( ) ? muted_tree.items [ static_cast < size_t > ( muted_tree.items [ static_cast < size_t > ( emitter_list ) ].children [ 0 ] ) ].id : 0;
	uint32_t muted_revision = editor_effect.revision;

	editor_module_mute ( emitter_id );
	editor_apply_visibility ( );
	editor_seek ( 0.6f );

	int32_t muted_live = assets::live_particles ( editor_scene );

	editor_module_mute ( emitter_id );
	editor_apply_visibility ( );
	editor_seek ( 0.6f );

	int32_t unmuted_live = assets::live_particles ( editor_scene );

	editor_module_solo = emitter_id;
	editor_apply_visibility ( );

	bool solo_keeps = !editor_scene.entries [ 0 ].system.emitters [ 0 ].off;

	editor_module_solo = 0;
	editor_apply_visibility ( );
	verify ( emitter_id && muted_live == 0 && unmuted_live > 0 && solo_keeps && editor_effect.revision == muted_revision, L"muting a module stops it in the preview without editing the effect, and unmuting brings it back" );

	editor_new_template ( static_cast < int32_t > ( effect_template::EXPLOSION ) );
	editor_seek ( 0.2f );

	int32_t delayed = -1;

	for ( int32_t i = 0; i < editor_scene.instances.count ( ); i++ )
		if ( editor_scene.instances [ static_cast < size_t > ( i ) ].child == 2 )
			delayed = i;

	int32_t delay_state = editor_effect.at;
	bool delay_set = delayed >= 0 && editor_set_child_delay ( delayed, 0.5f );
	assets::kv3_tree& delay_tree = editor_effect.systems [ 0 ].tree;
	int32_t delay_list = assets::tree_child ( delay_tree, delay_tree.root, L"m_Children" );
	double written = delay_list >= 0 ? assets::tree_number ( delay_tree, delay_tree.items [ static_cast < size_t > ( delay_list ) ].children [ 2 ], L"m_flDelay", 0.0 ) : 0.0;
	float moved = delayed >= 0 ? editor_scene.instances [ static_cast < size_t > ( delayed ) ].delay : 0.0f;
	bool waits = delayed >= 0 && editor_scene.instances [ static_cast < size_t > ( delayed ) ].particles.empty ( );

	editor_go ( delay_state );

	float restored_delay = delayed >= 0 ? editor_scene.instances [ static_cast < size_t > ( delayed ) ].delay : 0.0f;

	editor_new_template ( static_cast < int32_t > ( effect_template::SMOKE ) );

	assets::kv3_tree& gizmo_tree = editor_effect.systems [ 0 ].tree;
	int32_t gizmo_list = assets::tree_child ( gizmo_tree, gizmo_tree.root, L"m_Initializers" );
	int32_t gizmo_module = gizmo_list >= 0 && !gizmo_tree.items [ static_cast < size_t > ( gizmo_list ) ].children.empty ( ) ? gizmo_tree.items [ static_cast < size_t > ( gizmo_list ) ].children [ 0 ] : -1;
	int32_t gizmo_vector = gizmo_module >= 0 ? assets::tree_add ( gizmo_tree, gizmo_module, -1, assets::kv3_kind::ARRAY, L"m_vecOffsetTest" ) : -1;

	for ( int32_t k = 0; gizmo_vector >= 0 && k < 3; k++ )
		assets::tree_set_number ( gizmo_tree, assets::tree_add ( gizmo_tree, gizmo_vector, -1, assets::kv3_kind::REAL, nullptr ), static_cast < double > ( 2 << k ) );

	editor_changed ( L"Add test offset", 0 );

	int32_t gizmo_state = editor_effect.at;

	editor_item = gizmo_module >= 0 ? editor_effect.systems [ 0 ].tree.items [ static_cast < size_t > ( gizmo_module ) ].id : 0;

	int32_t gizmo_cp = -1;
	int32_t found_vector = editor_gizmo_vector ( gizmo_cp );
	const float gizmo_shift [ 3 ] = { 1.0f, -2.0f, 0.5f };
	bool gizmo_moved = found_vector >= 0 && editor_gizmo_move ( gizmo_shift );
	const assets::kv3_tree& moved_tree = editor_effect.systems [ 0 ].tree;
	double moved_x = found_vector >= 0 ? moved_tree.items [ static_cast < size_t > ( moved_tree.items [ static_cast < size_t > ( found_vector ) ].children [ 0 ] ) ].real : 0.0;
	double moved_y = found_vector >= 0 ? moved_tree.items [ static_cast < size_t > ( moved_tree.items [ static_cast < size_t > ( found_vector ) ].children [ 1 ] ) ].real : 0.0;

	editor_scale_vector ( editor_effect.systems [ 0 ].tree, found_vector, 0, moved_x, moved_x * 2.0 );

	double scaled_z = found_vector >= 0 ? moved_tree.items [ static_cast < size_t > ( moved_tree.items [ static_cast < size_t > ( found_vector ) ].children [ 2 ] ) ].real : 0.0;

	editor_go ( gizmo_state );

	double undone_x = found_vector >= 0 ? editor_effect.systems [ 0 ].tree.items [ static_cast < size_t > ( editor_effect.systems [ 0 ].tree.items [ static_cast < size_t > ( found_vector ) ].children [ 0 ] ) ].real : 0.0;

	editor_item = 0;
	verify ( found_vector == gizmo_vector && gizmo_cp == 0 && gizmo_moved && moved_x > 2.999 && moved_x < 3.001 && moved_y > 1.999 && moved_y < 2.001 && scaled_z > 16.999 && scaled_z < 17.001 && undone_x > 1.999 && undone_x < 2.001, L"the viewport gizmo moves a module's offset vector, linked parts scale together, and undo restores it" );

	editor_presets = assets::kv3_tree ( );
	editor_presets_loaded = true;
	editor_new_template ( static_cast < int32_t > ( effect_template::SPARKS ) );

	assets::kv3_tree& preset_tree = editor_effect.systems [ 0 ].tree;
	int32_t preset_ops = assets::tree_child ( preset_tree, preset_tree.root, L"m_Operators" );
	int32_t preset_source = preset_ops >= 0 && !preset_tree.items [ static_cast < size_t > ( preset_ops ) ].children.empty ( ) ? preset_tree.items [ static_cast < size_t > ( preset_ops ) ].children [ 0 ] : -1;
	base::text preset_class ( preset_source >= 0 ? assets::tree_string ( preset_tree, preset_source, L"_class" ) : L"" );

	editor_item = preset_source >= 0 ? preset_tree.items [ static_cast < size_t > ( preset_source ) ].id : 0;

	bool preset_saved = editor_save_user_preset ( ) && editor_save_user_preset ( );
	bool preset_named = editor_user_preset_count ( ) == 2 && !base::same_text ( editor_user_preset_name ( 0 ), editor_user_preset_name ( 1 ) );
	base::list < char > preset_text;
	assets::kv3_tree preset_back;
	base::text preset_problem;

	assets::kv3_write_text ( editor_presets, preset_text );

	bool preset_reads = assets::kv3_read_text ( reinterpret_cast < const uint8_t* > ( preset_text.data ( ) ), static_cast < uint64_t > ( preset_text.count ( ) ), preset_back, preset_problem ) && presets_entry ( preset_back, 1 ) >= 0 && presets_entry ( preset_back, 2 ) < 0;

	editor_new_template ( static_cast < int32_t > ( effect_template::SMOKE ) );

	const assets::kv3_tree& applied_tree = editor_effect.systems [ 0 ].tree;
	int32_t applied_ops = assets::tree_child ( applied_tree, applied_tree.root, L"m_Operators" );
	int32_t ops_before = applied_ops >= 0 ? applied_tree.items [ static_cast < size_t > ( applied_ops ) ].children.count ( ) : 0;
	bool preset_applied = editor_apply_user_preset ( 0 );
	int32_t applied_item = assets::tree_find_id ( editor_effect.systems [ 0 ].tree, editor_item );
	bool preset_class_kept = applied_item >= 0 && base::same_text ( assets::tree_string ( editor_effect.systems [ 0 ].tree, applied_item, L"_class" ), preset_class.get ( ) );
	int32_t ops_after = assets::tree_child ( editor_effect.systems [ 0 ].tree, editor_effect.systems [ 0 ].tree.root, L"m_Operators" );
	bool preset_grew = ops_after >= 0 && editor_effect.systems [ 0 ].tree.items [ static_cast < size_t > ( ops_after ) ].children.count ( ) == ops_before + 1;
	bool preset_deleted = editor_delete_user_preset ( 0 ) && editor_user_preset_count ( ) == 1;

	editor_presets = assets::kv3_tree ( );
	editor_item = 0;
	verify ( preset_source >= 0 && preset_saved && preset_named && preset_reads && preset_applied && preset_class_kept && preset_grew && preset_deleted, L"a module saved as a user preset round-trips through KV3 text, adds to another effect and can be deleted" );

	editor_new_template ( static_cast < int32_t > ( effect_template::SMOKE ) );
	editor_apply_preset ( 4 );

	assets::kv3_tree& drop_tree = editor_effect.systems [ 0 ].tree;
	int32_t drop_module = assets::tree_find_id ( drop_tree, editor_item );
	int32_t drop_vector = drop_module >= 0 ? assets::tree_child ( drop_tree, drop_module, L"m_ColorMin" ) : -1;
	const double drop_rgb [ 3 ] = { 12.0, 140.0, 251.0 };

	editor_eyedrop = drop_vector >= 0 ? drop_tree.items [ static_cast < size_t > ( drop_vector ) ].id : 0;

	bool dropped = editor_eyedrop && editor_eyedrop_apply ( drop_rgb );
	const assets::kv3_tree& dropped_tree = editor_effect.systems [ 0 ].tree;
	bool drop_values = drop_vector >= 0;

	for ( int32_t k = 0; drop_values && k < 3; k++ ) {

		const assets::kv3_item& part = dropped_tree.items [ static_cast < size_t > ( dropped_tree.items [ static_cast < size_t > ( drop_vector ) ].children [ static_cast < size_t > ( k ) ] ) ];
		double value = part.kind == assets::kv3_kind::REAL ? part.real : static_cast < double > ( part.integer );

		drop_values = value > drop_rgb [ k ] - 0.01 && value < drop_rgb [ k ] + 0.01;

	}

	editor_item = 0;
	verify ( dropped && drop_values && editor_eyedrop == 0, L"the eyedropper writes a picked particle colour into the colour field and ends" );

	editor_new_template ( static_cast < int32_t > ( effect_template::SPARKS ) );

	assets::kv3_tree merge_ours = editor_effect.systems [ 0 ].tree;

	editor_new_template ( static_cast < int32_t > ( effect_template::SMOKE ) );

	assets::kv3_tree merge_theirs = editor_effect.systems [ 0 ].tree;
	base::text merge_note;
	base::text merge_same;

	merge_conflicts ( merge_ours, merge_theirs, merge_note );

	assets::kv3_tree merge_empty = merge_theirs;
	int32_t empty_emitters = assets::tree_child ( merge_empty, merge_empty.root, L"m_Emitters" );
	int32_t empty_renderers = assets::tree_child ( merge_empty, merge_empty.root, L"m_Renderers" );

	if ( empty_emitters >= 0 )
		assets::tree_remove ( merge_empty, empty_emitters );

	if ( empty_renderers >= 0 )
		assets::tree_remove ( merge_empty, empty_renderers );

	int32_t empty_max = assets::tree_child ( merge_empty, merge_empty.root, L"m_nMaxParticles" );

	if ( empty_max < 0 )
		empty_max = assets::tree_add ( merge_empty, merge_empty.root, -1, assets::kv3_kind::INTEGER, L"m_nMaxParticles" );

	assets::tree_set_number ( merge_empty, empty_max, assets::tree_number ( merge_ours, merge_ours.root, L"m_nMaxParticles", 1000.0 ) );
	merge_conflicts ( merge_ours, merge_empty, merge_same );
	verify ( base::contains_folded ( merge_note.get ( ), L"emitters" ) && base::contains_folded ( merge_note.get ( ), L"renderers" ) && merge_same.empty ( ), L"merging flags two emitter sets, stacked renderers and different max particles, and nothing when they do not clash" );

	base::list < const wchar_t* > index_paths;
	base::list < base::text > index_words;
	base::list < uint8_t > index_ready;
	base::list < uint8_t > index_bytes;

	index_paths.push ( L"particles/a.vpcf_c" );
	index_paths.push ( L"particles/b.vpcf_c" );
	index_words.emplace ( ).set ( L"C_OP_Decay materials/x.vtex \x00E9t\x00E9\ttab" );
	index_words.emplace ( ).set ( L"" );
	index_ready.push ( import_loads );
	index_ready.push ( import_missing );

	uint64_t index_key = import_index_key ( index_paths );

	import_index_write ( index_key, index_words, index_ready, index_bytes );

	base::list < base::text > index_back;
	base::list < uint8_t > index_flags;

	index_back.resize ( 2 );
	index_flags.fill ( 2, 0 );

	bool index_read = import_index_read ( reinterpret_cast < const char* > ( index_bytes.data ( ) ), static_cast < int64_t > ( index_bytes.count ( ) ), index_key, index_back, index_flags );
	bool index_same = index_read && base::same_text ( index_back [ 0 ].get ( ), L"C_OP_Decay materials/x.vtex \x00E9t\x00E9 tab" ) && index_flags [ 0 ] == import_loads && index_flags [ 1 ] == import_missing;

	index_paths.push ( L"particles/c.vpcf_c" );

	bool index_stale = !import_index_read ( reinterpret_cast < const char* > ( index_bytes.data ( ) ), static_cast < int64_t > ( index_bytes.count ( ) ), import_index_key ( index_paths ), index_back, index_flags );

	verify ( index_same && index_stale, L"the game particle contents index is cached on disk and ignored once the archive changes" );

	verify ( delay_set && written > 0.499 && written < 0.501 && moved > 0.499f && moved < 0.501f && waits && restored_delay > 0.079f && restored_delay < 0.081f, L"dragging a child's start on the timeline writes m_flDelay, moves its lane, and undoes" );

	base::list < wchar_t > reply;

	reply.resize ( 65536 );

	auto tool_call = [ & ] ( const char* name, const plugin::mcp_argument* arguments, int32_t given ) {

		for ( int32_t k = 0; k < mcp_tool_count ( ); k++ )
			if ( base::same_text ( mcp_tool ( k )->name, name ) )
				return mcp_call ( k, arguments, given, reply.data ( ), reply.count ( ) );

		return false;

	};

	const plugin::mcp_argument make [ 2 ] = { { L"template", L"sparks" }, { L"name", L"mcp_test" } };
	const plugin::mcp_argument setting [ 4 ] = { { L"system", L"0" }, { L"module", L"0" }, { L"key", L"m_nParticlesToEmit" }, { L"value", L"75" } };
	const plugin::mcp_argument preset_args [ 1 ] = { { L"preset", L"drag" } };
	const plugin::mcp_argument run_args [ 1 ] = { { L"seconds", L"0.3" } };

	bool made = tool_call ( "particle_new", make, 2 ) && base::same_text ( editor_effect.systems [ 0 ].path.get ( ), L"particles/mcp_test.vpcf" );
	bool set_ok = tool_call ( "particle_set", setting, 4 ) && assets::tree_number ( editor_effect.systems [ 0 ].tree, module_at ( L"m_Emitters", 0 ), L"m_nParticlesToEmit", 0.0 ) == 75.0;
	bool preset_ok = tool_call ( "particle_preset", preset_args, 1 );
	bool ran = tool_call ( "particle_simulate", run_args, 1 ) && assets::live_particles ( editor_scene ) == 75;
	bool undone = tool_call ( "particle_undo", nullptr, 0 ) && editor_effect.at == 1;

	verify ( made && set_ok && preset_ok && ran && undone, L"the MCP tools create, edit, simulate and undo an effect" );

	base::list < uint8_t > sample;
	base::list < uint8_t > squeezed;
	base::list < uint8_t > restored;
	uint32_t noise = 12345;

	for ( int32_t i = 0; i < 70000; i++ ) {

		noise = noise * 1103515245u + 12345u;
		sample.push ( i % 700 < 500 ? static_cast < uint8_t > ( i % 37 ) : static_cast < uint8_t > ( noise >> 24 ) );

	}

	base::deflate_zlib ( sample.data ( ), sample.size ( ), squeezed );

	bool inflated = base::inflate_zlib ( squeezed.data ( ), static_cast < uint64_t > ( squeezed.count ( ) ), restored, static_cast < uint64_t > ( sample.count ( ) ) ) && restored.count ( ) == sample.count ( );

	for ( int32_t i = 0; inflated && i < sample.count ( ); i++ )
		inflated = restored [ static_cast < size_t > ( i ) ] == sample [ static_cast < size_t > ( i ) ];

	verify ( inflated && squeezed.count ( ) < sample.count ( ) / 2, L"the deflate writer round-trips through inflate and compresses repeated data" );

	render::bit_writer golomb;

	render::bits_ue ( golomb, 0 );
	render::bits_ue ( golomb, 3 );
	render::bits_se ( golomb, -1 );
	render::bits_align ( golomb );

	base::list < uint8_t > raw;
	base::list < uint8_t > escaped;

	raw.push ( 0 );
	raw.push ( 0 );
	raw.push ( 1 );
	render::nal_escape ( raw, 0x65, escaped );

	render::video_writer clip;
	base::list < uint8_t > clip_pixels;
	base::list < uint8_t > clip_file;

	clip_pixels.fill ( 40 * 24 * 4, 128 );

	bool began = render::video_begin ( clip, 40, 24, 30 );

	render::video_frame ( clip, clip_pixels.data ( ) );
	render::video_frame ( clip, clip_pixels.data ( ) );
	render::video_finish ( clip, clip_file );

	auto has_box = [ & ] ( const char* tag ) {

		for ( int32_t k = 0; k + 4 <= clip_file.count ( ); k++ )
			if ( clip_file [ static_cast < size_t > ( k ) ] == static_cast < uint8_t > ( tag [ 0 ] ) && clip_file [ static_cast < size_t > ( k + 1 ) ] == static_cast < uint8_t > ( tag [ 1 ] ) && clip_file [ static_cast < size_t > ( k + 2 ) ] == static_cast < uint8_t > ( tag [ 2 ] ) && clip_file [ static_cast < size_t > ( k + 3 ) ] == static_cast < uint8_t > ( tag [ 3 ] ) )
				return true;

		return false;

	};

	verify ( golomb.bytes.count ( ) == 2 && golomb.bytes [ 0 ] == 0x91 && golomb.bytes [ 1 ] == 0x80 && escaped.count ( ) == 5 && escaped [ 3 ] == 3, L"H.264 exp-Golomb codes and emulation prevention are written correctly" );
	verify ( began && clip.padded_width == 48 && clip.padded_height == 32 && clip.sizes.count ( ) == 2 && clip.sps [ 0 ] == 0x67 && clip.sps [ 1 ] == 66 && has_box ( "ftyp" ) && has_box ( "mdat" ) && has_box ( "moov" ) && has_box ( "avcC" ) && has_box ( "stsz" ) && has_box ( "stss" ), L"the MP4 writer pads to whole macroblocks and writes every box a player needs" );

#ifdef PLUMB_HARNESS

	base::list < wchar_t > video_report;

	video_report.fill ( 2048, 0 );
	verify ( render::video_self_test ( video_report.data ( ), video_report.count ( ), owner ? owner->argument ( L"--video-dump" ) : nullptr ) == 0, L"the H.264 encoder round-trips through the independent decoder" );
	notes.add ( video_report.data ( ) ).add ( L"\n" );

#endif

	double typed = 0.0;
	double broken = 0.0;

	verify ( base::evaluate ( L"2*60", typed ) && typed == 120.0 && base::evaluate ( L" (1 + 2) * -3 ", typed ) && typed == -9.0 && base::evaluate ( L"3e2/4", typed ) && typed == 75.0 && !base::evaluate ( L"1/0", broken ) && !base::evaluate ( L"2*", broken ), L"number fields evaluate typed sums and reject broken ones" );

	float line_keys [ 2 ] [ 4 ] = { { 0.0f, 0.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f } };

	verify ( math::abs ( assets::particle_curve ( line_keys, 2, 0.25f ) - 0.25f ) < 1e-5f && assets::particle_curve ( line_keys, 2, -1.0f ) == 0.0f && assets::particle_curve ( line_keys, 2, 2.0f ) == 1.0f, L"a straight curve evaluates to its input and clamps at both ends" );

	assets::kv3_tree scratch;
	assets::kv3_item& scratch_root = scratch.items.emplace ( );

	scratch_root.kind = assets::kv3_kind::OBJECT;
	scratch.root = 0;

	int32_t curve = assets::tree_add ( scratch, scratch.root, -1, assets::kv3_kind::OBJECT, L"m_Curve" );
	float shape [ 3 ] [ 4 ] = { { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.5f, 2.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f, 0.0f } };
	float back [ 4 ] [ 4 ] = { };
	int32_t back_items [ 4 ] = { };

	curve_rebuild ( scratch, curve, shape, 3, L"CURVE_TANGENT_SPLINE" );
	curve_smooth ( scratch, assets::tree_child ( scratch, curve, L"m_tangents" ), shape, 3 );

	int32_t read_keys = curve_read ( scratch, assets::tree_child ( scratch, curve, L"m_spline" ), back, back_items, 4 );

	verify ( read_keys == 3 && back [ 1 ] [ 0 ] == 0.5f && back [ 1 ] [ 1 ] == 2.0f && shape [ 1 ] [ 2 ] == 0.0f && shape [ 0 ] [ 3 ] == 4.0f && scratch.items [ static_cast < size_t > ( scratch.items [ static_cast < size_t > ( assets::tree_child ( scratch, curve, L"m_vDomainMaxs" ) ) ].children [ 1 ] ) ].real == 2.0 &&math::abs ( assets::particle_curve ( shape, 3, 0.5f ) - 2.0f ) < 1e-5f, L"curve keys are written in the game layout and smoothed as splines" );

	int32_t stops = assets::tree_add ( scratch, scratch.root, -1, assets::kv3_kind::ARRAY, L"m_Stops" );
	float white [ 3 ] = { 255.0f, 255.0f, 255.0f };
	float black [ 3 ] = { 0.0f, 0.0f, 0.0f };
	float middle [ 3 ] = { };
	float stop_values [ 4 ] [ 4 ] = { };
	int32_t stop_items [ 4 ] = { };

	gradient_add_stop ( scratch, stops, 1.0f, black );
	gradient_add_stop ( scratch, stops, 0.0f, white );

	int32_t stop_count = gradient_read ( scratch, stops, stop_values, stop_items, 4 );

	gradient_color ( stop_values, stop_count, 0.5f, middle );
	gradient_add_stop ( scratch, stops, 0.5f, middle );
	stop_count = gradient_read ( scratch, stops, stop_values, stop_items, 4 );
	verify ( stop_count == 3 && stop_values [ 0 ] [ 0 ] == 0.0f && stop_values [ 1 ] [ 0 ] == 0.5f && math::abs ( middle [ 0 ] - 127.5f ) < 0.01f && stop_values [ 1 ] [ 1 ] == 128.0f, L"gradient stops stay in order and new stops take the colour under them" );

	assets::kv3_tree& settings = editor_effect.systems [ 0 ].tree;
	const assets::schema_class* definition = assets::schema_find ( editor_schema, L"CParticleSystemDefinition" );
	const assets::schema_param* limit = assets::schema_find_param ( definition, L"m_nMaxParticles" );
	int32_t limit_item = assets::tree_child ( settings, settings.root, L"m_nMaxParticles" );

	if ( limit && limit_item >= 0 ) {

		int32_t place = assets::tree_position ( settings, limit_item );

		assets::tree_set_number ( settings, limit_item, 12345.0 );

		bool changed = !editor_is_default ( settings, limit_item, *limit );
		bool reset = editor_reset_value ( settings, assets::tree_child ( settings, settings.root, L"m_nMaxParticles" ), *limit );
		int32_t again = assets::tree_child ( settings, settings.root, L"m_nMaxParticles" );

		verify ( changed && reset && again >= 0 && editor_is_default ( settings, again, *limit ) && assets::tree_position ( settings, again ) == place, L"a changed field shows as changed and resets to its default in place" );

	} else
		verify ( false, L"the system definition lists a max particles default" );

	layout::dock panes;
	layout::pane_spec left_spec = { "left", L"Left", layout::edge::LEFT, 0, 300.0f, 200.0f, 30.0f };
	layout::pane_spec right_spec = { "right", L"Right", layout::edge::RIGHT, 0, 340.0f, 240.0f, 30.0f };
	layout::pane_spec bottom_spec = { "bottom", L"Bottom", layout::edge::BOTTOM, 0, 170.0f, 96.0f, 30.0f };

	panes.name = "test_dock";
	panes.center_width = 300.0f;
	panes.center_height = 180.0f;

	int32_t left_pane = layout::add_pane ( panes, left_spec );
	int32_t right_pane = layout::add_pane ( panes, right_spec );
	int32_t bottom_pane = layout::add_pane ( panes, bottom_spec );

	layout::arrange ( panes, math::rect ( 0.0f, 0.0f, 1000.0f, 600.0f ) );

	bool placed = panes.panes [ left_pane ].area.w == 300.0f && panes.panes [ right_pane ].area.x == 660.0f && panes.center.w == 360.0f && panes.panes [ bottom_pane ].area.h == 170.0f && panes.center.h == 430.0f;

	layout::arrange ( panes, math::rect ( 0.0f, 0.0f, 700.0f, 600.0f ) );

	float side_total = panes.panes [ left_pane ].area.w + panes.panes [ right_pane ].area.w;
	bool shrunk = math::abs ( side_total + panes.center.w - 700.0f ) < 0.01f && panes.center.w >= 299.9f && panes.panes [ left_pane ].area.w > 150.0f && panes.panes [ right_pane ].area.w > panes.panes [ left_pane ].area.w;

	verify ( placed && shrunk, L"docked panes take their sizes and shrink in proportion when the window narrows" );

	layout::drop onto_left;

	onto_left.side = layout::edge::LEFT;
	onto_left.slot = 0;
	onto_left.valid = true;
	layout::move_pane ( panes, right_pane, onto_left );
	layout::arrange ( panes, math::rect ( 0.0f, 0.0f, 1000.0f, 600.0f ) );

	bool stacked = panes.panes [ right_pane ].side == layout::edge::LEFT && panes.panes [ right_pane ].area.x == 0.0f && math::abs ( panes.panes [ left_pane ].area.h + panes.panes [ right_pane ].area.h - 600.0f ) < 0.01f;

	layout::drop to_right;

	to_right.side = layout::edge::RIGHT;
	to_right.valid = true;
	layout::move_pane ( panes, bottom_pane, to_right );
	layout::arrange ( panes, math::rect ( 0.0f, 0.0f, 1000.0f, 600.0f ) );

	bool turned = panes.panes [ bottom_pane ].side == layout::edge::RIGHT && panes.panes [ bottom_pane ].area.h == 600.0f && panes.panes [ bottom_pane ].area.right ( ) == 1000.0f;

	verify ( stacked && turned, L"a pane dropped on another stacks with it, and one dropped on an empty edge docks there" );

	base::writer saved;
	base::list < char > saved_text;

	layout::write ( panes, saved );

	for ( const wchar_t* at = saved.text ( ); *at; at++ )
		saved_text.push ( static_cast < char > ( *at ) );

	saved_text.push ( 0 );

	layout::dock reloaded;

	reloaded.name = "test_dock";
	layout::add_pane ( reloaded, left_spec );
	layout::add_pane ( reloaded, right_spec );
	layout::add_pane ( reloaded, bottom_spec );
	layout::read ( reloaded, saved_text.data ( ) );

	bool same_layout = true;

	for ( int32_t i = 0; i < 3; i++ )
		same_layout = same_layout && reloaded.panes [ i ].side == panes.panes [ i ].side && reloaded.panes [ i ].slot == panes.panes [ i ].slot && reloaded.panes [ i ].size == panes.panes [ i ].size;

	verify ( same_layout, L"a saved pane layout reads back the same sides, slots and sizes" );

	base::writer line;

	line.add ( notes.text ( ) ).add ( L"particles: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );

	int32_t length = line.size ( ) < room - 1 ? line.size ( ) : room - 1;

	for ( int32_t i = 0; i < length; i++ )
		report [ i ] = line.text ( ) [ i ];

	report [ length ] = 0;
	editor_open = false;

	return failed;

}

bool particles::editor::claims ( const wchar_t* path ) const {

	return base::ends_with_folded ( path, L".vpcf" ) || base::ends_with_folded ( path, L".vpcf_c" );

}

bool particles::editor::open ( const wchar_t* path ) {

	sync ( );
	editor_load_schema ( );
	editor_stage.source = archive_service ( );

	return editor_open_file ( path );

}

bool particles::editor::harness ( ) {

#ifdef PLUMB_HARNESS

	return owner && ( harness::schema_mode ( *owner ) || harness::edit_mode ( *this, *owner ) || harness::edit_all_mode ( *this, *owner ) || harness::particle_models_all_mode ( *owner ) );

#else

	return false;

#endif

}

void* particles::editor::service ( const wchar_t* name ) {

	return base::same_text ( name, services::particle_editor_name ) ? static_cast < services::particle_editing* > ( this ) : nullptr;

}

bool particles::editor::open_entry ( int32_t entry ) {

	sync ( );
	editor_stage.source = archive_service ( );

	return editor_open_entry ( entry );

}

services::archive_access* particles::editor::archive_service ( ) const {

	if ( editor_archive_override )
		return editor_archive_override;

	return owner ? static_cast < services::archive_access* > ( owner->service ( services::archive_name ) ) : nullptr;

}

int32_t particles::editor::archive_count ( ) const {

	services::archive_access* source = archive_service ( );

	return source && source->archive ( ) ? source->archive ( )->entries.count ( ) : 0;

}

const wchar_t* particles::editor::archive_path ( int32_t entry ) const {

	services::archive_access* source = archive_service ( );

	if ( !source || !source->archive ( ) || entry < 0 || entry >= source->archive ( )->entries.count ( ) )
		return L"";

	return source->archive ( )->entries [ static_cast < size_t > ( entry ) ].path.get ( );

}

int32_t particles::editor::archive_find ( const wchar_t* path ) const {

	services::archive_access* source = archive_service ( );

	return source ? source->find ( path ) : -1;

}

bool particles::editor::archive_extract ( int32_t entry, base::list < uint8_t >& out ) const {

	services::archive_access* source = archive_service ( );

	return source && source->extract ( entry, out );

}

int32_t particles::editor::archive_pick ( ) const {

	services::archive_access* source = archive_service ( );

	return source ? source->picked ( ) : -1;

}

plugin::tool* particles::create ( uint32_t version ) {

	return version == plugin::api_version ? new editor ( ) : nullptr;

}