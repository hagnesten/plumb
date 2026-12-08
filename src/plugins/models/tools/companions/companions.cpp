#include "plugins/models/tools/companions/companions.h"
#include "plugins/models/tools/game_clips/game_clips.h"
#include "plugins/shared/model_scene/model_scene.h"
#include "plugins/shared/disk/disk.h"
#include "plugins/shared/effect_load/effect_load.h"
#include "plugins/models/tools/hitbox/hitbox.h"
#include "assets/resource/resource.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const wchar_t* const models::companion_arms_path = L"weapons/models/shared/arms/weapon_arms.vmdl";

const wchar_t* const models::companion_default_glove = L"agents/models/shared/arms/glove_hardknuckle/glove_hardknuckle.vmdl";

int32_t models::companion_bone_map ( const assets::model_mesh& main, const assets::model_mesh& companion, const wchar_t* attach, base::list < int32_t >& out ) {

	out.clear ( );

	int32_t attach_bone = -1;
	int32_t matched = 0;

	for ( int32_t b = 0; attach && *attach && b < main.bones.count ( ) && attach_bone < 0; b++ )
		if ( base::same_text ( main.bones [ static_cast < size_t > ( b ) ].name.get ( ), attach ) )
			attach_bone = b;

	for ( int32_t c = 0; c < companion.bones.count ( ); c++ ) {

		int32_t found = -1;

		for ( int32_t b = 0; attach_bone < 0 && b < main.bones.count ( ) && found < 0; b++ )
			if ( base::same_text ( main.bones [ static_cast < size_t > ( b ) ].name.get ( ), companion.bones [ static_cast < size_t > ( c ) ].name.get ( ) ) )
				found = b;

		matched += found >= 0 ? 1 : 0;
		out.push ( attach_bone >= 0 ? attach_bone : found );

	}

	for ( int32_t c = 0; attach_bone < 0 && c < out.count ( ); c++ ) {

		int32_t walk = companion.bones [ static_cast < size_t > ( c ) ].parent;

		while ( out [ static_cast < size_t > ( c ) ] < 0 && walk >= 0 && walk < out.count ( ) ) {

			out [ static_cast < size_t > ( c ) ] = out [ static_cast < size_t > ( walk ) ];
			walk = companion.bones [ static_cast < size_t > ( walk ) ].parent;

		}

		if ( out [ static_cast < size_t > ( c ) ] < 0 )
			out [ static_cast < size_t > ( c ) ] = 0;

	}

	return attach_bone >= 0 ? companion.bones.count ( ) : matched;

}

void models::append_companion ( assets::model_mesh& display, const assets::model_mesh& main, const model_companion& companion ) {

	uint32_t first_vertex = static_cast < uint32_t > ( display.vertices.count ( ) );
	uint32_t first_index = static_cast < uint32_t > ( display.indices.count ( ) );
	int32_t attach_bone = -1;

	for ( int32_t b = 0; companion.attach.get ( ) && *companion.attach.get ( ) && b < main.bones.count ( ) && attach_bone < 0; b++ )
		if ( base::same_text ( main.bones [ static_cast < size_t > ( b ) ].name.get ( ), companion.attach.get ( ) ) )
			attach_bone = b;

	for ( const assets::model_vertex& vertex : companion.mesh.vertices ) {

		assets::model_vertex made = vertex;

		if ( attach_bone >= 0 ) {

			const float* world = main.bones [ static_cast < size_t > ( attach_bone ) ].world;
			float normal_end [ 3 ] = { vertex.position [ 0 ] + vertex.normal [ 0 ], vertex.position [ 1 ] + vertex.normal [ 1 ], vertex.position [ 2 ] + vertex.normal [ 2 ] };
			float moved_end [ 3 ] = { };

			stage::transform_point ( world, vertex.position, made.position );
			stage::transform_point ( world, normal_end, moved_end );

			for ( int32_t k = 0; k < 3; k++ )
				made.normal [ k ] = moved_end [ k ] - made.position [ k ];

		}

		for ( int32_t k = 0; k < 4; k++ ) {

			int32_t local = vertex.bones [ k ];
			int32_t mapped = local >= 0 && local < companion.bones.count ( ) ? companion.bones [ static_cast < size_t > ( local ) ] : ( attach_bone >= 0 ? attach_bone : 0 );

			made.bones [ k ] = static_cast < uint16_t > ( mapped < 0 ? 0 : mapped );

		}

		if ( !companion.mesh.skinned || attach_bone >= 0 ) {

			made.bones [ 0 ] = static_cast < uint16_t > ( attach_bone >= 0 ? attach_bone : 0 );
			made.weights [ 0 ] = 1.0f;

			for ( int32_t k = 1; k < 4; k++ )
				made.weights [ k ] = 0.0f;

		}

		display.vertices.push ( made );

	}

	for ( uint32_t index : companion.mesh.indices )
		display.indices.push ( index + first_vertex );

	for ( const assets::model_part& part : companion.mesh.parts ) {

		assets::model_part made = part;

		made.first_index = part.first_index + first_index;
		made.group_mask = ~0ull;
		display.parts.push ( made );

	}

	display.skinned = display.skinned || companion.mesh.skinned || attach_bone >= 0;

}

