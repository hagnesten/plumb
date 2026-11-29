#include "decompiler/managed/body/body.h"
#include "decompiler/managed/types/types.h"
#include "cil/decoder/decoder.h"
#include "loader/binary/binary.h"

bool decompiler::managed::prepare_method ( method_state& state, const loader::clr::model& source, const loader::binary& file, int32_t method ) {

	state.source = &source;
	state.file = &file;
	state.method = method;

	if ( method < 0 || method >= source.methods.count ( ) )
		return false;

	const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( method ) ];
	method_shape shape;

	state.owner = info.owner;
	state.code = info.code;
	state.code_size = info.body ? info.code_size : 0;
	state.is_ctor = same_text_utf8 ( source.string ( info.name ), ".ctor" );

	if ( read_shape ( state, info.signature, -1, shape ) ) {

		state.has_this = shape.has_this;
		state.result = shape.result;

		for ( int32_t i = 0; i < shape.count; i++ )
			state.params.push ( shape.params [ i ] );

	}

	read_locals ( state );

	return true;

}

void decompiler::managed::read_locals ( method_state& state ) {

	const loader::clr::model& source = *state.source;
	const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( state.method ) ];
	const uint8_t* at = nullptr;
	uint32_t length = 0;

	if ( ( info.locals >> 24 ) != 0x11 || !source.blob ( source.cell ( loader::clr::table::STANDALONE_SIG, info.locals & 0xFFFFFF, 0 ), at, length ) || !length || *at != 0x07 )
		return;

	const uint8_t* end = at + length;
	bool ok = true;

	at++;

	uint32_t count = loader::clr::compressed ( at, end, ok );

	for ( uint32_t i = 0; i < count && ok && i < 4096; i++ ) {

		while ( at < end && ( *at == 0x45 || *at == 0x1F || *at == 0x20 ) ) {

			if ( *at == 0x45 )
				at++;
			else {

				at++;
				loader::clr::compressed ( at, end, ok );

			}

		}

		sig_type made = read_type ( state, at, end, -1 );

		state.locals.push ( made );

		if ( !made.at )
			break;

	}

}

bool decompiler::managed::block_ends ( uint16_t code ) {

	switch ( code ) {

		case 0x27:
		case 0x2A:
		case 0x7A:
		case 0xDC:
		case 0xDD:
		case 0xDE:
		case 0xFE11:
		case 0xFE1A:
			return true;

		default:
			return false;

	}

}

bool decompiler::managed::decode_body ( method_state& state ) {

	uint64_t offset = 0;

	if ( !state.code_size || !state.file->offset_of ( state.code, offset ) || offset + state.code_size > state.file->size )
		return false;

	state.bytes = state.file->data + offset;

	uint32_t at = 0;

	while ( at < state.code_size ) {

		cil::instruction ins;

		if ( !cil::decode ( state.bytes + at, state.code_size - at, state.code + at, ins ) )
			return false;

		state.code_items.push ( ins );
		state.offsets.push ( at );
		at += ins.length;

	}

	return !state.code_items.empty ( );

}

int32_t decompiler::managed::block_of ( const method_state& state, uint32_t offset ) {

	if ( offset >= static_cast < uint32_t > ( state.block_at.count ( ) ) )
		return -1;

	return state.block_at [ offset ];

}

