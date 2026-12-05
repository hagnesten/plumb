#include "ui/tools/wire/actions/actions.h"
#include "ui/views/debugger/debugger.h"
#include "ui/tools/analysis/sources/sources.h"
#include "debugger/wire/queue/queue.h"
#include "debugger/wire/replay/replay.h"
#include "debugger/control/session/session.h"
#include "wire/decode/guess/guess.h"
#include "wire/schema/descriptors/descriptors.h"
#include "wire/capture/store/store.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "platform/keys/keys.h"

bool ui::wire_token_match ( const wire::packet& item, wire::format kind, const wchar_t* token, int32_t length ) {

	wchar_t word [ 128 ];
	int32_t size = length < 127 ? length : 127;

	for ( int32_t i = 0; i < size; i++ )
		word [ i ] = base::fold_case ( token [ i ] );

	word [ size ] = 0;

	if ( base::same_text ( word, L"in" ) )
		return !item.outgoing;

	if ( base::same_text ( word, L"out" ) )
		return item.outgoing;

	if ( base::same_text ( word, L"replayed" ) )
		return item.replayed;

	if ( base::starts_with ( word, size, L"size>" ) || base::starts_with ( word, size, L"size<" ) ) {

		int64_t limit = 0;

		if ( !base::parse_integer ( word + 5, limit ) )
			return false;

		return word [ 4 ] == L'>' ? item.bytes.count ( ) > limit : item.bytes.count ( ) < limit;

	}

	if ( base::starts_with ( word, size, L"socket:" ) ) {

		base::writer hex;

		hex.hex ( item.socket );

		for ( int32_t i = 0; hex.text ( ) [ i ] || word [ 7 + i ]; i++ ) {

			if ( base::fold_case ( hex.text ( ) [ i ] ) != word [ 7 + i ] )
				return false;

		}

		return true;

	}

	if ( base::compare_folded ( word, wire::api_name ( item.call ) ) == 0 || base::compare_folded ( word, wire::format_name ( kind ) ) == 0 )
		return true;

	int32_t count = item.bytes.count ( );

	for ( int32_t start = 0; start + size <= count; start++ ) {

		int32_t k = 0;

		while ( k < size && base::fold_case ( static_cast < wchar_t > ( item.bytes [ static_cast < size_t > ( start + k ) ] ) ) == word [ k ] )
			k++;

		if ( k == size )
			return true;

	}

	return false;

}

bool ui::app::wire_matches ( int32_t index, const wchar_t* filter ) {

	const wire::packet& item = wire_session.packets [ static_cast < size_t > ( index ) ];
	wire::format kind = index < wire_kinds.count ( ) ? static_cast < wire::format > ( wire_kinds [ static_cast < size_t > ( index ) ] ) : wire::format::RAW;
	const wchar_t* at = filter;

	while ( *at ) {

		while ( *at == L' ' )
			at++;

		const wchar_t* start = at;

		while ( *at && *at != L' ' )
			at++;

		if ( at > start && !wire_token_match ( item, kind, start, static_cast < int32_t > ( at - start ) ) )
			return false;

	}

	return true;

}

void ui::app::wire_refilter ( ) {

	if ( wire_shown_packets == wire_session.packets.count ( ) && wire_shown_filter == wire_filter.revision && wire_shown_other == ( wire_comparing ? wire_pairs.count ( ) : -1 ) )
		return;

	wchar_t filter [ 257 ];

	base::copy_text ( wire_filter.text, filter, base::min ( wire_filter.length + 1, 257 ) );
	filter [ wire_filter.length ] = 0;
	wire_shown.clear ( );

	if ( wire_comparing ) {

		for ( int32_t i = 0; i < wire_pairs.count ( ); i++ ) {

			int32_t left = wire_pairs [ static_cast < size_t > ( i ) ].left;

			if ( left < 0 || !filter [ 0 ] || wire_matches ( left, filter ) )
				wire_shown.push ( i );

		}

	} else {

		for ( int32_t i = 0; i < wire_session.packets.count ( ); i++ ) {

			if ( !filter [ 0 ] || wire_matches ( i, filter ) )
				wire_shown.push ( i );

		}

	}

	wire_shown_packets = wire_session.packets.count ( );
	wire_shown_filter = wire_filter.revision;
	wire_shown_other = wire_comparing ? wire_pairs.count ( ) : -1;

}

