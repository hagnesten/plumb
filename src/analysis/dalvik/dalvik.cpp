#include "analysis/dalvik/dalvik.h"
#include "analysis/discovery/discovery.h"
#include "dalvik/decoder/decoder.h"
#include "loader/dexdebug/dexdebug.h"
#include "platform/threads/threads.h"

x86::flow analysis::dalvik_flow ( dalvik::flow value ) {

	switch ( value ) {

		case dalvik::flow::JUMP:
			return x86::flow::JUMP;

		case dalvik::flow::BRANCH:
			return x86::flow::BRANCH;

		case dalvik::flow::CALL:
			return x86::flow::CALL;

		case dalvik::flow::RETURN:
			return x86::flow::RETURN;

		case dalvik::flow::STOP:
			return x86::flow::STOP;

		default:
			return x86::flow::NONE;

	}

}

analysis::ref analysis::dalvik_field_access ( uint16_t opcode ) {

	return ( opcode >= 0x59 && opcode <= 0x5F ) || ( opcode >= 0x67 && opcode <= 0x6D ) ? ref::WRITE : ref::READ;

}

bool analysis::dalvik_decode ( const database& db, uint64_t address, machine_ins& out ) {

	const uint8_t* bytes = nullptr;
	uint64_t room = 0;

	out = machine_ins ( );
	out.cpu = isa::DALVIK;
	out.address = address;

	if ( ( address & 1 ) || !db.file || !db.file->dex || !bytecode_bounds ( db, address, bytes, room ) )
		return false;

	const loader::dex_image& image = *db.file->dex;
	int32_t part = loader::dex_part_at ( image, address );
	dalvik::instruction& d = out.body.as_dalvik;
	const bytecode_payload* payload = bytecode_payload_at ( db, address );

	if ( part < 0 )
		return false;

	int32_t owner = db.function_at ( address );
	const bytecode_method* shape = owner >= 0 ? bytecode_method_at ( db, db.functions [ static_cast < size_t > ( owner ) ].start ) : nullptr;

	if ( shape && ( address == shape->start || ( address == shape->end && shape->tail > shape->end ) ) ) {

		d = dalvik::instruction ( );
		d.address = address;
		d.shape = dalvik::format::PAYLOAD;
		d.name = address == shape->start ? ".registers" : ".catches";
		d.length = static_cast < uint32_t > ( address == shape->start ? shape->code - shape->start : shape->tail - shape->end );
		d.count = 1;
		d.operands [ 0 ].type = dalvik::kind::COUNT;
		d.operands [ 0 ].value = address == shape->start ? shape->registers : shape->tries;
		d.names = &image.parts [ static_cast < size_t > ( part ) ];
		out.length = d.length;

		return true;

	}

	if ( payload ) {

		dalvik::payload_piece where;

		where.start = payload->address;
		where.owner = payload->owner;

		if ( !dalvik::decode_piece ( db.file->data + payload->address, payload->end - payload->address, where, address, d ) )
			return false;

	} else if ( !dalvik::decode ( bytes, static_cast < size_t > ( room ), address, d ) || d.part != dalvik::piece::NONE )
		return false;

	d.names = &image.parts [ static_cast < size_t > ( part ) ];
	out.length = d.length;
	out.control = dalvik_flow ( d.control );
	out.conditional = d.conditional;
	out.direct = d.direct ( );
	out.target = out.direct ? d.target ( ) : 0;

	if ( d.control == dalvik::flow::CALL ) {

		for ( int32_t i = 0; i < d.count; i++ ) {

			if ( d.operands [ i ].type != dalvik::kind::METHOD )
				continue;

			uint64_t target = loader::dex_reference_address ( image, static_cast < uint32_t > ( part ), dalvik::kind::METHOD, d.operands [ i ].index );

			if ( target ) {

				out.direct = true;
				out.target = target;

			}

			break;

		}

	}

	return true;

}

