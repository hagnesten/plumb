#include "base/zstd/zstd.h"

const int16_t base::zstd_ll_default [ 36 ] = { 4, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 2, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 2, 1, 1, 1, 1, 1, -1, -1, -1, -1 };

const int16_t base::zstd_ml_default [ 53 ] = { 1, 4, 3, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, -1, -1, -1, -1, -1, -1 };

const int16_t base::zstd_of_default [ 29 ] = { 1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, -1, -1, -1, -1 };

const uint32_t base::zstd_ll_base [ 36 ] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 18, 20, 22, 24, 28, 32, 40, 48, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768, 65536 };

const uint8_t base::zstd_ll_bits [ 36 ] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };

const uint32_t base::zstd_ml_base [ 53 ] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 37, 39, 41, 43, 47, 51, 59, 67, 83, 99, 131, 259, 515, 1027, 2051, 4099, 8195, 16387, 32771, 65539 };

const uint8_t base::zstd_ml_bits [ 53 ] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 4, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };

void base::back_start ( bit_reader_back& reader, const uint8_t* data, uint64_t size ) {

	reader.data = data;
	reader.overflow = false;
	reader.container = 0;
	reader.available = 0;
	reader.position = 0;

	if ( !size || !data [ size - 1 ] ) {

		reader.overflow = true;

		return;

	}

	int32_t high = 7;

	while ( !( data [ size - 1 ] >> high ) )
		high--;

	reader.position = static_cast < int64_t > ( size - 1 ) * 8 + high;

}

uint64_t base::back_read ( bit_reader_back& reader, int32_t count ) {

	if ( count <= 0 )
		return 0;

	int64_t start = reader.position - count;
	uint64_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t at = start + i;
		uint64_t bit = 0;

		if ( at >= 0 )
			bit = ( reader.data [ at >> 3 ] >> ( at & 7 ) ) & 1;

		value |= bit << i;

	}

	reader.position = start;

	if ( reader.position < 0 )
		reader.overflow = true;

	return value;

}

bool base::fse_build ( const int16_t* counts, int32_t symbols, int32_t log, fse_table& out ) {

	int32_t size = 1 << log;
	int32_t high = size - 1;
	uint16_t next [ 256 ];
	int32_t used = 0;

	if ( log > 9 || symbols > 256 )
		return false;

	out.log = log;

	for ( int32_t i = 0; i < size; i++ )
		out.entries [ i ].symbol = 0xFF;

	for ( int32_t s = 0; s < symbols; s++ ) {

		if ( counts [ s ] == -1 ) {

			out.entries [ high-- ].symbol = static_cast < uint8_t > ( s );
			next [ s ] = 1;
			used++;

		} else
			next [ s ] = static_cast < uint16_t > ( counts [ s ] > 0 ? counts [ s ] : 0 );

	}

	int32_t position = 0;
	int32_t step = ( size >> 1 ) + ( size >> 3 ) + 3;
	int32_t mask = size - 1;

	for ( int32_t s = 0; s < symbols; s++ ) {

		for ( int32_t i = 0; i < counts [ s ]; i++ ) {

			out.entries [ position ].symbol = static_cast < uint8_t > ( s );
			position = ( position + step ) & mask;

			while ( position > high )
				position = ( position + step ) & mask;

		}

	}

	if ( position != 0 )
		return false;

	for ( int32_t i = 0; i < size; i++ ) {

		uint8_t symbol = out.entries [ i ].symbol;
		uint32_t x = next [ symbol ]++;
		int32_t top = 0;

		while ( ( x >> ( top + 1 ) ) != 0 )
			top++;

		out.entries [ i ].bits = static_cast < uint8_t > ( log - top );
		out.entries [ i ].base = static_cast < uint16_t > ( ( x << ( log - top ) ) - static_cast < uint32_t > ( size ) );

	}

	return true;

}

