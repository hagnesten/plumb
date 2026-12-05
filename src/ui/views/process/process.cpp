#include "ui/views/process/process.h"
#include "ui/style/icons/icons.h"
#include "procinfo/processes/processes.h"
#include "procinfo/threads/threads.h"
#include "procinfo/modules/modules.h"
#include "procinfo/memory/memory.h"
#include "procinfo/handles/handles.h"
#include "procinfo/environment/environment.h"
#include "gauge/process/process.h"
#include "debugger/control/session/session.h"
#include "base/sort/sort.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"

const wchar_t* const ui::process_tab_names [ 7 ] = { L"Processes", L"Threads", L"Modules", L"Memory", L"Handles", L"Heaps", L"Environment" };

const ui::process_layout ui::process_layouts [ 7 ] = {

	{ 7, { { L"Name", 28.0f, false }, { L"ID", 8.0f, true }, { L"Parent", 8.0f, true }, { L"Arch", 6.0f, false }, { L"Threads", 8.0f, true }, { L"Memory", 11.0f, true }, { L"Path", 0.0f, false } } },
	{ 7, { { L"ID", 8.0f, true }, { L"State", 18.0f, false }, { L"Priority", 8.0f, true }, { L"Start", 36.0f, true }, { L"TEB", 15.0f, true }, { L"Stack", 30.0f, true }, { L"Switches", 0.0f, true } } },
	{ 6, { { L"Name", 24.0f, false }, { L"Base", 15.0f, true }, { L"Size", 10.0f, true }, { L"Version", 18.0f, true }, { L"Company", 26.0f, false }, { L"Path", 0.0f, false } } },
	{ 7, { { L"Base", 15.0f, true }, { L"Size", 11.0f, true }, { L"Allocation", 15.0f, true }, { L"State", 9.0f, false }, { L"Type", 9.0f, false }, { L"Protect", 12.0f, true }, { L"Owner", 0.0f, false } } },
	{ 4, { { L"Value", 10.0f, true }, { L"Type", 18.0f, false }, { L"Access", 12.0f, true }, { L"Name", 0.0f, false } } },
	{ 4, { { L"Base", 15.0f, true }, { L"Size", 12.0f, true }, { L"Regions", 9.0f, true }, { L"Kind", 0.0f, false } } },
	{ 2, { { L"Name", 28.0f, false }, { L"Value", 0.0f, false } } },

};

bool ui::text_has ( const wchar_t* text, const wchar_t* needle ) {

	if ( !needle || !*needle )
		return true;

	int32_t length = base::text_length ( needle );

	for ( const wchar_t* at = text; at && *at; at++ ) {

		int32_t k = 0;

		while ( k < length && at [ k ] && base::fold_case ( at [ k ] ) == base::fold_case ( needle [ k ] ) )
			k++;

		if ( k == length )
			return true;

	}

	return false;

}

uint32_t ui::app::process_default_target ( ) {

	if ( gauge::process_open ( gauge_process ) )
		return gauge_process.id;

	if ( debugger::active ( ) && debug_state.process_id )
		return debug_state.process_id;

	return 0;

}

void ui::app::process_location ( uint64_t address, base::writer& out ) const {

	out.hex ( address );

	for ( const procinfo::module_row& item : proc_modules ) {

		if ( address >= item.base && address - item.base < item.size ) {

			out.add ( L"  " ).add ( item.name.get ( ) ).add ( L"+" ).hex ( address - item.base );

			return;

		}

	}

}

int32_t ui::app::process_row_count ( ) const {

	switch ( proc_tab ) {

		case 0: return proc_processes.count ( );
		case 1: return proc_threads.count ( );
		case 2: return proc_modules.count ( );
		case 3: return proc_regions.count ( );
		case 4: return proc_handles.count ( );
		case 5: return proc_heaps.count ( );
		default: return 3 + proc_environment.variables.count ( );

	}

}

