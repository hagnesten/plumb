#ifdef PLUMB_HARNESS

#include "plugins/models/harness/checks_all/checks_all.h"
#include "plugins/models/tools/checks/checks.h"
#include "plugins/models/tools/templates/templates.h"
#include "plugins/models/tools/fork/fork.h"
#include "plugins/shared/harness/harness.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_checks_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-checks-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	const wchar_t* kinds [ ] = { L"missing bone", L"weights", L"hitbox", L"material", L"joint", L"mesh" };
	int64_t found [ 6 ] = { };
	int32_t models = 0;
	int32_t checked = 0;
	int32_t clean = 0;
	int32_t injected = 0;
	int32_t caught = 0;
	int32_t listed = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"checks", archive ) ) {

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
		assets::editable_doc doc;
		assets::model_mesh mesh;
		base::text problem;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem );

		base::list < assets::outline_item > outline;
		base::list < models::model_check > checks;

		assets::build_model_outline ( doc, mesh, outline );
		models::run_model_checks ( doc, mesh, outline, &archive, checks );
		checked++;

		if ( checks.empty ( ) )
			clean++;

		for ( const models::model_check& check : checks )
			for ( int32_t k = 0; k < 6; k++ )
				if ( base::same_text ( check.kind.get ( ), kinds [ k ] ) )
					found [ k ]++;

		for ( const models::model_check& check : checks )
			if ( listed < 30 && !base::same_text ( check.kind.get ( ), L"missing bone" ) ) {

				listed++;
				append ( report, base::writer ( ).add ( L"note: " ).add ( entry.path.get ( ) ).add ( L" " ).add ( check.kind.get ( ) ).add ( L": " ).add ( check.detail.get ( ) ) );

			}

		if ( assets::skeleton_bone_count ( doc ) == 0 )
			continue;

		bool planted = false;

		for ( int32_t b = 0; b < doc.blocks.count ( ) && !planted; b++ ) {

			assets::editable_block& block = doc.blocks [ static_cast < size_t > ( b ) ];

			for ( int32_t k = 0; block.structured && k < block.tree.items.count ( ) && !planted; k++ ) {

				assets::kv3_item& item = block.tree.items [ static_cast < size_t > ( k ) ];

				if ( !item.alive || item.kind != assets::kv3_kind::STRING || !item.text.get ( ) || !*item.text.get ( ) || !assets::is_bone_reference ( block.tree, k ) )
					continue;

				item.text = base::text ( L"plumb_missing_bone" );
				planted = true;

			}

		}

		if ( !planted )
			continue;

		base::list < models::model_check > after;
		bool seen = false;

		injected++;
		models::run_model_checks ( doc, mesh, outline, &archive, after );

		for ( const models::model_check& check : after )
			seen = seen || ( base::same_text ( check.kind.get ( ), L"missing bone" ) && base::contains_folded ( check.detail.get ( ), L"plumb_missing_bone" ) );

		if ( seen )
			caught++;
		else if ( listed++ < 60 )
			append ( report, base::writer ( ).add ( L"FAIL a planted missing bone was not reported: " ).add ( entry.path.get ( ) ) );

	}

	int32_t templates = 0;

	for ( const models::model_template& wanted : models::model_templates ) {

		int32_t entry = models::find_template_entry ( archive, wanted );
		base::list < uint8_t > bytes;
		assets::editable_doc doc;
		assets::model_mesh mesh;
		base::text problem;

		if ( entry >= 0 && assets::extract_asset ( archive, entry, bytes ) && assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) && assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) && !mesh.vertices.empty ( ) && models::valid_game_path ( L"models/mine/new_model.vmdl" ) ) {

			templates++;
			append ( report, base::writer ( ).add ( L"template " ).add ( wanted.kind ).add ( L": " ).add ( archive.entries [ static_cast < size_t > ( entry ) ].path.get ( ) ).add ( L", " ).number ( mesh.vertices.count ( ) ).add ( L" vertices, " ).number ( mesh.bones.count ( ) ).add ( L" bones" ) );

		}
		else
			append ( report, base::writer ( ).add ( L"FAIL template " ).add ( wanted.kind ).add ( L" has no readable model" ) );

	}

	base::writer line;

	line.add ( L"templates " ).number ( templates ).add ( L" of " ).number ( models::model_template_count ).add ( L" | models " ).number ( models ).add ( L" checked " ).number ( checked ).add ( L" with no problems " ).number ( clean ).add ( L" planted missing bones " ).number ( injected ).add ( L" reported " ).number ( caught );

	for ( int32_t k = 0; k < 6; k++ )
		line.add ( L" | " ).add ( kinds [ k ] ).add ( L" " ).number ( found [ k ] );

	append ( report, line );
	write_text ( out_path, report );

	return true;

}

#endif