bool base::fse_read_counts ( const uint8_t* data, uint64_t size, int32_t max_symbol, int16_t* counts, int32_t& symbols, int32_t& log, uint64_t& used ) {

	uint64_t bit_position = 0;
	auto take = [ & ] ( int32_t count ) {

		uint32_t value = 0;

		for ( int32_t i = 0; i < count; i++ ) {

			uint64_t at = bit_position + static_cast < uint64_t > ( i );
			uint32_t bit = at / 8 < size ? ( data [ at / 8 ] >> ( at % 8 ) ) & 1 : 0;

			value |= bit << i;

		}

		return value;

	};

	if ( size < 1 )
		return false;

	log = static_cast < int32_t > ( take ( 4 ) ) + 5;
	bit_position = 4;

	if ( log > 9 )
		return false;

	int32_t remaining = ( 1 << log ) + 1;
	int32_t threshold = 1 << log;
	int32_t bits = log + 1;
	int32_t symbol = 0;
	bool previous_zero = false;

	while ( remaining > 1 && symbol <= max_symbol ) {

		if ( previous_zero ) {

			while ( true ) {

				uint32_t repeat = take ( 2 );

				bit_position += 2;

				for ( uint32_t k = 0; k < repeat && symbol <= max_symbol; k++ )
					counts [ symbol++ ] = 0;

				if ( repeat != 3 )
					break;

			}

			previous_zero = false;

			continue;

		}

		int32_t limit = ( 2 * threshold - 1 ) - remaining;
		uint32_t value = take ( bits );
		int32_t count = 0;

		if ( static_cast < int32_t > ( value & ( threshold - 1 ) ) < limit ) {

			count = static_cast < int32_t > ( value & ( threshold - 1 ) );
			bit_position += static_cast < uint64_t > ( bits - 1 );

		} else {

			count = static_cast < int32_t > ( value & ( 2 * threshold - 1 ) );

			if ( count >= threshold )
				count -= limit;

			bit_position += static_cast < uint64_t > ( bits );

		}

		count--;
		remaining -= count < 0 ? -count : count;
		counts [ symbol++ ] = static_cast < int16_t > ( count );
		previous_zero = count == 0;

		while ( remaining < threshold ) {

			bits--;
			threshold >>= 1;

		}

	}

	if ( remaining != 1 )
		return false;

	symbols = symbol;
	used = ( bit_position + 7 ) / 8;

	return used <= size;

}

bool base::huffman_from_weights ( const uint8_t* weights, int32_t count, huffman_table& out ) {

	uint32_t total = 0;
	uint8_t all [ 256 ];

	if ( count < 1 || count > 255 )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( weights [ i ] > 12 )
			return false;

		all [ i ] = weights [ i ];
		total += weights [ i ] ? 1u << ( weights [ i ] - 1 ) : 0;

	}

	if ( !total )
		return false;

	int32_t top = 0;

	while ( ( total >> ( top + 1 ) ) != 0 )
		top++;

	uint32_t rest = ( 1u << ( top + 1 ) ) - total;
	int32_t last = 0;

	while ( ( rest >> last ) != 1 && last < 31 )
		last++;

	if ( rest != ( 1u << last ) )
		return false;

	all [ count ] = static_cast < uint8_t > ( last + 1 );
	count++;
	out.max_bits = top + 1;

	if ( out.max_bits > 11 )
		return false;

	int32_t position = 0;

	for ( int32_t weight = 1; weight <= out.max_bits; weight++ ) {

		for ( int32_t s = 0; s < count; s++ ) {

			if ( all [ s ] != weight )
				continue;

			int32_t run = 1 << ( weight - 1 );

			for ( int32_t i = 0; i < run; i++ ) {

				if ( position >= ( 1 << out.max_bits ) )
					return false;

				out.symbol [ position ] = static_cast < uint8_t > ( s );
				out.bits [ position ] = static_cast < uint8_t > ( out.max_bits + 1 - weight );
				position++;

			}

		}

	}

	return position == ( 1 << out.max_bits );

}

