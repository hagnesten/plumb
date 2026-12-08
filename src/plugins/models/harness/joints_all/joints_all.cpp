#ifdef PLUMB_HARNESS

#include "plugins/models/harness/joints_all/joints_all.h"
#include "plugins/models/tools/joints/joints.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/shared/doc_history/doc_history.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_joints_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-joints-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t with_joints = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t joints_total = 0;
	int64_t anchored = 0;
	int64_t agreeing = 0;
	int32_t ragdolls = 0;
	float worst_stretch = 0.0f;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"joints", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	auto distance = [ ] ( const float* a, const float* b ) {

		return math::sqrt ( ( a [ 0 ] - b [ 0 ] ) * ( a [ 0 ] - b [ 0 ] ) + ( a [ 1 ] - b [ 1 ] ) * ( a [ 1 ] - b [ 1 ] ) + ( a [ 2 ] - b [ 2 ] ) * ( a [ 2 ] - b [ 2 ] ) );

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

		int32_t block = assets::editable_doc_block ( doc, "PHYS" );

		if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
			continue;

		base::list < assets::joint_info > joints;

		assets::read_joints ( doc.blocks [ static_cast < size_t > ( block ) ].tree, joints );

		if ( joints.empty ( ) )
			continue;

		with_joints++;
		joints_total += joints.count ( );

		const wchar_t* failure = nullptr;

		for ( const assets::joint_info& joint : joints ) {

			float a [ 3 ];
			float b [ 3 ];

			if ( !assets::joint_anchor ( doc, doc.blocks [ static_cast < size_t > ( block ) ].tree, joint, 0, a ) || !assets::joint_anchor ( doc, doc.blocks [ static_cast < size_t > ( block ) ].tree, joint, 1, b ) )
				continue;

			anchored++;
			agreeing += distance ( a, b ) < 0.05f ? 1 : 0;

		}

		for ( assets::editable_block& item : doc.blocks )
			item.changed = false;

		assets::editable_doc original = doc;
		assets::kv3_tree& phys = doc.blocks [ static_cast < size_t > ( block ) ].tree;
		doc_history::doc_step step;

		step.block = block;
		step.before = phys;

		if ( !assets::set_joint_limits ( phys, 0, 0.5f, -0.25f, 0.75f ) )
			failure = L"limits could not be set";

		base::list < assets::joint_info > edited;

		assets::read_joints ( phys, edited );

		if ( !failure && ( edited.empty ( ) || math::abs ( edited [ 0 ].swing_max - 0.5f ) > 1e-5f || math::abs ( edited [ 0 ].twist_min + 0.25f ) > 1e-5f || math::abs ( edited [ 0 ].twist_max - 0.75f ) > 1e-5f || !edited [ 0 ].swing || !edited [ 0 ].twist ) )
			failure = L"limits did not read back";

		int32_t added_body1 = joints [ 0 ].body2;
		int32_t added_body2 = joints [ 0 ].body1;

		if ( !failure && assets::add_joint ( doc, phys, added_body1, added_body2 ) ) {

			assets::read_joints ( phys, edited );

			float a [ 3 ];
			float b [ 3 ];

			if ( edited.count ( ) != joints.count ( ) + 1 )
				failure = L"added joint missing";
			else if ( assets::joint_anchor ( doc, phys, edited [ static_cast < size_t > ( edited.count ( ) - 1 ) ], 0, a ) && assets::joint_anchor ( doc, phys, edited [ static_cast < size_t > ( edited.count ( ) - 1 ) ], 1, b ) && distance ( a, b ) > 0.01f )
				failure = L"added joint frames disagree on the anchor";
			else if ( !assets::remove_joint ( phys, edited.count ( ) - 1 ) )
				failure = L"added joint could not be removed";

		}

		if ( !failure ) {

			base::list < uint8_t > saved;
			assets::editable_doc reloaded;
			assets::editable_compare compared;

			doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

			if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) )
				failure = L"did not reload identically";

		}

		if ( !failure ) {

			doc_history::history undo;
			assets::editable_compare back;

			step.after = phys;
			undo.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );

			if ( !undo.undo ( doc ) || !assets::compare_editable_docs ( original, doc, back ) )
				failure = L"undo differs";

		}

		assets::model_mesh mesh;
		base::text problem;

		if ( !failure && assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) && !mesh.bones.empty ( ) ) {

			base::list < float > start;
			assets::ragdoll_state state;

			for ( const assets::model_bone& bone : mesh.bones )
				for ( int32_t k = 0; k < 16; k++ )
					start.push ( bone.world [ k ] );

			if ( models::ragdoll_from_doc ( doc, mesh, start, state ) ) {

				for ( int32_t s = 0; s < 180; s++ )
					assets::step_ragdoll ( state );

				bool finite = true;
				bool grounded = true;

				for ( int32_t k = 0; k < state.current.count ( ); k++ )
					finite = finite && state.current [ static_cast < size_t > ( k ) ] == state.current [ static_cast < size_t > ( k ) ] && math::abs ( state.current [ static_cast < size_t > ( k ) ] ) < 1e6f;

				for ( int32_t p = 0; p < state.bones.count ( ); p++ )
					grounded = grounded && state.current [ static_cast < size_t > ( p * 3 + 1 ) ] >= state.ground - 0.5f;

				float stretch = assets::ragdoll_stretch ( state );
				base::list < float > posed;

				assets::pose_ragdoll ( mesh, start, state, posed );

				if ( !finite )
					failure = L"ragdoll blew up";
				else if ( !grounded )
					failure = L"ragdoll fell through the ground";
				else if ( stretch > 0.05f )
					failure = L"ragdoll joints stretched";
				else if ( posed.count ( ) != start.count ( ) )
					failure = L"ragdoll pose has the wrong size";

				worst_stretch = base::max ( worst_stretch, stretch );
				ragdolls += failure ? 0 : 1;

			}

		}

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with joints " ).number ( with_joints ).add ( L" limits set and read back, a joint added with both frames on one anchor and removed, reloaded identically, undone exactly and simulated as a ragdoll " ).number ( passed ).add ( L" joints " ).number ( joints_total ).add ( L" with both bones found " ).number ( anchored ).add ( L" whose two frames agree on the anchor within 0.05 " ).number ( agreeing ).add ( L" ragdolls run for 3 s finite, above the ground and held together " ).number ( ragdolls ).add ( L" worst joint stretch " ).fixed ( worst_stretch * 100.0f, 2 ).add ( L"%" ) );
	write_text ( out_path, report );

	return true;

}

#endif