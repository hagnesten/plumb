#include "plugins/shared/doc_gate/doc_gate.h"
#include "plugins/shared/harness/harness.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/writer/writer.h"

bool doc_gate::run_roundtrip ( const wchar_t* archive_path, const wchar_t* extension, extra_check extra, gate_totals& totals, base::list < char >& report ) {

	platform::mapping map;
	assets::asset_archive archive;
	int32_t listed = 0;

	totals = gate_totals ( );

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"gate", archive ) ) {

		harness::append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );

		return false;

	}

	harness::map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), extension ) )
			continue;

		totals.files++;

		base::list < uint8_t > bytes;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) ) {

			totals.skipped++;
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

			totals.loaded++;

			if ( !assets::save_editable_doc ( doc, saved ) )
				problem = L"save";
			else if ( !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), again ) )
				problem = L"reload";
			else if ( !assets::compare_editable_docs ( doc, again, compared ) )
				problem = L"blocks differ";

		}

		if ( !problem ) {

			totals.identical++;
			totals.original_bytes += bytes.count ( );
			totals.written_bytes += saved.count ( );

			if ( !extra || extra ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ) ) )
				totals.extra_same++;
			else if ( listed < 40 ) {

				harness::append ( report, base::writer ( ).add ( L"DECODED DIFFERS " ).add ( entry.path.get ( ) ) );
				listed++;

			}

			continue;

		}

		if ( listed < 40 ) {

			wchar_t name [ 5 ] = { };

			assets::fourcc_text ( compared.first_fourcc, name );
			harness::append ( report, base::writer ( ).add ( L"FAIL " ).add ( problem ).add ( L" " ).add ( compared.first_fourcc ? name : L"" ).add ( L" " ).add ( entry.path.get ( ) ) );
			listed++;

		}

	}

	return true;

}