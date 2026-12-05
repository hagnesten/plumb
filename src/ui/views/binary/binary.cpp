#include "ui/views/binary/binary.h"
#include "ui/views/process/process.h"
#include "ui/style/icons/icons.h"
#include "inspect/pe/pe.h"
#include "inspect/elf/elf.h"
#include "inspect/macho/macho.h"
#include "inspect/entropy/entropy.h"
#include "inspect/detect/detect.h"
#include "loader/images/images.h"
#include "base/files/files.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"

const wchar_t* const ui::bin_page_names [ static_cast < int32_t > ( bin_page::COUNT ) ] = { L"Headers", L"Sections", L"Imports", L"Exports", L"Relocations", L"Resources", L"Certificates", L"Debug", L"Notes", L"Signature", L"Entropy", L"Detection", L"Rules" };

const ui::bin_page_set ui::bin_page_sets [ 4 ] = {

	{ 0, { } },
	{ 11, { bin_page::HEADERS, bin_page::SECTIONS, bin_page::IMPORTS, bin_page::EXPORTS, bin_page::RELOCATIONS, bin_page::RESOURCES, bin_page::CERTIFICATES, bin_page::DEBUG, bin_page::ENTROPY, bin_page::DETECTION, bin_page::RULES } },
	{ 9, { bin_page::HEADERS, bin_page::SECTIONS, bin_page::IMPORTS, bin_page::EXPORTS, bin_page::RELOCATIONS, bin_page::NOTES, bin_page::ENTROPY, bin_page::DETECTION, bin_page::RULES } },
	{ 7, { bin_page::HEADERS, bin_page::SECTIONS, bin_page::IMPORTS, bin_page::SIGNATURE, bin_page::ENTROPY, bin_page::DETECTION, bin_page::RULES } },

};

int32_t ui::app::bin_format_of ( ) const {

	inspect::byte_view view { file.data, file.size };

	if ( !file.data || !file.size )
		return static_cast < int32_t > ( bin_format::NONE );

	if ( file.type == loader::format::PE32 || file.type == loader::format::PE64 ) {

		inspect::pe_image image;

		return static_cast < int32_t > ( inspect::open_image ( view, image ) ? bin_format::PE : bin_format::NONE );

	}

	if ( file.type == loader::format::ELF32 || file.type == loader::format::ELF64 ) {

		inspect::elf_image image;

		return static_cast < int32_t > ( inspect::open_elf ( view, image ) ? bin_format::ELF : bin_format::NONE );

	}

	if ( file.type == loader::format::MACHO32 || file.type == loader::format::MACHO64 ) {

		inspect::macho_image image;

		return static_cast < int32_t > ( inspect::open_macho ( view, image ) ? bin_format::MACHO : bin_format::NONE );

	}

	return static_cast < int32_t > ( bin_format::NONE );

}

void ui::app::bin_load_preview ( ) {

	bin_icon = -1;
	bin_have_version = false;
	bin_version = loader::version_data ( );
	bin_manifest.clear ( );

	loader::pe_view view;
	base::list < loader::resource_entry > entries;

	if ( !loader::open_pe ( file.data, file.size, view ) || !loader::list_resources ( view, entries ) )
		return;

	bin_have_version = loader::read_version ( view, entries, bin_version );

	base::list < char > manifest;

	if ( loader::read_manifest ( view, entries, manifest ) ) {

		base::writer line;

		for ( int32_t i = 0; i <= manifest.count ( ) && bin_manifest.count ( ) < 400; i++ ) {

			char c = i < manifest.count ( ) ? manifest [ static_cast < size_t > ( i ) ] : '\n';

			if ( c == '\r' )
				continue;

			bool split = c == '<' && i > 0 && line.size ( ) && line.text ( ) [ line.size ( ) - 1 ] == L'>';

			if ( c == '\n' || split ) {

				if ( line.size ( ) )
					bin_manifest.emplace ( ).set ( line.text ( ) );

				line.clear ( );

				if ( !split )
					continue;

			}

			if ( ( c == ' ' || c == '\t' ) && !line.size ( ) )
				continue;

			line.add ( c == '\t' ? L' ' : static_cast < wchar_t > ( static_cast < uint8_t > ( c ) ) );

		}

	}

#if defined ( _WIN32 )

	loader::picture image;
	loader::picture square;

	if ( !gpu || !loader::best_icon ( view, entries, process_icon_edge, image ) )
		return;

	if ( !proc_thumbs )
		proc_thumbs = gpu->make_thumbs ( process_icon_slots, process_icon_edge );

	if ( !proc_thumbs )
		return;

	loader::scale_square ( image, process_icon_edge, square );
	loader::premultiply ( square );

	if ( gpu->upload_thumb ( bin_icon_slot, square.bgra.data ( ) ) )
		bin_icon = bin_icon_slot;

#endif

}

