#include "wire/protocol/protocol.h"
#include "wire/decode/reader/reader.h"

uint64_t wire::load_field ( const uint8_t* data, int32_t size, const field_guess& field ) {

	if ( !field.found || field.offset + field.size > size )
		return 0;

	if ( field.size == 1 )
		return data [ field.offset ];

	if ( field.size == 2 )
		return load_u16 ( data + field.offset, field.big );

	return load_u32 ( data + field.offset, field.big );

}

void wire::store_field ( uint8_t* data, const field_guess& field, uint64_t value ) {

	for ( int32_t i = 0; i < field.size; i++ ) {

		int32_t shift = field.big ? ( field.size - 1 - i ) * 8 : i * 8;

		data [ field.offset + i ] = static_cast < uint8_t > ( value >> shift );

	}

}

bool wire::fields_overlap ( const field_guess& a, const field_guess& b ) {

	return a.found && b.found && a.offset < b.offset + b.size && b.offset < a.offset + a.size;

}

int32_t wire::split_messages ( const capture& source, bool outgoing, protocol_report& out, base::list < message_ref >& messages ) {

	base::list < uint64_t > sockets;

	messages.clear ( );

	for ( const packet& item : source.packets ) {

		if ( item.outgoing != outgoing )
			continue;

		bool known = false;

		for ( uint64_t id : sockets )
			known = known || id == item.socket;

		if ( !known )
			sockets.push ( item.socket );

	}

	for ( int32_t kind = 0; kind < static_cast < int32_t > ( prefix::VARINT ); kind++ ) {

		bool all = !sockets.empty ( );
		int32_t found = 0;

		for ( uint64_t id : sockets ) {

			base::list < uint8_t > stream;
			base::list < frame_span > spans;

			for ( const packet& item : source.packets ) {

				if ( item.outgoing == outgoing && item.socket == id ) {

					for ( uint8_t b : item.bytes )
						stream.push ( b );

				}

			}

			all = all && split_frames ( stream.data ( ), stream.count ( ), static_cast < prefix > ( kind ), spans ) && spans.count ( ) >= 2;
			found += spans.count ( );

		}

		if ( !all || found < 3 )
			continue;

		out.framed = true;
		out.framing = static_cast < prefix > ( kind );

		int32_t stream_index = 0;

		for ( uint64_t id : sockets ) {

			base::list < uint8_t > stream;
			base::list < frame_span > spans;
			base::list < int32_t > owners;
			int32_t packet_index = 0;

			for ( const packet& item : source.packets ) {

				if ( item.outgoing == outgoing && item.socket == id ) {

					for ( uint8_t b : item.bytes ) {

						stream.push ( b );
						owners.push ( packet_index );

					}

				}

				packet_index++;

			}

			split_frames ( stream.data ( ), stream.count ( ), static_cast < prefix > ( kind ), spans );

			for ( const frame_span& span : spans ) {

				message_ref& made = messages.emplace ( );

				made.stream = stream_index;
				made.order = messages.count ( );
				made.packet = owners [ static_cast < size_t > ( span.start + span.header + span.length - 1 ) ];

				for ( int32_t i = 0; i < span.length; i++ )
					made.bytes.push ( stream [ static_cast < size_t > ( span.start + span.header + i ) ] );

			}

			stream_index++;

		}

		out.messages = messages.count ( );

		return out.messages;

	}

	int32_t packet_index = 0;

	for ( const packet& item : source.packets ) {

		if ( item.outgoing == outgoing && !item.bytes.empty ( ) ) {

			message_ref& made = messages.emplace ( );

			made.packet = packet_index;
			made.order = messages.count ( );

			for ( uint8_t b : item.bytes )
				made.bytes.push ( b );

			for ( int32_t i = 0; i < sockets.count ( ); i++ ) {

				if ( sockets [ static_cast < size_t > ( i ) ] == item.socket )
					made.stream = i;

			}

		}

		packet_index++;

	}

	out.messages = messages.count ( );

	return out.messages;

}

wire::field_guess wire::guess_length ( const base::list < message_ref >& messages ) {

	field_guess best;
	int32_t count = messages.count ( );

	if ( count < 3 )
		return best;

	int32_t smallest = 1 << 30;
	bool varied = false;

	for ( const message_ref& item : messages ) {

		smallest = item.bytes.count ( ) < smallest ? item.bytes.count ( ) : smallest;
		varied = varied || item.bytes.count ( ) != messages [ 0 ].bytes.count ( );

	}

	for ( int32_t size = 1; size <= 4; size *= 2 ) {

		for ( int32_t offset = 0; offset + size <= field_scan_bytes && offset + size <= smallest; offset++ ) {

			for ( int32_t big = 0; big < ( size > 1 ? 2 : 1 ); big++ ) {

				field_guess candidate;
				int32_t hits = 0;
				int32_t trailing_hits = 0;

				candidate.found = true;
				candidate.offset = offset;
				candidate.size = size;
				candidate.big = big != 0;

				for ( const message_ref& item : messages ) {

					uint64_t value = load_field ( item.bytes.data ( ), item.bytes.count ( ), candidate );

					hits += value == static_cast < uint64_t > ( item.bytes.count ( ) ) ? 1 : 0;
					trailing_hits += value == static_cast < uint64_t > ( item.bytes.count ( ) - offset - size ) ? 1 : 0;

				}

				candidate.inclusive = hits >= trailing_hits;
				candidate.percent = ( hits > trailing_hits ? hits : trailing_hits ) * 100 / count;

				if ( candidate.percent >= 90 && ( varied || size > 1 ) && ( !best.found || candidate.percent >= best.percent ) )
					best = candidate;

			}

		}

	}

	return best;

}

