#include "plugins/particles/tools/document/document.h"
#include "plugins/particles/tools/edits/edits.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"
#include "platform/embedded/embedded.h"

void particles::editor::show_particle_editor ( ) {

	if ( !binary_loaded ( ) )
		editor_alone = true;

	owner->show ( *this );

	editor_load_schema ( );

	if ( !editor_open )
		editor_new_effect ( );

	redraw ( 2 );

}

void particles::editor::editor_load_schema ( ) {

	if ( editor_schema_loaded )
		return;

	const uint8_t* data = nullptr;
	uint64_t size = 0;

	editor_schema_loaded = true;

	if ( platform::embedded_data ( platform::embedded_particle_schema, data, size ) )
		assets::schema_parse ( data, size, editor_schema );

	if ( platform::embedded_data ( platform::embedded_particle_help, data, size ) )
		assets::schema_add_help ( data, size, editor_schema );

}

void particles::editor::editor_library_filter ( ) {

	editor_library_rows.clear ( );

	const wchar_t* query = editor_library_query.length ? editor_library_query.text : nullptr;

	for ( int32_t category = 0; category < static_cast < int32_t > ( assets::schema_category::COUNT ); category++ ) {

		int32_t first = editor_library_rows.count ( );

		for ( int32_t i = 0; i < editor_schema.classes.count ( ); i++ ) {

			const assets::schema_class& owner = editor_schema.classes [ static_cast < size_t > ( i ) ];

			if ( static_cast < int32_t > ( owner.category ) != category || assets::schema_section_index ( owner.section.get ( ) ) < 0 )
				continue;

			if ( query && !base::contains_folded ( owner.friendly.get ( ), query ) && !base::contains_folded ( owner.name.get ( ), query ) && !base::contains_folded ( owner.help.get ( ) ? owner.help.get ( ) : L"", query ) )
				continue;

			int32_t at = editor_library_rows.count ( );

			editor_library_rows.push ( i );

			while ( at > first && editor_schema.classes [ static_cast < size_t > ( editor_library_rows [ static_cast < size_t > ( at - 1 ) ] ) ].uses < owner.uses ) {

				editor_library_rows [ static_cast < size_t > ( at ) ] = editor_library_rows [ static_cast < size_t > ( at - 1 ) ];
				editor_library_rows [ static_cast < size_t > ( at - 1 ) ] = i;
				at--;

			}

		}

	}

	editor_library_pick = base::clamp ( editor_library_pick, 0, base::max ( editor_library_rows.count ( ) - 1, 0 ) );

}

bool particles::editor::editor_add_module ( const wchar_t* name ) {

	const assets::schema_class* owner = assets::schema_find ( editor_schema, name );

	if ( !owner || editor_system < 0 || editor_system >= editor_effect.systems.count ( ) )
		return false;

	assets::effect_system& system = editor_effect.systems [ static_cast < size_t > ( editor_system ) ];

	if ( system.linked ) {

		editor_note = base::text ( L"Linked game systems are read-only" );

		return false;

	}

	int32_t section = assets::schema_section_index ( owner->section.get ( ) );

	if ( section < 0 )
		return false;

	assets::kv3_tree& tree = system.tree;
	int32_t list = assets::tree_child ( tree, tree.root, assets::schema_section_keys [ section ] );

	if ( list < 0 )
		list = assets::tree_add ( tree, tree.root, -1, assets::kv3_kind::ARRAY, assets::schema_section_keys [ section ] );

	int32_t position = -1;
	int32_t selected = editor_item ? assets::tree_find_id ( tree, editor_item ) : -1;

	if ( selected >= 0 && tree.items [ static_cast < size_t > ( selected ) ].parent == list )
		position = assets::tree_position ( tree, selected ) + 1;

	int32_t made = assets::tree_add ( tree, list, position, assets::kv3_kind::OBJECT, nullptr );

	assets::tree_set_string ( tree, assets::tree_add ( tree, made, -1, assets::kv3_kind::STRING, L"_class" ), owner->name.get ( ) );

	for ( const assets::schema_param& param : owner->params )
		if ( param.count >= owner->uses && assets::schema_addable ( param ) )
			assets::schema_add_value ( tree, made, param );

	editor_item = tree.items [ static_cast < size_t > ( made ) ].id;
	editor_changed ( base::writer ( ).add ( L"Add " ).add ( owner->friendly.get ( ) ).text ( ), 0 );

	return true;

}

