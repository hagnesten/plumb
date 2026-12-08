#include "plugins/models/tools/uv/uv.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

bool models::call_uvs ( const assets::editable_doc& doc, const assets::topology_call& call, base::list < float >& uvs ) {

	uvs.clear ( );

	base::list < assets::mesh_vertex_data > vertices;

	if ( !assets::read_mesh_vertices ( doc, call.mesh, vertices ) )
		return false;

	for ( const assets::mesh_vertex_data& data : vertices ) {

		if ( data.buffer != call.vertex_buffer || data.uv_offset < 0 )
			continue;

		assets::vertex_field field;

		field.format = data.uv_format;
		field.offset = data.uv_offset;

		for ( int32_t v = 0; v < data.count; v++ ) {

			float value [ 2 ] = { };

			assets::read_field ( data.bytes.data ( ) + static_cast < size_t > ( v ) * data.stride, field, 2, value );
			uvs.push ( value [ 0 ] );
			uvs.push ( value [ 1 ] );

		}

		return true;

	}

	return false;

}

bool models::unwrap_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call_index, float margin, doc_history::doc_step* step, uv_totals& out, base::text& problem ) {

	out = uv_totals ( );

	base::list < assets::topology_call > calls;
	assets::topology_mesh current;

	if ( !assets::read_topology_calls ( doc, mesh, calls ) || call_index < 0 || call_index >= calls.count ( ) ) {

		problem = base::text ( L"there is no such draw call" );

		return false;

	}

	const assets::topology_call call = calls [ static_cast < size_t > ( call_index ) ];

	if ( !assets::read_topology_mesh ( doc, call, current ) || current.triangles.empty ( ) ) {

		problem = base::text ( L"the draw call's mesh cannot be read" );

		return false;

	}

	base::list < uint32_t > live;

	for ( int32_t t = 0; t + 2 < current.triangles.count ( ); t += 3 ) {

		uint32_t a = current.triangles [ static_cast < size_t > ( t ) ];
		uint32_t b = current.triangles [ static_cast < size_t > ( t + 1 ) ];
		uint32_t c = current.triangles [ static_cast < size_t > ( t + 2 ) ];

		if ( a == b || b == c || a == c )
			continue;

		live.push ( a );
		live.push ( b );
		live.push ( c );

	}

	assets::uv_unwrap_result result;

	if ( !assets::unwrap_box ( current.positions.data ( ), current.vertex_count, live, margin, result ) ) {

		problem = base::text ( L"the faces could not be unwrapped" );

		return false;

	}

	base::list < int32_t > blocks;

	if ( !assets::topology_blocks ( doc, call, blocks ) ) {

		problem = base::text ( L"the mesh buffers could not be found" );

		return false;

	}

	if ( step ) {

		int32_t control = assets::control_block ( doc );

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		for ( int32_t block : blocks ) {

			doc_history::doc_raw& raw = step->raws.emplace ( );

			raw.block = block;
			raw.before = doc.blocks [ static_cast < size_t > ( block ) ].raw;

		}

		doc_history::doc_tree& tree = step->trees.emplace ( );

		tree.block = call.data_block;
		tree.before = doc.blocks [ static_cast < size_t > ( call.data_block ) ].tree;

	}

	if ( !result.sources.empty ( ) || live.count ( ) != current.triangles.count ( ) ) {

		assets::topology_edit edit;
		base::list < int32_t > touched;

		edit.sources = result.sources;
		edit.positions = result.positions;
		edit.triangles = result.triangles;

		if ( call.meshlets || call.morphs ) {

			problem = base::text ( L"this draw call is split into meshlets or has morph targets, so its seams cannot be split" );

			return false;

		}

		if ( !assets::apply_topology ( doc, call, edit, touched, problem ) )
			return false;

	}

	base::list < assets::mesh_vertex_data > vertices;

	if ( !assets::read_mesh_vertices ( doc, mesh, vertices ) ) {

		problem = base::text ( L"the vertex buffer could not be read back" );

		return false;

	}

	bool written = false;

	for ( assets::mesh_vertex_data& data : vertices ) {

		if ( data.buffer != call.vertex_buffer || data.uv_offset < 0 )
			continue;

		for ( int32_t v = 0; v < data.count && v * 2 + 1 < result.uvs.count ( ); v++ ) {

			if ( result.uvs [ static_cast < size_t > ( v * 2 ) ] < 0.0f )
				continue;

			assets::write_field ( data.bytes.data ( ) + static_cast < size_t > ( v ) * data.stride, data.uv_offset, data.uv_format, 2, result.uvs.data ( ) + static_cast < size_t > ( v ) * 2 );

		}

		assets::store_mesh_vertices ( doc, data );
		written = true;

	}

	if ( !written ) {

		problem = base::text ( L"the draw call's vertices have no texture coordinates" );

		return false;

	}

	if ( step ) {

		step->after = doc.blocks [ static_cast < size_t > ( step->block ) ].tree;

		for ( doc_history::doc_raw& raw : step->raws )
			raw.after = doc.blocks [ static_cast < size_t > ( raw.block ) ].raw;

		for ( doc_history::doc_tree& tree : step->trees )
			tree.after = doc.blocks [ static_cast < size_t > ( tree.block ) ].tree;

	}

	out.triangles = live.count ( ) / 3;
	out.charts = result.charts;
	out.seam_vertices = result.seam_vertices;
	out.used_area = result.used_area;

	return true;

}

