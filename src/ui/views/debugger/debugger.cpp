#include "ui/views/debugger/debugger.h"
#include "ui/style/icons/icons.h"
#include "debugger/control/session/session.h"
#include "debugger/target/slots/slots.h"
#include "debugger/target/modules/modules.h"
#include "debugger/events/faults/faults.h"
#include "debugger/remote/session/session.h"
#include "debugger/wire/exports/exports.h"
#include "procinfo/model/model.h"
#include "base/reals/reals.h"
#include "base/strings/strings.h"
#include "platform/keys/keys.h"

#if defined ( _WIN32 )
#include "debugger/target/registers/registers.h"
#endif

#if defined ( __linux__ )
const wchar_t* const ui::debug_tab_names [ debug_tab_count ] = { L"Registers", L"Call stack", L"Source", L"Breakpoints", L"Signals", L"Run trace" };
#else
const wchar_t* const ui::debug_tab_names [ debug_tab_count ] = { L"Registers", L"Call stack", L"Source", L"Breakpoints", L"Exceptions", L"Run trace" };
#endif

const wchar_t* const ui::debug_kind_names [ 4 ] = { L"Code", L"Write", L"Access", L"Execute" };

const ui::flag_bit ui::flag_bits [ 9 ] = { { L"CF", 0 }, { L"PF", 2 }, { L"AF", 4 }, { L"ZF", 6 }, { L"SF", 7 }, { L"TF", 8 }, { L"IF", 9 }, { L"DF", 10 }, { L"OF", 11 } };

int32_t ui::app::debug_register_count ( ) const {

	return debugger::snapshot_rows ( debug_state );

}

const wchar_t* ui::app::register_label ( int32_t slot ) const {

#if defined ( _WIN32 )

	if ( debug_state.set == debugger::register_set::X86 && debugger::features_supported ( ) )
		return debugger::register_name ( slot, debug_state.wide );

#endif

	return debugger::snapshot_register_name ( debug_state, slot );

}

bool ui::app::debug_location ( const wchar_t* text, base::text& module, uint64_t& offset, uint64_t& absolute ) {

	module.set ( L"" );
	offset = 0;
	absolute = 0;

	while ( *text == L' ' )
		text++;

	const wchar_t* plus = nullptr;
	bool dotted = false;

	for ( const wchar_t* at = text; *at; at++ ) {

		if ( *at == L'+' && !plus )
			plus = at;

		if ( *at == L'.' )
			dotted = true;

	}

	if ( plus && dotted ) {

		wchar_t name [ 260 ];
		int32_t length = 0;

		for ( const wchar_t* at = text; at < plus && length < 259; at++ )
			name [ length++ ] = *at;

		while ( length > 0 && name [ length - 1 ] == L' ' )
			length--;

		name [ length ] = 0;

		const wchar_t* digits = plus + 1;

		while ( *digits == L' ' )
			digits++;

		if ( digits [ 0 ] == L'0' && ( digits [ 1 ] == L'x' || digits [ 1 ] == L'X' ) )
			digits += 2;

		uint64_t value = 0;
		bool any = false;

		for ( ; *digits; digits++ ) {

			wchar_t c = *digits;
			int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1 ) );

			if ( digit < 0 )
				return false;

			value = value * 16 + static_cast < uint64_t > ( digit );
			any = true;

		}

		if ( !any )
			return false;

		module.set ( name );
		offset = value;

		base::list < debugger::module_info > found;

		debugger::modules ( found );

		for ( const debugger::module_info& item : found ) {

			if ( base::compare_folded ( procinfo::leaf_name ( item.path ), name ) == 0 )
				absolute = item.base + value;

		}

		return true;

	}

	uint64_t named = 0;

	if ( !parse_address ( text, named ) )
		return false;

	if ( debug_state.image_base && named >= debug_state.image_base && named - debug_state.image_base < file.high ( ) - file.base ) {

		offset = named - debug_state.image_base;
		absolute = named;

	} else if ( named >= file.base && named < file.high ( ) ) {

		offset = named - file.base;
		absolute = debug_state.image_base ? debug_state.image_base + offset : 0;

	} else {

		base::list < debugger::module_info > found;

		debugger::modules ( found );
		absolute = named;

		for ( const debugger::module_info& item : found ) {

			if ( named >= item.base && named - item.base < item.size ) {

				module.set ( procinfo::leaf_name ( item.path ) );
				offset = named - item.base;

			}

		}

		if ( module.empty ( ) )
			return false;

	}

	return true;

}

void ui::app::debug_apply ( ) {

	debugger::set_point_specs ( dbg_specs.data ( ), dbg_specs.count ( ) );
	debugger::set_exception_rules ( dbg_rules.data ( ), dbg_rules.count ( ) );

}

