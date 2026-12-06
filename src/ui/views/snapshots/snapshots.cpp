#include "ui/views/snapshots/snapshots.h"
#include "ui/views/wire/wire.h"
#include "base/clock/clock.h"

void ui::app::draw_snapshots ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	float chip_h = metric::field - 4.0f;
	math::rect bar ( area.x, area.y, area.w, metric::field + 8.0f );
	float x = area.x + 10.0f;
	float y = bar.y + 4.0f;
	const wchar_t* take_label = L"Take snapshot";
	const wchar_t* apply_label = L"Apply to Fitting";
	const wchar_t* clear_label = L"Clear";
	float w = wire_chip_width ( c, take_label );

	snap_refresh ( );
	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( gauge_chip ( make_id ( "snap_take" ), math::rect ( x, y + 2.0f, w, chip_h ), take_label, false, gauge_ready ( ) ) )
		snap_take ( );

	x += w + 2.0f;
	w = wire_chip_width ( c, apply_label );

	if ( gauge_chip ( make_id ( "snap_apply" ), math::rect ( x, y + 2.0f, w, chip_h ), apply_label, false, !snap_changes.empty ( ) ) )
		snap_apply ( );

	x += w + 2.0f;
	w = wire_chip_width ( c, clear_label );

	if ( gauge_chip ( make_id ( "snap_clear" ), math::rect ( x, y + 2.0f, w, chip_h ), clear_label, false, !snap_timeline.items.empty ( ) ) )
		snap_clear ( );

	math::rect body ( area.x, bar.bottom ( ), area.w, area.bottom ( ) - bar.bottom ( ) );
	float split = math::floor ( body.w * snap_list_share );
	math::rect left ( body.x, body.y, split, body.h );
	math::rect right ( body.x + split + 1.0f, body.y, body.w - split - 1.0f, body.h );
	math::rect left_heads ( left.x, left.y, left.w, row_h + 4.0f );
	math::rect left_list ( left.x, left_heads.bottom ( ), left.w, left.bottom ( ) - left_heads.bottom ( ) );

	c.fill ( math::rect ( left.right ( ), body.y, 1.0f, body.h ), 0.0f, ink ( tone::LINE ) );
	c.fill ( left_heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( left_heads.x, left_heads.bottom ( ) - 1.0f, left_heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( left_list, 0.0f, ink ( tone::BASE ) );
	c.text ( L"Timeline", render::font::SMALL, math::vec2 ( left.x + 12.0f, left_heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Click: start, Shift+click: end", render::font::SMALL, math::vec2 ( left.right ( ) - 12.0f, left_heads.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT, left.w - 84.0f );

	int32_t count = snap_timeline.items.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "snap_timeline", left_list, snap_list_scroll, count, first, shift, doubled );

	if ( picked >= 0 ) {

		if ( key_shift )
			snap_last = picked;
		else
			snap_first = picked;

		if ( snap_first >= 0 && snap_last >= 0 && snap_first >= snap_last )
			snap_last = -1;

		snap_refresh ( );

	}

	c.push_clip ( left_list );

	double start_time = count ? snap_timeline.items [ 0 ].time : 0.0;

	for ( int32_t k = 0; k < static_cast < int32_t > ( left_list.h / row_h ) + 2 && first + k < count; k++ ) {

		const fitting::snapshot_item& item = snap_timeline.items [ static_cast < size_t > ( first + k ) ];
		float ry = left_list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		int32_t index = first + k;
		bool is_first = index == snap_shown_first;
		bool is_last = index == snap_shown_last;
		base::writer when;

		when.add ( L"+" ).fixed ( item.time - start_time, 1 ).add ( L" s" );

		if ( is_first || is_last )
			c.fill ( math::rect ( left_list.x, ry, left_list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		c.text ( item.label.get ( ), render::font::MONO, math::vec2 ( left_list.x + 12.0f, cy ), ink ( tone::INK ), render::align::LEFT, adv * 13.0f );
		c.text ( when.text ( ), render::font::MONO, math::vec2 ( left_list.x + 12.0f + adv * 14.0f, cy ), ink ( tone::INK_FAINT ), render::align::LEFT, adv * 9.0f );
		c.text ( is_first ? L"from" : ( is_last ? L"to" : L"" ), render::font::SMALL, math::vec2 ( left_list.right ( ) - 14.0f, cy ), ink ( tone::WARNING ), render::align::RIGHT );

	}

	if ( !count ) {

		c.text ( L"Select a Fitting row or a Gauge address list entry,", render::font::SMALL, math::vec2 ( left_list.x + 14.0f, left_list.y + 14.0f ), ink ( tone::INK_FAINT ) );
		c.text ( L"press Take snapshot, act in the program, and take another.", render::font::SMALL, math::vec2 ( left_list.x + 14.0f, left_list.y + 14.0f + row_h ), ink ( tone::INK_FAINT ) );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "snap_timeline_bar" ), left_list, snap_list_scroll, static_cast < float > ( count ) + 1.0f, left_list.h / row_h );

	float hint_h = row_h + 8.0f;
	math::rect heads ( right.x, right.y, right.w, row_h + 4.0f );
	math::rect list ( right.x, heads.bottom ( ), right.w, right.h - heads.h - hint_h );
	math::rect hint ( right.x, list.bottom ( ), right.w, hint_h );
	float gap = adv * 1.5f;
	float x_offset = right.x + 12.0f;
	float x_before = x_offset + adv * 6.0f + gap;
	float x_after = x_before + adv * 12.0f + gap;
	float x_delta = x_after + adv * 12.0f + gap;
	float x_type = x_delta + adv * 7.0f + gap;
	float x_name = x_type + adv * 7.0f + gap;

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( list, 0.0f, ink ( tone::BASE ) );
	c.text ( L"Offset", render::font::SMALL, math::vec2 ( x_offset, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Before", render::font::SMALL, math::vec2 ( x_before, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"After", render::font::SMALL, math::vec2 ( x_after, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Change", render::font::SMALL, math::vec2 ( x_delta, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Type", render::font::SMALL, math::vec2 ( x_type, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Suggested name", render::font::SMALL, math::vec2 ( x_name, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t total = snap_changes.count ( );
	int32_t change_first = 0;
	float change_shift = 0.0f;
	bool change_doubled = false;
	int32_t change_picked = gauge_list ( "snap_changes", list, snap_change_scroll, total, change_first, change_shift, change_doubled );

	if ( change_picked >= 0 )
		snap_pick = change_picked;

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && change_first + k < total; k++ ) {

		const fitting::field_change& item = snap_changes [ static_cast < size_t > ( change_first + k ) ];
		float ry = list.y + static_cast < float > ( k ) * row_h - change_shift;
		float cy = ry + row_h * 0.5f;
		base::writer offset;
		base::writer before;
		base::writer after;
		base::writer delta;

		fitting::describe_change ( item, before, after, delta );
		offset.add ( L"+0x" ).hex ( static_cast < uint64_t > ( item.offset ) );

		if ( change_first + k == snap_pick )
			c.fill ( math::rect ( list.x, ry, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		c.text ( offset.text ( ), render::font::MONO, math::vec2 ( x_offset, cy ), ink ( tone::ADDRESS ) );
		c.text ( before.text ( ), render::font::MONO, math::vec2 ( x_before, cy ), ink ( tone::INK_FAINT ), render::align::LEFT, adv * 12.0f );
		c.text ( after.text ( ), render::font::MONO, math::vec2 ( x_after, cy ), ink ( tone::NUMBER ), render::align::LEFT, adv * 12.0f );
		c.text ( delta.text ( ), render::font::MONO, math::vec2 ( x_delta, cy ), ink ( tone::WARNING ), render::align::LEFT, adv * 7.0f );
		c.text ( fitting::kind_names [ static_cast < int32_t > ( item.type ) ], render::font::MONO, math::vec2 ( x_type, cy ), ink ( tone::TYPE ), render::align::LEFT, adv * 7.0f );
		c.text ( item.name.get ( ), render::font::MONO, math::vec2 ( x_name, cy ), ink ( tone::FUNCTION ), render::align::LEFT, right.right ( ) - x_name - 12.0f );

	}

	if ( !total && count >= 2 )
		c.text ( L"Nothing changed between those snapshots.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );
	else if ( !total && count == 1 )
		c.text ( L"Take a second snapshot to see what changed.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "snap_changes_bar" ), list, snap_change_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );
	c.fill ( hint, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( hint.x, hint.y, hint.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( snap_pick >= 0 && snap_pick < total )
		c.text ( snap_changes [ static_cast < size_t > ( snap_pick ) ].hint.get ( ), render::font::SMALL, math::vec2 ( hint.x + 12.0f, hint.center ( ).y ), ink ( tone::INK_SOFT ), render::align::LEFT, hint.w - 24.0f );

}