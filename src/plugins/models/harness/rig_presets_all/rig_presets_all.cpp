#ifdef PLUMB_HARNESS

#include "plugins/models/harness/rig_presets_all/rig_presets_all.h"
#include "plugins/models/tools/presets/presets.h"
#include "plugins/models/tools/skeleton/skeleton.h"
#include "plugins/shared/harness/harness.h"
#include "assets/model/model.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_rig_presets_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-rig-presets-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t tested = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t attachment_total = 0;
	int64_t joint_total = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"rigpresets", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;
		assets::model_mesh mesh;
		base::text problem;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem );

		base::list < assets::outline_item > outline;
		base::list < models::attachment_preset > attachments;
		base::list < models::joint_preset > joints;
		base::list < models::attachment_preset > read_attachments;
		base::list < models::joint_preset > read_joints;
		base::list < char > text;

		assets::build_model_outline ( doc, mesh, outline );

		if ( !models::collect_rig_presets ( doc, outline, attachments, joints ) )
			continue;

		tested++;
		models::write_rig_preset ( attachments, joints, text );

		const wchar_t* failure = nullptr;

		if ( models::read_rig_preset ( reinterpret_cast < const uint8_t* > ( text.data ( ) ), static_cast < uint64_t > ( text.count ( ) ), read_attachments, read_joints ) != attachments.count ( ) + joints.count ( ) )
			failure = L"the preset does not read back";

		for ( models::attachment_preset& item : read_attachments )
			for ( int32_t k = 0; k < 3; k++ )
				item.offset [ k ] += 0.5f + static_cast < float > ( k );

		for ( models::joint_preset& item : read_joints ) {

			item.swing = item.swing * 0.5f + 1.0f;
			item.twist_min = item.twist_min * 0.5f - 1.0f;
			item.twist_max = item.twist_max * 0.5f + 1.0f;

		}

		assets::editable_doc before = doc;

		for ( assets::editable_block& block : doc.blocks )
			block.changed = false;

		int32_t applied = failure ? 0 : models::apply_rig_preset ( doc, read_attachments, read_joints );
		base::list < models::attachment_preset > after_attachments;
		base::list < models::joint_preset > after_joints;
		base::list < assets::outline_item > after_outline;
		base::list < bool > touched;
		doc_history::doc_step step;

		if ( !failure && applied != read_attachments.count ( ) + read_joints.count ( ) )
			failure = L"not every attachment and joint took its preset";

		assets::build_model_outline ( doc, mesh, after_outline );
		models::collect_rig_presets ( doc, after_outline, after_attachments, after_joints );

		for ( const models::attachment_preset& want : read_attachments ) {

			const models::attachment_preset* got = nullptr;

			for ( const models::attachment_preset& candidate : after_attachments )
				if ( !got && base::same_text ( candidate.name.get ( ), want.name.get ( ) ) )
					got = &candidate;

			for ( int32_t k = 0; !failure && got && k < 3; k++ )
				if ( math::abs ( got->offset [ k ] - want.offset [ k ] ) > 1e-3f * ( 1.0f + math::abs ( want.offset [ k ] ) ) )
					failure = L"an attachment does not have its preset offset";

		}

		for ( int32_t j = 0; !failure && j < read_joints.count ( ) && j < after_joints.count ( ); j++ ) {

			const models::joint_preset& want = read_joints [ static_cast < size_t > ( j ) ];
			const models::joint_preset& got = after_joints [ static_cast < size_t > ( j ) ];

			if ( math::abs ( got.swing - want.swing ) > 1e-3f || math::abs ( got.twist_min - want.twist_min ) > 1e-3f || math::abs ( got.twist_max - want.twist_max ) > 1e-3f )
				failure = L"a joint does not have its preset limits";

		}

		for ( const assets::editable_block& block : doc.blocks )
			touched.push ( block.changed );

		base::list < uint8_t > saved;
		assets::editable_doc reloaded;
		assets::editable_compare compared;

		if ( !failure && ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) ) )
			failure = L"the model does not reload identically";

		if ( !failure && models::snapshot_step ( before, doc, touched, step ) ) {

			doc_history::history undo;
			assets::editable_compare back;

			undo.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );

			if ( !undo.undo ( doc ) || !assets::compare_editable_docs ( before, doc, back ) )
				failure = L"the preset does not undo exactly";

		}

		attachment_total += attachments.count ( );
		joint_total += joints.count ( );

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"models with attachments or joints " ).number ( tested ).add ( L" saved as presets, changed presets applied, checked, reloaded identically and undone exactly " ).number ( passed ).add ( L" attachments " ).number ( attachment_total ).add ( L" joints " ).number ( joint_total ) );
	write_text ( out_path, report );

	return true;

}

#endif