void ui::app::bin_run_rules ( ) {

	double started = base::seconds ( );
	const wchar_t* path = bin_rules_path.text;
	base::list < char > source;

	if ( path [ 0 ] ) {

		if ( !files::read ( path, source ) ) {

			bin_rules.rules.clear ( );
			bin_rules.problem.set ( L"could not read the rules file" );
			bin_rules.problem_line = 0;
			bin_rules_run = true;

			return;

		}

	} else {

		for ( const char* at = inspect::default_rules; *at; at++ )
			source.push ( *at );

	}

	if ( inspect::compile_rules ( source.data ( ), static_cast < uint64_t > ( source.count ( ) ), bin_rules ) ) {

		uint64_t entry = 0;

		file.offset_of ( file.entry, entry );
		inspect::match_rules ( bin_rules, inspect::byte_view { file.data, file.size }, entry );

	}

	bin_rules_ms = ( base::seconds ( ) - started ) * 1000.0;
	bin_rules_run = true;

}

void ui::app::bin_refresh ( bool force ) {

	bin_format format = static_cast < bin_format > ( bin_format_of ( ) );
	const bin_page_set& set = bin_page_sets [ static_cast < int32_t > ( format ) ];
	bool fresh_file = bin_loaded_data != file.data || bin_loaded_size != file.size;

	if ( fresh_file ) {

		bin_icon = -2;
		bin_rules_run = false;
		bin_entropy.clear ( );
		bin_entropy_data = nullptr;
		bin_scroll = scroller ( );
		bin_pick = -1;

	}

	bool known = false;

	for ( int32_t i = 0; i < set.count; i++ )
		known = known || static_cast < int32_t > ( set.pages [ i ] ) == bin_tab;

	if ( !known )
		bin_tab = static_cast < int32_t > ( bin_page::HEADERS );

	if ( !force && !fresh_file && bin_loaded_tab == bin_tab ) {

		if ( bin_loaded_filter != bin_filter.revision )
			bin_filter_rows ( );

		return;

	}

	bin_loaded_data = file.data;
	bin_loaded_size = file.size;
	bin_loaded_tab = bin_tab;
	bin_report.rows.clear ( );

	inspect::byte_view view { file.data, file.size };
	bin_page page = static_cast < bin_page > ( bin_tab );

	if ( format == bin_format::PE ) {

		inspect::pe_image image;

		inspect::open_image ( view, image );

		switch ( page ) {

			case bin_page::HEADERS: inspect::pe_headers ( image, bin_report ); break;
			case bin_page::SECTIONS: inspect::pe_sections ( image, bin_report ); break;
			case bin_page::ENTROPY: inspect::pe_sections ( image, bin_report ); break;
			case bin_page::IMPORTS: inspect::pe_imports ( image, bin_report ); break;
			case bin_page::EXPORTS: inspect::pe_exports ( image, bin_report ); break;
			case bin_page::RELOCATIONS: inspect::pe_relocations ( image, bin_report ); break;
			case bin_page::RESOURCES: inspect::pe_resource_rows ( image, bin_report ); break;
			case bin_page::CERTIFICATES: inspect::pe_certificates ( image, bin_report ); break;
			case bin_page::DEBUG: inspect::pe_debug ( image, bin_report ); break;
			default: break;

		}

	} else if ( format == bin_format::ELF ) {

		inspect::elf_image image;

		inspect::open_elf ( view, image );

		switch ( page ) {

			case bin_page::HEADERS: inspect::elf_headers ( image, bin_report ); break;
			case bin_page::SECTIONS: inspect::elf_sections ( image, bin_report ); break;
			case bin_page::ENTROPY: inspect::elf_sections ( image, bin_report ); break;
			case bin_page::IMPORTS: inspect::elf_imports ( image, bin_report ); break;
			case bin_page::EXPORTS: inspect::elf_exports ( image, bin_report ); break;
			case bin_page::RELOCATIONS: inspect::elf_relocations ( image, bin_report ); break;
			case bin_page::NOTES: inspect::elf_notes ( image, bin_report ); break;
			default: break;

		}

	} else if ( format == bin_format::MACHO ) {

		inspect::macho_image image;

		inspect::open_macho ( view, image );

		switch ( page ) {

			case bin_page::HEADERS: inspect::macho_headers ( image, bin_report ); break;
			case bin_page::SECTIONS: inspect::macho_sections ( image, bin_report ); break;
			case bin_page::ENTROPY: inspect::macho_sections ( image, bin_report ); break;
			case bin_page::IMPORTS: inspect::macho_imports ( image, bin_report ); break;
			case bin_page::SIGNATURE: inspect::macho_signature ( image, bin_report ); break;
			default: break;

		}

	}

	if ( page == bin_page::DETECTION )
		inspect::detect_report ( view, bin_report );

	if ( page == bin_page::RULES ) {

		if ( !bin_rules_run )
			bin_run_rules ( );

		inspect::rules_report ( bin_rules, bin_report );

	}

	if ( page == bin_page::RESOURCES && bin_icon == -2 )
		bin_load_preview ( );

	if ( page == bin_page::ENTROPY && bin_entropy_data != file.data ) {

		inspect::entropy_blocks ( file.data, file.size, bin_entropy_blocks, bin_entropy );
		bin_entropy_data = file.data;

	}

	float name_w = 0.0f;
	float value_w = 0.0f;
	int32_t measured = 0;

	for ( const inspect::info_row& row : bin_report.rows ) {

		if ( row.kind != inspect::row_kind::FIELD || measured++ > 600 )
			continue;

		name_w = base::max ( name_w, canvas.measure ( row.name.get ( ), render::font::MONO ) );
		value_w = base::max ( value_w, canvas.measure ( row.value.get ( ), render::font::MONO ) );

	}

	bin_name_width = base::clamp ( name_w + 24.0f, 180.0f, 380.0f );
	bin_value_width = base::clamp ( value_w + 24.0f, 96.0f, 340.0f );
	bin_pick = -1;
	bin_filter_rows ( );

}

