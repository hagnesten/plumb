#include "gauge/scan/scan.h"
#include "base/clock/clock.h"
#include "base/utility/utility.h"
#include "platform/threads/threads.h"

void gauge::reset ( session& s ) {

	s.started = false;
	s.snapshot = false;
	s.truncated = false;
	s.size = 0;
	s.step = 0;
	s.rounds = 0;
	s.total = 0;
	s.scanned = 0;
	s.elapsed = 0.0;
	s.addresses.clear ( );
	s.values.clear ( );
	s.blocks.clear ( );

}

bool gauge::bit_live ( const block& b, int64_t position ) {

	return ( b.live [ static_cast < size_t > ( position >> 6 ) ] >> ( position & 63 ) ) & 1;

}

void gauge::bit_set ( block& b, int64_t position, bool on ) {

	uint64_t& word = b.live [ static_cast < size_t > ( position >> 6 ) ];
	uint64_t bit = 1ull << ( position & 63 );

	word = on ? ( word | bit ) : ( word & ~bit );

}

void gauge::scan_first_task ( scan_job& job, scan_task& task ) {

	const query& q = *job.q;
	int32_t size = job.size;
	int32_t step = job.step;
	uint64_t read_end = base::min ( task.end + static_cast < uint64_t > ( size ) - 1, task.limit );
	uint64_t length = read_end - task.start;
	uint64_t span = task.end - task.start;

	if ( length < static_cast < uint64_t > ( size ) )
		return;

	base::list < uint8_t > own;
	base::list < uint8_t >& buffer = job.phase == 1 ? task.snap.data : own;

	buffer.resize_raw ( static_cast < size_t > ( length ) );

	if ( !job.from->read ( job.from->context, task.start, buffer.data ( ), static_cast < size_t > ( length ) ) ) {

		buffer.clear ( );

		return;

	}

	task.scanned = span;

	const uint8_t* data = buffer.data ( );
	uint64_t usable = length - static_cast < uint64_t > ( size ) + 1;
	uint64_t stop = base::min ( span, usable );

	if ( job.phase == 1 ) {

		int64_t positions = static_cast < int64_t > ( ( stop + static_cast < uint64_t > ( step ) - 1 ) / static_cast < uint64_t > ( step ) );

		task.snap.base = task.start;
		task.snap.span = span;
		task.snap.live.resize ( static_cast < size_t > ( ( positions + 63 ) >> 6 ) );

		for ( int64_t w = 0; w < positions >> 6; w++ )
			task.snap.live [ static_cast < size_t > ( w ) ] = ~0ull;

		if ( positions & 63 )
			task.snap.live [ static_cast < size_t > ( positions >> 6 ) ] = ( 1ull << ( positions & 63 ) ) - 1;

		task.snap.count = positions;
		__atomic_add_fetch ( &job.found, positions, __ATOMIC_RELAXED );

		return;

	}

	auto keep = [ & ] ( uint64_t p ) {

		task.addresses.push ( task.start + p );

		for ( int32_t k = 0; k < size; k++ )
			task.values.push ( data [ p + static_cast < uint64_t > ( k ) ] );

	};

	if ( q.test == rule::EXACT && !is_real ( q.type ) && !is_sequence ( q.type ) ) {

		if ( size == 4 ) {

			uint32_t want = static_cast < uint32_t > ( q.first );

			for ( uint64_t p = 0; p < stop; p += static_cast < uint64_t > ( step ) ) {

				uint32_t got;

				__builtin_memcpy ( &got, data + p, 4 );

				if ( got == want )
					keep ( p );

			}

		} else if ( size == 8 ) {

			for ( uint64_t p = 0; p < stop; p += static_cast < uint64_t > ( step ) ) {

				uint64_t got;

				__builtin_memcpy ( &got, data + p, 8 );

				if ( got == q.first )
					keep ( p );

			}

		} else if ( size == 2 ) {

			uint16_t want = static_cast < uint16_t > ( q.first );

			for ( uint64_t p = 0; p < stop; p += static_cast < uint64_t > ( step ) ) {

				uint16_t got;

				__builtin_memcpy ( &got, data + p, 2 );

				if ( got == want )
					keep ( p );

			}

		} else {

			uint8_t want = static_cast < uint8_t > ( q.first );

			for ( uint64_t p = 0; p < stop; p += static_cast < uint64_t > ( step ) ) {

				if ( data [ p ] == want )
					keep ( p );

			}

		}

	} else if ( q.test == rule::EXACT && ( q.type == value_type::FLOAT || q.type == value_type::DOUBLE ) ) {

		double low = q.low;
		double tolerance = q.tolerance;

		for ( uint64_t p = 0; p < stop; p += static_cast < uint64_t > ( step ) ) {

			double v;

			if ( size == 4 ) {

				float single;

				__builtin_memcpy ( &single, data + p, 4 );
				v = single;

			} else
				__builtin_memcpy ( &v, data + p, 8 );

			double gap = v > low ? v - low : low - v;

			if ( gap < tolerance || v == low )
				keep ( p );

		}

	} else if ( q.test == rule::EXACT && is_sequence ( q.type ) && !q.case_blind && q.text.mask [ 0 ] == 0xFF ) {

		uint8_t lead = q.text.bytes [ 0 ];

		for ( uint64_t p = 0; p < stop; p += static_cast < uint64_t > ( step ) ) {

			if ( data [ p ] == lead && test_first ( q, data + p ) )
				keep ( p );

		}

	} else {

		for ( uint64_t p = 0; p < stop; p += static_cast < uint64_t > ( step ) ) {

			if ( test_first ( q, data + p ) )
				keep ( p );

		}

	}

	__atomic_add_fetch ( &job.found, static_cast < int64_t > ( task.addresses.count ( ) ), __ATOMIC_RELAXED );

}