void models::build_display_mesh ( const assets::model_mesh& main, const base::list < model_companion >& companions, assets::model_mesh& out ) {

	out = main;

	for ( const model_companion& companion : companions )
		append_companion ( out, main, companion );

}

int32_t models::read_companion_attachments ( const base::list < uint8_t >& bytes, model_companion& companion ) {

	assets::editable_doc doc;
	base::list < assets::outline_item > outline;

	companion.attachment_names.clear ( );
	companion.attachment_bones.clear ( );
	companion.attachment_offsets.clear ( );

	if ( !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
		return 0;

	assets::build_model_outline ( doc, companion.mesh, outline );

	for ( const assets::outline_item& item : outline ) {

		if ( item.kind != assets::outline_kind::ATTACHMENT || item.block < 0 || item.node < 0 )
			continue;

		const assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( item.block ) ].tree;
		int32_t value = assets::tree_child ( tree, item.node, L"value" );
		int32_t names = value >= 0 ? assets::tree_child ( tree, value, L"m_influenceNames" ) : -1;
		int32_t offsets = value >= 0 ? assets::tree_child ( tree, value, L"m_vInfluenceOffsets" ) : -1;

		if ( names < 0 || offsets < 0 || tree.items [ static_cast < size_t > ( names ) ].children.empty ( ) || tree.items [ static_cast < size_t > ( offsets ) ].children.empty ( ) )
			continue;

		const wchar_t* bone_name = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( names ) ].children [ 0 ] ) ].text.get ( );
		int32_t offset = tree.items [ static_cast < size_t > ( offsets ) ].children [ 0 ];
		int32_t bone = -1;

		for ( int32_t b = 0; b < companion.mesh.bones.count ( ) && bone < 0; b++ )
			if ( base::same_text ( companion.mesh.bones [ static_cast < size_t > ( b ) ].name.get ( ), bone_name ) )
				bone = b;

		companion.attachment_names.push ( item.name );
		companion.attachment_bones.push ( bone );

		for ( int32_t k = 0; k < 3; k++ ) {

			const assets::kv3_item& part = k < tree.items [ static_cast < size_t > ( offset ) ].children.count ( ) ? tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( offset ) ].children [ static_cast < size_t > ( k ) ] ) ] : tree.items [ static_cast < size_t > ( offset ) ];

			companion.attachment_offsets.push ( k < tree.items [ static_cast < size_t > ( offset ) ].children.count ( ) ? static_cast < float > ( part.kind == assets::kv3_kind::REAL ? part.real : static_cast < double > ( part.integer ) ) : 0.0f );

		}

	}

	return companion.attachment_names.count ( );

}

bool models::editor::model_companion_point ( int32_t index, int32_t attachment, float* out ) const {

	if ( index < 0 || index >= model_companions.count ( ) )
		return false;

	const model_companion& companion = model_companions [ static_cast < size_t > ( index ) ];

	if ( attachment < 0 || attachment >= companion.attachment_names.count ( ) )
		return false;

	float local [ 3 ] = { companion.attachment_offsets [ static_cast < size_t > ( attachment * 3 ) ], companion.attachment_offsets [ static_cast < size_t > ( attachment * 3 + 1 ) ], companion.attachment_offsets [ static_cast < size_t > ( attachment * 3 + 2 ) ] };
	float view [ 3 ] = { };
	float inside [ 3 ] = { };
	int32_t bone = companion.attachment_bones [ static_cast < size_t > ( attachment ) ];

	source_to_view ( local, view );

	if ( bone >= 0 && bone < companion.mesh.bones.count ( ) )
		stage::transform_point ( companion.mesh.bones [ static_cast < size_t > ( bone ) ].world, view, inside );
	else
		for ( int32_t k = 0; k < 3; k++ )
			inside [ k ] = view [ k ];

	int32_t attach = model_bone_index ( companion.attach.get ( ) );

	if ( attach < 0 ) {

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = inside [ k ];

		return true;

	}

	stage::transform_point ( bone_world ( attach ), inside, out );

	return true;

}

