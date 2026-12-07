#include "assets/meshopt_encode/meshopt_encode.h"

const uint8_t assets::mesh_code_aux [ 16 ] = { 0x00, 0x76, 0x87, 0x56, 0x67, 0x78, 0xA9, 0x86, 0x65, 0x89, 0x68, 0x98, 0x01, 0x69, 0x00, 0x00 };

uint64_t assets::measure_group ( const uint8_t* values, int32_t bits ) {

	if ( bits == 0 ) {

		for ( int32_t i = 0; i < mesh_group; i++ )
			if ( values [ i ] )
				return ~0ull;

		return 0;

	}

	if ( bits == 8 )
		return mesh_group;

	uint64_t size = static_cast < uint64_t > ( mesh_group * bits / 8 );
	uint32_t escape = ( 1u << bits ) - 1;

	for ( int32_t i = 0; i < mesh_group; i++ )
		size += values [ i ] >= escape ? 1 : 0;

	return size;

}

void assets::pack_group ( base::list < uint8_t >& out, const uint8_t* values, int32_t bits ) {

	if ( bits == 0 )
		return;

	if ( bits == 8 ) {

		for ( int32_t i = 0; i < mesh_group; i++ )
			out.push ( values [ i ] );

		return;

	}

	int32_t per_byte = 8 / bits;
	uint32_t escape = ( 1u << bits ) - 1;

	for ( int32_t i = 0; i < mesh_group; i += per_byte ) {

		uint32_t packed = 0;

		for ( int32_t k = 0; k < per_byte; k++ ) {

			uint32_t value = values [ i + k ] >= escape ? escape : values [ i + k ];

			if ( bits == 1 )
				packed |= value << k;
			else
				packed = ( packed << bits ) | value;

		}

		out.push ( static_cast < uint8_t > ( packed ) );

	}

	for ( int32_t i = 0; i < mesh_group; i++ )
		if ( values [ i ] >= escape )
			out.push ( values [ i ] );

}

void assets::pack_bytes ( base::list < uint8_t >& out, const uint8_t* values, int32_t count, const int32_t* bits ) {

	int32_t groups = count / mesh_group;
	size_t header = out.count ( );

	for ( int32_t i = 0; i < ( groups + 3 ) / 4; i++ )
		out.push ( 0 );

	for ( int32_t g = 0; g < groups; g++ ) {

		const uint8_t* group = values + g * mesh_group;
		int32_t best = 3;
		uint64_t best_size = measure_group ( group, bits [ 3 ] );

		for ( int32_t pick = 0; pick < 3; pick++ ) {

			uint64_t size = measure_group ( group, bits [ pick ] );

			if ( size < best_size ) {

				best = pick;
				best_size = size;

			}

		}

		out [ header + static_cast < size_t > ( g / 4 ) ] = static_cast < uint8_t > ( out [ header + static_cast < size_t > ( g / 4 ) ] | best << ( ( g % 4 ) * 2 ) );
		pack_group ( out, group, bits [ best ] );

	}

}

void assets::delta_lane ( const uint8_t* block, int32_t count, int32_t vertex_size, const uint8_t* last, int32_t byte, int32_t channel, uint8_t* lane ) {

	int32_t width = channel == 1 ? 2 : 1;
	int32_t start = byte & ~( width - 1 );
	int32_t shift = ( byte & ( width - 1 ) ) * 8;
	uint32_t mask = width == 2 ? 0xFFFFu : 0xFFu;
	uint32_t sign = width == 2 ? 15u : 7u;
	uint32_t previous = 0;

	for ( int32_t j = 0; j < width; j++ )
		previous |= static_cast < uint32_t > ( last [ start + j ] ) << ( 8 * j );

	for ( int32_t i = 0; i < mesh_block_limit; i++ )
		lane [ i ] = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		const uint8_t* at = block + static_cast < size_t > ( i ) * vertex_size + start;
		uint32_t value = 0;

		for ( int32_t j = 0; j < width; j++ )
			value |= static_cast < uint32_t > ( at [ j ] ) << ( 8 * j );

		uint32_t delta = ( value - previous ) & mask;
		uint32_t zigzag = ( ( delta << 1 ) ^ ( 0u - ( delta >> sign ) ) ) & mask;

		lane [ i ] = static_cast < uint8_t > ( zigzag >> shift );
		previous = value;

	}

}

