#include "analysis/bytecode/bytecode.h"
#include "analysis/wasm/wasm.h"
#include "analysis/dalvik/dalvik.h"
#include "base/clock/clock.h"

void analysis::bytecode_release ( database& db ) {

	delete db.code_state;
	db.code_state = nullptr;

}

void analysis::bytecode_mark ( database& db, uint64_t address, uint64_t length ) {

	int32_t index = db.map_of ( address );

	if ( index < 0 || !length )
		return;

	code_map& map = db.maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;

	if ( offset + length > map.size )
		length = map.size - offset;

	map.starts [ offset >> 6 ] |= 1ull << ( offset & 63 );

	for ( uint64_t at = offset; at < offset + length; ) {

		if ( !( at & 63 ) && at + 64 <= offset + length ) {

			map.covered [ at >> 6 ] = ~0ull;
			at += 64;

			continue;

		}

		map.covered [ at >> 6 ] |= 1ull << ( at & 63 );
		at++;

	}

}

void analysis::bytecode_label ( database& db, uint64_t address ) {

	int32_t index = db.map_of ( address );

	if ( index < 0 )
		return;

	code_map& map = db.maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;

	map.labels [ offset >> 6 ] |= 1ull << ( offset & 63 );

}

void analysis::bytecode_ref ( base::list < xref >& out, uint64_t target, uint64_t source, ref type ) {

	if ( target > 0xFFFFFFFFull || source > 0xFFFFFFFFull )
		return;

	xref& item = out.emplace ( );

	item.target = static_cast < uint32_t > ( target );
	item.source = static_cast < uint32_t > ( source );
	item.type = type;

}

const analysis::bytecode_link* analysis::bytecode_link_at ( const database& db, uint64_t address ) {

	if ( !db.code_state )
		return nullptr;

	const base::list < bytecode_link >& links = db.code_state->links;
	int32_t low = 0;
	int32_t high = links.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t value = links [ static_cast < size_t > ( middle ) ].address;

		if ( value == address )
			return &links [ static_cast < size_t > ( middle ) ];

		if ( value < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

const analysis::bytecode_payload* analysis::bytecode_payload_at ( const database& db, uint64_t address ) {

	if ( !db.code_state )
		return nullptr;

	const base::list < bytecode_payload >& items = db.code_state->payloads;
	int32_t low = 0;
	int32_t high = items.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const bytecode_payload& item = items [ static_cast < size_t > ( middle ) ];

		if ( address < item.address )
			high = middle - 1;
		else if ( address >= item.end )
			low = middle + 1;
		else
			return &item;

	}

	return nullptr;

}

const analysis::bytecode_try* analysis::bytecode_try_at ( const database& db, uint64_t address ) {

	if ( !db.code_state )
		return nullptr;

	const base::list < bytecode_try >& items = db.code_state->tries;
	int32_t low = 0;
	int32_t high = items.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( items [ static_cast < size_t > ( middle ) ].start < address )
			low = middle + 1;
		else
			high = middle;

	}

	return low < items.count ( ) && items [ static_cast < size_t > ( low ) ].start == address ? &items [ static_cast < size_t > ( low ) ] : nullptr;

}