bool particles::editor::editor_showing ( ) const {

	return editor_open && ( ( !binary_loaded ( ) && editor_alone ) || owner->shown ( *this ) );

}

void particles::default_system ( assets::kv3_tree& tree ) {

	tree = assets::kv3_tree ( );

	assets::kv3_item& top = tree.items.emplace ( );

	top.kind = assets::kv3_kind::OBJECT;
	top.id = tree.next_id++;
	tree.root = 0;

	auto add_string = [ & ] ( int32_t parent, const wchar_t* key, const wchar_t* value ) {

		assets::tree_set_string ( tree, assets::tree_add ( tree, parent, -1, assets::kv3_kind::STRING, key ), value );

	};

	auto add_number = [ & ] ( int32_t parent, const wchar_t* key, double value, bool whole ) {

		int32_t made = assets::tree_add ( tree, parent, -1, whole ? assets::kv3_kind::INTEGER : assets::kv3_kind::REAL, key );

		assets::tree_set_number ( tree, made, value );

	};

	auto add_vector = [ & ] ( int32_t parent, const wchar_t* key, double x, double y, double z ) {

		int32_t made = assets::tree_add ( tree, parent, -1, assets::kv3_kind::ARRAY, key );
		const double values [ 3 ] = { x, y, z };

		for ( double value : values )
			assets::tree_set_number ( tree, assets::tree_add ( tree, made, -1, assets::kv3_kind::REAL, nullptr ), value );

	};

	auto add_module = [ & ] ( int32_t list, const wchar_t* name ) {

		int32_t made = assets::tree_add ( tree, list, -1, assets::kv3_kind::OBJECT, nullptr );

		add_string ( made, L"_class", name );

		return made;

	};

	add_string ( 0, L"_class", L"CParticleSystemDefinition" );
	add_number ( 0, L"m_nMaxParticles", 128.0, true );

	int32_t emitters = assets::tree_add ( tree, 0, -1, assets::kv3_kind::ARRAY, L"m_Emitters" );
	int32_t emitter = add_module ( emitters, L"C_OP_ContinuousEmitter" );

	add_number ( emitter, L"m_flEmitRate", 24.0, false );

	int32_t initializers = assets::tree_add ( tree, 0, -1, assets::kv3_kind::ARRAY, L"m_Initializers" );
	int32_t sphere = add_module ( initializers, L"C_INIT_CreateWithinSphere" );

	add_number ( sphere, L"m_fRadiusMax", 8.0, false );
	add_number ( sphere, L"m_fSpeedMin", 20.0, false );
	add_number ( sphere, L"m_fSpeedMax", 60.0, false );
	add_vector ( sphere, L"m_LocalCoordinateSystemSpeedMin", 0.0, 0.0, 40.0 );
	add_vector ( sphere, L"m_LocalCoordinateSystemSpeedMax", 0.0, 0.0, 80.0 );

	int32_t life = add_module ( initializers, L"C_INIT_RandomLifeTime" );

	add_number ( life, L"m_fLifetimeMin", 1.0, false );
	add_number ( life, L"m_fLifetimeMax", 2.0, false );

	int32_t radius = add_module ( initializers, L"C_INIT_RandomRadius" );

	add_number ( radius, L"m_flRadiusMin", 6.0, false );
	add_number ( radius, L"m_flRadiusMax", 10.0, false );

	int32_t operators = assets::tree_add ( tree, 0, -1, assets::kv3_kind::ARRAY, L"m_Operators" );

	add_module ( operators, L"C_OP_Decay" );

	int32_t movement = add_module ( operators, L"C_OP_BasicMovement" );

	add_vector ( movement, L"m_Gravity", 0.0, 0.0, -30.0 );
	add_number ( movement, L"m_fDrag", 0.02, false );

	int32_t fade_in = add_module ( operators, L"C_OP_FadeInSimple" );

	add_number ( fade_in, L"m_flFadeInTime", 0.2, false );

	int32_t fade_out = add_module ( operators, L"C_OP_FadeOutSimple" );

	add_number ( fade_out, L"m_flFadeOutTime", 0.4, false );

	int32_t renderers = assets::tree_add ( tree, 0, -1, assets::kv3_kind::ARRAY, L"m_Renderers" );
	int32_t sprites = add_module ( renderers, L"C_OP_RenderSprites" );

	add_string ( sprites, L"m_nOutputBlendMode", L"PARTICLE_OUTPUT_BLEND_MODE_ADD" );
	assets::tree_add ( tree, 0, -1, assets::kv3_kind::ARRAY, L"m_Children" );

}

