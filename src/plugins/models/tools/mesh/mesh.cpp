#include "plugins/models/tools/mesh/mesh.h"
#include "assets/meshopt/meshopt.h"
#include "assets/meshopt_encode/meshopt_encode.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::build_vertex_spans ( const assets::editable_doc& doc, base::list < vertex_span >& out, int32_t& total ) {

	out.clear ( );
	total = 0;

	int32_t meshes = assets::embedded_mesh_count ( doc );

	for ( int32_t m = 0; m < meshes; m++ ) {

		base::list < assets::mesh_vertex_data > buffers;

		if ( !assets::read_mesh_vertices ( doc, m, buffers ) )
			return false;

		for ( const assets::mesh_vertex_data& data : buffers ) {

			if ( data.position_offset < 0 || ( data.position_format != assets::format_float3 && data.position_format != assets::format_float4 ) || data.bytes.count ( ) < data.count * data.stride )
				continue;

			vertex_span& span = out.emplace ( );

			span.mesh = m;
			span.buffer = data.buffer;
			span.first = total;
			span.count = data.count;
			total += data.count;

		}

	}

	return true;

}

bool models::move_vertices_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, const float* offset, float scale, doc_history::doc_step* step ) {

	if ( selection.empty ( ) )
		return false;

	float center [ 3 ] = { };
	int32_t counted = 0;
	int32_t control = assets::control_block ( doc );
	int32_t loaded_mesh = -1;
	base::list < assets::mesh_vertex_data > buffers;
	base::list < bool > touched;

	auto flush = [ & ] ( ) {

		for ( int32_t b = 0; b < buffers.count ( ) && b < touched.count ( ); b++ ) {

			if ( !touched [ static_cast < size_t > ( b ) ] )
				continue;

			assets::mesh_vertex_data& data = buffers [ static_cast < size_t > ( b ) ];

			if ( step ) {

				doc_history::doc_raw& raw = step->raws.emplace ( );

				raw.block = data.block;
				raw.before = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

			}

			assets::store_mesh_vertices ( doc, data );

			if ( step )
				step->raws [ static_cast < size_t > ( step->raws.count ( ) - 1 ) ].after = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

		}

	};

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( const vertex_span& span : spans ) {

			bool any = false;

			for ( int32_t index : selection )
				any = any || ( index >= span.first && index < span.first + span.count );

			if ( !any )
				continue;

			if ( span.mesh != loaded_mesh ) {

				if ( pass == 1 && loaded_mesh >= 0 )
					flush ( );

				if ( !assets::read_mesh_vertices ( doc, span.mesh, buffers ) )
					return false;

				loaded_mesh = span.mesh;
				touched.clear ( );

				for ( int32_t b = 0; b < buffers.count ( ); b++ )
					touched.push ( false );

			}

			int32_t slot = -1;

			for ( int32_t b = 0; b < buffers.count ( ); b++ )
				if ( buffers [ static_cast < size_t > ( b ) ].buffer == span.buffer )
					slot = b;

			if ( slot < 0 )
				return false;

			assets::mesh_vertex_data& data = buffers [ static_cast < size_t > ( slot ) ];

			for ( int32_t index : selection ) {

				if ( index < span.first || index >= span.first + span.count )
					continue;

				float position [ 3 ] = { };

				if ( !assets::mesh_position ( data, index - span.first, position ) )
					continue;

				if ( pass == 0 ) {

					for ( int32_t k = 0; k < 3; k++ )
						center [ k ] += position [ k ];

					counted++;

				} else {

					for ( int32_t k = 0; k < 3; k++ )
						position [ k ] = center [ k ] + ( position [ k ] - center [ k ] ) * scale + offset [ k ];

					assets::set_mesh_position ( data, index - span.first, position );
					touched [ static_cast < size_t > ( slot ) ] = true;

				}

			}

		}

		if ( pass == 0 ) {

			if ( !counted )
				return false;

			for ( int32_t k = 0; k < 3; k++ )
				center [ k ] /= static_cast < float > ( counted );

			if ( step ) {

				step->block = control;
				step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

			}

			loaded_mesh = -1;

		}

	}

	flush ( );

	if ( step )
		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	return true;

}

