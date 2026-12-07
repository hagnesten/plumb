#include "ui/core/input/input.h"
#include "ui/core/app/app.h"
#include "ui/style/icons/icons.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "debugger/control/session/session.h"
#include "platform/desktop/desktop.h"
#include "platform/keys/keys.h"

bool ui::read_clipboard ( void* window, wchar_t* out, int32_t room ) {

	base::list < wchar_t > taken;

	out [ 0 ] = 0;

	if ( !platform::clipboard_take ( window, taken ) )
		return false;

	int32_t i = 0;

	for ( ; taken [ static_cast < size_t > ( i ) ] && i < room - 1; i++ ) {

		wchar_t c = taken [ static_cast < size_t > ( i ) ];

		out [ i ] = c == L'\r' || c == L'\n' || c == L'\t' ? L' ' : c;

	}

	out [ i ] = 0;

	return true;

}

bool ui::word_char ( wchar_t value ) {

	return ( value >= L'0' && value <= L'9' ) || ( value >= L'a' && value <= L'z' ) || ( value >= L'A' && value <= L'Z' ) || value == L'_';

}

void ui::field_erase ( field& value, int32_t from, int32_t to ) {

	if ( from > to ) {

		int32_t held = from;

		from = to;
		to = held;

	}

	from = base::clamp ( from, 0, value.length );
	to = base::clamp ( to, 0, value.length );

	for ( int32_t i = to; i <= value.length; i++ )
		value.text [ from + i - to ] = value.text [ i ];

	value.length -= to - from;
	value.caret = from;
	value.anchor = from;
	value.revision++;

}

void ui::field_insert ( field& value, const wchar_t* text ) {

	if ( value.caret != value.anchor )
		field_erase ( value, value.caret, value.anchor );

	int32_t count = base::text_length ( text );

	count = base::min ( count, 254 - value.length );

	if ( count <= 0 )
		return;

	for ( int32_t i = value.length; i >= value.caret; i-- )
		value.text [ i + count ] = value.text [ i ];

	for ( int32_t i = 0; i < count; i++ )
		value.text [ value.caret + i ] = text [ i ];

	value.length += count;
	value.caret += count;
	value.anchor = value.caret;
	value.revision++;

}

void ui::app::set_field_text ( field& value, const wchar_t* text ) {

	int32_t length = 0;

	for ( ; text && text [ length ] && length < 255; length++ )
		value.text [ length ] = text [ length ];

	value.text [ length ] = 0;
	value.length = length;
	value.caret = length;
	value.anchor = length;
	value.scroll = 0.0f;
	value.revision++;

}

void ui::app::focus_field ( uint64_t id, field& value, bool select ) {

	focus_id = id;
	focused_field = &value;
	caret_time = clock;
	value.caret = value.length;
	value.anchor = select ? 0 : value.length;
	pending = base::max ( pending, 2 );

}