void ui::app::debug_add_point ( ) {

	wchar_t text [ 257 ];

	base::copy_text ( dbg_location.text, text, base::min ( dbg_location.length + 1, 257 ) );
	text [ dbg_location.length ] = 0;

	base::text module;
	uint64_t offset = 0;
	uint64_t absolute = 0;

	if ( !debug_location ( text, module, offset, absolute ) ) {

		dbg_status.set ( L"Type a location like kernel32.dll+1A2B0, a hex address or a function name." );

		return;

	}

	if ( dbg_kind != 0 ) {

		if ( !absolute ) {

			dbg_status.set ( L"Memory breakpoints need a running process to resolve the address." );

			return;

		}

		const wchar_t* spec_text = dbg_kind == 1 ? L"w 4" : ( dbg_kind == 2 ? L"rw 4" : L"x" );

		if ( set_hardware_point ( absolute - debug_state.image_base + file.base, spec_text ) )
			dbg_status.set ( base::writer ( ).add ( L"Hardware breakpoint set at " ).hex ( absolute ).text ( ) );

		return;

	}

	remember_undo ( );

	debugger::point_spec& made = dbg_specs.emplace ( );
	wchar_t condition [ 257 ];
	wchar_t log_text [ 257 ];

	base::copy_text ( dbg_condition.text, condition, base::min ( dbg_condition.length + 1, 257 ) );
	condition [ dbg_condition.length ] = 0;
	base::copy_text ( dbg_log.text, log_text, base::min ( dbg_log.length + 1, 257 ) );
	log_text [ dbg_log.length ] = 0;
	made.module.set ( module.get ( ) );
	made.offset = offset;
	made.kind = debugger::point_kind::CODE;
	made.condition.set ( condition );
	made.log.set ( log_text );
	made.log_only = dbg_log_only && dbg_log.length > 0;
	debug_apply ( );
	changed ( );

	base::writer line;

	line.add ( made.log_only ? L"Logging breakpoint at " : L"Breakpoint at " );

	if ( !made.module.empty ( ) )
		line.add ( made.module.get ( ) ).add ( L"+" );

	line.hex ( offset );

	if ( !made.condition.empty ( ) )
		line.add ( L" when " ).add ( made.condition.get ( ) );

	dbg_status.set ( line.text ( ) );

}

void ui::app::debug_begin_edit ( int32_t row ) {

	base::writer text;

	if ( row < 18 )
		text.hex ( debug_state.registers [ row ] );
	else {

		int32_t vector = row - 19;

		for ( int32_t i = 0; i < ( debug_state.avx ? 32 : 16 ); i++ ) {

			if ( i && !( i % 4 ) )
				text.add ( L" " );

			text.hex ( debug_state.vectors [ vector ] [ i ], 2 );

		}

	}

	dbg_edit_row = row;
	set_field_text ( dbg_value, text.text ( ) );
	focus_field ( make_id ( "dbg_value" ), dbg_value, true );

}

void ui::app::debug_finish_edit ( ) {

	int32_t row = dbg_edit_row;

	dbg_edit_row = -1;
	focus_id = 0;
	focused_field = nullptr;

	wchar_t text [ 257 ];

	base::copy_text ( dbg_value.text, text, base::min ( dbg_value.length + 1, 257 ) );
	text [ dbg_value.length ] = 0;

	if ( row < 18 ) {

		uint64_t value = 0;
		bool any = false;
		const wchar_t* at = text;

		if ( at [ 0 ] == L'0' && ( at [ 1 ] == L'x' || at [ 1 ] == L'X' ) )
			at += 2;

		for ( ; *at; at++ ) {

			wchar_t c = *at;
			int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1 ) );

			if ( digit < 0 )
				continue;

			value = value * 16 + static_cast < uint64_t > ( digit );
			any = true;

		}

		if ( any && !debugger::write_register ( row, value ) )
			dbg_status.set ( L"The register could not be written." );

		return;

	}

	uint8_t bytes [ 32 ] = { };
	int32_t count = 0;
	int32_t nibble = 0;

	for ( const wchar_t* at = text; *at && count < 32; at++ ) {

		wchar_t c = *at;
		int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1 ) );

		if ( digit < 0 )
			continue;

		bytes [ count ] = static_cast < uint8_t > ( ( bytes [ count ] << 4 ) | digit );

		if ( ++nibble == 2 ) {

			nibble = 0;
			count++;

		}

	}

	if ( count && !debugger::write_vector ( row - 19, bytes, count ) )
		dbg_status.set ( L"The vector register could not be written." );

}

