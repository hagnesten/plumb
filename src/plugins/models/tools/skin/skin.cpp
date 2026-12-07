#include "plugins/models/tools/skin/skin.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t models::bind_vertices_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, int32_t bone, doc_history::doc_step* step ) {

	if ( selection.empty ( ) || spans.empty ( ) || bone < 0 )
		return 0;

	int32_t control = assets::control_block ( doc );
	int32_t data_block = assets::editable_doc_block ( doc, "DATA" );

	if ( control < 0 || data_block < 0 )
		return 0;

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		doc_history::doc_tree& tree = step->trees.emplace ( );

		tree.block = data_block;
		tree.before = doc.blocks [ static_cast < size_t > ( data_block ) ].tree;

	}

	int32_t bound = 0;
	int32_t meshes = assets::embedded_mesh_count ( doc );

	for ( int32_t m = 0; m < meshes; m++ ) {

		bool wanted = false;

		for ( const vertex_span& span : spans ) {

			if ( span.mesh != m )
				continue;

			for ( int32_t index : selection )
				wanted = wanted || ( index >= span.first && index < span.first + span.count );

		}

		if ( !wanted )
			continue;

		base::list < assets::mesh_vertex_data > buffers;

		if ( !assets::read_mesh_vertices ( doc, m, buffers ) )
			continue;

		int32_t local = assets::ensure_remapped_bone ( doc, assets::embedded_mesh_index ( doc, m ), bone );

		if ( local < 0 )
			continue;

		for ( assets::mesh_vertex_data& data : buffers ) {

			const vertex_span* span = nullptr;

			for ( const vertex_span& candidate : spans )
				if ( candidate.mesh == m && candidate.buffer == data.buffer )
					span = &candidate;

			if ( !span )
				continue;

			int32_t changed = 0;
			const int32_t indices [ 4 ] = { local, local, local, local };
			const float weights [ 4 ] = { 1.0f, 0.0f, 0.0f, 0.0f };

			for ( int32_t index : selection )
				if ( index >= span->first && index < span->first + span->count && assets::write_blend ( data, index - span->first, indices, weights ) )
					changed++;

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

			bound += changed;

		}

	}

	if ( step ) {

		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;
		step->trees [ 0 ].after = doc.blocks [ static_cast < size_t > ( data_block ) ].tree;

	}

	return bound;

}

int32_t models::editor::model_bind_selection ( int32_t bone ) {

	if ( model_selection.empty ( ) || bone < 0 || bone >= model_mesh.bones.count ( ) || !model_refresh_spans ( ) )
		return 0;

	doc_history::doc_step step;
	int32_t bound = bind_vertices_doc ( model, model_spans, model_selection, bone, &step );

	if ( bound <= 0 )
		return 0;

	step.label = base::text ( base::writer ( ).add ( L"Bind " ).number ( bound ).add ( L" vertices to " ).add ( model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return bound;

}