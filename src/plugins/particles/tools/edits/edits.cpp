#include "plugins/particles/tools/edits/edits.h"
#include "plugins/particles/tools/document/document.h"
#include "plugins/particles/views/tree/tree.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"
#include "assets/kv3_text/kv3_text.h"

int32_t particles::section_of_class ( const assets::particle_schema& schema, const wchar_t* name ) {

	const assets::schema_class* owner = assets::schema_find ( schema, name );

	if ( owner )
		return assets::schema_section_index ( owner->section.get ( ) );

	if ( !name )
		return -1;

	int32_t length = base::text_length ( name );

	if ( base::starts_with ( name, length, L"C_INIT_" ) )
		return 2;

	if ( base::starts_with ( name, length, L"C_OP_Render" ) )
		return 4;

	if ( base::contains_folded ( name, L"Emitter" ) )
		return 1;

	return base::starts_with ( name, length, L"C_OP_" ) ? 3 : -1;

}

void particles::editor_scale_vector ( assets::kv3_tree& tree, int32_t vector, int32_t part, double before, double after ) {

	if ( vector < 0 || vector >= static_cast < int32_t > ( tree.items.count ( ) ) )
		return;

	base::list < int32_t > parts = tree.items [ static_cast < size_t > ( vector ) ].children;
	double ratio = before > 1e-9 || before < -1e-9 ? after / before : 0.0;
	bool scaled = before > 1e-9 || before < -1e-9;

	for ( int32_t k = 0; k < parts.count ( ); k++ ) {

		assets::kv3_item& node = tree.items [ static_cast < size_t > ( parts [ static_cast < size_t > ( k ) ] ) ];

		if ( node.kind != assets::kv3_kind::REAL && node.kind != assets::kv3_kind::INTEGER )
			continue;

		bool whole = node.kind == assets::kv3_kind::INTEGER;
		double value = whole ? static_cast < double > ( node.integer ) : node.real;
		double made = k == part ? after : scaled ? value * ratio : value + ( after - before );

		if ( whole )
			made = static_cast < double > ( static_cast < int64_t > ( made >= 0.0 ? made + 0.5 : made - 0.5 ) );

		assets::tree_set_number ( tree, parts [ static_cast < size_t > ( k ) ], made );

	}

}

bool particles::editor::editor_vector_linked ( uint32_t id ) const {

	for ( uint32_t linked : editor_vector_links )
		if ( linked == id )
			return true;

	return false;

}

int32_t particles::section_of_list ( const assets::kv3_tree& tree, int32_t list ) {

	if ( list < 0 || list >= tree.items.count ( ) || tree.items [ static_cast < size_t > ( list ) ].parent != tree.root )
		return -1;

	const wchar_t* key = tree.items [ static_cast < size_t > ( list ) ].key.get ( );

	for ( int32_t s = 0; s < assets::schema_section_count; s++ )
		if ( base::same_text ( key, assets::schema_section_keys [ s ] ) )
			return s;

	return base::same_text ( key, L"m_Children" ) ? editor_children_section : -1;

}

bool particles::editor::editor_editable ( ) const {

	return editor_system >= 0 && editor_system < editor_effect.systems.count ( ) && !editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked;

}

int32_t particles::editor::editor_selected ( ) const {

	if ( !editor_item || editor_system < 0 || editor_system >= editor_effect.systems.count ( ) )
		return -1;

	return assets::tree_find_id ( editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree, editor_item );

}

bool particles::editor::editor_read_only ( ) {

	if ( editor_editable ( ) )
		return false;

	log ( plugin::note::WARN, L"Linked game systems are read-only. Fork the system to edit it." );

	return true;

}

void particles::editor::editor_move_module ( int32_t delta ) {

	int32_t item = editor_selected ( );

	if ( item < 0 || editor_read_only ( ) )
		return;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t list = tree.items [ static_cast < size_t > ( item ) ].parent;
	int32_t at = assets::tree_position ( tree, item );
	int32_t count = list >= 0 ? tree.items [ static_cast < size_t > ( list ) ].children.count ( ) : 0;

	if ( section_of_list ( tree, list ) < 0 || at + delta < 0 || at + delta >= count )
		return;

	assets::tree_move ( tree, item, list, at + delta );
	editor_changed ( delta < 0 ? L"Move up" : L"Move down", 0 );

}