int32_t assets::choose_control ( const uint8_t* lane, int32_t count, int32_t aligned ) {

	bool zero = true;

	for ( int32_t i = 0; i < count && zero; i++ )
		zero = lane [ i ] == 0;

	if ( zero )
		return 2;

	uint64_t header = static_cast < uint64_t > ( ( aligned / mesh_group + 3 ) / 4 );
	uint64_t low = header;
	uint64_t high = header;

	for ( int32_t i = 0; i < aligned; i += mesh_group ) {

		uint64_t size0 = measure_group ( lane + i, 0 );
		uint64_t size1 = measure_group ( lane + i, 1 );
		uint64_t size2 = measure_group ( lane + i, 2 );
		uint64_t size4 = measure_group ( lane + i, 4 );
		uint64_t size8 = measure_group ( lane + i, 8 );
		uint64_t small = size1 < size2 ? size1 : size2;

		small = small < size4 ? small : size4;
		low += size0 < small ? size0 : small;
		high += small < size8 ? small : size8;

	}

	if ( low < static_cast < uint64_t > ( count ) || high < static_cast < uint64_t > ( count ) )
		return low < high ? 0 : 1;

	return 3;

}

int64_t assets::lane_cost ( const uint8_t* lane, int32_t count, int32_t aligned ) {

	int32_t control = choose_control ( lane, count, aligned );

	if ( control == 2 )
		return 0;

	if ( control == 3 )
		return count;

	base::list < uint8_t > scratch;

	pack_bytes ( scratch, lane, aligned, mesh_bits_v1 + control );

	return scratch.count ( );

}

int32_t assets::choose_channel ( const uint8_t* vertices, int32_t vertex_count, int32_t vertex_size, int32_t group ) {

	int32_t block_size = mesh_block_size ( vertex_size );
	int64_t cost [ 2 ] = { };
	uint8_t lane [ mesh_block_limit ];

	for ( int32_t channel = 0; channel < 2; channel++ ) {

		const uint8_t* last = vertices;

		for ( int32_t offset = 0; offset < vertex_count; offset += block_size ) {

			int32_t count = vertex_count - offset < block_size ? vertex_count - offset : block_size;
			int32_t aligned = ( count + mesh_group - 1 ) & ~( mesh_group - 1 );
			const uint8_t* block = vertices + static_cast < size_t > ( offset ) * vertex_size;

			for ( int32_t j = 0; j < 4; j++ ) {

				delta_lane ( block, count, vertex_size, last, group + j, channel, lane );
				cost [ channel ] += lane_cost ( lane, count, aligned );

			}

			last = block + static_cast < size_t > ( count - 1 ) * vertex_size;

		}

	}

	return cost [ 1 ] < cost [ 0 ] ? 1 : 0;

}

void assets::encode_vertices ( const uint8_t* vertices, int32_t vertex_count, int32_t vertex_size, int32_t version, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( vertex_size <= 0 || vertex_size > 256 || vertex_size % 4 || vertex_count < 0 )
		return;

	if ( version < 0 || version > 1 )
		version = 1;

	out.push ( static_cast < uint8_t > ( mesh_vertex_header | version ) );

	uint8_t first [ 256 ] = { };
	uint8_t channels [ 64 ] = { };

	for ( int32_t i = 0; i < vertex_size && vertex_count > 0; i++ )
		first [ i ] = vertices [ i ];

	for ( int32_t k = 0; version == 1 && vertex_count > 1 && k < vertex_size; k += 4 )
		channels [ k / 4 ] = static_cast < uint8_t > ( choose_channel ( vertices, vertex_count, vertex_size, k ) );

	int32_t block_size = mesh_block_size ( vertex_size );
	const uint8_t* last = first;
	uint8_t lane [ mesh_block_limit ];

	for ( int32_t offset = 0; offset < vertex_count; offset += block_size ) {

		int32_t count = vertex_count - offset < block_size ? vertex_count - offset : block_size;
		int32_t aligned = ( count + mesh_group - 1 ) & ~( mesh_group - 1 );
		const uint8_t* block = vertices + static_cast < size_t > ( offset ) * vertex_size;
		size_t control = out.count ( );

		for ( int32_t k = 0; version == 1 && k < vertex_size / 4; k++ )
			out.push ( 0 );

		for ( int32_t k = 0; k < vertex_size; k += 4 )
			for ( int32_t j = 0; j < 4; j++ ) {

				delta_lane ( block, count, vertex_size, last, k + j, channels [ k / 4 ], lane );

				if ( version == 0 ) {

					pack_bytes ( out, lane, aligned, mesh_bits_v0 );
					continue;

				}

				int32_t mode = choose_control ( lane, count, aligned );

				out [ control + static_cast < size_t > ( k / 4 ) ] = static_cast < uint8_t > ( out [ control + static_cast < size_t > ( k / 4 ) ] | mode << ( j * 2 ) );

				if ( mode == 3 ) {

					for ( int32_t i = 0; i < count; i++ )
						out.push ( lane [ i ] );

				} else if ( mode != 2 )
					pack_bytes ( out, lane, aligned, mesh_bits_v1 + mode );

			}

		last = block + static_cast < size_t > ( count - 1 ) * vertex_size;

	}

	int32_t tail = vertex_size + ( version == 1 ? vertex_size / 4 : 0 );
	int32_t minimum = version == 1 ? mesh_tail_v1 : mesh_tail_v0;

	for ( int32_t i = tail; i < minimum; i++ )
		out.push ( 0 );

	for ( int32_t i = 0; i < vertex_size; i++ )
		out.push ( first [ i ] );

	for ( int32_t i = 0; version == 1 && i < vertex_size / 4; i++ )
		out.push ( channels [ i ] );

}

