#include "plugins/models/tools/weights/weights.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const wchar_t* const models::weight_op_names [ 8 ] = { L"add", L"subtract", L"set", L"smooth", L"normalize", L"mirror", L"auto", L"transfer" };

void models::read_mesh_weights ( const assets::model_mesh& mesh, base::list < assets::vertex_weights >& out ) {

	out.clear ( );

	for ( const assets::model_vertex& vertex : mesh.vertices ) {

		assets::vertex_weights& made = out.emplace ( );
		base::list < assets::weight_entry > entries;

		for ( int32_t k = 0; k < assets::weight_slots; k++ ) {

			if ( vertex.weights [ k ] <= 0.0f )
				continue;

			assets::weight_entry& entry = entries.emplace ( );

			entry.bone = vertex.bones [ k ];
			entry.weight = vertex.weights [ k ];

		}

		made.bones [ 0 ] = vertex.bones [ 0 ];
		assets::keep_strongest ( entries, made );

	}

}

int32_t models::mirror_bone ( const assets::model_mesh& mesh, int32_t bone ) {

	if ( bone < 0 || bone >= mesh.bones.count ( ) )
		return bone;

	const wchar_t* name = mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( );
	int32_t length = 0;

	while ( name [ length ] && length < 255 )
		length++;

	const wchar_t* from [ 8 ] = { L"_L", L"_R", L"_l", L"_r", L"Left", L"Right", L"left", L"right" };
	const wchar_t* to [ 8 ] = { L"_R", L"_L", L"_r", L"_l", L"Right", L"Left", L"right", L"left" };
	const int32_t sizes [ 8 ] = { 2, 2, 2, 2, 4, 5, 4, 5 };

	for ( int32_t i = 0; i < length; i++ )
		for ( int32_t p = 0; p < 8; p++ ) {

			int32_t n = sizes [ p ];
			bool match = i + n <= length;

			for ( int32_t k = 0; match && k < n; k++ )
				match = name [ i + k ] == from [ p ] [ k ];

			if ( match && n == 2 && i + n < length && name [ i + n ] != L'_' && ( name [ i + n ] < L'0' || name [ i + n ] > L'9' ) )
				match = false;

			if ( !match )
				continue;

			wchar_t rebuilt [ 264 ] = { };
			int32_t at = 0;

			for ( int32_t k = 0; k < i; k++ )
				rebuilt [ at++ ] = name [ k ];

			for ( int32_t k = 0; to [ p ] [ k ]; k++ )
				rebuilt [ at++ ] = to [ p ] [ k ];

			for ( int32_t k = i + n; k < length; k++ )
				rebuilt [ at++ ] = name [ k ];

			for ( int32_t b = 0; b < mesh.bones.count ( ); b++ )
				if ( base::same_text ( mesh.bones [ static_cast < size_t > ( b ) ].name.get ( ), rebuilt ) )
					return b;

		}

	return bone;

}

int32_t models::mirror_axis ( const assets::model_mesh& mesh ) {

	float spread [ 3 ] = { };

	for ( int32_t b = 0; b < mesh.bones.count ( ); b++ ) {

		int32_t other = mirror_bone ( mesh, b );

		if ( other == b )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			spread [ k ] += math::abs ( mesh.bones [ static_cast < size_t > ( b ) ].world [ 12 + k ] - mesh.bones [ static_cast < size_t > ( other ) ].world [ 12 + k ] );

	}

	int32_t best = 0;

	for ( int32_t k = 1; k < 3; k++ )
		if ( spread [ k ] > spread [ best ] )
			best = k;

	return best;

}

int32_t models::grid_cell ( const point_grid& grid, const float* position, int32_t* coordinates ) {

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t c = static_cast < int32_t > ( ( position [ k ] - grid.low [ k ] ) / grid.cell );

		coordinates [ k ] = c < 0 ? 0 : ( c >= grid.size ? grid.size - 1 : c );

	}

	return ( coordinates [ 2 ] * grid.size + coordinates [ 1 ] ) * grid.size + coordinates [ 0 ];

}