void particles::editor::editor_place_module ( uint32_t id, int32_t list, int32_t position ) {

	if ( editor_read_only ( ) )
		return;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t item = assets::tree_find_id ( tree, id );

	if ( item < 0 || tree.items [ static_cast < size_t > ( item ) ].parent != list )
		return;

	int32_t at = assets::tree_position ( tree, item );
	int32_t target = position > at ? position - 1 : position;

	if ( target == at )
		return;

	assets::tree_move ( tree, item, list, target );
	editor_changed ( L"Reorder", 0 );

}

void particles::editor::editor_copy_module ( ) {

	int32_t item = editor_selected ( );

	if ( item < 0 )
		return;

	const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;

	editor_clip = assets::kv3_tree ( );
	editor_clip_section = section_of_list ( tree, tree.items [ static_cast < size_t > ( item ) ].parent );
	assets::tree_clone ( tree, item, editor_clip, -1, -1 );
	editor_clip_ready = editor_clip.root >= 0 && editor_clip_section >= 0;

}

void particles::editor::editor_paste_module ( ) {

	if ( !editor_clip_ready || editor_read_only ( ) )
		return;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	const wchar_t* key = editor_clip_section == editor_children_section ? L"m_Children" : assets::schema_section_keys [ editor_clip_section ];
	int32_t list = assets::tree_child ( tree, tree.root, key );

	if ( list < 0 )
		list = assets::tree_add ( tree, tree.root, -1, assets::kv3_kind::ARRAY, key );

	int32_t selected = editor_selected ( );
	int32_t position = selected >= 0 && tree.items [ static_cast < size_t > ( selected ) ].parent == list ? assets::tree_position ( tree, selected ) + 1 : -1;
	int32_t made = assets::tree_clone ( editor_clip, editor_clip.root, tree, list, position );

	if ( made < 0 )
		return;

	editor_item = tree.items [ static_cast < size_t > ( made ) ].id;
	editor_changed ( L"Paste", 0 );

}

void particles::editor::editor_duplicate_module ( ) {

	int32_t item = editor_selected ( );

	if ( item < 0 || editor_read_only ( ) )
		return;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t list = tree.items [ static_cast < size_t > ( item ) ].parent;

	if ( section_of_list ( tree, list ) < 0 )
		return;

	int32_t made = assets::tree_clone ( tree, item, tree, list, assets::tree_position ( tree, item ) + 1 );

	if ( made < 0 )
		return;

	editor_item = tree.items [ static_cast < size_t > ( made ) ].id;
	editor_changed ( L"Duplicate", 0 );

}

void particles::editor::editor_delete_selected ( ) {

	int32_t item = editor_selected ( );

	if ( item < 0 || editor_read_only ( ) )
		return;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t list = tree.items [ static_cast < size_t > ( item ) ].parent;

	if ( section_of_list ( tree, list ) < 0 )
		return;

	const base::list < int32_t >& siblings = tree.items [ static_cast < size_t > ( list ) ].children;
	int32_t at = assets::tree_position ( tree, item );
	int32_t next = at + 1 < siblings.count ( ) ? siblings [ static_cast < size_t > ( at + 1 ) ] : ( at > 0 ? siblings [ static_cast < size_t > ( at - 1 ) ] : -1 );
	uint32_t next_id = next >= 0 ? tree.items [ static_cast < size_t > ( next ) ].id : 0;

	assets::tree_remove ( tree, item );
	editor_item = next_id;
	editor_changed ( L"Delete", 0 );

}

void particles::editor::editor_toggle_module ( uint32_t id ) {

	if ( editor_read_only ( ) )
		return;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t item = assets::tree_find_id ( tree, id );

	if ( item < 0 )
		return;

	int32_t section = section_of_list ( tree, tree.items [ static_cast < size_t > ( item ) ].parent );
	const wchar_t* key = section == editor_children_section ? L"m_bDisableChild" : L"m_bDisableOperator";
	int32_t flag = assets::tree_child ( tree, item, key );
	bool disabled = flag >= 0 && assets::tree_number ( tree, flag, nullptr, 0.0 ) > 0.5;

	if ( flag < 0 )
		flag = assets::tree_add ( tree, item, -1, assets::kv3_kind::BOOLEAN, key );

	assets::tree_set_bool ( tree, flag, !disabled );
	editor_changed ( disabled ? L"Enable" : L"Disable", 0 );

}