const analysis::bytecode_method* analysis::bytecode_method_at ( const database& db, uint64_t address ) {

	if ( !db.code_state )
		return nullptr;

	const base::list < bytecode_method >& items = db.code_state->methods;
	int32_t low = 0;
	int32_t high = items.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t value = items [ static_cast < size_t > ( middle ) ].start;

		if ( value == address )
			return &items [ static_cast < size_t > ( middle ) ];

		if ( value < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

const analysis::bytecode_method* analysis::bytecode_method_of ( const database& db, uint64_t address ) {

	int32_t owner = db.function_at ( address );

	if ( owner < 0 )
		return nullptr;

	return bytecode_method_at ( db, db.functions [ static_cast < size_t > ( owner ) ].start );

}

int32_t analysis::bytecode_line_at ( const database& db, uint64_t address, bool& starts ) {

	starts = false;

	const bytecode_method* shape = bytecode_method_of ( db, address );

	if ( !shape || !shape->line_count )
		return -1;

	int32_t found = -1;

	for ( uint32_t i = 0; i < shape->line_count; i++ ) {

		const bytecode_line& item = db.code_state->lines [ shape->first_line + i ];

		if ( item.address > address )
			break;

		found = static_cast < int32_t > ( item.line );
		starts = item.address == address;

	}

	return found;

}

const analysis::bytecode_local* analysis::bytecode_local_at ( const database& db, uint32_t reg, uint64_t address ) {

	const bytecode_method* shape = bytecode_method_of ( db, address );

	if ( !shape )
		return nullptr;

	const bytecode_local* found = nullptr;

	for ( uint32_t i = 0; i < shape->local_count; i++ ) {

		const bytecode_local& item = db.code_state->locals [ shape->first_local + i ];

		if ( item.reg == reg && item.start <= address && address < item.end )
			found = &item;

	}

	return found;

}

void analysis::bytecode_handlers ( const database& db, uint64_t from, uint64_t to, base::list < uint64_t >& out ) {

	out.clear ( );

	const bytecode_method* shape = bytecode_method_of ( db, from );

	if ( !shape || !shape->tries )
		return;

	const base::list < bytecode_try >& items = db.code_state->tries;
	int32_t low = 0;
	int32_t high = items.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( items [ static_cast < size_t > ( middle ) ].start < shape->code )
			low = middle + 1;
		else
			high = middle;

	}

	for ( int32_t i = low; i < items.count ( ) && items [ static_cast < size_t > ( i ) ].start < shape->end; i++ ) {

		const bytecode_try& item = items [ static_cast < size_t > ( i ) ];

		if ( item.end <= from || item.start >= to )
			continue;

		for ( uint32_t k = 0; k < item.count; k++ ) {

			uint64_t handler = db.code_state->catches [ item.first + k ].handler;
			bool seen = false;

			for ( uint64_t value : out )
				seen = seen || value == handler;

			if ( !seen )
				out.push ( handler );

		}

	}

}

int32_t analysis::bytecode_events_at ( const database& db, uint64_t address, const bytecode_event*& first ) {

	first = nullptr;

	if ( !db.code_state )
		return 0;

	const base::list < bytecode_event >& items = db.code_state->events;
	int32_t low = 0;
	int32_t high = items.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( items [ static_cast < size_t > ( middle ) ].address < address )
			low = middle + 1;
		else
			high = middle;

	}

	int32_t count = 0;

	while ( low + count < items.count ( ) && items [ static_cast < size_t > ( low + count ) ].address == address )
		count++;

	if ( count )
		first = &items [ static_cast < size_t > ( low ) ];

	return count;

}

void analysis::bytecode_event_addresses ( const database& db, uint64_t from, uint64_t to, base::list < uint64_t >& out ) {

	if ( !db.code_state )
		return;

	const base::list < bytecode_event >& items = db.code_state->events;
	int32_t low = 0;
	int32_t high = items.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( items [ static_cast < size_t > ( middle ) ].address < from )
			low = middle + 1;
		else
			high = middle;

	}

	for ( int32_t i = low; i < items.count ( ) && items [ static_cast < size_t > ( i ) ].address < to; i++ ) {

		uint64_t address = items [ static_cast < size_t > ( i ) ].address;

		if ( out.empty ( ) || out.back ( ) != address )
			out.push ( address );

	}

}

bool analysis::bytecode_bounds ( const database& db, uint64_t address, const uint8_t*& bytes, uint64_t& room ) {

	int32_t index = db.map_of ( address );

	if ( index < 0 || !db.file )
		return false;

	const code_map& map = db.maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;

	if ( offset >= map.decodable )
		return false;

	uint64_t limit = map.start + map.decodable;
	int32_t owner = db.function_at ( address );

	if ( owner >= 0 && db.functions [ static_cast < size_t > ( owner ) ].end > address )
		limit = base::min ( limit, db.functions [ static_cast < size_t > ( owner ) ].end );

	bytes = db.file->data + map.offset + offset;
	room = limit - address;

	return true;

}

bool analysis::bytecode_decode ( const database& db, uint64_t address, machine_ins& out ) {

	if ( db.cpu == isa::WASM )
		return wasm_decode ( db, address, out );

	if ( db.cpu == isa::DALVIK )
		return dalvik_decode ( db, address, out );

	return false;

}

bool analysis::bytecode_effect ( const database& db, uint64_t address, machine_ins& ins, machine_effect& fx ) {

	fx = machine_effect ( );

	if ( !bytecode_decode ( db, address, ins ) )
		return false;

	if ( db.cpu == isa::WASM )
		wasm_effect ( db, ins, fx );
	else
		dalvik_effect ( db, ins, fx );

	return true;

}

bool analysis::bytecode_targets ( const database& db, uint64_t site, base::list < uint64_t >& out ) {

	out.clear ( );

	const bytecode_link* link = bytecode_link_at ( db, site );

	if ( !link || !link->count )
		return false;

	for ( uint32_t i = 0; i < link->count; i++ )
		out.push ( db.code_state->cases [ link->first + i ] );

	return true;

}

void analysis::bytecode_entries ( const database& db, uint64_t function, base::list < uint64_t >& out ) {

	out.clear ( );

	int32_t owner = db.function_starting ( function );

	if ( owner < 0 || !db.code_state )
		return;

	const function_info& info = db.functions [ static_cast < size_t > ( owner ) ];

	for ( const bytecode_try& item : db.code_state->tries ) {

		if ( item.start < info.start || item.start >= info.end )
			continue;

		for ( uint32_t i = 0; i < item.count; i++ ) {

			uint64_t handler = db.code_state->catches [ item.first + i ].handler;
			bool seen = false;

			for ( uint64_t value : out )
				seen = seen || value == handler;

			if ( !seen && handler >= info.start && handler < info.end )
				out.push ( handler );

		}

	}

}