void ui::app::process_row_cells ( int32_t row, base::writer* cells ) {

	for ( int32_t i = 0; i < process_cells; i++ )
		cells [ i ].clear ( );

	switch ( proc_tab ) {

		case 0: {

			const procinfo::process_row& item = proc_processes [ static_cast < size_t > ( row ) ];

			cells [ 0 ].add ( item.name.get ( ) );
			cells [ 1 ].number ( item.id );
			cells [ 2 ].number ( item.parent );
			cells [ 3 ].add ( item.bits == 64 ? L"x64" : ( item.bits == 32 ? L"x86" : L"" ) );
			cells [ 4 ].number ( item.threads );

			if ( item.memory )
				cells [ 5 ].grouped ( ( item.memory + 1023 ) >> 10 ).add ( L" K" );

			cells [ 6 ].add ( item.path.get ( ) );

			return;

		}

		case 1: {

			const procinfo::thread_row& item = proc_threads [ static_cast < size_t > ( row ) ];

			cells [ 0 ].number ( item.id );
			cells [ 1 ].add ( item.state.get ( ) );
			cells [ 2 ].number ( item.priority );

			if ( item.start )
				process_location ( item.start, cells [ 3 ] );

			if ( item.teb )
				cells [ 4 ].hex ( item.teb );

			if ( item.stack_base )
				cells [ 5 ].hex ( item.stack_limit ).add ( L" - " ).hex ( item.stack_base );

			cells [ 6 ].grouped ( item.switches );

			return;

		}

		case 2: {

			const procinfo::module_row& item = proc_modules [ static_cast < size_t > ( row ) ];

			cells [ 0 ].add ( item.name.get ( ) );
			cells [ 1 ].hex ( item.base );
			cells [ 2 ].hex ( item.size );
			cells [ 3 ].add ( item.version.get ( ) );
			cells [ 4 ].add ( item.company.get ( ) );
			cells [ 5 ].add ( item.path.get ( ) );

			return;

		}

		case 3: {

			const procinfo::region_row& item = proc_regions [ static_cast < size_t > ( row ) ];

			cells [ 0 ].hex ( item.base );
			cells [ 1 ].hex ( item.size );
			cells [ 2 ].hex ( item.allocation );
			cells [ 3 ].add ( item.state.get ( ) );
			cells [ 4 ].add ( item.type.get ( ) );
			cells [ 5 ].add ( item.protect.get ( ) );
			cells [ 6 ].add ( item.owner.get ( ) );

			return;

		}

		case 4: {

			const procinfo::handle_row& item = proc_handles [ static_cast < size_t > ( row ) ];

			cells [ 0 ].hex ( item.value );
			cells [ 1 ].add ( item.type.get ( ) );
			cells [ 2 ].hex ( item.access, 8 );
			cells [ 3 ].add ( item.name.get ( ) );

			return;

		}

		case 5: {

			const procinfo::heap_row& item = proc_heaps [ static_cast < size_t > ( row ) ];

			cells [ 0 ].hex ( item.base );

			if ( item.size )
				cells [ 1 ].grouped ( ( item.size + 1023 ) >> 10 ).add ( L" K" );

			cells [ 2 ].number ( item.regions );
			cells [ 3 ].add ( item.flags.get ( ) );

			return;

		}

		default: {

			if ( row == 0 ) {

				cells [ 0 ].add ( L"Image" );
				cells [ 1 ].add ( proc_environment.image.get ( ) );

			} else if ( row == 1 ) {

				cells [ 0 ].add ( L"Command line" );
				cells [ 1 ].add ( proc_environment.command.get ( ) );

			} else if ( row == 2 ) {

				cells [ 0 ].add ( L"Folder" );
				cells [ 1 ].add ( proc_environment.folder.get ( ) );

			} else {

				const wchar_t* text = proc_environment.variables [ static_cast < size_t > ( row - 3 ) ].get ( );
				const wchar_t* split = text [ 0 ] == L'=' ? text + 1 : text;

				while ( *split && *split != L'=' )
					split++;

				for ( const wchar_t* at = text; at < split; at++ )
					cells [ 0 ].add ( *at );

				cells [ 1 ].add ( *split ? split + 1 : L"" );

			}

			return;

		}

	}

}

