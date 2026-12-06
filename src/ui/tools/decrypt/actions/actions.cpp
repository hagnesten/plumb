#include "ui/tools/decrypt/actions/actions.h"
#include "debugger/target/images/images.h"
#include "wire/capture/store/store.h"
#include "wire/crypt/routines/routines.h"
#include "base/clock/clock.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"

void ui::app::decrypt_refresh ( ) {

	for ( int32_t d = 0; d < 2; d++ ) {

		wire::protocol_report scratch;

		wire::split_messages ( wire_session, d == 0, scratch, decrypt_frames [ d ] );
		wire::refresh_decryptor ( decrypt_state [ d ], decrypt_frames [ d ] );
		wire::decrypt_all ( decrypt_state [ d ].keys, decrypt_frames [ d ], decrypt_plain [ d ], decrypt_covered [ d ] );

	}

}

void ui::app::decrypt_recover ( ) {

	if ( debug_state.state != debugger::status::PAUSED ) {

		tap_note.set ( L"Pause the program to read its memory." );

		return;

	}

	base::list < wire::memory_block > image;

	debugger::read_image ( image );

	int32_t recovered = 0;

	for ( int32_t d = 0; d < 2; d++ ) {

		wire::protocol_report scratch;
		base::list < wire::cipher_key > found;

		wire::split_messages ( wire_session, d == 0, scratch, decrypt_frames [ d ] );

		int32_t from = wire::covered_end ( decrypt_state [ d ] ) + 1;

		if ( decrypt_frames [ d ].count ( ) - from < 3 )
			continue;

		wire::recover_keys ( decrypt_frames [ d ], from, image, found );

		if ( !found.empty ( ) ) {

			wire::add_recovered ( decrypt_state [ d ], found, decrypt_frames [ d ].count ( ) );
			recovered += found.count ( );

		}

	}

	decrypt_refresh ( );
	tap_note.set ( recovered ? base::writer ( ).add ( L"Recovered " ).number ( recovered ).add ( recovered == 1 ? L" key." : L" keys." ).text ( ) : L"No key in memory fits the captured traffic yet." );

}

void ui::app::decrypt_begin ( ) {

	if ( !wire_session.packets.empty ( ) && debug_state.state == debugger::status::PAUSED ) {

		decrypt_recover ( );

		return;

	}

	if ( debug_state.state == debugger::status::RUNNING && !wire_session.packets.empty ( ) ) {

		decrypt_phase = 1;
		debugger::send ( debugger::order::PAUSE );
		tap_note.set ( L"Pausing to read the program's memory." );

		return;

	}

	tap_note.set ( L"Capture traffic in Wire with the program running first." );

}

void ui::app::decrypt_tick ( ) {

	if ( decrypt_phase == 1 && debug_state.state == debugger::status::PAUSED ) {

		decrypt_phase = 0;
		decrypt_recover ( );
		debugger::send ( debugger::order::CONTINUE );

		return;

	}

	if ( !decrypt_auto || decrypt_phase || debug_state.state != debugger::status::RUNNING )
		return;

	double now_time = base::seconds ( );

	if ( now_time - decrypt_polled < decrypt_poll_seconds )
		return;

	decrypt_polled = now_time;

	bool wanted = false;

	for ( int32_t d = 0; d < 2; d++ ) {

		wire::protocol_report scratch;

		wire::split_messages ( wire_session, d == 0, scratch, decrypt_frames [ d ] );
		wire::refresh_decryptor ( decrypt_state [ d ], decrypt_frames [ d ] );
		wanted = wanted || ( decrypt_frames [ d ].count ( ) >= decrypt_min_frames && ( decrypt_state [ d ].keys.empty ( ) || wire::needs_rescan ( decrypt_state [ d ], decrypt_frames [ d ] ) ) );

	}

	decrypt_refresh ( );

	if ( wanted ) {

		decrypt_phase = 1;
		debugger::send ( debugger::order::PAUSE );

	}

}