bool analysis::bytecode_build ( database& db, const loader::binary& file, double started ) {

	db.cpu = file.arch == loader::machine::DALVIK ? isa::DALVIK : isa::WASM;
	db.arm = false;
	db.long_mode = false;
	db.xlen = 32;
	db.threads = 1;
	db.code_state = new bytecode_state ( );

	for ( int32_t i = 1; i < file.sections.count ( ); i++ ) {

		const loader::section& item = file.sections [ static_cast < size_t > ( i ) ];

		if ( item.type != loader::kind::CODE || !item.raw )
			continue;

		code_map& map = db.maps.emplace ( );

		map.start = item.address;
		map.size = base::max ( item.size, item.raw );
		map.decodable = base::min ( item.size ? item.size : item.raw, item.raw );
		map.offset = item.offset;
		map.section = i;
		map.words = ( map.size + 63 ) / 64 + 1;
		map.starts = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );
		map.covered = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );
		map.labels = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );
		db.code_bytes += map.decodable;

	}

	base::list < xref > found;

	if ( db.cpu == isa::WASM )
		wasm_sweep ( db, file, found );
	else
		dalvik_sweep ( db, file, found );

	base::list < keyed_ref > keyed;

	keyed.reserve ( found.size ( ) );

	for ( const xref& item : found ) {

		keyed_ref entry;

		entry.key = ( static_cast < uint64_t > ( item.target ) << 32 ) | item.source;
		entry.type = static_cast < uint8_t > ( item.type );
		keyed.push ( entry );

	}

	found.clear ( );
	radix_sort ( keyed, [ ] ( const keyed_ref& item ) { return item.key; } );
	db.refs.reserve ( keyed.size ( ) );

	for ( size_t i = 0; i < keyed.size ( ); i++ ) {

		if ( i && keyed [ i ].key == keyed [ i - 1 ].key && keyed [ i ].type == keyed [ i - 1 ].type )
			continue;

		xref item;

		item.target = static_cast < uint32_t > ( keyed [ i ].key >> 32 );
		item.source = static_cast < uint32_t > ( keyed [ i ].key );
		item.type = static_cast < ref > ( keyed [ i ].type );
		db.refs.push ( item );

	}

	for ( const loader::symbol& item : file.functions ) {

		int32_t index = db.function_starting ( item.address );

		if ( index < 0 || item.name.empty ( ) || db.functions [ static_cast < size_t > ( index ) ].name >= 0 )
			continue;

		function_info& info = db.functions [ static_cast < size_t > ( index ) ];

		info.name = db.names.count ( );
		info.flags |= NAMED | ( item.type == loader::symbol_kind::ENTRY ? FROM_ENTRY : ( item.type == loader::symbol_kind::EXPORT ? FROM_EXPORT : FROM_SYMBOLS ) );
		db.names.push ( item.name );

	}

	for ( code_map& map : db.maps ) {

		for ( uint64_t w = 0; w < map.words; w++ )
			map.labels [ w ] &= map.starts [ w ];

	}

	for ( const function_info& item : db.functions ) {

		int32_t index = db.map_of ( item.start );

		if ( index < 0 )
			continue;

		code_map& map = db.maps [ static_cast < size_t > ( index ) ];
		uint64_t offset = item.start - map.start;

		map.labels [ offset >> 6 ] &= ~( 1ull << ( offset & 63 ) );

	}

	for ( code_map& map : db.maps )
		build_ranks ( map );

	for ( function_info& item : db.functions ) {

		int32_t index = db.map_of ( item.start );

		if ( index < 0 )
			continue;

		const code_map& map = db.maps [ static_cast < size_t > ( index ) ];
		uint64_t low = item.start - map.start;
		uint64_t high = base::min ( item.end, map.start + map.size ) - map.start;

		item.instructions = static_cast < uint32_t > ( rank ( map.starts, map.start_rank, high ) - rank ( map.starts, map.start_rank, low ) );
		item.blocks = static_cast < uint32_t > ( rank ( map.labels, map.label_rank, high ) - rank ( map.labels, map.label_rank, low ) ) + 1;

		int32_t first = 0;
		int32_t count = 0;

		db.refs_to ( item.start, first, count );

		for ( int32_t k = 0; k < count; k++ ) {

			if ( db.refs [ static_cast < size_t > ( first + k ) ].type == ref::CALL )
				item.callers++;

		}

	}

	db.seconds = base::seconds ( ) - started;
	db.ready = true;

	return true;

}