bool models::editor::model_viewmodel_action ( const wchar_t* action, const wchar_t* effect, base::writer& note ) {

	services::archive_access* archive = archive_service ( );
	const model_companion* weapon = nullptr;
	int32_t weapon_index = -1;

	for ( int32_t c = 0; c < model_companions.count ( ); c++ )
		if ( base::same_text ( model_companions [ static_cast < size_t > ( c ) ].attach.get ( ), L"wpn" ) && !weapon ) {

			weapon = &model_companions [ static_cast < size_t > ( c ) ];
			weapon_index = c;

		}

	if ( !archive || !weapon || !action ) {

		note.add ( L"Set up a viewmodel first with modelviewmodel <weapon model>." );

		return false;

	}

	const wchar_t* path = weapon->path.get ( );
	wchar_t folder [ 128 ] = { };
	int32_t start = base::find_folded ( path, L"weapons/models/" );
	int32_t n = 0;

	for ( const wchar_t* at = path + ( start >= 0 ? start + 15 : 0 ); *at && *at != L'/' && n < 127; at++ )
		folder [ n++ ] = *at;

	base::list < uint8_t > graph_bytes;
	base::writer graph_path;
	assets::resource_info info;

	graph_path.add ( L"animation/graphs/viewmodel/viewmodel_gun.vnmgraph+" ).add ( folder ).add ( L".vnmgraph" );

	if ( !read_archive_file ( *archive, graph_path.text ( ), graph_bytes ) || !assets::read_resource ( graph_bytes.data ( ), static_cast < uint64_t > ( graph_bytes.count ( ) ), info ) ) {

		note.add ( L"No viewmodel graph at " ).add ( graph_path.text ( ) ).add ( L"." );

		return false;

	}

	const wchar_t* word = base::same_text ( action, L"fire" ) ? L"/shoot" : base::same_text ( action, L"inspect" ) ? L"/lookat" : base::same_text ( action, L"reload" ) ? L"/reload" : base::same_text ( action, L"draw" ) ? L"/draw" : L"/idle";
	const wchar_t* clip = nullptr;

	auto wanted = [ & ] ( const wchar_t* name ) {

		return base::contains_folded ( name, word ) && base::contains_folded ( name, L".vnmclip" ) && !base::contains_folded ( name, L"silent" ) && !base::contains_folded ( name, L"_draw" );

	};

	for ( const assets::resource_reference& reference : info.references )
		if ( !clip && wanted ( reference.name.get ( ) ) )
			clip = reference.name.get ( );

	base::text referenced_clip;

	for ( const assets::resource_reference& reference : info.references ) {

		base::list < uint8_t > child_bytes;
		assets::resource_info child;

		if ( clip || !base::contains_folded ( reference.name.get ( ), L".vnmgraph" ) || !read_archive_file ( *archive, reference.name.get ( ), child_bytes ) || !assets::read_resource ( child_bytes.data ( ), static_cast < uint64_t > ( child_bytes.count ( ) ), child ) )
			continue;

		for ( const assets::resource_reference& inner : child.references )
			if ( referenced_clip.empty ( ) && wanted ( inner.name.get ( ) ) )
				referenced_clip = inner.name;

		if ( !referenced_clip.empty ( ) )
			clip = referenced_clip.get ( );

	}

	if ( !clip || !model_play_game_clip ( clip ) ) {

		note.add ( L"The graph names no " ).add ( action ).add ( L" clip that plays on the arms." );

		return false;

	}

	note.add ( L"Playing " ).add ( clip );

	if ( base::same_text ( action, L"fire" ) ) {

		int32_t muzzle = -1;

		for ( int32_t a = 0; a < weapon->attachment_names.count ( ) && muzzle < 0; a++ )
			if ( base::contains_folded ( weapon->attachment_names [ static_cast < size_t > ( a ) ].get ( ), L"muzzle" ) )
				muzzle = a;

		const wchar_t* flash = effect && *effect ? effect : base::contains_folded ( path, L"pist" ) ? L"particles/unified_weapon_fx/uweapon_muzzleflash_pist_fps.vpcf" : L"particles/unified_weapon_fx/uweapon_muzzleflash_subm_fps.vpcf";
		assets::particle_scene loaded;

		if ( muzzle >= 0 && stage::load_effect_path ( flash, *archive, loaded ) ) {

			model_effect = static_cast < assets::particle_scene&& > ( loaded );
			model_effect_path = base::text ( flash );
			model_effect_row = -1;
			model_effect_companion = weapon_index;
			model_effect_companion_attachment = muzzle;
			model_effect_stage.kit = this;
			model_effect_stage.source = archive;
			model_effect_stage.forget ( );
			model_effect_stage.slots ( model_effect );
			model_effect_stage.restart ( model_effect, model_effect_player );
			model_effect_player.playing = true;
			model_effect_player.loop = true;
			note.add ( L" with " ).add ( flash ).add ( L" on " ).add ( weapon->attachment_names [ static_cast < size_t > ( muzzle ) ].get ( ) );

		} else
			note.add ( L"; the weapon has no muzzle attachment or the flash did not load" );

	}

	redraw ( 2 );

	return true;

}

