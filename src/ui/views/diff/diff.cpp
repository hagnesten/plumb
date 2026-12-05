#include "ui/views/diff/diff.h"
#include "ui/core/session/session.h"
#include "ui/style/icons/icons.h"
#include "ui/style/metrics/metrics.h"
#include "analysis/diff/match/match.h"
#include "decompiler/literals/literals.h"
#include "base/strings/strings.h"

bool ui::other_names::name ( uint64_t address, bool, wchar_t* out, int32_t room ) {

	const analysis::database* db = owner->other_db;
	const loader::binary* file = owner->other_file;

	if ( !db || !file )
		return false;

	int32_t function = db->function_starting ( address );

	if ( function >= 0 ) {

		owner->other_name ( function, out, room );

		return true;

	}

	for ( const loader::import& item : file->imports ) {

		if ( item.slot != address )
			continue;

		base::writer text;

		if ( item.by_ordinal || item.name.empty ( ) )
			text.add ( file->modules [ static_cast < size_t > ( item.owner ) ].name.get ( ) ).add ( L"#" ).number ( item.ordinal );
		else
			text.add ( item.name.get ( ) );

		base::copy_text ( text.text ( ), out, room );

		return true;

	}

	if ( const loader::symbol* label = file->label_at ( address ) ) {

		base::copy_text ( label->name.get ( ), out, room );

		return true;

	}

	for ( const loader::exported& item : file->exports ) {

		if ( item.address == address && !item.name.empty ( ) && item.forward.empty ( ) ) {

			base::copy_text ( item.name.get ( ), out, room );

			return true;

		}

	}

	return false;

}

bool ui::other_names::literal ( uint64_t address, wchar_t* out, int32_t room ) {

	return owner->other_file && decompiler::string_literal ( *owner->other_file, address, out, room );

}

void ui::app::open_diff ( int32_t row ) {

	if ( row < 0 || row >= diff_rows.count ( ) )
		return;

	diff_pick = row;
	diff_built = -1;
	diff_scroll = scroller ( );
	show_view ( view::DIFF, now ? now->cursor_address : 0 );

}

void ui::app::build_diff ( ) {

	diff_built = diff_pick;
	diff_revision = names_revision;
	diff_lines.clear ( );
	diff_line_counts = analysis::line_counts ( );

	decompiler::result* sides [ 2 ] = { &diff_left, &diff_right };

	for ( decompiler::result* side : sides ) {

		side->text.clear ( );
		side->spans.clear ( );
		side->lines.clear ( );
		side->ok = false;

	}

	if ( diff_pick < 0 || diff_pick >= diff_rows.count ( ) || !db || !analysis_applied )
		return;

	const diff_row& row = diff_rows [ static_cast < size_t > ( diff_pick ) ];

	if ( row.here >= 0 ) {

		code_names bridge;

		bridge.owner = this;
		decompiler::decompile ( *db, db->functions [ static_cast < size_t > ( row.here ) ].start, bridge, diff_left );

	}

	if ( row.there >= 0 && other_db ) {

		other_names bridge;

		bridge.owner = this;
		decompiler::decompile ( *other_db, other_db->functions [ static_cast < size_t > ( row.there ) ].start, bridge, diff_right );

	}

	base::list < uint64_t > left;
	base::list < uint64_t > right;

	for ( const decompiler::line& item : diff_left.lines )
		left.push ( analysis::line_hash ( diff_left.text.data ( ) + item.text, item.length ) );

	for ( const decompiler::line& item : diff_right.lines )
		right.push ( analysis::line_hash ( diff_right.text.data ( ) + item.text, item.length ) );

	analysis::align_lines ( left, right, diff_lines );
	diff_line_counts = analysis::count_changes ( diff_lines );

}

