#include "analysis/dalvik/dalvik.h"
#include "dalvik/decoder/decoder.h"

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

void analysis::dalvik_tries ( database& db, const loader::binary& file, const loader::dex_method& method, base::list < xref >& found ) {

	if ( !method.tries )
		return;

	bytecode_state& state = *db.code_state;
	const loader::dex_image& image = *file.dex;
	const loader::dex_part& part = image.parts [ method.part ];
	uint64_t units = ( method.end - method.code ) / 2;
	uint64_t at = method.end - part.offset;

	if ( units & 1 )
		at += 2;

	uint64_t handlers = at + method.tries * 8ull;

	for ( uint32_t t = 0; t < method.tries; t++ ) {

		uint64_t item = at + t * 8ull;
		uint32_t start = loader::dex_u32 ( part, item );
		uint16_t count = loader::dex_u16 ( part, item + 4 );
		uint16_t handler = loader::dex_u16 ( part, item + 6 );

		if ( start >= units )
			continue;

		bytecode_try& made = state.tries.emplace ( );

		made.start = method.code + start * 2ull;
		made.end = base::min ( method.end, made.start + static_cast < uint64_t > ( count ) * 2 );
		made.first = static_cast < uint32_t > ( state.catches.size ( ) );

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

			bytecode_catch& entry = state.catches.emplace ( );

			entry.type = type;
			entry.handler = method.code + address * 2ull;

		}

		if ( size <= 0 && !r.failed ) {

			uint32_t address = r.uleb ( );

			if ( !r.failed && address < units ) {

				bytecode_catch& entry = state.catches.emplace ( );

				entry.handler = method.code + address * 2ull;

			}

		}

		made.count = static_cast < uint32_t > ( state.catches.size ( ) ) - made.first;
		bytecode_label ( db, made.start );

		for ( uint32_t k = 0; k < made.count; k++ ) {

			uint64_t landing = state.catches [ made.first + k ].handler;

			bytecode_label ( db, landing );
			bytecode_ref ( found, landing, made.start, ref::JUMP );

		}

	}

}

void analysis::dalvik_sweep ( database& db, const loader::binary& file, base::list < xref >& found ) {

	if ( !file.dex )
		return;

	const loader::dex_image& image = *file.dex;
	bytecode_state& state = *db.code_state;
	base::list < uint64_t > owners;
	base::list < uint64_t > owned;

	for ( const loader::dex_method& method : image.methods ) {

		if ( db.map_of ( method.item ) < 0 || ( !db.functions.empty ( ) && method.item < db.functions.back ( ).end ) )
			continue;

		function_info& made = db.functions.emplace ( );

		made.start = method.item;
		made.end = method.tail;

		bytecode_method& shape = state.methods.emplace ( );

		shape.start = method.item;
		shape.code = method.code;
		shape.end = method.end;
		shape.tail = method.tail;
		shape.registers = method.registers;
		shape.ins = method.ins;
		shape.outs = method.outs;
		shape.tries = method.tries;

		size_t first_payload = state.payloads.size ( );

		owners.clear ( );
		owned.clear ( );
		bytecode_mark ( db, method.item, method.code - method.item );
		db.decoded++;

		if ( method.tail > method.end ) {

			bytecode_mark ( db, method.end, method.tail - method.end );
			db.decoded++;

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

				bytecode_payload& payload = state.payloads.emplace ( );
				dalvik::payload_piece where;

				payload.address = at;
				payload.end = at + length;
				payload.ident = ins.opcode;
				where.start = at;

				for ( uint64_t piece = at; piece < at + length; ) {

					dalvik::instruction part;

					if ( !dalvik::decode_piece ( bytes, length, where, piece, part ) || !part.length )
						break;

					bytecode_mark ( db, piece, part.length );
					db.decoded++;
					piece += part.length;

				}

				at += length;

				continue;

			}

			bytecode_mark ( db, at, ins.length );
			db.decoded++;

			if ( ins.direct ( ) ) {

				uint64_t target = ins.target ( );

				if ( target >= method.code && target < method.end ) {

					bytecode_label ( db, target );
					bytecode_ref ( found, target, at, ins.control == dalvik::flow::JUMP ? ref::JUMP : ref::BRANCH );

				}

			}

			uint64_t payload = ins.payload ( );

			if ( payload ) {

				owners.push ( at );
				owned.push ( payload );

				if ( payload >= method.code && payload + 8 <= method.end )
					bytecode_ref ( found, payload, at, ref::READ );

			}

			if ( ( ins.opcode == 0x2B || ins.opcode == 0x2C ) && payload >= method.code && payload + 4 <= method.end ) {

				const uint8_t* table = file.data + payload;
				uint64_t length = dalvik::payload_length ( table, method.end - payload );
				uint32_t count = static_cast < uint32_t > ( table [ 2 ] | ( table [ 3 ] << 8 ) );
				uint16_t ident = static_cast < uint16_t > ( table [ 0 ] | ( table [ 1 ] << 8 ) );
				bool matches = ( ins.opcode == 0x2B && ident == 0x0100 ) || ( ins.opcode == 0x2C && ident == 0x0200 );

				if ( length && matches ) {

					bytecode_link& link = state.links.emplace ( );
					uint64_t targets = payload + ( ident == 0x0100 ? 8 : 4 + count * 4ull );

					link.address = at;
					link.control = x86::flow::BRANCH;
					link.conditional = true;
					link.first = static_cast < uint32_t > ( state.cases.size ( ) );
					link.count = count;

					for ( uint32_t k = 0; k < count; k++ ) {

						uint64_t target = at + static_cast < uint64_t > ( static_cast < int64_t > ( dalvik::read_int ( file.data + targets, k * 4ull ) ) * 2 );

						state.cases.push ( target );

						if ( target >= method.code && target < method.end ) {

							bytecode_label ( db, target );
							bytecode_ref ( found, target, at, ref::TABLE );

						}

					}

				}

			}

			int32_t part = static_cast < int32_t > ( method.part );

			for ( int32_t i = 0; i < ins.count; i++ ) {

				const dalvik::operand& item = ins.operands [ i ];

				if ( item.type < dalvik::kind::STRING || item.type > dalvik::kind::METHOD_HANDLE )
					continue;

				uint64_t target = loader::dex_reference_address ( image, static_cast < uint32_t > ( part ), item.type, item.index );

				if ( !target )
					continue;

				ref type = ref::ADDRESS;

				if ( item.type == dalvik::kind::METHOD )
					type = ref::CALL;
				else if ( item.type == dalvik::kind::STRING )
					type = ref::READ;
				else if ( item.type == dalvik::kind::FIELD )
					type = dalvik_field_access ( ins.opcode );

				bytecode_ref ( found, target, at, type );

			}

			at += ins.length;

		}

		for ( size_t p = first_payload; p < state.payloads.size ( ); p++ ) {

			bytecode_payload& payload = state.payloads [ p ];

			for ( int32_t k = 0; k < owned.count ( ); k++ ) {

				if ( owned [ static_cast < size_t > ( k ) ] == payload.address ) {

					payload.owner = owners [ static_cast < size_t > ( k ) ];

					break;

				}

			}

		}

		dalvik_tries ( db, file, method, found );

	}

}
