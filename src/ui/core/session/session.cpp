#include "ui/core/session/session.h"
#include "ui/core/app/app.h"
#include "ui/style/icons/icons.h"
#include "base/files/files.h"
#include "base/sort/sort.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"
#include "loader/symbols/symbols.h"
#include "decompiler/typebank/bank/bank.h"
#include "analysis/calls/calls.h"
#include "loader/crash/pdb/pdb.h"
#include "loader/crash/unwind/walk/walk.h"
#include "loader/idb/header/header.h"
#include "loader/firmware/images/images.h"
#include "base/utf8/utf8.h"
#include "platform/files/files.h"
#include "platform/threads/threads.h"
#include "platform/desktop/desktop.h"

void ui::app::refresh_filter ( panel which ) {

	int32_t slot = static_cast < int32_t > ( which );
	base::list < int32_t >& list = shown [ slot ];
	const wchar_t* needle = filters [ slot ].text;
	wchar_t buffer [ 200 ];

	list.clear ( );
	filter_seen [ slot ] = filters [ slot ].revision;
	browser_pick [ slot ] = -1;

	if ( !file.loaded ( ) )
		return;

	switch ( which ) {

		case panel::FUNCTIONS:

			if ( db && analysis_applied && !db->functions.empty ( ) ) {

				for ( int32_t i = 0; i < db->functions.count ( ); i++ ) {

					if ( needle [ 0 ] ) {

						function_name ( i, buffer, 200 );

						if ( !base::contains_folded ( buffer, needle ) )
							continue;

					}

					list.push ( i );

				}

			} else {

				for ( int32_t i = 0; i < file.functions.count ( ); i++ ) {

					if ( base::contains_folded ( file.functions [ static_cast < size_t > ( i ) ].name.get ( ), needle ) )
						list.push ( i );

				}

			}

			break;

		case panel::IMPORTS:

			for ( int32_t m = 0; m < file.modules.count ( ); m++ ) {

				const loader::module& owner = file.modules [ static_cast < size_t > ( m ) ];
				bool header = false;
				bool module_match = base::contains_folded ( owner.name.get ( ), needle );

				for ( int32_t i = owner.first; i < owner.first + owner.count; i++ ) {

					const loader::import& item = file.imports [ static_cast < size_t > ( i ) ];

					if ( !module_match && !base::contains_folded ( item.name.get ( ), needle ) )
						continue;

					if ( !header ) {

						list.push ( -( m + 1 ) );
						header = true;

					}

					list.push ( i );

				}

				if ( !header && module_match )
					list.push ( -( m + 1 ) );

			}

			break;

		case panel::EXPORTS:

			for ( int32_t i = 0; i < file.exports.count ( ); i++ ) {

				if ( base::contains_folded ( file.exports [ static_cast < size_t > ( i ) ].name.get ( ), needle ) )
					list.push ( i );

			}

			break;

		case panel::STRINGS:

			for ( int32_t i = 0; i < file.strings.count ( ); i++ ) {

				if ( needle [ 0 ] ) {

					file.string_text ( file.strings [ static_cast < size_t > ( i ) ], buffer, 160 );

					if ( !base::contains_folded ( buffer, needle ) )
						continue;

				}

				list.push ( i );

			}

			break;

		case panel::SECTIONS:

			for ( int32_t i = 0; i < file.sections.count ( ); i++ ) {

				if ( base::contains_folded ( file.sections [ static_cast < size_t > ( i ) ].name, needle ) )
					list.push ( i );

			}

			break;

		case panel::CLASSES:

			if ( manifold_active ( ) ) {

				refresh_manifold ( needle );

				for ( int32_t i = 0; i < manifold.rows.count ( ); i++ )
					list.push ( i );

				break;

			}

			if ( !db || !analysis_applied )
				break;

			for ( int32_t i = 0; i < db->classes.count ( ); i++ ) {

				const analysis::class_info& item = db->classes [ static_cast < size_t > ( i ) ];

				if ( !base::contains_folded ( item.name.get ( ), needle ) )
					continue;

				list.push ( i * 8192 );

				if ( i != expanded_class )
					continue;

				for ( int32_t b = 0; b < item.base_count; b++ )
					list.push ( i * 8192 + 1 + b );

				for ( int32_t m = 0; m < item.methods && m < 4096; m++ )
					list.push ( i * 8192 + 1 + item.base_count + m );

			}

			break;

		case panel::STRUCTS:

			list.push ( -2 );

			for ( int32_t i = 0; i < structs.count ( ); i++ ) {

				const user_struct& item = structs [ static_cast < size_t > ( i ) ];

				if ( !base::contains_folded ( item.name.get ( ), needle ) )
					continue;

				list.push ( i * 4096 );

				if ( i != expanded_struct )
					continue;

				for ( int32_t f = 0; f < item.fields.count ( ) && f < 4000; f++ )
					list.push ( i * 4096 + 1 + f );

				list.push ( i * 4096 + 4095 );

			}

			for ( int32_t i = 0; i < enums.count ( ) && i < 0x1FFFF; i++ ) {

				const user_enum& item = enums [ static_cast < size_t > ( i ) ];

				if ( !base::contains_folded ( item.name.get ( ), needle ) )
					continue;

				list.push ( enum_rows + i * 4096 );

				if ( i != expanded_enum )
					continue;

				for ( int32_t m = 0; m < item.members.count ( ) && m < 4000; m++ )
					list.push ( enum_rows + i * 4096 + 1 + m );

			}

			for ( int32_t i = 0; i < local_types.count ( ) && i < 0x1FFFFFFF; i++ ) {

				if ( base::contains_folded ( local_types [ static_cast < size_t > ( i ) ].name.get ( ), needle ) || base::contains_folded ( local_types [ static_cast < size_t > ( i ) ].text.get ( ), needle ) )
					list.push ( type_rows + i );

			}

			break;

		case panel::REFERENCES:

			for ( int32_t i = 0; i < reference_list.count ( ); i++ ) {

				if ( needle [ 0 ] ) {

					uint64_t source = db ? db->ref_source ( reference_list [ static_cast < size_t > ( i ) ] ) : file.base + reference_list [ static_cast < size_t > ( i ) ].source;
					int32_t owner = db ? db->function_at ( source ) : -1;

					if ( owner < 0 )
						continue;

					function_name ( owner, buffer, 200 );

					if ( !base::contains_folded ( buffer, needle ) )
						continue;

				}

				list.push ( i );

			}

			break;

		case panel::SEARCH:

			for ( int32_t i = 0; i < search_hits.count ( ); i++ )
				list.push ( i );

			break;

		case panel::COMPARE: {

			static const wchar_t* const states [ 4 ] = { L"same", L"changed", L"only here", L"only there" };

			for ( int32_t i = 0; i < diff_rows.count ( ); i++ ) {

				const diff_row& item = diff_rows [ static_cast < size_t > ( i ) ];

				if ( needle [ 0 ] && !base::contains_folded ( states [ item.state ], needle ) ) {

					if ( item.here >= 0 )
						function_name ( item.here, buffer, 200 );
					else if ( other_db )
						other_name ( item.there, buffer, 200 );

					if ( !base::contains_folded ( buffer, needle ) )
						continue;

				}

				list.push ( i );

			}

			break;

		}

		case panel::NOTES: {

			const base::list < user_name >* sources [ 3 ] = { &notes, &bookmarks, &comments };

			notes_seen = annotation_revision;

			for ( int32_t kind = 0; kind < 3; kind++ ) {

				const base::list < user_name >& source = *sources [ kind ];

				for ( int32_t i = 0; i < source.count ( ) && i < 0x100000; i++ ) {

					const user_name& item = source [ static_cast < size_t > ( i ) ];

					if ( needle [ 0 ] && !base::contains_folded ( item.text.get ( ), needle ) ) {

						int32_t owner = db && analysis_applied ? db->function_at ( item.address ) : -1;

						if ( owner < 0 )
							continue;

						function_name ( owner, buffer, 200 );

						if ( !base::contains_folded ( buffer, needle ) )
							continue;

					}

					list.push ( kind * 0x100000 + i );

				}

			}

			break;

		}

		default:
			break;

	}

	sort_rows ( which );

}

