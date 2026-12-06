#include "ui/tools/snapshots/actions/actions.h"
#include "base/clock/clock.h"

void ui::app::snap_refresh ( ) {

	int32_t count = snap_timeline.items.count ( );

	if ( snap_first >= count )
		snap_first = -1;

	if ( snap_last >= count )
		snap_last = -1;

	int32_t first = snap_first >= 0 ? snap_first : count - 2;
	int32_t last = snap_last >= 0 ? snap_last : count - 1;

	if ( first == snap_shown_first && last == snap_shown_last && count == snap_shown_count )
		return;

	snap_shown_first = first;
	snap_shown_last = last;
	snap_shown_count = count;
	snap_pick = -1;
	fitting::diff_timeline ( snap_timeline, first, last, snap_changes );

}

void ui::app::snap_take ( ) {

	gauge::source from = gauge_source ( );
	uint64_t address = 0;
	int32_t length = snap_default_bytes;
	int32_t owner = -1;

	if ( memory_cursor >= 0 && memory_cursor < fit_rows.count ( ) ) {

		const fit_row& at = fit_rows [ static_cast < size_t > ( memory_cursor ) ];

		address = at.address - static_cast < uint64_t > ( at.offset );
		owner = at.owner;
		length = fitting::class_size ( fit, at.owner, from.pointer_size );

	} else if ( watch_pick >= 0 && watch_pick < gauge_entries.count ( ) ) {

		if ( !gauge::watch_address ( gauge_entries [ static_cast < size_t > ( watch_pick ) ], from, gauge_modules, address ) ) {

			tap_note.set ( L"That address cannot be resolved right now." );

			return;

		}

	}

	if ( !address ) {

		tap_note.set ( L"Select a Fitting row or a Gauge address list entry first." );

		return;

	}

	snap_take_at ( address, length, owner );

}

void ui::app::snap_take_at ( uint64_t address, int32_t length, int32_t owner ) {

	gauge::source from = gauge_source ( );

	if ( length < 8 )
		length = snap_default_bytes;

	if ( length > fitting::snapshot_bytes_limit )
		length = fitting::snapshot_bytes_limit;

	base::writer label;

	label.add ( L"snapshot " ).number ( snap_timeline.items.count ( ) + 1 );

	if ( !fitting::take_snapshot ( snap_timeline, from, address, length, owner, label.text ( ), base::seconds ( ) ) ) {

		tap_note.set ( L"Could not read that memory, or the timeline is full." );

		return;

	}

	snap_first = -1;
	snap_last = -1;
	snap_refresh ( );
	tap_note.set ( L"Snapshot taken. Do something in the program and take another." );

}

void ui::app::snap_capture ( uint64_t address, int32_t length ) {

	tap_mode = 1;
	show_view ( view::TAP, 0 );
	snap_take_at ( address, length, -1 );

}

void ui::app::snap_clear ( ) {

	snap_timeline.items.clear ( );
	snap_changes.clear ( );
	snap_first = -1;
	snap_last = -1;
	snap_pick = -1;
	snap_shown_first = -2;
	snap_shown_last = -2;
	snap_shown_count = -1;

}

void ui::app::snap_apply ( ) {

	int32_t count = snap_timeline.items.count ( );

	if ( !count || snap_changes.empty ( ) )
		return;

	int32_t owner = snap_timeline.items [ static_cast < size_t > ( count - 1 ) ].class_index;

	if ( owner < 0 || owner >= fit.classes.count ( ) ) {

		tap_note.set ( L"These snapshots were not taken from a Fitting class." );

		return;

	}

	remember_undo ( );

	if ( fitting::apply_changes ( fit, owner, snap_changes, gauge_source ( ).pointer_size ) ) {

		changed ( );
		tap_note.set ( L"Named and typed the changed fields in Fitting." );

	} else
		tap_note.set ( L"Nothing could be applied to that class." );

}