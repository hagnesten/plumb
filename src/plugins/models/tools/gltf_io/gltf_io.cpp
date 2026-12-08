#include "plugins/models/tools/gltf_io/gltf_io.h"
#include "plugins/models/tools/hitbox/hitbox.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/files/files.h"

void models::model_gltf_input ( const assets::model_mesh& mesh, const assets::anim_set* anims, const wchar_t* name, assets::gltf_input& out ) {

	out = assets::gltf_input ( );
	out.model = &mesh;
	out.name.set ( name );

	base::list < base::text > materials;

	for ( int32_t p = 0; p < mesh.parts.count ( ); p++ ) {

		const assets::model_part& part = mesh.parts [ static_cast < size_t > ( p ) ];

		if ( !( part.lod_mask & 1 ) || !part.index_count )
			continue;

		int32_t found = -1;

		for ( int32_t m = 0; m < materials.count ( ) && found < 0; m++ )
			if ( base::same_text ( materials [ static_cast < size_t > ( m ) ].get ( ), part.material.get ( ) ) )
				found = m;

		if ( found < 0 ) {

			materials.push ( part.material );
			found = materials.count ( ) - 1;

		}

		out.parts.push ( p );
		out.part_materials.push ( found );

	}

	for ( const base::text& material : materials ) {

		assets::gltf_material& made = out.materials.emplace ( );
		const wchar_t* short_name = material.get ( );

		for ( const wchar_t* at = material.get ( ); at && *at; at++ )
			short_name = *at == L'/' ? at + 1 : short_name;

		made.name.set ( short_name && *short_name ? short_name : L"material" );

	}

	if ( !anims || mesh.bones.empty ( ) )
		return;

	for ( const assets::anim_clip& clip : anims->clips ) {

		if ( clip.delta || clip.frames <= 0 )
			continue;

		assets::gltf_clip& made = out.clips.emplace ( );
		base::list < assets::bone_pose > pose;

		made.name.set ( clip.name.get ( ) );
		made.fps = clip.fps;
		made.frames = clip.frames;

		for ( int32_t f = 0; f < clip.frames; f++ ) {

			assets::sample_clip ( *anims, clip, f, mesh, pose );

			for ( const assets::bone_pose& item : pose )
				made.poses.push ( item );

		}

	}

}

bool models::set_vertex_positions_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const float* view_positions, int32_t count, doc_history::doc_step* step, int32_t& moved ) {

	moved = 0;

	int32_t control = assets::control_block ( doc );

	if ( control < 0 )
		return false;

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	int32_t meshes = assets::embedded_mesh_count ( doc );

	for ( int32_t m = 0; m < meshes; m++ ) {

		base::list < assets::mesh_vertex_data > buffers;

		if ( !assets::read_mesh_vertices ( doc, m, buffers ) )
			continue;

		for ( assets::mesh_vertex_data& data : buffers ) {

			const vertex_span* span = nullptr;

			for ( const vertex_span& candidate : spans )
				if ( candidate.mesh == m && candidate.buffer == data.buffer )
					span = &candidate;

			if ( !span )
				continue;

			int32_t changed = 0;

			for ( int32_t local = 0; local < span->count && local < data.count; local++ ) {

				int32_t v = span->first + local;
				float old [ 3 ] = { };
				float wanted [ 3 ] = { };

				if ( v >= count || !assets::mesh_position ( data, local, old ) )
					continue;

				view_to_source ( view_positions + v * 3, wanted );

				if ( old [ 0 ] == wanted [ 0 ] && old [ 1 ] == wanted [ 1 ] && old [ 2 ] == wanted [ 2 ] )
					continue;

				assets::set_mesh_position ( data, local, wanted );
				changed++;

			}

			if ( !changed )
				continue;

			if ( step ) {

				doc_history::doc_raw& raw = step->raws.emplace ( );

				raw.block = data.block;
				raw.before = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

			}

			assets::store_mesh_vertices ( doc, data );

			if ( step )
				step->raws [ static_cast < size_t > ( step->raws.count ( ) - 1 ) ].after = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

			moved += changed;

		}

	}

	if ( step )
		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	return true;

}

bool models::editor::model_export_gltf ( const wchar_t* path, base::writer& note ) {

	if ( model_mesh.vertices.empty ( ) || !path || !*path ) {

		note.add ( L"Open a model and give a .glb path." );

		return false;

	}

	assets::gltf_input input;
	base::list < uint8_t > glb;

	model_gltf_input ( model_mesh, &model_anims, model_game_path.get ( ), input );

	if ( !assets::build_glb ( input, glb ) || !files::write ( path, reinterpret_cast < const char* > ( glb.data ( ) ), static_cast < int32_t > ( glb.count ( ) ) ) ) {

		note.add ( L"The glTF file could not be written. Check that the folder exists." );

		return false;

	}

	note.add ( L"Exported " ).add ( path ).add ( L": " ).number ( model_mesh.vertices.count ( ) ).add ( L" vertices, " ).number ( input.parts.count ( ) ).add ( L" parts, " ).number ( model_mesh.bones.count ( ) ).add ( L" bones, " ).number ( input.clips.count ( ) ).add ( L" animations" );

	return true;

}

bool models::editor::model_import_gltf ( const wchar_t* path, base::writer& note ) {

	base::list < char > bytes;
	assets::gltf_scene scene;
	base::text problem;

	if ( !path || !*path || !files::read ( path, bytes ) ) {

		note.add ( L"The glTF file could not be read." );

		return false;

	}

	if ( !assets::read_glb ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) ), scene, problem ) ) {

		note.add ( L"Not a readable .glb: " ).add ( problem.get ( ) );

		return false;

	}

	if ( scene.positions.count ( ) / 3 != model_mesh.vertices.count ( ) || !model_refresh_spans ( ) ) {

		note.add ( L"The .glb has " ).number ( scene.positions.count ( ) / 3 ).add ( L" vertices and the model has " ).number ( model_mesh.vertices.count ( ) ).add ( L"; importing into an existing model needs the same vertices, as exported." );

		return false;

	}

	doc_history::doc_step step;
	int32_t moved = 0;

	if ( !set_vertex_positions_doc ( model, model_spans, scene.positions.data ( ), scene.positions.count ( ) / 3, &step, moved ) || moved == 0 ) {

		note.add ( L"The .glb matches the model; no vertex moved." );

		return moved == 0;

	}

	note.add ( L"Imported " ).add ( path ).add ( L": " ).number ( moved ).add ( L" vertices moved" );
	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}