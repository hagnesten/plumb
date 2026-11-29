#include "analysis/wasm/wasm.h"
#include "wasm/decoder/decoder.h"
#include "base/leb/leb.h"

x86::flow analysis::wasm_flow ( wasm::flow value ) {

	switch ( value ) {

		case wasm::flow::JUMP:
			return x86::flow::JUMP;

		case wasm::flow::BRANCH:
			return x86::flow::BRANCH;

		case wasm::flow::CALL:
			return x86::flow::CALL;

		case wasm::flow::RETURN:
			return x86::flow::RETURN;

		case wasm::flow::STOP:
			return x86::flow::STOP;

		default:
			return x86::flow::NONE;

	}

}

bool analysis::wasm_string ( const database& db, uint64_t value, uint64_t& address ) {

	const loader::binary* file = db.file;

	if ( !file || !file->wasm || file->strings.empty ( ) )
		return false;

	value &= 0xFFFFFFFFull;

	for ( const loader::wasm_segment& item : file->wasm->segments ) {

		if ( !item.active || value < item.memory || value - item.memory >= item.size )
			continue;

		uint64_t offset = item.file + ( value - item.memory );
		int32_t low = 0;
		int32_t high = file->strings.count ( ) - 1;

		while ( low <= high ) {

			int32_t middle = ( low + high ) / 2;
			uint64_t at = file->strings [ static_cast < size_t > ( middle ) ].offset;

			if ( at == offset ) {

				address = offset;

				return true;

			}

			if ( at < offset )
				low = middle + 1;
			else
				high = middle - 1;

		}

		return false;

	}

	return false;

}

bool analysis::wasm_decode ( const database& db, uint64_t address, machine_ins& out ) {

	const uint8_t* bytes = nullptr;
	uint64_t room = 0;

	out = machine_ins ( );
	out.cpu = isa::WASM;
	out.address = address;

	if ( !bytecode_bounds ( db, address, bytes, room ) )
		return false;

	wasm::instruction& w = out.body.as_wasm;
	bool head = db.function_starting ( address ) >= 0;

	if ( !( head ? wasm::decode_locals ( bytes, static_cast < size_t > ( room ), address, w ) : wasm::decode ( bytes, static_cast < size_t > ( room ), address, w ) ) )
		return false;

	const loader::wasm_image* image = db.file->wasm;

	w.names = image;
	out.length = w.length;
	out.control = wasm_flow ( w.control );

	if ( image && ( w.kind == wasm::role::CALL || w.kind == wasm::role::TAIL ) && w.operands [ 0 ].type == wasm::kind::FUNCTION ) {

		uint64_t target = loader::wasm_function_address ( *image, w.operands [ 0 ].index );

		if ( target ) {

			out.direct = true;
			out.target = target;
			w.target = target;
			w.resolved = true;

		}

	}

	const bytecode_link* link = bytecode_link_at ( db, address );

	if ( link ) {

		out.control = link->control;
		out.direct = link->direct;
		out.target = link->direct ? link->target : 0;
		out.conditional = link->conditional;
		w.target = out.target;
		w.resolved = link->direct;

	}

	return true;

}

void analysis::wasm_effect ( const database& db, const machine_ins& ins, machine_effect& fx ) {

	const wasm::instruction& w = ins.body.as_wasm;
	const loader::wasm_image* image = db.file ? db.file->wasm : nullptr;

	if ( !image )
		return;

	if ( ( w.opcode == 0x23 || w.opcode == 0x24 ) && w.operands [ 0 ].index < image->global_addresses.size ( ) ) {

		fx.referenced = true;
		fx.target = image->global_addresses [ w.operands [ 0 ].index ];
		fx.type = w.opcode == 0x23 ? ref::READ : ref::WRITE;

		return;

	}

	if ( w.opcode == 0x41 ) {

		uint64_t found = 0;

		if ( wasm_string ( db, static_cast < uint64_t > ( w.operands [ 0 ].value ), found ) ) {

			fx.valued = true;
			fx.value = found;
			fx.type = ref::READ;

		}

		return;

	}

	if ( w.opcode == 0xD2 ) {

		uint64_t target = loader::wasm_function_address ( *image, w.operands [ 0 ].index );

		if ( target ) {

			fx.valued = true;
			fx.value = target;
			fx.type = ref::ADDRESS;

		}

	}

}