void models::build_point_grid ( const assets::model_mesh& mesh, const base::list < int32_t >& points, point_grid& out ) {

	out = point_grid ( );

	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( int32_t k = 0; k < 3; k++ )
		out.low [ k ] = 1e30f;

	for ( int32_t index : points )
		for ( int32_t k = 0; k < 3; k++ ) {

			out.low [ k ] = base::min ( out.low [ k ], mesh.vertices [ static_cast < size_t > ( index ) ].position [ k ] );
			high [ k ] = base::max ( high [ k ], mesh.vertices [ static_cast < size_t > ( index ) ].position [ k ] );

		}

	float extent = base::max ( high [ 0 ] - out.low [ 0 ], base::max ( high [ 1 ] - out.low [ 1 ], high [ 2 ] - out.low [ 2 ] ) );

	out.size = 32;
	out.cell = base::max ( extent / static_cast < float > ( out.size ), 1e-4f );

	for ( int32_t i = 0; i < out.size * out.size * out.size; i++ )
		out.heads.push ( -1 );

	for ( int32_t i = 0; i < points.count ( ); i++ ) {

		int32_t coordinates [ 3 ];
		int32_t cell = grid_cell ( out, mesh.vertices [ static_cast < size_t > ( points [ static_cast < size_t > ( i ) ] ) ].position, coordinates );

		out.points.push ( points [ static_cast < size_t > ( i ) ] );
		out.next.push ( out.heads [ static_cast < size_t > ( cell ) ] );
		out.heads [ static_cast < size_t > ( cell ) ] = i;

	}

}

int32_t models::nearest_point ( const assets::model_mesh& mesh, const point_grid& grid, const float* position, int32_t prefer ) {

	int32_t center [ 3 ];
	int32_t best = -1;
	float best_distance = 1e30f;

	grid_cell ( grid, position, center );

	for ( int32_t radius = 0; radius < grid.size; radius++ ) {

		for ( int32_t z = center [ 2 ] - radius; z <= center [ 2 ] + radius; z++ )
			for ( int32_t y = center [ 1 ] - radius; y <= center [ 1 ] + radius; y++ )
				for ( int32_t x = center [ 0 ] - radius; x <= center [ 0 ] + radius; x++ ) {

					if ( x < 0 || y < 0 || z < 0 || x >= grid.size || y >= grid.size || z >= grid.size )
						continue;

					if ( base::max ( math::abs ( static_cast < float > ( x - center [ 0 ] ) ), base::max ( math::abs ( static_cast < float > ( y - center [ 1 ] ) ), math::abs ( static_cast < float > ( z - center [ 2 ] ) ) ) ) < static_cast < float > ( radius ) )
						continue;

					for ( int32_t at = grid.heads [ static_cast < size_t > ( ( z * grid.size + y ) * grid.size + x ) ]; at >= 0; at = grid.next [ static_cast < size_t > ( at ) ] ) {

						int32_t index = grid.points [ static_cast < size_t > ( at ) ];
						const float* p = mesh.vertices [ static_cast < size_t > ( index ) ].position;
						float d = ( p [ 0 ] - position [ 0 ] ) * ( p [ 0 ] - position [ 0 ] ) + ( p [ 1 ] - position [ 1 ] ) * ( p [ 1 ] - position [ 1 ] ) + ( p [ 2 ] - position [ 2 ] ) * ( p [ 2 ] - position [ 2 ] );

						if ( d < best_distance || ( d == best_distance && index == prefer ) ) {

							best_distance = d;
							best = index;

						}

					}

				}

		if ( best >= 0 && math::sqrt ( best_distance ) <= static_cast < float > ( radius ) * grid.cell )
			break;

	}

	return best;

}

