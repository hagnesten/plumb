#include "gauge/pointers/pointers.h"
#include "base/clock/clock.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"
#include "platform/threads/threads.h"

void gauge::map_task ( link_job& job, link_task& task, base::list < uint8_t >& buffer ) {

	uint64_t take = task.end - task.start;
	const base::list < uint64_t >& starts = *job.starts;
	const base::list < uint64_t >& ends = *job.ends;
	uint64_t lowest = starts [ 0 ];
	uint64_t highest = ends.back ( );
	int32_t regions = starts.count ( );

	if ( !job.from->read ( job.from->context, task.start, buffer.data ( ), static_cast < size_t > ( take ) ) )
		return;

	auto consider = [ & ] ( uint64_t value, uint64_t p ) {

		int32_t low = 0;
		int32_t high = regions;

		while ( low < high ) {

			int32_t middle = ( low + high ) / 2;

			if ( starts [ static_cast < size_t > ( middle ) ] <= value )
				low = middle + 1;
			else
				high = middle;

		}

		if ( !low || value >= ends [ static_cast < size_t > ( low - 1 ) ] )
			return true;

		if ( task.found.count ( ) + __atomic_load_n ( &job.total, __ATOMIC_RELAXED ) >= job.limit ) {

			__atomic_store_n ( &job.full, true, __ATOMIC_RELAXED );

			return false;

		}

		pointer_link& link = task.found.emplace ( );

		link.value = value;
		link.address = task.start + p;

		return true;

	};

	const uint8_t* data = buffer.data ( );

	if ( job.width == 8 ) {

		for ( uint64_t p = 0; p + 8 <= take; p += 8 ) {

			uint64_t value;

			__builtin_memcpy_inline ( &value, data + p, 8 );

			if ( value - lowest >= highest - lowest || ( value & 7 ) )
				continue;

			if ( !consider ( value, p ) )
				return;

		}

		return;

	}

	for ( uint64_t p = 0; p + 4 <= take; p += 4 ) {

		uint32_t small_value;

		__builtin_memcpy_inline ( &small_value, data + p, 4 );

		uint64_t value = small_value;

		if ( value - lowest >= highest - lowest || ( value & 3 ) )
			continue;

		if ( !consider ( value, p ) )
			return;

	}

}

uint32_t gauge::map_worker ( void* argument ) {

	link_job& job = *static_cast < link_job* > ( argument );
	base::list < uint8_t > buffer;
	int32_t count = job.tasks->count ( );

	buffer.resize_raw ( 4u << 20 );

	for ( ;; ) {

		int32_t i = __atomic_fetch_add ( &job.next, 1, __ATOMIC_RELAXED );

		if ( i >= count || __atomic_load_n ( &job.full, __ATOMIC_RELAXED ) )
			break;

		link_task& task = ( *job.tasks ) [ static_cast < size_t > ( i ) ];

		map_task ( job, task, buffer );
		__atomic_add_fetch ( &job.total, static_cast < int64_t > ( task.found.count ( ) ), __ATOMIC_RELAXED );

	}

	return 0;

}