void ui::app::wire_add ( wire::packet& item ) {

	wire::decode_options options;
	wire::decoded tree;

	options.schema = wire_schema.files.empty ( ) ? nullptr : &wire_schema;
	wire::decode_any ( item.bytes.data ( ), item.bytes.count ( ), options, tree );
	wire_kinds.push ( static_cast < uint8_t > ( tree.kind ) );

	while ( item.places.count ( ) < item.depth )
		item.places.emplace ( );

	while ( item.sources.count ( ) < item.depth )
		item.sources.emplace ( );

	for ( int32_t i = 0; i < item.depth; i++ ) {

		if ( item.places [ static_cast < size_t > ( i ) ].empty ( ) ) {

			base::writer place;
			uint64_t pc = item.stack [ i ];
			uint64_t span = file.loaded ( ) ? file.high ( ) - file.base : 0;
			int32_t owner = db && debug_state.image_base && pc >= debug_state.image_base && pc - debug_state.image_base < span ? db->function_at ( pc - debug_state.image_base + file.base ) : -1;

			if ( owner >= 0 ) {

				wchar_t name [ 200 ];
				uint64_t start = db->functions [ static_cast < size_t > ( owner ) ].start;

				function_name ( owner, name, 200 );
				place.add ( file.name.get ( ) ).add ( L"!" ).add ( name ).add ( L"+" ).hex ( pc - debug_state.image_base + file.base - start );

			} else
				describe_pointer ( pc, place );
			item.places [ static_cast < size_t > ( i ) ].set ( place.text ( ) );

		}

		source_spot spot;

		if ( item.sources [ static_cast < size_t > ( i ) ].empty ( ) && locate_source ( item.stack [ i ] - 1, spot ) && spot.found ) {

			base::writer where;

			where.add ( path_leaf ( spot.file.get ( ) ) ).add ( L":" ).number ( spot.line );
			item.sources [ static_cast < size_t > ( i ) ].set ( where.text ( ) );

		}

	}
	wire_session.packets.push ( base::move ( item ) );

}

void ui::app::wire_tick ( ) {

	if ( !wire_on )
		return;

	base::list < wire::packet > fresh;

	if ( !debugger::take_packets ( fresh ) )
		return;

	for ( wire::packet& item : fresh )
		wire_add ( item );

	if ( wire_comparing ) {

		wire::align_captures ( wire_session, wire_other, wire_pairs );
		wire_shown_other = -1;

	}

	if ( view_shown ( view::WIRE ) )
		pending = base::max ( pending, 2 );

}

void ui::app::wire_toggle ( ) {

	wire_on = !wire_on;

	if ( wire_on && !wire_schema_scanned && file.loaded ( ) ) {

		wire_schema_scanned = true;
		wire::find_descriptors ( file.data, file.size, wire_schema );

	}

	base::list < debugger::wire_extra > extras;
	static const wchar_t* const names [ 2 ] = { L"SSL_write", L"SSL_read" };

	for ( int32_t i = 0; i < 2 && file.loaded ( ); i++ ) {

		uint64_t address = 0;

		if ( parse_address ( names [ i ], address ) && address >= file.base && address < file.high ( ) ) {

			debugger::wire_extra& made = extras.emplace ( );

			made.rva = address - file.base;
			made.call = i ? wire::api::SSL_READ : wire::api::SSL_WRITE;

		}

	}

	debugger::set_wire ( wire_on, extras.data ( ), extras.count ( ) );

	base::writer line;

	if ( wire_on ) {

		line.add ( debugger::active ( ) ? L"Capturing from the process under the debugger." : L"Capture is on. Start or attach the debugger (F9) to see packets." );

		if ( !wire_schema.files.empty ( ) )
			line.add ( L" Found " ).number ( wire_schema.messages.count ( ) ).add ( L" protobuf messages in this file." );

	} else
		line.add ( L"Capture is off." );

	wire_status.set ( line.text ( ) );

}

