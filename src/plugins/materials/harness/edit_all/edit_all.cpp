#ifdef PLUMB_HARNESS

#include "plugins/materials/harness/edit_all/edit_all.h"
#include "plugins/materials/tools/save/save.h"
#include "plugins/shared/harness/harness.h"
#include "assets/material_params/material_params.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::edit_material_doc ( assets::editable_doc& doc ) {

	assets::material_rows table;

	if ( !assets::build_material_rows ( doc, table ) )
		return false;

	assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( table.block ) ].tree;
	const double tint [ 4 ] = { 0.5, 0.25, 1.0, 1.0 };
	const double flag [ 1 ] = { 1.0 };
	int32_t tint_row = assets::material_find_row ( table, L"g_vColorTint" );
	int32_t flag_row = assets::material_find_row ( table, L"F_DISABLE_Z_BUFFERING" );

	if ( tint_row >= 0 ) {

		const base::list < int32_t >& parts = tree.items [ static_cast < size_t > ( table.rows [ static_cast < size_t > ( tint_row ) ].value ) ].children;

		for ( int32_t k = 0; k < 4 && k < parts.count ( ); k++ )
			assets::tree_set_number ( tree, parts [ static_cast < size_t > ( k ) ], tint [ k ] );

	} else if ( assets::material_add_param ( tree, assets::material_param_vector, L"g_vColorTint", tint, 4 ) < 0 )
		return false;

	if ( flag_row >= 0 )
		tree.items [ static_cast < size_t > ( table.rows [ static_cast < size_t > ( flag_row ) ].value ) ].integer = 1;
	else if ( assets::material_add_param ( tree, assets::material_param_int, L"F_DISABLE_Z_BUFFERING", flag, 1 ) < 0 )
		return false;

	doc.blocks [ static_cast < size_t > ( table.block ) ].changed = true;

	return true;

}

bool harness::material_edit_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--material-edit-all" );
	const wchar_t* out_path = argument ( L"--material-out" );
	const wchar_t* work = argument ( L"--material-work" );

	if ( !archive_path || !out_path || !work )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t found = 0;
	int32_t passed = 0;
	int32_t skipped = 0;
	int32_t listed = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"materials", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmat_c" ) )
			continue;

		found++;

		base::list < uint8_t > bytes;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) ) {

			skipped++;
			continue;

		}

		assets::editable_doc doc;
		base::writer path;
		assets::editable_compare compared;
		const wchar_t* failure = nullptr;

		if ( !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			failure = L"load";

		if ( !failure && !edit_material_doc ( doc ) )
			failure = L"edit";

		if ( !failure && !materials::material_output_path ( work, entry.path.get ( ), path ) )
			failure = L"path";

		if ( !failure && !materials::save_material_to ( doc, path.text ( ) ) )
			failure = L"save";

		if ( !failure && !materials::verify_saved_material ( doc, path.text ( ), compared ) )
			failure = L"reload differs";

		if ( !failure ) {

			base::list < uint8_t > written;
			assets::material_info info;
			bool tinted = false;
			bool flagged = false;

			assets::save_editable_doc ( doc, written );

			if ( assets::read_material ( written.data ( ), static_cast < uint64_t > ( written.count ( ) ), info ) ) {

				for ( const assets::material_param& param : info.params ) {

					tinted = tinted || ( base::same_text ( param.name.get ( ), L"g_vColorTint" ) && param.kind == assets::material_param_vector );
					flagged = flagged || ( base::same_text ( param.name.get ( ), L"F_DISABLE_Z_BUFFERING" ) && base::same_text ( param.value.get ( ), L"1" ) );

				}

			}

			if ( !tinted || !flagged )
				failure = L"edit not read back";

		}

		if ( !failure )
			passed++;
		else if ( listed < 40 ) {

			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );
			listed++;

		}

	}

	append ( report, base::writer ( ).add ( L"materials " ).number ( found ).add ( L" given a tint and a depth flag, saved as .vmat_c, reloaded identically and read back by the material reader " ).number ( passed ).add ( L" of " ).number ( found - skipped ).add ( L" on disk, missing parts " ).number ( skipped ) );
	write_text ( out_path, report );

	return true;

}

#endif