void decompiler::managed::build_blocks ( method_state& state ) {

	const loader::clr::model& source = *state.source;
	const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( state.method ) ];
	base::list < uint8_t > starts;
	uint32_t size = state.code_size;

	starts.fill ( size + 1, 0 );
	starts [ 0 ] = 1;

	auto mark = [ & ] ( uint64_t address ) {

		if ( address >= state.code && address < state.code + size )
			starts [ static_cast < size_t > ( address - state.code ) ] = 1;

	};

	for ( int32_t i = 0; i < state.code_items.count ( ); i++ ) {

		const cil::instruction& ins = state.code_items [ static_cast < size_t > ( i ) ];

		if ( ins.labeled ( ) ) {

			mark ( ins.target ( ) );
			mark ( ins.next ( ) );

		} else if ( ins.kind == cil::operand::SWITCH ) {

			for ( uint32_t k = 0; k < ins.cases; k++ )
				mark ( ins.case_target ( k ) );

			mark ( ins.next ( ) );

		} else if ( block_ends ( ins.code ) )
			mark ( ins.next ( ) );

	}

	for ( int32_t i = 0; i < info.clause_count; i++ ) {

		const loader::clr::clause& part = source.clauses [ static_cast < size_t > ( info.first_clause + i ) ];

		mark ( state.code + part.try_offset );
		mark ( state.code + part.try_offset + part.try_length );
		mark ( state.code + part.handler_offset );
		mark ( state.code + part.handler_offset + part.handler_length );

		if ( ( part.flags & 7 ) == loader::clr::CLAUSE_FILTER )
			mark ( state.code + part.extra );

	}

	state.block_at.fill ( size + 1, -1 );

	for ( int32_t i = 0; i < state.code_items.count ( ); i++ ) {

		uint32_t offset = state.offsets [ static_cast < size_t > ( i ) ];

		if ( starts [ offset ] || state.blocks.empty ( ) ) {

			il_block& made = state.blocks.emplace ( );

			made.start = offset;
			made.address = state.code + offset;
			made.first_instruction = i;

		}

		il_block& current = state.blocks.back ( );

		current.instruction_count++;
		current.end = offset + state.code_items [ static_cast < size_t > ( i ) ].length;
		current.last_address = state.code + offset;
		state.block_at [ offset ] = state.blocks.count ( ) - 1;

	}

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		il_block& item = state.blocks [ static_cast < size_t > ( b ) ];
		const cil::instruction& last = state.code_items [ static_cast < size_t > ( item.first_instruction + item.instruction_count - 1 ) ];
		int32_t next = b + 1 < state.blocks.count ( ) ? b + 1 : -1;
		auto target_block = [ & ] ( uint64_t address ) {

			return address >= state.code && address < state.code + size ? block_of ( state, static_cast < uint32_t > ( address - state.code ) ) : -1;

		};

		switch ( last.code ) {

			case 0x27:
			case 0x2A:
				item.exit = exit_kind::RETURN;
				break;

			case 0x7A:
				item.exit = exit_kind::THROW;
				break;

			case 0xFE1A:
				item.exit = exit_kind::RETHROW;
				break;

			case 0xDC:
				item.exit = exit_kind::END_FINALLY;
				break;

			case 0xFE11:
				item.exit = exit_kind::END_FILTER;
				break;

			case 0xDD:
			case 0xDE:
				item.exit = exit_kind::LEAVE;
				item.taken = target_block ( last.target ( ) );
				break;

			case 0x2B:
			case 0x38:
				item.exit = exit_kind::JUMP;
				item.taken = target_block ( last.target ( ) );
				break;

			case 0x45:

				item.exit = exit_kind::SWITCH;
				item.fall = next;

				for ( uint32_t k = 0; k < last.cases; k++ )
					item.cases.push ( target_block ( last.case_target ( k ) ) );

				break;

			default:

				if ( last.labeled ( ) ) {

					item.exit = exit_kind::BRANCH;
					item.taken = target_block ( last.target ( ) );
					item.fall = next;

				} else {

					item.exit = next >= 0 ? exit_kind::FALL : exit_kind::RETURN;
					item.taken = next;

				}

				break;

		}

	}

}

int32_t decompiler::managed::scope_at ( const method_state& state, uint32_t offset ) {

	int32_t best = 0;

	for ( int32_t i = 1; i < state.scopes.count ( ); i++ ) {

		const il_scope& item = state.scopes [ static_cast < size_t > ( i ) ];

		if ( offset >= item.start && offset < item.end && item.depth > state.scopes [ static_cast < size_t > ( best ) ].depth )
			best = i;

	}

	return best;

}

bool decompiler::managed::scope_within ( const method_state& state, int32_t inner, int32_t outer ) {

	for ( int32_t guard = 0; inner >= 0 && guard < 256; guard++ ) {

		if ( inner == outer )
			return true;

		inner = state.scopes [ static_cast < size_t > ( inner ) ].parent;

	}

	return false;

}

