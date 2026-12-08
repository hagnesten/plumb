#include "plugins/models/tools/selection/selection.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::sort_unique ( base::list < int32_t >& values ) {

	if ( values.empty ( ) )
		return;

	int32_t high = 0;

	for ( int32_t value : values )
		high = base::max ( high, value );

	base::list < bool > seen;

	for ( int32_t k = 0; k <= high; k++ )
		seen.push ( false );

	for ( int32_t value : values )
		if ( value >= 0 )
			seen [ static_cast < size_t > ( value ) ] = true;

	values.clear ( );

	for ( int32_t k = 0; k <= high; k++ )
		if ( seen [ static_cast < size_t > ( k ) ] )
			values.push ( k );

}

bool models::editor::model_refresh_spans ( ) {

	if ( model_spans_ready )
		return model_span_total == model_mesh.vertices.count ( );

	model_spans_ready = true;

	if ( !build_vertex_spans ( model, model_spans, model_span_total ) )
		model_span_total = -1;

	return model_span_total == model_mesh.vertices.count ( );

}

bool models::editor::model_move_selection ( const float* offset, float scale ) {

	if ( model_selection.empty ( ) || !model_refresh_spans ( ) )
		return false;

	doc_history::doc_step step;

	if ( !move_vertices_doc ( model, model_spans, model_selection, offset, scale, &step ) )
		return false;

	step.label = base::text ( base::writer ( ).add ( L"Move " ).number ( model_selection.count ( ) ).add ( L" vertices" ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}

int32_t models::editor::model_delete_faces ( ) {

	if ( model_selection.empty ( ) || !model_refresh_spans ( ) )
		return 0;

	doc_history::doc_step step;
	int32_t removed = delete_faces_doc ( model, model_spans, model_selection, &step );

	if ( removed <= 0 )
		return 0;

	step.label = base::text ( base::writer ( ).add ( L"Delete " ).number ( removed ).add ( removed == 1 ? L" face" : L" faces" ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return removed;

}

int32_t models::editor::model_grow_selection ( ) {

	int32_t total = model_mesh.vertices.count ( );
	base::list < bool > marked;

	for ( int32_t k = 0; k < total; k++ )
		marked.push ( false );

	for ( int32_t index : model_selection )
		if ( index >= 0 && index < total )
			marked [ static_cast < size_t > ( index ) ] = true;

	base::list < int32_t > added;

	for ( int32_t i = 0; i + 2 < model_mesh.indices.count ( ); i += 3 ) {

		uint32_t corners [ 3 ] = { model_mesh.indices [ static_cast < size_t > ( i ) ], model_mesh.indices [ static_cast < size_t > ( i + 1 ) ], model_mesh.indices [ static_cast < size_t > ( i + 2 ) ] };
		bool any = false;

		for ( uint32_t corner : corners )
			any = any || ( corner < static_cast < uint32_t > ( total ) && marked [ corner ] );

		if ( !any )
			continue;

		for ( uint32_t corner : corners )
			if ( corner < static_cast < uint32_t > ( total ) )
				added.push ( static_cast < int32_t > ( corner ) );

	}

	for ( int32_t index : added )
		model_selection.push ( index );

	sort_unique ( model_selection );
	redraw ( 2 );

	return model_selection.count ( );

}

int32_t models::editor::model_select_rule ( const wchar_t* rule, double value, bool add ) {

	if ( !add )
		model_selection.clear ( );

	if ( base::same_text ( rule, L"grow" ) )
		return model_grow_selection ( );

	if ( base::same_text ( rule, L"mesh" ) ) {

		if ( model_refresh_spans ( ) )
			for ( const vertex_span& span : model_spans )
				if ( span.mesh == static_cast < int32_t > ( value ) )
					for ( int32_t v = 0; v < span.count; v++ )
						model_selection.push ( span.first + v );

	} else {

		bool above = base::same_text ( rule, L"above" );
		bool below = base::same_text ( rule, L"below" );

		for ( int32_t v = 0; ( above || below ) && v < model_mesh.vertices.count ( ); v++ ) {

			float height = model_mesh.vertices [ static_cast < size_t > ( v ) ].position [ 1 ];

			if ( ( above && height > value ) || ( below && height < value ) )
				model_selection.push ( v );

		}

	}

	sort_unique ( model_selection );
	redraw ( 2 );

	return model_selection.count ( );

}

int32_t models::editor::model_select_box ( math::rect box, math::rect view, bool add ) {

	if ( !add )
		model_selection.clear ( );

	bool posed = ( model_animating ( ) || model_ik_active ) && model_skinned.count ( ) >= model_mesh.vertices.count ( ) * stage::mesh_vertex_floats;

	for ( int32_t v = 0; v < model_mesh.vertices.count ( ); v++ ) {

		const float* position = posed ? model_skinned.data ( ) + static_cast < size_t > ( v ) * stage::mesh_vertex_floats : model_mesh.vertices [ static_cast < size_t > ( v ) ].position;
		math::vec2 at;

		if ( stage::project_point ( model_frame, view, position, at ) && box.contains ( at ) )
			model_selection.push ( v );

	}

	sort_unique ( model_selection );
	redraw ( 2 );

	return model_selection.count ( );

}