uint32_t analysis::wasm_catch_count ( const uint8_t* data, uint64_t at, uint64_t end ) {

	uint32_t count = 0;
	int32_t depth = 0;

	while ( at < end ) {

		wasm::instruction ins;

		if ( !wasm::decode ( data + at, static_cast < size_t > ( end - at ), at, ins ) )
			break;

		at += ins.length;

		if ( wasm::structured ( ins.kind ) )
			depth++;
		else if ( ins.kind == wasm::role::END || ins.kind == wasm::role::DELEGATE ) {

			if ( !depth )
				return ins.kind == wasm::role::DELEGATE ? 1 : count;

			depth--;

		} else if ( ins.kind == wasm::role::CATCH && !depth )
			count++;

	}

	return count;

}

bool analysis::wasm_handlers ( const database& db, uint64_t site, base::list < uint64_t >& out ) {

	base::list < uint64_t > found;

	out.clear ( );

	if ( !bytecode_targets ( db, site, found ) )
		return false;

	for ( uint64_t value : found ) {

		if ( value )
			out.push ( value );

	}

	return true;

}

bool analysis::wasm_remark ( const database& db, uint64_t address, const machine_ins& ins, base::writer& out ) {

	const loader::wasm_image* image = db.file ? db.file->wasm : nullptr;
	const wasm::instruction& w = ins.body.as_wasm;
	bool said = false;

	if ( !image || ins.cpu != isa::WASM )
		return false;

	if ( w.kind == wasm::role::LOCALS ) {

		int32_t index = loader::wasm_function_at ( *image, address );

		if ( index < 0 )
			return false;

		const loader::wasm_function& item = image->functions [ static_cast < size_t > ( index ) ];

		loader::wasm_signature ( *image, item.type, out, item.index );

		return true;

	}

	int32_t hint = image->hints.empty ( ) ? -1 : loader::wasm_hint_at ( *image, address );

	if ( hint >= 0 ) {

		out.add ( hint ? L"likely" : L"unlikely" );
		said = true;

	}

	if ( w.kind == wasm::role::TRY || w.kind == wasm::role::TRY_TABLE ) {

		base::list < uint64_t > handlers;

		if ( wasm_handlers ( db, address, handlers ) && !handlers.empty ( ) ) {

			out.add ( said ? L", " : L"" ).add ( handlers.count ( ) == 1 ? L"handler" : L"handlers" );

			for ( uint64_t value : handlers )
				out.add ( L" loc_" ).hex ( value, 8 );

			said = true;

		}

	}

	return said;

}