int32_t models::count_live_triangles ( const assets::model_mesh& mesh ) {

	int32_t live = 0;

	for ( int32_t i = 0; i + 2 < mesh.indices.count ( ); i += 3 ) {

		uint32_t a = mesh.indices [ static_cast < size_t > ( i ) ];
		uint32_t b = mesh.indices [ static_cast < size_t > ( i + 1 ) ];
		uint32_t c = mesh.indices [ static_cast < size_t > ( i + 2 ) ];

		live += a != b && b != c && a != c ? 1 : 0;

	}

	return live;

}

int32_t models::delete_faces_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, doc_history::doc_step* step ) {

	if ( selection.empty ( ) || spans.empty ( ) )
		return 0;

	int32_t high = 0;

	for ( const vertex_span& span : spans )
		high = base::max ( high, span.first + span.count );

	base::list < bool > marked;

	for ( int32_t k = 0; k < high; k++ )
		marked.push ( false );

	for ( int32_t index : selection )
		if ( index >= 0 && index < high )
			marked [ static_cast < size_t > ( index ) ] = true;

	int32_t control = assets::control_block ( doc );
	int32_t removed = 0;
	int32_t meshes = assets::embedded_mesh_count ( doc );

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	for ( int32_t m = 0; m < meshes; m++ ) {

		const vertex_span* first_span = nullptr;

		for ( const vertex_span& span : spans )
			if ( span.mesh == m && !first_span )
				first_span = &span;

		if ( !first_span )
			continue;

		base::list < assets::mesh_index_data > buffers;

		if ( !assets::read_mesh_indices ( doc, m, buffers ) )
			continue;

		for ( assets::mesh_index_data& data : buffers ) {

			const vertex_span* span = first_span;

			for ( const vertex_span& candidate : spans )
				if ( candidate.mesh == m && candidate.buffer == data.buffer )
					span = &candidate;

			int32_t changed = 0;

			for ( int32_t i = 0; i + 2 < data.values.count ( ); i += 3 ) {

				bool all = true;

				for ( int32_t k = 0; k < 3; k++ ) {

					int64_t global = static_cast < int64_t > ( span->first ) + data.values [ static_cast < size_t > ( i + k ) ];

					all = all && data.values [ static_cast < size_t > ( i + k ) ] < static_cast < uint32_t > ( span->count ) && marked [ static_cast < size_t > ( global ) ];

				}

				uint32_t a = data.values [ static_cast < size_t > ( i ) ];

				if ( !all || ( a == data.values [ static_cast < size_t > ( i + 1 ) ] && a == data.values [ static_cast < size_t > ( i + 2 ) ] ) )
					continue;

				data.values [ static_cast < size_t > ( i + 1 ) ] = a;
				data.values [ static_cast < size_t > ( i + 2 ) ] = a;
				changed++;

			}

			if ( !changed )
				continue;

			if ( step ) {

				doc_history::doc_raw& raw = step->raws.emplace ( );

				raw.block = data.block;
				raw.before = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

			}

			assets::store_mesh_indices ( doc, data );

			if ( step )
				step->raws [ static_cast < size_t > ( step->raws.count ( ) - 1 ) ].after = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

			removed += changed;

		}

	}

	if ( step )
		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	return removed;

}

bool models::transform_mesh_doc ( assets::editable_doc& doc, int32_t mesh, const float* offset, float scale, doc_history::doc_step* step ) {

	base::list < assets::mesh_vertex_data > buffers;

	if ( !assets::read_mesh_vertices ( doc, mesh, buffers ) || buffers.empty ( ) )
		return false;

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };
	int32_t seen = 0;

	for ( const assets::mesh_vertex_data& data : buffers ) {

		for ( int32_t v = 0; v < data.count; v++ ) {

			float position [ 3 ] = { };

			if ( !assets::mesh_position ( data, v, position ) )
				break;

			for ( int32_t k = 0; k < 3; k++ ) {

				low [ k ] = base::min ( low [ k ], position [ k ] );
				high [ k ] = base::max ( high [ k ], position [ k ] );

			}

			seen++;

		}

	}

	if ( !seen )
		return false;

	int32_t control = assets::control_block ( doc );

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	for ( assets::mesh_vertex_data& data : buffers ) {

		if ( data.position_offset < 0 )
			continue;

		if ( step ) {

			doc_history::doc_raw& raw = step->raws.emplace ( );

			raw.block = data.block;
			raw.before = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

		}

		for ( int32_t v = 0; v < data.count; v++ ) {

			float position [ 3 ] = { };

			if ( !assets::mesh_position ( data, v, position ) )
				break;

			for ( int32_t k = 0; k < 3; k++ ) {

				float center = ( low [ k ] + high [ k ] ) * 0.5f;

				position [ k ] = center + ( position [ k ] - center ) * scale + offset [ k ];

			}

			assets::set_mesh_position ( data, v, position );

		}

		assets::store_mesh_vertices ( doc, data );

		if ( step )
			step->raws [ static_cast < size_t > ( step->raws.count ( ) - 1 ) ].after = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

	}

	if ( step )
		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	return true;

}

