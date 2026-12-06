#include "ui/tools/patches/actions/actions.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"

void ui::app::patch_tick ( ) {

	if ( patch_items.empty ( ) || patch_image == debug_state.image_base )
		return;

	patch_image = debug_state.image_base;

	for ( debugger::patch_spec& item : patch_items ) {

		item.applied = false;
		item.cave = 0;
		item.status.set ( item.enabled ? L"waiting for Apply" : L"off" );

	}

}

void ui::app::patch_add ( debugger::patch_kind kind ) {

	if ( !file.loaded ( ) || !now ) {

		tap_note.set ( L"Open the program file first." );

		return;

	}

	if ( patch_items.count ( ) >= patch_limit ) {

		tap_note.set ( L"Too many patches. Remove some first." );

		return;

	}

	debugger::patch_spec spec;
	uint64_t address = now->cursor_address;
	base::text why;

	spec.kind = kind;
	spec.rva = address - file.base;
	spec.replace = patch_replace;

	if ( kind == debugger::patch_kind::JUMP ) {

		uint64_t target = 0;

		if ( !parse_address ( patch_input.text, target ) ) {

			tap_note.set ( L"Type the jump target in the field: an address or a name." );

			return;

		}

		spec.target_rva = target - file.base;

	} else if ( kind == debugger::patch_kind::INJECT ) {

		if ( !patch_input.length ) {

			tap_note.set ( L"Type the instructions to inject in the field, separated by semicolons." );

			return;

		}

		spec.snippet.set ( patch_input.text );

	} else if ( kind == debugger::patch_kind::BYTES ) {

		for ( int32_t i = 0; patch_input.text [ i ] && spec.byte_count < debugger::patch_room; ) {

			while ( patch_input.text [ i ] == L' ' )
				i++;

			int32_t high = base::hex_value ( patch_input.text [ i ] );
			int32_t low = high >= 0 ? base::hex_value ( patch_input.text [ i + 1 ] ) : -1;

			if ( high < 0 || low < 0 ) {

				tap_note.set ( L"Type the bytes as hex pairs, like 90 90 EB 05." );

				return;

			}

			spec.bytes [ spec.byte_count++ ] = static_cast < uint8_t > ( high * 16 + low );
			i += 2;

		}

		if ( !spec.byte_count ) {

			tap_note.set ( L"Type the bytes as hex pairs, like 90 90 EB 05." );

			return;

		}

	} else if ( patch_input.length ) {

		int64_t count = 0;

		if ( base::parse_integer ( patch_input.text, count ) && count > 0 && count <= debugger::patch_room )
			spec.count = static_cast < int32_t > ( count );

	}

	spec.name.set ( base::writer ( ).add ( debugger::patch_kind_name ( kind ) ).add ( L" 0x" ).hex ( spec.rva ).text ( ) );
	spec.enabled = true;
	patch_image = debug_state.image_base;

	if ( debug_state.state == debugger::status::PAUSED ) {

		if ( debugger::apply_patch ( spec, debug_state.image_base, why ) )
			spec.status.set ( L"applied" );
		else {

			spec.enabled = false;
			spec.status.set ( why.get ( ) );
			tap_note.set ( why.get ( ) );

		}

	} else
		spec.status.set ( L"waiting for Apply" );

	patch_items.push ( spec );
	patch_pick = patch_items.count ( ) - 1;
	show_view ( view::TAP, 0 );
	tap_mode = 4;

}

void ui::app::patch_toggle ( int32_t index ) {

	if ( index < 0 || index >= patch_items.count ( ) )
		return;

	debugger::patch_spec& spec = patch_items [ static_cast < size_t > ( index ) ];
	base::text why;

	if ( spec.applied ) {

		if ( debugger::revert_patch ( spec, debug_state.image_base, why ) ) {

			spec.enabled = false;
			spec.status.set ( L"off" );

		} else {

			spec.status.set ( why.get ( ) );
			tap_note.set ( why.get ( ) );

		}

		return;

	}

	if ( debugger::apply_patch ( spec, debug_state.image_base, why ) ) {

		spec.enabled = true;
		spec.status.set ( L"applied" );

	} else {

		spec.status.set ( why.get ( ) );
		tap_note.set ( why.get ( ) );

	}

}

void ui::app::patch_remove ( ) {

	if ( patch_pick < 0 || patch_pick >= patch_items.count ( ) )
		return;

	base::text why;

	debugger::revert_patch ( patch_items [ static_cast < size_t > ( patch_pick ) ], debug_state.image_base, why );
	patch_items.remove_at ( static_cast < size_t > ( patch_pick ) );
	patch_pick = patch_items.empty ( ) ? -1 : base::min ( patch_pick, patch_items.count ( ) - 1 );

}

void ui::app::patch_apply_all ( ) {

	int32_t done = 0;
	int32_t failed = 0;

	for ( debugger::patch_spec& spec : patch_items ) {

		base::text why;

		if ( !spec.enabled || spec.applied )
			continue;

		if ( debugger::apply_patch ( spec, debug_state.image_base, why ) ) {

			spec.status.set ( L"applied" );
			done++;

		} else {

			spec.status.set ( why.get ( ) );
			failed++;

		}

	}

	tap_note.set ( base::writer ( ).number ( done ).add ( L" applied, " ).number ( failed ).add ( L" failed." ).text ( ) );

}

