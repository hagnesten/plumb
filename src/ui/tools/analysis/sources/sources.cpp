#include "ui/tools/analysis/sources/sources.h"
#include "ui/core/app/app.h"
#include "ui/style/metrics/metrics.h"
#include "ui/style/icons/icons.h"
#include "debugger/control/session/session.h"
#include "debugger/target/modules/modules.h"
#include "loader/dwarf/parse/parse.h"
#include "base/files/files.h"
#include "base/utf8/utf8.h"
#include "base/strings/strings.h"

void ui::split_source ( const base::list < char >& bytes, base::list < base::text >& out ) {

	out.clear ( );

	int32_t total = bytes.count ( );
	int32_t start = total >= 3 && static_cast < uint8_t > ( bytes [ 0 ] ) == 0xEF && static_cast < uint8_t > ( bytes [ 1 ] ) == 0xBB && static_cast < uint8_t > ( bytes [ 2 ] ) == 0xBF ? 3 : 0;
	base::list < char > line;
	base::list < wchar_t > wide;

	for ( int32_t i = start; i <= total; i++ ) {

		char c = i < total ? bytes [ static_cast < size_t > ( i ) ] : '\n';

		if ( c == '\r' )
			continue;

		if ( c == '\t' ) {

			for ( int32_t k = 0; k < 4; k++ )
				line.push ( ' ' );

			continue;

		}

		if ( c != '\n' ) {

			line.push ( c );

			continue;

		}

		if ( i == total && line.empty ( ) )
			break;

		wide.resize ( static_cast < size_t > ( line.count ( ) ) + 1 );

		int32_t made = base::wide_from_utf8 ( line.data ( ), line.count ( ), wide.data ( ), wide.count ( ) );

		wide [ static_cast < size_t > ( base::max ( 0, base::min ( made, wide.count ( ) - 1 ) ) ) ] = 0;
		out.emplace ( ).set ( wide.data ( ) );
		line.clear ( );

	}

}

const wchar_t* ui::path_leaf ( const wchar_t* path ) {

	const wchar_t* leaf = path ? path : L"";

	for ( const wchar_t* p = leaf; *p; p++ ) {

		if ( *p == L'/' || *p == L'\\' )
			leaf = p + 1;

	}

	return leaf;

}

bool ui::app::locate_source ( uint64_t pc, source_spot& out ) {

	out = source_spot ( );

	if ( !pc )
		return false;

	uint64_t span = file.high ( ) - file.base;

	if ( debug_state.image_base && pc >= debug_state.image_base && pc - debug_state.image_base < span && !debug_info.lines.empty ( ) ) {

		const loader::dwarf::line_row* row = loader::dwarf::find_line ( debug_info, pc - debug_state.image_base + file.base );
		const wchar_t* path = row ? loader::dwarf::file_name ( debug_info, row->file ) : nullptr;

		if ( row && row->line && path ) {

			out.file.set ( path );
			out.module.set ( file.name.get ( ) );
			out.line = row->line;
			out.offset = pc - debug_state.image_base;
			out.found = true;

			return true;

		}

	}

	auto find_module = [ & ] ( ) -> int32_t {

		for ( int32_t i = 0; i < debug_modules.count ( ); i++ ) {

			const debugger::module_info& item = debug_modules [ static_cast < size_t > ( i ) ];

			if ( pc >= item.base && pc - item.base < item.size )
				return i;

		}

		return -1;

	};

	int32_t index = find_module ( );

	if ( index < 0 && debugger::active ( ) ) {

		debugger::modules ( debug_modules );
		index = find_module ( );

	}

	if ( index < 0 )
		return false;

	const debugger::module_info& owner = debug_modules [ static_cast < size_t > ( index ) ];
	module_lines* entry = nullptr;

	for ( module_lines& item : debug_lines ) {

		if ( item.base == owner.base && base::same_text ( item.path.get ( ), owner.path ) )
			entry = &item;

	}

	if ( !entry ) {

		entry = &debug_lines.emplace ( );
		entry->path.set ( owner.path );
		entry->base = owner.base;
		entry->size = owner.size;

		loader::binary image;
		base::writer problem;

		if ( image.open ( owner.path, problem ) ) {

			entry->found = loader::load_lines ( image, entry->table );
			image.close ( );

		}

	}

	out.module.set ( path_leaf ( owner.path ) );
	out.offset = pc - owner.base;

	if ( !entry->found )
		return false;

	const loader::source_row* row = loader::find_source_row ( entry->table, static_cast < uint32_t > ( pc - owner.base ) );

	if ( !row || row->file < 0 )
		return false;

	out.file.set ( entry->table.files [ static_cast < size_t > ( row->file ) ].get ( ) );
	out.line = row->line;
	out.found = true;

	return true;

}

const ui::source_text& ui::app::source_file ( const wchar_t* path ) {

	if ( base::same_text ( debug_source.path.get ( ), path ) )
		return debug_source;

	base::list < char > bytes;

	debug_source.path.set ( path );
	debug_source.found = files::read ( path, bytes );
	debug_source.lines.clear ( );

	if ( debug_source.found )
		split_source ( bytes, debug_source.lines );

	return debug_source;

}