void particles::editor::editor_new_effect ( ) {

	assets::effect_begin ( editor_effect, L"untitled" );
	editor_disk_root = base::text ( );

	assets::effect_system& root = editor_effect.systems.emplace ( );

	particles::default_system ( root.tree );
	root.path = base::text ( L"particles/untitled.vpcf" );

	editor_open = true;
	editor_system = 0;
	editor_item = 0;
	editor_muted.clear ( );
	editor_solo = -1;
	assets::effect_commit ( editor_effect, L"New effect", 0 );
	editor_rebuild ( true );
	editor_frame_camera ( );

}

int32_t particles::editor::editor_load_system ( const wchar_t* path, bool linked ) {

	if ( !path || !*path || editor_effect.systems.count ( ) >= editor_system_limit )
		return -1;

	int32_t known = assets::effect_find_system ( editor_effect, path );

	if ( known >= 0 )
		return known;

	int32_t disk = editor_load_disk_system ( path );

	if ( disk >= 0 )
		return disk;

	base::writer compiled;

	compiled.add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" );

	int32_t entry = archive_find ( compiled.text ( ) );
	base::list < uint8_t > bytes;
	assets::particle_system loaded;

	if ( entry < 0 || !archive_extract ( entry, bytes ) || !assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded ) )
		return -1;

	int32_t added = assets::effect_add_system ( editor_effect, path, linked, loaded.document );

	if ( added >= 0 )
		editor_effect.systems [ static_cast < size_t > ( added ) ].compiled = bytes;

	return added;

}

void particles::editor::editor_load_children ( ) {

	for ( int32_t at = 0; at < editor_effect.systems.count ( ) && editor_effect.systems.count ( ) < editor_system_limit; at++ ) {

		base::list < base::text > children;

		assets::effect_children ( editor_effect.systems [ static_cast < size_t > ( at ) ], children );

		for ( const base::text& line : children ) {

			base::writer path;

			for ( const wchar_t* c = line.get ( ); c && *c && *c != L'|'; c++ )
				path.add ( *c );

			if ( path.size ( ) && assets::effect_find_system ( editor_effect, path.text ( ) ) < 0 )
				editor_load_system ( path.text ( ), true );

		}

	}

}

bool particles::editor::editor_open_entry ( int32_t entry, bool fork ) {

	if ( entry < 0 || entry >= archive_count ( ) )
		return false;

	const wchar_t* path = archive_path ( entry );
	base::list < uint8_t > bytes;
	assets::particle_system loaded;

	if ( !archive_extract ( entry, bytes ) || !assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded ) )
		return false;

	const wchar_t* leaf = path;
	base::writer name;
	base::writer source;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		name.add ( *at );

	for ( const wchar_t* at = path; *at && !( at [ 0 ] == L'_' && at [ 1 ] == L'c' && !at [ 2 ] ); at++ )
		source.add ( *at );

	assets::effect_begin ( editor_effect, name.text ( ) );
	editor_disk_root = base::text ( );
	int32_t added = assets::effect_add_system ( editor_effect, source.text ( ), false, loaded.document );

	if ( added >= 0 )
		editor_effect.systems [ static_cast < size_t > ( added ) ].compiled = bytes;
	editor_load_children ( );
	editor_open = true;
	editor_system = 0;
	editor_item = 0;
	editor_muted.clear ( );
	editor_solo = -1;
	editor_scene = assets::particle_scene ( );
	assets::effect_commit ( editor_effect, L"Open", 0 );
	editor_rebuild ( true );

	if ( fork )
		editor_fork_all ( );

	editor_preview_controls ( );
	editor_frame_camera ( );
	show_particle_editor ( );

	return true;

}