void ui::app::patch_default_path ( wchar_t* out, int32_t room ) const {

	base::writer path;

	path.add ( file.path.get ( ) ).add ( L".patches" );
	base::copy_text ( path.text ( ), out, room );

}

bool ui::app::patch_save ( const wchar_t* path ) {

	base::list < char > out;
	char utf8 [ 4000 ];
	const char header [ ] = "patchset 1\n";

	for ( int32_t i = 0; header [ i ]; i++ )
		out.push ( header [ i ] );

	for ( const debugger::patch_spec& spec : patch_items ) {

		base::writer line;

		debugger::format_patch ( spec, line );

		int32_t length = base::utf8_from_wide ( line.text ( ), line.size ( ), utf8, 3998 );

		for ( int32_t i = 0; i < length; i++ )
			out.push ( utf8 [ i ] == '\n' ? ' ' : utf8 [ i ] );

		out.push ( '\n' );

	}

	if ( patch_items.empty ( ) || !files::write ( path, out.data ( ), out.count ( ) ) ) {

		tap_note.set ( L"Nothing was saved. Add patches first." );

		return false;

	}

	tap_note.set ( base::writer ( ).add ( L"Saved " ).number ( patch_items.count ( ) ).add ( L" patches." ).text ( ) );

	return true;

}

bool ui::app::patch_load ( const wchar_t* path ) {

	base::list < char > data;

	if ( !files::read ( path, data ) ) {

		tap_note.set ( L"Could not read that patch set." );

		return false;

	}

	int32_t added = 0;
	int32_t start = 0;

	for ( int32_t i = 0; i <= data.count ( ); i++ ) {

		if ( i < data.count ( ) && data [ static_cast < size_t > ( i ) ] != '\n' )
			continue;

		int32_t length = i - start;

		if ( length > 6 && patch_items.count ( ) < patch_limit ) {

			wchar_t wide [ 4000 ];
			int32_t made = base::wide_from_utf8 ( data.data ( ) + start, length, wide, 3999 );
			debugger::patch_spec spec;

			wide [ made ] = 0;

			if ( debugger::parse_patch ( wide, spec ) ) {

				spec.status.set ( spec.enabled ? L"waiting for Apply" : L"off" );
				patch_items.push ( spec );
				added++;

			}

		}

		start = i + 1;

	}

	patch_image = debug_state.image_base;
	tap_note.set ( base::writer ( ).add ( L"Loaded " ).number ( added ).add ( L" patches." ).text ( ) );
	show_view ( view::TAP, 0 );
	tap_mode = 4;

	return added > 0;

}

void ui::app::patch_command ( const wchar_t* rest ) {

	const wchar_t* at = rest;

	while ( *at == L' ' )
		at++;

	const wchar_t* verb = at;

	while ( *at && *at != L' ' )
		at++;

	int32_t verb_length = static_cast < int32_t > ( at - verb );

	while ( *at == L' ' )
		at++;

	bool adding = verb_length && ( base::starts_with ( verb, verb_length, L"nop" ) || base::starts_with ( verb, verb_length, L"jump" ) || base::starts_with ( verb, verb_length, L"inject" ) || base::starts_with ( verb, verb_length, L"bytes" ) );

	if ( adding ) {

		if ( *at )
			base::copy_text ( at, patch_input.text, 256 );
		else
			patch_input.text [ 0 ] = 0;

		patch_input.length = base::text_length ( patch_input.text );
		patch_input.caret = patch_input.length;
		patch_input.anchor = patch_input.length;
		patch_input.revision++;

	}

	if ( verb_length == 3 && base::starts_with ( verb, 3, L"nop" ) )
		patch_add ( debugger::patch_kind::NOP );
	else if ( verb_length == 4 && base::starts_with ( verb, 4, L"jump" ) )
		patch_add ( debugger::patch_kind::JUMP );
	else if ( verb_length == 6 && base::starts_with ( verb, 6, L"inject" ) )
		patch_add ( debugger::patch_kind::INJECT );
	else if ( verb_length == 5 && base::starts_with ( verb, 5, L"bytes" ) )
		patch_add ( debugger::patch_kind::BYTES );
	else if ( verb_length == 6 && base::starts_with ( verb, 6, L"toggle" ) )
		patch_toggle ( patch_pick );
	else if ( verb_length == 6 && base::starts_with ( verb, 6, L"remove" ) )
		patch_remove ( );
	else if ( verb_length == 5 && base::starts_with ( verb, 5, L"apply" ) )
		patch_apply_all ( );
	else if ( verb_length == 4 && base::starts_with ( verb, 4, L"save" ) ) {

		wchar_t path [ 600 ];

		if ( *at )
			base::copy_text ( at, path, 600 );
		else
			patch_default_path ( path, 600 );

		patch_save ( path );

	} else if ( verb_length == 4 && base::starts_with ( verb, 4, L"load" ) ) {

		wchar_t path [ 600 ];

		if ( *at )
			base::copy_text ( at, path, 600 );
		else
			patch_default_path ( path, 600 );

		patch_load ( path );

	} else
		log ( log_kind::WARN, L"patches nop [count], patches jump <target>, patches inject <instructions>, patches bytes <hex>, patches toggle, patches remove, patches apply, patches save [file] or patches load [file]" );

}