bool base::zstd_literals ( zstd_state& state, const uint8_t* data, uint64_t size, uint64_t& used, list < uint8_t >& literals ) {

	if ( size < 1 )
		return false;

	uint32_t type = data [ 0 ] & 3;
	uint32_t format = ( data [ 0 ] >> 2 ) & 3;
	uint64_t header = 1;
	uint64_t regenerated = 0;
	uint64_t compressed = 0;
	int32_t streams = 1;

	literals.clear ( );

	if ( type == 0 || type == 1 ) {

		if ( format == 0 || format == 2 ) {

			regenerated = data [ 0 ] >> 3;

		} else if ( format == 1 ) {

			if ( size < 2 )
				return false;

			regenerated = ( data [ 0 ] >> 4 ) | ( static_cast < uint64_t > ( data [ 1 ] ) << 4 );
			header = 2;

		} else {

			if ( size < 3 )
				return false;

			regenerated = ( data [ 0 ] >> 4 ) | ( static_cast < uint64_t > ( data [ 1 ] ) << 4 ) | ( static_cast < uint64_t > ( data [ 2 ] ) << 12 );
			header = 3;

		}

		if ( type == 0 ) {

			if ( header + regenerated > size )
				return false;

			for ( uint64_t i = 0; i < regenerated; i++ )
				literals.push ( data [ header + i ] );

			used = header + regenerated;

			return true;

		}

		if ( header + 1 > size )
			return false;

		for ( uint64_t i = 0; i < regenerated; i++ )
			literals.push ( data [ header ] );

		used = header + 1;

		return true;

	}

	uint64_t bits_value = 0;

	if ( format == 0 || format == 1 ) {

		if ( size < 3 )
			return false;

		bits_value = data [ 0 ] | ( static_cast < uint64_t > ( data [ 1 ] ) << 8 ) | ( static_cast < uint64_t > ( data [ 2 ] ) << 16 );
		regenerated = ( bits_value >> 4 ) & 0x3FF;
		compressed = ( bits_value >> 14 ) & 0x3FF;
		header = 3;
		streams = format == 0 ? 1 : 4;

	} else if ( format == 2 ) {

		if ( size < 4 )
			return false;

		bits_value = data [ 0 ] | ( static_cast < uint64_t > ( data [ 1 ] ) << 8 ) | ( static_cast < uint64_t > ( data [ 2 ] ) << 16 ) | ( static_cast < uint64_t > ( data [ 3 ] ) << 24 );
		regenerated = ( bits_value >> 4 ) & 0x3FFF;
		compressed = ( bits_value >> 18 ) & 0x3FFF;
		header = 4;
		streams = 4;

	} else {

		if ( size < 5 )
			return false;

		bits_value = data [ 0 ] | ( static_cast < uint64_t > ( data [ 1 ] ) << 8 ) | ( static_cast < uint64_t > ( data [ 2 ] ) << 16 ) | ( static_cast < uint64_t > ( data [ 3 ] ) << 24 ) | ( static_cast < uint64_t > ( data [ 4 ] ) << 32 );
		regenerated = ( bits_value >> 4 ) & 0x3FFFF;
		compressed = ( bits_value >> 22 ) & 0x3FFFF;
		header = 5;
		streams = 4;

	}

	if ( header + compressed > size || regenerated > zstd_literal_limit )
		return false;

	const uint8_t* body = data + header;
	uint64_t body_size = compressed;
	uint64_t tree_size = 0;

	if ( type == 2 ) {

		if ( body_size < 1 )
			return false;

		uint32_t first = body [ 0 ];
		uint8_t weights [ 256 ];
		int32_t weight_count = 0;

		if ( first >= 128 ) {

			weight_count = static_cast < int32_t > ( first - 127 );
			tree_size = 1 + static_cast < uint64_t > ( ( weight_count + 1 ) / 2 );

			if ( tree_size > body_size || weight_count > 255 )
				return false;

			for ( int32_t i = 0; i < weight_count; i++ )
				weights [ i ] = i % 2 == 0 ? body [ 1 + i / 2 ] >> 4 : body [ 1 + i / 2 ] & 15;

		} else {

			int16_t counts [ 256 ] = { };
			int32_t symbols = 0;
			int32_t log = 0;
			uint64_t table_bytes = 0;
			fse_table table;

			tree_size = 1 + first;

			if ( tree_size > body_size || !fse_read_counts ( body + 1, first, 12, counts, symbols, log, table_bytes ) || !fse_build ( counts, symbols, log, table ) || table_bytes >= first )
				return false;

			bit_reader_back reader;

			back_start ( reader, body + 1 + table_bytes, first - table_bytes );

			if ( reader.overflow )
				return false;

			uint32_t state_one = static_cast < uint32_t > ( back_read ( reader, log ) );
			uint32_t state_two = static_cast < uint32_t > ( back_read ( reader, log ) );

			while ( weight_count < 255 ) {

				weights [ weight_count++ ] = table.entries [ state_one ].symbol;
				state_one = table.entries [ state_one ].base + static_cast < uint32_t > ( back_read ( reader, table.entries [ state_one ].bits ) );

				if ( reader.overflow ) {

					weights [ weight_count++ ] = table.entries [ state_two ].symbol;

					break;

				}

				weights [ weight_count++ ] = table.entries [ state_two ].symbol;
				state_two = table.entries [ state_two ].base + static_cast < uint32_t > ( back_read ( reader, table.entries [ state_two ].bits ) );

				if ( reader.overflow ) {

					weights [ weight_count++ ] = table.entries [ state_one ].symbol;

					break;

				}

			}

		}

		if ( !huffman_from_weights ( weights, weight_count, state.literals ) )
			return false;

		state.have_literals = true;

	} else if ( !state.have_literals )
		return false;

	const uint8_t* streams_at = body + tree_size;
	uint64_t streams_size = body_size - tree_size;
	uint64_t stream_sizes [ 4 ] = { };
	uint64_t stream_regen [ 4 ] = { };

	if ( streams == 1 ) {

		stream_sizes [ 0 ] = streams_size;
		stream_regen [ 0 ] = regenerated;

	} else {

		if ( streams_size < 6 )
			return false;

		stream_sizes [ 0 ] = streams_at [ 0 ] | ( static_cast < uint64_t > ( streams_at [ 1 ] ) << 8 );
		stream_sizes [ 1 ] = streams_at [ 2 ] | ( static_cast < uint64_t > ( streams_at [ 3 ] ) << 8 );
		stream_sizes [ 2 ] = streams_at [ 4 ] | ( static_cast < uint64_t > ( streams_at [ 5 ] ) << 8 );

		if ( stream_sizes [ 0 ] + stream_sizes [ 1 ] + stream_sizes [ 2 ] + 6 > streams_size )
			return false;

		stream_sizes [ 3 ] = streams_size - 6 - stream_sizes [ 0 ] - stream_sizes [ 1 ] - stream_sizes [ 2 ];
		streams_at += 6;

		uint64_t each = ( regenerated + 3 ) / 4;

		stream_regen [ 0 ] = each;
		stream_regen [ 1 ] = each;
		stream_regen [ 2 ] = each;

		if ( each * 3 > regenerated )
			return false;

		stream_regen [ 3 ] = regenerated - each * 3;

	}

	for ( int32_t s = 0; s < streams; s++ ) {

		bit_reader_back reader;

		back_start ( reader, streams_at, stream_sizes [ s ] );

		if ( reader.overflow )
			return false;

		for ( uint64_t i = 0; i < stream_regen [ s ]; i++ ) {

			int32_t width = state.literals.max_bits;
			int64_t saved = reader.position;
			uint32_t index = static_cast < uint32_t > ( back_read ( reader, width ) );

			reader.position = saved;
			reader.overflow = false;

			literals.push ( state.literals.symbol [ index ] );
			back_read ( reader, state.literals.bits [ index ] );

		}

		if ( reader.position < 0 )
			return false;

		streams_at += stream_sizes [ s ];

	}

	used = header + compressed;

	return true;

}