int32_t models::editor::model_mesh_number ( int32_t row ) const {

	if ( row < 0 || row >= model_outline.count ( ) || model_outline [ static_cast < size_t > ( row ) ].kind != assets::outline_kind::MESH )
		return -1;

	int32_t number = 0;

	for ( int32_t r = 0; r < row; r++ )
		number += model_outline [ static_cast < size_t > ( r ) ].kind == assets::outline_kind::MESH ? 1 : 0;

	return number;

}

bool models::editor::model_buffer_report ( base::writer& text ) const {

	int32_t meshes = assets::embedded_mesh_count ( model );
	int32_t lines = 0;
	int32_t buffers = 0;
	int32_t exact = 0;
	int64_t stored_total = 0;
	int64_t encoded_total = 0;

	for ( int32_t m = 0; m < meshes; m++ ) {

		base::list < assets::mesh_vertex_data > vertex_list;
		base::list < assets::mesh_index_data > index_list;

		assets::read_mesh_vertices ( model, m, vertex_list );
		assets::read_mesh_indices ( model, m, index_list );

		for ( const assets::mesh_vertex_data& data : vertex_list ) {

			const base::list < uint8_t >& raw = model.blocks [ static_cast < size_t > ( data.block ) ].raw;
			int64_t stored = data.descriptor >= 0 ? assets::raw_u32 ( raw, static_cast < uint64_t > ( data.descriptor ) + 20 ) : raw.count ( );
			base::list < uint8_t > encoded;
			base::list < uint8_t > decoded;
			bool same = true;

			assets::encode_vertices ( data.bytes.data ( ), data.count, data.stride, data.version, encoded );
			same = assets::decode_vertices ( encoded.data ( ), static_cast < uint64_t > ( encoded.count ( ) ), data.count, data.stride, decoded ) && decoded.count ( ) == data.bytes.count ( );

			for ( int32_t k = 0; same && k < decoded.count ( ); k++ )
				same = decoded [ static_cast < size_t > ( k ) ] == data.bytes [ static_cast < size_t > ( k ) ];

			buffers++;
			exact += same ? 1 : 0;
			stored_total += stored;
			encoded_total += encoded.count ( );

			if ( lines++ < 64 )
				text.add ( L"mesh " ).number ( m ).add ( L" vertex buffer " ).number ( data.buffer ).add ( L": " ).number ( data.count ).add ( L" x " ).number ( data.stride ).add ( L" bytes, " ).add ( data.meshopt ? L"meshopt" : L"plain" ).add ( L", stored " ).number ( stored ).add ( L", encoded " ).number ( encoded.count ( ) ).add ( same ? L", decodes exactly\n" : L", DECODE MISMATCH\n" );

		}

		for ( const assets::mesh_index_data& data : index_list ) {

			const base::list < uint8_t >& raw = model.blocks [ static_cast < size_t > ( data.block ) ].raw;
			int64_t stored = data.descriptor >= 0 ? assets::raw_u32 ( raw, static_cast < uint64_t > ( data.descriptor ) + 20 ) : raw.count ( );
			base::list < uint8_t > encoded;
			base::list < uint32_t > decoded;
			bool same = true;

			assets::encode_indices ( data.values.data ( ), data.values.count ( ), data.version, encoded );
			same = assets::decode_indices ( encoded.data ( ), static_cast < uint64_t > ( encoded.count ( ) ), data.count, decoded ) && decoded.count ( ) == data.values.count ( ) && assets::same_triangles ( data.values.data ( ), decoded.data ( ), data.values.count ( ) );

			buffers++;
			exact += same ? 1 : 0;
			stored_total += stored;
			encoded_total += encoded.count ( );

			if ( lines++ < 64 )
				text.add ( L"mesh " ).number ( m ).add ( L" index buffer " ).number ( data.buffer ).add ( L": " ).number ( data.count ).add ( L" x " ).number ( data.stride ).add ( L" bytes, " ).add ( data.meshopt ? L"meshopt" : L"plain" ).add ( L", stored " ).number ( stored ).add ( L", encoded " ).number ( encoded.count ( ) ).add ( same ? L", decodes exactly\n" : L", DECODE MISMATCH\n" );

		}

	}

	text.add ( L"buffers " ).number ( buffers ).add ( L" decoding exactly " ).number ( exact ).add ( L" stored bytes " ).number ( stored_total ).add ( L" encoded bytes " ).number ( encoded_total );

	return buffers > 0;

}

