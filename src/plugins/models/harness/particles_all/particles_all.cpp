#ifdef PLUMB_HARNESS

#include "plugins/models/harness/particles_all/particles_all.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/shared/stage/stage.h"
#include "assets/model/model.h"
#include "assets/vmdl/vmdl.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool harness::edited_source::read_map ( const wchar_t* texture, stage::model_map& out ) {

	return base_source && base_source->read_map ( texture, out );

}

bool harness::edited_source::read_bytes ( const wchar_t* path, base::list < uint8_t >& out ) {

	if ( path && !base::compare_folded ( path, edited_path.get ( ) ) ) {

		out = edited_bytes;
		served++;

		return true;

	}

	return base_source && base_source->read_bytes ( path, out );

}

bool harness::model_particles_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-particles-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	services::local_archive source;

	if ( !source.open ( archive_path ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	int32_t models = 0;
	int32_t with_mesh = 0;
	int32_t drawn = 0;
	int32_t edited = 0;
	int32_t edited_drawn = 0;
	int32_t not_editable = 0;
	int64_t vertices = 0;
	int64_t moved_vertices = 0;
	int32_t listed = 0;

	for ( int32_t i = 0; i < source.files.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = source.files.entries [ static_cast < size_t > ( i ) ];
		const wchar_t* compiled = entry.path.get ( );

		if ( !assets::ends_with_folded ( compiled, L".vmdl_c" ) || assets::entry_missing ( source.files, entry ) )
			continue;

		models++;

		base::list < uint8_t > bytes;
		assets::model_mesh direct;
		base::text problem;

		if ( !assets::extract_asset ( source.files, i, bytes ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), direct, problem ) || direct.vertices.empty ( ) )
			continue;

		with_mesh++;

		base::writer plain;
		int32_t length = base::text_length ( compiled );

		for ( int32_t k = 0; k + 2 < length; k++ )
			plain.add ( compiled [ k ] );

		stage::particle_stage particles;

		particles.source = &source;

		int32_t index = particles.model ( plain.text ( ) );
		bool shown = index >= 0 && particles.models [ static_cast < size_t > ( index ) ].vertices.count ( ) == direct.vertices.count ( );

		drawn += shown ? 1 : 0;
		vertices += direct.vertices.count ( );

		if ( !shown && listed++ < 20 )
			append ( report, base::writer ( ).add ( L"FAIL not drawn as a model particle " ).add ( compiled ) );

		if ( with_mesh % 10 != 1 )
			continue;

		assets::editable_doc doc;
		base::list < assets::mesh_vertex_data > buffers;

		if ( !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) || assets::embedded_mesh_count ( doc ) < 1 || !assets::read_mesh_vertices ( doc, 0, buffers ) || buffers.empty ( ) ) {

			not_editable++;

			continue;

		}

		for ( assets::mesh_vertex_data& data : buffers ) {

			for ( int32_t v = 0; v < data.count; v++ ) {

				float position [ 3 ];

				if ( !assets::mesh_position ( data, v, position ) )
					continue;

				position [ 2 ] += 1.0f;
				assets::set_mesh_position ( data, v, position );

			}

			assets::store_mesh_vertices ( doc, data );

		}

		edited_source changed;

		changed.base_source = &source;
		changed.edited_path = base::text ( compiled );

		if ( !assets::save_editable_doc ( doc, changed.edited_bytes ) ) {

			not_editable++;

			continue;

		}

		edited++;

		stage::particle_stage again;

		again.source = &changed;

		int32_t moved_index = again.model ( plain.text ( ) );
		bool moved_ok = moved_index >= 0 && changed.served > 0;
		int32_t moved = 0;

		if ( moved_ok ) {

			const assets::model_mesh& shown_mesh = again.models [ static_cast < size_t > ( moved_index ) ];

			moved_ok = shown_mesh.vertices.count ( ) == direct.vertices.count ( );

			for ( int32_t v = 0; moved_ok && v < direct.vertices.count ( ); v++ ) {

				float rise = shown_mesh.vertices [ static_cast < size_t > ( v ) ].position [ 1 ] - direct.vertices [ static_cast < size_t > ( v ) ].position [ 1 ];

				if ( math::abs ( rise - 1.0f ) < 0.05f )
					moved++;
				else if ( math::abs ( rise ) > 0.05f )
					moved_ok = false;

			}

			moved_ok = moved_ok && moved > 0;

		}

		edited_drawn += moved_ok ? 1 : 0;
		moved_vertices += moved;

		if ( !moved_ok && listed++ < 20 )
			append ( report, base::writer ( ).add ( L"FAIL edited model not drawn with its edit " ).add ( compiled ) );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with meshes " ).number ( with_mesh ).add ( L" loaded by the Particle Editor's model stage as Render Models particles with every vertex " ).number ( drawn ).add ( L" vertices " ).number ( vertices ).add ( L" | every 10th edited (mesh 0 raised one unit), saved and served at its game path through the archive service " ).number ( edited ).add ( L" drawn with the edit " ).number ( edited_drawn ).add ( L" vertices moved " ).number ( moved_vertices ).add ( L" not editable " ).number ( not_editable ) );
	write_text ( out_path, report );

	return true;

}

#endif