void ui::app::sort_rows ( panel which ) {

	int32_t slot = static_cast < int32_t > ( which );
	int32_t column = sort_by [ slot ];
	base::list < int32_t >& list = shown [ slot ];

	if ( !column || list.count ( ) < 2 )
		return;

	bool analyzed = db && analysis_applied && !db->functions.empty ( );
	bool by_text = column == 1;
	base::list < uint64_t > numbers;
	base::list < base::text > texts;
	base::list < int32_t > order;
	wchar_t buffer [ 200 ];

	if ( which == panel::FUNCTIONS && !analyzed )
		return;

	if ( which != panel::FUNCTIONS && which != panel::EXPORTS && which != panel::STRINGS && which != panel::SECTIONS )
		return;

	order.resize ( list.size ( ) );

	if ( by_text )
		texts.resize ( list.size ( ) );
	else
		numbers.resize ( list.size ( ) );

	for ( int32_t i = 0; i < list.count ( ); i++ ) {

		int32_t value = list [ static_cast < size_t > ( i ) ];

		order [ static_cast < size_t > ( i ) ] = i;

		switch ( which ) {

			case panel::FUNCTIONS: {

				const analysis::function_info& info = db->functions [ static_cast < size_t > ( value ) ];

				if ( by_text ) {

					function_name ( value, buffer, 200 );
					texts [ static_cast < size_t > ( i ) ].set ( buffer );

				} else
					numbers [ static_cast < size_t > ( i ) ] = column == 2 ? info.start : info.end - info.start;

				break;

			}

			case panel::EXPORTS: {

				const loader::exported& item = file.exports [ static_cast < size_t > ( value ) ];

				if ( by_text )
					texts [ static_cast < size_t > ( i ) ].set ( item.name.get ( ) );
				else
					numbers [ static_cast < size_t > ( i ) ] = item.address;

				break;

			}

			case panel::STRINGS: {

				const loader::found_string& item = file.strings [ static_cast < size_t > ( value ) ];

				if ( by_text ) {

					file.string_text ( item, buffer, 160 );
					texts [ static_cast < size_t > ( i ) ].set ( buffer );

				} else
					numbers [ static_cast < size_t > ( i ) ] = item.offset;

				break;

			}

			default: {

				const loader::section& item = file.sections [ static_cast < size_t > ( value ) ];

				if ( by_text )
					texts [ static_cast < size_t > ( i ) ].set ( item.name );
				else
					numbers [ static_cast < size_t > ( i ) ] = column == 2 ? ( item.read ? 4u : 0u ) | ( item.write ? 2u : 0u ) | ( item.execute ? 1u : 0u ) : item.address;

				break;

			}

		}

	}

	bool down = sort_down [ slot ];

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		if ( by_text ) {

			int32_t compared = base::compare_folded ( texts [ static_cast < size_t > ( a ) ].get ( ), texts [ static_cast < size_t > ( b ) ].get ( ) );

			return down ? compared > 0 : compared < 0;

		}

		uint64_t x = numbers [ static_cast < size_t > ( a ) ];
		uint64_t y = numbers [ static_cast < size_t > ( b ) ];

		return down ? x > y : x < y;

	} );

	base::list < int32_t > sorted;

	sorted.resize ( list.size ( ) );

	for ( int32_t i = 0; i < list.count ( ); i++ )
		sorted [ static_cast < size_t > ( i ) ] = list [ static_cast < size_t > ( order [ static_cast < size_t > ( i ) ] ) ];

	list = base::move ( sorted );

}

