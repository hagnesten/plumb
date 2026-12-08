#include "plugins/models/tools/skeleton/skeleton.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::apply_skeleton_op ( assets::editable_doc& doc, skeleton_op op, const wchar_t* first, const wchar_t* second, const float* values, int32_t count, base::writer& note ) {

	const wchar_t* name = first ? first : L"";
	const wchar_t* other = second ? second : L"";

	switch ( op ) {

		case skeleton_op::RENAME: {

			int32_t changed = assets::rename_bone ( doc, name, other );

			if ( changed <= 0 ) {

				note.add ( L"Rename needs an existing bone and a new name no other bone has." );

				return false;

			}

			note.add ( L"Renamed " ).add ( name ).add ( L" to " ).add ( other ).add ( L" in " ).number ( changed ).add ( L" places" );

			return true;

		}

		case skeleton_op::ADD: {

			assets::bone_transform local;

			for ( int32_t k = 0; k < 3 && k < count; k++ )
				local.position [ k ] = values [ k ];

			if ( count >= 6 )
				assets::euler_to_quaternion ( values + 3, local.rotation );

			if ( !assets::add_bone ( doc, name, other, local ) ) {

				note.add ( L"Add needs a new bone name and an existing parent." );

				return false;

			}

			note.add ( L"Added bone " ).add ( name ).add ( L" under " ).add ( *other ? other : L"the root" ).add ( L" as bone " ).number ( assets::skeleton_bone_count ( doc ) - 1 );

			return true;

		}

		case skeleton_op::REPARENT: {

			if ( !assets::reparent_bone ( doc, name, other ) ) {

				note.add ( L"Reparent needs the new parent to come before the bone and not below it." );

				return false;

			}

			note.add ( L"Moved " ).add ( name ).add ( L" under " ).add ( *other ? other : L"the root" ).add ( L", world pose kept" );

			return true;

		}

		case skeleton_op::REMOVE: {

			const wchar_t* blocker = assets::bone_removal_blocker ( doc, name );

			if ( blocker || !assets::remove_bone ( doc, name ) ) {

				note.add ( L"Cannot remove " ).add ( name ).add ( L": " ).add ( blocker ? blocker : L"the skeleton did not change" );

				return false;

			}

			note.add ( L"Removed " ).add ( name ).add ( L"; its children keep their world pose" );

			return true;

		}

		case skeleton_op::BIND_POSE: {

			int32_t bone = assets::skeleton_bone_index ( doc, name );
			assets::bone_transform local;

			if ( bone < 0 || !assets::read_bone_local ( doc, bone, local ) ) {

				note.add ( L"There is no bone named " ).add ( name );

				return false;

			}

			for ( int32_t k = 0; k < 3 && k < count; k++ )
				local.position [ k ] = values [ k ];

			if ( count >= 6 )
				assets::euler_to_quaternion ( values + 3, local.rotation );

			assets::write_bone_local ( doc, bone, local );

			int32_t updated = assets::update_inverse_binds ( doc, bone );

			note.add ( L"Set the bind pose of " ).add ( name ).add ( L"; " ).number ( updated ).add ( L" inverse bind matrices updated" );

			return true;

		}

		case skeleton_op::ATTACH: {

			float offset [ 3 ] = { count > 0 ? values [ 0 ] : 0.0f, count > 1 ? values [ 1 ] : 0.0f, count > 2 ? values [ 2 ] : 0.0f };
			int32_t block = -1;
			int32_t node = -1;

			if ( assets::find_attachment ( doc, name, block, node ) ) {

				if ( !assets::move_attachment ( doc, name, offset ) )
					return false;

				note.add ( L"Moved attachment " ).add ( name );

				return true;

			}

			if ( !assets::add_attachment ( doc, name, other, offset ) ) {

				note.add ( L"A new attachment needs a name and an existing bone, and the model needs at least one attachment to copy." );

				return false;

			}

			note.add ( L"Added attachment " ).add ( name ).add ( L" on " ).add ( other );

			return true;

		}

	}

	return false;

}

bool models::snapshot_step ( const assets::editable_doc& before, const assets::editable_doc& after, const base::list < bool >& touched, doc_history::doc_step& out ) {

	bool any = false;

	for ( int32_t b = 0; b < after.blocks.count ( ) && b < before.blocks.count ( ); b++ ) {

		if ( !touched [ static_cast < size_t > ( b ) ] )
			continue;

		const assets::editable_block& old_block = before.blocks [ static_cast < size_t > ( b ) ];
		const assets::editable_block& new_block = after.blocks [ static_cast < size_t > ( b ) ];

		if ( !new_block.structured ) {

			doc_history::doc_raw& raw = out.raws.emplace ( );

			raw.block = b;
			raw.before = old_block.raw;
			raw.after = new_block.raw;

		} else if ( out.block < 0 ) {

			out.block = b;
			out.before = old_block.tree;
			out.after = new_block.tree;

		} else {

			doc_history::doc_tree& tree = out.trees.emplace ( );

			tree.block = b;
			tree.before = old_block.tree;
			tree.after = new_block.tree;

		}

		any = true;

	}

	return any;

}

bool models::editor::model_skeleton_edit ( int32_t op, const wchar_t* first, const wchar_t* second, const float* values, int32_t count, base::writer& note ) {

	if ( model.blocks.empty ( ) ) {

		note.add ( L"No model is open." );

		return false;

	}

	assets::editable_doc before = model;
	base::list < bool > was;

	for ( assets::editable_block& block : model.blocks ) {

		was.push ( block.changed );
		block.changed = false;

	}

	bool ok = apply_skeleton_op ( model, static_cast < skeleton_op > ( op ), first, second, values, count, note );
	base::list < bool > touched;

	for ( const assets::editable_block& block : model.blocks )
		touched.push ( block.changed );

	doc_history::doc_step step;

	if ( !ok || !snapshot_step ( before, model, touched, step ) ) {

		model = static_cast < assets::editable_doc&& > ( before );

		return false;

	}

	for ( int32_t b = 0; b < model.blocks.count ( ); b++ )
		model.blocks [ static_cast < size_t > ( b ) ].changed = was [ static_cast < size_t > ( b ) ] || touched [ static_cast < size_t > ( b ) ];

	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}