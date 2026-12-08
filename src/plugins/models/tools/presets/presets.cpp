#include "plugins/models/tools/presets/presets.h"
#include "assets/obj_io/obj_io.h"
#include "base/scan/scan.h"
#include "base/strings/strings.h"
#include "base/files/files.h"
#include "assets/joints/joints.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "plugins/models/tools/skeleton/skeleton.h"

int32_t models::collect_rig_presets ( const assets::editable_doc& doc, const base::list < assets::outline_item >& outline, base::list < attachment_preset >& attachments, base::list < joint_preset >& joints ) {

	attachments.clear ( );
	joints.clear ( );

	for ( const assets::outline_item& item : outline ) {

		if ( item.kind != assets::outline_kind::ATTACHMENT || item.block < 0 || item.node < 0 || !doc.blocks [ static_cast < size_t > ( item.block ) ].structured )
			continue;

		const assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( item.block ) ].tree;
		int32_t value = assets::tree_child ( tree, item.node, L"value" );
		int32_t names = value >= 0 ? assets::tree_child ( tree, value, L"m_influenceNames" ) : -1;
		int32_t offsets = value >= 0 ? assets::tree_child ( tree, value, L"m_vInfluenceOffsets" ) : -1;

		if ( names < 0 || offsets < 0 || tree.items [ static_cast < size_t > ( names ) ].children.empty ( ) || tree.items [ static_cast < size_t > ( offsets ) ].children.empty ( ) )
			continue;

		attachment_preset& made = attachments.emplace ( );
		int32_t offset = tree.items [ static_cast < size_t > ( offsets ) ].children [ 0 ];

		made.name = item.name;
		made.bone = base::text ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( names ) ].children [ 0 ] ) ].text.get ( ) );

		for ( int32_t k = 0; k < 3 && k < tree.items [ static_cast < size_t > ( offset ) ].children.count ( ); k++ ) {

			const assets::kv3_item& part = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( offset ) ].children [ static_cast < size_t > ( k ) ] ) ];

			made.offset [ k ] = static_cast < float > ( part.kind == assets::kv3_kind::REAL ? part.real : static_cast < double > ( part.integer ) );

		}

	}

	int32_t phys = assets::editable_doc_block ( doc, "PHYS" );
	base::list < assets::joint_info > list;

	if ( phys >= 0 && doc.blocks [ static_cast < size_t > ( phys ) ].structured && assets::read_joints ( doc.blocks [ static_cast < size_t > ( phys ) ].tree, list ) ) {

		for ( const assets::joint_info& joint : list ) {

			joint_preset& made = joints.emplace ( );

			made.first = base::text ( assets::body_bone_name ( doc.blocks [ static_cast < size_t > ( phys ) ].tree, joint.body1 ) );
			made.second = base::text ( assets::body_bone_name ( doc.blocks [ static_cast < size_t > ( phys ) ].tree, joint.body2 ) );
			made.swing = joint.swing_max;
			made.twist_min = joint.twist_min;
			made.twist_max = joint.twist_max;

		}

	}

	return attachments.count ( ) + joints.count ( );

}

void models::write_rig_preset ( const base::list < attachment_preset >& attachments, const base::list < joint_preset >& joints, base::list < char >& out ) {

	for ( const attachment_preset& item : attachments ) {

		base::writer line;

		line.add ( L"attachment \"" ).add ( item.name.get ( ) ).add ( L"\" \"" ).add ( item.bone.get ( ) ).add ( L"\"" );

		for ( float value : item.offset ) {

			line.add ( L" " );
			assets::write_real ( line, value );

		}

		line.add ( L"\n" );
		assets::narrow_text ( line.text ( ), out );

	}

	for ( const joint_preset& item : joints ) {

		base::writer line;

		line.add ( L"joint \"" ).add ( item.first.get ( ) ).add ( L"\" \"" ).add ( item.second.get ( ) ).add ( L"\" " );
		assets::write_real ( line, item.swing );
		line.add ( L" " );
		assets::write_real ( line, item.twist_min );
		line.add ( L" " );
		assets::write_real ( line, item.twist_max );
		line.add ( L"\n" );
		assets::narrow_text ( line.text ( ), out );

	}

}

