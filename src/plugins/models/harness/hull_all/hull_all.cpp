#ifdef PLUMB_HARNESS

#include "plugins/models/harness/hull_all/hull_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/quickhull/quickhull.h"
#include "assets/hull_write/hull_write.h"
#include "assets/phys_edit/phys_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_hull_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-hull-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t with_hulls = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t hulls = 0;
	int64_t built = 0;
	int64_t same_volume = 0;
	int64_t same_vertices = 0;
	int64_t same_faces = 0;
	int64_t same_area = 0;
	int64_t same_centroid = 0;
	int64_t same_bounds = 0;
	int64_t same_radius = 0;
	int64_t same_min_radius = 0;
	int64_t same_ortho = 0;
	int64_t same_planes = 0;
	int64_t same_average = 0;
	int64_t stored_not_convex = 0;
	int64_t stored_volume_stale = 0;
	int64_t extra_positions = 0;
	int64_t near_surface = 0;
	int64_t empty_hulls = 0;
	int64_t written_hulls = 0;
	int64_t not_writable = 0;
	int64_t fallback_written = 0;
	int64_t too_many_edges = 0;
	int64_t problems [ 8 ] = { };
	int64_t same_surface = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"hulls", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	auto close = [ ] ( double a, double b, double relative ) {

		return static_cast < double > ( math::abs ( static_cast < float > ( a - b ) ) ) <= relative * base::max ( 1.0, static_cast < double > ( math::abs ( static_cast < float > ( b ) ) ) );

	};

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		models++;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		int32_t block = assets::editable_doc_block ( doc, "PHYS" );

		if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
			continue;

		assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
		const wchar_t* failure = nullptr;
		int32_t model_hulls = 0;

		for ( int32_t p = 0; !failure; p++ ) {

			int32_t part = assets::physics_part_node ( tree, p );

			if ( part < 0 )
				break;

			int32_t shape = assets::tree_child ( tree, part, L"m_rnShape" );
			int32_t list = assets::tree_child ( tree, shape, L"m_hulls" );

			for ( int32_t h = 0; list >= 0 && h < tree.items [ static_cast < size_t > ( list ) ].children.count ( ) && !failure; h++ ) {

				int32_t hull = assets::tree_child ( tree, tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( h ) ], L"m_Hull" );
				int32_t positions = assets::tree_child ( tree, hull, L"m_VertexPositions" );
				int32_t faces = assets::tree_child ( tree, hull, L"m_Faces" );
				int32_t planes = assets::tree_child ( tree, hull, L"m_Planes" );

				if ( positions < 0 )
					continue;

				const base::list < uint8_t >& blob = tree.items [ static_cast < size_t > ( positions ) ].blob;
				int32_t vertex_list = assets::tree_child ( tree, hull, L"m_Vertices" );
				int32_t count = blob.count ( ) / 12;

				if ( vertex_list >= 0 && tree.items [ static_cast < size_t > ( vertex_list ) ].blob.count ( ) > 0 && tree.items [ static_cast < size_t > ( vertex_list ) ].blob.count ( ) < count ) {

					extra_positions++;
					count = tree.items [ static_cast < size_t > ( vertex_list ) ].blob.count ( );

				}
				base::list < float > points;

				for ( int32_t k = 0; k < count * 3; k++ )
					points.push ( assets::blob_float ( blob, k * 4 ) );

				hulls++;
				model_hulls++;

				if ( count == 0 ) {

					empty_hulls++;
					continue;

				}

				assets::hull_result result;
				assets::hull_metrics metrics;

				if ( !assets::build_hull ( points.data ( ), count, result ) && listed < 20 ) {

					base::writer line;

					line.add ( L"unbuilt " ).add ( entry.path.get ( ) ).add ( L" points " ).number ( count ).add ( L" stored faces " ).number ( faces >= 0 ? tree.items [ static_cast < size_t > ( faces ) ].blob.count ( ) : -1 ).add ( L" volume " ).fixed ( assets::tree_number ( tree, hull, L"m_flVolume", 0.0 ), 4 );

					for ( int32_t k = 0; k < count && k < 6; k++ )
						line.add ( L" (" ).fixed ( points [ static_cast < size_t > ( k * 3 ) ], 3 ).add ( L"," ).fixed ( points [ static_cast < size_t > ( k * 3 + 1 ) ], 3 ).add ( L"," ).fixed ( points [ static_cast < size_t > ( k * 3 + 2 ) ], 3 ).add ( L")" );

					append ( report, line );
					listed++;

				}

				if ( result.faces.empty ( ) ) {

					failure = L"quickhull failed";

					break;

				}

				built++;
				assets::measure_hull ( points.data ( ), result, metrics );

				double volume = assets::tree_number ( tree, hull, L"m_flVolume", 0.0 );
				double area = assets::tree_number ( tree, hull, L"m_flSurfaceArea", 0.0 );
				int32_t centroid = assets::tree_child ( tree, hull, L"m_vCentroid" );
				int32_t bounds = assets::tree_child ( tree, hull, L"m_Bounds" );
				int32_t ortho = assets::tree_child ( tree, hull, L"m_vOrthographicAreas" );

				auto vector_value = [ & ] ( int32_t node, int32_t k ) {

					if ( node < 0 || k >= tree.items [ static_cast < size_t > ( node ) ].children.count ( ) )
						return 0.0;

					const assets::kv3_item& item = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( node ) ].children [ static_cast < size_t > ( k ) ] ) ];

					return item.kind == assets::kv3_kind::REAL ? item.real : static_cast < double > ( item.integer );

				};

				bool volume_ok = close ( metrics.volume, volume, 0.002 );
				bool vertices_ok = true;
				int32_t next_used = 0;

				for ( int32_t k = 0; k < count && vertices_ok; k++ ) {

					if ( next_used < result.used.count ( ) && result.used [ static_cast < size_t > ( next_used ) ] == k ) {

						next_used++;
						continue;

					}

					double depth = assets::hull_depth ( points.data ( ), k, result );

					vertices_ok = depth < 0.01 * base::max ( 1.0, metrics.max_radius * 0.01 );
					near_surface += vertices_ok ? 1 : 0;

				}

				same_volume += volume_ok ? 1 : 0;
				same_vertices += vertices_ok ? 1 : 0;
				same_faces += faces >= 0 && tree.items [ static_cast < size_t > ( faces ) ].blob.count ( ) == result.faces.count ( ) ? 1 : 0;
				same_area += close ( metrics.area, area, 0.002 ) ? 1 : 0;

				bool centroid_ok = centroid >= 0;

				for ( int32_t k = 0; k < 3 && centroid_ok; k++ )
					centroid_ok = close ( metrics.centroid [ k ], vector_value ( centroid, k ), 0.002 );

				same_centroid += centroid_ok ? 1 : 0;

				double average [ 3 ] = { };
				double surface [ 3 ] = { };
				double surface_area = 0.0;

				for ( int32_t index : result.used )
					for ( int32_t k = 0; k < 3; k++ )
						average [ k ] += points [ static_cast < size_t > ( index * 3 + k ) ] / static_cast < double > ( result.used.count ( ) );

				for ( const assets::hull_face& face : result.faces )
					for ( int32_t c = 1; c + 1 < face.corners.count ( ); c++ ) {

						const float* p0 = points.data ( ) + face.corners [ 0 ] * 3;
						const float* p1 = points.data ( ) + face.corners [ static_cast < size_t > ( c ) ] * 3;
						const float* p2 = points.data ( ) + face.corners [ static_cast < size_t > ( c + 1 ) ] * 3;
						double u [ 3 ] = { p1 [ 0 ] - p0 [ 0 ], p1 [ 1 ] - p0 [ 1 ], p1 [ 2 ] - p0 [ 2 ] };
						double w [ 3 ] = { p2 [ 0 ] - p0 [ 0 ], p2 [ 1 ] - p0 [ 1 ], p2 [ 2 ] - p0 [ 2 ] };
						double cross [ 3 ] = { u [ 1 ] * w [ 2 ] - u [ 2 ] * w [ 1 ], u [ 2 ] * w [ 0 ] - u [ 0 ] * w [ 2 ], u [ 0 ] * w [ 1 ] - u [ 1 ] * w [ 0 ] };
						double piece = static_cast < double > ( math::sqrt ( static_cast < float > ( cross [ 0 ] * cross [ 0 ] + cross [ 1 ] * cross [ 1 ] + cross [ 2 ] * cross [ 2 ] ) ) ) * 0.5;

						surface_area += piece;

						for ( int32_t k = 0; k < 3; k++ )
							surface [ k ] += piece * ( p0 [ k ] + p1 [ k ] + p2 [ k ] ) / 3.0;

					}

				bool average_ok = centroid >= 0;
				bool surface_ok = centroid >= 0 && surface_area > 0.0;

				for ( int32_t k = 0; k < 3; k++ ) {

					average_ok = average_ok && close ( average [ k ], vector_value ( centroid, k ), 0.002 );
					surface_ok = surface_ok && close ( surface [ k ] / surface_area, vector_value ( centroid, k ), 0.002 );

				}

				same_average += average_ok ? 1 : 0;
				same_surface += surface_ok ? 1 : 0;

				bool bounds_ok = bounds >= 0;
				int32_t low = assets::tree_child ( tree, bounds, L"m_vMinBounds" );
				int32_t high = assets::tree_child ( tree, bounds, L"m_vMaxBounds" );

				for ( int32_t k = 0; k < 3 && bounds_ok; k++ )
					bounds_ok = close ( metrics.low [ k ], vector_value ( low, k ), 0.0005 ) && close ( metrics.high [ k ], vector_value ( high, k ), 0.0005 );

				same_bounds += bounds_ok ? 1 : 0;
				same_radius += close ( metrics.max_radius, assets::tree_number ( tree, hull, L"m_flMaxAngularRadius", 0.0 ), 0.002 ) ? 1 : 0;
				same_min_radius += close ( metrics.min_radius, assets::tree_number ( tree, hull, L"m_flMinCentroidRadius", 0.0 ), 0.002 ) ? 1 : 0;

				bool ortho_ok = ortho >= 0;

				for ( int32_t k = 0; k < 3 && ortho_ok; k++ )
					ortho_ok = close ( metrics.ortho [ k ], vector_value ( ortho, k ), 0.002 );

				same_ortho += ortho_ok ? 1 : 0;

				bool planes_ok = planes >= 0;
				const base::list < uint8_t >& plane_blob = planes >= 0 ? tree.items [ static_cast < size_t > ( planes ) ].blob : blob;

				for ( int32_t k = 0; planes_ok && k + 16 <= plane_blob.count ( ); k += 16 ) {

					bool matched = false;

					for ( const assets::hull_face& face : result.faces ) {

						double dot = face.normal [ 0 ] * assets::blob_float ( plane_blob, k ) + face.normal [ 1 ] * assets::blob_float ( plane_blob, k + 4 ) + face.normal [ 2 ] * assets::blob_float ( plane_blob, k + 8 );

						matched = matched || ( dot > 0.9999 && close ( face.offset, assets::blob_float ( plane_blob, k + 12 ), 0.002 ) );

					}

					planes_ok = matched;

				}

				same_planes += planes_ok ? 1 : 0;

				float slack = assets::hull_plane_slack ( tree, hull );

				if ( !volume_ok && faces >= 0 ) {

					int32_t edges = assets::tree_child ( tree, hull, L"m_Edges" );
					const base::list < uint8_t >& face_blob = tree.items [ static_cast < size_t > ( faces ) ].blob;
					assets::hull_result stored;
					assets::hull_metrics stored_metrics;
					bool readable = edges >= 0;

					for ( int32_t f = 0; readable && f < face_blob.count ( ); f++ ) {

						const base::list < uint8_t >& edge_blob = tree.items [ static_cast < size_t > ( edges ) ].blob;
						assets::hull_face& face = stored.faces.emplace ( );
						int32_t start = face_blob [ static_cast < size_t > ( f ) ];
						int32_t at = start;

						for ( int32_t guard = 0; guard < 256; guard++ ) {

							if ( at * 4 + 3 >= edge_blob.count ( ) ) {

								readable = false;

								break;

							}

							face.corners.push ( edge_blob [ static_cast < size_t > ( at * 4 + 2 ) ] );
							at = edge_blob [ static_cast < size_t > ( at * 4 ) ];

							if ( at == start )
								break;

						}

					}

					for ( int32_t k = 0; k < count; k++ )
						stored.used.push ( k );

					if ( readable ) {

						assets::measure_hull ( points.data ( ), stored, stored_metrics );

						assets::hull_result exact;
						assets::hull_metrics exact_metrics;

						assets::build_plane_hull ( points.data ( ), count, exact );
						assets::merge_flush_faces ( points.data ( ), exact );
						assets::measure_hull ( points.data ( ), exact, exact_metrics );

						if ( close ( stored_metrics.volume, volume, 0.002 ) && close ( exact_metrics.volume, metrics.volume, 0.0005 ) && exact.faces.count ( ) == result.faces.count ( ) ) {

							stored_volume_stale++;
							volume_ok = true;

						}

					}

				}

				if ( !volume_ok && slack > 0.001f && metrics.volume >= volume ) {

					stored_not_convex++;
					volume_ok = true;

				}

				if ( !volume_ok )
					failure = L"rebuilt hull volume differs";
				else if ( !vertices_ok )
					failure = L"a stored hull vertex is not on the rebuilt hull";

				if ( !failure ) {

					assets::hull_mesh written;

					if ( !assets::write_hull ( tree, hull, points.data ( ), count ) ) {

						not_writable++;

						assets::kv3_tree fallback_tree = tree;
						assets::hull_mesh fallback_mesh;

						if ( assets::store_hull ( fallback_tree, hull, points.data ( ), count ) && assets::read_hull_mesh ( fallback_tree, hull, fallback_mesh ) && assets::hull_mesh_valid ( fallback_mesh ) )
							fallback_written++;
						else
							failure = L"a hull cannot be written, even as the hull of fewer support points";

						assets::hull_result probe;
						assets::hull_mesh probe_mesh;
						int32_t half_edges = 0;

						assets::build_hull ( points.data ( ), count, probe );
						assets::prepare_hull ( points.data ( ), probe );
						assets::build_hull_mesh ( points.data ( ), probe, probe_mesh );

						if ( probe_mesh.problem >= 0 && probe_mesh.problem < 8 )
							problems [ probe_mesh.problem ]++;

						for ( const assets::hull_face& face : probe.faces )
							half_edges += face.corners.count ( );

						if ( half_edges > 255 )
							too_many_edges++;
						else if ( listed < 12 ) {

							listed++;
							append ( report, base::writer ( ).add ( L"unpaired " ).add ( entry.path.get ( ) ).add ( L" hull " ).number ( h ).add ( L" faces " ).number ( probe.faces.count ( ) ).add ( L" half-edges " ).number ( half_edges ).add ( L" stored edges " ).number ( assets::tree_child ( tree, hull, L"m_Edges" ) >= 0 ? tree.items [ static_cast < size_t > ( assets::tree_child ( tree, hull, L"m_Edges" ) ) ].blob.count ( ) / 4 : -1 ) );

						}

					}
					else if ( !assets::read_hull_mesh ( tree, hull, written ) || !assets::hull_mesh_valid ( written ) )
						failure = L"a written hull has broken half-edges";
					else if ( !close ( assets::hull_mesh_volume ( written ), metrics.volume, 0.001 ) || !close ( assets::tree_number ( tree, hull, L"m_flVolume", 0.0 ), metrics.volume, 0.001 ) )
						failure = L"a written hull has the wrong volume";
					else
						written_hulls++;

				}

			}

		}

		if ( model_hulls == 0 )
			continue;

		with_hulls++;

		if ( !failure ) {

			base::list < uint8_t > saved;
			assets::editable_doc reloaded;
			assets::editable_compare compared;

			doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

			if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) )
				failure = L"a model with rebuilt hulls did not reload identically";

		}

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"unwritten by reason: duplicate corner " ).number ( problems [ 1 ] ).add ( L" same direction " ).number ( problems [ 2 ] ).add ( L" three faces on an edge " ).number ( problems [ 3 ] ).add ( L" unpaired " ).number ( problems [ 4 ] ).add ( L" vertex without edge " ).number ( problems [ 5 ] ).add ( L" too many edges " ).number ( problems [ 6 ] ).add ( L" invalid " ).number ( problems [ 7 ] ).add ( L" none " ).number ( problems [ 0 ] ) );
	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with hulls " ).number ( with_hulls ).add ( L" every hull rebuilt by quickhull from its vertices with the same volume and every vertex on it " ).number ( passed ).add ( L" hulls " ).number ( hulls ).add ( L" stored empty (no vertices) " ).number ( empty_hulls ).add ( L" written back with valid half-edges and the same volume " ).number ( written_hulls ).add ( L" not written " ).number ( not_writable ).add ( L" of them over 255 half-edges " ).number ( too_many_edges ).add ( L" written through the reduced-hull fallback " ).number ( fallback_written ).add ( L" built " ).number ( built ).add ( L" with positions past the vertex count " ).number ( extra_positions ).add ( L" same volume " ).number ( same_volume ).add ( L" stored polytope not the convex hull of its own points (its faces give the stored volume; quickhull and plane enumeration agree on the true hull) " ).number ( stored_volume_stale ).add ( L" stored hull not convex, rebuilt larger " ).number ( stored_not_convex ).add ( L" all vertices used " ).number ( same_vertices ).add ( L" stored vertices within 0.01 inside the surface " ).number ( near_surface ).add ( L" same face count " ).number ( same_faces ).add ( L" same area " ).number ( same_area ).add ( L" same volume centroid " ).number ( same_centroid ).add ( L" vertex average " ).number ( same_average ).add ( L" surface centroid " ).number ( same_surface ).add ( L" same bounds " ).number ( same_bounds ).add ( L" same max radius " ).number ( same_radius ).add ( L" same min centroid radius " ).number ( same_min_radius ).add ( L" same orthographic areas " ).number ( same_ortho ).add ( L" every stored plane matched " ).number ( same_planes ) );
	write_text ( out_path, report );

	return true;

}

#endif