bool gauge::build_links ( const source& from, const pointer_options& options, base::list < region >& areas, base::list < pointer_link >& links ) {

	links.clear ( );
	areas.clear ( );
	from.regions ( from.context, areas );

	base::list < uint64_t > starts;
	base::list < uint64_t > ends;

	for ( const region& area : areas ) {

		if ( !ends.empty ( ) && ends.back ( ) == area.base )
			ends.back ( ) = area.base + area.size;
		else {

			starts.push ( area.base );
			ends.push ( area.base + area.size );

		}

	}

	if ( starts.empty ( ) )
		return false;

	int32_t width = from.pointer_size == 4 ? 4 : 8;
	base::list < link_task > tasks;
	uint64_t chunk = 4ull << 20;

	for ( const region& area : areas ) {

		if ( options.writable_only && !area.writable )
			continue;

		uint64_t start = ( area.base + static_cast < uint64_t > ( width ) - 1 ) & ~static_cast < uint64_t > ( width - 1 );
		uint64_t end = area.base + area.size;

		for ( uint64_t at = start; at + static_cast < uint64_t > ( width ) <= end; at += chunk ) {

			link_task& task = tasks.emplace ( );

			task.start = at;
			task.end = base::min ( at + chunk, end );

		}

	}

	link_job job;

	job.from = &from;
	job.starts = &starts;
	job.ends = &ends;
	job.tasks = &tasks;
	job.width = width;
	job.limit = options.map_limit;

	int32_t threads = options.threads > 0 ? options.threads : ( from.threaded ? base::clamp ( platform::processors ( ), 1, 32 ) : 1 );

	if ( threads > tasks.count ( ) )
		threads = tasks.count ( );

	void* handles [ 32 ];
	int32_t started = 0;

	for ( int32_t i = 1; i < threads; i++ ) {

		handles [ started ] = platform::start_thread ( map_worker, &job );

		if ( handles [ started ] )
			started++;

	}

	map_worker ( &job );

	if ( started )
		platform::join_threads ( handles, started );

	int64_t total = 0;

	for ( const link_task& task : tasks )
		total += task.found.count ( );

	links.reserve ( static_cast < size_t > ( base::min < int64_t > ( total, options.map_limit ) ) );

	for ( link_task& task : tasks ) {

		for ( const pointer_link& link : task.found ) {

			if ( links.count ( ) >= options.map_limit )
				break;

			links.push ( link );

		}

		task.found.clear ( );

	}

	bool complete = !job.full && total <= options.map_limit;

	base::sort ( links.data ( ), links.count ( ), [ ] ( const pointer_link& a, const pointer_link& b ) {

		return a.value < b.value || ( a.value == b.value && a.address < b.address );

	} );

	return complete;

}