void gauge::scan_list_task ( scan_job& job, scan_task& task ) {

	session& s = *job.owner;
	const query& q = *job.q;
	int32_t size = job.size;
	base::list < uint8_t > buffer;
	int64_t i = task.first;

	buffer.resize ( 65536 + static_cast < size_t > ( size ) );

	while ( i < task.last ) {

		uint64_t start = s.addresses [ static_cast < size_t > ( i ) ];
		int64_t j = i;

		while ( j < task.last && s.addresses [ static_cast < size_t > ( j ) ] + static_cast < uint64_t > ( size ) - start <= 65536 )
			j++;

		uint64_t span = s.addresses [ static_cast < size_t > ( j - 1 ) ] + static_cast < uint64_t > ( size ) - start;
		bool whole = job.from->read ( job.from->context, start, buffer.data ( ), static_cast < size_t > ( span ) );

		for ( int64_t k = i; k < j; k++ ) {

			uint64_t address = s.addresses [ static_cast < size_t > ( k ) ];
			const uint8_t* before = s.values.data ( ) + k * size;
			uint8_t single [ pattern_room ];
			const uint8_t* now = nullptr;

			if ( whole )
				now = buffer.data ( ) + ( address - start );
			else if ( job.from->read ( job.from->context, address, single, static_cast < size_t > ( size ) ) )
				now = single;

			if ( !now || !test_next ( q, now, before ) )
				continue;

			task.addresses.push ( address );

			for ( int32_t b = 0; b < size; b++ )
				task.values.push ( now [ b ] );

		}

		task.scanned += span;
		i = j;

	}

}