void analysis::dalvik_effect ( const database& db, const machine_ins& ins, machine_effect& fx ) {

	const dalvik::instruction& d = ins.body.as_dalvik;

	if ( !db.file || !db.file->dex || d.part != dalvik::piece::NONE )
		return;

	const loader::dex_image& image = *db.file->dex;
	int32_t part = loader::dex_part_at ( image, ins.address );

	if ( part < 0 )
		return;

	for ( int32_t i = 0; i < d.count; i++ ) {

		const dalvik::operand& item = d.operands [ i ];

		switch ( item.type ) {

			case dalvik::kind::STRING: {

				uint64_t target = loader::dex_reference_address ( image, static_cast < uint32_t > ( part ), item.type, item.index );

				if ( target ) {

					fx.valued = true;
					fx.value = target;
					fx.type = ref::READ;

				}

				return;

			}

			case dalvik::kind::TYPE:
			case dalvik::kind::FIELD:
			case dalvik::kind::PROTO:
			case dalvik::kind::METHOD_HANDLE:
			case dalvik::kind::CALL_SITE: {

				uint64_t target = loader::dex_reference_address ( image, static_cast < uint32_t > ( part ), item.type, item.index );

				if ( target ) {

					fx.referenced = true;
					fx.target = target;
					fx.type = item.type == dalvik::kind::FIELD ? dalvik_field_access ( d.opcode ) : ref::ADDRESS;

				}

				return;

			}

			default:
				break;

		}

	}

}

void analysis::dalvik_mark ( database& db, uint64_t address, uint64_t length ) {

	int32_t index = db.map_of ( address );

	if ( index < 0 || !length )
		return;

	code_map& map = db.maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;

	if ( offset + length > map.size )
		length = map.size - offset;

	atomic_set ( map.starts, offset );
	atomic_cover ( map.covered, offset, length );

}

void analysis::dalvik_label ( database& db, uint64_t address ) {

	int32_t index = db.map_of ( address );

	if ( index < 0 )
		return;

	code_map& map = db.maps [ static_cast < size_t > ( index ) ];

	atomic_set ( map.labels, address - map.start );

}

void analysis::dalvik_tries ( database& db, const loader::binary& file, const loader::dex_method& method, dalvik_chunk& out ) {

	if ( !method.tries )
		return;

	const loader::dex_image& image = *file.dex;
	const loader::dex_part& part = image.parts [ method.part ];
	uint64_t units = ( method.end - method.code ) / 2;
	uint64_t at = ( method.end - part.offset + 3 ) & ~3ull;
	uint64_t handlers = at + method.tries * 8ull;

	for ( uint32_t t = 0; t < method.tries; t++ ) {

		uint64_t item = at + t * 8ull;
		uint32_t start = loader::dex_u32 ( part, item );
		uint16_t count = loader::dex_u16 ( part, item + 4 );
		uint16_t handler = loader::dex_u16 ( part, item + 6 );

		if ( start >= units )
			continue;

		bytecode_try& made = out.tries.emplace ( );

		made.start = method.code + start * 2ull;
		made.end = base::min ( method.end, made.start + static_cast < uint64_t > ( count ) * 2 );
		made.first = static_cast < uint32_t > ( out.catches.size ( ) );

		loader::dex_cursor r;

		r.data = part.data + part.offset;
		r.size = part.size;
		r.at = handlers + handler;

		int32_t size = r.sleb ( );
		int32_t typed = size < 0 ? -size : size;

		for ( int32_t k = 0; k < typed && k < 1024 && !r.failed; k++ ) {

			uint32_t type = r.uleb ( );
			uint32_t address = r.uleb ( );

			if ( r.failed || address >= units )
				break;

			bytecode_catch& entry = out.catches.emplace ( );

			entry.type = type;
			entry.handler = method.code + address * 2ull;

		}

		if ( size <= 0 && !r.failed ) {

			uint32_t address = r.uleb ( );

			if ( !r.failed && address < units ) {

				bytecode_catch& entry = out.catches.emplace ( );

				entry.handler = method.code + address * 2ull;

			}

		}

		made.count = static_cast < uint32_t > ( out.catches.size ( ) ) - made.first;
		dalvik_label ( db, made.start );

		if ( made.end < method.end )
			dalvik_label ( db, made.end );

		for ( uint32_t k = 0; k < made.count; k++ ) {

			uint64_t landing = out.catches [ made.first + k ].handler;

			dalvik_label ( db, landing );
			bytecode_ref ( out.refs, landing, made.start, ref::JUMP );

		}

	}

}