void ui::app::refresh_references ( ) {

	if ( !db || !analysis_applied || !file.loaded ( ) )
		return;

	uint64_t subject = reference_target != ~0ull ? reference_target : now->cursor_address;
	int32_t first = 0;
	int32_t count = 0;

	if ( showing == view::PSEUDOCODE && reference_target == ~0ull )
		subject = now->function;

	db->refs_to ( subject, first, count );

	if ( !count && reference_target == ~0ull ) {

		int32_t owner = db->function_at ( subject );

		if ( owner >= 0 ) {

			subject = db->functions [ static_cast < size_t > ( owner ) ].start;
			db->refs_to ( subject, first, count );

		}

	}

	if ( subject == references_for && references_revision == names_revision )
		return;

	references_for = subject;
	references_revision = names_revision;
	reference_list.clear ( );

	for ( int32_t i = 0; i < count && i < 20000; i++ )
		reference_list.push ( db->refs [ static_cast < size_t > ( first + i ) ] );

	browser_scroll [ static_cast < int32_t > ( panel::REFERENCES ) ] = scroller ( );
	refresh_filter ( panel::REFERENCES );

}

uint32_t ui::analysis_entry ( void* parameter ) {

	app* owner = static_cast < app* > ( parameter );
	analysis::database* target = owner->building ? owner->building : owner->db;

	target->build ( owner->file, &owner->analysis_state );
	__atomic_store_n ( &owner->analysis_done, 1, __ATOMIC_RELEASE );

	if ( owner->window )
		platform::wake ( owner->window, 1, 0 );

	return 0;

}

void ui::app::choose_library ( ) {

	bool unix_like = file.type == loader::format::ELF32 || file.type == loader::format::ELF64 || file.type == loader::format::MACHO32 || file.type == loader::format::MACHO64;
	typelib::target_kind target = typelib::target_kind::WINDOWS_X64;

	if ( unix_like )
		target = file.arch == loader::machine::ARM64 ? typelib::target_kind::LINUX_ARM64 : typelib::target_kind::LINUX_X64;
	else if ( file.arch == loader::machine::X86 )
		target = typelib::target_kind::WINDOWS_X86;

	if ( decompiler::use_library ( target ) )
		return;

	if ( target == typelib::target_kind::LINUX_ARM64 )
		decompiler::use_library ( typelib::target_kind::LINUX_X64 );

}

void ui::app::start_analysis ( ) {

	if ( !db )
		db = new analysis::database ( );

	choose_library ( );

	analysis_done = 0;
	analysis_applied = false;
	analysis_clock = base::seconds ( );
	analysis_state.stage = 0;
	analysis_state.done = 0;
	analysis_state.total = 0;

	if ( !analysis_sync && window )
		analysis_thread = platform::start_thread ( analysis_entry, this );

	if ( !analysis_thread ) {

		db->build ( file, &analysis_state );
		analysis_done = 1;
		analysis_finished ( );

	}

}

void ui::app::reanalyze ( ) {

	code_cache.clear ( );
	stack_seen.clear ( );
	stack_texts.clear ( );
	calls_for = ~0ull;
	names_revision++;

	if ( !db || !file.loaded ( ) || ( !analysis_applied && !analysis_thread ) )
		return;

	if ( building || !analysis_applied ) {

		rebuild_pending = true;

		return;

	}

	wait_analysis ( );
	building = new analysis::database ( );
	analysis_done = 0;
	analysis_state.stage = 0;
	analysis_state.done = 0;
	analysis_state.total = 0;

	if ( !analysis_sync )
		analysis_thread = platform::start_thread ( analysis_entry, this );

	if ( !analysis_thread ) {

		building->build ( file, &analysis_state );
		analysis_done = 1;
		analysis_finished ( );

	}

}

void ui::app::wait_analysis ( ) {

	if ( !analysis_thread )
		return;

	platform::join_threads ( &analysis_thread, 1 );
	analysis_thread = nullptr;

}

