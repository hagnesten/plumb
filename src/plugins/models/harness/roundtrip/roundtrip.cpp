#ifdef PLUMB_HARNESS

#include "plugins/models/harness/roundtrip/roundtrip.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/shared/doc_gate/doc_gate.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/vmdl/vmdl.h"
#include "base/files/files.h"
#include "assets/kv3_text/kv3_text.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::same_model_mesh ( const uint8_t* before, uint64_t before_size, const uint8_t* after, uint64_t after_size ) {

	assets::model_mesh left;
	assets::model_mesh right;
	base::text left_problem;
	base::text right_problem;
	bool left_ok = assets::load_vmdl ( before, before_size, left, left_problem );
	bool right_ok = assets::load_vmdl ( after, after_size, right, right_problem );

	return left_ok == right_ok && left.vertices.count ( ) == right.vertices.count ( ) && left.indices.count ( ) == right.indices.count ( ) && left.bones.count ( ) == right.bones.count ( ) && left.parts.count ( ) == right.parts.count ( );

}

bool harness::model_roundtrip_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-roundtrip" );
	const wchar_t* out_path = argument ( L"--model-out" );
	const wchar_t* dump_path = argument ( L"--model-dump" );

	if ( dump_path && out_path ) {

		base::list < char > bytes;
		base::list < char > text;
		assets::editable_doc doc;

		if ( files::read_limited ( dump_path, bytes, 1 << 28 ) && assets::load_editable_doc ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) ) {

			for ( const assets::editable_block& block : doc.blocks ) {

				wchar_t name [ 5 ] = { };

				assets::fourcc_text ( block.fourcc, name );
				append ( text, base::writer ( ).add ( L"=== " ).add ( name ).add ( block.structured ? L"" : L" binary" ) );

				if ( block.structured ) {

					base::list < char > kv3;

					assets::kv3_write_text ( block.tree, kv3 );

					for ( char letter : kv3 )
						text.push ( letter );

					text.push ( '\n' );

				}

			}

		} else
			append ( text, base::writer ( ).add ( L"FAIL load " ).add ( dump_path ) );

		write_text ( out_path, text );

		return true;

	}

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	doc_gate::gate_totals totals;

	doc_gate::run_roundtrip ( archive_path, L".vmdl_c", same_model_mesh, totals, report );
	append ( report, base::writer ( ).add ( L"models " ).number ( totals.files ).add ( L" loaded " ).number ( totals.loaded ).add ( L" saved and reloaded identically " ).number ( totals.identical ).add ( L" meshes identical " ).number ( totals.extra_same ).add ( L" missing parts " ).number ( totals.skipped ).add ( L" bytes original " ).number ( totals.original_bytes ).add ( L" written " ).number ( totals.written_bytes ) );
	write_text ( out_path, report );

	return true;

}

#endif