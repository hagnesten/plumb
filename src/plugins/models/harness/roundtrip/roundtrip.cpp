#ifdef PLUMB_HARNESS

#include "plugins/models/harness/roundtrip/roundtrip.h"
#include "plugins/shared/harness/harness.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "assets/kv3_text/kv3_text.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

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
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t loaded = 0;
	int32_t identical = 0;
	int32_t meshes_same = 0;
	int32_t skipped = 0;
	int64_t original_bytes = 0;
	int64_t written_bytes = 0;
	int32_t listed = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"models", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		models++;

		base::list < uint8_t > bytes;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) ) {

			skipped++;
			continue;

		}

		assets::editable_doc doc;
		assets::editable_doc again;
		base::list < uint8_t > saved;
		assets::editable_compare compared;
		const wchar_t* problem = nullptr;

		if ( !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			problem = L"load";
		else {

			loaded++;

			if ( !assets::save_editable_doc ( doc, saved ) )
				problem = L"save";
			else if ( !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), again ) )
				problem = L"reload";
			else if ( !assets::compare_editable_docs ( doc, again, compared ) )
				problem = L"blocks differ";

		}

		if ( !problem ) {

			identical++;
			original_bytes += bytes.count ( );
			written_bytes += saved.count ( );

			assets::model_mesh before;
			assets::model_mesh after;
			base::text before_problem;
			base::text after_problem;
			bool before_ok = assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), before, before_problem );
			bool after_ok = assets::load_vmdl ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), after, after_problem );

			if ( before_ok == after_ok && before.vertices.count ( ) == after.vertices.count ( ) && before.indices.count ( ) == after.indices.count ( ) && before.bones.count ( ) == after.bones.count ( ) && before.parts.count ( ) == after.parts.count ( ) )
				meshes_same++;
			else if ( listed < 40 ) {

				append ( report, base::writer ( ).add ( L"MESH DIFFERS " ).add ( entry.path.get ( ) ) );
				listed++;

			}

			continue;

		}

		if ( listed < 40 ) {

			wchar_t name [ 5 ] = { };

			assets::fourcc_text ( compared.first_fourcc, name );
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( problem ).add ( L" " ).add ( compared.first_fourcc ? name : L"" ).add ( L" " ).add ( entry.path.get ( ) ) );
			listed++;

		}

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" loaded " ).number ( loaded ).add ( L" saved and reloaded identically " ).number ( identical ).add ( L" meshes identical " ).number ( meshes_same ).add ( L" missing parts " ).number ( skipped ).add ( L" bytes original " ).number ( original_bytes ).add ( L" written " ).number ( written_bytes ) );
	write_text ( out_path, report );

	return true;

}

#endif