void ui::app::analysis_finished ( ) {

	if ( !__atomic_load_n ( &analysis_done, __ATOMIC_ACQUIRE ) || !file.loaded ( ) )
		return;

	if ( building ) {

		wait_analysis ( );

		base::list < uint64_t > rows;

		for ( document& item : documents )
			rows.push ( item.used && item.kind == view::LISTING ? item.state.cursor_row : 0 );

		delete db;
		db = building;
		building = nullptr;
		code_cache.clear ( );
		stack_seen.clear ( );
		stack_texts.clear ( );
		calls_for = ~0ull;
		names_revision++;
		references_for = ~0ull;
		apply_library ( );
		build_listing ( );
		refresh_filter ( panel::FUNCTIONS );
		refresh_filter ( panel::CLASSES );

		view_state* held = now;

		for ( int32_t i = 0; i < 16; i++ ) {

			document& item = documents [ i ];

			if ( !item.used || item.kind != view::LISTING )
				continue;

			now = &item.state;

			float shift = static_cast < float > ( static_cast < int64_t > ( row_of ( now->cursor_address ) ) - static_cast < int64_t > ( rows [ static_cast < size_t > ( i ) ] ) );

			now->listing_scroll.offset += shift;
			now->listing_scroll.target += shift;
			now->listing_scroll.shown += shift;

		}

		now = held;
		log ( log_kind::INFO, base::writer ( ).add ( L"Re-analyzed in " ).fixed ( db->seconds * 1000.0, 1 ).add ( L" ms." ).text ( ) );
		pending = base::max ( pending, 4 );

		if ( rebuild_pending ) {

			rebuild_pending = false;
			reanalyze ( );

		}

		return;

	}

	if ( analysis_applied )
		return;

	wait_analysis ( );
	analysis_applied = true;
	build_api_names ( );
	build_callback_names ( );
	apply_library ( );
	build_listing ( );
	refresh_filter ( panel::FUNCTIONS );
	refresh_filter ( panel::CLASSES );
	references_for = ~0ull;

	view_state* held = now;

	for ( int32_t i = 0; i < 16; i++ ) {

		document& item = documents [ i ];

		if ( !item.used || item.kind != view::LISTING )
			continue;

		now = &item.state;

		uint64_t address = now->cursor_address;

		set_cursor_row ( row_of ( address ), true );
		now->cursor_address = db->is_covered ( address ) ? db->instruction_at ( address ) : address;
		now->listing_scroll.offset = now->listing_scroll.target;
		now->cursor_ready = false;

	}

	now = held;

	base::writer line;

	if ( db->maps.empty ( ) )
		line.add ( L"No x86 code to analyze in this image." );
	else
		line.add ( L"Analyzed " ).grouped ( db->decoded ).add ( L" instructions into " ).grouped ( static_cast < uint64_t > ( db->functions.count ( ) ) ).add ( L" functions in " ).fixed ( db->seconds * 1000.0, 1 ).add ( L" ms on " ).number ( db->threads ).add ( db->threads == 1 ? L" thread" : L" threads" );

	log ( db->maps.empty ( ) ? log_kind::WARN : log_kind::GOOD, line.text ( ) );

	if ( !db->maps.empty ( ) ) {

		uint64_t cases = 0;

		for ( const analysis::jump_table& item : db->tables )
			cases += item.count;

		line.clear ( );
		line.grouped ( static_cast < uint64_t > ( db->refs.count ( ) ) ).add ( L" cross-references, " ).grouped ( static_cast < uint64_t > ( db->tables.count ( ) ) ).add ( L" switch tables with " ).grouped ( cases ).add ( L" cases, " ).grouped ( total_rows ).add ( L" listing rows" );
		log ( log_kind::INFO, line.text ( ) );

	}

	pending = base::max ( pending, 4 );

	if ( rebuild_pending ) {

		rebuild_pending = false;
		reanalyze ( );

	}

}

int32_t ui::app::pane_document ( int32_t index ) const {

	if ( index < 0 || index >= pane_count )
		return -1;

	const pane& item = panes [ index ];

	return item.count ? item.tabs [ item.active ] : -1;

}

int32_t ui::app::current_document ( ) const {

	return pane_document ( focused_pane );

}

void ui::app::select_state ( int32_t document_index ) {

	if ( document_index < 0 ) {

		now = &spare_state;
		showing = view::LISTING;

		return;

	}

	now = &documents [ document_index ].state;
	showing = documents [ document_index ].kind;

}

void ui::app::focus_document ( int32_t target_pane, int32_t tab ) {

	if ( target_pane < 0 || target_pane >= pane_count )
		return;

	pane& item = panes [ target_pane ];
	int32_t before = pane_document ( target_pane );

	focused_pane = target_pane;
	item.active = base::clamp ( tab, 0, base::max ( item.count - 1, 0 ) );

	int32_t after = pane_document ( target_pane );

	if ( after >= 0 && after != before )

	select_state ( after );
	pending = base::max ( pending, 2 );

}

void ui::app::seed_user_functions ( ) {

	for ( const user_name& item : data_items ) {

		item_shape shape;

		if ( !parse_item ( item.text.get ( ), shape ) || shape.kind != item_kind::FUNC )
			continue;

		bool known = false;

		for ( const loader::symbol& existing : file.functions )
			known = known || existing.address == item.address;

		if ( known )
			continue;

		loader::symbol& made = file.functions.emplace ( );

		made.address = item.address;
		made.type = loader::symbol_kind::DEBUG;

	}

}