bool gauge::scan_pointers ( pointer_scan& out, const source& from, uint64_t target, const pointer_options& options, base::writer& problem ) {

	double started = base::seconds ( );

	out = pointer_scan ( );
	out.target = target;
	problem.clear ( );

	if ( !source_ready ( from ) ) {

		problem.add ( L"Start or attach to a process first." );

		return false;

	}

	if ( from.modules )
		from.modules ( from.context, out.modules );

	if ( out.modules.empty ( ) ) {

		problem.add ( L"No modules are loaded, so there is nothing static to anchor a pointer path to." );

		return false;

	}

	base::list < region > areas;
	base::list < pointer_link > links;

	if ( !build_links ( from, options, areas, links ) )
		out.truncated = true;

	out.links = links.count ( );

	int32_t depth_limit = base::clamp ( options.max_depth, 1, pointer_depth_max );
	uint64_t reach = static_cast < uint64_t > ( options.max_offset < 0 ? 0 : options.max_offset );
	base::list < base::list < pointer_node > > levels;
	base::list < uint64_t > seen;
	pointer_node& root = levels.emplace ( ).emplace ( );

	root.address = target;
	seen.push ( target );

	for ( int32_t depth = 1; depth <= depth_limit; depth++ ) {

		base::list < pointer_node > next;
		const base::list < pointer_node >& current = levels.back ( );
		int32_t parent_level = levels.count ( ) - 1;

		for ( int32_t i = 0; i < current.count ( ); i++ ) {

			uint64_t address = current [ static_cast < size_t > ( i ) ].address;
			uint64_t lowest = address >= reach ? address - reach : 0;
			int32_t low = 0;
			int32_t high = links.count ( );

			while ( low < high ) {

				int32_t middle = ( low + high ) / 2;

				if ( links [ static_cast < size_t > ( middle ) ].value < lowest )
					low = middle + 1;
				else
					high = middle;

			}

			for ( int32_t k = low; k < links.count ( ) && links [ static_cast < size_t > ( k ) ].value <= address; k++ ) {

				const pointer_link& link = links [ static_cast < size_t > ( k ) ];
				int32_t offset = static_cast < int32_t > ( address - link.value );
				int32_t owner = module_index ( out.modules, link.address );

				if ( owner >= 0 ) {

					if ( out.paths.count ( ) >= options.max_results ) {

						out.truncated = true;

						break;

					}

					pointer_path& path = out.paths.emplace ( );

					path.module = owner;
					path.offset = link.address - out.modules [ static_cast < size_t > ( owner ) ].base;
					path.depth = depth;
					path.offsets [ 0 ] = offset;

					int32_t level = parent_level;
					int32_t at = i;

					for ( int32_t d = 1; d < depth; d++ ) {

						const pointer_node& node = levels [ static_cast < size_t > ( level ) ] [ static_cast < size_t > ( at ) ];

						path.offsets [ d ] = node.offset;
						at = node.parent;
						level--;

					}

					continue;

				}

				if ( depth < depth_limit ) {

					pointer_node& node = next.emplace ( );

					node.address = link.address;
					node.parent = i;
					node.offset = offset;

				}

			}

			if ( out.truncated && out.paths.count ( ) >= options.max_results )
				break;

		}

		if ( next.empty ( ) || out.paths.count ( ) >= options.max_results )
			break;

		base::sort ( next.data ( ), next.count ( ), [ ] ( const pointer_node& a, const pointer_node& b ) {

			return a.address < b.address || ( a.address == b.address && a.parent < b.parent );

		} );

		base::list < pointer_node > fresh;

		for ( const pointer_node& node : next ) {

			if ( !fresh.empty ( ) && fresh.back ( ).address == node.address )
				continue;

			if ( base::sorted_contains ( seen, node.address ) )
				continue;

			if ( fresh.count ( ) >= options.level_limit ) {

				out.truncated = true;

				break;

			}

			fresh.push ( node );

		}

		base::list < uint64_t > merged;
		int32_t a = 0;
		int32_t b = 0;

		while ( a < seen.count ( ) || b < fresh.count ( ) ) {

			if ( b >= fresh.count ( ) || ( a < seen.count ( ) && seen [ static_cast < size_t > ( a ) ] < fresh [ static_cast < size_t > ( b ) ].address ) )
				merged.push ( seen [ static_cast < size_t > ( a++ ) ] );
			else
				merged.push ( fresh [ static_cast < size_t > ( b++ ) ].address );

		}

		seen = base::move ( merged );
		levels.push ( base::move ( fresh ) );

	}

	base::sort ( out.paths.data ( ), out.paths.count ( ), [ ] ( const pointer_path& a, const pointer_path& b ) {

		if ( a.depth != b.depth )
			return a.depth < b.depth;

		if ( a.module != b.module )
			return a.module < b.module;

		if ( a.offset != b.offset )
			return a.offset < b.offset;

		for ( int32_t d = 0; d < a.depth; d++ ) {

			if ( a.offsets [ d ] != b.offsets [ d ] )
				return a.offsets [ d ] < b.offsets [ d ];

		}

		return false;

	} );

	out.elapsed = ( base::seconds ( ) - started ) * 1000.0;

	return true;

}

bool gauge::resolve_path ( const source& from, const base::list < module_span >& modules, const pointer_path& path, uint64_t& address ) {

	address = 0;

	if ( path.module < 0 || path.module >= modules.count ( ) || path.depth < 1 || path.depth > pointer_depth_max )
		return false;

	uint64_t value = 0;

	if ( !read_pointer ( from, modules [ static_cast < size_t > ( path.module ) ].base + path.offset, value ) )
		return false;

	for ( int32_t d = 0; d < path.depth; d++ ) {

		uint64_t at = value + static_cast < uint64_t > ( static_cast < int64_t > ( path.offsets [ d ] ) );

		if ( d == path.depth - 1 ) {

			address = at;

			return true;

		}

		if ( !read_pointer ( from, at, value ) || !value )
			return false;

	}

	return false;

}

