#ifdef PLUMB_HARNESS

#include "plugins/models/harness/presets_all/presets_all.h"
#include "plugins/models/tools/presets/presets.h"
#include "plugins/shared/harness/harness.h"
#include "assets/model/model.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_presets_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-presets-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t with_hitboxes = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t hitboxes = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"presets", archive ) ) {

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
		base::list < char > text;
		base::list < models::hitbox_preset > presets;

		assets::build_model_outline ( doc, mesh, outline );

		int32_t written = models::write_hitbox_preset ( doc, outline, text );

		if ( !written )
			continue;

		with_hitboxes++;

		const wchar_t* failure = nullptr;
		assets::editable_doc original = doc;

		if ( !models::read_hitbox_preset ( reinterpret_cast < const uint8_t* > ( text.data ( ) ), static_cast < uint64_t > ( text.count ( ) ), presets ) || presets.count ( ) != written )
			failure = L"the preset does not read back";

		for ( models::hitbox_preset& box : presets ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				box.low [ k ] = box.low [ k ] * 1.25f - 0.5f;
				box.high [ k ] = box.high [ k ] * 1.25f + 0.5f;

			}

			box.radius = box.radius > 0.0f ? box.radius + 0.75f : 0.0f;

		}

		doc_history::doc_step step;
		int32_t applied = failure ? 0 : models::apply_hitbox_preset ( doc, outline, presets, &step );

		if ( !failure && applied != written )
			failure = L"not every hitbox took its preset";

		int32_t at = 0;

		for ( const assets::outline_item& item : outline ) {

			if ( failure || item.kind != assets::outline_kind::HITBOX || item.node < 0 )
				continue;

			models::hitbox_preset box;

			if ( models::read_hitbox ( doc.blocks [ static_cast < size_t > ( item.block ) ].tree, item.node, box ) != 6 )
				continue;

			const models::hitbox_preset* wanted = nullptr;

			for ( const models::hitbox_preset& candidate : presets )
				if ( !wanted && base::compare_folded ( candidate.bone.get ( ), box.bone.get ( ) ) == 0 )
					wanted = &candidate;

			if ( at++ < written && wanted ) {

				float gap = math::abs ( box.radius - wanted->radius );

				for ( int32_t k = 0; k < 3; k++ )
					gap = base::max ( gap, base::max ( math::abs ( box.low [ k ] - wanted->low [ k ] ), math::abs ( box.high [ k ] - wanted->high [ k ] ) ) );

				bool repeated = false;

				for ( const assets::outline_item& other : outline )
					repeated = repeated || ( &other != &item && other.kind == assets::outline_kind::HITBOX && other.node >= 0 && base::compare_folded ( assets::tree_string ( doc.blocks [ static_cast < size_t > ( other.block ) ].tree, other.node, L"m_sBoneName" ), box.bone.get ( ) ) == 0 );

				if ( !repeated && gap > 1e-3f * ( 1.0f + math::abs ( wanted->high [ 0 ] ) ) )
					failure = L"a hitbox does not have its preset values";

			}

		}

		base::list < uint8_t > saved;
		assets::editable_doc reloaded;
		assets::editable_compare compared;

		if ( !failure && ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) ) )
			failure = L"the model does not reload identically";

		if ( !failure ) {

			doc_history::history undo;
			assets::editable_compare back;

			undo.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );

			if ( !undo.undo ( doc ) || !assets::compare_editable_docs ( original, doc, back ) )
				failure = L"the preset does not undo exactly";

		}

		hitboxes += written;

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with hitboxes " ).number ( with_hitboxes ).add ( L" saved as presets, changed presets applied, checked, reloaded identically and undone exactly " ).number ( passed ).add ( L" hitboxes " ).number ( hitboxes ) );
	write_text ( out_path, report );

	return true;

}

#endif