void particles::editor::editor_rebuild ( bool reset ) {

	base::list < float > timing;

	for ( const assets::particle_entry& entry : editor_scene.entries )
		for ( const assets::particle_child& child : entry.system.children ) {

			timing.push ( child.delay );
			timing.push ( child.end_cap ? 1.0f : 0.0f );

		}

	if ( editor_ab_showing && !editor_ab.empty ( ) ) {

		assets::particle_effect stored;

		stored.name = editor_effect.name;
		stored.systems = editor_ab;
		assets::effect_scene ( stored, editor_scene, true );
		reset = true;

	} else
		assets::effect_scene ( editor_effect, editor_scene, reset );

	editor_stage.slots ( editor_scene );
	editor_built = editor_effect.revision;

	if ( reset ) {

		editor_stage.restart ( editor_scene, editor_player );

		return;

	}

	int32_t at = 0;
	bool moved = false;

	for ( const assets::particle_entry& entry : editor_scene.entries )
		for ( const assets::particle_child& child : entry.system.children ) {

			moved = moved || at + 1 >= timing.count ( ) || timing [ static_cast < size_t > ( at ) ] != child.delay || timing [ static_cast < size_t > ( at + 1 ) ] != ( child.end_cap ? 1.0f : 0.0f );
			at += 2;

		}

	if ( moved || at != timing.count ( ) )
		editor_seek ( editor_scene.time );

}

void particles::editor::editor_changed ( const wchar_t* label, uint64_t merge ) {

	bool structural = editor_effect.history.empty ( ) || !assets::effect_same_children ( editor_effect.history [ static_cast < size_t > ( editor_effect.at ) ].systems, editor_effect.systems );

	if ( structural ) {

		editor_load_children ( );
		editor_prune_systems ( );

	}

	assets::effect_commit ( editor_effect, label, merge );
	editor_rebuild ( structural );

}

void particles::editor::editor_go ( int32_t state ) {

	if ( state < 0 || state >= editor_effect.history.count ( ) )
		return;

	bool structural = !assets::effect_same_children ( editor_effect.history [ static_cast < size_t > ( state ) ].systems, editor_effect.systems );

	if ( assets::effect_jump ( editor_effect, state ) ) {

		editor_system = base::min ( editor_system, editor_effect.systems.count ( ) - 1 );
		editor_rebuild ( structural );

	}

}

void particles::editor::editor_preview_controls ( ) {

	editor_stop_time = -1.0f;

	for ( int32_t cp = 0; cp < assets::particle_control_limit; cp++ ) {

		editor_control_motion [ cp ] = 0;

		for ( int32_t i = 0; i < 3; i++ )
			editor_control_base [ cp ] [ i ] = 0.0f;

	}

	if ( !editor_scene.entries.empty ( ) ) {

		const assets::particle_system& root = editor_scene.entries [ 0 ].system;

		for ( int32_t cp = 0; cp < assets::particle_control_limit; cp++ )
			if ( root.preview_mask & ( 1ull << cp ) )
				for ( int32_t i = 0; i < 3; i++ )
					editor_control_base [ cp ] [ i ] = root.preview [ cp ] [ i ];

	}

	editor_control_tick ( );
	editor_seek ( 0.0f );

}

void particles::editor::editor_frame_camera ( ) {

	editor_camera = render::orbit_camera ( );

	if ( editor_scene.entries.empty ( ) )
		return;

	assets::particle_scene probe = editor_scene;
	double sum [ 3 ] = { };
	double square [ 3 ] = { };
	double radius = 0.0;
	double weight = 0.0;

	assets::reset_particle_scene ( probe );

	for ( int32_t sample = 0; sample < editor_frame_samples; sample++ ) {

		assets::step_particle_scene ( probe, editor_frame_spacing );

		for ( const assets::particle_instance& instance : probe.instances ) {

			for ( const assets::particle& item : instance.particles ) {

				for ( int32_t i = 0; i < 3; i++ ) {

					sum [ i ] += item.position [ i ];
					square [ i ] += static_cast < double > ( item.position [ i ] ) * item.position [ i ];

				}

				radius += item.radius;
				weight += 1.0;

			}

		}

	}

	if ( weight < 1.0 ) {

		stage::frame_particles ( editor_scene.entries [ 0 ].system.bounds, editor_camera );
		return;

	}

	float bounds [ 6 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		double mean = sum [ i ] / weight;
		double spread = math::sqrt ( static_cast < float > ( base::max ( square [ i ] / weight - mean * mean, 0.0 ) ) );
		float half = static_cast < float > ( spread * editor_frame_sigma + radius / weight );

		half = base::max ( half, editor_frame_least );
		bounds [ i ] = static_cast < float > ( mean ) - half;
		bounds [ i + 3 ] = static_cast < float > ( mean ) + half;

	}

	stage::frame_particles ( bounds, editor_camera );

}