void ui::app::bin_filter_rows ( ) {

	bin_loaded_filter = bin_filter.revision;
	bin_order.clear ( );

	const wchar_t* needle = bin_filter.text;
	int32_t heading = -1;

	for ( int32_t i = 0; i < bin_report.rows.count ( ); i++ ) {

		const inspect::info_row& row = bin_report.rows [ static_cast < size_t > ( i ) ];

		if ( !needle [ 0 ] ) {

			bin_order.push ( i );

			continue;

		}

		if ( row.kind == inspect::row_kind::HEADING ) {

			heading = text_has ( row.name.get ( ), needle ) ? -2 - i : i;

			continue;

		}

		bool shown = heading <= -2 || text_has ( row.name.get ( ), needle ) || text_has ( row.value.get ( ), needle ) || text_has ( row.meaning.get ( ), needle );

		if ( !shown )
			continue;

		if ( heading >= 0 ) {

			bin_order.push ( heading );
			heading = -1;

		} else if ( heading <= -2 ) {

			bin_order.push ( -2 - heading );
			heading = -100000000;

		}

		bin_order.push ( i );

	}

}

void ui::app::draw_bin_table ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	math::rect heads ( area.x, area.y, area.w, row_h );
	math::rect list ( area.x, heads.bottom ( ), area.w, area.bottom ( ) - heads.bottom ( ) );
	float x_name = list.x + 16.0f;
	float x_offset = x_name + bin_name_width;
	float x_value = x_offset + 92.0f;
	float x_meaning = x_value + bin_value_width;

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Name", render::font::SMALL, math::vec2 ( x_name, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Offset", render::font::SMALL, math::vec2 ( x_offset, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Value", render::font::SMALL, math::vec2 ( x_value, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Meaning", render::font::SMALL, math::vec2 ( x_meaning, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t total = bin_order.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "bin_rows", list, bin_scroll, total, first, shift, doubled );

	if ( picked >= 0 ) {

		bin_pick = picked;

		const inspect::info_row& row = bin_report.rows [ static_cast < size_t > ( bin_order [ static_cast < size_t > ( picked ) ] ) ];

		if ( doubled && row.located && row.kind == inspect::row_kind::FIELD ) {

			go_offset ( row.offset );
			open_document ( view::HEX, focused_pane, now->cursor_address );

		}

	}

	c.push_clip ( list );

	if ( !total )
		c.text ( bin_filter.text [ 0 ] ? L"No rows match the filter." : L"Nothing to show.", render::font::SMALL, math::vec2 ( list.x + 16.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t index = first + k;
		const inspect::info_row& row = bin_report.rows [ static_cast < size_t > ( bin_order [ static_cast < size_t > ( index ) ] ) ];
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;

		if ( row.kind == inspect::row_kind::HEADING ) {

			c.fill ( math::rect ( list.x, y, list.w, row_h ), 0.0f, ink ( tone::PANEL ) );
			c.fill ( math::rect ( list.x, y + row_h - 1.0f, list.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
			c.text ( row.name.get ( ), render::font::SMALL_STRONG, math::vec2 ( x_name, ry ), ink ( tone::INK ), render::align::LEFT, list.w - 32.0f );

			continue;

		}

		if ( index == bin_pick )
			c.fill ( math::rect ( list.x, y, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		if ( row.kind == inspect::row_kind::TEXT ) {

			c.text ( row.name.get ( ), render::font::SMALL, math::vec2 ( x_name, ry ), ink ( tone::INK_SOFT ), render::align::LEFT, list.w - 32.0f );

			continue;

		}

		c.text ( row.name.get ( ), render::font::MONO, math::vec2 ( x_name, ry ), ink ( tone::INK ), render::align::LEFT, bin_name_width - 12.0f );

		if ( row.located ) {

			base::writer position;

			position.hex ( row.offset, 6 );
			c.text ( position.text ( ), render::font::MONO_SMALL, math::vec2 ( x_offset, ry ), ink ( tone::ADDRESS ) );

		}

		c.text ( row.value.get ( ), render::font::MONO, math::vec2 ( x_value, ry ), ink ( tone::NUMBER ), render::align::LEFT, bin_value_width - 12.0f );
		c.text ( row.meaning.get ( ), render::font::SMALL, math::vec2 ( x_meaning, ry ), ink ( tone::INK_SOFT ), render::align::LEFT, list.right ( ) - x_meaning - 18.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "bin_bar" ), list, bin_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void ui::app::draw_bin_entropy ( math::rect area ) {

	render::canvas& c = canvas;
	math::rect plot ( area.x + 52.0f, area.y + 30.0f, area.w - 72.0f, area.h - 66.0f );
	int32_t count = bin_entropy.count ( );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.text ( L"Entropy across the file", render::font::SMALL_STRONG, math::vec2 ( area.x + 16.0f, area.y + 15.0f ), ink ( tone::INK_SOFT ) );

	if ( count <= 0 || plot.w < 40.0f || plot.h < 30.0f )
		return;

	for ( int32_t i = 1; i < static_cast < int32_t > ( file.sections.count ( ) ); i++ ) {

		const loader::section& part = file.sections [ static_cast < size_t > ( i ) ];

		if ( !part.raw || part.offset >= file.size )
			continue;

		float x0 = plot.x + plot.w * static_cast < float > ( static_cast < double > ( part.offset ) / static_cast < double > ( file.size ) );
		float x1 = plot.x + plot.w * static_cast < float > ( static_cast < double > ( base::min ( part.offset + part.raw, file.size ) ) / static_cast < double > ( file.size ) );

		if ( i % 2 == 1 )
			c.fill ( math::rect ( x0, plot.y, x1 - x0, plot.h ), 0.0f, ink ( tone::HOVER ).fade ( 0.55f ) );

		if ( x1 - x0 > 28.0f )
			c.text ( part.name, render::font::TINY, math::vec2 ( x0 + 4.0f, plot.bottom ( ) + 12.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, x1 - x0 - 6.0f );

	}

	for ( int32_t level = 0; level <= 8; level += 2 ) {

		float y = plot.bottom ( ) - plot.h * static_cast < float > ( level ) / 8.0f;
		base::writer label;

		label.number ( level );
		c.fill ( math::rect ( plot.x, y, plot.w, 1.0f ), 0.0f, ink ( level == 0 ? tone::LINE_STRONG : tone::LINE ) );
		c.text ( label.text ( ), render::font::TINY, math::vec2 ( plot.x - 10.0f, y ), ink ( tone::INK_FAINT ), render::align::RIGHT );

	}

	{

		float y = plot.bottom ( ) - plot.h * 7.2f / 8.0f;

		c.fill ( math::rect ( plot.x, y, plot.w, 1.0f ), 0.0f, ink ( tone::WARNING ).fade ( 0.5f ) );
		c.text ( L"packed", render::font::TINY, math::vec2 ( plot.right ( ) - 4.0f, y - 7.0f ), ink ( tone::WARNING ), render::align::RIGHT );

	}

	float step = plot.w / static_cast < float > ( count );
	int32_t hover = -1;

	if ( plot.contains ( mouse ) )
		hover = base::clamp ( static_cast < int32_t > ( ( mouse.x - plot.x ) / step ), 0, count - 1 );

	for ( int32_t i = 0; i < count; i++ ) {

		float value = bin_entropy [ static_cast < size_t > ( i ) ];
		float h = plot.h * value / 8.0f;
		tone shade = value >= 7.2f ? tone::WARNING : tone::ACCENT;

		c.fill ( math::rect ( plot.x + step * static_cast < float > ( i ), plot.bottom ( ) - h, base::max ( step - ( step > 3.0f ? 1.0f : 0.0f ), 1.0f ), h ), 0.0f, ink ( shade ).fade ( i == hover ? 1.0f : 0.78f ) );

	}

	base::writer summary;
	double whole = inspect::shannon ( file.data, file.size );

	summary.add ( L"Whole file " ).fixed ( whole, 3 ).add ( L" bits per byte, " ).add ( inspect::entropy_word ( whole ) ).add ( L"   \x00B7   " ).number ( count ).add ( L" blocks of " ).grouped ( file.size / static_cast < uint64_t > ( count ) ).add ( L" bytes" );

	uint64_t id = make_id ( "bin_entropy" );
	bool hit = interact ( id, plot, state ( id ) );

	if ( hover >= 0 ) {

		uint64_t start = file.size * static_cast < uint64_t > ( hover ) / static_cast < uint64_t > ( count );

		summary.clear ( );
		summary.add ( L"Offset " ).hex ( start, 0 ).add ( L"   entropy " ).fixed ( bin_entropy [ static_cast < size_t > ( hover ) ], 3 ).add ( L"   " ).add ( inspect::entropy_word ( bin_entropy [ static_cast < size_t > ( hover ) ] ) );

		if ( hit ) {

			go_offset ( start );
			open_document ( view::HEX, focused_pane, now->cursor_address );

		}

	}

	c.text ( summary.text ( ), render::font::SMALL, math::vec2 ( area.right ( ) - 20.0f, area.y + 15.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT, area.w * 0.6f );

}

float ui::app::draw_bin_preview ( math::rect area ) {

	render::canvas& c = canvas;
	float h = 168.0f;
	math::rect band ( area.x, area.y, area.w, h );

	c.fill ( band, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( band.x, band.bottom ( ) - 1.0f, band.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	math::rect icon_box ( band.x + 16.0f, band.y + 12.0f, 120.0f, h - 24.0f );
	math::rect version_box ( icon_box.right ( ) + 16.0f, band.y + 12.0f, base::min ( 460.0f, band.w * 0.38f ), h - 24.0f );
	math::rect manifest_box ( version_box.right ( ) + 16.0f, band.y + 12.0f, band.right ( ) - version_box.right ( ) - 32.0f, h - 24.0f );

	c.text ( L"ICON", render::font::TINY, math::vec2 ( icon_box.x, icon_box.y + 6.0f ), ink ( tone::INK_FAINT ) );
	c.fill ( math::rect ( icon_box.x, icon_box.y + 18.0f, 72.0f, 72.0f ), metric::radius, ink ( tone::PANEL ) );

	if ( bin_icon >= 0 ) {

		c.thumb ( math::rect ( icon_box.x + 4.0f, icon_box.y + 22.0f, 64.0f, 64.0f ), 0.0f, bin_icon );
		c.thumb ( math::rect ( icon_box.x + 80.0f, icon_box.y + 22.0f, 32.0f, 32.0f ), 0.0f, bin_icon );
		c.thumb ( math::rect ( icon_box.x + 80.0f, icon_box.y + 60.0f, 16.0f, 16.0f ), 0.0f, bin_icon );

	} else
		c.text ( L"none", render::font::SMALL, math::vec2 ( icon_box.x + 36.0f, icon_box.y + 54.0f ), ink ( tone::INK_FAINT ), render::align::CENTER );

	c.text ( L"VERSION", render::font::TINY, math::vec2 ( version_box.x, version_box.y + 6.0f ), ink ( tone::INK_FAINT ) );

	float y = version_box.y + 26.0f;

	if ( bin_have_version ) {

		if ( bin_version.fixed ) {

			base::text number;

			loader::version_text ( bin_version.file, number );
			c.text ( L"FileVersion", render::font::SMALL, math::vec2 ( version_box.x, y ), ink ( tone::INK_SOFT ) );
			c.text ( number.get ( ), render::font::MONO, math::vec2 ( version_box.x + 130.0f, y ), ink ( tone::NUMBER ) );
			y += 18.0f;

		}

		for ( int32_t i = 0; i < bin_version.keys.count ( ) && y < version_box.bottom ( ) - 4.0f; i++ ) {

			c.text ( bin_version.keys [ static_cast < size_t > ( i ) ].get ( ), render::font::SMALL, math::vec2 ( version_box.x, y ), ink ( tone::INK_SOFT ), render::align::LEFT, 124.0f );
			c.text ( bin_version.values [ static_cast < size_t > ( i ) ].get ( ), render::font::SMALL, math::vec2 ( version_box.x + 130.0f, y ), ink ( tone::INK ), render::align::LEFT, version_box.w - 130.0f );
			y += 18.0f;

		}

	} else
		c.text ( L"No version resource.", render::font::SMALL, math::vec2 ( version_box.x, y ), ink ( tone::INK_FAINT ) );

	c.text ( L"MANIFEST", render::font::TINY, math::vec2 ( manifest_box.x, manifest_box.y + 6.0f ), ink ( tone::INK_FAINT ) );
	c.fill ( math::rect ( manifest_box.x, manifest_box.y + 18.0f, manifest_box.w, manifest_box.h - 18.0f ), metric::radius, ink ( tone::PANEL ) );
	c.push_clip ( math::rect ( manifest_box.x, manifest_box.y + 18.0f, manifest_box.w, manifest_box.h - 18.0f ) );

	y = manifest_box.y + 30.0f;

	if ( bin_manifest.empty ( ) )
		c.text ( L"No manifest.", render::font::SMALL, math::vec2 ( manifest_box.x + 10.0f, y ), ink ( tone::INK_FAINT ) );

	for ( const base::text& line : bin_manifest ) {

		if ( y > manifest_box.bottom ( ) )
			break;

		c.text ( line.get ( ), render::font::MONO_SMALL, math::vec2 ( manifest_box.x + 10.0f, y ), ink ( tone::STRING ), render::align::LEFT, manifest_box.w - 20.0f );
		y += 15.0f;

	}

	c.pop_clip ( );

	return h;

}

void ui::app::draw_binary ( math::rect area ) {

	render::canvas& c = canvas;
	math::rect header ( area.x, area.y, area.w, metric::header );
	math::rect bar ( area.x, header.bottom ( ), area.w, metric::field + 8.0f );
	math::rect body ( area.x, bar.bottom ( ), area.w, area.bottom ( ) - bar.bottom ( ) );
	bin_format format = static_cast < bin_format > ( bin_format_of ( ) );
	const bin_page_set& set = bin_page_sets [ static_cast < int32_t > ( format ) ];

	bin_refresh ( false );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( header.x, header.bottom ( ) - 1.0f, header.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::INFO, math::vec2 ( area.x + 19.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );
	c.text ( L"Binary info", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );

	{

		base::writer about;

		about.add ( file.name.get ( ) ).add ( L"   " ).grouped ( file.size ).add ( L" bytes" );
		c.text ( about.text ( ), render::font::SMALL, math::vec2 ( area.x + 120.0f, header.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, area.w * 0.5f );

	}

	if ( static_cast < bin_page > ( bin_tab ) == bin_page::RULES && bin_rules_run && bin_rules.problem.empty ( ) ) {

		base::writer status;

		status.number ( bin_rules.rules.count ( ) ).add ( L" rules in " ).fixed ( bin_rules_ms, 0 ).add ( L" ms" );
		c.text ( status.text ( ), render::font::SMALL, math::vec2 ( header.right ( ) - 14.0f, header.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT );

	}

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	float x = bar.x + 10.0f;
	float by = bar.y + 4.0f;

	for ( int32_t i = 0; i < set.count; i++ ) {

		int32_t page = static_cast < int32_t > ( set.pages [ i ] );
		float w = c.measure ( bin_page_names [ page ], render::font::SMALL ) + 16.0f;

		if ( gauge_chip ( make_id ( "bin_tab", i ), math::rect ( x, by + 2.0f, w, metric::field - 4.0f ), bin_page_names [ page ], bin_tab == page, true ) ) {

			bin_tab = page;
			bin_scroll = scroller ( );
			set_field_text ( bin_filter, L"" );
			bin_refresh ( true );

		}

		x += w + 2.0f;

	}

	x += 12.0f;

	if ( static_cast < bin_page > ( bin_tab ) == bin_page::RULES ) {

		float fw = base::clamp ( bar.right ( ) - x - 90.0f, 160.0f, 420.0f );

		text_field ( make_id ( "bin_rules_path" ), bin_rules_path, math::rect ( x, by, fw, metric::field ), L"Rules file (empty runs the built-in set)", icons::OPEN_FILE, render::font::UI );
		x += fw + 8.0f;

		float rw = c.measure ( L"Run", render::font::SMALL ) + 20.0f;

		if ( gauge_chip ( make_id ( "bin_rules_run" ), math::rect ( x, by + 2.0f, rw, metric::field - 4.0f ), L"Run", false, true ) ) {

			bin_run_rules ( );
			bin_refresh ( true );

		}

	} else if ( static_cast < bin_page > ( bin_tab ) != bin_page::ENTROPY && x + 120.0f < bar.right ( ) )
		text_field ( make_id ( "bin_filter" ), bin_filter, math::rect ( x, by, base::min ( 240.0f, bar.right ( ) - x - 10.0f ), metric::field ), L"Filter", icons::FILTER, render::font::UI );

	if ( static_cast < bin_page > ( bin_tab ) == bin_page::ENTROPY ) {

		float graph = base::max ( 220.0f, body.h * 0.5f );

		draw_bin_entropy ( math::rect ( body.x, body.y, body.w, graph ) );
		c.fill ( math::rect ( body.x, body.y + graph - 1.0f, body.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
		draw_bin_table ( math::rect ( body.x, body.y + graph, body.w, body.h - graph ) );

		return;

	}

	if ( static_cast < bin_page > ( bin_tab ) == bin_page::RESOURCES ) {

		float used = draw_bin_preview ( body );

		draw_bin_table ( math::rect ( body.x, body.y + used, body.w, body.h - used ) );

		return;

	}

	draw_bin_table ( body );

}
