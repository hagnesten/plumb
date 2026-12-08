#ifdef PLUMB_HARNESS

#include "plugins/models/harness/skeleton_all/skeleton_all.h"
#include "plugins/models/tools/skeleton/skeleton.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/shared/doc_history/doc_history.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_skeleton_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-skeleton-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t with_skeleton = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int32_t renamed_places = 0;
	int32_t reparented = 0;
	int32_t attached = 0;
	int64_t bones_total = 0;
	assets::skeleton_check totals;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"skeleton", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	auto same_world = [ ] ( const float* a, const float* b ) {

		for ( int32_t k = 0; k < 12; k++ ) {

			float tolerance = k % 4 == 3 ? 0.002f * base::max ( 1.0f, math::abs ( a [ k ] ) ) : 0.0005f;

			if ( math::abs ( a [ k ] - b [ k ] ) > tolerance )
				return false;

		}

		return true;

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

		int32_t count = assets::skeleton_bone_count ( doc );

		if ( count <= 0 )
			continue;

		with_skeleton++;
		bones_total += count;

		assets::skeleton_check check;

		assets::check_skeleton ( doc, check );
		totals.mesh_bones += check.mesh_bones;
		totals.matching += check.matching;
		totals.hashed += check.hashed;
		totals.hash_matching += check.hash_matching;

		for ( assets::editable_block& block : doc.blocks )
			block.changed = false;

		assets::editable_doc original = doc;
		const wchar_t* failure = nullptr;
		base::list < float > worlds;

		for ( int32_t b = 0; b < count; b++ ) {

			float world [ 12 ] = { };

			assets::bone_world ( doc, b, world );

			for ( float value : world )
				worlds.push ( value );

		}

		base::text old_name ( assets::skeleton_bone_name ( doc, count - 1 ) );
		int32_t places = assets::rename_bone ( doc, old_name.get ( ), L"plumb_renamed" );

		if ( places <= 0 || assets::skeleton_bone_index ( doc, old_name.get ( ) ) >= 0 || assets::skeleton_bone_index ( doc, L"plumb_renamed" ) != count - 1 )
			failure = L"rename did not take";

		for ( int32_t b = 0; !failure && b < doc.blocks.count ( ); b++ ) {

			const assets::editable_block& block = doc.blocks [ static_cast < size_t > ( b ) ];

			if ( !block.structured )
				continue;

			for ( int32_t k = 0; k < block.tree.items.count ( ) && !failure; k++ ) {

				const assets::kv3_item& item = block.tree.items [ static_cast < size_t > ( k ) ];

				if ( item.alive && item.kind == assets::kv3_kind::STRING && base::same_text ( item.text.get ( ), old_name.get ( ) ) && assets::is_bone_reference ( block.tree, k ) )
					failure = L"an old bone name is left after rename";

			}

		}

		renamed_places += places > 0 ? places : 0;

		assets::bone_transform offset;

		offset.position [ 0 ] = 1.0f;
		offset.position [ 1 ] = 2.0f;
		offset.position [ 2 ] = 3.0f;

		if ( !failure && !assets::add_bone ( doc, L"plumb_added", assets::skeleton_bone_name ( doc, 0 ), offset ) )
			failure = L"add bone failed";

		if ( !failure ) {

			float world [ 12 ];
			float expected [ 12 ];
			float local [ 12 ];

			assets::transform_to_matrix ( offset, local );
			assets::matrix_multiply ( worlds.data ( ), local, expected );

			if ( assets::skeleton_bone_count ( doc ) != count + 1 || !assets::bone_world ( doc, count, world ) || !same_world ( world, expected ) )
				failure = L"added bone is not where it was put";

		}

		int32_t moved = -1;

		for ( int32_t b = count - 1; b > 0 && moved < 0 && !failure; b-- )
			if ( assets::skeleton_parent ( doc, b ) > 0 )
				moved = b;

		if ( !failure && moved > 0 ) {

			if ( !assets::reparent_bone ( doc, assets::skeleton_bone_name ( doc, moved ), assets::skeleton_bone_name ( doc, 0 ) ) )
				failure = L"reparent failed";

			for ( int32_t b = moved; !failure && b < count; b++ ) {

				if ( b != moved && !assets::is_descendant ( doc, b, moved ) )
					continue;

				float world [ 12 ];

				if ( !assets::bone_world ( doc, b, world ) || !same_world ( world, worlds.data ( ) + b * 12 ) )
					failure = L"reparent moved a bone in the world";

			}

			if ( !failure && assets::skeleton_parent ( doc, moved ) != 0 )
				failure = L"reparent did not change the parent";

			reparented += failure ? 0 : 1;

		}

		if ( !failure ) {

			assets::skeleton_check before_bind;
			assets::skeleton_check after_bind;
			assets::bone_transform local;

			assets::check_skeleton ( doc, before_bind );
			assets::read_bone_local ( doc, 0, local );
			local.position [ 0 ] += 0.5f;
			assets::write_bone_local ( doc, 0, local );
			assets::update_inverse_binds ( doc, 0 );
			assets::check_skeleton ( doc, after_bind );

			if ( after_bind.matching < before_bind.matching )
				failure = L"inverse bind matrices do not follow the new bind pose";

		}

		int32_t attach_block = -1;
		int32_t attach_node = -1;
		const float spot [ 3 ] = { 1.0f, 1.0f, 1.0f };
		const float spot2 [ 3 ] = { 2.0f, -2.0f, 0.5f };

		if ( !failure && assets::add_attachment ( doc, L"plumb_attach", assets::skeleton_bone_name ( doc, 0 ), spot ) ) {

			if ( !assets::find_attachment ( doc, L"plumb_attach", attach_block, attach_node ) || !assets::move_attachment ( doc, L"plumb_attach", spot2 ) )
				failure = L"attachment not found after adding";

			attached += failure ? 0 : 1;

		}

		if ( !failure && ( !assets::remove_bone ( doc, L"plumb_added" ) || assets::skeleton_bone_count ( doc ) != count ) )
			failure = L"removing the added bone failed";

		if ( !failure ) {

			base::list < uint8_t > saved;
			assets::editable_doc reloaded;
			assets::editable_compare compared;

			if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) || assets::skeleton_bone_count ( reloaded ) != count )
				failure = L"did not reload identically";

		}

		if ( !failure ) {

			base::list < bool > touched;
			doc_history::doc_step step;
			doc_history::history undo;
			assets::editable_compare back;

			for ( const assets::editable_block& block : doc.blocks )
				touched.push ( block.changed );

			if ( !models::snapshot_step ( original, doc, touched, step ) )
				failure = L"nothing recorded for undo";
			else {

				undo.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );

				if ( !undo.undo ( doc ) || !assets::compare_editable_docs ( original, doc, back ) )
					failure = L"undo differs";

			}

		}

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with a skeleton " ).number ( with_skeleton ).add ( L" (" ).number ( bones_total ).add ( L" bones) renamed, given a bone, reparented, bind pose moved, attachment added and moved, bone removed, reloaded identically and undone exactly " ).number ( passed ).add ( L" names replaced " ).number ( renamed_places ).add ( L" reparented " ).number ( reparented ).add ( L" attachments added " ).number ( attached ).add ( L" mesh bones whose inverse bind matches the skeleton " ).number ( totals.matching ).add ( L" of " ).number ( totals.mesh_bones ).add ( L" physics bone hashes matching MurmurHash2 " ).number ( totals.hash_matching ).add ( L" of " ).number ( totals.hashed ) );
	write_text ( out_path, report );

	return true;

}

#endif