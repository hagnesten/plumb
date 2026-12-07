#include "ui/core/commands/commands.h"
#include "ui/core/app/app.h"
#include "ui/style/icons/icons.h"
#include "ui/plugins/registry/registry.h"
#include "base/files/files.h"
#include "x86/printer/printer.h"
#include "base/strings/strings.h"
#include "debugger/control/session/session.h"
#include "platform/files/files.h"

const ui::command_info ui::commands [ static_cast < int32_t > ( command::COUNT ) ] = {
	{ L"Open file", L"Ctrl+O" },
	{ L"Save project", L"Ctrl+S" },
	{ L"Undo", L"Ctrl+Z" },
	{ L"Redo", L"Ctrl+Y" },
	{ L"Close file", L"Ctrl+Shift+W" },
	{ L"Exit", L"Alt+F4" },
	{ L"Copy", L"Ctrl+C" },
	{ L"Go to address or name", L"G" },
	{ L"Go to entry point", L"Ctrl+E" },
	{ L"Back", L"Esc" },
	{ L"Forward", L"Alt+Right" },
	{ L"Next section", L"Ctrl+PgDn" },
	{ L"Previous section", L"Ctrl+PgUp" },
	{ L"Find in strings", L"Ctrl+F" },
	{ L"Command palette", L"Ctrl+Shift+P" },
	{ L"New disassembly tab", L"Ctrl+1" },
	{ L"Decompile function", L"F5" },
	{ L"New hex tab", L"Ctrl+2" },
	{ L"Binary info", L"Ctrl+3" },
	{ L"Switch between C and disassembly", L"Tab" },
	{ L"Graph or text view", L"Space" },
	{ L"Split view", L"Ctrl+\\" },
	{ L"Close tab", L"Ctrl+W" },
	{ L"Next tab", L"Ctrl+Tab" },
	{ L"Functions", L"Alt+1" },
	{ L"Imports", L"Alt+2" },
	{ L"Exports", L"Alt+3" },
	{ L"Strings", L"Alt+4" },
	{ L"Sections", L"Alt+5" },
	{ L"Classes", L"Alt+6" },
	{ L"Structures", L"Alt+7" },
	{ L"References", L"X" },
	{ L"Search results", L"Alt+9" },
	{ L"Toggle browser", L"Ctrl+B" },
	{ L"Toggle inspector", L"Ctrl+I" },
	{ L"Toggle output", L"Ctrl+J" },
	{ L"Reset window layout", L"" },
	{ L"Switch light or dark theme", L"Ctrl+Shift+L" },
	{ L"Follow reference", L"Enter" },
	{ L"Rename", L"N" },
	{ L"Comment", L"; or /" },
	{ L"Set type or prototype", L"Y" },
	{ L"Make struct from variable", L"S" },
	{ L"Toggle bookmark", L"Ctrl+D" },
	{ L"Number as hex or decimal", L"H" },
	{ L"Number as character", L"R" },
	{ L"Number as binary", L"B" },
	{ L"Number as float", L"F" },
	{ L"Default number format", L"Shift+H" },
	{ L"Make signature", L"Ctrl+Alt+S" },
	{ L"Find signature or bytes", L"Ctrl+Alt+F" },
	{ L"Copy function as C", L"Ctrl+Shift+C" },
	{ L"Search everything", L"Ctrl+Shift+F" },
	{ L"Assemble instruction", L"Ctrl+Alt+A" },
	{ L"Patch bytes", L"Ctrl+Alt+B" },
	{ L"Revert patch", L"Ctrl+Alt+R" },
	{ L"Write patched copy", L"" },
	{ L"Decode XOR bytes", L"Ctrl+Alt+X" },
	{ L"Call graph", L"Ctrl+4" },
	{ L"Export classes as C++", L"" },
	{ L"Show opcode bytes", L"" },
	{ L"Autosave the project", L"" },
	{ L"Spaces inside parentheses in C", L"" },
	{ L"Write ternaries as if and else", L"" },
	{ L"Start or continue", L"F9" },
	{ L"Step into", L"F7" },
	{ L"Step over", L"F8" },
	{ L"Pause", L"F12" },
	{ L"Stop debugging", L"Ctrl+F2" },
	{ L"Toggle breakpoint", L"F2" },
	{ L"Keyboard shortcuts", L"F1" },
	{ L"About Plumb", L"" },
	{ L"Function note", L"Shift+N" },
	{ L"Notes and bookmarks", L"Alt+0" },
	{ L"Export report", L"" },
	{ L"Learn names from this file", L"" },
	{ L"Compare with another build", L"" },
	{ L"Run and record coverage", L"Shift+F9" },
	{ L"Add watch", L"" },
	{ L"Breakpoint condition", L"Shift+F2" },
	{ L"Emulate function", L"Ctrl+Alt+E" },
	{ L"Hide casts in C", L"\\" },
	{ L"Collapse local declarations", L"Ctrl+Num -" },
	{ L"Name virtual functions by vtable slot", L"" },
	{ L"Index pointers like arrays", L"" },
	{ L"Settings", L"Ctrl+," },
	{ L"Colors", L"Ctrl+Shift+," },
	{ L"Run script file", L"Alt+F7" },
	{ L"Run the last script again", L"Ctrl+F7" },
	{ L"Attach to process or GDB server", L"Ctrl+Alt+P" },
	{ L"Detach", L"" },
	{ L"Step out", L"Shift+F8" },
	{ L"Run to cursor", L"F4" },
	{ L"Hardware breakpoint", L"Alt+F2" },
	{ L"Process command line", L"" },
	{ L"Undo history", L"Ctrl+H" },
	{ L"Fitting: live memory and structures", L"Ctrl+5" },
	{ L"Export names for IDA (.idc)", L"" },
	{ L"Export names for Ghidra (.py)", L"" },
	{ L"Import names from a map file, IDA or Ghidra", L"" },
	{ L"Export structures as a C header", L"" },
	{ L"Load as raw\x2026", L"" },
	{ L"Load C header\x2026", L"" },
	{ L"Gauge: scan memory, freeze values and find pointer paths", L"Ctrl+6" },
	{ L"Process: threads, modules, memory map, handles and environment", L"Ctrl+7" },
	{ L"Debugger: registers, call stack, breakpoints, exceptions and run trace", L"Ctrl+8" },
	{ L"Diff: compare a changed function side by side", L"Ctrl+9" },
	{ L"Wire: capture, decode, compare and resend network packets", L"Ctrl+0" },
	{ L"Tap: see which instructions read and write an address", L"Ctrl+Alt+T" },
	{ L"What writes this address", L"W" },
	{ L"Run script file without the JIT", L"Alt+Shift+F7" },
	{ L"Plugins: load tools like the VPK Browser and Particle Editor", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" },
	{ L"", L"" }
};

const wchar_t* ui::command_label ( command action ) {

	int32_t slot = static_cast < int32_t > ( action ) - static_cast < int32_t > ( command::PLUGIN_COMMAND_0 );

	if ( slot >= 0 && slot < plugin_command_slots )
		return plugin_command_labels [ slot ] ? plugin_command_labels [ slot ] : L"";

	return commands [ static_cast < int32_t > ( action ) ].label;

}

void ui::short_label ( const wchar_t* label, wchar_t* out, int32_t room ) {

	int32_t length = 0;

	for ( const wchar_t* at = label; *at && length < room - 1; at++ ) {

		if ( at [ 0 ] == L':' && at [ 1 ] == L' ' )
			break;

		out [ length++ ] = *at;

	}

	out [ length ] = 0;

}

const wchar_t* ui::command_keys ( command action ) {

	int32_t slot = static_cast < int32_t > ( action ) - static_cast < int32_t > ( command::PLUGIN_COMMAND_0 );

	if ( slot >= 0 && slot < plugin_command_slots )
		return plugin_command_keys [ slot ] ? plugin_command_keys [ slot ] : L"";

	return commands [ static_cast < int32_t > ( action ) ].keys;

}

bool ui::app::enabled ( command action ) const {

	bool has = file.loaded ( );
	bool analyzed = has && analysis_applied && db && !db->maps.empty ( );

	if ( action >= command::PLUGIN_COMMAND_0 && action < command::COUNT ) {

		int32_t slot = -1;
		int32_t index = -1;

		return plugin_command ( action, slot, index ) && plugins [ static_cast < size_t > ( slot ) ].tool->enabled ( index );

	}

	switch ( action ) {

		case command::OPEN:
		case command::EXIT:
		case command::PALETTE:
		case command::THEME:
		case command::SHORTCUTS:
		case command::ABOUT:
		case command::SETTINGS:
		case command::COLORS:
		case command::NAME_VIRTUALS:
		case command::VIEW_PLUGINS:
			return true;

		case command::BACK:
			return has && !now->back_stack.empty ( );

		case command::FORWARD:
			return has && !now->forward_stack.empty ( );

		case command::GO_ENTRY:
			return has && file.entry != 0;

		case command::VIEW_PSEUDOCODE:
		case command::SWAP_VIEW:
		case command::COPY_FUNCTION:
		case command::NOTE:
			return analyzed && db->function_at ( now->cursor_address ) >= 0;

		case command::MAKE_SIGNATURE:
			return analyzed && db->is_covered ( now->cursor_address );

		case command::SET_TYPE:
		case command::STRUCT_FROM_VAR:
		case command::SEARCH_ALL:
			return analyzed;

		case command::ASSEMBLE:
			return analyzed && ( showing == view::LISTING || showing == view::GRAPH ) && db->is_covered ( now->cursor_address );

		case command::PATCH_BYTES:
		case command::XOR_DECODE:
			return analyzed && ( showing == view::LISTING || showing == view::GRAPH || showing == view::HEX );

		case command::REVERT_PATCH:
		case command::EXPORT_PATCHED:
			return has && !patches.empty ( );

		case command::VIEW_CALLS:
			return analyzed && db->function_at ( showing == view::PSEUDOCODE ? now->function : now->cursor_address ) >= 0;

		case command::EXPORT_CLASSES:
			return analyzed && !db->classes.empty ( );

		case command::LEARN_LIBRARY:
		case command::COMPARE_FILE:
			return analyzed;

		case command::DEBUG_COVERAGE:
			return analyzed && !debugger::active ( ) && !file.dll;

		case command::DEBUG_WATCH:
			return has;

		case command::TAP_ADDRESS:
			return debugger::active ( ) && ( showing == view::GAUGE || showing == view::MEMORY || showing == view::TAP );

		case command::EMULATE:
			return analyzed && db->function_at ( showing == view::PSEUDOCODE ? now->function : now->cursor_address ) >= 0 && ( file.arch == loader::machine::X64 || file.arch == loader::machine::X86 );

		case command::DEBUG_CONDITION:
			return analyzed && db->is_start ( now->cursor_address );

		case command::DEBUG_PAUSE:
			return debug_state.state == debugger::status::RUNNING;

		case command::DEBUG_STOP:
			return debugger::active ( );

		case command::DEBUG_BREAKPOINT:
			return analyzed && db->is_start ( now->cursor_address );

		case command::DEBUG_ATTACH:
			return has && !debugger::active ( ) && debuggable ( );

		case command::VIEW_MEMORY:
		case command::VIEW_GAUGE:
		case command::VIEW_PROCESS:
		case command::VIEW_DEBUGGER:
		case command::VIEW_DIFF:
		case command::VIEW_WIRE:
		case command::VIEW_TAP:
		case command::EXPORT_IDC:
		case command::EXPORT_GHIDRA:
		case command::IMPORT_NAMES:
		case command::LOAD_HEADER:
			return has;

		case command::EXPORT_STRUCTS:
			return has && !structs.empty ( );

		case command::DEBUG_DETACH:
			return debugger::active ( ) && debug_state.attached;

		case command::DEBUG_STEP_OUT:
			return debug_state.state == debugger::status::PAUSED;

		case command::DEBUG_RUN_TO:
			return analyzed && debug_state.state == debugger::status::PAUSED && db->is_start ( now->cursor_address );

		case command::DEBUG_HARDWARE: {

			uint64_t offset = 0;

			return has && file.offset_of ( now->cursor_address, offset );

		}

		case command::DEBUG_COMMAND_LINE:
			return has && debuggable ( );

		case command::NUMBER_RADIX:
		case command::NUMBER_CHAR:
		case command::NUMBER_BINARY:
		case command::NUMBER_RESET:
			return analyzed && ( showing == view::PSEUDOCODE || code_hover_line >= 0 || ( ( showing == view::LISTING || showing == view::GRAPH ) && db->is_covered ( now->cursor_address ) ) );

		case command::NUMBER_FLOAT:
			return analyzed && ( showing == view::LISTING || showing == view::GRAPH ) && db->is_covered ( now->cursor_address );

		case command::HIDE_CASTS:
		case command::COLLAPSE_LOCALS:
		case command::INDEX_POINTERS:
			return analyzed && showing == view::PSEUDOCODE;

		case command::TOGGLE_GRAPH:
			return analyzed && ( showing == view::GRAPH || ( showing == view::LISTING && db->function_at ( now->cursor_address ) >= 0 ) );

		case command::CLOSE_TAB:
		case command::NEXT_TAB:
			return has && ( panes [ focused_pane ].count > 1 || pane_count > 1 );

		default:
			return has;

	}

}

bool ui::app::checked ( command action ) const {

	switch ( action ) {

		case command::SPLIT:
			return pane_count > 1;

		case command::TOGGLE_BROWSER:
			return browser_open;

		case command::TOGGLE_INSPECTOR:
			return browser_open && browsing == panel::INSPECTOR;

		case command::TOGGLE_OUTPUT:
			return output_open;

		case command::THEME:
			return light;

		case command::TOGGLE_BYTES:
			return show_bytes;

		case command::TOGGLE_AUTOSAVE:
			return autosave;

		case command::TOGGLE_SPACING:
			return c_spaced;

		case command::TOGGLE_TERNARY:
			return c_no_ternary;

		case command::HIDE_CASTS:
			return c_hide_casts;

		case command::COLLAPSE_LOCALS:
			return c_collapse_locals;

		case command::NAME_VIRTUALS:
			return name_virtuals;

		case command::INDEX_POINTERS:
			return c_index_pointers;

		case command::DEBUG_BREAKPOINT:
			return is_breakpoint ( now->cursor_address );

		default:
			return false;

	}

}

void ui::app::toggle_breakpoint ( uint64_t address ) {

	bool removed = false;

	remember_undo ( );

	for ( int32_t i = 0; i < breakpoints.count ( ); i++ ) {

		if ( breakpoints [ static_cast < size_t > ( i ) ] == address ) {

			breakpoints.remove_at ( static_cast < size_t > ( i ) );
			removed = true;

			break;

		}

	}

	if ( !removed )
		breakpoints.push ( address );

	sync_breakpoints ( );
	changed ( );
	log ( log_kind::INFO, base::writer ( ).add ( removed ? L"Breakpoint removed at " : L"Breakpoint set at " ).hex ( address ).text ( ) );

}

void ui::app::run ( command action ) {

	if ( !enabled ( action ) ) {

		if ( action == command::VIEW_PSEUDOCODE && file.loaded ( ) && !analysis_applied )
			log ( log_kind::WARN, L"Still analyzing. Pseudocode opens as soon as functions are known." );
		else if ( action == command::VIEW_PSEUDOCODE && file.loaded ( ) )
			log ( log_kind::WARN, L"The cursor isn't inside a function." );

		return;

	}

	menu_open = -1;
	pending = base::max ( pending, 3 );

	int32_t plugin_slot_index = -1;
	int32_t plugin_command_index = -1;

	if ( plugin_command ( action, plugin_slot_index, plugin_command_index ) ) {

		plugins [ static_cast < size_t > ( plugin_slot_index ) ].tool->run ( plugin_command_index );

		return;

	}

	switch ( action ) {

		case command::OPEN:
			pending_request = request::OPEN;
			break;

		case command::CLOSE:

			if ( confirm_discard ( 0, nullptr ) )
				close_file ( );

			break;

		case command::UNDO:
		case command::REDO:
			undo ( action == command::REDO );
			break;

		case command::TOGGLE_AUTOSAVE:
			autosave = !autosave;
			log ( log_kind::INFO, autosave ? L"Autosave is on. Every change is written to the project as you make it." : L"Autosave is off. Ctrl+S saves the project." );

			if ( autosave && dirty )
				changed ( );

			break;

		case command::EXIT:
			pending_request = request::CLOSE;
			break;

		case command::COPY: {

			base::writer line;

			if ( showing == view::LISTING && total_rows ) {

				base::list < wchar_t > text;
				bool ranged = listing_selection ( text );

				copy_text ( text.data ( ) );
				log ( log_kind::INFO, ranged ? L"Copied the selection." : L"Copied the line." );

				break;

			}

			if ( showing == view::PSEUDOCODE ) {

				base::list < wchar_t > text;
				bool ranged = code_selection ( text );

				if ( text.empty ( ) )
					break;

				copy_text ( text.data ( ) );
				log ( log_kind::INFO, ranged ? L"Copied the selection." : L"Copied the line of C." );

				break;

			}

			if ( showing == view::HEX ) {

				uint64_t low = base::min ( now->hex_cursor, now->hex_anchor );
				uint64_t high = base::min ( base::max ( now->hex_cursor, now->hex_anchor ), file.size ? file.size - 1 : 0 );

				for ( uint64_t i = low; i <= high && i - low < 600; i++ ) {

					if ( i > low )
						line.add ( L' ' );

					line.hex ( file.byte ( i ), 2 );

				}

			} else if ( db && db->is_start ( now->cursor_address ) ) {

				x86::instruction ins;
				wchar_t text [ 300 ];
				names_bridge bridge;

				bridge.owner = this;

				if ( db->decode ( now->cursor_address, ins ) ) {

					x86::format_text ( ins, text, 300, &bridge, 0 );
					line.add ( text );

				}

			} else
				line.add ( L"0x" ).hex ( now->cursor_address, file.wide ( ) ? 16 : 8 );

			copy_text ( line.text ( ) );
			log ( log_kind::INFO, base::writer ( ).add ( L"Copied " ).add ( line.text ( ) ).text ( ) );

			break;

		}

		case command::GO_ADDRESS:

			if ( showing == view::MEMORY ) {

				open_prompt ( command::VIEW_MEMORY, memory_base );
				set_prompt_text ( base::writer ( ).hex ( memory_base ).text ( ) );

				break;

			}

			palette_open = true;
			palette_address = true;
			palette_field = field ( );
			palette_seen = 0xFFFFFFFFu;
			focus_field ( make_id ( "palette" ), palette_field, true );
			break;

		case command::PALETTE:
			palette_open = true;
			palette_address = false;
			palette_field = field ( );
			palette_seen = 0xFFFFFFFFu;
			focus_field ( make_id ( "palette" ), palette_field, true );
			break;

		case command::GO_ENTRY:
			go ( file.entry, true );
			break;

		case command::BACK:

			if ( !now->back_stack.empty ( ) ) {

				uint64_t target = now->back_stack.back ( );

				now->forward_stack.push ( showing == view::PSEUDOCODE ? now->function : now->cursor_address );
				now->back_stack.pop ( );

				if ( showing == view::PSEUDOCODE ) {

					now->function = target;
					now->code_scroll = scroller ( );
					now->code_line = 0;
					now->code_ready = false;

				} else
					go ( target, false );

			}

			break;

		case command::FORWARD:

			if ( !now->forward_stack.empty ( ) ) {

				uint64_t target = now->forward_stack.back ( );

				now->back_stack.push ( showing == view::PSEUDOCODE ? now->function : now->cursor_address );
				now->forward_stack.pop ( );

				if ( showing == view::PSEUDOCODE ) {

					now->function = target;
					now->code_scroll = scroller ( );
					now->code_line = 0;
					now->code_ready = false;

				} else
					go ( target, false );

			}

			break;

		case command::NEXT_SECTION:
		case command::PREVIOUS_SECTION: {

			int32_t current = file.section_at ( now->cursor_address );
			int32_t target = current + ( action == command::NEXT_SECTION ? 1 : -1 );

			if ( target >= 0 && target < file.sections.count ( ) )
				go ( file.sections [ static_cast < size_t > ( target ) ].address, true );

			break;

		}

		case command::FIND:
			browsing = panel::STRINGS;
			browser_open = true;
			focus_field ( make_id ( "filter", static_cast < int64_t > ( panel::STRINGS ) ), filters [ static_cast < int32_t > ( panel::STRINGS ) ], true );
			break;

		case command::VIEW_LISTING:
			open_document ( view::LISTING, focused_pane, now->cursor_address );
			break;

		case command::VIEW_HEX:
			open_document ( view::HEX, focused_pane, now->cursor_address );
			break;

		case command::VIEW_HEADERS:
			open_document ( view::HEADERS, focused_pane, now->cursor_address );
			break;

		case command::VIEW_MEMORY:
			show_view ( view::MEMORY, now->cursor_address );
			break;

		case command::VIEW_GAUGE:
			show_view ( view::GAUGE, now->cursor_address );
			break;

		case command::VIEW_PROCESS:
			open_document ( view::PROCESS, focused_pane, now->cursor_address );
			break;

		case command::VIEW_DEBUGGER:
			open_document ( view::DEBUGGER, focused_pane, now->cursor_address );
			break;

		case command::VIEW_WIRE:
			show_view ( view::WIRE, now->cursor_address );
			break;

		case command::VIEW_TAP:
			show_view ( view::TAP, now->cursor_address );
			break;

		case command::TAP_ADDRESS:
			tap_from_cursor ( );
			break;

		case command::VIEW_PLUGINS:

			if ( file.loaded ( ) )
				show_view ( view::PLUGINS, 0 );
			else
				plugins_alone = true;

			pending = base::max ( pending, 2 );
			break;

		case command::VIEW_DIFF:
			open_document ( view::DIFF, focused_pane, now->cursor_address );
			break;

		case command::VIEW_PSEUDOCODE:
			open_pseudocode ( now->cursor_address, pane_count > 1 );
			break;

		case command::SWAP_VIEW: {

			uint64_t target = showing == view::PSEUDOCODE ? now->function : now->cursor_address;

			if ( showing == view::PSEUDOCODE ) {

				pane& item = panes [ focused_pane ];

				for ( int32_t i = 0; i < item.count; i++ ) {

					const document& candidate = documents [ item.tabs [ i ] ];

					if ( candidate.kind == view::LISTING ) {

						focus_document ( focused_pane, i );
						go ( target, true );

						return;

					}

				}

				open_document ( view::LISTING, focused_pane, target );

			} else
				open_pseudocode ( target, false );

			break;

		}

		case command::TOGGLE_GRAPH: {

			int32_t current = current_document ( );

			if ( current < 0 )
				break;

			document& item = documents [ current ];

			if ( item.kind == view::GRAPH ) {

				item.kind = view::LISTING;
				select_state ( current );
				set_cursor_row ( row_of ( now->cursor_address ), true );

			} else {

				item.kind = view::GRAPH;
				item.state.graph_ready = false;
				item.state.graph_function = db->functions [ static_cast < size_t > ( db->function_at ( now->cursor_address ) ) ].start;
				select_state ( current );

			}

			break;

		}

		case command::SPLIT:

			if ( pane_count > 1 ) {

				pane& second = panes [ 1 ];

				for ( int32_t i = 0; i < second.count && panes [ 0 ].count < 16; i++ )
					panes [ 0 ].tabs [ panes [ 0 ].count++ ] = second.tabs [ i ];

				second.count = 0;
				pane_count = 1;
				focus_document ( 0, panes [ 0 ].active );

			} else {

				pane_count = 2;
				panes [ 1 ] = pane ( );
				open_document ( view::LISTING, 1, now->cursor_address );

			}

			break;

		case command::CLOSE_TAB:
			close_document ( focused_pane, panes [ focused_pane ].active );
			break;

		case command::NEXT_TAB: {

			pane& item = panes [ focused_pane ];

			if ( item.count > 1 )
				focus_document ( focused_pane, ( item.active + ( key_shift ? item.count - 1 : 1 ) ) % item.count );
			else if ( pane_count > 1 )
				focus_document ( 1 - focused_pane, panes [ 1 - focused_pane ].active );

			break;

		}

		case command::SHOW_FUNCTIONS:
		case command::SHOW_IMPORTS:
		case command::SHOW_EXPORTS:
		case command::SHOW_STRINGS:
		case command::SHOW_SECTIONS:
		case command::SHOW_CLASSES:
		case command::SHOW_STRUCTS:
		case command::SHOW_REFERENCES:
		case command::SHOW_SEARCH:
			browsing = static_cast < panel > ( static_cast < int32_t > ( action ) - static_cast < int32_t > ( command::SHOW_FUNCTIONS ) );
			browser_open = true;

			if ( browsing == panel::REFERENCES ) {

				reference_target = reference_subject ( );
				references_for = ~0ull;

			}

			break;

		case command::SHOW_NOTES:
			browsing = panel::NOTES;
			browser_open = true;
			refresh_filter ( panel::NOTES );
			break;

		case command::NOTE: {

			int32_t owner = db->function_at ( showing == view::PSEUDOCODE ? now->function : now->cursor_address );

			if ( owner >= 0 )
				open_prompt ( command::NOTE, db->functions [ static_cast < size_t > ( owner ) ].start );

			break;

		}

		case command::EXPORT_REPORT:
			export_report ( );
			break;

		case command::EXPORT_IDC:
			export_idc ( );
			break;

		case command::EXPORT_STRUCTS:
			export_structs ( );
			break;

		case command::EXPORT_GHIDRA:
			export_ghidra ( );
			break;

		case command::IMPORT_NAMES: {

			const wchar_t* path = file.path.get ( );
			int32_t dot = -1;
			base::writer guess;

			for ( int32_t i = 0; path [ i ]; i++ ) {

				if ( path [ i ] == L'.' )
					dot = i;
				else if ( path [ i ] == L'\\' || path [ i ] == L'/' )
					dot = -1;

			}

			for ( int32_t i = 0; path [ i ] && ( dot < 0 || i < dot ); i++ )
				guess.add ( path [ i ] );

			guess.add ( L".map" );
			open_prompt ( command::IMPORT_NAMES, 0 );
			set_prompt_text ( guess.text ( ) );
			prompt_matches.set ( L"" );
			break;

		}

		case command::LOAD_HEADER: {

			const wchar_t* path = file.path.get ( );
			int32_t cut = -1;
			base::writer folder;

			for ( int32_t i = 0; path [ i ]; i++ ) {

				if ( path [ i ] == L'\\' || path [ i ] == L'/' )
					cut = i;

			}

			for ( int32_t i = 0; i <= cut; i++ )
				folder.add ( path [ i ] );

			open_prompt ( command::LOAD_HEADER, 0 );
			set_prompt_text ( folder.text ( ) );
			prompt_matches.set ( L"" );
			break;

		}

		case command::LEARN_LIBRARY:
			learn_library ( );
			break;

		case command::COMPARE_FILE:
			pending_request = request::COMPARE;
			break;

		case command::DEBUG_COVERAGE:
			start_debugging ( true );
			break;

		case command::EMULATE:
			open_prompt ( command::EMULATE, showing == view::PSEUDOCODE ? now->function : now->cursor_address );
			break;

		case command::DEBUG_WATCH:
			open_prompt ( command::DEBUG_WATCH, now->cursor_address );
			break;

		case command::DEBUG_CONDITION:
			open_prompt ( command::DEBUG_CONDITION, now->cursor_address );
			break;

		case command::TOGGLE_BYTES:
			show_bytes = !show_bytes;
			break;

		case command::SAVE_PROJECT: {

			if ( project_file.empty ( ) ) {

				base::writer beside;

				project_beside ( beside );

				if ( !project_ours ( beside.text ( ) ) ) {

					beside.clear ( );
					beside.add ( file.path.get ( ) ).add ( L".plumb" );

				}

				int64_t probe = persist ? platform::open_keep ( beside.text ( ) ) : platform::no_file;

				if ( probe != platform::no_file ) {

					platform::close ( probe );
					project_file.set ( beside.text ( ) );

				} else {

					base::writer folder;

					folder.add ( files::folder ( ) ).add ( L"\\projects" );

					if ( persist )
						platform::make_folder ( folder.text ( ) );
					folder.add ( L"\\" ).add ( file.name.get ( ) ).add ( L".plumb" );
					project_file.set ( folder.text ( ) );

				}

			}

			save_project ( );
			dirty = false;

			if ( persist )
				log ( log_kind::GOOD, base::writer ( ).add ( L"Saved the project to " ).add ( project_file.get ( ) ).text ( ) );
			else
				log ( log_kind::INFO, base::writer ( ).add ( L"This session doesn't write files, so the project for " ).add ( project_file.get ( ) ).add ( L" was not saved." ).text ( ) );

			break;

		}

		case command::TOGGLE_SPACING:
			c_spaced = !c_spaced;
			names_revision++;
			break;

		case command::TOGGLE_TERNARY:
			c_no_ternary = !c_no_ternary;
			names_revision++;
			log ( log_kind::INFO, c_no_ternary ? L"Ternaries in the C view are written as if and else." : L"Ternaries in the C view are written with ? and : again." );
			break;

		case command::HIDE_CASTS:
			c_hide_casts = !c_hide_casts;
			names_revision++;
			log ( log_kind::INFO, c_hide_casts ? L"Casts are hidden in the C view. Press \\ to show them again." : L"Casts are shown in the C view." );
			break;

		case command::COLLAPSE_LOCALS:
			c_collapse_locals = !c_collapse_locals;
			names_revision++;
			break;

		case command::NAME_VIRTUALS:
			name_virtuals = !name_virtuals;
			names_revision++;
			annotation_revision++;
			log ( log_kind::INFO, name_virtuals ? L"Virtual functions are named Class::vfunc_N." : L"Virtual functions keep plain fn_ names." );
			break;

		case command::INDEX_POINTERS:
			c_index_pointers = !c_index_pointers;
			names_revision++;
			log ( log_kind::INFO, c_index_pointers ? L"Pointers in the C view are indexed like arrays, like a3[128]." : L"Pointers in the C view are written as offsets, like *(_DWORD *)(a3 + 512)." );
			break;

		case command::SETTINGS:
			settings_open = !settings_open;
			break;

		case command::COLORS:

			if ( colors_open )
				close_colors ( false );
			else
				open_colors ( );

			break;

		case command::RUN_SCRIPT:
			script_skip_jit = false;
			pending_request = request::SCRIPT;
			break;

		case command::RUN_SCRIPT_INTERPRETED:
			script_skip_jit = true;
			pending_request = request::SCRIPT;
			break;

		case command::RERUN_SCRIPT:

			if ( last_script.empty ( ) )
				log ( log_kind::WARN, L"No script has run yet. Alt+F7 picks one." );
			else
				run_script_file ( last_script.get ( ), nullptr );

			break;

		case command::SEARCH_ALL:
			open_prompt ( action, now->cursor_address );
			break;

		case command::ASSEMBLE:
		case command::PATCH_BYTES:
		case command::XOR_DECODE:
			open_prompt ( action, patch_target ( ) );
			break;

		case command::REVERT_PATCH:
			revert_patch ( patch_target ( ) );
			break;

		case command::EXPORT_PATCHED:
			export_patched ( );
			break;

		case command::EXPORT_CLASSES:
			export_classes ( );
			break;

		case command::VIEW_CALLS: {

			uint64_t subject = showing == view::PSEUDOCODE ? now->function : now->cursor_address;
			uint64_t start = db->functions [ static_cast < size_t > ( db->function_at ( subject ) ) ].start;
			int32_t slot = open_document ( view::CALLS, focused_pane, start );

			if ( slot >= 0 ) {

				documents [ slot ].state.function = start;
				documents [ slot ].state.cursor_address = start;

			}

			break;

		}

		case command::DEBUG_RUN:
		case command::DEBUG_STEP_INTO:
		case command::DEBUG_STEP_OVER: {

			if ( debugger::active ( ) ) {

				if ( debug_state.state != debugger::status::PAUSED )
					break;

				debugger::send ( action == command::DEBUG_RUN ? debugger::order::CONTINUE : ( action == command::DEBUG_STEP_INTO ? debugger::order::STEP_INTO : debugger::order::STEP_OVER ) );

				break;

			}

			if ( !debuggable ( ) ) {

				log ( log_kind::WARN, platform_debug_note );

				break;

			}

			start_debugging ( false );

			break;

		}

		case command::DEBUG_ATTACH:
		case command::DEBUG_HARDWARE:
		case command::DEBUG_COMMAND_LINE:
		case command::LOAD_RAW:
			open_prompt ( action, now->cursor_address );
			break;

		case command::UNDO_HISTORY:
			open_history ( );
			break;

		case command::DEBUG_DETACH:
			debugger::send ( debugger::order::DETACH );
			log ( log_kind::INFO, L"Detaching. The process keeps running." );
			break;

		case command::DEBUG_STEP_OUT:
			debugger::send ( debugger::order::STEP_OUT );
			break;

		case command::DEBUG_RUN_TO:
			debugger::run_to ( now->cursor_address - file.base );
			break;

		case command::DEBUG_PAUSE:
			debugger::send ( debugger::order::PAUSE );
			break;

		case command::DEBUG_STOP:
			debugger::send ( debugger::order::STOP );
			log ( log_kind::INFO, L"Stopping the debuggee." );
			break;

		case command::DEBUG_BREAKPOINT:
			toggle_breakpoint ( now->cursor_address );
			break;

		case command::TOGGLE_BROWSER:
			browser_open = !browser_open;
			break;

		case command::TOGGLE_INSPECTOR:

			if ( browser_open && browsing == panel::INSPECTOR )
				browser_open = false;
			else {

				browsing = panel::INSPECTOR;
				browser_open = true;

			}

			break;

		case command::TOGGLE_OUTPUT:
			output_open = !output_open;
			break;

		case command::RESET_LAYOUT:
			reset_layout ( );
			break;

		case command::THEME:
			set_theme ( !light );
			break;

		case command::FOLLOW: {

			if ( !db || !analysis_applied )
				break;

			x86::instruction ins;
			uint64_t target = 0;

			if ( showing == view::CALLS ) {

				uint64_t address = now->cursor_address;
				pane& item = panes [ focused_pane ];

				for ( int32_t i = 0; i < item.count; i++ ) {

					if ( documents [ item.tabs [ i ] ].kind == view::LISTING ) {

						focus_document ( focused_pane, i );
						go ( address, true );

						return;

					}

				}

				open_document ( view::LISTING, focused_pane, address );

				break;

			}

			if ( showing == view::LISTING ) {

				row_line line;

				compose_row ( now->cursor_row, listing_cols, line );

				int32_t hit = line.run_at ( now->caret_col );

				if ( hit < 0 && now->caret_col > 0 )
					hit = line.run_at ( now->caret_col - 1 );

				if ( hit >= 0 && line.runs [ hit ].target && line.runs [ hit ].target != line.address ) {

					go ( line.runs [ hit ].target, true );

					break;

				}

			}

			if ( db->is_start ( now->cursor_address ) && db->decode ( now->cursor_address, ins ) ) {

				if ( ins.direct ( ) )
					target = ins.target ( );
				else if ( !ins.memory_target ( target ) ) {

					for ( int32_t i = 0; i < ins.count; i++ ) {

						if ( ins.operands [ i ].type == x86::kind::IMM && file.section_at ( static_cast < uint64_t > ( ins.operands [ i ].value ) ) > 0 )
							target = static_cast < uint64_t > ( ins.operands [ i ].value );

					}

				}

			}

			if ( target && file.section_at ( target ) >= 0 )
				go ( target, true );

			break;

		}

		case command::STRUCT_FROM_VAR: {

			wchar_t key [ 64 ];
			wchar_t shown [ 64 ];

			if ( showing != view::PSEUDOCODE || !code_variable ( key, shown ) ) {

				log ( log_kind::WARN, L"Put the caret on a pointer variable in the C view, then press S." );

				break;

			}

			open_code_prompt ( command::SET_TYPE, 6, key, base::writer ( ).add ( shown ).add ( L"_t" ).text ( ) );
			prompt_from_var = true;
			prompt_shown.set ( shown );

			break;

		}

		case command::SET_TYPE: {

			int32_t field_struct = -1;
			int32_t field_offset = 0;

			if ( showing == view::PSEUDOCODE && code_field ( field_struct, field_offset ) ) {

				for ( const user_field& item : structs [ static_cast < size_t > ( field_struct ) ].fields ) {

					if ( item.offset == field_offset )
						open_struct_prompt ( 5, field_struct, field_offset, item.type.get ( ) );

				}

				break;

			}

			if ( showing != view::PSEUDOCODE ) {

				log ( log_kind::WARN, L"Types are set from the C view. Press F5 first." );

				break;

			}

			wchar_t key [ 64 ];
			wchar_t shown [ 64 ];

			if ( code_variable ( key, shown ) ) {

				const local_entry* found = local_for ( now->function, key );
				const decompiler::result* code = pseudocode_for ( now->function );
				wchar_t fill [ 128 ] = { };

				if ( found && !found->type.empty ( ) ) {

					int32_t k = 0;

					for ( const wchar_t* at = found->type.get ( ); *at && k < 120; at++ )
						fill [ k++ ] = *at;

					fill [ k ] = 0;

				} else if ( code ) {

					int32_t name_length = 0;

					while ( shown [ name_length ] )
						name_length++;

					for ( int32_t i = 0; i < code->lines.count ( ) && !fill [ 0 ]; i++ ) {

						const decompiler::line& item = code->lines [ static_cast < size_t > ( i ) ];
						const wchar_t* text = code->text.data ( ) + item.text;

						for ( int32_t at = 1; at + name_length <= item.length && !fill [ 0 ]; at++ ) {

							wchar_t after = at + name_length < item.length ? text [ at + name_length ] : 0;
							bool match = text [ at - 1 ] == L' ' && ( after == L';' || after == L',' || after == L')' );

							for ( int32_t k = 0; match && k < name_length; k++ )
								match = text [ at + k ] == shown [ k ];

							if ( !match )
								continue;

							int32_t begin = at - 1;

							while ( begin > 0 && text [ begin - 1 ] != L'(' && text [ begin - 1 ] != L',' )
								begin--;

							while ( begin < at - 1 && text [ begin ] == L' ' )
								begin++;

							int32_t k = 0;

							for ( int32_t c = begin; c < at - 1 && k < 120; c++ )
								fill [ k++ ] = text [ c ];

							fill [ k ] = 0;

						}

					}

				}

				open_code_prompt ( command::SET_TYPE, 2, key, fill );

				break;

			}

			const decompiler::result* code = pseudocode_for ( now->function );
			wchar_t fill [ 256 ] = { };
			const wchar_t* declared = prototype_for ( now->function );

			if ( declared ) {

				int32_t k = 0;

				for ( ; declared [ k ] && k < 250; k++ )
					fill [ k ] = declared [ k ];

				fill [ k ] = 0;

			} else if ( code ) {

				for ( const decompiler::line& item : code->lines ) {

					if ( item.address != now->function || item.indent != 0 )
						continue;

					int32_t k = 0;

					for ( ; k < item.length && k < 250; k++ )
						fill [ k ] = code->text [ static_cast < size_t > ( item.text + k ) ];

					fill [ k ] = 0;

					break;

				}

			}

			open_code_prompt ( command::SET_TYPE, 3, L"", fill );

			break;

		}

		case command::RENAME:
		case command::COMMENT: {

			uint64_t address = now->cursor_address;

			if ( action == command::RENAME && showing == view::PSEUDOCODE ) {

				wchar_t key [ 64 ];
				wchar_t shown [ 64 ];
				int32_t field_struct = -1;
				int32_t field_offset = 0;

				if ( code_field ( field_struct, field_offset ) ) {

					for ( const user_field& item : structs [ static_cast < size_t > ( field_struct ) ].fields ) {

						if ( item.offset == field_offset )
							open_struct_prompt ( 4, field_struct, field_offset, item.name.get ( ) );

					}

					break;

				}

				if ( code_variable ( key, shown ) ) {

					open_code_prompt ( command::RENAME, 1, key, shown );

					break;

				}

				uint64_t target = reference_subject ( );

				if ( db && db->function_starting ( target ) >= 0 )
					address = target;
				else
					address = now->function;

			}

			if ( action == command::RENAME && db && analysis_applied ) {

				int32_t owner = db->function_at ( address );

				if ( owner >= 0 && !db->is_label ( address ) )
					address = db->functions [ static_cast < size_t > ( owner ) ].start;

			}

			open_prompt ( action, address );

			break;

		}

		case command::NUMBER_RADIX:
		case command::NUMBER_CHAR:
		case command::NUMBER_BINARY:
		case command::NUMBER_FLOAT:
		case command::NUMBER_RESET: {

			if ( showing == view::PSEUDOCODE || code_hover_line >= 0 ) {

				uint64_t key = 0;
				int64_t number = 0;
				bool hex_now = false;

				if ( !code_number ( key, number, hex_now ) ) {

					log ( log_kind::WARN, L"Put the caret on a number in the C view first." );

					break;

				}

				const wchar_t* current = user_text ( code_numbers, key );
				wchar_t first = current ? current [ 0 ] : 0;
				const wchar_t* form = L"";

				wchar_t probe [ 40 ];

				if ( action == command::NUMBER_RADIX )
					form = hex_now ? L"d" : L"h";
				else if ( action == command::NUMBER_CHAR ) {

					if ( first != L'c' && !decompiler::char_literal ( number, probe, 40 ) ) {

						log ( log_kind::WARN, L"This number can't be written as a character constant." );

						break;

					}

					form = first == L'c' ? L"" : L"c";

				} else if ( action == command::NUMBER_BINARY )
					form = first == L'b' ? L"" : L"b";
				else if ( action == command::NUMBER_FLOAT ) {

					log ( log_kind::WARN, L"The float form is only for the disassembly." );

					break;

				}

				remember_undo ( );
				set_user_text ( code_numbers, key, form );
				names_revision++;
				changed ( );

				break;

			}

			uint64_t address = db->instruction_at ( now->cursor_address );
			x86::instruction ins;
			uint8_t size = 0;

			if ( db->decode ( address, ins ) ) {

				for ( int32_t i = 0; i < ins.count; i++ ) {

					if ( ins.operands [ i ].type == x86::kind::IMM )
						size = ins.operands [ i ].size;

				}

			}

			if ( !size ) {

				log ( log_kind::WARN, L"This instruction has no immediate to reformat." );

				break;

			}

			const wchar_t* current = user_text ( number_forms, address );
			wchar_t first = current ? current [ 0 ] : 0;
			const wchar_t* form = L"";

			if ( action == command::NUMBER_RADIX )
				form = first == L'd' ? L"hex" : L"dec";
			else if ( action == command::NUMBER_CHAR )
				form = first == L'c' ? L"" : L"char";
			else if ( action == command::NUMBER_BINARY )
				form = first == L'b' ? L"" : L"bin";
			else if ( action == command::NUMBER_FLOAT ) {

				if ( size != 4 && size != 8 ) {

					log ( log_kind::WARN, L"Only 4 and 8 byte immediates can be shown as float." );

					break;

				}

				form = first == L'f' ? L"" : L"float";

			}

			remember_undo ( );
			set_user_text ( number_forms, address, form );
			changed ( );

			break;

		}

		case command::BOOKMARK:

			remember_undo ( );

			if ( user_text ( bookmarks, now->cursor_address ) ) {

				set_user_text ( bookmarks, now->cursor_address, L"" );
				log ( log_kind::INFO, L"Bookmark removed." );

			} else {

				wchar_t name [ 160 ];

				if ( !symbol_name ( now->cursor_address, true, name, 160 ) ) {

					base::writer fallback;

					fallback.hex ( now->cursor_address );

					for ( int32_t i = 0; i <= fallback.size ( ) && i < 160; i++ )
						name [ i ] = fallback.text ( ) [ i ];

				}

				set_user_text ( bookmarks, now->cursor_address, name );
				log ( log_kind::GOOD, base::writer ( ).add ( L"Bookmarked " ).add ( name ).text ( ) );

			}

			changed ( );

			break;

		case command::MAKE_SIGNATURE:
			make_signature ( now->cursor_address );
			break;

		case command::FIND_SIGNATURE:
			open_prompt ( action, now->cursor_address );
			break;

		case command::COPY_FUNCTION: {

			int32_t owner = db->function_at ( now->cursor_address );

			if ( owner < 0 )
				break;

			const decompiler::result* code = pseudocode_for ( db->functions [ static_cast < size_t > ( owner ) ].start );

			if ( !code || !code->ok )
				break;

			base::list < wchar_t > text;

			for ( const decompiler::line& item : code->lines ) {

				for ( int32_t i = 0; i < item.indent * metric::code_indent; i++ )
					text.push ( L' ' );

				for ( int32_t i = 0; i < item.length; i++ )
					text.push ( code->text [ static_cast < size_t > ( item.text + i ) ] );

				text.push ( L'\r' );
				text.push ( L'\n' );

			}

			text.push ( 0 );
			copy_text ( text.data ( ) );
			log ( log_kind::INFO, base::writer ( ).add ( L"Copied " ).number ( code->lines.count ( ) ).add ( L" lines of C." ).text ( ) );

			break;

		}

		case command::SHORTCUTS:
			keys_open = true;
			keys_filter = field ( );
			keys_scroll = scroller ( );
			focus_field ( make_id ( "keys_filter" ), keys_filter, true );
			break;

		case command::ABOUT:
			about_open = true;
			break;

		default:
			break;

	}

}

void ui::app::run_command_line ( ) {

	wchar_t line [ 256 ];
	int32_t length = command_field.length;

	for ( int32_t i = 0; i <= length; i++ )
		line [ i ] = command_field.text [ i ];

	command_field = field ( );

	if ( !length )
		return;

	log ( log_kind::INFO, base::writer ( ).add ( L"> " ).add ( line ).text ( ) );

	wchar_t* word = line;
	wchar_t* rest = line;

	while ( *rest && *rest != L' ' )
		rest++;

	if ( *rest ) {

		*rest = 0;
		rest++;

		while ( *rest == L' ' )
			rest++;

	}

	uint64_t address = 0;

	if ( base::same_text ( word, L"help" ) )
		log ( log_kind::INFO, L"Commands: run <file.psc>, psc <script>, go <address|name>, entry, back, forward, section <name>, view <asm|c|hex|headers|calls>, find <pattern>, search <text|#value|c:text>, functions where <calls X|calledby X|refs text|name X|size > N|callers > N|thunk|leaf|named|noted> [and ...], asm <instruction>, patch <hex bytes>, revert, xor <key|auto>, sig, rename <name>, comment <text>, split, theme <light|dark>, open, close, clear" );
	else if ( base::same_text ( word, L"clear" ) )
		output.clear ( );
	else if ( base::same_text ( word, L"run" ) ) {

		if ( rest [ 0 ] == L'"' ) {

			rest++;

			for ( wchar_t* c = rest; *c; c++ ) {

				if ( *c == L'"' )
					*c = 0;

			}

		}

		if ( rest [ 0 ] )
			run_script_file ( rest, nullptr );
		else
			run ( command::RUN_SCRIPT );

	} else if ( base::same_text ( word, L"psc" ) ) {

		if ( rest [ 0 ] ) {

			script_echo = true;
			run_script_text ( rest, L"command line", nullptr );
			script_echo = false;

		} else
			log ( log_kind::WARN, L"Type Plumb Script after psc, like  psc print(hex(here()))" );

	}
	else if ( base::same_text ( word, L"open" ) )
		run ( command::OPEN );
	else if ( base::same_text ( word, L"raw" ) && file.loaded ( ) ) {

		if ( rest [ 0 ] )
			load_raw ( rest );
		else
			run ( command::LOAD_RAW );

	}
	else if ( base::same_text ( word, L"close" ) )
		run ( command::CLOSE );
	else if ( base::same_text ( word, L"entry" ) )
		run ( command::GO_ENTRY );
	else if ( base::same_text ( word, L"back" ) )
		run ( command::BACK );
	else if ( base::same_text ( word, L"forward" ) )
		run ( command::FORWARD );
	else if ( base::same_text ( word, L"split" ) )
		run ( command::SPLIT );
	else if ( base::same_text ( word, L"sig" ) )
		run ( command::MAKE_SIGNATURE );
	else if ( base::same_text ( word, L"find" ) && file.loaded ( ) )
		find_signature ( rest );
	else if ( base::same_text ( word, L"search" ) && enabled ( command::SEARCH_ALL ) )
		search_everything ( rest );
	else if ( base::same_text ( word, L"functions" ) && file.loaded ( ) )
		run_query ( rest );
	else if ( base::same_text ( word, L"compare" ) && file.loaded ( ) )
		compare_with ( rest );
	else if ( base::same_text ( word, L"pointers" ) && file.loaded ( ) )
		pointers_command ( rest );
	else if ( base::same_text ( word, L"trace" ) )
		trace_command ( rest );
	else if ( base::same_text ( word, L"call" ) && file.loaded ( ) )
		call_command ( rest );
	else if ( base::same_text ( word, L"plugin" ) )
		plugin_text_command ( rest );
	else if ( plugin_script ( word, rest ) )
		pending = base::max ( pending, 2 );
	else if ( base::same_text ( word, L"patches" ) && file.loaded ( ) )
		patch_command ( rest );
	else if ( base::same_text ( word, L"emulate" ) && file.loaded ( ) )
		emulate_function ( now->cursor_address, rest, nullptr );
	else if ( base::same_text ( word, L"asm" ) && enabled ( command::ASSEMBLE ) ) {

		remember_undo ( );
		assemble_at ( patch_target ( ), rest );

	} else if ( base::same_text ( word, L"patch" ) && enabled ( command::PATCH_BYTES ) ) {

		remember_undo ( );
		patch_text ( patch_target ( ), rest );

	} else if ( base::same_text ( word, L"revert" ) && enabled ( command::REVERT_PATCH ) )
		revert_patch ( patch_target ( ) );
	else if ( base::same_text ( word, L"xor" ) && enabled ( command::XOR_DECODE ) ) {

		remember_undo ( );
		xor_decode ( patch_target ( ), rest );

	}
	else if ( ( base::same_text ( word, L"rename" ) || base::same_text ( word, L"comment" ) ) && file.loaded ( ) ) {

		bool rename = base::same_text ( word, L"rename" );
		uint64_t target = now->cursor_address;

		if ( rename && db && analysis_applied && db->function_at ( target ) >= 0 && !db->is_label ( target ) )
			target = db->functions [ static_cast < size_t > ( db->function_at ( target ) ) ].start;

		set_user_text ( rename ? renamed : comments, target, rest );
		names_revision++;
		changed ( );

	} else if ( base::same_text ( word, L"theme" ) )
		set_theme ( base::same_text ( rest, L"light" ) || ( !rest [ 0 ] && !light ) );
	else if ( base::same_text ( word, L"view" ) ) {

		if ( base::same_text ( rest, L"hex" ) )
			run ( command::VIEW_HEX );
		else if ( base::same_text ( rest, L"headers" ) )
			run ( command::VIEW_HEADERS );
		else if ( base::same_text ( rest, L"c" ) || base::same_text ( rest, L"pseudocode" ) )
			run ( command::VIEW_PSEUDOCODE );
		else if ( base::same_text ( rest, L"calls" ) )
			run ( command::VIEW_CALLS );
		else
			run ( command::VIEW_LISTING );

	} else if ( ( base::same_text ( word, L"go" ) || base::same_text ( word, L"section" ) ) && file.loaded ( ) ) {

		if ( parse_address ( rest, address ) )
			go ( address, true );
		else
			log ( log_kind::FAIL, base::writer ( ).add ( L"Nothing called \"" ).add ( rest ).add ( L"\" in this image." ).text ( ) );

	} else if ( file.loaded ( ) && parse_address ( word, address ) )
		go ( address, true );
	else
		log ( log_kind::FAIL, base::writer ( ).add ( L"Unknown command \"" ).add ( word ).add ( L"\". Type help for the list." ).text ( ) );

}