void ui::app::wire_clear ( ) {

	wire_session.packets.clear ( );
	wire_kinds.clear ( );
	wire_pairs.clear ( );
	wire_comparing = false;
	wire_pick = -1;
	wire_node = -1;
	wire_frame = -1;
	wire_tree_packet = -1;
	wire_edit_packet = -1;
	wire_cursor = -1;
	wire_shown_packets = -1;
	wire_status.set ( L"Cleared." );

}

void ui::app::wire_path ( const wchar_t* suffix, base::writer& out ) {

	base::writer path;

	project_beside ( path );

	int32_t cut = path.size ( );

	while ( cut > 0 && path.text ( ) [ cut - 1 ] != L'.' )
		cut--;

	out.clear ( );

	for ( int32_t i = 0; i < ( cut > 0 ? cut - 1 : path.size ( ) ); i++ )
		out.add ( path.text ( ) [ i ] );

	out.add ( suffix );

}

void ui::app::wire_save ( ) {

	base::writer path;

	wire_path ( L".wire", path );
	wire_session.name.set ( file.name.get ( ) );

	if ( wire::save_capture ( wire_session, path.text ( ) ) )
		wire_status.set ( base::writer ( ).add ( L"Saved " ).number ( wire_session.packets.count ( ) ).add ( L" packets to " ).add ( path.text ( ) ).text ( ) );
	else
		wire_status.set ( L"Could not save the capture." );

}

void ui::app::wire_compare ( ) {

	if ( wire_comparing ) {

		wire_comparing = false;
		wire_pairs.clear ( );
		wire_shown_packets = -1;
		wire_status.set ( L"Back to the live capture." );

		return;

	}

	base::writer path;

	wire_path ( L".wire", path );

	if ( !wire::load_capture ( path.text ( ), wire_other ) ) {

		wire_status.set ( L"Save a capture first. Compare lines up this capture with the saved one." );

		return;

	}

	wire::align_captures ( wire_session, wire_other, wire_pairs );
	wire_comparing = true;
	wire_shown_packets = -1;

	int32_t changed = 0;
	int32_t lonely = 0;

	for ( const wire::packet_pair& pair : wire_pairs ) {

		if ( pair.left >= 0 && pair.right >= 0 && pair.changed )
			changed++;
		else if ( pair.left < 0 || pair.right < 0 )
			lonely++;

	}

	wire_status.set ( base::writer ( ).add ( L"Compared with the saved capture: " ).number ( changed ).add ( changed == 1 ? L" packet changed, " : L" packets changed, " ).number ( lonely ).add ( L" only on one side." ).text ( ) );

}

void ui::app::wire_export ( bool json ) {

	base::writer path;
	base::list < char > out;

	wire_path ( json ? L"_wire.json" : L"_wire.txt", path );

	if ( json )
		wire::export_json ( wire_session, out );
	else
		wire::export_text ( wire_session, out );

	files::write_later ( path.text ( ), out.data ( ), out.count ( ) );
	wire_status.set ( base::writer ( ).add ( L"Exported to " ).add ( path.text ( ) ).text ( ) );

}

const wire::packet* ui::app::wire_picked ( ) {

	if ( wire_pick < 0 || wire_pick >= wire_session.packets.count ( ) )
		return nullptr;

	return &wire_session.packets [ static_cast < size_t > ( wire_pick ) ];

}

int32_t ui::app::wire_pair_of ( int32_t index ) {

	for ( const wire::packet_pair& pair : wire_pairs ) {

		if ( pair.left == index )
			return pair.right;

	}

	return -1;

}

void ui::app::wire_resend ( bool edited ) {

	const wire::packet* item = wire_picked ( );

	if ( !item )
		return;

	const base::list < uint8_t >& bytes = edited && wire_edit_packet == wire_pick ? wire_edit : item->bytes;
	base::writer problem;
	bool sent = debugger::wire_replay ( item->socket, item->call, bytes.data ( ), bytes.count ( ), problem );

	if ( sent )
		wire_status.set ( base::writer ( ).add ( L"Resent " ).number ( bytes.count ( ) ).add ( L" bytes on socket 0x" ).hex ( item->socket ).add ( L". " ).add ( problem.text ( ) ).text ( ) );
	else
		wire_status.set ( problem.text ( ) );

}