float models::editor::draw_mesh_tools( float y, float left, float right ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	math::rect field ( left, y + row_h + 2.0f, right - left - 30.0f, 24.0f );

	bool physics = outline_pick >= 0 && outline_pick < model_outline.count ( ) && model_outline [ static_cast < size_t > ( outline_pick ) ].kind == assets::outline_kind::PHYSICS;

	c.text ( physics ? L"Move and scale: x y z, then scale" : L"Move and scale this mesh: x y z in Source units, then scale", render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left - ( physics ? 60.0f : 0.0f ) );

	if ( physics ) {

		base::writer note;

		if ( icon_button ( make_id ( "model_hull_rebuild" ), math::vec2 ( right - 40.0f, y + row_h * 0.5f ), 22.0f, icons::REFRESH, 10.0f, L"Rebuild this part's hulls from their vertices" ) ) {

			model_hull_edit ( outline_pick, false, note );
			model_save_note = base::text ( note.text ( ) );

		}

		if ( !model_selection.empty ( ) && icon_button ( make_id ( "model_hull_selection" ), math::vec2 ( right - 12.0f, y + row_h * 0.5f ), 22.0f, icons::SHIELD, 10.0f, L"Replace the first hull with the hull of the selected vertices" ) ) {

			note.clear ( );
			model_hull_edit ( outline_pick, true, note );
			model_save_note = base::text ( note.text ( ) );

		}

	}

	bool entered = text_field ( make_id ( "model_mesh_move" ), model_mesh_field, field, L"0 0 4 1.5", icons::EXPORT, render::font::MONO );

	if ( icon_button ( make_id ( "model_mesh_apply" ), math::vec2 ( right - 12.0f, field.center ( ).y ), 22.0f, icons::CHECK, 11.0f, L"Apply as one undo step" ) || entered ) {

		double values [ 4 ] = { 0.0, 0.0, 0.0, 1.0 };
		const wchar_t* at = model_mesh_field.text;

		for ( int32_t k = 0; k < 4 && at && *at; k++ ) {

			wchar_t part [ 32 ] = { };
			int32_t n = 0;

			while ( *at == L' ' )
				at++;

			while ( *at && *at != L' ' && n < 31 )
				part [ n++ ] = *at++;

			if ( part [ 0 ] )
				base::parse_real ( part, values [ k ] );

		}

		float offset [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };

		if ( physics )
			model_transform_physics ( outline_pick, offset, static_cast < float > ( values [ 3 ] ) );
		else
			model_transform_mesh ( model_mesh_number ( outline_pick ), offset, static_cast < float > ( values [ 3 ] ) );

	}

	return field.bottom ( ) + 12.0f;

}

bool models::editor::model_transform_mesh ( int32_t mesh, const float* offset, float scale ) {

	doc_history::doc_step step;

	if ( !transform_mesh_doc ( model, mesh, offset, scale, &step ) )
		return false;

	base::writer label;

	label.add ( L"Transform mesh " ).number ( mesh );
	step.label = base::text ( label.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}