void analysis::wasm_sweep ( database& db, const loader::binary& file, base::list < xref >& found ) {

	const loader::wasm_image* image = file.wasm;

	if ( !image )
		return;

	bytecode_state& state = *db.code_state;
	base::list < wasm_frame > frames;
	base::list < wasm_pending > pending;
	base::list < wasm_wait > waits;
	uint64_t closing = 0;

	auto resolve = [ & ] ( uint32_t level, uint64_t target ) {

		uint32_t from = frames [ level ].pending;
		uint32_t kept = from;

		for ( uint32_t i = from; i < pending.size ( ); i++ ) {

			const wasm_pending& item = pending [ i ];

			if ( item.level != level ) {

				pending [ kept++ ] = item;

				continue;

			}

			bytecode_link& link = state.links [ item.link ];

			if ( item.item >= 0 ) {

				state.cases [ static_cast < size_t > ( item.item ) ] = target;
				bytecode_ref ( found, target, link.address, ref::TABLE );

			} else {

				link.target = target;
				link.direct = true;
				bytecode_ref ( found, target, link.address, link.conditional ? ref::BRANCH : ref::JUMP );

			}

			bytecode_label ( db, target );

		}

		pending.resize ( kept );

	};

	auto branch = [ & ] ( uint32_t depth, uint32_t link_index, int32_t item ) {

		if ( depth >= frames.size ( ) ) {

			if ( item < 0 )
				state.links [ link_index ].control = x86::flow::STOP;

			return;

		}

		uint32_t level = static_cast < uint32_t > ( frames.size ( ) ) - 1 - depth;
		const wasm_frame& frame = frames [ level ];
		bytecode_link& link = state.links [ link_index ];

		if ( !level ) {

			if ( !closing || ( item < 0 && !link.conditional ) ) {

				if ( item < 0 )
					link.control = x86::flow::RETURN;

				return;

			}

			if ( item >= 0 ) {

				state.cases [ static_cast < size_t > ( item ) ] = closing;
				bytecode_ref ( found, closing, link.address, ref::TABLE );

			} else {

				link.target = closing;
				link.direct = true;
				bytecode_ref ( found, closing, link.address, ref::BRANCH );

			}

			bytecode_label ( db, closing );

			return;

		}

		if ( frame.kind == wasm::role::LOOP ) {

			if ( item >= 0 ) {

				state.cases [ static_cast < size_t > ( item ) ] = frame.start;
				bytecode_ref ( found, frame.start, link.address, ref::TABLE );

			} else {

				link.target = frame.start;
				link.direct = true;
				bytecode_ref ( found, frame.start, link.address, link.conditional ? ref::BRANCH : ref::JUMP );

			}

			bytecode_label ( db, frame.start );

			return;

		}

		wasm_pending& made = pending.emplace ( );

		made.level = level;
		made.link = link_index;
		made.item = item;

	};

	auto add_link = [ & ] ( uint64_t address, x86::flow control, bool conditional ) {

		bytecode_link& link = state.links.emplace ( );

		link.address = address;
		link.control = control;
		link.conditional = conditional;

		return static_cast < uint32_t > ( state.links.count ( ) - 1 );

	};

	auto outer_try = [ & ] ( int32_t level ) {

		for ( int32_t k = level; k > 0; k-- ) {

			const wasm_frame& frame = frames [ static_cast < size_t > ( k ) ];

			if ( frame.kind == wasm::role::TRY && frame.handlers >= 0 && !frame.filled )
				return k;

		}

		return -1;

	};

	auto settle = [ & ] ( uint32_t level, uint64_t handler, bool drop ) {

		uint32_t kept = 0;

		for ( uint32_t i = 0; i < waits.size ( ); i++ ) {

			wasm_wait item = waits [ i ];

			if ( item.level != level ) {

				waits [ kept++ ] = item;

				continue;

			}

			if ( handler ) {

				state.cases [ item.slot ] = handler;
				bytecode_ref ( found, handler, item.site, ref::BRANCH );
				bytecode_label ( db, handler );

				continue;

			}

			int32_t further = drop ? -1 : outer_try ( static_cast < int32_t > ( level ) - 1 );

			if ( further >= 0 ) {

				item.level = static_cast < uint32_t > ( further );
				waits [ kept++ ] = item;

			}

		}

		waits.resize ( kept );

	};

	for ( const loader::wasm_function& item : image->functions ) {

		const uint8_t* body = file.data + item.start;
		uint64_t span = item.end - item.start;
		wasm::instruction ins;

		if ( !wasm::decode_locals ( body, static_cast < size_t > ( span ), item.start, ins ) )
			continue;

		function_info& made = db.functions.emplace ( );

		made.start = item.start;
		made.end = item.end;
		bytecode_mark ( db, item.start, ins.length );
		db.decoded++;

		uint64_t at = item.start + ins.length;

		frames.clear ( );
		pending.clear ( );
		waits.clear ( );
		closing = item.end > item.start && file.data [ item.end - 1 ] == 0x0B ? item.end - 1 : 0;

		wasm_frame& outer = frames.emplace ( );

		outer.start = item.start;
		outer.kind = wasm::role::LOCALS;

		while ( at < item.end && !frames.empty ( ) ) {

			if ( !wasm::decode ( file.data + at, static_cast < size_t > ( item.end - at ), at, ins ) )
				break;

			bytecode_mark ( db, at, ins.length );
			db.decoded++;

			uint64_t next = at + ins.length;

			switch ( ins.kind ) {

				case wasm::role::IF: {

					uint32_t link = add_link ( at, x86::flow::BRANCH, true );
					wasm_frame& frame = frames.emplace ( );

					frame.start = at;
					frame.kind = ins.kind;
					frame.opening = static_cast < int32_t > ( link );
					frame.pending = static_cast < uint32_t > ( pending.size ( ) );

					break;

				}

				case wasm::role::BLOCK:
				case wasm::role::LOOP:
				case wasm::role::TRY:
				case wasm::role::TRY_TABLE: {

					int32_t handlers = -1;

					if ( ins.kind == wasm::role::TRY_TABLE && ins.operands [ 1 ].count ) {

						uint32_t link = add_link ( at, x86::flow::BRANCH, true );
						uint64_t walk = ins.operands [ 1 ].at;

						state.links [ link ].first = static_cast < uint32_t > ( state.cases.size ( ) );
						state.links [ link ].count = ins.operands [ 1 ].count;

						for ( uint32_t k = 0; k < ins.operands [ 1 ].count; k++ ) {

							uint8_t clause = walk < ins.length ? ins.bytes [ walk ] : 0xFF;
							uint32_t tag = 0;
							uint32_t depth = 0xFFFFFFFFu;

							walk++;

							if ( clause < 2 && !base::read_u32 ( ins.bytes, ins.length, walk, tag ) )
								clause = 0xFF;

							if ( clause <= 3 && !base::read_u32 ( ins.bytes, ins.length, walk, depth ) )
								depth = 0xFFFFFFFFu;

							state.cases.push ( 0 );
							branch ( depth, link, static_cast < int32_t > ( state.cases.size ( ) - 1 ) );

						}

					} else if ( ins.kind == wasm::role::TRY ) {

						uint32_t slots = wasm_catch_count ( file.data, next, item.end );

						if ( slots ) {

							uint32_t link = add_link ( at, x86::flow::BRANCH, true );

							state.links [ link ].first = static_cast < uint32_t > ( state.cases.size ( ) );
							state.links [ link ].count = slots;
							handlers = static_cast < int32_t > ( link );

							for ( uint32_t k = 0; k < slots; k++ )
								state.cases.push ( 0 );

						}

					}

					wasm_frame& frame = frames.emplace ( );

					frame.start = at;
					frame.kind = ins.kind;
					frame.pending = static_cast < uint32_t > ( pending.size ( ) );
					frame.handlers = handlers;

					break;

				}

				case wasm::role::ELSE:
				case wasm::role::CATCH: {

					if ( frames.size ( ) < 2 )
						break;

					wasm_frame& top = frames.back ( );

					if ( ins.kind == wasm::role::CATCH && top.kind == wasm::role::TRY && top.handlers >= 0 ) {

						const bytecode_link& owner = state.links [ static_cast < size_t > ( top.handlers ) ];

						if ( top.filled < owner.count ) {

							state.cases [ owner.first + top.filled ] = next;
							bytecode_ref ( found, next, owner.address, ref::BRANCH );

						}

						if ( !top.filled++ )
							settle ( static_cast < uint32_t > ( frames.size ( ) ) - 1, next, false );

					}
					uint32_t link = add_link ( at, x86::flow::JUMP, false );
					wasm_pending& wait = pending.emplace ( );

					wait.level = static_cast < uint32_t > ( frames.size ( ) ) - 1;
					wait.link = link;

					if ( top.opening >= 0 ) {

						bytecode_link& opening = state.links [ static_cast < size_t > ( top.opening ) ];

						opening.target = next;
						opening.direct = true;
						bytecode_ref ( found, next, opening.address, ref::BRANCH );
						top.opening = -1;

					}

					bytecode_label ( db, next );

					break;

				}

				case wasm::role::DELEGATE:
				case wasm::role::END: {

					if ( frames.size ( ) == 1 ) {

						if ( ins.kind == wasm::role::END )
							add_link ( at, x86::flow::RETURN, false );

						frames.pop ( );

						break;

					}

					uint32_t level = static_cast < uint32_t > ( frames.size ( ) ) - 1;
					wasm_frame& top = frames.back ( );
					uint64_t landing = ins.kind == wasm::role::END ? at : next;

					if ( ins.kind == wasm::role::DELEGATE && top.kind == wasm::role::TRY && top.handlers >= 0 && !top.filled ) {

						const bytecode_link& owner = state.links [ static_cast < size_t > ( top.handlers ) ];
						uint32_t depth = ins.operands [ 0 ].index;
						int32_t target = static_cast < int32_t > ( level ) - 1 - static_cast < int32_t > ( depth < 0x10000 ? depth : 0x10000 );
						int32_t holder = target > 0 ? outer_try ( target ) : -1;

						if ( holder >= 0 && owner.count ) {

							wasm_wait& made = waits.emplace ( );

							made.level = static_cast < uint32_t > ( holder );
							made.slot = owner.first;
							made.site = owner.address;

						}

						top.filled = 1;

					}

					settle ( level, 0, false );

					if ( top.opening >= 0 ) {

						bytecode_link& opening = state.links [ static_cast < size_t > ( top.opening ) ];

						opening.target = landing;
						opening.direct = true;
						bytecode_ref ( found, landing, opening.address, ref::BRANCH );
						bytecode_label ( db, landing );

					}

					resolve ( level, landing );
					frames.pop ( );

					break;

				}

				case wasm::role::BREAK:
				case wasm::role::BREAK_IF: {

					uint32_t link = add_link ( at, ins.kind == wasm::role::BREAK ? x86::flow::JUMP : x86::flow::BRANCH, ins.kind == wasm::role::BREAK_IF );

					branch ( ins.operands [ 0 ].index, link, -1 );

					break;

				}

				case wasm::role::BREAK_TABLE: {

					uint32_t link = add_link ( at, x86::flow::JUMP, false );
					uint32_t total = ins.operands [ 0 ].count;
					uint64_t walk = ins.operands [ 0 ].at;

					state.links [ link ].first = static_cast < uint32_t > ( state.cases.size ( ) );
					state.links [ link ].count = total + 1;

					for ( uint32_t k = 0; k <= total; k++ ) {

						uint32_t depth = ins.operands [ 1 ].index;

						if ( k < total && !base::read_u32 ( ins.bytes, ins.length, walk, depth ) )
							depth = 0xFFFFFFFFu;

						state.cases.push ( 0 );
						branch ( depth, link, static_cast < int32_t > ( state.cases.size ( ) - 1 ) );

					}

					break;

				}

				case wasm::role::CALL:
				case wasm::role::TAIL:

					if ( ins.operands [ 0 ].type == wasm::kind::FUNCTION ) {

						uint64_t target = loader::wasm_function_address ( *image, ins.operands [ 0 ].index );

						if ( target )
							bytecode_ref ( found, target, at, ref::CALL );

					}

					break;

				default:

					if ( ( ins.opcode == 0x23 || ins.opcode == 0x24 ) && ins.operands [ 0 ].index < image->global_addresses.size ( ) )
						bytecode_ref ( found, image->global_addresses [ ins.operands [ 0 ].index ], at, ins.opcode == 0x23 ? ref::READ : ref::WRITE );
					else if ( ins.opcode == 0xD2 ) {

						uint64_t target = loader::wasm_function_address ( *image, ins.operands [ 0 ].index );

						if ( target )
							bytecode_ref ( found, target, at, ref::ADDRESS );

					} else if ( ins.opcode == 0x41 ) {

						uint64_t text = 0;

						if ( wasm_string ( db, static_cast < uint64_t > ( ins.operands [ 0 ].value ), text ) )
							bytecode_ref ( found, text, at, ref::READ );

					}

					break;

			}

			at = next;

		}

	}

	for ( const loader::wasm_element& item : image->elements ) {

		uint64_t target = loader::wasm_function_address ( *image, item.function );

		if ( target )
			bytecode_ref ( found, target, item.address, ref::POINTER );

	}

}