int32_t models::read_rig_preset ( const uint8_t* data, uint64_t size, base::list < attachment_preset >& attachments, base::list < joint_preset >& joints ) {

	attachments.clear ( );
	joints.clear ( );

	base::scanner text;

	text.at = reinterpret_cast < const char* > ( data );
	text.end = text.at + size;

	auto wide = [ ] ( const char* name ) {

		base::writer out;

		for ( const char* at = name; *at; at++ )
			out.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( *at ) ) );

		return base::text ( out.text ( ) );

	};

	auto token = [ & ] ( char* out ) {

		int32_t length = base::scan_token ( text, out, 256 );

		return length > 0 || ( text.at > reinterpret_cast < const char* > ( data ) && text.at [ -1 ] == '"' );

	};

	while ( !base::scan_done ( text ) ) {

		if ( base::scan_word ( text, "attachment" ) ) {

			char name [ 256 ] = { };
			char bone [ 256 ] = { };
			attachment_preset made;
			bool ok = token ( name ) && token ( bone );

			for ( int32_t k = 0; k < 3 && ok; k++ )
				ok = base::scan_float ( text, made.offset [ k ] );

			made.name = wide ( name );
			made.bone = wide ( bone );

			if ( ok )
				attachments.push ( static_cast < attachment_preset&& > ( made ) );

		} else if ( base::scan_word ( text, "joint" ) ) {

			char first [ 256 ] = { };
			char second [ 256 ] = { };
			joint_preset made;
			bool ok = token ( first ) && token ( second ) &&base::scan_float ( text, made.swing ) && base::scan_float ( text, made.twist_min ) && base::scan_float ( text, made.twist_max );

			made.first = wide ( first );
			made.second = wide ( second );

			if ( ok )
				joints.push ( static_cast < joint_preset&& > ( made ) );

		}

		base::scan_line_end ( text );

	}

	return attachments.count ( ) + joints.count ( );

}

int32_t models::apply_rig_preset ( assets::editable_doc& doc, const base::list < attachment_preset >& attachments, const base::list < joint_preset >& joints ) {

	int32_t applied = 0;

	for ( const attachment_preset& item : attachments ) {

		int32_t block = -1;
		int32_t node = -1;

		if ( assets::find_attachment ( doc, item.name.get ( ), block, node ) )
			applied += assets::move_attachment ( doc, item.name.get ( ), item.offset ) ? 1 : 0;
		else if ( assets::skeleton_bone_index ( doc, item.bone.get ( ) ) >= 0 )
			applied += assets::add_attachment ( doc, item.name.get ( ), item.bone.get ( ), item.offset ) ? 1 : 0;

	}

	int32_t phys = assets::editable_doc_block ( doc, "PHYS" );
	base::list < assets::joint_info > list;

	if ( phys < 0 || !doc.blocks [ static_cast < size_t > ( phys ) ].structured || !assets::read_joints ( doc.blocks [ static_cast < size_t > ( phys ) ].tree, list ) )
		return applied;

	assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( phys ) ].tree;
	base::list < uint8_t > used;

	used.fill ( static_cast < size_t > ( joints.count ( ) ), 0 );

	for ( int32_t j = 0; j < list.count ( ); j++ ) {

		const wchar_t* first = assets::body_bone_name ( tree, list [ static_cast < size_t > ( j ) ].body1 );
		const wchar_t* second = assets::body_bone_name ( tree, list [ static_cast < size_t > ( j ) ].body2 );

		for ( int32_t p = 0; p < joints.count ( ); p++ ) {

			const joint_preset& item = joints [ static_cast < size_t > ( p ) ];

			if ( used [ static_cast < size_t > ( p ) ] || base::compare_folded ( item.first.get ( ), first ? first : L"" ) != 0 || base::compare_folded ( item.second.get ( ), second ? second : L"" ) != 0 )
				continue;

			used [ static_cast < size_t > ( p ) ] = 1;

			if ( assets::set_joint_limits ( tree, j, item.swing, item.twist_min, item.twist_max ) ) {

				doc.blocks [ static_cast < size_t > ( phys ) ].changed = true;
				applied++;

			}

			break;

		}

	}

	return applied;

}