bool base::zstd_sequences ( zstd_state& state, const uint8_t* data, uint64_t size, const list < uint8_t >& literals, list < uint8_t >& out, uint64_t window_start, uint64_t limit ) {

	if ( size < 1 ) {

		for ( uint8_t b : literals )
			out.push ( b );

		return true;

	}


	uint64_t at = 0;
	uint32_t count = data [ at++ ];

	if ( count == 255 ) {

		if ( size < 3 )
			return false;

		count = data [ 1 ] + ( static_cast < uint32_t > ( data [ 2 ] ) << 8 ) + 0x7F00;
		at = 3;

	} else if ( count >= 128 ) {

		if ( size < 2 )
			return false;

		count = ( ( count - 128 ) << 8 ) + data [ 1 ];
		at = 2;

	}

	if ( !count ) {

		for ( uint8_t b : literals )
			out.push ( b );

		return true;

	}

	if ( at >= size )
		return false;

	uint32_t modes = data [ at++ ];
	fse_table* tables [ 3 ] = { &state.literal_lengths, &state.offsets, &state.match_lengths };
	bool* have [ 3 ] = { &state.have_lengths, &state.have_offsets, &state.have_matches };
	const int16_t* defaults [ 3 ] = { zstd_ll_default, zstd_of_default, zstd_ml_default };
	int32_t default_symbols [ 3 ] = { 36, 29, 53 };
	int32_t default_logs [ 3 ] = { 6, 5, 6 };
	int32_t max_symbols [ 3 ] = { 35, 31, 52 };

	for ( int32_t t = 0; t < 3; t++ ) {

		uint32_t mode = ( modes >> ( 6 - t * 2 ) ) & 3;

		if ( mode == 0 ) {

			if ( !fse_build ( defaults [ t ], default_symbols [ t ], default_logs [ t ], *tables [ t ] ) )
				return false;

			*have [ t ] = true;

		} else if ( mode == 1 ) {

			if ( at >= size )
				return false;

			tables [ t ]->log = 0;
			tables [ t ]->entries [ 0 ].symbol = data [ at++ ];
			tables [ t ]->entries [ 0 ].bits = 0;
			tables [ t ]->entries [ 0 ].base = 0;
			*have [ t ] = true;

		} else if ( mode == 2 ) {

			int16_t counts [ 256 ] = { };
			int32_t symbols = 0;
			int32_t log = 0;
			uint64_t used = 0;

			if ( !fse_read_counts ( data + at, size - at, max_symbols [ t ], counts, symbols, log, used ) || !fse_build ( counts, symbols, log, *tables [ t ] ) )
				return false;

			at += used;
			*have [ t ] = true;

		} else if ( !*have [ t ] )
			return false;

	}

	bit_reader_back reader;

	back_start ( reader, data + at, size - at );

	if ( reader.overflow )
		return false;

	uint32_t ll_state = static_cast < uint32_t > ( back_read ( reader, state.literal_lengths.log ) );
	uint32_t of_state = static_cast < uint32_t > ( back_read ( reader, state.offsets.log ) );
	uint32_t ml_state = static_cast < uint32_t > ( back_read ( reader, state.match_lengths.log ) );
	uint64_t literal_at = 0;

	for ( uint32_t n = 0; n < count; n++ ) {

		uint8_t of_code = state.offsets.entries [ of_state ].symbol;
		uint8_t ml_code = state.match_lengths.entries [ ml_state ].symbol;
		uint8_t ll_code = state.literal_lengths.entries [ ll_state ].symbol;

		if ( ml_code > 52 || ll_code > 35 || of_code > 31 )
			return false;

		uint64_t offset_value = ( 1ull << of_code ) + back_read ( reader, of_code );
		uint64_t match = zstd_ml_base [ ml_code ] + back_read ( reader, zstd_ml_bits [ ml_code ] );
		uint64_t literal_length = zstd_ll_base [ ll_code ] + back_read ( reader, zstd_ll_bits [ ll_code ] );

		if ( n + 1 < count ) {

			ll_state = state.literal_lengths.entries [ ll_state ].base + static_cast < uint32_t > ( back_read ( reader, state.literal_lengths.entries [ ll_state ].bits ) );
			ml_state = state.match_lengths.entries [ ml_state ].base + static_cast < uint32_t > ( back_read ( reader, state.match_lengths.entries [ ml_state ].bits ) );
			of_state = state.offsets.entries [ of_state ].base + static_cast < uint32_t > ( back_read ( reader, state.offsets.entries [ of_state ].bits ) );

		}

		if ( reader.overflow )
			return false;

		uint64_t offset = 0;

		if ( offset_value > 3 ) {

			offset = offset_value - 3;
			state.repeat [ 2 ] = state.repeat [ 1 ];
			state.repeat [ 1 ] = state.repeat [ 0 ];
			state.repeat [ 0 ] = offset;

		} else {

			uint64_t index = offset_value + ( literal_length == 0 ? 1 : 0 );

			if ( index == 1 )
				offset = state.repeat [ 0 ];
			else if ( index == 2 ) {

				offset = state.repeat [ 1 ];
				state.repeat [ 1 ] = state.repeat [ 0 ];
				state.repeat [ 0 ] = offset;

			} else if ( index == 3 ) {

				offset = state.repeat [ 2 ];
				state.repeat [ 2 ] = state.repeat [ 1 ];
				state.repeat [ 1 ] = state.repeat [ 0 ];
				state.repeat [ 0 ] = offset;

			} else {

				offset = state.repeat [ 0 ] - 1;
				state.repeat [ 2 ] = state.repeat [ 1 ];
				state.repeat [ 1 ] = state.repeat [ 0 ];
				state.repeat [ 0 ] = offset;

			}

		}

		if ( literal_at + literal_length > static_cast < uint64_t > ( literals.count ( ) ) || static_cast < uint64_t > ( out.count ( ) ) + literal_length + match > limit )
			return false;

		for ( uint64_t i = 0; i < literal_length; i++ )
			out.push ( literals [ static_cast < size_t > ( literal_at++ ) ] );

		uint64_t produced = static_cast < uint64_t > ( out.count ( ) );

		if ( !offset || offset > produced - window_start )
			return false;

		for ( uint64_t i = 0; i < match; i++ )
			out.push ( out [ static_cast < size_t > ( produced - offset + i ) ] );

	}

	while ( literal_at < static_cast < uint64_t > ( literals.count ( ) ) )
		out.push ( literals [ static_cast < size_t > ( literal_at++ ) ] );

	return true;

}