void gauge::scan_block_task ( scan_job& job, scan_task& task ) {

	block& b = job.owner->blocks [ static_cast < size_t > ( task.index ) ];
	const query& q = *job.q;
	int32_t size = job.size;
	int32_t step = job.step;
	int64_t kept = 0;
	int64_t words = b.live.count ( );
	bool bytewise = q.test == rule::CHANGED || q.test == rule::UNCHANGED;
	uint64_t window = 64ull * static_cast < uint64_t > ( step );
	uint64_t tail = static_cast < uint64_t > ( size ) > static_cast < uint64_t > ( step ) ? static_cast < uint64_t > ( size - step ) : 0;
	uint64_t total = static_cast < uint64_t > ( b.data.count ( ) );
	uint64_t piece = base::max < uint64_t > ( window, scan_piece / window * window );
	base::list < uint8_t > now;
	bool any = false;

	now.resize_raw ( static_cast < size_t > ( base::min ( piece + tail, total ) ) );

	for ( uint64_t start = 0; start < total; start += piece ) {

		uint64_t length = base::min ( piece + tail, total - start );
		uint64_t own = base::min ( piece, length );
		int64_t first_word = static_cast < int64_t > ( start / window );
		int64_t last_word = base::min < int64_t > ( words, static_cast < int64_t > ( ( start + piece ) / window ) );

		if ( !job.from->read ( job.from->context, b.base + start, now.data ( ), static_cast < size_t > ( length ) ) ) {

			for ( int64_t w = first_word; w < last_word; w++ )
				b.live [ static_cast < size_t > ( w ) ] = 0;

			continue;

		}

		any = true;

		const uint8_t* fresh = now.data ( );
		uint8_t* old = b.data.data ( ) + start;
		bool copy_all = !bytewise;

		for ( int64_t w = first_word; w < last_word; w++ ) {

			uint64_t bits = b.live [ static_cast < size_t > ( w ) ];
			uint64_t first = static_cast < uint64_t > ( w ) * window - start;

			if ( !bits ) {

				copy_all = copy_all || tail > 0;

				continue;

			}

			if ( bytewise && first + window + tail <= length && !__builtin_memcmp ( fresh + first, old + first, static_cast < size_t > ( window + tail ) ) ) {

				if ( q.test == rule::UNCHANGED )
					kept += __builtin_popcountll ( bits );
				else
					b.live [ static_cast < size_t > ( w ) ] = 0;

				continue;

			}

			copy_all = true;

			while ( bits ) {

				int32_t low = __builtin_ctzll ( bits );
				int64_t position = ( w << 6 ) + low;
				uint64_t offset = static_cast < uint64_t > ( position ) * static_cast < uint64_t > ( step ) - start;

				bits &= bits - 1;

				if ( offset + static_cast < uint64_t > ( size ) <= length && test_next ( q, fresh + offset, old + offset ) )
					kept++;
				else
					bit_set ( b, position, false );

			}

		}

		if ( copy_all )
			__builtin_memcpy ( old, fresh, static_cast < size_t > ( own ) );

	}

	task.scanned = any ? b.span : 0;
	b.count = kept;

	if ( !any ) {

		b.data.clear ( );
		b.live.clear ( );

	}

}

uint32_t gauge::scan_worker ( void* argument ) {

	scan_job& job = *static_cast < scan_job* > ( argument );
	int32_t count = job.tasks->count ( );

	for ( ;; ) {

		int32_t i = __atomic_fetch_add ( &job.next, 1, __ATOMIC_RELAXED );

		if ( i >= count )
			break;

		if ( job.phase == 0 && job.limit && __atomic_load_n ( &job.found, __ATOMIC_RELAXED ) >= job.limit )
			continue;

		scan_task& task = ( *job.tasks ) [ static_cast < size_t > ( i ) ];

		if ( job.phase <= 1 )
			scan_first_task ( job, task );
		else if ( job.phase == 2 )
			scan_list_task ( job, task );
		else
			scan_block_task ( job, task );

	}

	return 0;

}

void gauge::run_job ( scan_job& job, int32_t threads ) {

	if ( threads > job.tasks->count ( ) )
		threads = job.tasks->count ( );

	if ( threads <= 1 ) {

		scan_worker ( &job );

		return;

	}

	void* handles [ 64 ];
	int32_t started = 0;

	for ( int32_t i = 0; i < threads && i < 64; i++ ) {

		handles [ started ] = platform::start_thread ( scan_worker, &job );

		if ( handles [ started ] )
			started++;

	}

	if ( !started )
		scan_worker ( &job );
	else
		platform::join_threads ( handles, started );

}

int32_t gauge::thread_count ( const scan_options& options, const source& from ) {

	if ( options.threads > 0 )
		return options.threads;

	if ( !from.threaded )
		return 1;

	int32_t cores = platform::processors ( );

	return cores < 1 ? 1 : ( cores > 32 ? 32 : cores );

}

