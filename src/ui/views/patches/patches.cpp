#include "ui/views/patches/patches.h"
#include "ui/views/wire/wire.h"

void ui::app::draw_patches ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	float chip_h = metric::field - 4.0f;
	math::rect first_bar ( area.x, area.y, area.w, metric::field + 8.0f );
	math::rect second_bar ( area.x, first_bar.bottom ( ), area.w, metric::field + 8.0f );
	float x = area.x + 10.0f;
	float y = first_bar.y + 4.0f;
	bool paused = debug_state.state == debugger::status::PAUSED;
	const wchar_t* nop_label = L"NOP";
	const wchar_t* jump_label = L"Jump";
	const wchar_t* inject_label = L"Inject";
	const wchar_t* bytes_label = L"Bytes";
	const wchar_t* replace_label = L"Replace";
	float field_w = base::min ( 420.0f, base::max ( area.w - 330.0f, 160.0f ) );

	c.fill ( first_bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( second_bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( second_bar.x, second_bar.bottom ( ) - 1.0f, second_bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	text_field ( make_id ( "patch_input" ), patch_input, math::rect ( x, y, field_w, metric::field ), L"Target, instructions (mov eax, 5; ret) or bytes (90 90)", 0, render::font::MONO );

	x += field_w + 6.0f;

	const wchar_t* labels [ 5 ] = { nop_label, jump_label, inject_label, bytes_label, replace_label };

	for ( int32_t i = 0; i < 5; i++ ) {

		float w = wire_chip_width ( c, labels [ i ] );

		if ( gauge_chip ( make_id ( "patch_add", i ), math::rect ( x, y + 2.0f, w, chip_h ), labels [ i ], i == 4 && patch_replace, i == 4 || ( file.loaded ( ) && now ) ) ) {

			if ( i == 4 )
				patch_replace = !patch_replace;
			else
				patch_add ( static_cast < debugger::patch_kind > ( i ) );

		}

		x += w + 2.0f;

	}

	x = area.x + 10.0f;
	y = second_bar.y + 4.0f;

	const wchar_t* toggle_label = L"Toggle";
	const wchar_t* remove_label = L"Remove";
	const wchar_t* apply_label = L"Apply enabled";
	const wchar_t* save_label = L"Save set";
	const wchar_t* load_label = L"Load set";
	float w = wire_chip_width ( c, toggle_label );

	if ( gauge_chip ( make_id ( "patch_toggle" ), math::rect ( x, y + 2.0f, w, chip_h ), toggle_label, false, patch_pick >= 0 && paused ) )
		patch_toggle ( patch_pick );

	x += w + 2.0f;
	w = wire_chip_width ( c, remove_label );

	if ( gauge_chip ( make_id ( "patch_remove" ), math::rect ( x, y + 2.0f, w, chip_h ), remove_label, false, patch_pick >= 0 ) )
		patch_remove ( );

	x += w + 10.0f;
	w = wire_chip_width ( c, apply_label );

	if ( gauge_chip ( make_id ( "patch_apply" ), math::rect ( x, y + 2.0f, w, chip_h ), apply_label, false, paused && !patch_items.empty ( ) ) )
		patch_apply_all ( );

	x += w + 10.0f;
	w = wire_chip_width ( c, save_label );

	wchar_t path [ 600 ];

	patch_default_path ( path, 600 );

	if ( gauge_chip ( make_id ( "patch_save" ), math::rect ( x, y + 2.0f, w, chip_h ), save_label, false, file.loaded ( ) && !patch_items.empty ( ) ) )
		patch_save ( path );

	x += w + 2.0f;
	w = wire_chip_width ( c, load_label );

	if ( gauge_chip ( make_id ( "patch_load" ), math::rect ( x, y + 2.0f, w, chip_h ), load_label, false, file.loaded ( ) ) )
		patch_load ( path );

	math::rect heads ( area.x, second_bar.bottom ( ), area.w, row_h + 4.0f );
	math::rect list ( area.x, heads.bottom ( ), area.w, base::max ( area.bottom ( ) - heads.bottom ( ), row_h * 2.0f ) );
	float gap = adv * 2.0f;
	float w_rva = adv * 10.0f;
	float w_kind = adv * 7.0f;
	float w_bytes = adv * ( patch_bytes_shown * 2.0f + 2.0f );
	float spare = list.w - 24.0f - w_rva - w_kind - w_bytes * 2.0f - gap * 5.0f;
	float w_name = math::floor ( spare * 0.4f );
	float w_status = spare - w_name;
	float x_rva = list.x + 12.0f;
	float x_name = x_rva + w_rva + gap;
	float x_kind = x_name + w_name + gap;
	float x_old = x_kind + w_kind + gap;
	float x_new = x_old + w_bytes + gap;
	float x_status = x_new + w_bytes + gap;

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( list, 0.0f, ink ( tone::BASE ) );
	c.text ( L"Offset", render::font::SMALL, math::vec2 ( x_rva, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Patch", render::font::SMALL, math::vec2 ( x_name, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Kind", render::font::SMALL, math::vec2 ( x_kind, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Original", render::font::SMALL, math::vec2 ( x_old, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Patched", render::font::SMALL, math::vec2 ( x_new, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"State", render::font::SMALL, math::vec2 ( x_status, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t total = patch_items.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "patch_rows", list, patch_scroll, total, first, shift, doubled );

	if ( picked >= 0 ) {

		patch_pick = picked;

		if ( doubled )
			patch_toggle ( picked );

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		const debugger::patch_spec& item = patch_items [ static_cast < size_t > ( first + k ) ];
		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		base::writer before;
		base::writer after;
		uint8_t patched [ debugger::patch_room ] = { };
		int32_t patched_count = item.kind == debugger::patch_kind::BYTES ? item.byte_count : item.original_length;

		if ( item.kind == debugger::patch_kind::BYTES ) {

			for ( int32_t i = 0; i < item.byte_count; i++ )
				patched [ i ] = item.bytes [ i ];

		} else if ( item.kind == debugger::patch_kind::NOP ) {

			for ( int32_t i = 0; i < item.original_length; i++ )
				patched [ i ] = 0x90;

		}

		for ( int32_t i = 0; i < item.original_length && i < patch_bytes_shown; i++ )
			before.hex ( item.original [ i ], 2 ).add ( L" " );

		if ( item.original_length > patch_bytes_shown )
			before.add ( L"…" );

		if ( item.kind == debugger::patch_kind::JUMP )
			after.add ( L"jmp 0x" ).hex ( item.target_rva );
		else if ( item.kind == debugger::patch_kind::INJECT )
			after.add ( L"jmp cave" ).add ( item.replace ? L" (replace)" : L"" );
		else {

			for ( int32_t i = 0; i < patched_count && i < patch_bytes_shown; i++ )
				after.hex ( patched [ i ], 2 ).add ( L" " );

			if ( patched_count > patch_bytes_shown )
				after.add ( L"…" );

		}

		if ( first + k == patch_pick )
			c.fill ( math::rect ( list.x, ry, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		c.text ( base::writer ( ).hex ( item.rva, 8 ).text ( ), render::font::MONO, math::vec2 ( x_rva, cy ), ink ( tone::ADDRESS ) );

		base::writer label;

		label.add ( item.name.get ( ) );

		if ( item.kind == debugger::patch_kind::INJECT && !item.snippet.empty ( ) )
			label.add ( L"  " ).add ( item.snippet.get ( ) );

		c.text ( label.text ( ), render::font::MONO, math::vec2 ( x_name, cy ), ink ( tone::FUNCTION ), render::align::LEFT, w_name );
		c.text ( debugger::patch_kind_name ( item.kind ), render::font::MONO, math::vec2 ( x_kind, cy ), ink ( tone::INK_SOFT ) );
		c.text ( before.text ( ), render::font::MONO, math::vec2 ( x_old, cy ), ink ( tone::INK_FAINT ), render::align::LEFT, w_bytes );
		c.text ( after.text ( ), render::font::MONO, math::vec2 ( x_new, cy ), item.applied ? ink ( tone::WARNING ) : ink ( tone::INK_FAINT ), render::align::LEFT, w_bytes );
		c.text ( item.applied ? L"applied" : item.status.get ( ), render::font::MONO, math::vec2 ( x_status, cy ), item.applied ? ink ( tone::SUCCESS ) : ink ( tone::INK_FAINT ), render::align::LEFT, w_status );

	}

	if ( !total ) {

		const wchar_t* hint = !file.loaded ( ) ? L"Open the program file and start it under the debugger." : L"Put the disassembly cursor on an instruction, then choose NOP, Jump, Inject or Bytes. The program has to be paused to apply a patch.";

		c.text ( hint, render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, list.w - 28.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "patch_bar" ), list, patch_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}