void ui::app::debug_start_trace ( ) {

	wchar_t text [ 64 ];
	int64_t steps = 0;

	base::copy_text ( dbg_steps.text, text, base::min ( dbg_steps.length + 1, 64 ) );
	text [ dbg_steps.length ] = 0;

	for ( const wchar_t* at = text; *at; at++ ) {

		if ( *at >= L'0' && *at <= L'9' )
			steps = steps * 10 + ( *at - L'0' );

	}

	if ( steps <= 0 )
		steps = 100000;

	base::writer path;

	project_beside ( path );

	int32_t cut = path.size ( );

	while ( cut > 0 && path.text ( ) [ cut - 1 ] != L'.' )
		cut--;

	base::writer target;

	for ( int32_t i = 0; i < ( cut > 0 ? cut - 1 : path.size ( ) ); i++ )
		target.add ( path.text ( ) [ i ] );

	target.add ( L"_trace.txt" );

	if ( debug_state.state != debugger::status::PAUSED ) {

		dbg_status.set ( L"Pause the program first. The trace starts from where it stopped." );

		return;

	}

	if ( debugger::start_trace ( steps, target.text ( ) ) )
		dbg_status.set ( base::writer ( ).add ( L"Tracing up to " ).grouped ( static_cast < uint64_t > ( steps ) ).add ( L" instructions into " ).add ( target.text ( ) ).text ( ) );
	else
		dbg_status.set ( L"The run trace could not start." );

}