wire::field_guess wire::guess_sequence ( const base::list < message_ref >& messages, const field_guess& length ) {

	field_guess best;

	if ( messages.count ( ) < 4 )
		return best;

	int32_t smallest = 1 << 30;

	for ( const message_ref& item : messages )
		smallest = item.bytes.count ( ) < smallest ? item.bytes.count ( ) : smallest;

	for ( int32_t size = 1; size <= 4; size *= 2 ) {

		for ( int32_t offset = 0; offset + size <= field_scan_bytes && offset + size <= smallest; offset++ ) {

			for ( int32_t big = 0; big < ( size > 1 ? 2 : 1 ); big++ ) {

				field_guess candidate;
				int32_t pairs = 0;
				int32_t steps = 0;
				uint64_t last_value [ 64 ] = { };
				bool seen [ 64 ] = { };
				uint64_t distinct_first = 0;
				bool distinct = false;
				uint64_t mask = size == 4 ? 0xFFFFFFFFull : ( size == 2 ? 0xFFFFull : 0xFFull );

				candidate.found = true;
				candidate.offset = offset;
				candidate.size = size;
				candidate.big = big != 0;

				if ( fields_overlap ( candidate, length ) )
					continue;

				for ( int32_t i = 0; i < messages.count ( ); i++ ) {

					const message_ref& item = messages [ static_cast < size_t > ( i ) ];
					uint64_t value = load_field ( item.bytes.data ( ), item.bytes.count ( ), candidate );
					int32_t stream = item.stream & 63;

					if ( i == 0 )
						distinct_first = value;
					else if ( value != distinct_first )
						distinct = true;

					if ( seen [ stream ] ) {

						pairs++;

						if ( value == ( ( last_value [ stream ] + 1 ) & mask ) )
							steps++;

					}

					seen [ stream ] = true;
					last_value [ stream ] = value;

				}

				candidate.percent = pairs ? steps * 100 / pairs : 0;

				if ( distinct && pairs >= 3 && candidate.percent >= 70 && ( !best.found || candidate.percent > best.percent || ( candidate.percent == best.percent && size == 2 ) ) )
					best = candidate;

			}

		}

	}

	return best;

}

wire::field_guess wire::guess_opcode ( const base::list < message_ref >& messages, const field_guess& length, const field_guess& sequence ) {

	field_guess best;
	int32_t best_score = -1;
	int32_t best_distinct = 1 << 30;
	int32_t smallest = 1 << 30;

	if ( messages.empty ( ) )
		return best;

	for ( const message_ref& item : messages )
		smallest = item.bytes.count ( ) < smallest ? item.bytes.count ( ) : smallest;

	for ( int32_t size = 1; size <= 2; size++ ) {

		for ( int32_t offset = 0; offset + size <= field_scan_bytes && offset + size <= smallest; offset++ ) {

			for ( int32_t big = 0; big < ( size > 1 ? 2 : 1 ); big++ ) {

				field_guess candidate;
				uint64_t values [ type_limit ] = { };
				int32_t counts [ type_limit ] = { };
				int32_t sizes [ type_limit ] = { };
				int32_t size_hits [ type_limit ] = { };
				int32_t distinct = 0;
				bool overflow = false;

				candidate.found = true;
				candidate.offset = offset;
				candidate.size = size;
				candidate.big = big != 0;

				if ( fields_overlap ( candidate, length ) || fields_overlap ( candidate, sequence ) )
					continue;

				for ( const message_ref& item : messages ) {

					uint64_t value = load_field ( item.bytes.data ( ), item.bytes.count ( ), candidate );
					int32_t slot = -1;

					for ( int32_t k = 0; k < distinct; k++ ) {

						if ( values [ k ] == value )
							slot = k;

					}

					if ( slot < 0 ) {

						if ( distinct >= type_limit ) {

							overflow = true;

							break;

						}

						slot = distinct++;
						values [ slot ] = value;
						sizes [ slot ] = item.bytes.count ( );

					}

					counts [ slot ]++;
					size_hits [ slot ] += item.bytes.count ( ) == sizes [ slot ] ? 1 : 0;

				}

				if ( overflow || distinct < 2 || distinct > 32 )
					continue;

				int32_t score = 0;

				for ( int32_t k = 0; k < distinct; k++ )
					score += counts [ k ] >= 2 ? size_hits [ k ] : 0;

				if ( score > best_score || ( score == best_score && distinct < best_distinct ) ) {

					best = candidate;
					best_score = score;
					best_distinct = distinct;

				}

			}

		}

	}

	return best;

}

