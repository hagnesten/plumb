#ifdef PLUMB_HARNESS

#include "plugins/models/harness/edit_all/edit_all.h"
#include "plugins/models/tools/save/save.h"
#include "plugins/shared/harness/harness.h"
#include "assets/model/model.h"
#include "assets/vmdl/vmdl.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t harness::first_of_kind ( const assets::kv3_tree& tree, assets::kv3_kind kind, const wchar_t* key ) {

	for ( int32_t i = 0; i < tree.items.count ( ); i++ ) {

		const assets::kv3_item& item = tree.items [ static_cast < size_t > ( i ) ];

		if ( item.alive && item.kind == kind && ( !key || ( item.keyed && base::same_text ( item.key.get ( ), key ) ) ) )
			return i;

	}

	return -1;

}

int32_t harness::edit_editable_doc ( assets::editable_doc& doc ) {

	int32_t edits = 0;

	for ( assets::editable_block& block : doc.blocks ) {

		if ( !block.structured )
			continue;

		int32_t surface = first_of_kind ( block.tree, assets::kv3_kind::STRING, L"m_sSurfaceProperty" );
		int32_t radius = first_of_kind ( block.tree, assets::kv3_kind::REAL, L"m_flShapeRadius" );
		int32_t spheres = first_of_kind ( block.tree, assets::kv3_kind::ARRAY, L"m_boneSphere" );
		int32_t sphere = spheres >= 0 && !block.tree.items [ static_cast < size_t > ( spheres ) ].children.empty ( ) ? block.tree.items [ static_cast < size_t > ( spheres ) ].children [ 0 ] : -1;

		if ( sphere >= 0 && block.tree.items [ static_cast < size_t > ( sphere ) ].kind != assets::kv3_kind::REAL )
			sphere = -1;

		if ( surface >= 0 ) {

			assets::tree_set_string ( block.tree, surface, L"metal" );
			edits++;

		}

		if ( radius >= 0 ) {

			assets::tree_set_number ( block.tree, radius, block.tree.items [ static_cast < size_t > ( radius ) ].real + 0.5 );
			edits++;

		}

		if ( sphere >= 0 ) {

			assets::tree_set_number ( block.tree, sphere, block.tree.items [ static_cast < size_t > ( sphere ) ].real * 1.25 );
			edits++;

		}

	}

	return edits;

}

bool harness::model_edit_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-edit-all" );
	const wchar_t* out_path = argument ( L"--model-out" );
	const wchar_t* work = argument ( L"--model-work" );

	if ( !archive_path || !out_path || !work )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t passed = 0;
	int32_t edited = 0;
	int32_t skipped = 0;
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
		assets::model_mesh before;
		base::text problem;
		const wchar_t* failure = nullptr;

		if ( !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			failure = L"load";

		bool had_mesh = assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), before, problem );
		int32_t changes = failure ? 0 : edit_editable_doc ( doc );

		edited += changes > 0 ? 1 : 0;

		base::writer path;
		assets::editable_compare compared;

		if ( !failure && !models::model_output_path ( work, entry.path.get ( ), path ) )
			failure = L"path";

		if ( !failure && !models::save_model_to ( doc, path.text ( ) ) )
			failure = L"save";

		if ( !failure && !models::verify_saved_model ( doc, path.text ( ), compared ) )
			failure = L"reload differs";

		if ( !failure ) {

			base::list < uint8_t > saved;
			assets::model_mesh after;
			base::text after_problem;
			base::list < uint8_t > written;

			assets::save_editable_doc ( doc, written );

			bool has_mesh = assets::load_vmdl ( written.data ( ), static_cast < uint64_t > ( written.count ( ) ), after, after_problem );

			if ( had_mesh != has_mesh || before.vertices.count ( ) != after.vertices.count ( ) || before.bones.count ( ) != after.bones.count ( ) )
				failure = L"mesh differs";

		}

		if ( !failure )
			passed++;
		else if ( listed < 40 ) {

			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );
			listed++;

		}

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" edited, saved as .vmdl_c and reloaded identically " ).number ( passed ).add ( L" of " ).number ( models - skipped ).add ( L" on disk, " ).number ( edited ).add ( L" with field edits, missing parts " ).number ( skipped ) );
	write_text ( out_path, report );

	return true;

}

#endif