void ui::app::draw_debug_registers ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	bool paused = debug_state.state == debugger::status::PAUSED;
	bool editable = paused && debugger::features_supported ( ) && debug_state.set == debugger::register_set::X86;
	bool x86 = debug_state.set == debugger::register_set::X86;
	int32_t general = x86 ? 18 : debug_register_count ( );
	int32_t vectors = x86 ? debug_state.vector_count : 0;
	int32_t total = paused ? general + 1 + vectors : 0;
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "dbg_registers", area, dbg_scroll, total, first, shift, doubled );
	float x_name = area.x + 14.0f;
	float x_value = x_name + adv * 8.0f;
	float x_note = x_value + adv * ( debug_state.avx ? 74.0f : 40.0f );

	if ( dbg_edit_row >= 0 && focus_id != make_id ( "dbg_value" ) )
		dbg_edit_row = -1;

	if ( picked >= 0 ) {

		dbg_pick = picked;

		if ( picked == general && x86 && editable && mouse.x >= x_value ) {

			uint64_t flags = debug_state.registers [ 17 ];
			float fx = x_value;

			for ( const flag_bit& item : flag_bits ) {

				float w = adv * 4.0f;

				if ( mouse.x >= fx && mouse.x < fx + w )
					debugger::write_register ( 17, flags ^ ( 1ull << item.bit ) );

				fx += w;

			}

		} else if ( doubled && editable && mouse.x >= x_value && picked != general ) {

			if ( picked < 18 && x86 && register_label ( picked ) [ 0 ] )
				debug_begin_edit ( picked );
			else if ( picked > general )
				debug_begin_edit ( picked - general - 1 + 19 );

		}

	}

	c.push_clip ( area );

	if ( !paused )
		c.text ( debug_state.state == debugger::status::RUNNING ? L"The program is running. Pause it (F12) to read and edit registers." : L"Start or attach the debugger to see registers.", render::font::SMALL, math::vec2 ( area.x + 14.0f, area.y + 14.0f ), ink ( tone::INK_FAINT ) );

	for ( int32_t k = 0; k < static_cast < int32_t > ( area.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t row = first + k;
		float y = area.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;

		if ( row == dbg_pick )
			c.fill ( math::rect ( area.x, y, area.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		if ( row < general ) {

			int32_t slot = x86 ? row : debugger::snapshot_index ( debug_state, row );
			const wchar_t* name = register_label ( slot );

			if ( !name [ 0 ] )
				continue;

			base::writer value;
			base::writer note;
			uint64_t number = debug_state.registers [ slot ];

			value.hex ( number, debug_state.wide ? 16 : 8 );
			describe_pointer ( number, note );
			c.text ( name, render::font::MONO, math::vec2 ( x_name, ry ), ink ( tone::INK_SOFT ) );

			if ( dbg_edit_row == row ) {

				if ( text_field ( make_id ( "dbg_value" ), dbg_value, math::rect ( x_value - 6.0f, y, adv * 22.0f, row_h ), L"Hex value", 0, render::font::MONO ) )
					debug_finish_edit ( );

			} else
				c.text ( value.text ( ), render::font::MONO, math::vec2 ( x_value, ry ), slot == ( x86 ? 16 : debugger::snapshot_register_find ( debug_state, L"PC" ) ) ? ink ( tone::WARNING ) : ink ( tone::NUMBER ) );

			if ( note.size ( ) )
				c.text ( note.text ( ), render::font::MONO, math::vec2 ( x_value + adv * 22.0f, ry ), ink ( tone::FUNCTION ), render::align::LEFT, area.right ( ) - x_value - adv * 22.0f - 16.0f );

			continue;

		}

		if ( row == general ) {

			c.text ( L"Flags", render::font::MONO, math::vec2 ( x_name, ry ), ink ( tone::INK_SOFT ) );

			if ( !x86 )
				continue;

			float fx = x_value;

			for ( const flag_bit& item : flag_bits ) {

				bool on = ( debug_state.registers [ 17 ] >> item.bit ) & 1;
				math::rect chip ( fx, y + 2.0f, adv * 4.0f - 3.0f, row_h - 4.0f );

				c.fill ( chip, metric::radius, on ? ink ( tone::ACCENT_SOFT ) : render::color ( 0.0f, 0.0f, 0.0f, 0.0f ) );
				c.text ( item.name, render::font::MONO, chip.center ( ), on ? ink ( tone::INK ) : ink ( tone::INK_FAINT ), render::align::CENTER );
				fx += adv * 4.0f;

			}

			base::writer mxcsr;

			mxcsr.add ( L"MXCSR " ).hex ( debug_state.mxcsr, 8 );
			c.text ( mxcsr.text ( ), render::font::MONO, math::vec2 ( fx + adv * 2.0f, ry ), ink ( tone::INK_SOFT ) );

			continue;

		}

		int32_t vector = row - general - 1;
		int32_t width = debug_state.avx ? 32 : 16;
		base::writer name;
		base::writer value;
		base::writer note;

		name.add ( debug_state.avx ? L"YMM" : L"XMM" ).number ( vector );

		for ( int32_t i = 0; i < width; i++ ) {

			if ( i && !( i % 4 ) )
				value.add ( L" " );

			value.hex ( debug_state.vectors [ vector ] [ i ], 2 );

		}

		float room = area.right ( ) - x_note - 16.0f;

		for ( int32_t i = 0; i < 4; i++ ) {

			float lane = 0.0f;
			wchar_t text [ 48 ];

			__builtin_memcpy ( &lane, debug_state.vectors [ vector ] + i * 4, 4 );
			base::real_text ( lane, true, text, 48 );

			if ( ( static_cast < float > ( note.size ( ) + base::text_length ( text ) ) + ( i ? 2.0f : 0.0f ) ) * adv > room )
				break;

			if ( i )
				note.add ( L"  " );

			note.add ( text );

		}

		c.text ( name.text ( ), render::font::MONO, math::vec2 ( x_name, ry ), ink ( tone::INK_SOFT ) );

		if ( dbg_edit_row == vector + 19 ) {

			if ( text_field ( make_id ( "dbg_value" ), dbg_value, math::rect ( x_value - 6.0f, y, x_note - x_value, row_h ), L"Bytes in memory order", 0, render::font::MONO ) )
				debug_finish_edit ( );

		} else
			c.text ( value.text ( ), render::font::MONO, math::vec2 ( x_value, ry ), ink ( tone::BYTES ) );

		c.text ( note.text ( ), render::font::MONO, math::vec2 ( x_note, ry ), ink ( tone::NUMBER ), render::align::LEFT, area.right ( ) - x_note - 16.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "dbg_registers_bar" ), area, dbg_scroll, static_cast < float > ( total ) + 1.0f, area.h / row_h );

}

void ui::app::frame_symbol ( uint64_t pc, int32_t row, base::writer& out ) const {

	uint64_t lookup = row ? pc - 1 : pc;
	uint64_t span = file.high ( ) - file.base;

	if ( db && analysis_applied && debug_state.image_base && lookup >= debug_state.image_base && lookup - debug_state.image_base < span ) {

		int32_t index = db->function_at ( lookup - debug_state.image_base + file.base );
		wchar_t name [ 200 ];

		if ( index >= 0 && symbol_name ( db->functions [ static_cast < size_t > ( index ) ].start, true, name, 200 ) ) {

			uint64_t offset = pc - debug_state.image_base + file.base - db->functions [ static_cast < size_t > ( index ) ].start;

			out.add ( file.name.get ( ) ).add ( L"!" ).add ( name );

			if ( offset )
				out.add ( L"+" ).hex ( offset );

			return;

		}

	}

	if ( !debugger::remote::engaged ( ) && debugger::name_frame ( pc, out ) )
		return;

	describe_pointer ( pc, out );

}

void ui::app::draw_debug_stack ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	bool paused = debug_state.state == debugger::status::PAUSED;
	int32_t total = paused ? debug_state.frame_count : 0;
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	math::rect heads ( area.x, area.y, area.w, row_h );
	math::rect list ( area.x, heads.bottom ( ), area.w, area.bottom ( ) - heads.bottom ( ) );
	float x_index = list.x + 14.0f;
	float x_pc = x_index + adv * 5.0f;
	float x_sp = x_pc + adv * 18.0f;
	float x_kind = x_sp + adv * 18.0f;
	float x_symbol = x_kind + adv * 9.0f;

	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"#", render::font::SMALL, math::vec2 ( x_index, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Address", render::font::SMALL, math::vec2 ( x_pc, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Stack", render::font::SMALL, math::vec2 ( x_sp, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Found by", render::font::SMALL, math::vec2 ( x_kind, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Symbol", render::font::SMALL, math::vec2 ( x_symbol, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t picked = gauge_list ( "dbg_frames", list, dbg_scroll, total, first, shift, doubled );

	if ( picked >= 0 ) {

		dbg_pick = picked;
		dbg_frame = picked;

		if ( doubled && locate_source ( debug_state.frames [ picked ].pc - ( picked > 0 ? 1 : 0 ), debug_spot ) ) {

			debug_spot_pc = 0;
			dbg_tab = debug_source_tab;

		} else if ( doubled && debug_state.image_base ) {

			uint64_t pc = debug_state.frames [ picked ].pc;
			uint64_t span = file.high ( ) - file.base;

			if ( pc >= debug_state.image_base && pc - debug_state.image_base < span )
				go ( pc - debug_state.image_base + file.base, true );

		}

	}

	c.push_clip ( list );

	if ( !total )
		c.text ( paused ? L"No frames could be walked from here." : L"Pause the program to see its call stack.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t row = first + k;
		const debugger::frame_entry& frame = debug_state.frames [ row ];
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;
		base::writer index;
		base::writer pc;
		base::writer sp;
		base::writer symbol;

		if ( row == dbg_pick )
			c.fill ( math::rect ( list.x, y, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		index.number ( row );
		pc.hex ( frame.pc, debug_state.wide ? 16 : 8 );
		sp.hex ( frame.sp, debug_state.wide ? 16 : 8 );
		frame_symbol ( frame.pc, row, symbol );
		c.text ( index.text ( ), render::font::MONO, math::vec2 ( x_index, ry ), ink ( tone::INK_FAINT ) );
		c.text ( pc.text ( ), render::font::MONO, math::vec2 ( x_pc, ry ), ink ( tone::ADDRESS ) );
		c.text ( sp.text ( ), render::font::MONO, math::vec2 ( x_sp, ry ), ink ( tone::NUMBER ) );
		c.text ( row == 0 ? L"current" : ( frame.from_tables ? L"unwind" : L"return" ), render::font::SMALL, math::vec2 ( x_kind, ry ), ink ( tone::INK_SOFT ) );
		c.text ( symbol.text ( ), render::font::MONO, math::vec2 ( x_symbol, ry ), ink ( tone::FUNCTION ), render::align::LEFT, list.right ( ) - x_symbol - 16.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "dbg_frames_bar" ), list, dbg_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void ui::app::draw_debug_points ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float row = metric::field;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	math::rect form ( area.x, area.y, area.w, row * 2.0f + 14.0f );
	float x = form.x + 10.0f;
	float y = form.y + 4.0f;

	c.fill ( form, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( form.x, form.bottom ( ) - 1.0f, form.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( text_field ( make_id ( "dbg_location" ), dbg_location, math::rect ( x, y, 300.0f, row ), L"kernel32.dll+1A2B0, 7FF6..., or a name", 0, render::font::MONO ) )
		debug_add_point ( );

	x += 308.0f;

	for ( int32_t i = 0; i < 4; i++ ) {

		float w = c.measure ( debug_kind_names [ i ], render::font::SMALL ) + 16.0f;

		if ( gauge_chip ( make_id ( "dbg_kind", i ), math::rect ( x, y + 2.0f, w, row - 4.0f ), debug_kind_names [ i ], dbg_kind == i, true ) )
			dbg_kind = i;

		x += w + 2.0f;

	}

	y += row + 4.0f;
	x = form.x + 10.0f;
	text_field ( make_id ( "dbg_condition" ), dbg_condition, math::rect ( x, y, 220.0f, row ), L"Condition, like rcx == 0x10", 0, render::font::MONO );
	x += 228.0f;
	text_field ( make_id ( "dbg_log" ), dbg_log, math::rect ( x, y, 300.0f, row ), L"Log, like rcx={rcx} at {[rsp]}", 0, render::font::MONO );
	x += 308.0f;
	gauge_toggle ( make_id ( "dbg_log_only" ), x, y, row, L"Log and continue", dbg_log_only, dbg_kind == 0 );

	if ( button ( make_id ( "dbg_add" ), math::rect ( x + 6.0f, y, 80.0f, row ), L"Add", 0, true ) )
		debug_add_point ( );

	math::rect heads ( area.x, form.bottom ( ), area.w, row_h );
	math::rect list ( area.x, heads.bottom ( ), area.w, area.bottom ( ) - heads.bottom ( ) );
	float x_where = list.x + 14.0f;
	float x_kind = x_where + adv * 30.0f;
	float x_condition = x_kind + adv * 10.0f;
	float x_log = x_condition + adv * 24.0f;

	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Location", render::font::SMALL, math::vec2 ( x_where, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Kind", render::font::SMALL, math::vec2 ( x_kind, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Condition", render::font::SMALL, math::vec2 ( x_condition, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Log", render::font::SMALL, math::vec2 ( x_log, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t hardware_count = 0;

	for ( int32_t i = 0; i < 4; i++ )
		hardware_count += hardware_points [ i ].used ? 1 : 0;

	int32_t total = breakpoints.count ( ) + dbg_specs.count ( ) + hardware_count;
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "dbg_points", list, dbg_scroll, total, first, shift, doubled );

	if ( picked >= 0 )
		dbg_pick = picked;

	auto remove_pick = [ & ] ( ) {

		if ( dbg_pick < 0 || dbg_pick >= total )
			return;

		remember_undo ( );

		if ( dbg_pick < breakpoints.count ( ) ) {

			breakpoints.remove_at ( static_cast < size_t > ( dbg_pick ) );
			sync_breakpoints ( );

		} else if ( dbg_pick < breakpoints.count ( ) + dbg_specs.count ( ) ) {

			dbg_specs.remove_at ( static_cast < size_t > ( dbg_pick - breakpoints.count ( ) ) );
			debug_apply ( );

		} else {

			int32_t want = dbg_pick - breakpoints.count ( ) - dbg_specs.count ( );

			for ( int32_t i = 0; i < 4; i++ ) {

				if ( hardware_points [ i ].used && want-- == 0 ) {

					hardware_points [ i ] = debugger::hardware_point ( );
					sync_hardware ( );

					break;

				}

			}

		}

		changed ( );
		dbg_pick = base::min ( dbg_pick, total - 2 );

	};

	for ( uint32_t code : keys ) {

		if ( code == keys::DELETE_KEY && !focused_field )
			remove_pick ( );

	}

	c.push_clip ( list );

	if ( !total )
		c.text ( L"No breakpoints. F2 sets one at the cursor; the form above takes module offsets, conditions and log text.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t index = first + k;
		float ry = list.y + static_cast < float > ( k ) * row_h - shift + row_h * 0.5f;
		base::writer where;
		const wchar_t* kind = L"Code";
		const wchar_t* condition = L"";
		const wchar_t* log_text = L"";

		if ( index == dbg_pick )
			c.fill ( math::rect ( list.x, ry - row_h * 0.5f, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		if ( index < breakpoints.count ( ) ) {

			uint64_t address = breakpoints [ static_cast < size_t > ( index ) ];
			wchar_t name [ 200 ];

			where.hex ( address );

			if ( symbol_name ( address, true, name, 200 ) )
				where.add ( L"  " ).add ( name );

			for ( const user_name& item : conditions ) {

				if ( item.address == address )
					condition = item.text.get ( );

			}

		} else if ( index < breakpoints.count ( ) + dbg_specs.count ( ) ) {

			const debugger::point_spec& item = dbg_specs [ static_cast < size_t > ( index - breakpoints.count ( ) ) ];

			if ( !item.module.empty ( ) )
				where.add ( item.module.get ( ) ).add ( L"+" );
			else
				where.add ( file.name.get ( ) ).add ( L"+" );

			where.hex ( item.offset );
			kind = item.log_only ? L"Log" : L"Code";
			condition = item.condition.get ( );
			log_text = item.log.get ( );

		} else {

			int32_t want = index - breakpoints.count ( ) - dbg_specs.count ( );

			for ( int32_t i = 0; i < 4; i++ ) {

				if ( !hardware_points [ i ].used || want-- != 0 )
					continue;

				where.add ( file.name.get ( ) ).add ( L"+" ).hex ( hardware_points [ i ].rva );
				kind = hardware_points [ i ].kind == debugger::watch_kind::WRITE ? L"Write" : ( hardware_points [ i ].kind == debugger::watch_kind::ACCESS ? L"Access" : L"Execute" );

			}

		}

		c.text ( where.text ( ), render::font::MONO, math::vec2 ( x_where, ry ), ink ( tone::ADDRESS ), render::align::LEFT, x_kind - x_where - 8.0f );
		c.text ( kind, render::font::SMALL, math::vec2 ( x_kind, ry ), ink ( tone::INK_SOFT ) );
		c.text ( condition ? condition : L"", render::font::MONO, math::vec2 ( x_condition, ry ), ink ( tone::NUMBER ), render::align::LEFT, x_log - x_condition - 8.0f );
		c.text ( log_text, render::font::MONO, math::vec2 ( x_log, ry ), ink ( tone::STRING ), render::align::LEFT, list.right ( ) - x_log - 16.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "dbg_points_bar" ), list, dbg_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void ui::app::draw_debug_faults ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	math::rect form ( area.x, area.y, area.w, metric::field + 8.0f );

	c.fill ( form, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( form.x, form.bottom ( ) - 1.0f, form.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	bool signals = debugger::fault_codes_are_signals;
	bool add = text_field ( make_id ( "dbg_code" ), dbg_code, math::rect ( form.x + 10.0f, form.y + 4.0f, 180.0f, metric::field ), signals ? L"Signal number, like 34" : L"Exception code, like C0000005", 0, render::font::MONO );

	if ( button ( make_id ( "dbg_code_add" ), math::rect ( form.x + 196.0f, form.y + 4.0f, 80.0f, metric::field ), L"Add", 0, false ) || add ) {

		uint64_t code = 0;
		uint64_t radix = signals ? 10 : 16;

		for ( int32_t i = 0; i < dbg_code.length; i++ ) {

			wchar_t ch = dbg_code.text [ i ];
			int32_t digit = ch >= L'0' && ch <= L'9' ? ch - L'0' : ( !signals && ch >= L'a' && ch <= L'f' ? ch - L'a' + 10 : ( !signals && ch >= L'A' && ch <= L'F' ? ch - L'A' + 10 : -1 ) );

			if ( digit >= 0 )
				code = code * radix + static_cast < uint64_t > ( digit );

		}

		if ( signals && code > 64 )
			code = 0;

		bool exists = false;

		for ( const debugger::exception_rule& item : dbg_rules )
			exists = exists || item.code == static_cast < uint32_t > ( code );

		if ( code && !exists ) {

			debugger::exception_rule& made = dbg_rules.emplace ( );

			made.code = static_cast < uint32_t > ( code );
			made.mode = debugger::default_mode ( made.code );
			debug_apply ( );
			changed ( );

		}

		set_field_text ( dbg_code, L"" );

	}

	const wchar_t* help = debugger::fault_codes_are_signals ? L"Second chance stops only when no handler would catch it. Handle swallows it." : L"Second chance stops only when the program does not handle it. Handle swallows it.";

	c.text ( help, render::font::SMALL, math::vec2 ( form.x + 290.0f, form.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, form.w - 300.0f );

	math::rect list ( area.x, form.bottom ( ), area.w, area.bottom ( ) - form.bottom ( ) );
	base::list < uint32_t > codes;

	for ( const debugger::fault_name& item : debugger::fault_names )
		codes.push ( item.code );

	for ( const debugger::exception_rule& item : dbg_rules ) {

		bool known = false;

		for ( uint32_t code : codes )
			known = known || code == item.code;

		if ( !known )
			codes.push ( item.code );

	}

	int32_t total = codes.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	float x_code = list.x + 14.0f;
	float x_name = x_code + adv * ( debugger::fault_codes_are_signals ? 5.0f : 11.0f );
	float widest = 0.0f;

	for ( uint32_t code : codes )
		widest = base::max ( widest, c.measure ( debugger::fault_label ( code ), render::font::UI ) );

	float x_modes = x_name + base::max ( widest + 24.0f, adv * 20.0f );

	gauge_list ( "dbg_faults", list, dbg_scroll, total, first, shift, doubled );
	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		uint32_t code = codes [ static_cast < size_t > ( first + k ) ];
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;
		debugger::fault_mode mode = debugger::default_mode ( code );
		int32_t rule = -1;
		base::writer text;

		for ( int32_t i = 0; i < dbg_rules.count ( ); i++ ) {

			if ( dbg_rules [ static_cast < size_t > ( i ) ].code == code ) {

				mode = dbg_rules [ static_cast < size_t > ( i ) ].mode;
				rule = i;

			}

		}

		if ( debugger::fault_codes_are_signals )
			text.number ( static_cast < int32_t > ( code ) );
		else
			text.hex ( code, 8 );

		c.text ( text.text ( ), render::font::MONO, math::vec2 ( x_code, ry ), ink ( tone::NUMBER ) );
		c.text ( debugger::fault_label ( code ), render::font::UI, math::vec2 ( x_name, ry ), ink ( tone::INK ) );

		float mx = x_modes;

		for ( int32_t m = 0; m < 4; m++ ) {

			float w = c.measure ( debugger::fault_mode_names [ m ], render::font::SMALL ) + 16.0f;

			if ( gauge_chip ( make_id ( "dbg_mode", static_cast < int64_t > ( code ) * 4 + m ), math::rect ( mx, y + 2.0f, w, row_h - 4.0f ), debugger::fault_mode_names [ m ], static_cast < int32_t > ( mode ) == m, true ) ) {

				if ( rule < 0 ) {

					dbg_rules.emplace ( ).code = code;
					rule = dbg_rules.count ( ) - 1;

				}

				dbg_rules [ static_cast < size_t > ( rule ) ].mode = static_cast < debugger::fault_mode > ( m );
				debug_apply ( );
				changed ( );

			}

			mx += w + 2.0f;

		}

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "dbg_faults_bar" ), list, dbg_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void ui::app::draw_debug_trace ( math::rect area ) {

	render::canvas& c = canvas;
	float x = area.x + 14.0f;
	float y = area.y + 12.0f;

	c.text ( L"Steps", render::font::SMALL, math::vec2 ( x, y + metric::field * 0.5f ), ink ( tone::INK_FAINT ) );

	if ( !dbg_steps.length )
		set_field_text ( dbg_steps, L"100000" );

	if ( text_field ( make_id ( "dbg_steps" ), dbg_steps, math::rect ( x + 44.0f, y, 140.0f, metric::field ), L"100000", 0, render::font::MONO ) )
		debug_start_trace ( );

	if ( button ( make_id ( "dbg_trace" ), math::rect ( x + 192.0f, y, 110.0f, metric::field ), debug_state.trace_left ? L"Tracing" : L"Start trace", 0, debug_state.state == debugger::status::PAUSED ) )
		debug_start_trace ( );

	y += metric::field + 16.0f;
	c.paragraph ( debugger::fault_codes_are_signals ? L"Single-steps the paused thread and writes one line per instruction: address, bytes, the instruction and every register it changed. It stops after the step count, at a breakpoint or at a signal set to Break, and the file lands next to the binary." : L"Single-steps the paused thread and writes one line per instruction: address, bytes, the instruction and every register it changed. It stops after the step count, at a breakpoint or at an exception, and the file lands next to the binary.", render::font::UI, math::vec2 ( x, y ), area.right ( ) - x - 14.0f, ink ( tone::INK_SOFT ) );

	if ( debug_state.trace_left ) {

		base::writer line;

		line.grouped ( static_cast < uint64_t > ( debug_state.trace_left ) ).add ( L" steps left" );
		c.text ( line.text ( ), render::font::MONO, math::vec2 ( x, y + 70.0f ), ink ( tone::WARNING ) );

	}

}

void ui::app::draw_debugger ( math::rect area ) {

	render::canvas& c = canvas;
	math::rect header ( area.x, area.y, area.w, metric::header );
	math::rect bar ( area.x, header.bottom ( ), area.w, metric::field + 8.0f );
	math::rect body ( area.x, bar.bottom ( ), area.w, area.bottom ( ) - bar.bottom ( ) );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( header.x, header.bottom ( ) - 1.0f, header.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::BOLT, math::vec2 ( area.x + 19.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );
	c.text ( L"Debugger", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );

	base::writer state;

	if ( debug_state.state == debugger::status::PAUSED )
		state.add ( debug_state.note ).add ( L" at " ).hex ( debug_state.pc ).add ( L", thread " ).number ( debug_state.thread_id );
	else if ( debug_state.state == debugger::status::RUNNING )
		state.add ( L"Running" );
	else
		state.add ( L"Not debugging. F9 starts the program, Ctrl+Alt+P attaches." );

	c.text ( state.text ( ), render::font::SMALL, math::vec2 ( area.x + 102.0f, header.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, header.w * 0.5f );

	if ( !dbg_status.empty ( ) )
		c.text ( dbg_status.get ( ), render::font::SMALL, math::vec2 ( header.right ( ) - 14.0f, header.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT, header.w * 0.4f );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	float x = bar.x + 10.0f;

	for ( int32_t i = 0; i < debug_tab_count; i++ ) {

		float w = c.measure ( debug_tab_names [ i ], render::font::SMALL ) + 16.0f;

		if ( gauge_chip ( make_id ( "dbg_tab", i ), math::rect ( x, bar.y + 6.0f, w, metric::field - 4.0f ), debug_tab_names [ i ], dbg_tab == i, true ) ) {

			dbg_tab = i;
			dbg_pick = -1;
			dbg_scroll = scroller ( );

		}

		x += w + 2.0f;

	}

	switch ( dbg_tab ) {

		case 0: draw_debug_registers ( body ); break;
		case 1: draw_debug_stack ( body ); break;
		case debug_source_tab: draw_debug_source ( body ); break;
		case 3: draw_debug_points ( body ); break;
		case 4: draw_debug_faults ( body ); break;
		default: draw_debug_trace ( body ); break;

	}

}