bool ui::app::edit_keys ( field& value, uint32_t code ) {

	int32_t low = base::min ( value.caret, value.anchor );
	int32_t high = base::max ( value.caret, value.anchor );

	auto move_to = [ & ] ( int32_t target ) {

		value.caret = base::clamp ( target, 0, value.length );

		if ( !key_shift )
			value.anchor = value.caret;

	};

	auto word_left = [ & ] ( int32_t at ) {

		while ( at > 0 && !word_char ( value.text [ at - 1 ] ) )
			at--;

		while ( at > 0 && word_char ( value.text [ at - 1 ] ) )
			at--;

		return at;

	};

	auto word_right = [ & ] ( int32_t at ) {

		while ( at < value.length && !word_char ( value.text [ at ] ) )
			at++;

		while ( at < value.length && word_char ( value.text [ at ] ) )
			at++;

		return at;

	};

	switch ( code ) {

		case keys::LEFT:
			move_to ( !key_shift && low != high ? low : ( key_control ? word_left ( value.caret ) : value.caret - 1 ) );
			return true;

		case keys::RIGHT:
			move_to ( !key_shift && low != high ? high : ( key_control ? word_right ( value.caret ) : value.caret + 1 ) );
			return true;

		case keys::HOME:
			move_to ( 0 );
			return true;

		case keys::END:
			move_to ( value.length );
			return true;

		case keys::BACK:

			if ( low != high )
				field_erase ( value, low, high );
			else if ( value.caret > 0 )
				field_erase ( value, key_control ? word_left ( value.caret ) : value.caret - 1, value.caret );

			return true;

		case keys::DELETE_KEY:

			if ( low != high )
				field_erase ( value, low, high );
			else if ( value.caret < value.length )
				field_erase ( value, value.caret, key_control ? word_right ( value.caret ) : value.caret + 1 );

			return true;

		case 'A':

			if ( !key_control )
				return false;

			value.anchor = 0;
			value.caret = value.length;

			return true;

		case 'C':
		case 'X':

			if ( !key_control )
				return false;

			if ( low != high ) {

				wchar_t piece [ 256 ];
				int32_t count = high - low;

				for ( int32_t i = 0; i < count; i++ )
					piece [ i ] = value.text [ low + i ];

				piece [ count ] = 0;
				copy_text ( piece );

				if ( code == 'X' )
					field_erase ( value, low, high );

			}

			return true;

		case 'V': {

			if ( !key_control )
				return false;

			wchar_t clip [ 256 ];

			if ( read_clipboard ( window, clip, 256 ) )
				field_insert ( value, clip );

			return true;

		}

		case keys::RETURN:
			field_submit = true;
			return true;

		case keys::ESCAPE:

			if ( palette_open || prompt_open )
				return false;

			focus_id = 0;
			focused_field = nullptr;

			return true;

		default:
			return false;

	}

}