bool models::editor::model_unwrap ( int32_t mesh, int32_t call, float margin, base::writer& note ) {

	doc_history::doc_step step;
	uv_totals totals;
	base::text problem;

	if ( !model_open || !unwrap_doc ( model, mesh, call, margin, &step, totals, problem ) ) {

		note.add ( L"Unwrap failed: " ).add ( problem.get ( ) ? problem.get ( ) : L"no model is open" );

		return false;

	}

	note.add ( L"Unwrapped " ).number ( totals.triangles ).add ( L" triangles into " ).number ( totals.charts ).add ( L" charts, " ).number ( totals.seam_vertices ).add ( L" seam vertices, " ).number ( static_cast < int64_t > ( totals.used_area * 100.0f + 0.5f ) ).add ( L"% of the square used" );
	step.label = base::text ( base::writer ( ).add ( L"Unwrap mesh " ).number ( mesh ).add ( L" call " ).number ( call ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );
	model_uv_mesh = mesh;
	model_uv_call = call;

	return true;

}

void models::editor::draw_model_uvs ( math::rect area ) {

	base::list < assets::topology_call > calls;
	assets::topology_mesh current;

	if ( !assets::read_topology_calls ( model, model_uv_mesh, calls ) || model_uv_call < 0 || model_uv_call >= calls.count ( ) )
		return;

	const assets::topology_call& call = calls [ static_cast < size_t > ( model_uv_call ) ];

	if ( model_uv_revision != model_mesh_revision ) {

		model_uv_revision = model_mesh_revision;

		if ( !assets::read_topology_mesh ( model, call, current ) || !call_uvs ( model, call, model_uv_points ) )
			model_uv_points.clear ( );

		model_uv_triangles = current.triangles;

	}

	plugin::painter& c = paint ( );
	float side = area.h - 20.0f;
	math::rect square ( area.x + 180.0f, area.y + 10.0f, side, side );
	base::writer heading;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	heading.add ( L"UVs, mesh " ).number ( model_uv_mesh ).add ( L" call " ).number ( model_uv_call );
	c.text ( heading.text ( ), render::font::SMALL_STRONG, math::vec2 ( area.x + 12.0f, area.y + 18.0f ), ink ( tone::INK ), render::align::LEFT, 160.0f );
	c.fill ( square, 0.0f, ink ( tone::BASE ) );
	c.outline ( square, 0.0f, ink ( tone::BASE ), 1.0f, ink ( tone::LINE ) );

	if ( model_uv_points.empty ( ) )
		return;

	c.push_clip ( square );

	int32_t shown = 0;
	render::color tint = ink ( tone::INK_SOFT );

	for ( int32_t t = 0; t + 2 < model_uv_triangles.count ( ) && shown < uv_pane_triangles; t += 3 ) {

		uint32_t corners [ 3 ] = { model_uv_triangles [ static_cast < size_t > ( t ) ], model_uv_triangles [ static_cast < size_t > ( t + 1 ) ], model_uv_triangles [ static_cast < size_t > ( t + 2 ) ] };

		if ( corners [ 0 ] == corners [ 1 ] || corners [ 1 ] == corners [ 2 ] )
			continue;

		shown++;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t a = corners [ k ];
			uint32_t b = corners [ ( k + 1 ) % 3 ];

			if ( a * 2 + 1 >= static_cast < uint32_t > ( model_uv_points.count ( ) ) || b * 2 + 1 >= static_cast < uint32_t > ( model_uv_points.count ( ) ) )
				continue;

			math::vec2 from ( square.x + square.w * model_uv_points [ a * 2 ], square.y + square.h * model_uv_points [ a * 2 + 1 ] );
			math::vec2 to ( square.x + square.w * model_uv_points [ b * 2 ], square.y + square.h * model_uv_points [ b * 2 + 1 ] );
			float length = math::sqrt ( ( to.x - from.x ) * ( to.x - from.x ) + ( to.y - from.y ) * ( to.y - from.y ) );
			int32_t steps = base::clamp ( static_cast < int32_t > ( length / 2.5f ), 1, 64 );

			for ( int32_t s = 0; s <= steps; s++ ) {

				float share = static_cast < float > ( s ) / static_cast < float > ( steps );

				c.fill ( math::rect ( from.x + ( to.x - from.x ) * share - 0.5f, from.y + ( to.y - from.y ) * share - 0.5f, 1.0f, 1.0f ), 0.0f, tint );

			}

		}

	}

	c.pop_clip ( );

}