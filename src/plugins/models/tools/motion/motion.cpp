#include "plugins/models/tools/motion/motion.h"
#include "assets/kv3_edit/kv3_edit.h"
#include "base/strings/strings.h"

assets::kv3_tree* models::game_clip_tree ( assets::editable_doc& doc ) {

	int32_t data = assets::editable_doc_block ( doc, "DATA" );

	if ( data < 0 || !doc.blocks [ static_cast < size_t > ( data ) ].structured )
		return nullptr;

	doc.blocks [ static_cast < size_t > ( data ) ].changed = true;

	return &doc.blocks [ static_cast < size_t > ( data ) ].tree;

}

bool models::editor::model_root_motion ( const wchar_t* op, const float* values, base::writer& note ) {

	assets::kv3_tree* tree = model_game_active ? game_clip_tree ( model_game_doc ) : nullptr;

	if ( !tree || model_game_part < 0 || model_game_part >= model_game_clip.parts.count ( ) ) {

		note.add ( L"Play a game clip first." );

		return false;

	}

	int32_t part = model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ].node;
	assets::nm_root_motion motion;

	if ( !assets::read_root_motion ( *tree, part, motion ) ) {

		note.add ( L"The clip has no root motion." );

		return false;

	}

	if ( op && ( base::same_text ( op, L"scale" ) || base::same_text ( op, L"offset" ) || base::same_text ( op, L"flatten" ) ) ) {

		for ( int32_t f = 0; f < motion.transforms.count ( ); f++ ) {

			assets::nm_transform& item = motion.transforms [ static_cast < size_t > ( f ) ];
			float share = motion.transforms.count ( ) > 1 ? static_cast < float > ( f ) / static_cast < float > ( motion.transforms.count ( ) - 1 ) : 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				if ( base::same_text ( op, L"scale" ) )
					item.translation [ k ] *= values [ k ];
				else if ( base::same_text ( op, L"offset" ) )
					item.translation [ k ] += values [ k ] * share;

			}

			if ( base::same_text ( op, L"flatten" ) )
				item.translation [ 2 ] = 0.0f;

		}

		if ( !assets::write_root_motion ( *tree, part, motion.transforms ) ) {

			note.add ( L"The root motion could not be written." );

			return false;

		}

		assets::read_root_motion ( *tree, part, motion );

	}

	note.add ( L"Root motion: " ).number ( motion.transforms.count ( ) ).add ( L" frames, moves " ).fixed ( motion.delta.translation [ 0 ], 2 ).add ( L" " ).fixed ( motion.delta.translation [ 1 ], 2 ).add ( L" " ).fixed ( motion.delta.translation [ 2 ], 2 ).add ( L", " ).fixed ( motion.linear, 2 ).add ( L" units/s, turns " ).fixed ( motion.angular * 57.29578f, 1 ).add ( L" deg/s" );

	return true;

}

bool models::editor::model_clip_events ( const wchar_t* op, int32_t index, const wchar_t* id, float start, float duration, base::writer& note ) {

	assets::kv3_tree* tree = model_game_active ? game_clip_tree ( model_game_doc ) : nullptr;

	if ( !tree || model_game_part < 0 || model_game_part >= model_game_clip.parts.count ( ) ) {

		note.add ( L"Play a game clip first." );

		return false;

	}

	int32_t part = model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ].node;
	bool ok = true;

	if ( op && base::same_text ( op, L"add" ) )
		ok = assets::add_nm_event ( *tree, part, id, start, duration ) >= 0;
	else if ( op && base::same_text ( op, L"move" ) )
		ok = assets::set_nm_event_time ( *tree, part, index, start, duration );
	else if ( op && base::same_text ( op, L"remove" ) )
		ok = assets::remove_nm_event ( *tree, part, index );

	if ( !ok ) {

		note.add ( L"No event " ).number ( index ).add ( L"." );

		return false;

	}

	base::list < assets::nm_event > events;

	assets::read_nm_events ( *tree, part, events );

	int32_t shown = 0;

	for ( int32_t k = 0; k < events.count ( ); k++ ) {

		const assets::nm_event& event = events [ static_cast < size_t > ( k ) ];

		note.add ( L"\n" ).number ( k ).add ( L" " ).add ( event.kind.get ( ) ).add ( L" " ).add ( event.label.get ( ) ).add ( L" at " ).fixed ( event.start, 3 ).add ( L" for " ).fixed ( event.duration, 3 );
		shown++;

		if ( note.size ( ) > 1800 )
			break;

	}

	note.add ( L"\nevents " ).number ( shown );

	return true;

}