void analysis::dalvik_debug ( const loader::binary& file, const loader::dex_method& method, dalvik_chunk& out ) {

	dalvik_shape& shape = out.shapes.emplace ( );
	loader::dex_debug info;

	shape.first_line = static_cast < uint32_t > ( out.lines.size ( ) );
	shape.first_local = static_cast < uint32_t > ( out.locals.size ( ) );
	shape.first_event = static_cast < uint32_t > ( out.events.size ( ) );

	if ( !method.debug )
		return;

	loader::dex_debug_info ( *file.dex, method, info );

	for ( const loader::dex_position& item : info.positions ) {

		if ( item.address >= info.units )
			continue;

		bytecode_line& made = out.lines.emplace ( );

		made.address = method.code + item.address * 2ull;
		made.line = item.line;

	}

	for ( const loader::dex_local& item : info.locals ) {

		bytecode_local& made = out.locals.emplace ( );

		made.start = method.code + item.start * 2ull;
		made.end = method.code + item.end * 2ull;
		made.reg = item.reg;
		made.name = item.name;
		made.type = item.type;
		made.signature = item.signature;
		made.kind = static_cast < uint8_t > ( item.kind );

	}

	for ( const loader::dex_debug_event& item : info.events ) {

		if ( item.address >= info.units )
			continue;

		bytecode_event& made = out.events.emplace ( );

		made.address = method.code + item.address * 2ull;
		made.reg = item.reg;
		made.value = item.value;
		made.type = item.type;
		made.signature = item.signature;
		made.kind = static_cast < uint8_t > ( item.kind );

	}

	shape.line_count = static_cast < uint32_t > ( out.lines.size ( ) ) - shape.first_line;
	shape.local_count = static_cast < uint32_t > ( out.locals.size ( ) ) - shape.first_local;
	shape.event_count = static_cast < uint32_t > ( out.events.size ( ) ) - shape.first_event;

}