void models::auto_weights ( const assets::model_mesh& mesh, const float* position, assets::vertex_weights& out ) {

	base::list < bool > deform;
	base::list < assets::weight_entry > entries;

	for ( int32_t b = 0; b < mesh.bones.count ( ); b++ )
		deform.push ( false );

	for ( const assets::model_vertex& vertex : mesh.vertices )
		for ( int32_t k = 0; k < 4; k++ )
			if ( vertex.weights [ k ] > 0.0f && vertex.bones [ k ] < mesh.bones.count ( ) )
				deform [ vertex.bones [ k ] ] = true;

	for ( int32_t b = 0; b < mesh.bones.count ( ); b++ ) {

		if ( !deform [ static_cast < size_t > ( b ) ] )
			continue;

		const float* start = mesh.bones [ static_cast < size_t > ( b ) ].world + 12;
		float best = 1e30f;
		bool child = false;

		for ( int32_t c = 0; c < mesh.bones.count ( ); c++ ) {

			if ( mesh.bones [ static_cast < size_t > ( c ) ].parent != b )
				continue;

			const float* end = mesh.bones [ static_cast < size_t > ( c ) ].world + 12;
			float axis [ 3 ] = { end [ 0 ] - start [ 0 ], end [ 1 ] - start [ 1 ], end [ 2 ] - start [ 2 ] };
			float to [ 3 ] = { position [ 0 ] - start [ 0 ], position [ 1 ] - start [ 1 ], position [ 2 ] - start [ 2 ] };
			float length = axis [ 0 ] * axis [ 0 ] + axis [ 1 ] * axis [ 1 ] + axis [ 2 ] * axis [ 2 ];
			float t = length > 0.0f ? base::max ( 0.0f, base::min ( 1.0f, ( to [ 0 ] * axis [ 0 ] + to [ 1 ] * axis [ 1 ] + to [ 2 ] * axis [ 2 ] ) / length ) ) : 0.0f;
			float d [ 3 ] = { to [ 0 ] - axis [ 0 ] * t, to [ 1 ] - axis [ 1 ] * t, to [ 2 ] - axis [ 2 ] * t };

			best = base::min ( best, d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );
			child = true;

		}

		if ( !child ) {

			float d [ 3 ] = { position [ 0 ] - start [ 0 ], position [ 1 ] - start [ 1 ], position [ 2 ] - start [ 2 ] };

			best = d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ];

		}

		assets::weight_entry& entry = entries.emplace ( );

		entry.bone = b;
		entry.weight = 1.0f / ( ( best + 0.01f ) * ( best + 0.01f ) );

	}

	assets::keep_strongest ( entries, out );

}