bool ui::app::define_item ( uint64_t address, const wchar_t* text ) {

	item_shape shape;

	if ( text && text [ 0 ] && ( !parse_item ( text, shape ) || shape.kind == item_kind::FUNC ) )
		return false;

	if ( file.section_at ( address ) < 0 )
		return false;

	if ( text && text [ 0 ] ) {

		base::writer canonical;

		write_item ( shape, canonical );
		set_user_text ( data_items, address, canonical.text ( ) );

	} else {

		const wchar_t* existing = user_text ( data_items, address );
		item_shape held;

		if ( existing && parse_item ( existing, held ) && held.kind == item_kind::FUNC )
			return false;

		set_user_text ( data_items, address, L"" );

	}

	remarks_dirty = true;
	changed ( );

	return true;

}

bool ui::app::item_span ( uint64_t address, uint64_t& head, uint64_t& size, item_shape& shape ) const {

	for ( const user_name& item : data_items ) {

		item_shape found;
		uint64_t offset = 0;

		if ( item.address > address || !parse_item ( item.text.get ( ), found ) || found.kind == item_kind::FUNC )
			continue;

		uint64_t length = static_cast < uint64_t > ( item_stride ( found.kind ) ) * found.count;

		if ( ( found.kind == item_kind::ASCII || found.kind == item_kind::UTF16 ) && file.offset_of ( item.address, offset ) && offset < file.size )
			length = text_item_size ( file.data + offset, file.size - offset, found.kind == item_kind::UTF16 );

		if ( address - item.address >= length )
			continue;

		head = item.address;
		size = length;
		shape = found;

		return true;

	}

	return false;

}

bool ui::app::add_function ( uint64_t address ) {

	if ( !db || !analysis_applied || db->function_starting ( address ) >= 0 )
		return false;

	int32_t section = file.section_at ( address );

	if ( section < 0 || file.sections [ static_cast < size_t > ( section ) ].type != loader::kind::CODE )
		return false;

	set_user_text ( data_items, address, L"func" );
	seed_user_functions ( );
	changed ( );
	reanalyze ( );

	return true;

}

void ui::app::show_view ( view kind, uint64_t address ) {

	for ( int32_t p = 0; p < pane_count; p++ ) {

		for ( int32_t t = 0; t < panes [ p ].count; t++ ) {

			int32_t slot = panes [ p ].tabs [ t ];

			if ( slot >= 0 && slot < 16 && documents [ slot ].used && documents [ slot ].kind == kind ) {

				focus_document ( p, t );

				return;

			}

		}

	}

	open_document ( kind, focused_pane, address );

}

int32_t ui::app::open_document ( view kind, int32_t target_pane, uint64_t address ) {

	pane& item = panes [ target_pane ];
	int32_t slot = -1;

	for ( int32_t i = 0; i < 16 && slot < 0; i++ ) {

		if ( !documents [ i ].used )
			slot = i;

	}

	if ( slot < 0 || item.count >= 16 ) {

		log ( log_kind::WARN, L"That's the tab limit. Close a tab first (Ctrl+W)." );

		return -1;

	}

	document& made = documents [ slot ];

	made = document ( );
	made.used = true;
	made.kind = kind;
	made.serial = next_serial++;
	made.state.cursor_address = address;

	if ( db && analysis_applied ) {

		int32_t owner = db->function_at ( address );

		if ( owner >= 0 )
			made.state.function = db->functions [ static_cast < size_t > ( owner ) ].start;

	}

	item.tabs [ item.count++ ] = slot;
	focus_document ( target_pane, item.count - 1 );

	if ( kind == view::LISTING && total_rows ) {

		set_cursor_row ( row_of ( address ), true );
		now->cursor_address = address;
		now->listing_scroll.offset = now->listing_scroll.target;

	} else if ( kind == view::HEX ) {

		uint64_t offset = 0;

		if ( file.offset_of ( address, offset ) ) {

			go_offset ( offset );
			now->hex_scroll.offset = now->hex_scroll.target;

		}

	}

	return slot;

}

void ui::app::close_document ( int32_t target_pane, int32_t tab ) {

	pane& item = panes [ target_pane ];

	if ( tab < 0 || tab >= item.count )
		return;

	int32_t open = 0;

	for ( int32_t p = 0; p < pane_count; p++ )
		open += panes [ p ].count;

	if ( open <= 1 )
		return;

	documents [ item.tabs [ tab ] ].used = false;

	for ( int32_t i = tab; i + 1 < item.count; i++ )
		item.tabs [ i ] = item.tabs [ i + 1 ];

	item.count--;

	if ( item.active > tab || item.active >= item.count )
		item.active = base::max ( item.active - 1, 0 );

	if ( !item.count && pane_count == 2 ) {

		if ( target_pane == 0 )
			panes [ 0 ] = panes [ 1 ];

		panes [ 1 ] = pane ( );
		pane_count = 1;
		focused_pane = 0;

	}

	focus_document ( base::min ( focused_pane, pane_count - 1 ), panes [ base::min ( focused_pane, pane_count - 1 ) ].active );

}