void particles::editor::editor_new_child ( ) {

	if ( editor_read_only ( ) || editor_effect.systems.count ( ) >= editor_system_limit )
		return;

	base::writer path;
	int32_t number = 1;

	auto make_path = [ & ] ( ) {

		path.clear ( );

		const wchar_t* base_path = editor_effect.systems [ 0 ].path.get ( );

		if ( base_path && *base_path ) {

			for ( const wchar_t* at = base_path; *at && *at != L'.'; at++ )
				path.add ( *at );

		} else
			path.add ( L"particles/" ).add ( editor_effect.name.get ( ) );

		path.add ( L"_child" ).number ( number ).add ( L".vpcf" );

	};

	make_path ( );

	while ( assets::effect_find_system ( editor_effect, path.text ( ) ) >= 0 && number < 999 ) {

		number++;
		make_path ( );

	}

	assets::kv3_tree child_tree;
	assets::kv3_document document;

	default_system ( child_tree );
	assets::tree_to_document ( child_tree, document );

	if ( assets::effect_add_system ( editor_effect, path.text ( ), false, document ) < 0 )
		return;

	if ( editor_add_child_ref ( editor_system, path.text ( ) ) )
		editor_changed ( L"New child system", 0 );

}

void particles::editor::editor_prune_systems ( ) {

	base::list < uint8_t > reached;

	reached.resize ( static_cast < size_t > ( editor_effect.systems.count ( ) ) );

	if ( reached.empty ( ) )
		return;

	reached [ 0 ] = 1;

	for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

		if ( !reached [ static_cast < size_t > ( s ) ] )
			continue;

		base::list < base::text > children;

		assets::effect_children ( editor_effect.systems [ static_cast < size_t > ( s ) ], children );

		for ( const base::text& line : children ) {

			base::writer path;

			for ( const wchar_t* at = line.get ( ); *at && *at != L'|'; at++ )
				path.add ( *at );

			int32_t found = assets::effect_find_system ( editor_effect, path.text ( ) );

			if ( found >= 0 )
				reached [ static_cast < size_t > ( found ) ] = 1;

		}

	}

	for ( int32_t s = editor_effect.systems.count ( ) - 1; s > 0; s-- ) {

		if ( reached [ static_cast < size_t > ( s ) ] )
			continue;

		editor_effect.systems.remove_at ( static_cast < size_t > ( s ) );

		if ( s < editor_muted.count ( ) )
			editor_muted.remove_at ( static_cast < size_t > ( s ) );

		if ( editor_solo == s )
			editor_solo = -1;
		else if ( editor_solo > s )
			editor_solo--;

		if ( editor_system == s ) {

			editor_system = 0;
			editor_item = 0;

		} else if ( editor_system > s )
			editor_system--;

	}

}

int32_t particles::editor::editor_system_particles ( int32_t system ) const {

	int32_t total = 0;

	for ( const assets::particle_instance& instance : editor_scene.instances )
		if ( instance.entry == system )
			total += instance.particles.count ( );

	return total;

}

void particles::editor::editor_apply_visibility ( ) {

	editor_muted.resize ( static_cast < size_t > ( editor_effect.systems.count ( ) ) );

	for ( int32_t s = 0; s < editor_scene.entries.count ( ); s++ ) {

		bool muted = s < editor_muted.count ( ) && editor_muted [ static_cast < size_t > ( s ) ];

		editor_scene.entries [ static_cast < size_t > ( s ) ].hidden = editor_solo >= 0 ? s != editor_solo : muted;

		if ( s >= editor_effect.systems.count ( ) )
			continue;

		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( s ) ].tree;
		assets::particle_system& system = editor_scene.entries [ static_cast < size_t > ( s ) ].system;
		base::list < assets::particle_op >* lists [ 4 ] = { &system.pre_emission, &system.emitters, &system.initializers, &system.operators };

		for ( int32_t k = 0; k < editor_section_count; k++ ) {

			int32_t list = assets::tree_child ( tree, tree.root, editor_section_keys [ k ] );
			int32_t count = list >= 0 ? tree.items [ static_cast < size_t > ( list ) ].children.count ( ) : 0;
			bool solo_here = false;

			for ( int32_t i = 0; i < count; i++ )
				solo_here = solo_here || tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ] ) ].id == editor_module_solo;

			for ( int32_t i = 0; i < count; i++ ) {

				uint32_t id = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ] ) ].id;
				bool off = ( solo_here && id != editor_module_solo ) || editor_module_is_muted ( id );

				if ( k < 4 && i < lists [ k ]->count ( ) )
					( *lists [ k ] ) [ static_cast < size_t > ( i ) ].off = off;
				else if ( k == 4 && i < system.renderers.count ( ) )
					system.renderers [ static_cast < size_t > ( i ) ].off = off;

			}

		}

	}

}