bool models::editor::model_companion_op ( const wchar_t* op, const wchar_t* path, const wchar_t* attach, base::writer& note ) {

	if ( !model_open ) {

		note.add ( L"Open a model first." );

		return false;

	}

	if ( op && base::same_text ( op, L"clear" ) ) {

		note.add ( L"Removed " ).number ( model_companions.count ( ) ).add ( L" companion models" );
		model_companions.clear ( );
		model_companion_revision++;
		redraw ( 2 );

		return true;

	}

	if ( op && base::same_text ( op, L"list" ) ) {

		for ( const model_companion& companion : model_companions )
			note.add ( companion.path.get ( ) ).add ( companion.attach.get ( ) && *companion.attach.get ( ) ? L" on " : L"" ).add ( companion.attach.get ( ) ? companion.attach.get ( ) : L"" ).add ( L": " ).number ( companion.matched ).add ( L" bones matched\n" );

		if ( model_companions.empty ( ) )
			note.add ( L"No companion models." );

		return true;

	}

	if ( !op || !base::same_text ( op, L"add" ) || !path || !*path ) {

		note.add ( L"Use add with a model path, list or clear." );

		return false;

	}

	if ( model_companions.count ( ) >= companion_limit ) {

		note.add ( L"At most " ).number ( companion_limit ).add ( L" companion models." );

		return false;

	}

	services::archive_access* archive = archive_service ( );
	base::list < uint8_t > bytes;
	model_companion made;
	base::text problem;

	if ( !disk::read_bytes_from_disk ( path, bytes ) && ( !archive || !read_archive_file ( *archive, path, bytes ) ) ) {

		note.add ( L"Could not read " ).add ( path ).add ( L"." );

		return false;

	}

	if ( !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), made.mesh, problem ) ) {

		note.add ( L"Not a readable model: " ).add ( problem.get ( ) ? problem.get ( ) : L"" );

		return false;

	}

	made.path = base::text ( path );
	made.attach = base::text ( attach ? attach : L"" );
	made.matched = companion_bone_map ( model_mesh, made.mesh, made.attach.get ( ), made.bones );
	read_companion_attachments ( bytes, made );

	note.add ( L"Showing " ).add ( path );

	if ( attach && *attach )
		note.add ( L" on " ).add ( attach );
	else
		note.add ( L" with " ).number ( made.matched ).add ( L" of " ).number ( made.mesh.bones.count ( ) ).add ( L" bones following the model's by name" );

	model_companions.push ( static_cast < model_companion&& > ( made ) );
	model_companion_revision++;
	redraw ( 2 );

	return true;

}

bool models::editor::model_viewmodel_pair ( const wchar_t* weapon, const wchar_t* glove, base::writer& note ) {

	services::archive_access* archive = archive_service ( );

	if ( !archive || !weapon || !*weapon ) {

		note.add ( L"Give a weapon model path, such as weapons/models/ak47/weapon_rif_ak47.vmdl." );

		return false;

	}

	int32_t entry = archive->find ( base::writer ( ).add ( companion_arms_path ).add ( L"_c" ).text ( ) );

	if ( entry < 0 ) {

		note.add ( L"The first-person arms model is not in the archive." );

		return false;

	}

	open_model_entry ( entry );

	if ( !model_open ) {

		note.add ( L"The arms model did not open." );

		return false;

	}

	model_companions.clear ( );
	model_companion_revision++;

	base::writer first;
	base::writer second;

	if ( !model_companion_op ( L"add", weapon, L"wpn", first ) ) {

		note.add ( first.text ( ) );

		return false;

	}

	model_companion_op ( L"add", glove && *glove ? glove : companion_default_glove, L"", second );
	note.add ( L"Viewmodel: first-person arms with " ).add ( weapon ).add ( L" on the wpn bone and " ).add ( glove && *glove ? glove : companion_default_glove ).add ( L"; " ).add ( second.text ( ) );

	return true;

}

void models::editor::model_refresh_display ( ) {

	if ( model_display_mesh_revision == model_mesh_revision && model_display_companions == model_companion_revision )
		return;

	for ( model_companion& companion : model_companions )
		companion.matched = companion_bone_map ( model_mesh, companion.mesh, companion.attach.get ( ), companion.bones );

	build_display_mesh ( model_mesh, model_companions, model_display );
	model_display_mesh_revision = model_mesh_revision;
	model_display_companions = model_companion_revision;
	model_display_revision++;

}