void ui::app::open_pseudocode ( uint64_t address, bool other_pane ) {

	if ( !db || !analysis_applied )
		return;

	int32_t owner = db->function_at ( address );

	if ( owner < 0 )
		return;

	uint64_t start = db->functions [ static_cast < size_t > ( owner ) ].start;
	int32_t target = other_pane && pane_count > 1 ? 1 - focused_pane : focused_pane;
	pane& item = panes [ target ];

	for ( int32_t i = 0; i < item.count; i++ ) {

		document& candidate = documents [ item.tabs [ i ] ];

		if ( candidate.kind == view::PSEUDOCODE && candidate.state.function == start ) {

			focus_document ( target, i );
			now->cursor_address = address;

			return;

		}

	}

	int32_t slot = open_document ( view::PSEUDOCODE, target, address );

	if ( slot >= 0 ) {

		documents [ slot ].state.function = start;
		documents [ slot ].state.cursor_address = address;

	}

}

bool ui::code_names::name ( uint64_t address, bool code, wchar_t* out, int32_t room ) {

	return owner->symbol_name ( address, code, out, room );

}

bool ui::code_names::literal ( uint64_t address, wchar_t* out, int32_t room ) {

	return decompiler::string_literal ( owner->file, address, out, room );

}

bool ui::code_names::user_label ( uint64_t address, wchar_t* out, int32_t room ) {

	for ( const user_name& item : owner->renamed ) {

		if ( item.address == address && !item.text.empty ( ) ) {

			base::copy_text ( item.text.get ( ), out, room );

			return true;

		}

	}

	return false;

}

const wchar_t* ui::code_names::local_name ( uint64_t function, const wchar_t* key ) {

	const local_entry* found = owner->local_for ( function, key );

	return found && !found->name.empty ( ) ? found->name.get ( ) : nullptr;

}

const wchar_t* ui::code_names::local_type ( uint64_t function, const wchar_t* key ) {

	const local_entry* found = owner->local_for ( function, key );

	if ( found && !found->type.empty ( ) )
		return found->type.get ( );

	int32_t index = decompiler::param_key_index ( key );

	return index >= 0 ? owner->caller_types.find ( function, index ) : nullptr;

}

const wchar_t* ui::code_names::role ( uint64_t function ) {

	return owner->callback_role ( function );

}

const wchar_t* ui::code_names::prototype ( uint64_t function ) {

	return owner->prototype_for ( function );

}

bool ui::code_names::spaced ( ) {

	return owner->c_spaced;

}

bool ui::code_names::expand_ternary ( ) {

	return owner->c_no_ternary;

}

bool ui::code_names::hide_casts ( ) {

	return owner->c_hide_casts;

}

bool ui::code_names::collapse_locals ( ) {

	return owner->c_collapse_locals;

}

bool ui::code_names::guess_structs ( ) {

	return owner->c_guess_structs;

}

bool ui::code_names::index_pointers ( ) {

	return owner->c_index_pointers;

}

wchar_t ui::code_names::number_form ( uint64_t address, int64_t value, int32_t occurrence ) {

	return owner->code_number_form ( address, value, occurrence );

}

bool ui::code_names::enum_constant ( const wchar_t* type, int64_t value, wchar_t* out, int32_t room ) {

	return owner->enum_constant_text ( type, value, out, room );

}

bool ui::code_names::struct_field ( const wchar_t* type, int64_t offset, wchar_t* out, int32_t room, uint64_t& tag, int32_t& size ) {

	int32_t index = owner->struct_named ( type );

	if ( index < 0 )
		return false;

	for ( const user_field& item : owner->structs [ static_cast < size_t > ( index ) ].fields ) {

		if ( item.offset != offset )
			continue;

		int32_t k = 0;

		for ( const wchar_t* at = item.name.get ( ); *at && *at != L'[' && k < room - 1; at++ )
			out [ k++ ] = *at;

		out [ k ] = 0;
		size = item.size;
		tag = ( 1ull << 63 ) | ( static_cast < uint64_t > ( index ) << 32 ) | static_cast < uint32_t > ( offset );

		return true;

	}

	return false;

}

const wchar_t* ui::code_names::comment ( uint64_t address ) {

	return owner->comment_at ( address );

}

const decompiler::result* ui::app::pseudocode_for ( uint64_t function ) {

	if ( !db || !analysis_applied )
		return nullptr;

	if ( derived_revision != names_revision ) {

		derived_types.clear ( );
		caller_types.clear ( );
		derived_revision = names_revision;

	}

	decompiler::result* found = code_cache.find ( function, names_revision );

	if ( found )
		return found;

	derive_deadline = base::seconds ( ) + 0.06;
	derive_callees ( function, 0 );

	decompiler::result* made = code_cache.make ( function );
	code_names bridge;

	bridge.owner = this;
	made->revision = names_revision;
	decompiler::decompile ( *db, function, bridge, *made );

	if ( made->ok ) {

		derived_types.record ( function, *made );
		caller_types.absorb ( *made );

	}

	return made;

}