bool particles::editor::editor_module_is_muted ( uint32_t id ) const {

	for ( uint32_t muted : editor_module_muted )
		if ( muted == id )
			return true;

	return false;

}

void particles::editor::editor_module_mute ( uint32_t id ) {

	for ( int32_t i = 0; i < editor_module_muted.count ( ); i++ ) {

		if ( editor_module_muted [ static_cast < size_t > ( i ) ] == id ) {

			editor_module_muted.remove_at ( static_cast < size_t > ( i ) );

			return;

		}

	}

	editor_module_muted.push ( id );

}

bool particles::editor::editor_module_warning ( const assets::kv3_tree& tree, int32_t item, int32_t section, base::writer& out ) const {

	const wchar_t* name = assets::tree_string ( tree, item, L"_class" );

	if ( section == editor_children_section ) {

		const wchar_t* path = assets::tree_string ( tree, item, L"m_ChildRef" );

		if ( !*path )
			out.add ( L"This child has no system set." );
		else if ( assets::effect_find_system ( editor_effect, path ) < 0 )
			out.add ( L"This child system was not found in the open archive." );

		return out.size ( ) > 0;

	}

	if ( !editor_simulated ( name, assets::schema_section_names [ section ] ) )
		out.add ( L"Not simulated in the preview yet. It is kept and saved as is." );
	else if ( section == assets::schema_section_count - 1 ) {

		int32_t texture = assets::tree_child ( tree, item, L"m_vecTexturesInput" );

		if ( texture < 0 && base::same_text ( name, L"C_OP_RenderSprites" ) )
			out.add ( L"No texture set; drawn as a soft round sprite." );

	}

	return out.size ( ) > 0;

}

bool particles::editor::editor_system_warning ( int32_t system, base::writer& out ) const {

	const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( system ) ].tree;
	int32_t emitters = assets::tree_child ( tree, tree.root, L"m_Emitters" );
	int32_t renderers = assets::tree_child ( tree, tree.root, L"m_Renderers" );

	if ( emitters < 0 || tree.items [ static_cast < size_t > ( emitters ) ].children.empty ( ) )
		out.add ( L"No emitter, so this system spawns no particles on its own." );
	else if ( renderers < 0 || tree.items [ static_cast < size_t > ( renderers ) ].children.empty ( ) )
		out.add ( L"No renderer, so its particles are not drawn." );

	return out.size ( ) > 0;

}

bool particles::editor::editor_is_default ( const assets::kv3_tree& tree, int32_t item, const assets::schema_param& param ) const {

	if ( !assets::schema_addable ( param ) || item < 0 || item >= tree.items.count ( ) )
		return true;

	assets::kv3_tree fresh;
	assets::kv3_item& top = fresh.items.emplace ( );
	base::writer where;

	top.kind = assets::kv3_kind::OBJECT;
	fresh.root = 0;

	int32_t made = assets::schema_add_value ( fresh, fresh.root, param );

	return made < 0 || assets::kv3_trees_equal ( fresh, made, tree, item, false, where );

}

bool particles::editor::editor_reset_value ( assets::kv3_tree& tree, int32_t item, const assets::schema_param& param ) {

	if ( !assets::schema_addable ( param ) || item < 0 || item >= tree.items.count ( ) )
		return false;

	int32_t parent = tree.items [ static_cast < size_t > ( item ) ].parent;
	int32_t position = assets::tree_position ( tree, item );

	if ( parent < 0 || position < 0 )
		return false;

	assets::tree_remove ( tree, item );

	int32_t made = assets::schema_add_value ( tree, parent, param );

	return made >= 0 && assets::tree_move ( tree, made, parent, position );

}