int32_t models::read_hitbox ( const assets::kv3_tree& tree, int32_t node, hitbox_preset& out ) {

	const wchar_t* keys [ 2 ] = { L"m_vMinBounds", L"m_vMaxBounds" };
	float* targets [ 2 ] = { out.low, out.high };
	int32_t found = 0;

	out.bone = base::text ( assets::tree_string ( tree, node, L"m_sBoneName" ) );
	out.radius = static_cast < float > ( assets::tree_number ( tree, node, L"m_flShapeRadius", 0.0 ) );

	for ( int32_t v = 0; v < 2; v++ ) {

		int32_t list = assets::tree_child ( tree, node, keys [ v ] );

		for ( int32_t i = 0; list >= 0 && i < 3 && i < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); i++, found++ )
			targets [ v ] [ i ] = static_cast < float > ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ] ) ].real );

	}

	return found;

}

int32_t models::write_hitbox_preset ( const assets::editable_doc& doc, const base::list < assets::outline_item >& outline, base::list < char >& out ) {

	int32_t written = 0;

	for ( const assets::outline_item& item : outline ) {

		if ( item.kind != assets::outline_kind::HITBOX || item.node < 0 || item.block < 0 || item.block >= doc.blocks.count ( ) || !doc.blocks [ static_cast < size_t > ( item.block ) ].structured )
			continue;

		hitbox_preset box;

		if ( read_hitbox ( doc.blocks [ static_cast < size_t > ( item.block ) ].tree, item.node, box ) != 6 || !box.bone.get ( ) || !*box.bone.get ( ) )
			continue;

		base::writer line;

		line.add ( L"hitbox \"" ).add ( box.bone.get ( ) ).add ( L"\"" );

		for ( int32_t k = 0; k < 3; k++ ) {

			line.add ( L" " );
			assets::write_real ( line, box.low [ k ] );

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			line.add ( L" " );
			assets::write_real ( line, box.high [ k ] );

		}

		line.add ( L" " );
		assets::write_real ( line, box.radius );
		line.add ( L"\n" );
		assets::narrow_text ( line.text ( ), out );
		written++;

	}

	return written;

}

bool models::read_hitbox_preset ( const uint8_t* data, uint64_t size, base::list < hitbox_preset >& out ) {

	out.clear ( );

	base::scanner text;

	text.at = reinterpret_cast < const char* > ( data );
	text.end = text.at + size;

	while ( !base::scan_done ( text ) ) {

		if ( base::scan_word ( text, "hitbox" ) ) {

			char name [ 256 ] = { };
			hitbox_preset box;
			base::writer wide;
			bool ok = base::scan_token ( text, name, 256 ) > 0;

			for ( int32_t k = 0; k < 3 && ok; k++ )
				ok = base::scan_float ( text, box.low [ k ] );

			for ( int32_t k = 0; k < 3 && ok; k++ )
				ok = base::scan_float ( text, box.high [ k ] );

			ok = ok && base::scan_float ( text, box.radius );

			for ( const char* at = name; *at; at++ )
				wide.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( *at ) ) );

			box.bone = base::text ( wide.text ( ) );

			if ( ok )
				out.push ( static_cast < hitbox_preset&& > ( box ) );

		}

		base::scan_line_end ( text );

	}

	return !out.empty ( );

}

int32_t models::apply_hitbox_preset ( assets::editable_doc& doc, const base::list < assets::outline_item >& outline, base::list < hitbox_preset >& presets, doc_history::doc_step* step ) {

	int32_t applied = 0;
	base::list < int32_t > touched;

	for ( hitbox_preset& box : presets )
		box.used = false;

	for ( const assets::outline_item& item : outline ) {

		if ( item.kind != assets::outline_kind::HITBOX || item.node < 0 || item.block < 0 || item.block >= doc.blocks.count ( ) || !doc.blocks [ static_cast < size_t > ( item.block ) ].structured )
			continue;

		assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( item.block ) ].tree;
		const wchar_t* bone = assets::tree_string ( tree, item.node, L"m_sBoneName" );
		hitbox_preset* match = nullptr;

		for ( hitbox_preset& box : presets )
			if ( !match && !box.used && bone && base::compare_folded ( box.bone.get ( ), bone ) == 0 )
				match = &box;

		if ( !match )
			continue;

		bool known = false;

		for ( int32_t block : touched )
			known = known || block == item.block;

		if ( !known ) {

			touched.push ( item.block );

			if ( step ) {

				doc_history::doc_tree& before = step->trees.emplace ( );

				before.block = item.block;
				before.before = tree;

			}

		}

		match->used = true;

		const wchar_t* keys [ 2 ] = { L"m_vMinBounds", L"m_vMaxBounds" };
		const float* values [ 2 ] = { match->low, match->high };

		for ( int32_t v = 0; v < 2; v++ ) {

			int32_t list = assets::tree_child ( tree, item.node, keys [ v ] );

			for ( int32_t i = 0; list >= 0 && i < 3 && i < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); i++ )
				assets::tree_set_number ( tree, tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ], static_cast < double > ( values [ v ] [ i ] ) );

		}

		int32_t radius = assets::tree_child ( tree, item.node, L"m_flShapeRadius" );

		if ( radius >= 0 )
			assets::tree_set_number ( tree, radius, static_cast < double > ( match->radius ) );

		applied++;

	}

	for ( int32_t k = 0; step && k < step->trees.count ( ); k++ )
		step->trees [ static_cast < size_t > ( k ) ].after = doc.blocks [ static_cast < size_t > ( step->trees [ static_cast < size_t > ( k ) ].block ) ].tree;

	return applied;

}