bool gauge::first_scan ( session& s, const source& from, const query& q, const scan_options& options, base::writer& problem ) {

	double started = base::seconds ( );

	reset ( s );
	problem.clear ( );

	if ( !source_ready ( from ) ) {

		problem.add ( L"Start or attach to a process first." );

		return false;

	}

	int32_t size = query_size ( q );
	int32_t step = query_step ( q );

	if ( size <= 0 || step <= 0 ) {

		problem.add ( L"Nothing to look for yet." );

		return false;

	}

	base::list < region > areas;
	base::list < scan_task > tasks;
	uint64_t planned = 0;

	from.regions ( from.context, areas );

	for ( const region& area : areas ) {

		if ( ( options.writable_only && !area.writable ) || ( options.skip_images && area.image ) )
			continue;

		uint64_t lo = base::max ( area.base, options.start );
		uint64_t hi = base::min ( area.base + area.size, options.end );

		lo = ( lo + static_cast < uint64_t > ( step ) - 1 ) / static_cast < uint64_t > ( step ) * static_cast < uint64_t > ( step );

		if ( hi <= lo || hi - lo < static_cast < uint64_t > ( size ) )
			continue;

		for ( uint64_t at = lo; at < hi; at += scan_chunk ) {

			scan_task& task = tasks.emplace ( );

			task.start = at;
			task.end = base::min ( at + scan_chunk, hi );
			task.limit = hi;
			task.index = tasks.count ( ) - 1;

		}

		planned += hi - lo;

	}

	bool snapshot = q.test == rule::UNKNOWN;

	if ( snapshot && planned > options.snapshot_budget ) {

		problem.add ( L"An unknown value scan copies memory first, and this range is " ).grouped ( planned >> 20 ).add ( L" MB. Narrow the range or start from a known value." );

		return false;

	}

	scan_job job;

	job.from = &from;
	job.q = &q;
	job.owner = &s;
	job.tasks = &tasks;
	job.phase = snapshot ? 1 : 0;
	job.size = size;
	job.step = step;
	job.limit = snapshot ? 0 : options.limit;
	run_job ( job, thread_count ( options, from ) );

	s.q = q;
	s.size = size;
	s.step = step;
	s.started = true;
	s.snapshot = snapshot;
	s.rounds = 1;

	for ( scan_task& task : tasks ) {

		s.scanned += task.scanned;

		if ( snapshot ) {

			if ( task.snap.count ) {

				s.total += task.snap.count;
				s.blocks.push ( base::move ( task.snap ) );

			}

			continue;

		}

		int32_t found = task.addresses.count ( );

		for ( int32_t i = 0; i < found; i++ ) {

			if ( s.addresses.count ( ) >= options.limit ) {

				s.truncated = true;

				break;

			}

			s.addresses.push ( task.addresses [ static_cast < size_t > ( i ) ] );

			for ( int32_t k = 0; k < size; k++ )
				s.values.push ( task.values [ static_cast < size_t > ( i * size + k ) ] );

		}

	}

	if ( !snapshot ) {

		s.total = s.addresses.count ( );

		if ( job.found >= options.limit )
			s.truncated = true;

	} else if ( s.total <= options.list_threshold )
		to_list ( s );

	s.elapsed = ( base::seconds ( ) - started ) * 1000.0;

	return true;

}