void ui::app::draw_diff_side ( math::rect area, const decompiler::result& code, int32_t line, render::color tint ) {

	render::canvas& c = canvas;

	c.fill ( area, 0.0f, tint );

	if ( line < 0 || line >= code.lines.count ( ) )
		return;

	const decompiler::line& item = code.lines [ static_cast < size_t > ( line ) ];
	wchar_t text [ 600 ];
	int32_t length = 0;

	for ( int32_t k = 0; k < item.indent * metric::code_indent && length < 300; k++ )
		text [ length++ ] = L' ';

	for ( int32_t k = 0; k < item.length && length < 599; k++ )
		text [ length++ ] = code.text [ static_cast < size_t > ( item.text + k ) ];

	text [ length ] = 0;

	base::writer number;

	number.number ( line + 1 );

	float cy = area.center ( ).y;

	c.text ( number.text ( ), render::font::MONO_SMALL, math::vec2 ( area.x + 40.0f, cy ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	c.text ( text, render::font::MONO_SMALL, math::vec2 ( area.x + 52.0f, cy ), ink ( tone::INK ), render::align::LEFT, area.w - 60.0f );

}

void ui::app::draw_diff ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	math::rect header ( area.x, area.y, area.w, metric::header );
	math::rect heads ( area.x, header.bottom ( ), area.w, row_h + 4.0f );
	math::rect list ( area.x, heads.bottom ( ), area.w, area.bottom ( ) - heads.bottom ( ) );
	float half = static_cast < float > ( static_cast < int32_t > ( area.w * 0.5f ) );

	if ( diff_pick >= diff_rows.count ( ) )
		diff_pick = -1;

	if ( diff_pick >= 0 && ( diff_built != diff_pick || diff_revision != names_revision ) )
		build_diff ( );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( header.x, header.bottom ( ) - 1.0f, header.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::TILES, math::vec2 ( area.x + 19.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );
	c.text ( L"Diff", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );

	if ( diff_pick < 0 || !other_db ) {

		const wchar_t* hint = other_db ? L"Pick a changed function in Compare to see both versions side by side." : L"Compare with another build first (Tools > Compare with another build), then pick a changed function in the Compare panel.";

		c.text ( hint, render::font::SMALL, list.center ( ), ink ( tone::INK_FAINT ), render::align::CENTER );

		return;

	}

	const diff_row& picked = diff_rows [ static_cast < size_t > ( diff_pick ) ];
	base::writer summary;

	if ( picked.state == 0 )
		summary.add ( L"Identical" );
	else {

		summary.fixed ( picked.score * 100.0, 0 ).add ( L"% similar" );

		const wchar_t* how = analysis::match_how_word ( static_cast < analysis::match_how > ( picked.how ) );

		if ( how [ 0 ] )
			summary.add ( L", matched by " ).add ( how );

	}

	summary.add ( L"   " ).number ( diff_line_counts.changed ).add ( L" changed, " ).number ( diff_line_counts.removed ).add ( L" removed, " ).number ( diff_line_counts.added ).add ( L" added lines" );
	c.text ( summary.text ( ), render::font::SMALL, math::vec2 ( header.right ( ) - 14.0f, header.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT, header.w * 0.6f );

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	wchar_t name [ 200 ];
	base::writer left_title;
	base::writer right_title;

	if ( picked.here >= 0 ) {

		function_name ( picked.here, name, 200 );
		left_title.add ( name );

	}

	if ( picked.there >= 0 ) {

		other_name ( picked.there, name, 200 );
		right_title.add ( name );

	}

	float title_y = heads.center ( ).y;

	c.text ( left_title.text ( ), render::font::MONO_SMALL, math::vec2 ( area.x + 14.0f, title_y ), ink ( tone::INK ), render::align::LEFT, half * 0.55f );
	c.text ( file.name.get ( ), render::font::SMALL, math::vec2 ( area.x + half - 14.0f, title_y ), ink ( tone::INK_FAINT ), render::align::RIGHT, half * 0.4f );
	c.text ( right_title.text ( ), render::font::MONO_SMALL, math::vec2 ( area.x + half + 14.0f, title_y ), ink ( tone::INK ), render::align::LEFT, half * 0.55f );
	c.text ( other_file->name.get ( ), render::font::SMALL, math::vec2 ( area.right ( ) - 14.0f, title_y ), ink ( tone::INK_FAINT ), render::align::RIGHT, half * 0.4f );

	int32_t total = diff_lines.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t clicked = gauge_list ( "diff_rows", list, diff_scroll, total, first, shift, doubled );

	if ( clicked >= 0 && doubled ) {

		const analysis::line_pair& row = diff_lines [ static_cast < size_t > ( clicked ) ];

		if ( row.left >= 0 && diff_left.lines [ static_cast < size_t > ( row.left ) ].address )
			go ( diff_left.lines [ static_cast < size_t > ( row.left ) ].address, true );

	}

	c.push_clip ( list );

	render::color same = ink ( tone::BASE );
	render::color empty = ink ( tone::PANEL );
	render::color changed = ink ( tone::WARNING ).fade ( 0.10f );
	render::color removed = ink ( tone::DANGER ).fade ( 0.12f );
	render::color added = ink ( tone::SUCCESS ).fade ( 0.12f );

	for ( int32_t i = first; i < total; i++ ) {

		float y = list.y + static_cast < float > ( i - first ) * row_h - shift;

		if ( y > list.bottom ( ) )
			break;

		const analysis::line_pair& row = diff_lines [ static_cast < size_t > ( i ) ];
		math::rect left_cell ( area.x, y, half, row_h );
		math::rect right_cell ( area.x + half + 1.0f, y, area.w - half - 1.0f, row_h );
		render::color left_tint = same;
		render::color right_tint = same;

		switch ( row.kind ) {

			case analysis::line_change::CHANGED:
				left_tint = changed;
				right_tint = changed;
				break;

			case analysis::line_change::REMOVED:
				left_tint = removed;
				right_tint = empty;
				break;

			case analysis::line_change::ADDED:
				left_tint = empty;
				right_tint = added;
				break;

			default:
				break;

		}

		draw_diff_side ( left_cell, diff_left, row.left, left_tint );
		draw_diff_side ( right_cell, diff_right, row.right, right_tint );

	}

	c.fill ( math::rect ( area.x + half, list.y, 1.0f, list.h ), 0.0f, ink ( tone::LINE ) );
	c.pop_clip ( );

}