void ui::app::decrypt_routines ( ) {

	decrypt_routine_at.clear ( );
	decrypt_routine_note.clear ( );

	if ( !file.loaded ( ) || !db || !analysis_applied ) {

		tap_note.set ( L"Open and analyze the program file first." );

		return;

	}

	base::list < wire::crypto_hit > hits;

	for ( const loader::section& item : file.sections ) {

		uint64_t offset = 0;

		if ( !item.raw || !file.offset_of ( item.address, offset ) || offset + item.raw > static_cast < uint64_t > ( file.size ) )
			continue;

		wire::find_crypto_constants ( file.data + offset, static_cast < int32_t > ( item.raw ), hits );

		base::list < uint64_t > loops_at;
		base::list < int32_t > loops_count;

		for ( const wire::crypto_hit& hit : hits ) {

			uint64_t address = item.address + hit.offset;
			int32_t owner = db->function_at ( address );
			uint64_t start = owner >= 0 ? db->functions [ static_cast < size_t > ( owner ) ].start : address;

			if ( hit.hint == wire::routine_hint::RC4_LOOP ) {

				int32_t slot = -1;

				for ( int32_t i = 0; i < loops_at.count ( ); i++ ) {

					if ( loops_at [ static_cast < size_t > ( i ) ] == start )
						slot = i;

				}

				if ( slot < 0 ) {

					loops_at.push ( start );
					loops_count.push ( 1 );

				} else
					loops_count [ static_cast < size_t > ( slot ) ]++;

				continue;

			}

			decrypt_routine_at.push ( start );
			decrypt_routine_note.push ( base::text ( wire::hint_name ( hit.hint ) ) );

		}

		for ( int32_t i = 0; i < loops_at.count ( ); i++ ) {

			if ( loops_count [ static_cast < size_t > ( i ) ] >= 2 ) {

				decrypt_routine_at.push ( loops_at [ static_cast < size_t > ( i ) ] );
				decrypt_routine_note.push ( base::text ( wire::hint_name ( wire::routine_hint::RC4_LOOP ) ) );

			}

		}

	}

	for ( const loader::import& item : file.imports ) {

		wire::routine_hint hint = wire::routine_hint::CNG_CALL;

		if ( !item.slot || !wire::crypto_import_name ( item.name.get ( ), hint ) )
			continue;

		int32_t first = 0;
		int32_t count = 0;

		db->refs_to ( item.slot, first, count );

		for ( int32_t i = 0; i < count; i++ ) {

			const analysis::xref& ref = db->refs [ static_cast < size_t > ( first + i ) ];
			int32_t owner = db->function_at ( db->ref_source ( ref ) );

			if ( owner < 0 )
				continue;

			decrypt_routine_at.push ( db->functions [ static_cast < size_t > ( owner ) ].start );
			decrypt_routine_note.push ( base::text ( base::writer ( ).add ( wire::hint_name ( hint ) ).add ( L": " ).add ( item.name.get ( ) ).text ( ) ) );

		}

	}

	tap_note.set ( base::writer ( ).add ( L"Found " ).number ( decrypt_routine_at.count ( ) ).add ( L" places that look like encryption code." ).text ( ) );

}

void ui::app::decrypt_jump ( ) {

	if ( decrypt_pick < 0 || decrypt_pick >= decrypt_routine_at.count ( ) )
		return;

	go ( decrypt_routine_at [ static_cast < size_t > ( decrypt_pick ) ], true );

}

void ui::app::decrypt_capture ( const wchar_t* path, const wchar_t* keys ) {

	wire::capture loaded;
	base::list < char > data;

	if ( !wire::load_capture ( path, loaded ) )
		return;

	wire_session = loaded;
	decrypt_state [ 0 ] = wire::decryptor ( );
	decrypt_state [ 1 ] = wire::decryptor ( );

	if ( files::read ( keys, data ) ) {

		int32_t start = 0;
		int32_t side = 0;

		for ( int32_t i = 0; i <= data.count ( ); i++ ) {

			if ( i < data.count ( ) && data [ static_cast < size_t > ( i ) ] != '\n' )
				continue;

			wchar_t wide [ 600 ];
			int32_t made = base::wide_from_utf8 ( data.data ( ) + start, i - start, wide, 599 );

			wide [ made ] = 0;

			if ( base::starts_with ( wide, made, L"side " ) )
				side = wide [ 5 ] == L'1' ? 1 : 0;
			else {

				wire::cipher_key key;

				if ( wire::parse_key ( wide, key ) )
					decrypt_state [ side ].keys.push ( key );

			}

			start = i + 1;

		}

	}

	show_view ( view::TAP, 0 );
	tap_mode = 6;
	decrypt_refresh ( );
	decrypt_routines ( );

}