int32_t decompiler::managed::child_scope ( const method_state& state, int32_t inner, int32_t outer ) {

	for ( int32_t guard = 0; inner >= 0 && guard < 256; guard++ ) {

		int32_t parent = state.scopes [ static_cast < size_t > ( inner ) ].parent;

		if ( parent == outer )
			return inner;

		inner = parent;

	}

	return -1;

}

void decompiler::managed::build_scopes ( method_state& state ) {

	const loader::clr::model& source = *state.source;
	const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( state.method ) ];
	il_scope& root = state.scopes.emplace ( );

	root.kind = scope_kind::METHOD;
	root.start = 0;
	root.end = state.code_size;

	for ( int32_t i = 0; i < info.clause_count; i++ ) {

		const loader::clr::clause& part = source.clauses [ static_cast < size_t > ( info.first_clause + i ) ];
		int32_t region = -1;

		for ( int32_t r = 0; r < state.regions.count ( ); r++ ) {

			if ( state.regions [ static_cast < size_t > ( r ) ].try_start == part.try_offset && state.regions [ static_cast < size_t > ( r ) ].try_end == part.try_offset + part.try_length )
				region = r;

		}

		if ( region < 0 ) {

			il_region& made = state.regions.emplace ( );

			made.try_start = part.try_offset;
			made.try_end = part.try_offset + part.try_length;
			region = state.regions.count ( ) - 1;

			il_scope& body = state.scopes.emplace ( );

			body.kind = scope_kind::TRY;
			body.start = made.try_start;
			body.end = made.try_end;
			body.region = region;
			state.regions [ static_cast < size_t > ( region ) ].try_scope = state.scopes.count ( ) - 1;

		}

		uint32_t kind = part.flags & 7;
		il_scope handler;

		handler.kind = kind == loader::clr::CLAUSE_FINALLY ? scope_kind::FINALLY : ( kind == loader::clr::CLAUSE_FAULT ? scope_kind::FAULT : ( kind == loader::clr::CLAUSE_FILTER ? scope_kind::FILTER_HANDLER : scope_kind::CATCH ) );
		handler.start = part.handler_offset;
		handler.end = part.handler_offset + part.handler_length;
		handler.region = region;
		handler.catch_type = kind == loader::clr::CLAUSE_CATCH ? part.extra : 0;

		if ( kind == loader::clr::CLAUSE_FILTER && part.extra < part.handler_offset ) {

			il_scope& filter = state.scopes.emplace ( );

			filter.kind = scope_kind::FILTER;
			filter.start = part.extra;
			filter.end = part.handler_offset;
			filter.region = region;
			handler.filter = state.scopes.count ( ) - 1;

		}

		state.scopes.push ( handler );
		state.regions [ static_cast < size_t > ( region ) ].handlers.push ( state.scopes.count ( ) - 1 );

	}

	for ( int32_t i = 1; i < state.scopes.count ( ); i++ ) {

		il_scope& item = state.scopes [ static_cast < size_t > ( i ) ];
		int32_t best = 0;
		uint32_t best_size = state.code_size + 1;

		for ( int32_t k = 1; k < state.scopes.count ( ); k++ ) {

			if ( k == i )
				continue;

			const il_scope& other = state.scopes [ static_cast < size_t > ( k ) ];
			uint32_t span = other.end - other.start;
			uint32_t mine = item.end - item.start;

			if ( other.start <= item.start && item.end <= other.end && ( span > mine || ( span == mine && k < i ) ) && span < best_size ) {

				best = k;
				best_size = span;

			}

		}

		item.parent = best;

	}

	for ( int32_t i = 1; i < state.scopes.count ( ); i++ ) {

		int32_t depth = 0;

		for ( int32_t at = i; at > 0 && depth < 256; at = state.scopes [ static_cast < size_t > ( at ) ].parent )
			depth++;

		state.scopes [ static_cast < size_t > ( i ) ].depth = depth;

	}

	for ( il_scope& item : state.scopes )
		item.entry = block_of ( state, item.start );

	for ( il_block& item : state.blocks )
		item.scope = scope_at ( state, item.start );

}