bool wire::analyze_protocol ( const capture& source, bool outgoing, uint64_t main_base, uint64_t main_size, protocol_report& out ) {

	base::list < message_ref > messages;

	out = protocol_report ( );
	split_messages ( source, outgoing, out, messages );

	if ( messages.count ( ) < 3 )
		return false;

	out.length = guess_length ( messages );
	out.sequence = guess_sequence ( messages, out.length );
	out.opcode = guess_opcode ( messages, out.length, out.sequence );

	for ( const message_ref& item : messages ) {

		uint64_t opcode = out.opcode.found ? load_field ( item.bytes.data ( ), item.bytes.count ( ), out.opcode ) : 0;
		int32_t slot = -1;

		for ( int32_t i = 0; i < out.types.count ( ); i++ ) {

			if ( out.types [ static_cast < size_t > ( i ) ].opcode == opcode )
				slot = i;

		}

		if ( slot < 0 ) {

			message_type& made = out.types.emplace ( );

			made.opcode = opcode;
			made.min_size = item.bytes.count ( );
			made.max_size = item.bytes.count ( );
			made.first_packet = item.packet;
			slot = out.types.count ( ) - 1;

		}

		message_type& type = out.types [ static_cast < size_t > ( slot ) ];

		type.count++;
		type.min_size = item.bytes.count ( ) < type.min_size ? item.bytes.count ( ) : type.min_size;
		type.max_size = item.bytes.count ( ) > type.max_size ? item.bytes.count ( ) : type.max_size;

		const packet& origin = source.packets [ static_cast < size_t > ( item.packet ) ];
		int32_t program_frames = 0;

		for ( int32_t i = 0; i < origin.depth && program_frames < 2; i++ ) {

			uint64_t address = origin.stack [ i ];

			if ( address < main_base || address >= main_base + main_size )
				continue;

			base::list < type_site >& sites = program_frames == 0 ? type.senders : type.origins;
			int32_t at = -1;

			for ( int32_t k = 0; k < sites.count ( ); k++ ) {

				if ( sites [ static_cast < size_t > ( k ) ].address == address )
					at = k;

			}

			if ( at < 0 ) {

				type_site& site = sites.emplace ( );

				site.address = address;
				at = sites.count ( ) - 1;

			}

			sites [ static_cast < size_t > ( at ) ].count++;
			program_frames++;

		}

	}

	for ( int32_t i = 1; i < out.types.count ( ); i++ ) {

		message_type moving = out.types [ static_cast < size_t > ( i ) ];
		int32_t k = i - 1;

		while ( k >= 0 && out.types [ static_cast < size_t > ( k ) ].opcode > moving.opcode ) {

			out.types [ static_cast < size_t > ( k + 1 ) ] = out.types [ static_cast < size_t > ( k ) ];
			k--;

		}

		out.types [ static_cast < size_t > ( k + 1 ) ] = moving;

	}

	return true;

}

bool wire::build_message ( const protocol_report& report, uint64_t opcode, const uint8_t* body, int32_t body_size, uint64_t sequence, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( body_size <= 0 || body_size > packet_limit )
		return false;

	base::list < uint8_t > message;

	for ( int32_t i = 0; i < body_size; i++ )
		message.push ( body [ i ] );

	if ( report.opcode.found )
		store_field ( message.data ( ), report.opcode, opcode );

	if ( report.sequence.found )
		store_field ( message.data ( ), report.sequence, sequence );

	if ( report.length.found ) {

		store_field ( message.data ( ), report.length, static_cast < uint64_t > ( report.length.inclusive ? body_size : body_size - report.length.offset - report.length.size ) );

	}

	if ( report.framed ) {

		uint64_t size = static_cast < uint64_t > ( body_size );
		prefix kind = report.framing;

		if ( kind == prefix::U32_BIG_WITH_HEADER )
			size += 4;

		int32_t width = kind == prefix::U16_BIG || kind == prefix::U16_LITTLE ? 2 : 4;
		bool big = kind == prefix::U32_BIG || kind == prefix::U16_BIG || kind == prefix::U32_BIG_WITH_HEADER;

		for ( int32_t i = 0; i < width; i++ )
			out.push ( static_cast < uint8_t > ( size >> ( ( big ? width - 1 - i : i ) * 8 ) ) );

	}

	for ( uint8_t b : message )
		out.push ( b );

	return true;

}