bool gauge::next_scan ( session& s, const source& from, const query& q, const scan_options& options, base::writer& problem ) {

	double started = base::seconds ( );

	problem.clear ( );

	if ( !s.started ) {

		problem.add ( L"Run a first scan before narrowing it down." );

		return false;

	}

	if ( !source_ready ( from ) ) {

		problem.add ( L"Start or attach to a process first." );

		return false;

	}

	if ( q.type != s.q.type || ( is_sequence ( q.type ) && query_size ( q ) != s.size ) ) {

		problem.add ( L"The type or length changed. Start a new scan for that." );

		return false;

	}

	if ( q.test == rule::UNKNOWN ) {

		problem.add ( L"Unknown only works for a first scan." );

		return false;

	}

	query current = q;

	current.aligned = s.q.aligned;

	base::list < scan_task > tasks;
	scan_job job;

	job.from = &from;
	job.q = &current;
	job.owner = &s;
	job.tasks = &tasks;
	job.size = s.size;
	job.step = s.step;

	if ( s.snapshot ) {

		job.phase = 3;

		for ( int32_t i = 0; i < s.blocks.count ( ); i++ ) {

			scan_task& task = tasks.emplace ( );

			task.index = i;

		}

	} else {

		job.phase = 2;

		for ( int64_t at = 0; at < s.addresses.count ( ); at += 65536 ) {

			scan_task& task = tasks.emplace ( );

			task.first = at;
			task.last = base::min < int64_t > ( at + 65536, s.addresses.count ( ) );

		}

	}

	run_job ( job, thread_count ( options, from ) );

	s.scanned = 0;
	s.rounds++;
	s.q = current;

	if ( s.snapshot ) {

		base::list < block > kept;

		s.total = 0;

		for ( scan_task& task : tasks )
			s.scanned += task.scanned;

		for ( block& b : s.blocks ) {

			if ( !b.count )
				continue;

			s.total += b.count;
			kept.push ( base::move ( b ) );

		}

		s.blocks = base::move ( kept );

		if ( s.total <= options.list_threshold )
			to_list ( s );

	} else {

		base::list < uint64_t > addresses;
		base::list < uint8_t > values;

		for ( scan_task& task : tasks ) {

			s.scanned += task.scanned;

			for ( uint64_t address : task.addresses )
				addresses.push ( address );

			for ( uint8_t value : task.values )
				values.push ( value );

		}

		s.addresses = base::move ( addresses );
		s.values = base::move ( values );
		s.total = s.addresses.count ( );

	}

	s.elapsed = ( base::seconds ( ) - started ) * 1000.0;

	return true;

}

void gauge::to_list ( session& s ) {

	if ( !s.snapshot )
		return;

	s.addresses.clear ( );
	s.values.clear ( );
	s.addresses.reserve ( static_cast < size_t > ( s.total ) );
	s.values.reserve ( static_cast < size_t > ( s.total * s.size ) );

	for ( const block& b : s.blocks ) {

		int64_t words = b.live.count ( );

		for ( int64_t w = 0; w < words; w++ ) {

			uint64_t bits = b.live [ static_cast < size_t > ( w ) ];

			while ( bits ) {

				int64_t position = ( w << 6 ) + __builtin_ctzll ( bits );
				uint64_t offset = static_cast < uint64_t > ( position ) * static_cast < uint64_t > ( s.step );

				bits &= bits - 1;
				s.addresses.push ( b.base + offset );

				for ( int32_t k = 0; k < s.size; k++ )
					s.values.push ( b.data [ static_cast < size_t > ( offset + static_cast < uint64_t > ( k ) ) ] );

			}

		}

	}

	s.blocks.clear ( );
	s.snapshot = false;
	s.total = s.addresses.count ( );

}

uint64_t gauge::result_address ( const session& s, int64_t index ) {

	if ( index < 0 || index >= s.total )
		return 0;

	if ( !s.snapshot )
		return s.addresses [ static_cast < size_t > ( index ) ];

	for ( const block& b : s.blocks ) {

		if ( index >= b.count ) {

			index -= b.count;

			continue;

		}

		for ( int64_t w = 0; w < b.live.count ( ); w++ ) {

			uint64_t bits = b.live [ static_cast < size_t > ( w ) ];
			int64_t here = __builtin_popcountll ( bits );

			if ( index >= here ) {

				index -= here;

				continue;

			}

			while ( index-- > 0 )
				bits &= bits - 1;

			return b.base + static_cast < uint64_t > ( ( w << 6 ) + __builtin_ctzll ( bits ) ) * static_cast < uint64_t > ( s.step );

		}

	}

	return 0;

}

bool gauge::result_previous ( const session& s, int64_t index, uint8_t* out, int32_t room ) {

	if ( index < 0 || index >= s.total || room < s.size )
		return false;

	if ( !s.snapshot ) {

		__builtin_memcpy ( out, s.values.data ( ) + index * s.size, static_cast < size_t > ( s.size ) );

		return true;

	}

	uint64_t address = result_address ( s, index );

	for ( const block& b : s.blocks ) {

		if ( address >= b.base && address - b.base + static_cast < uint64_t > ( s.size ) <= static_cast < uint64_t > ( b.data.count ( ) ) ) {

			__builtin_memcpy ( out, b.data.data ( ) + ( address - b.base ), static_cast < size_t > ( s.size ) );

			return true;

		}

	}

	return false;

}