void assets::write_vbyte ( base::list < uint8_t >& out, uint32_t value ) {

	do {

		out.push ( static_cast < uint8_t > ( ( value & 127 ) | ( value > 127 ? 128 : 0 ) ) );
		value >>= 7;

	} while ( value );

}

void assets::write_index_delta ( base::list < uint8_t >& out, uint32_t value, uint32_t last ) {

	uint32_t delta = value - last;

	write_vbyte ( out, ( delta << 1 ) ^ static_cast < uint32_t > ( static_cast < int32_t > ( delta ) >> 31 ) );

}

int32_t assets::find_edge ( const edge_ring& ring, uint32_t a, uint32_t b, uint32_t c ) {

	for ( int32_t i = 0; i < 16; i++ ) {

		uint32_t slot = ( ring.offset - 1 - static_cast < uint32_t > ( i ) ) & 15;
		uint32_t e0 = ring.a [ slot ];
		uint32_t e1 = ring.b [ slot ];

		if ( e0 == a && e1 == b )
			return i << 2;

		if ( e0 == b && e1 == c )
			return ( i << 2 ) | 1;

		if ( e0 == c && e1 == a )
			return ( i << 2 ) | 2;

	}

	return -1;

}

int32_t assets::find_vertex ( const vertex_ring& ring, uint32_t value ) {

	for ( int32_t i = 0; i < 16; i++ )
		if ( ring.value [ ( ring.offset - 1 - static_cast < uint32_t > ( i ) ) & 15 ] == value )
			return i;

	return -1;

}