void ui::app::derive_callees ( uint64_t function, int32_t depth ) {

	int32_t index = db->function_starting ( function );

	if ( index < 0 || depth > 2 )
		return;

	base::list < int32_t > callees;

	analysis::direct_callees ( *db, index, callees );

	for ( int32_t callee : callees ) {

		if ( base::seconds ( ) >= derive_deadline )
			return;

		const analysis::function_info& item = db->functions [ static_cast < size_t > ( callee ) ];

		if ( ( item.flags & analysis::THUNK ) || derived_types.find ( item.start ) || prototype_for ( item.start ) )
			continue;

		derive_callees ( item.start, depth + 1 );

		decompiler::result code;
		code_names bridge;

		bridge.owner = this;
		decompiler::decompile ( *db, item.start, bridge, code );

		if ( code.ok ) {

			derived_types.record ( item.start, code );
			caller_types.absorb ( code );

		}

	}

}

const wchar_t* ui::code_names::derived ( uint64_t function ) {

	return owner->derived_types.find ( function );

}

bool ui::app::open_file ( const wchar_t* path ) {

	base::writer problem;
	double started = base::seconds ( );
	int32_t length = 0;
	wchar_t binary [ 600 ];
	base::text from_project;

	while ( path [ length ] )
		length++;

	if ( length > 6 && base::same_text ( path + length - 6, L".plumb" ) ) {

		base::list < char > data;
		int32_t made = 0;

		binary [ 0 ] = 0;

		if ( files::read ( path, data ) && data.count ( ) > 5 && data [ 0 ] == 'f' && data [ 1 ] == 'i' && data [ 2 ] == 'l' && data [ 3 ] == 'e' && data [ 4 ] == ' ' ) {

			int32_t end = 5;

			while ( end < data.count ( ) && data [ static_cast < size_t > ( end ) ] != '\n' && data [ static_cast < size_t > ( end ) ] != '\r' && data [ static_cast < size_t > ( end ) ] )
				end++;

			made = base::wide_from_utf8 ( data.data ( ) + 5, end - 5, binary, 599 );
			binary [ made > 0 ? made : 0 ] = 0;

		}

		if ( !binary [ 0 ] || !platform::exists ( binary ) ) {

			int32_t k = 0;

			for ( ; k < length - 6 && k < 590; k++ )
				binary [ k ] = path [ k ];

			binary [ k ] = 0;

			if ( !platform::exists ( binary ) ) {

				static const wchar_t* const kinds [ 8 ] = { L".exe", L".dll", L".sys", L".ocx", L".cpl", L".scr", L".efi", L".bin" };

				for ( const wchar_t* kind : kinds ) {

					int32_t at = k;

					for ( const wchar_t* c = kind; *c; c++ )
						binary [ at++ ] = *c;

					binary [ at ] = 0;

					if ( platform::exists ( binary ) )
						break;

					binary [ k ] = 0;

				}

			}

		}

		from_project.set ( path );
		path = binary;

	}

	loader::idb::database ida;
	base::writer ida_binary;
	base::text from_ida;

	if ( from_project.empty ( ) && loader::idb::is_database_file ( path ) ) {

		if ( !open_ida_database ( path, ida, ida_binary ) )
			return false;

		from_ida.set ( path );
		path = ida_binary.text ( );

	}

	if ( !confirm_discard ( 2, from_project.empty ( ) ? path : from_project.get ( ) ) )
		return false;

	close_file ( );

	if ( !file.open ( path, problem ) ) {

		load_problem.set ( problem.text ( ) );
		load_time = clock;
		log ( log_kind::FAIL, base::writer ( ).add ( L"Couldn't load " ).add ( path ).add ( L". " ).add ( problem.text ( ) ).text ( ) );

		return false;

	}

	if ( raw_requested && base::same_text ( raw_request_path.get ( ), path ) )
		file.reload_raw ( raw_request );

	raw_requested = false;
	dump_thread = -1;

	base::writer symbols;
	bool symbolized = load_pdb && loader::load_symbols ( file, symbols );
	base::writer module_symbols;
	int32_t module_pdbs = load_pdb && file.crash ? loader::crash_module_pdbs ( file, module_symbols ) : 0;

	if ( file.crash )
		loader::crash_walk_all ( file );

	runtime_logged = -1;

	load_problem.set ( L"" );
	string_addresses.clear ( );
	string_order.clear ( );
	analysis_applied = false;
	build_listing ( );

	for ( int32_t i = 0; i < static_cast < int32_t > ( panel::COUNT ); i++ ) {

		filters [ i ] = field ( );
		browser_scroll [ i ] = scroller ( );
		refresh_filter ( static_cast < panel > ( i ) );

	}

	for ( document& item : documents )
		item = document ( );

	panes [ 0 ] = pane ( );
	panes [ 1 ] = pane ( );
	pane_count = 1;
	focused_pane = 0;
	open_document ( view::LISTING, 0, file.entry ? file.entry : file.low ( ) );
	remember_recent ( path );
	project_file.set ( from_project.empty ( ) ? L"" : from_project.get ( ) );
	load_project ( );

	base::writer line;

	line.add ( L"Loaded " ).add ( file.name.get ( ) ).add ( L" (" ).grouped ( file.size ).add ( L" bytes) in " ).fixed ( ( base::seconds ( ) - started ) * 1000.0, 1 ).add ( L" ms" );
	log ( log_kind::GOOD, line.text ( ) );

	for ( const base::text& note : file.notes )
		log ( log_kind::INFO, note.get ( ) );

	if ( ( file.type == loader::format::INTEL_HEX || file.type == loader::format::SREC ) && file.arch == loader::machine::UNKNOWN ) {

		log ( log_kind::WARN, L"No processor was recognized, so the segments aren't analyzed yet. Pick one in Load as raw; Cortex-M Thumb is filled in." );
		open_prompt ( command::LOAD_RAW, file.low ( ) );

	}

	line.clear ( );
	line.grouped ( static_cast < uint64_t > ( file.imports.count ( ) ) ).add ( L" imports from " ).number ( file.modules.count ( ) ).add ( L" modules, " ).grouped ( static_cast < uint64_t > ( file.exports.count ( ) ) ).add ( L" exports, " ).grouped ( static_cast < uint64_t > ( file.strings.count ( ) ) ).add ( L" strings" );
	log ( log_kind::INFO, line.text ( ) );

	if ( !file.debug_path.empty ( ) )
		log ( symbolized ? log_kind::GOOD : log_kind::INFO, symbolized ? symbols.text ( ) : base::writer ( ).add ( L"Debug info points to " ).add ( file.debug_path.get ( ) ).add ( L". " ).add ( symbols.text ( ) ).text ( ) );

	if ( module_pdbs )
		log ( log_kind::GOOD, base::writer ( ).add ( L"Module symbols: " ).add ( module_symbols.text ( ) ).text ( ) );

	bool firmware = loader::firmware_format ( file.type );

	if ( ( file.arch == loader::machine::ARM && ( file.type == loader::format::ELF32 || file.type == loader::format::PE32 || firmware ) ) || ( ( file.arch == loader::machine::RISCV || file.arch == loader::machine::MIPS || file.arch == loader::machine::PPC ) && ( file.type == loader::format::ELF32 || file.type == loader::format::ELF64 || firmware ) ) )
		log ( log_kind::INFO, base::writer ( ).add ( file.machine_name ( ) ).add ( L" code is disassembled and analyzed. The decompiler doesn't handle it yet." ).text ( ) );
	else if ( file.arch == loader::machine::ARM || file.arch == loader::machine::RISCV || file.arch == loader::machine::MIPS || file.arch == loader::machine::PPC )
		log ( log_kind::WARN, base::writer ( ).add ( L"Plumb doesn't analyze " ).add ( file.machine_name ( ) ).add ( L" code in this container yet, so it's shown as bytes." ).text ( ) );
	else if ( file.arch == loader::machine::ARM64 )
		log ( log_kind::INFO, L"ARM64 code is disassembled, analyzed and decompiled to C." );
	else if ( file.arch == loader::machine::CIL || file.arch == loader::machine::JVM )
		log ( log_kind::INFO, file.arch == loader::machine::CIL ? L"CIL method bodies are disassembled from the .NET metadata. The C view decompiles them to C#, and Manifold browses the types." : L"JVM bytecode is disassembled from the class files. The C view decompiles it to Java, and Manifold browses the classes." );
	else if ( file.arch == loader::machine::DALVIK || file.arch == loader::machine::WASM )
		log ( log_kind::INFO, file.arch == loader::machine::WASM ? L"WebAssembly function bodies are disassembled in the text format and decompiled to C pseudocode over linear memory." : L"Dalvik methods are disassembled from the dex tables. The C view decompiles them to Java, and Manifold browses the classes." );

	load_debug_info ( );

	if ( !from_ida.empty ( ) )
		apply_ida_database ( ida, from_ida.get ( ) );

	if ( file.entry )
		go ( file.entry, false );
	else
		set_cursor_row ( 0, false );

	now->listing_scroll.offset = now->listing_scroll.target;
	now->hex_scroll.offset = now->hex_scroll.target;
	seed_user_functions ( );
	start_analysis ( );
	pending = base::max ( pending, 4 );

	return true;

}