int32_t gauge::rescan_pointers ( pointer_scan& scan, const source& from, uint64_t target ) {

	base::list < module_span > fresh;

	if ( from.modules && from.modules ( from.context, fresh ) > 0 ) {

		for ( module_span& item : scan.modules ) {

			int32_t found = module_named ( fresh, item.name.get ( ) );

			if ( found >= 0 ) {

				item.base = fresh [ static_cast < size_t > ( found ) ].base;
				item.size = fresh [ static_cast < size_t > ( found ) ].size;

			}

		}

	}

	base::list < pointer_path > kept;

	for ( const pointer_path& path : scan.paths ) {

		uint64_t address = 0;

		if ( resolve_path ( from, scan.modules, path, address ) && ( !target || address == target ) )
			kept.push ( path );

	}

	scan.paths = base::move ( kept );
	scan.target = target ? target : scan.target;

	return scan.paths.count ( );

}

void gauge::describe_path ( const base::list < module_span >& modules, const pointer_path& path, base::writer& out ) {

	if ( path.module >= 0 && path.module < modules.count ( ) )
		out.add ( modules [ static_cast < size_t > ( path.module ) ].name.get ( ) );
	else
		out.add ( L"?" );

	out.add ( L"+" ).hex ( path.offset );

	for ( int32_t d = 0; d < path.depth; d++ ) {

		out.add ( L" -> " );

		int32_t offset = path.offsets [ d ];

		if ( offset < 0 )
			out.add ( L"-" ).hex ( static_cast < uint64_t > ( -static_cast < int64_t > ( offset ) ) );
		else
			out.hex ( static_cast < uint64_t > ( offset ) );

	}

}

bool gauge::parse_path ( const wchar_t* text, const base::list < module_span >& modules, pointer_path& path, base::text& module_name ) {

	path = pointer_path ( );
	module_name.set ( L"" );

	if ( !text )
		return false;

	wchar_t name [ 300 ];
	int32_t length = 0;
	const wchar_t* at = text;

	while ( *at == L' ' )
		at++;

	const wchar_t* plus = nullptr;

	for ( const wchar_t* scan = at; *scan && !( scan [ 0 ] == L' ' && scan [ 1 ] == L'-' && scan [ 2 ] == L'>' ); scan++ ) {

		if ( *scan == L'+' )
			plus = scan;

	}

	if ( !plus )
		return false;

	for ( ; at < plus && length < 299; at++ )
		name [ length++ ] = *at;

	name [ length ] = 0;
	module_name.set ( name );
	at = plus + 1;

	auto hex_number = [ & ] ( int64_t& value ) {

		bool negative = *at == L'-';
		uint64_t magnitude = 0;
		bool any = false;

		if ( negative )
			at++;

		for ( ;; at++ ) {

			wchar_t c = *at;
			int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1 ) );

			if ( digit < 0 )
				break;

			magnitude = ( magnitude << 4 ) | static_cast < uint64_t > ( digit );
			any = true;

		}

		value = negative ? -static_cast < int64_t > ( magnitude ) : static_cast < int64_t > ( magnitude );

		return any;

	};

	int64_t offset = 0;

	if ( !hex_number ( offset ) )
		return false;

	path.offset = static_cast < uint64_t > ( offset );
	path.module = module_named ( modules, name );

	while ( *at ) {

		while ( *at == L' ' )
			at++;

		if ( at [ 0 ] != L'-' || at [ 1 ] != L'>' )
			break;

		at += 2;

		while ( *at == L' ' )
			at++;

		int64_t step = 0;

		if ( path.depth >= pointer_depth_max || !hex_number ( step ) )
			return false;

		path.offsets [ path.depth++ ] = static_cast < int32_t > ( step );

	}

	return path.depth > 0;

}