void ui::app::draw_debug_source ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	bool paused = debug_state.state == debugger::status::PAUSED;
	int32_t frame = dbg_frame >= 0 && dbg_frame < debug_state.frame_count ? dbg_frame : 0;
	uint64_t pc = paused ? ( debug_state.frame_count ? debug_state.frames [ frame ].pc : debug_state.pc ) : 0;

	if ( pc && frame > 0 )
		pc--;
	math::rect head ( area.x, area.y, area.w, row_h + 10.0f );
	math::rect list ( area.x, head.bottom ( ), area.w, area.bottom ( ) - head.bottom ( ) );

	if ( pc != debug_spot_pc || debug_state.serial != debug_spot_serial ) {

		bool moved = pc != debug_spot_pc;

		debug_spot_pc = pc;
		debug_spot_serial = debug_state.serial;
		locate_source ( pc, debug_spot );

		if ( debug_spot.found )
			source_file ( debug_spot.file.get ( ) );

		if ( moved ) {

			float centered = base::max ( 0.0f, static_cast < float > ( debug_spot.line ) - 1.0f - ( list.h / row_h ) * 0.5f );

			dbg_source_scroll = scroller ( );
			dbg_source_scroll.target = centered;
			dbg_source_scroll.shown = centered;

		}

	}

	c.fill ( math::rect ( head.x, head.bottom ( ) - 1.0f, head.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	float hy = head.center ( ).y;

	if ( !paused ) {

		c.text ( L"Pause the program to see where it stopped in the source.", render::font::SMALL, math::vec2 ( area.x + 14.0f, hy ), ink ( tone::INK_FAINT ) );

		return;

	}

	base::writer where;

	where.add ( debug_spot.module.empty ( ) ? L"unknown module" : debug_spot.module.get ( ) ).add ( L"+" ).hex ( debug_spot.offset + ( frame > 0 ? 1 : 0 ) );

	if ( frame )
		where.add ( L", frame " ).number ( frame );

	if ( !debug_spot.found ) {

		c.text ( where.text ( ), render::font::MONO, math::vec2 ( area.x + 14.0f, hy ), ink ( tone::ADDRESS ) );
		c.paragraph ( L"No line information for this address. Plumb reads line numbers from the module's PDB, found next to the module, at the path in its debug directory or in the symbol caches, and from DWARF for ELF files. Build with debug info (/Zi or -g) to get them.", render::font::UI, math::vec2 ( area.x + 14.0f, list.y + 14.0f ), base::min ( 720.0f, area.w - 28.0f ), ink ( tone::INK_SOFT ) );

		return;

	}

	base::writer title;

	title.add ( path_leaf ( debug_spot.file.get ( ) ) ).add ( L", line " ).number ( debug_spot.line );

	float tw = c.measure ( title.text ( ), render::font::SMALL_STRONG );

	c.text ( title.text ( ), render::font::SMALL_STRONG, math::vec2 ( area.x + 14.0f, hy ), ink ( tone::INK ) );
	c.text ( where.text ( ), render::font::MONO_SMALL, math::vec2 ( area.x + 28.0f + tw, hy ), ink ( tone::ADDRESS ) );
	c.text ( debug_spot.file.get ( ), render::font::SMALL, math::vec2 ( head.right ( ) - 14.0f, hy ), ink ( tone::INK_FAINT ), render::align::RIGHT, head.w * 0.45f );

	if ( !debug_source.found ) {

		c.paragraph ( L"The source file is not on this machine at the path the debug info records. The line above still tells you where it stopped.", render::font::UI, math::vec2 ( area.x + 14.0f, list.y + 14.0f ), base::min ( 720.0f, area.w - 28.0f ), ink ( tone::INK_SOFT ) );

		return;

	}

	int32_t total = debug_source.lines.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	float gutter = c.measure ( L"000000", render::font::MONO ) + 30.0f;

	gauge_list ( "dbg_source", list, dbg_source_scroll, total, first, shift, doubled );
	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t row = first + k;
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;
		bool current = static_cast < uint32_t > ( row + 1 ) == debug_spot.line;
		base::writer number;

		if ( current ) {

			c.fill ( math::rect ( list.x, y, list.w, row_h ), 0.0f, ink ( tone::WARNING ).fade ( 0.16f ) );
			c.fill ( math::rect ( list.x, y, 3.0f, row_h ), 0.0f, ink ( tone::WARNING ) );
			c.icon ( icons::FORWARD, math::vec2 ( list.x + 16.0f, ry ), 11.0f, ink ( tone::WARNING ) );

		}

		number.number ( row + 1 );
		c.text ( number.text ( ), render::font::MONO, math::vec2 ( list.x + gutter - 12.0f, ry ), ink ( current ? tone::INK : tone::INK_FAINT ), render::align::RIGHT );
		c.text ( debug_source.lines [ static_cast < size_t > ( row ) ].get ( ), render::font::MONO, math::vec2 ( list.x + gutter, ry ), ink ( tone::INK ), render::align::LEFT, list.w - gutter - 16.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "dbg_source_bar" ), list, dbg_source_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}