void analysis::dalvik_method ( database& db, const loader::binary& file, const loader::dex_method& method, dalvik_chunk& out ) {

	const loader::dex_image& image = *file.dex;
	base::list < uint64_t > owners;
	base::list < uint64_t > owned;
	int32_t first_payload = out.payloads.count ( );

	dalvik_mark ( db, method.item, method.code - method.item );
	out.decoded++;

	if ( method.tail > method.end ) {

		dalvik_mark ( db, method.end, method.tail - method.end );
		out.decoded++;

	}

	for ( uint64_t at = method.code; at < method.end; ) {

		dalvik::instruction ins;
		const uint8_t* bytes = file.data + at;
		size_t room = static_cast < size_t > ( method.end - at );

		if ( !dalvik::decode ( bytes, room, at, ins ) ) {

			at += 2;

			continue;

		}

		if ( ins.part != dalvik::piece::NONE ) {

			uint64_t length = dalvik::payload_length ( bytes, room );

			if ( !length ) {

				at += 2;

				continue;

			}

			bytecode_payload& payload = out.payloads.emplace ( );
			dalvik::payload_piece where;

			payload.address = at;
			payload.end = at + length;
			payload.ident = ins.opcode;
			where.start = at;

			for ( uint64_t piece = at; piece < at + length; ) {

				dalvik::instruction part;

				if ( !dalvik::decode_piece ( bytes, length, where, piece, part ) || !part.length )
					break;

				dalvik_mark ( db, piece, part.length );
				out.decoded++;
				piece += part.length;

			}

			at += length;

			continue;

		}

		dalvik_mark ( db, at, ins.length );
		out.decoded++;

		if ( ins.direct ( ) ) {

			uint64_t target = ins.target ( );

			if ( target >= method.code && target < method.end ) {

				dalvik_label ( db, target );
				bytecode_ref ( out.refs, target, at, ins.control == dalvik::flow::JUMP ? ref::JUMP : ref::BRANCH );

			}

		}

		uint64_t payload = ins.payload ( );

		if ( payload ) {

			owners.push ( at );
			owned.push ( payload );

			if ( payload >= method.code && payload + 8 <= method.end )
				bytecode_ref ( out.refs, payload, at, ref::READ );

		}

		if ( ( ins.opcode == 0x2B || ins.opcode == 0x2C ) && payload >= method.code && payload + 4 <= method.end ) {

			const uint8_t* table = file.data + payload;
			uint64_t length = dalvik::payload_length ( table, method.end - payload );
			uint32_t count = static_cast < uint32_t > ( table [ 2 ] | ( table [ 3 ] << 8 ) );
			uint16_t ident = static_cast < uint16_t > ( table [ 0 ] | ( table [ 1 ] << 8 ) );
			bool matches = ( ins.opcode == 0x2B && ident == 0x0100 ) || ( ins.opcode == 0x2C && ident == 0x0200 );

			if ( length && matches ) {

				bytecode_link& link = out.links.emplace ( );
				uint64_t targets = payload + ( ident == 0x0100 ? 8 : 4 + count * 4ull );

				link.address = at;
				link.control = x86::flow::BRANCH;
				link.conditional = true;
				link.first = static_cast < uint32_t > ( out.cases.size ( ) );
				link.count = count;

				for ( uint32_t k = 0; k < count; k++ ) {

					uint64_t target = at + static_cast < uint64_t > ( static_cast < int64_t > ( dalvik::read_int ( file.data + targets, k * 4ull ) ) * 2 );

					out.cases.push ( target );

					if ( target >= method.code && target < method.end ) {

						dalvik_label ( db, target );
						bytecode_ref ( out.refs, target, at, ref::TABLE );

					}

				}

			}

		}

		for ( int32_t i = 0; i < ins.count; i++ ) {

			const dalvik::operand& item = ins.operands [ i ];

			if ( item.type < dalvik::kind::STRING || item.type > dalvik::kind::METHOD_HANDLE )
				continue;

			uint64_t target = loader::dex_reference_address ( image, method.part, item.type, item.index );

			if ( !target )
				continue;

			ref type = ref::ADDRESS;

			if ( item.type == dalvik::kind::METHOD )
				type = ref::CALL;
			else if ( item.type == dalvik::kind::STRING )
				type = ref::READ;
			else if ( item.type == dalvik::kind::FIELD )
				type = dalvik_field_access ( ins.opcode );

			bytecode_ref ( out.refs, target, at, type );

		}

		at += ins.length;

	}

	for ( int32_t p = first_payload; p < out.payloads.count ( ); p++ ) {

		bytecode_payload& payload = out.payloads [ static_cast < size_t > ( p ) ];

		for ( int32_t k = 0; k < owned.count ( ); k++ ) {

			if ( owned [ static_cast < size_t > ( k ) ] == payload.address ) {

				payload.owner = owners [ static_cast < size_t > ( k ) ];

				break;

			}

		}

	}

	dalvik_tries ( db, file, method, out );
	dalvik_debug ( file, method, out );

}

uint32_t analysis::dalvik_worker ( void* parameter ) {

	dalvik_job& job = *static_cast < dalvik_job* > ( parameter );
	const loader::dex_image& image = *job.file->dex;
	long total = job.chunks->count ( );

	for ( ;; ) {

		long index = __atomic_fetch_add ( &job.next, 1, __ATOMIC_RELAXED );

		if ( index >= total )
			break;

		dalvik_chunk& chunk = ( *job.chunks ) [ static_cast < size_t > ( index ) ];

		for ( int32_t i = 0; i < chunk.count; i++ ) {

			int32_t method = ( *job.picked ) [ static_cast < size_t > ( chunk.first + i ) ];

			dalvik_method ( *job.db, *job.file, image.methods [ static_cast < size_t > ( method ) ], chunk );

		}

	}

	return 0;

}