void assets::encode_indices ( const uint32_t* indices, int32_t index_count, int32_t version, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( index_count % 3 || index_count < 0 )
		return;

	if ( version < 0 || version > 1 )
		version = 1;

	const int32_t order [ 3 ] [ 3 ] = { { 0, 1, 2 }, { 1, 2, 0 }, { 2, 0, 1 } };
	edge_ring edges;
	vertex_ring vertices;
	base::list < uint8_t > codes;
	base::list < uint8_t > extra;

	for ( int32_t i = 0; i < 16; i++ ) {

		edges.a [ i ] = 0xFFFFFFFFu;
		edges.b [ i ] = 0xFFFFFFFFu;
		vertices.value [ i ] = 0xFFFFFFFFu;

	}

	uint32_t next = 0;
	uint32_t last = 0;
	int32_t limit = version >= 1 ? 13 : 15;

	for ( int32_t i = 0; i < index_count; i += 3 ) {

		const uint32_t* triangle = indices + i;
		int32_t match = find_edge ( edges, triangle [ 0 ], triangle [ 1 ], triangle [ 2 ] );

		if ( match >= 0 && ( match >> 2 ) < 15 ) {

			const int32_t* turn = order [ match & 3 ];
			uint32_t a = triangle [ turn [ 0 ] ];
			uint32_t b = triangle [ turn [ 1 ] ];
			uint32_t c = triangle [ turn [ 2 ] ];
			int32_t edge = match >> 2;
			int32_t cached = find_vertex ( vertices, c );
			int32_t code = 15;

			if ( cached >= 1 && cached < limit )
				code = cached;
			else if ( c == next ) {

				code = 0;
				next++;

			}

			if ( code == 15 && version >= 1 ) {

				if ( c + 1 == last ) {

					code = 13;
					last = c;

				}

				if ( c == last + 1 ) {

					code = 14;
					last = c;

				}

			}

			codes.push ( static_cast < uint8_t > ( ( edge << 4 ) | code ) );

			if ( code == 15 ) {

				write_index_delta ( extra, c, last );
				last = c;

			}

			if ( code == 0 || code >= limit )
				push_vertex ( vertices, c, true );

			push_edge ( edges, c, b );
			push_edge ( edges, a, c );

		} else {

			int32_t rotation = triangle [ 1 ] == next ? 1 : triangle [ 2 ] == next ? 2 : 0;
			const int32_t* turn = order [ rotation ];
			uint32_t a = triangle [ turn [ 0 ] ];
			uint32_t b = triangle [ turn [ 1 ] ];
			uint32_t c = triangle [ turn [ 2 ] ];
			bool reset = false;

			if ( a == 0 && b == 1 && c == 2 && next > 0 && version >= 1 ) {

				reset = true;
				next = 0;

				for ( int32_t k = 0; k < 16; k++ )
					vertices.value [ k ] = 0xFFFFFFFFu;

			}

			int32_t cached_b = find_vertex ( vertices, b );
			int32_t cached_c = find_vertex ( vertices, c );
			int32_t code_a = 15;
			int32_t code_b = 15;
			int32_t code_c = 15;

			if ( a == next ) {

				code_a = 0;
				next++;

			}

			if ( cached_b >= 0 && cached_b < 14 )
				code_b = cached_b + 1;
			else if ( b == next ) {

				code_b = 0;
				next++;

			}

			if ( cached_c >= 0 && cached_c < 14 )
				code_c = cached_c + 1;
			else if ( c == next ) {

				code_c = 0;
				next++;

			}

			uint8_t aux = static_cast < uint8_t > ( ( code_b << 4 ) | code_c );
			int32_t aux_index = -1;

			for ( int32_t k = 0; k < 16 && aux_index < 0; k++ )
				if ( mesh_code_aux [ k ] == aux )
					aux_index = k;

			if ( code_a == 0 && aux_index >= 0 && aux_index < 14 && !reset )
				codes.push ( static_cast < uint8_t > ( 0xF0 | aux_index ) );
			else {

				codes.push ( static_cast < uint8_t > ( 0xF0 | 14 | code_a ) );
				extra.push ( aux );

			}

			if ( code_a == 15 ) {

				write_index_delta ( extra, a, last );
				last = a;

			}

			if ( code_b == 15 ) {

				write_index_delta ( extra, b, last );
				last = b;

			}

			if ( code_c == 15 ) {

				write_index_delta ( extra, c, last );
				last = c;

			}

			if ( code_a == 0 || code_a == 15 )
				push_vertex ( vertices, a, true );

			if ( code_b == 0 || code_b == 15 )
				push_vertex ( vertices, b, true );

			if ( code_c == 0 || code_c == 15 )
				push_vertex ( vertices, c, true );

			push_edge ( edges, b, a );
			push_edge ( edges, c, b );
			push_edge ( edges, a, c );

		}

	}

	out.push ( static_cast < uint8_t > ( mesh_index_header | version ) );

	for ( uint8_t value : codes )
		out.push ( value );

	for ( uint8_t value : extra )
		out.push ( value );

	for ( int32_t i = 0; i < 16; i++ )
		out.push ( mesh_code_aux [ i ] );

}

bool assets::same_triangles ( const uint32_t* a, const uint32_t* b, int32_t index_count ) {

	for ( int32_t i = 0; i + 2 < index_count; i += 3 ) {

		const uint32_t* x = a + i;
		const uint32_t* y = b + i;
		bool same = ( x [ 0 ] == y [ 0 ] && x [ 1 ] == y [ 1 ] && x [ 2 ] == y [ 2 ] ) || ( x [ 0 ] == y [ 1 ] && x [ 1 ] == y [ 2 ] && x [ 2 ] == y [ 0 ] ) || ( x [ 0 ] == y [ 2 ] && x [ 1 ] == y [ 0 ] && x [ 2 ] == y [ 1 ] );

		if ( !same )
			return false;

	}

	return true;

}