bool base::zstd_decompress ( const uint8_t* data, uint64_t size, list < uint8_t >& out, uint64_t limit ) {

	out.clear ( );

	if ( size < 6 || data [ 0 ] != 0x28 || data [ 1 ] != 0xB5 || data [ 2 ] != 0x2F || data [ 3 ] != 0xFD )
		return false;

	uint32_t descriptor = data [ 4 ];
	uint64_t at = 5;
	bool single = ( descriptor & 0x20 ) != 0;
	uint32_t fcs_flag = descriptor >> 6;
	uint32_t dict_flag = descriptor & 3;

	if ( !single )
		at++;

	at += dict_flag == 0 ? 0 : ( dict_flag == 1 ? 1 : ( dict_flag == 2 ? 2 : 4 ) );
	at += fcs_flag == 0 ? ( single ? 1 : 0 ) : ( fcs_flag == 1 ? 2 : ( fcs_flag == 2 ? 4 : 8 ) );

	if ( at >= size )
		return false;

	zstd_state state;
	bool last = false;

	while ( !last ) {

		if ( at + 3 > size )
			return false;

		uint32_t header = data [ at ] | ( static_cast < uint32_t > ( data [ at + 1 ] ) << 8 ) | ( static_cast < uint32_t > ( data [ at + 2 ] ) << 16 );
		uint32_t type = ( header >> 1 ) & 3;
		uint64_t block_size = header >> 3;

		last = ( header & 1 ) != 0;
		at += 3;

		if ( type == 0 ) {

			if ( at + block_size > size || out.count ( ) + block_size > limit )
				return false;

			for ( uint64_t i = 0; i < block_size; i++ )
				out.push ( data [ at + i ] );

			at += block_size;

		} else if ( type == 1 ) {

			if ( at + 1 > size || out.count ( ) + block_size > limit )
				return false;

			for ( uint64_t i = 0; i < block_size; i++ )
				out.push ( data [ at ] );

			at += 1;

		} else if ( type == 2 ) {

			if ( at + block_size > size )
				return false;

			uint64_t used = 0;
			list < uint8_t > literals;

			if ( !zstd_literals ( state, data + at, block_size, used, literals ) )
				return false;

			if ( !zstd_sequences ( state, data + at + used, block_size - used, literals, out, 0, limit ) )
				return false;

			at += block_size;

		} else
			return false;

	}

	return true;

}