bool models::compute_weight_op ( const assets::model_mesh& mesh, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, weight_op op, int32_t bone, float amount, int32_t source_mesh, base::list < assets::vertex_weights >& values ) {

	base::list < assets::vertex_weights > original;

	read_mesh_weights ( mesh, original );
	values = original;

	int32_t total = mesh.vertices.count ( );

	if ( selection.empty ( ) || !mesh.skinned )
		return false;

	if ( ( op == weight_op::ADD || op == weight_op::SUBTRACT || op == weight_op::SET ) && ( bone < 0 || bone >= mesh.bones.count ( ) ) )
		return false;

	if ( op == weight_op::SMOOTH ) {

		base::list < int32_t > starts;
		base::list < int32_t > links;
		base::list < int32_t > fill;

		for ( int32_t v = 0; v <= total; v++ )
			starts.push ( 0 );

		for ( int32_t i = 0; i + 2 < mesh.indices.count ( ); i += 3 )
			for ( int32_t a = 0; a < 3; a++ ) {

				uint32_t from = mesh.indices [ static_cast < size_t > ( i + a ) ];

				if ( from < static_cast < uint32_t > ( total ) )
					starts [ from + 1 ] += 2;

			}

		for ( int32_t v = 0; v < total; v++ ) {

			starts [ static_cast < size_t > ( v + 1 ) ] += starts [ static_cast < size_t > ( v ) ];
			fill.push ( starts [ static_cast < size_t > ( v ) ] );

		}

		links.resize ( starts [ static_cast < size_t > ( total ) ] );

		for ( int32_t i = 0; i + 2 < mesh.indices.count ( ); i += 3 )
			for ( int32_t a = 0; a < 3; a++ ) {

				uint32_t from = mesh.indices [ static_cast < size_t > ( i + a ) ];

				if ( from >= static_cast < uint32_t > ( total ) )
					continue;

				for ( int32_t b = 1; b < 3; b++ )
					links [ static_cast < size_t > ( fill [ from ]++ ) ] = static_cast < int32_t > ( mesh.indices [ static_cast < size_t > ( i + ( a + b ) % 3 ) ] );

			}

		for ( int32_t v : selection ) {

			if ( v < 0 || v >= total )
				continue;

			base::list < assets::vertex_weights > sources;
			base::list < float > factors;

			sources.push ( original [ static_cast < size_t > ( v ) ] );
			factors.push ( 2.0f );

			for ( int32_t at = starts [ static_cast < size_t > ( v ) ]; at < fill [ static_cast < size_t > ( v ) ]; at++ ) {

				int32_t n = links [ static_cast < size_t > ( at ) ];

				if ( n < 0 || n >= total || n == v )
					continue;

				sources.push ( original [ static_cast < size_t > ( n ) ] );
				factors.push ( 1.0f );

			}

			assets::blend_weights ( sources.data ( ), factors.data ( ), sources.count ( ), values [ static_cast < size_t > ( v ) ] );

		}

		return true;

	}

	if ( op == weight_op::MIRROR || op == weight_op::TRANSFER ) {

		base::list < int32_t > pool;
		point_grid grid;
		int32_t axis = mirror_axis ( mesh );

		for ( const vertex_span& span : spans )
			if ( op == weight_op::MIRROR || span.mesh == source_mesh )
				for ( int32_t v = span.first; v < span.first + span.count && v < total; v++ )
					pool.push ( v );

		if ( pool.empty ( ) )
			return false;

		build_point_grid ( mesh, pool, grid );

		for ( int32_t v : selection ) {

			if ( v < 0 || v >= total )
				continue;

			float position [ 3 ] = { mesh.vertices [ static_cast < size_t > ( v ) ].position [ 0 ], mesh.vertices [ static_cast < size_t > ( v ) ].position [ 1 ], mesh.vertices [ static_cast < size_t > ( v ) ].position [ 2 ] };

			if ( op == weight_op::MIRROR )
				position [ axis ] = -position [ axis ];

			int32_t found = nearest_point ( mesh, grid, position, v );

			if ( found < 0 )
				continue;

			if ( op == weight_op::TRANSFER ) {

				values [ static_cast < size_t > ( v ) ] = original [ static_cast < size_t > ( found ) ];

				continue;

			}

			const float* p = mesh.vertices [ static_cast < size_t > ( found ) ].position;
			float d = math::sqrt ( ( p [ 0 ] - position [ 0 ] ) * ( p [ 0 ] - position [ 0 ] ) + ( p [ 1 ] - position [ 1 ] ) * ( p [ 1 ] - position [ 1 ] ) + ( p [ 2 ] - position [ 2 ] ) * ( p [ 2 ] - position [ 2 ] ) );

			if ( d > 0.05f )
				continue;

			assets::vertex_weights mirrored = original [ static_cast < size_t > ( found ) ];

			for ( int32_t k = 0; k < assets::weight_slots; k++ )
				if ( mirrored.bones [ k ] >= 0 )
					mirrored.bones [ k ] = mirror_bone ( mesh, mirrored.bones [ k ] );

			values [ static_cast < size_t > ( v ) ] = mirrored;

		}

		return true;

	}

	for ( int32_t v : selection ) {

		if ( v < 0 || v >= total )
			continue;

		assets::vertex_weights& value = values [ static_cast < size_t > ( v ) ];

		if ( op == weight_op::ADD )
			assets::add_weight ( value, bone, amount );
		else if ( op == weight_op::SUBTRACT )
			assets::add_weight ( value, bone, -amount );
		else if ( op == weight_op::SET )
			assets::set_weight ( value, bone, amount );
		else if ( op == weight_op::NORMALIZE )
			assets::quantize_weights ( value );
		else if ( op == weight_op::AUTO )
			auto_weights ( mesh, mesh.vertices [ static_cast < size_t > ( v ) ].position, value );

	}

	return true;

}

