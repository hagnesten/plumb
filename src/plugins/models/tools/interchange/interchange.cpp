#include "plugins/models/tools/interchange/interchange.h"
#include "plugins/models/tools/gltf_io/gltf_io.h"
#include "assets/dmx_model/dmx_model.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/files/files.h"

int32_t models::snap_positions ( const assets::model_mesh& mesh, base::list < float >& wanted ) {

	int32_t moved = 0;

	for ( int32_t v = 0; v < mesh.vertices.count ( ) && v * 3 + 2 < wanted.count ( ); v++ ) {

		const float* old = mesh.vertices [ static_cast < size_t > ( v ) ].position;
		float* now = wanted.data ( ) + v * 3;
		bool same = true;

		for ( int32_t k = 0; k < 3; k++ )
			same = same && math::abs ( now [ k ] - old [ k ] ) <= interchange_snap * ( 1.0f + math::abs ( old [ k ] ) );

		if ( same )
			for ( int32_t k = 0; k < 3; k++ )
				now [ k ] = old [ k ];
		else
			moved++;

	}

	return moved;

}

int32_t models::lod_corner_count ( const assets::model_mesh& mesh ) {

	int32_t corners = 0;

	for ( const assets::model_part& part : mesh.parts )
		if ( ( part.lod_mask & 1 ) && part.index_count )
			corners += static_cast < int32_t > ( part.index_count / 3 * 3 );

	return corners;

}

bool models::smd_positions ( const assets::model_mesh& mesh, const assets::smd_scene& scene, base::list < float >& out ) {

	if ( scene.corners.count ( ) != lod_corner_count ( mesh ) )
		return false;

	out.clear ( );

	for ( const assets::model_vertex& vertex : mesh.vertices )
		for ( int32_t k = 0; k < 3; k++ )
			out.push ( vertex.position [ k ] );

	int32_t at = 0;

	for ( const assets::model_part& part : mesh.parts ) {

		if ( !( part.lod_mask & 1 ) || !part.index_count )
			continue;

		for ( uint32_t k = 0; k < part.index_count / 3 * 3; k++, at++ ) {

			uint32_t vertex = mesh.indices [ static_cast < size_t > ( part.first_index + k ) ];

			assets::smd_to_view ( scene.corners [ static_cast < size_t > ( at ) ].position, out.data ( ) + vertex * 3 );

		}

	}

	return true;

}

bool models::editor::model_export_file ( const wchar_t* path, base::writer& note ) {

	if ( path && base::ends_with_folded ( path, L".glb" ) )
		return model_export_gltf ( path, note );

	bool obj = path && base::ends_with_folded ( path, L".obj" );
	bool smd = path && base::ends_with_folded ( path, L".smd" );
	bool dmx = path && base::ends_with_folded ( path, L".dmx" );

	if ( model_mesh.vertices.empty ( ) || ( !obj && !smd && !dmx ) ) {

		note.add ( L"Open a model and give a .glb, .obj, .smd or .dmx path." );

		return false;

	}

	base::list < char > text;

	if ( dmx ) {

		assets::dmx_document document;

		assets::model_to_dmx ( model_mesh, document );
		assets::write_dmx_text ( document, text );
		smd = true;

	} else if ( obj )
		assets::write_obj ( model_mesh, model.path.get ( ), text );
	else
		assets::write_smd ( model_mesh, text );

	if ( !files::write ( path, text.data ( ), text.count ( ) ) ) {

		note.add ( L"Could not write " ).add ( path ).add ( L". Check that the folder exists." );

		return false;

	}

	note.add ( L"Exported " ).add ( path ).add ( L": " ).number ( model_mesh.vertices.count ( ) ).add ( L" vertices, " ).number ( lod_corner_count ( model_mesh ) / 3 ).add ( L" triangles" );

	if ( smd )
		note.add ( L", " ).number ( model_mesh.bones.count ( ) ).add ( L" bones" );

	return true;

}

bool models::editor::model_import_file ( const wchar_t* path, base::writer& note ) {

	if ( path && base::ends_with_folded ( path, L".glb" ) )
		return model_import_gltf ( path, note );

	bool obj = path && base::ends_with_folded ( path, L".obj" );
	base::list < char > bytes;
	base::list < float > wanted;

	if ( !path || !files::read ( path, bytes ) ) {

		note.add ( L"The file could not be read." );

		return false;

	}

	if ( obj ) {

		assets::obj_scene scene;

		if ( !assets::read_obj ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) ), scene ) ) {

			note.add ( L"Not a readable .obj." );

			return false;

		}

		if ( scene.positions.count ( ) / 3 != model_mesh.vertices.count ( ) ) {

			note.add ( L"The .obj has " ).number ( scene.positions.count ( ) / 3 ).add ( L" vertices and the model has " ).number ( model_mesh.vertices.count ( ) ).add ( L"; importing into an existing model needs the same vertices, as exported." );

			return false;

		}

		wanted = static_cast < base::list < float >&& > ( scene.positions );

	}
	else if ( base::ends_with_folded ( path, L".smd" ) ) {

		assets::smd_scene scene;

		if ( !assets::read_smd ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) ), scene ) ) {

			note.add ( L"Not a readable .smd." );

			return false;

		}

		if ( !smd_positions ( model_mesh, scene, wanted ) ) {

			note.add ( L"The .smd has " ).number ( scene.corners.count ( ) / 3 ).add ( L" triangles and the model has " ).number ( lod_corner_count ( model_mesh ) / 3 ).add ( L"; importing into an existing model needs the same triangles, as exported." );

			return false;

		}

	}
	else {

		note.add ( L"Give a .glb, .obj or .smd file." );

		return false;

	}

	if ( !snap_positions ( model_mesh, wanted ) ) {

		note.add ( L"The file matches the model; no vertex moved." );

		return true;

	}

	if ( !model_refresh_spans ( ) ) {

		note.add ( L"This model's mesh cannot be edited." );

		return false;

	}

	doc_history::doc_step step;
	int32_t moved = 0;

	if ( !set_vertex_positions_doc ( model, model_spans, wanted.data ( ), wanted.count ( ) / 3, &step, moved ) || moved == 0 ) {

		note.add ( L"The file matches the model; no vertex moved." );

		return moved == 0;

	}

	note.add ( L"Imported " ).add ( path ).add ( L": " ).number ( moved ).add ( L" vertices moved" );
	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}