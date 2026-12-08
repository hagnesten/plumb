#include "plugins/models/tools/presets/presets.h"
#include "assets/obj_io/obj_io.h"
#include "base/scan/scan.h"
#include "base/strings/strings.h"
#include "base/files/files.h"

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
		int32_t written = write_hitbox_preset ( model, model_outline, text );

		if ( !written || !files::write ( path, text.data ( ), text.count ( ) ) ) {

			note.add ( written ? L"Could not write the preset." : L"The model has no hitboxes to save." );

			return false;

		}

		note.add ( L"Saved " ).number ( written ).add ( L" hitboxes to " ).add ( path );

		return true;

	}

	if ( !base::same_text ( op, L"apply" ) ) {

		note.add ( L"Use save or apply." );

		return false;

	}

	base::list < char > bytes;
	base::list < hitbox_preset > presets;

	if ( !files::read ( path, bytes ) || !read_hitbox_preset ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) ), presets ) ) {

		note.add ( L"Not a readable hitbox preset." );

		return false;

	}

	doc_history::doc_step step;
	int32_t applied = apply_hitbox_preset ( model, model_outline, presets, &step );

	if ( !applied ) {

		note.add ( L"No hitbox of the preset is on a bone this model has." );

		return false;

	}

	note.add ( L"Applied " ).number ( applied ).add ( L" of " ).number ( presets.count ( ) ).add ( L" preset hitboxes" );
	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}