int32_t models::write_weights_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, const base::list < assets::vertex_weights >& values, doc_history::doc_step* step ) {

	int32_t control = assets::control_block ( doc );
	int32_t data_block = assets::editable_doc_block ( doc, "DATA" );

	if ( control < 0 || data_block < 0 || selection.empty ( ) )
		return 0;

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		doc_history::doc_tree& tree = step->trees.emplace ( );

		tree.block = data_block;
		tree.before = doc.blocks [ static_cast < size_t > ( data_block ) ].tree;

	}

	int32_t total = values.count ( );
	base::list < bool > marked;

	for ( int32_t v = 0; v < total; v++ )
		marked.push ( false );

	for ( int32_t v : selection )
		if ( v >= 0 && v < total )
			marked [ static_cast < size_t > ( v ) ] = true;

	int32_t written = 0;
	int32_t meshes = assets::embedded_mesh_count ( doc );

	for ( int32_t m = 0; m < meshes; m++ ) {

		base::list < assets::mesh_vertex_data > buffers;

		if ( !assets::read_mesh_vertices ( doc, m, buffers ) )
			continue;

		int32_t mesh_index = assets::embedded_mesh_index ( doc, m );

		for ( assets::mesh_vertex_data& data : buffers ) {

			const vertex_span* span = nullptr;

			for ( const vertex_span& candidate : spans )
				if ( candidate.mesh == m && candidate.buffer == data.buffer )
					span = &candidate;

			if ( !span || data.index_offset < 0 || data.weight_offset < 0 )
				continue;

			int32_t changed = 0;

			for ( int32_t local = 0; local < span->count && local < data.count; local++ ) {

				int32_t v = span->first + local;

				if ( v >= total || !marked [ static_cast < size_t > ( v ) ] )
					continue;

				const assets::vertex_weights& value = values [ static_cast < size_t > ( v ) ];
				int32_t indices [ 4 ] = { };
				float weights [ 4 ] = { };
				bool ok = true;
				int32_t first_local = -1;

				for ( int32_t k = 0; k < 4 && ok; k++ ) {

					if ( value.bones [ k ] < 0 )
						continue;

					indices [ k ] = assets::ensure_remapped_bone ( doc, mesh_index, value.bones [ k ] );
					weights [ k ] = value.weights [ k ];
					ok = indices [ k ] >= 0;

					if ( first_local < 0 )
						first_local = indices [ k ];

				}

				for ( int32_t k = 0; k < 4; k++ )
					if ( value.bones [ k ] < 0 ) {

						indices [ k ] = first_local < 0 ? 0 : first_local;
						weights [ k ] = 0.0f;

					}

				if ( ok && assets::write_blend ( data, local, indices, weights ) )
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

			written += changed;

		}

	}

	if ( step ) {

		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;
		step->trees [ 0 ].after = doc.blocks [ static_cast < size_t > ( data_block ) ].tree;

	}

	return written;

}

int32_t models::editor::model_weight_op ( int32_t op, int32_t bone, float amount, int32_t source_mesh, base::writer& note ) {

	if ( model_selection.empty ( ) || !model_refresh_spans ( ) ) {

		note.add ( L"Select vertices first." );

		return 0;

	}

	base::list < assets::vertex_weights > values;

	if ( !compute_weight_op ( model_mesh, model_spans, model_selection, static_cast < weight_op > ( op ), bone, amount, source_mesh, values ) ) {

		note.add ( L"That weight edit needs a skinned model and, for add, subtract and set, a picked bone." );

		return 0;

	}

	doc_history::doc_step step;
	int32_t written = write_weights_doc ( model, model_spans, model_selection, values, &step );

	if ( written <= 0 ) {

		note.add ( L"No vertex weights changed." );

		return 0;

	}

	note.add ( L"Weights " ).add ( weight_op_names [ op ] ).add ( L" on " ).number ( written ).add ( L" vertices" );

	if ( bone >= 0 && bone < model_mesh.bones.count ( ) && op <= 2 )
		note.add ( L" for " ).add ( model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) );

	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return written;

}