void ui::app::wire_decode_pick ( ) {

	const wire::packet* item = wire_picked ( );
	int32_t forced = static_cast < int32_t > ( wire_forced );

	if ( !item ) {

		wire_tree.nodes.clear ( );
		wire_tree_packet = -1;

		return;

	}

	if ( wire_tree_packet == wire_pick && wire_tree_forced == forced )
		return;

	wire::decode_options options;

	options.schema = wire_schema.files.empty ( ) ? nullptr : &wire_schema;
	options.forced = wire_forced;
	wire::decode_any ( item->bytes.data ( ), item->bytes.count ( ), options, wire_tree );
	wire_tree_packet = wire_pick;
	wire_tree_forced = forced;
	wire_node = -1;
	wire_tree_scroll = scroller ( );

}

void ui::app::wire_jump ( uint64_t address ) {

	if ( debug_state.image_base && file.loaded ( ) ) {

		uint64_t span = file.high ( ) - file.base;

		if ( address >= debug_state.image_base && address - debug_state.image_base < span ) {

			go ( address - debug_state.image_base + file.base, true );

			return;

		}

	}

	if ( locate_source ( address - 1, debug_spot ) ) {

		debug_spot_pc = 0;
		dbg_tab = debug_source_tab;
		show_view ( view::DEBUGGER, now ? now->cursor_address : 0 );

		return;

	}

	wire_status.set ( L"That frame is in a module that is not open here." );

}

bool ui::app::wire_key ( uint32_t code ) {

	const wire::packet* item = wire_picked ( );

	if ( !item )
		return false;

	if ( wire_cursor >= 0 ) {

		if ( wire_edit_packet != wire_pick ) {

			wire_edit = item->bytes;
			wire_edit_packet = wire_pick;

		}

		int32_t digit = code >= '0' && code <= '9' ? static_cast < int32_t > ( code - '0' ) : ( code >= 'A' && code <= 'F' ? static_cast < int32_t > ( code - 'A' + 10 ) : -1 );

		if ( digit >= 0 && wire_cursor < wire_edit.count ( ) ) {

			uint8_t& b = wire_edit [ static_cast < size_t > ( wire_cursor ) ];

			b = wire_low_nibble ? static_cast < uint8_t > ( ( b & 0xF0 ) | digit ) : static_cast < uint8_t > ( ( b & 0x0F ) | ( digit << 4 ) );

			if ( wire_low_nibble && wire_cursor + 1 < wire_edit.count ( ) )
				wire_cursor++;

			wire_low_nibble = !wire_low_nibble;

			return true;

		}

		if ( code == keys::LEFT && wire_cursor > 0 ) {

			wire_cursor--;
			wire_low_nibble = false;

			return true;

		}

		if ( code == keys::RIGHT && wire_cursor + 1 < wire_edit.count ( ) ) {

			wire_cursor++;
			wire_low_nibble = false;

			return true;

		}

		if ( code == keys::ESCAPE ) {

			wire_cursor = -1;

			return true;

		}

	}

	int32_t place = -1;

	for ( int32_t i = 0; i < wire_shown.count ( ); i++ ) {

		int32_t index = wire_comparing ? wire_pairs [ static_cast < size_t > ( wire_shown [ static_cast < size_t > ( i ) ] ) ].left : wire_shown [ static_cast < size_t > ( i ) ];

		if ( index == wire_pick )
			place = i;

	}

	if ( ( code == keys::DOWN || code == keys::UP ) && place >= 0 ) {

		int32_t next = place + ( code == keys::DOWN ? 1 : -1 );

		while ( next >= 0 && next < wire_shown.count ( ) ) {

			int32_t index = wire_comparing ? wire_pairs [ static_cast < size_t > ( wire_shown [ static_cast < size_t > ( next ) ] ) ].left : wire_shown [ static_cast < size_t > ( next ) ];

			if ( index >= 0 ) {

				wire_pick = index;
				wire_cursor = -1;

				return true;

			}

			next += code == keys::DOWN ? 1 : -1;

		}

	}

	return false;

}