void ui::app::process_filter_rows ( ) {

	proc_order.clear ( );

	wchar_t needle [ 257 ];
	base::writer cells [ process_cells ];
	int32_t total = process_row_count ( );

	base::copy_text ( proc_filter.text, needle, base::min ( proc_filter.length + 1, 257 ) );
	needle [ proc_filter.length ] = 0;

	for ( int32_t row = 0; row < total; row++ ) {

		if ( needle [ 0 ] ) {

			bool hit = false;

			process_row_cells ( row, cells );

			for ( int32_t i = 0; i < process_cells && !hit; i++ )
				hit = text_has ( cells [ i ].text ( ), needle );

			if ( !hit )
				continue;

		}

		proc_order.push ( row );

	}

	proc_filter_revision = proc_filter.revision;

}

void ui::app::process_refresh ( bool force ) {

	if ( !proc_target )
		proc_target = process_default_target ( );

	bool changed_view = proc_loaded_tab != proc_tab || proc_loaded_target != proc_target;
	double every = proc_tab == 0 ? 2.0 : ( proc_tab == 1 ? 1.0 : 1e9 );

	if ( !force && !changed_view && clock - proc_refreshed < every ) {

		if ( proc_filter_revision != proc_filter.revision )
			process_filter_rows ( );

		return;

	}

	double started = base::seconds ( );

	proc_refreshed = clock;
	proc_loaded_tab = proc_tab;
	proc_loaded_target = proc_target;

	if ( proc_tab == 0 ) {

		procinfo::list_processes ( proc_processes, true );
		base::sort ( proc_processes.data ( ), proc_processes.count ( ), [ ] ( const procinfo::process_row& a, const procinfo::process_row& b ) {

			int32_t order = base::compare_folded ( a.name.get ( ), b.name.get ( ) );

			return order < 0 || ( !order && a.id < b.id );

		} );

	} else if ( proc_target ) {

		if ( proc_tab == 1 || proc_tab == 3 || changed_view )
			procinfo::list_modules ( proc_target, proc_modules, proc_tab == 2 );

		if ( proc_tab == 1 || proc_tab == 3 )
			procinfo::list_threads ( proc_target, proc_threads );

		if ( proc_tab == 3 || proc_tab == 5 ) {

			procinfo::list_regions ( proc_target, proc_regions );
			procinfo::list_heaps ( proc_target, proc_heaps );
			procinfo::heap_sizes ( proc_heaps, proc_regions );

			if ( proc_tab == 3 )
				procinfo::annotate_regions ( proc_regions, proc_threads, proc_heaps, proc_modules );

		}

		if ( proc_tab == 4 )
			procinfo::list_handles ( proc_target, proc_handles );

		if ( proc_tab == 6 )
			procinfo::read_environment ( proc_target, proc_environment );

	}

	process_filter_rows ( );

	base::writer line;

	static const wchar_t* const one [ 7 ] = { L"process", L"thread", L"module", L"region", L"handle", L"heap", L"variable" };
	static const wchar_t* const many [ 7 ] = { L"processes", L"threads", L"modules", L"regions", L"handles", L"heaps", L"variables" };
	int32_t found = proc_order.count ( );

	line.grouped ( static_cast < uint64_t > ( found ) ).add ( L" " ).add ( found == 1 ? one [ proc_tab ] : many [ proc_tab ] ).add ( L", read in " ).fixed ( ( base::seconds ( ) - started ) * 1000.0, 0 ).add ( L" ms" );
	proc_status.set ( line.text ( ) );

}

int32_t ui::app::process_icon ( const wchar_t* path, int32_t& budget ) {

	if ( !path || !*path )
		return -1;

	for ( int32_t i = 0; i < proc_icon_paths.count ( ); i++ ) {

		if ( base::same_text ( proc_icon_paths [ static_cast < size_t > ( i ) ].get ( ), path ) )
			return proc_icon_slots [ static_cast < size_t > ( i ) ];

	}

#if defined ( _WIN32 )

	if ( budget <= 0 || proc_icon_paths.count ( ) >= process_icon_slots - 1 )
		return -1;

	budget--;

	if ( !proc_thumbs ) {

		proc_thumbs = gpu && gpu->make_thumbs ( process_icon_slots, process_icon_edge );

		if ( !proc_thumbs )
			budget = 0;

	}

	loader::picture image;
	int32_t slot = -1;

	if ( proc_thumbs && procinfo::file_icon ( path, process_icon_edge, image ) && gpu->upload_thumb ( proc_icon_paths.count ( ), image.bgra.data ( ) ) )
		slot = proc_icon_paths.count ( );

	proc_icon_paths.emplace ( ).set ( path );
	proc_icon_slots.push ( slot );
	pending = base::max ( pending, 2 );

	return slot;

#else

	return -1;

#endif

}