void analysis::dalvik_merge ( bytecode_state& state, dalvik_chunk& chunk, base::list < xref >& found ) {

	uint32_t catches = static_cast < uint32_t > ( state.catches.size ( ) );
	uint32_t cases = static_cast < uint32_t > ( state.cases.size ( ) );

	for ( const xref& item : chunk.refs )
		found.push ( item );

	for ( const bytecode_payload& item : chunk.payloads )
		state.payloads.push ( item );

	for ( bytecode_try& item : chunk.tries ) {

		item.first += catches;
		state.tries.push ( item );

	}

	for ( const bytecode_catch& item : chunk.catches )
		state.catches.push ( item );

	for ( bytecode_link& item : chunk.links ) {

		item.first += cases;
		state.links.push ( item );

	}

	for ( uint64_t item : chunk.cases )
		state.cases.push ( item );

	chunk = dalvik_chunk ( );

}

void analysis::dalvik_sweep ( database& db, const loader::binary& file, base::list < xref >& found ) {

	if ( !file.dex )
		return;

	const loader::dex_image& image = *file.dex;
	bytecode_state& state = *db.code_state;
	base::list < int32_t > picked;

	for ( int32_t i = 0; i < image.methods.count ( ); i++ ) {

		const loader::dex_method& method = image.methods [ static_cast < size_t > ( i ) ];

		if ( db.map_of ( method.item ) < 0 || ( !db.functions.empty ( ) && method.item < db.functions.back ( ).end ) )
			continue;

		function_info& made = db.functions.emplace ( );

		made.start = method.item;
		made.end = method.tail;
		picked.push ( i );

	}

	int32_t threads = base::clamp ( db.thread_limit > 0 ? db.thread_limit : platform::processors ( ), 1, 32 );
	int32_t size = 256;
	base::list < dalvik_chunk > chunks;

	if ( picked.count ( ) < size * 4 )
		threads = 1;

	chunks.resize ( static_cast < size_t > ( ( picked.count ( ) + size - 1 ) / size ) );

	for ( int32_t c = 0; c < chunks.count ( ); c++ ) {

		chunks [ static_cast < size_t > ( c ) ].first = c * size;
		chunks [ static_cast < size_t > ( c ) ].count = base::min ( size, picked.count ( ) - c * size );

	}

	threads = base::min ( threads, base::max ( chunks.count ( ), 1 ) );
	db.threads = threads;

	dalvik_job job;
	void* handles [ 32 ];
	int32_t started = 0;

	job.db = &db;
	job.file = &file;
	job.picked = &picked;
	job.chunks = &chunks;

	for ( int32_t i = 1; i < threads; i++ ) {

		void* handle = platform::start_thread ( dalvik_worker, &job );

		if ( handle )
			handles [ started++ ] = handle;

	}

	dalvik_worker ( &job );
	platform::join_threads ( handles, started );

	for ( dalvik_chunk& chunk : chunks ) {

		for ( int32_t i = 0; i < chunk.count; i++ ) {

			const loader::dex_method& method = image.methods [ static_cast < size_t > ( picked [ static_cast < size_t > ( chunk.first + i ) ] ) ];
			const dalvik_shape& debug = chunk.shapes [ static_cast < size_t > ( i ) ];
			bytecode_method& shape = state.methods.emplace ( );

			shape.start = method.item;
			shape.code = method.code;
			shape.end = method.end;
			shape.tail = method.tail;
			shape.registers = method.registers;
			shape.ins = method.ins;
			shape.outs = method.outs;
			shape.tries = method.tries;
			shape.first_line = static_cast < uint32_t > ( state.lines.size ( ) ) + debug.first_line;
			shape.line_count = debug.line_count;
			shape.first_local = static_cast < uint32_t > ( state.locals.size ( ) ) + debug.first_local;
			shape.local_count = debug.local_count;
			shape.first_event = static_cast < uint32_t > ( state.events.size ( ) ) + debug.first_event;
			shape.event_count = debug.event_count;

		}

		for ( const bytecode_line& item : chunk.lines )
			state.lines.push ( item );

		for ( const bytecode_local& item : chunk.locals )
			state.locals.push ( item );

		for ( const bytecode_event& item : chunk.events )
			state.events.push ( item );

		db.decoded += chunk.decoded;
		dalvik_merge ( state, chunk, found );

	}

}