void ui::app::close_file ( ) {

	if ( !file.loaded ( ) )
		return;

	wait_analysis ( );

	if ( building ) {

		delete building;
		building = nullptr;

	}

	rebuild_pending = false;
	close_compare ( );
	patches.clear ( );
	stack_seen.clear ( );
	stack_texts.clear ( );
	call_nodes.clear ( );
	calls_for = ~0ull;
	manifold = manifold_state ( );

	if ( autosave )
		save_project ( );

	dirty = false;
	log ( log_kind::INFO, base::writer ( ).add ( L"Closed " ).add ( file.name.get ( ) ).text ( ) );

	if ( db )
		db->clear ( );

	code_cache.clear ( );
	analysis_applied = false;
	analysis_done = 0;
	file.close ( );
	debug_info.clear ( );
	debug_prototypes.clear ( );
	items.clear ( );
	names.clear ( );
	string_addresses.clear ( );
	string_order.clear ( );
	renamed.clear ( );
	comments.clear ( );
	bookmarks.clear ( );
	notes.clear ( );
	above.clear ( );
	below.clear ( );
	enums.clear ( );
	local_types.clear ( );
	expanded_enum = -1;
	reference_list.clear ( );
	search_hits.clear ( );
	total_rows = 0;

	for ( document& item : documents )
		item = document ( );

	panes [ 0 ] = pane ( );
	panes [ 1 ] = pane ( );
	pane_count = 1;
	focused_pane = 0;
	select_state ( -1 );
	spare_state = view_state ( );

	for ( int32_t i = 0; i < static_cast < int32_t > ( panel::COUNT ); i++ )
		shown [ i ].clear ( );

}