void ui::app::draw_process ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	math::rect header ( area.x, area.y, area.w, metric::header );
	math::rect bar ( area.x, header.bottom ( ), area.w, metric::field + 8.0f );
	math::rect heads ( area.x, bar.bottom ( ), area.w, row_h );
	math::rect list ( area.x, heads.bottom ( ), area.w, area.bottom ( ) - heads.bottom ( ) );

	process_refresh ( false );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( header.x, header.bottom ( ) - 1.0f, header.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::PROCESS, math::vec2 ( area.x + 19.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );
	c.text ( L"Process", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );

	base::writer target;
	procinfo::process_row found;

	if ( proc_target ) {

		if ( procinfo::find_process ( proc_processes, proc_target, found ) )
			target.add ( found.name.get ( ) ).add ( L" (" ).number ( proc_target ).add ( L")" );
		else
			target.add ( L"Process " ).number ( proc_target );

	} else
		target.add ( L"No process picked. Double-click one in Processes." );

	c.text ( target.text ( ), render::font::SMALL, math::vec2 ( area.x + 92.0f, header.center ( ).y ), ink ( tone::INK_FAINT ) );

	if ( !proc_status.empty ( ) )
		c.text ( proc_status.get ( ), render::font::SMALL, math::vec2 ( header.right ( ) - 14.0f, header.center ( ).y ), ink ( tone::INK_FAINT ).fade ( proc_status.alpha ( base::seconds ( ) ) ),render::align::RIGHT, header.w * 0.4f );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	float x = bar.x + 10.0f;
	float by = bar.y + 4.0f;

	for ( int32_t i = 0; i < 7; i++ ) {

		float w = c.measure ( process_tab_names [ i ], render::font::SMALL ) + 16.0f;

		if ( gauge_chip ( make_id ( "proc_tab", i ), math::rect ( x, by + 2.0f, w, metric::field - 4.0f ), process_tab_names [ i ], proc_tab == i, i == 0 || proc_target ) ) {

			proc_tab = i;
			proc_pick = -1;
			proc_scroll = scroller ( );
			set_field_text ( proc_filter, L"" );
			process_refresh ( true );

		}

		x += w + 2.0f;

	}

	x += 12.0f;

	float rw = c.measure ( L"Refresh", render::font::SMALL ) + 16.0f;
	float gw = c.measure ( L"Open in Gauge", render::font::SMALL ) + 16.0f;
	float fw = base::clamp ( bar.right ( ) - 10.0f - x - 8.0f - rw - 2.0f - gw, 120.0f, 220.0f );

	text_field ( make_id ( "proc_filter" ), proc_filter, math::rect ( x, by, fw, metric::field ), L"Filter", icons::FILTER, render::font::UI );
	x += fw + 8.0f;

	if ( gauge_chip ( make_id ( "proc_refresh" ), math::rect ( x, by + 2.0f, rw, metric::field - 4.0f ), L"Refresh", false, true ) )
		process_refresh ( true );

	x += rw + 2.0f;

	if ( gauge_chip ( make_id ( "proc_gauge" ), math::rect ( x, by + 2.0f, gw, metric::field - 4.0f ), L"Open in Gauge", false, proc_target != 0 && proc_target != gauge_process.id ) ) {

		procinfo::process_row named;

		procinfo::find_process ( proc_processes, proc_target, named );

		if ( gauge_attach ( proc_target, named.name.get ( ) ) )
			proc_status.set ( L"Gauge and Fitting now read this process." );
		else
			proc_status.set ( L"Could not open the process for memory access." );

	}

	static const wchar_t* const hints [ 7 ] = { L"Double-click a process to inspect it", L"Double-click a thread to see where it started", L"Double-click a module to open it in Fitting", L"Double-click a region to open it in Fitting", L"", L"", L"" };
	float hint_x = x + gw + 18.0f;

	if ( hints [ proc_tab ] [ 0 ] && bar.right ( ) - 14.0f - hint_x > 60.0f )
		c.text ( hints [ proc_tab ], render::font::SMALL, math::vec2 ( bar.right ( ) - 14.0f, bar.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT, bar.right ( ) - 14.0f - hint_x );

	const process_layout& layout = process_layouts [ proc_tab ];
	float positions [ process_cells ] = { };
	float cx = list.x + ( proc_tab == 0 ? 36.0f : 14.0f );

	for ( int32_t i = 0; i < layout.count; i++ ) {

		positions [ i ] = cx;
		cx += layout.columns [ i ].width * adv;

	}

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	for ( int32_t i = 0; i < layout.count; i++ )
		c.text ( layout.columns [ i ].title, render::font::SMALL, math::vec2 ( positions [ i ], heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t total = proc_order.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "proc_rows", list, proc_scroll, total, first, shift, doubled );

	if ( picked >= 0 ) {

		proc_pick = picked;

		if ( doubled ) {

			int32_t row = proc_order [ static_cast < size_t > ( picked ) ];

			if ( proc_tab == 0 ) {

				proc_target = proc_processes [ static_cast < size_t > ( row ) ].id;
				proc_tab = 1;
				proc_scroll = scroller ( );
				proc_pick = -1;
				set_field_text ( proc_filter, L"" );
				process_refresh ( true );
				pending = base::max ( pending, 2 );

				return;

			} else if ( proc_tab == 1 ) {

				uint64_t start = proc_threads [ static_cast < size_t > ( row ) ].start;
				bool shown = false;

				for ( const procinfo::module_row& item : proc_modules ) {

					if ( start >= item.base && start - item.base < item.size && file.loaded ( ) && base::compare_folded ( item.name.get ( ), file.name.get ( ) ) == 0 ) {

						go ( start - item.base + file.base, true );
						show_view ( view::LISTING, start - item.base + file.base );
						shown = true;

					}

				}

				if ( !shown && start && gauge_ready ( ) ) {

					memory_go ( start, true );
					open_document ( view::MEMORY, focused_pane, now->cursor_address );

				}

			} else if ( ( proc_tab == 2 || proc_tab == 3 ) && gauge_ready ( ) ) {

				memory_go ( proc_tab == 2 ? proc_modules [ static_cast < size_t > ( row ) ].base : proc_regions [ static_cast < size_t > ( row ) ].base, true );
				open_document ( view::MEMORY, focused_pane, now->cursor_address );

			}

		}

	}

	c.push_clip ( list );

	if ( !total )
		c.text ( proc_tab && !proc_target ? L"Double-click a process in Processes to inspect it." : L"Nothing to show.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

	base::writer cells [ process_cells ];
	int32_t budget = process_icons_per_frame;

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t index = first + k;
		int32_t row = proc_order [ static_cast < size_t > ( index ) ];
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;

		if ( index == proc_pick )
			c.fill ( math::rect ( list.x, y, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		process_row_cells ( row, cells );

		if ( proc_tab == 0 ) {

			const procinfo::process_row& item = proc_processes [ static_cast < size_t > ( row ) ];
			int32_t slot = process_icon ( item.path.get ( ), budget );

			if ( slot >= 0 )
				c.thumb ( math::rect ( list.x + 12.0f, ry - 8.0f, 16.0f, 16.0f ), 0.0f, slot );
			else
				c.icon ( icons::PROCESS, math::vec2 ( list.x + 20.0f, ry ), 11.0f, ink ( tone::INK_FAINT ) );

		}

		for ( int32_t i = 0; i < layout.count; i++ ) {

			float limit = layout.columns [ i ].width > 0.0f ? layout.columns [ i ].width * adv - 8.0f : list.right ( ) - positions [ i ] - 16.0f;
			render::color tint = i == 0 ? ink ( tone::INK ) : ( layout.columns [ i ].mono ? ink ( tone::NUMBER ) : ink ( tone::INK_SOFT ) );

			if ( proc_tab == 0 && proc_processes [ static_cast < size_t > ( row ) ].id == proc_target && i == 0 )
				tint = ink ( tone::ACCENT );

			c.text ( cells [ i ].text ( ), layout.columns [ i ].mono ? render::font::MONO : render::font::UI, math::vec2 ( positions [ i ], ry ), tint, render::align::LEFT, limit );

		}

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "proc_bar" ), list, proc_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}