bool models::editor::model_preset ( const wchar_t* op, const wchar_t* path, base::writer& note ) {

	if ( !model_open || !path || !*path ) {

		note.add ( L"Open a model and give a preset file." );

		return false;

	}

	if ( base::same_text ( op, L"save" ) ) {

		base::list < char > text;
		base::list < attachment_preset > attachments;
		base::list < joint_preset > joints;
		int32_t written = write_hitbox_preset ( model, model_outline, text );

		collect_rig_presets ( model, model_outline, attachments, joints );
		write_rig_preset ( attachments, joints, text );

		if ( !written && attachments.empty ( ) && joints.empty ( ) ) {

			note.add ( L"The model has no hitboxes, attachments or joints to save." );

			return false;

		}

		if ( !files::write ( path, text.data ( ), text.count ( ) ) ) {

			note.add ( L"Could not write the preset." );

			return false;

		}

		note.add ( L"Saved " ).number ( written ).add ( L" hitboxes, " ).number ( attachments.count ( ) ).add ( L" attachments and " ).number ( joints.count ( ) ).add ( L" joints to " ).add ( path );

		return true;

	}

	if ( !base::same_text ( op, L"apply" ) ) {

		note.add ( L"Use save or apply." );

		return false;

	}

	base::list < char > bytes;
	base::list < hitbox_preset > presets;
	base::list < attachment_preset > attachments;
	base::list < joint_preset > joints;

	if ( !files::read ( path, bytes ) ) {

		note.add ( L"The preset could not be read." );

		return false;

	}

	read_hitbox_preset ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) ), presets );
	read_rig_preset ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) ), attachments, joints );

	assets::editable_doc before = model;
	base::list < bool > was;

	for ( assets::editable_block& block : model.blocks ) {

		was.push ( block.changed );
		block.changed = false;

	}

	int32_t applied = apply_hitbox_preset ( model, model_outline, presets, nullptr );
	int32_t rig = apply_rig_preset ( model, attachments, joints );
	base::list < bool > touched;
	doc_history::doc_step step;

	for ( const assets::editable_block& block : model.blocks )
		touched.push ( block.changed );

	for ( int32_t b = 0; b < model.blocks.count ( ); b++ )
		if ( model.blocks [ static_cast < size_t > ( b ) ].structured && !touched [ static_cast < size_t > ( b ) ] && applied )
			touched [ static_cast < size_t > ( b ) ] = true;

	if ( ( !applied && !rig ) || !snapshot_step ( before, model, touched, step ) ) {

		model = static_cast < assets::editable_doc&& > ( before );
		note.add ( L"Nothing in the preset matches this model's bones, attachments or joints." );

		return false;

	}

	for ( int32_t b = 0; b < model.blocks.count ( ); b++ )
		model.blocks [ static_cast < size_t > ( b ) ].changed = was [ static_cast < size_t > ( b ) ] || touched [ static_cast < size_t > ( b ) ];

	note.add ( L"Applied " ).number ( applied ).add ( L" of " ).number ( presets.count ( ) ).add ( L" hitboxes and " ).number ( rig ).add ( L" of " ).number ( attachments.count ( ) + joints.count ( ) ).add ( L" attachments and joints" );
	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}