#include "plugins/particles/core/core.h"
#include "plugins/particles/harness/schema/schema.h"
#include "platform/keys/keys.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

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
	editor_stage.render ( editor_scene, editor_player, editor_camera, preview_frame, editor_dark_backdrop ? render::color ( 0.085f, 0.09f, 0.1f ) : ink ( tone::SUNKEN ) );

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

	if ( key_control && !key_alt && ( code == 'Z' || code == 'Y' ) && !owner->editing ( ) ) {

		editor_go ( code == 'Z' && !key_shift ? editor_effect.at - 1 : editor_effect.at + 1 );

		return true;

	}

	return false;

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
		else
			show_particle_editor ( );

	} else if ( base::same_text ( word, L"edititem" ) ) {

		int32_t wanted = static_cast < int32_t > ( line.whole ( ) );
		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t seen = 0;

		editor_item = 0;

		for ( const assets::kv3_item& item : tree.items )
			if ( item.alive && item.kind == assets::kv3_kind::OBJECT && item.parent >= 0 && seen++ == wanted )
				editor_item = item.id;

	} else if ( base::same_text ( word, L"editlibrary" ) ) {

		wchar_t query [ 200 ] = { };

		line.next ( query, 200 );
		editor_tree_mode = 1;
		set_field_text ( editor_library_query, base::same_text ( query, L"-" ) ? L"" : query );

	} else if ( base::same_text ( word, L"editadd" ) ) {

		wchar_t name [ 200 ] = { };

		line.next ( name, 200 );
		editor_add_module ( name );

	} else if ( base::same_text ( word, L"editenum" ) ) {

		wchar_t key_name [ 200 ] = { };

		line.next ( key_name, 200 );

		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
		int32_t picked = editor_item ? assets::tree_find_id ( tree, editor_item ) : tree.root;
		int32_t found = assets::tree_child ( tree, picked, key_name );

		editor_enum_open = found >= 0 ? tree.items [ static_cast < size_t > ( found ) ].id : 0;

	} else if ( base::same_text ( word, L"editunset" ) )
		editor_unset_open = !editor_unset_open;
	else if ( base::same_text ( word, L"edithistory" ) )
		editor_history = !editor_history;
	else if ( base::same_text ( word, L"editbackdrop" ) )
		editor_dark_backdrop = !editor_dark_backdrop;
	else
		return false;

	return true;

}

bool particles::editor::harness ( ) {

#ifdef PLUMB_HARNESS

	return owner && harness::schema_mode ( *owner );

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