void ui::app::handle_keys ( ) {

	field_submit = false;

	int32_t classes = static_cast < int32_t > ( panel::CLASSES );

	if ( manifold_focused && !focused_field && !key_control && !key_alt && manifold_active ( ) ) {

		for ( wchar_t value : typed ) {

			if ( value > 32 && value != 127 ) {

				focused_field = &filters [ classes ];
				focus_id = make_id ( "filter", classes );

				break;

			}

		}

	}

	if ( focused_field ) {

		for ( wchar_t value : typed ) {

			if ( value < 32 || value == 127 )
				continue;

			wchar_t single [ 2 ] = { value, 0 };

			field_insert ( *focused_field, single );

		}

	}

	typed.clear ( );

	for ( uint32_t code : keys ) {

		bool scrolling = code == keys::UP || code == keys::DOWN || code == keys::PRIOR || code == keys::NEXT;
		bool walking = code == keys::LEFT || code == keys::RIGHT || code == keys::HOME || code == keys::END || code == keys::RETURN;

		if ( manifold_focused && !key_control && !key_alt && !palette_open && !prompt_open && !history_open && manifold_active ( ) && ( ( !focused_field && ( scrolling || walking ) ) || ( focused_field == &filters [ classes ] && scrolling ) ) && manifold_key ( code ) )
			continue;

		if ( code == keys::ESCAPE && assets_fullscreen ) {

			assets_fullscreen = false;
			pending_request = request::WINDOWED;

			continue;

		}

		if ( focused_field == &editor_library_query && ( code == keys::UP || code == keys::DOWN ) ) {

			editor_library_pick = base::max ( editor_library_pick + ( code == keys::UP ? -1 : 1 ), 0 );
			editor_library_keyed = true;

			continue;

		}

		if ( focused_field && edit_keys ( *focused_field, code ) )
			continue;

		if ( editor_showing ( ) && key_control && !key_alt && ( code == 'Z' || code == 'Y' ) ) {

			editor_go ( code == 'Z' && !key_shift ? editor_effect.at - 1 : editor_effect.at + 1 );

			continue;

		}

		if ( code == keys::F9 || code == keys::F7 || code == keys::F8 || code == keys::F12 || code == keys::F2 || ( code == keys::F4 && !key_alt ) ) {

			if ( code == keys::F4 )
				run ( command::DEBUG_RUN_TO );
			else if ( code == keys::F8 && key_shift )
				run ( command::DEBUG_STEP_OUT );
			else if ( code == keys::F2 && key_alt )
				run ( command::DEBUG_HARDWARE );
			else if ( code == keys::F9 )
				run ( key_shift && !debugger::active ( ) ? command::DEBUG_COVERAGE : command::DEBUG_RUN );
			else if ( code == keys::F7 && key_alt && key_shift )
				run ( command::RUN_SCRIPT_INTERPRETED );
			else if ( code == keys::F7 && key_alt )
				run ( command::RUN_SCRIPT );
			else if ( code == keys::F7 && key_control )
				run ( command::RERUN_SCRIPT );
			else if ( code == keys::F7 )
				run ( command::DEBUG_STEP_INTO );
			else if ( code == keys::F8 )
				run ( command::DEBUG_STEP_OVER );
			else if ( code == keys::F12 )
				run ( command::DEBUG_PAUSE );
			else
				run ( key_control ? command::DEBUG_STOP : ( key_shift ? command::DEBUG_CONDITION : command::DEBUG_BREAKPOINT ) );

			continue;

		}

		if ( code == keys::ESCAPE ) {

			if ( discard_open )
				cancel_discard ( );
			else if ( menu_open >= 0 )
				menu_open = -1;
			else if ( colors_open && !focused_field )
				close_colors ( false );
			else if ( settings_open && !focused_field )
				settings_open = false;
			else if ( palette_open ) {

				palette_open = false;
				focus_id = 0;
				focused_field = nullptr;

			} else if ( prompt_open ) {

				prompt_open = false;
				focus_id = 0;
				focused_field = nullptr;

			} else if ( signature_open )
				signature_open = false;
			else if ( history_open )
				history_open = false;
			else if ( about_open || keys_open ) {

				about_open = false;
				keys_open = false;

			} else if ( focused_field ) {

				focus_id = 0;
				focused_field = nullptr;

			} else
				run ( command::BACK );

			continue;

		}

		if ( palette_open ) {

			if ( code == keys::DOWN )
				palette_pick++;
			else if ( code == keys::UP )
				palette_pick--;

			continue;

		}

		if ( discard_open ) {

			if ( code == keys::RETURN )
				finish_discard ( true );

			continue;

		}

		if ( key_control && code == keys::OEM_COMMA ) {

			run ( key_shift ? command::COLORS : command::SETTINGS );

			continue;

		}

		if ( history_open ) {

			if ( code == keys::UP || code == keys::DOWN )
				history_pick = base::clamp ( history_pick + ( code == keys::UP ? -1 : 1 ), 0, base::max ( history_rows.count ( ) - 1, 0 ) );
			else if ( code == keys::RETURN && history_pick >= 0 && history_pick < history_rows.count ( ) )
				history_jump ( history_pick );

			continue;

		}

		if ( code == keys::TAB && path_prompt ( ) ) {

			complete_prompt_path ( );

			continue;

		}

		if ( prompt_open || signature_open || settings_open || colors_open )
			continue;

		if ( key_control && key_alt ) {

			if ( code == 'S' )
				run ( command::MAKE_SIGNATURE );
			else if ( code == 'F' )
				run ( command::FIND_SIGNATURE );
			else if ( code == 'A' )
				run ( command::ASSEMBLE );
			else if ( code == 'E' )
				run ( command::EMULATE );
			else if ( code == 'P' )
				run ( command::DEBUG_ATTACH );
			else if ( code == 'B' )
				run ( command::PATCH_BYTES );
			else if ( code == 'R' )
				run ( command::REVERT_PATCH );
			else if ( code == 'X' )
				run ( command::XOR_DECODE );
			else if ( code == 'T' )
				run ( command::VIEW_TAP );
			else if ( code == 'V' )
				run ( command::VIEW_ASSETS );
			else if ( code == 'K' )
				run ( command::VIEW_PARTICLE_EDITOR );

			continue;

		}

		if ( key_control && key_shift ) {

			if ( code == 'P' )
				run ( command::PALETTE );
			else if ( code == 'L' )
				run ( command::THEME );
			else if ( code == 'W' )
				run ( command::CLOSE );
			else if ( code == 'C' )
				run ( command::COPY_FUNCTION );
			else if ( code == 'F' )
				run ( command::SEARCH_ALL );
			else if ( code == keys::TAB )
				run ( command::NEXT_TAB );

			continue;

		}

		if ( key_alt ) {

			if ( code == keys::LEFT )
				run ( command::BACK );
			else if ( code == keys::RIGHT )
				run ( command::FORWARD );
			else if ( code == '0' )
				run ( command::SHOW_NOTES );
			else if ( code >= '1' && code <= '9' )
				run ( static_cast < command > ( static_cast < int32_t > ( command::SHOW_FUNCTIONS ) + static_cast < int32_t > ( code - '1' ) ) );

			continue;

		}

		if ( key_control ) {

			switch ( code ) {

				case 'O':
					run ( command::OPEN );
					break;

				case 'S':
					run ( command::SAVE_PROJECT );
					break;

				case 'Z':
					run ( command::UNDO );
					break;

				case 'Y':
					run ( command::REDO );
					break;

				case 'H':
					run ( command::UNDO_HISTORY );
					break;

				case 'W':
					run ( command::CLOSE_TAB );
					break;

				case 'C':

					if ( output_focused && output_has_selection ( ) )
						copy_output ( false );
					else
						run ( command::COPY );

					break;

				case 'A':

					if ( output_focused && !output.empty ( ) ) {

						output_anchor_line = 0;
						output_anchor_char = 0;
						output_caret_line = output.count ( ) - 1;
						output_caret_char = output.back ( ).text.size ( );
						pending = base::max ( pending, 2 );

					}

					break;

				case 'E':
					run ( command::GO_ENTRY );
					break;

				case 'F':
					run ( command::FIND );
					break;

				case 'G':
					run ( command::GO_ADDRESS );
					break;

				case 'P':
					run ( command::PALETTE );
					break;

				case 'B':
					run ( command::TOGGLE_BROWSER );
					break;

				case 'I':
					run ( command::TOGGLE_INSPECTOR );
					break;

				case 'J':
					run ( command::TOGGLE_OUTPUT );
					break;

				case 'D':
					run ( command::BOOKMARK );
					break;

				case '1':
					run ( command::VIEW_LISTING );
					break;

				case '2':
					run ( command::VIEW_HEX );
					break;

				case '3':
					run ( command::VIEW_HEADERS );
					break;

				case '4':
					run ( command::VIEW_CALLS );
					break;

				case '5':
					run ( command::VIEW_MEMORY );
					break;

				case '6':
					run ( command::VIEW_GAUGE );
					break;

				case '7':
					run ( command::VIEW_PROCESS );
					break;

				case '8':
					run ( command::VIEW_DEBUGGER );
					break;

				case '9':
					run ( command::VIEW_DIFF );
					break;

				case '0':
					run ( command::VIEW_WIRE );
					break;

				case keys::OEM_5:
					run ( command::SPLIT );
					break;

				case keys::SUBTRACT:
				case keys::ADD:

					if ( showing == view::PSEUDOCODE && c_collapse_locals != ( code == keys::SUBTRACT ) )
						run ( command::COLLAPSE_LOCALS );

					break;

				case keys::TAB:
					run ( command::NEXT_TAB );
					break;

				case keys::NEXT:
					run ( command::NEXT_SECTION );
					break;

				case keys::PRIOR:
					run ( command::PREVIOUS_SECTION );
					break;

				case keys::HOME:

					if ( file.loaded ( ) && showing == view::LISTING )
						set_cursor_row ( 0, false );

					break;

				case keys::END:

					if ( total_rows && showing == view::LISTING )
						set_cursor_row ( total_rows - 1, false );

					break;

				default:
					break;

			}

			continue;

		}

		if ( code == keys::F5 ) {

			run ( command::VIEW_PSEUDOCODE );

			continue;

		}

		if ( code == keys::F1 ) {

			run ( command::SHORTCUTS );

			continue;

		}

		if ( focused_field )
			continue;

		if ( showing == view::MEMORY && !key_control && !key_alt && memory_key ( code ) )
			continue;

		if ( showing == view::GAUGE && !key_control && !key_alt && gauge_key ( code ) )
			continue;

		if ( showing == view::WIRE && !key_control && !key_alt && wire_key ( code ) )
			continue;

		if ( showing == view::TAP && !key_control && !key_alt && ( tap_key ( code ) || ( code == 'W' && enabled ( command::TAP_ADDRESS ) && ( run ( command::TAP_ADDRESS ), true ) ) ) )
			continue;

		if ( ( showing == view::GAUGE || showing == view::MEMORY ) && !key_control && !key_alt && code == 'W' && enabled ( command::TAP_ADDRESS ) ) {

			run ( command::TAP_ADDRESS );

			continue;

		}

		if ( showing == view::HEX && file.size && !key_control && !key_alt ) {

			int32_t nibble = code >= '0' && code <= '9' ? static_cast < int32_t > ( code - '0' ) : ( code >= 'A' && code <= 'F' ? static_cast < int32_t > ( code - 'A' + 10 ) : ( code >= keys::NUMPAD0 && code <= keys::NUMPAD9 ? static_cast < int32_t > ( code - keys::NUMPAD0 ) : -1 ) );

			if ( nibble >= 0 ) {

				hex_type ( nibble );

				continue;

			}

		}

		switch ( code ) {

			case 'G':
				run ( command::GO_ADDRESS );
				continue;

			case 'N':
				run ( key_shift ? command::NOTE : command::RENAME );
				continue;

			case 'H':
				run ( key_shift ? command::NUMBER_RESET : command::NUMBER_RADIX );
				continue;

			case 'R':
				run ( command::NUMBER_CHAR );
				continue;

			case 'Y':
				run ( command::SET_TYPE );
				continue;

			case 'S':

				if ( showing == view::PSEUDOCODE )
					run ( command::STRUCT_FROM_VAR );

				continue;

			case 'B':
				run ( command::NUMBER_BINARY );
				continue;

			case 'F':
				run ( command::NUMBER_FLOAT );
				continue;

			case 'X':
				run ( command::SHOW_REFERENCES );
				continue;

			case keys::OEM_1:
				run ( command::COMMENT );
				continue;

			case keys::OEM_5:

				if ( showing == view::PSEUDOCODE )
					run ( command::HIDE_CASTS );

				continue;

			case keys::OEM_2:
			case keys::DIVIDE:
				run ( command::COMMENT );
				continue;

			case keys::SUBTRACT:
			case keys::ADD:

				if ( showing == view::PSEUDOCODE && c_collapse_locals != ( code == keys::SUBTRACT ) )
					run ( command::COLLAPSE_LOCALS );

				continue;

			case keys::TAB:
				run ( command::SWAP_VIEW );
				continue;

			case keys::SPACE:

				if ( showing == view::LISTING || showing == view::GRAPH )
					run ( command::TOGGLE_GRAPH );

				continue;

			case keys::RETURN:

				if ( showing == view::CALLS ) {

					run ( command::FOLLOW );

					continue;

				}

				break;

			case keys::BACK:
				run ( command::BACK );
				continue;

			default:
				break;

		}

		if ( !file.loaded ( ) )
			continue;

		if ( showing == view::LISTING ) {

			if ( code == keys::RETURN ) {

				run ( command::FOLLOW );

				continue;

			}

			int64_t page = static_cast < int64_t > ( panes [ focused_pane ].body.h / ( metric::code_row * listing_zoom ) ) - 2;
			int64_t move = 0;

			if ( code == keys::LEFT || code == keys::RIGHT ) {

				row_line line;

				compose_row ( now->cursor_row, listing_cols, line );
				now->caret_col = step_caret ( line.text, line.length, base::min ( now->caret_col, line.length ), code == keys::RIGHT, key_control );
				blink_from = clock;

				if ( key_shift )
					now->ranged = true;
				else {

					now->anchor_col = now->caret_col;
					now->ranged = false;

				}

				continue;

			}

			if ( code == keys::DOWN )
				move = 1;
			else if ( code == keys::UP )
				move = -1;
			else if ( code == keys::NEXT )
				move = page;
			else if ( code == keys::PRIOR )
				move = -page;

			if ( move ) {

				int64_t target = static_cast < int64_t > ( now->cursor_row ) + move;

				set_cursor_row ( static_cast < uint64_t > ( base::clamp < int64_t > ( target, 0, static_cast < int64_t > ( total_rows ) - 1 ) ), false );
				blink_from = clock;

				if ( key_shift )
					now->ranged = true;
				else {

					now->select_anchor = now->cursor_row;
					now->anchor_col = now->caret_col;
					now->ranged = false;

				}

			}

		} else if ( showing == view::PSEUDOCODE ) {

			const decompiler::result* code_view = pseudocode_for ( now->function );

			if ( !code_view )
				continue;

			int32_t count = code_view->lines.count ( );
			int32_t page = static_cast < int32_t > ( panes [ focused_pane ].body.h / ( metric::code_row * code_zoom ) ) - 2;
			int32_t move = 0;

			if ( ( code == keys::LEFT || code == keys::RIGHT ) && count ) {

				const decompiler::line& item = code_view->lines [ static_cast < size_t > ( base::clamp ( now->code_line, 0, count - 1 ) ) ];
				wchar_t text [ 1024 ];
				int32_t length = 0;

				for ( int32_t k = 0; k < item.indent * metric::code_indent && length < 1000; k++ )
					text [ length++ ] = L' ';

				for ( int32_t k = 0; k < item.length && length < 1000; k++ )
					text [ length++ ] = code_view->text [ static_cast < size_t > ( item.text + k ) ];

				text [ length ] = 0;
				now->code_col = step_caret ( text, length, base::min ( now->code_col, length ), code == keys::RIGHT, key_control );
				blink_from = clock;

				if ( key_shift )
					now->code_ranged = true;
				else {

					now->code_anchor_col = now->code_col;
					now->code_ranged = false;

				}

				continue;

			}

			if ( code == keys::DOWN )
				move = 1;
			else if ( code == keys::UP )
				move = -1;
			else if ( code == keys::NEXT )
				move = page;
			else if ( code == keys::PRIOR )
				move = -page;
			else if ( code == keys::RETURN && now->code_line < count ) {

				const decompiler::line& item = code_view->lines [ static_cast < size_t > ( now->code_line ) ];

				for ( int32_t i = 0; i < item.span_count; i++ ) {

					const decompiler::span& part = code_view->spans [ static_cast < size_t > ( item.first_span + i ) ];

					if ( part.target && ( part.kind == decompiler::syntax::FUNCTION || part.kind == decompiler::syntax::GLOBAL || part.kind == decompiler::syntax::STRING ) ) {

						go ( part.target, true );

						break;

					}

				}

			}

			if ( move && count ) {

				now->code_line = base::clamp ( now->code_line + move, 0, count - 1 );
				blink_from = clock;

				if ( key_shift )
					now->code_ranged = true;
				else {

					now->code_anchor = now->code_line;
					now->code_anchor_col = now->code_col;
					now->code_ranged = false;

				}

				const decompiler::line& item = code_view->lines [ static_cast < size_t > ( now->code_line ) ];

				if ( item.address ) {

					now->cursor_address = item.address;
					sync_panes ( item.address );

				}

				float visible = panes [ focused_pane ].body.h / ( metric::code_row * code_zoom ) - 1.0f;
				float place = static_cast < float > ( now->code_line );

				if ( place < now->code_scroll.target )
					now->code_scroll.target = place;
				else if ( place > now->code_scroll.target + visible - 1.0f )
					now->code_scroll.target = place - visible + 1.0f;

			}

		} else if ( showing == view::HEX && file.size ) {

			int64_t page = ( static_cast < int64_t > ( panes [ focused_pane ].body.h / metric::code_row ) - 3 ) * 16;
			int64_t move = 0;

			if ( code == keys::RIGHT )
				move = 1;
			else if ( code == keys::LEFT )
				move = -1;
			else if ( code == keys::DOWN )
				move = 16;
			else if ( code == keys::UP )
				move = -16;
			else if ( code == keys::NEXT )
				move = page;
			else if ( code == keys::PRIOR )
				move = -page;

			if ( move ) {

				int64_t target = base::clamp < int64_t > ( static_cast < int64_t > ( now->hex_cursor ) + move, 0, static_cast < int64_t > ( file.size ) - 1 );

				now->hex_cursor = static_cast < uint64_t > ( target );
				now->hex_nibble = 0;

				if ( !key_shift )
					now->hex_anchor = now->hex_cursor;

				float row = static_cast < float > ( now->hex_cursor / 16 );
				float visible = base::max ( panes [ focused_pane ].body.h / metric::code_row - 3.0f, 1.0f );

				if ( row < now->hex_scroll.target )
					now->hex_scroll.target = row;
				else if ( row > now->hex_scroll.target + visible - 1.0f )
					now->hex_scroll.target = row - visible + 1.0f;

				uint64_t address = 0;

				if ( file.address_of ( now->hex_cursor, address ) )
					now->cursor_address = address;

			}

		}

	}

	keys.clear ( );

}