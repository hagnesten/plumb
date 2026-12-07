#include "assets/meshopt/meshopt.h"

const int32_t assets::mesh_bits_v0 [ 4 ] = { 0, 2, 4, 8 };

const int32_t assets::mesh_bits_v1 [ 5 ] = { 0, 1, 2, 4, 8 };

int32_t assets::mesh_block_size ( int32_t vertex_size ) {

	int32_t result = ( mesh_block_bytes / vertex_size ) & ~( mesh_group - 1 );

	return result < mesh_block_limit ? result : mesh_block_limit;

}

const uint8_t* assets::unpack_group ( const uint8_t* data, const uint8_t* end, uint8_t* out, int32_t bits ) {

	if ( bits == 0 ) {

		for ( int32_t i = 0; i < mesh_group; i++ )
			out [ i ] = 0;

		return data;

	}

	if ( bits == 8 ) {

		if ( data + mesh_group > end )
			return nullptr;

		for ( int32_t i = 0; i < mesh_group; i++ )
			out [ i ] = data [ i ];

		return data + mesh_group;

	}

	int32_t packed = mesh_group * bits / 8;
	const uint8_t* extra = data + packed;
	uint32_t escape = ( 1u << bits ) - 1;

	if ( extra > end )
		return nullptr;

	for ( int32_t i = 0; i < mesh_group; i++ ) {

		int32_t bit = i * bits;
		uint32_t byte = data [ bit / 8 ];
		uint32_t value = 0;

		if ( bits == 1 )
			value = ( byte >> ( bit % 8 ) ) & 1;
		else
			value = ( byte >> ( 8 - bits - bit % 8 ) ) & escape;

		if ( value == escape ) {

			if ( extra >= end )
				return nullptr;

			out [ i ] = *extra++;

		} else
			out [ i ] = static_cast < uint8_t > ( value );

	}

	return extra;

}

const uint8_t* assets::unpack_bytes ( const uint8_t* data, const uint8_t* end, uint8_t* out, int32_t count, const int32_t* bits ) {

	int32_t groups = count / mesh_group;
	int32_t header_size = ( groups + 3 ) / 4;

	if ( data + header_size > end )
		return nullptr;

	const uint8_t* header = data;

	data += header_size;

	for ( int32_t g = 0; g < groups; g++ ) {

		int32_t pick = ( header [ g / 4 ] >> ( ( g % 4 ) * 2 ) ) & 3;

		data = unpack_group ( data, end, out + g * mesh_group, bits [ pick ] );

		if ( !data )
			return nullptr;

	}

	return data;

}

void assets::apply_deltas ( const uint8_t* deltas, uint8_t* vertices, int32_t count, int32_t vertex_size, const uint8_t* last, int32_t width, bool use_xor, int32_t rotation ) {

	for ( int32_t k = 0; k < 4; k += width ) {

		uint32_t previous = 0;

		for ( int32_t j = 0; j < width; j++ )
			previous |= static_cast < uint32_t > ( last [ k + j ] ) << ( 8 * j );

		for ( int32_t i = 0; i < count; i++ ) {

			uint32_t value = 0;

			for ( int32_t j = 0; j < width; j++ )
				value |= static_cast < uint32_t > ( deltas [ ( k + j ) * count + i ] ) << ( 8 * j );

			if ( use_xor )
				value = ( ( value << rotation ) | ( value >> ( ( 32 - rotation ) & 31 ) ) ) ^ previous;
			else {

				uint32_t mask = width == 4 ? 0xFFFFFFFFu : ( 1u << ( width * 8 ) ) - 1;
				uint32_t signed_value = ( 0u - ( value & 1 ) ) ^ ( value >> 1 );

				value = ( signed_value + previous ) & mask;

			}

			for ( int32_t j = 0; j < width; j++ )
				vertices [ i * vertex_size + k + j ] = static_cast < uint8_t > ( value >> ( 8 * j ) );

			previous = value;

		}

	}

}

bool assets::decode_vertices ( const uint8_t* data, uint64_t size, int32_t vertex_count, int32_t vertex_size, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( size < 1 || vertex_size <= 0 || vertex_size > 256 || vertex_size % 4 || vertex_count < 0 )
		return false;

	const uint8_t* end = data + size;
	uint8_t header = *data++;

	if ( ( header & 0xF0 ) != mesh_vertex_header || ( header & 0x0F ) > 1 )
		return false;

	int32_t version = header & 0x0F;
	int32_t tail = vertex_size + ( version == 0 ? 0 : vertex_size / 4 );
	int32_t tail_minimum = version == 0 ? mesh_tail_v0 : mesh_tail_v1;
	int32_t tail_padded = tail < tail_minimum ? tail_minimum : tail;

	if ( end - data < tail_padded )
		return false;

	uint8_t last [ 256 ];
	const uint8_t* tail_at = end - tail;
	const uint8_t* channels = version == 0 ? nullptr : tail_at + vertex_size;

	for ( int32_t i = 0; i < vertex_size; i++ )
		last [ i ] = tail_at [ i ];

	out.resize_raw ( static_cast < size_t > ( vertex_count ) * vertex_size );

	int32_t block_size = mesh_block_size ( vertex_size );
	uint8_t deltas [ mesh_block_limit * 4 ];

	for ( int32_t offset = 0; offset < vertex_count; offset += block_size ) {

		int32_t count = vertex_count - offset < block_size ? vertex_count - offset : block_size;
		int32_t aligned = ( count + mesh_group - 1 ) & ~( mesh_group - 1 );
		const uint8_t* control = data;
		uint8_t* target = out.data ( ) + static_cast < size_t > ( offset ) * vertex_size;

		if ( version != 0 ) {

			if ( end - data < vertex_size / 4 )
				return false;

			data += vertex_size / 4;

		}

		for ( int32_t k = 0; k < vertex_size; k += 4 ) {

			uint8_t control_byte = version == 0 ? 0 : control [ k / 4 ];

			for ( int32_t j = 0; j < 4; j++ ) {

				int32_t mode = ( control_byte >> ( j * 2 ) ) & 3;
				uint8_t* lane = deltas + j * count;
				uint8_t scratch [ mesh_block_limit ];

				if ( mode == 3 ) {

					if ( end - data < count )
						return false;

					for ( int32_t i = 0; i < count; i++ )
						lane [ i ] = data [ i ];

					data += count;

				} else if ( mode == 2 ) {

					for ( int32_t i = 0; i < count; i++ )
						lane [ i ] = 0;

				} else {

					data = unpack_bytes ( data, end, scratch, aligned, version == 0 ? mesh_bits_v0 : mesh_bits_v1 + mode );

					if ( !data )
						return false;

					for ( int32_t i = 0; i < count; i++ )
						lane [ i ] = scratch [ i ];

				}

			}

			int32_t channel = version == 0 ? 0 : channels [ k / 4 ];

			if ( ( channel & 3 ) == 0 )
				apply_deltas ( deltas, target + k, count, vertex_size, last + k, 1, false, 0 );
			else if ( ( channel & 3 ) == 1 )
				apply_deltas ( deltas, target + k, count, vertex_size, last + k, 2, false, 0 );
			else if ( ( channel & 3 ) == 2 )
				apply_deltas ( deltas, target + k, count, vertex_size, last + k, 4, true, ( 32 - ( channel >> 4 ) ) & 31 );
			else
				return false;

		}

		for ( int32_t i = 0; i < vertex_size; i++ )
			last [ i ] = target [ static_cast < size_t > ( count - 1 ) * vertex_size + i ];

	}

	return end - data == tail_padded;

}

uint32_t assets::read_vbyte ( const uint8_t*& data ) {

	uint8_t lead = *data++;

	if ( lead < 128 )
		return lead;

	uint32_t result = lead & 127;
	uint32_t shift = 7;

	for ( int32_t i = 0; i < 4; i++ ) {

		uint8_t group = *data++;

		result |= static_cast < uint32_t > ( group & 127 ) << shift;
		shift += 7;

		if ( group < 128 )
			break;

	}

	return result;

}

uint32_t assets::read_index_delta ( const uint8_t*& data, uint32_t last ) {

	uint32_t value = read_vbyte ( data );
	uint32_t delta = ( value >> 1 ) ^ ( 0u - ( value & 1 ) );

	return last + delta;

}

void assets::push_vertex ( vertex_ring& ring, uint32_t value, bool advance ) {

	ring.value [ ring.offset ] = value;
	ring.offset = ( ring.offset + ( advance ? 1 : 0 ) ) & 15;

}

void assets::push_edge ( edge_ring& ring, uint32_t a, uint32_t b ) {

	ring.a [ ring.offset ] = a;
	ring.b [ ring.offset ] = b;
	ring.offset = ( ring.offset + 1 ) & 15;

}

bool assets::decode_indices ( const uint8_t* data, uint64_t size, int32_t index_count, base::list < uint32_t >& out ) {

	out.clear ( );

	if ( index_count % 3 || size < 1 + static_cast < uint64_t > ( index_count / 3 ) + 16 || ( data [ 0 ] & 0xF0 ) != mesh_index_header || ( data [ 0 ] & 0x0F ) > 1 )
		return false;

	int32_t version = data [ 0 ] & 0x0F;
	edge_ring edges;
	vertex_ring vertices;

	for ( int32_t i = 0; i < 16; i++ ) {

		edges.a [ i ] = 0xFFFFFFFFu;
		edges.b [ i ] = 0xFFFFFFFFu;
		vertices.value [ i ] = 0xFFFFFFFFu;

	}

	uint32_t next = 0;
	uint32_t last = 0;
	int32_t limit = version >= 1 ? 13 : 15;
	const uint8_t* code = data + 1;
	const uint8_t* code_end = code + index_count / 3;
	const uint8_t* extra = code_end;
	const uint8_t* safe_end = data + size - 16;
	const uint8_t* table = safe_end;

	while ( code < code_end ) {

		uint8_t triangle = *code++;
		uint32_t a = 0;
		uint32_t b = 0;
		uint32_t c = 0;

		if ( triangle < 0xF0 ) {

			int32_t edge = triangle >> 4;
			int32_t vertex = triangle & 15;
			uint32_t slot = ( edges.offset - 1 - static_cast < uint32_t > ( edge ) ) & 15;

			a = edges.a [ slot ];
			b = edges.b [ slot ];

			if ( vertex < limit ) {

				uint32_t cached = vertices.value [ ( vertices.offset - 1 - static_cast < uint32_t > ( vertex ) ) & 15 ];

				c = vertex == 0 ? next : cached;
				next += vertex == 0 ? 1 : 0;
				push_vertex ( vertices, c, vertex == 0 );

			} else {

				if ( extra > safe_end )
					return false;

				c = vertex != 15 ? last + static_cast < uint32_t > ( vertex * 2 - 27 ) : read_index_delta ( extra, last );
				last = c;
				push_vertex ( vertices, c, true );

			}

			push_edge ( edges, c, b );
			push_edge ( edges, a, c );

		} else if ( triangle < 0xFE ) {

			uint8_t aux = table [ triangle & 15 ];
			int32_t fb = aux >> 4;
			int32_t fc = aux & 15;

			a = next++;
			b = fb == 0 ? next : vertices.value [ ( vertices.offset - static_cast < uint32_t > ( fb ) ) & 15 ];
			next += fb == 0 ? 1 : 0;
			c = fc == 0 ? next : vertices.value [ ( vertices.offset - static_cast < uint32_t > ( fc ) ) & 15 ];
			next += fc == 0 ? 1 : 0;

			push_vertex ( vertices, a, true );
			push_vertex ( vertices, b, fb == 0 );
			push_vertex ( vertices, c, fc == 0 );
			push_edge ( edges, b, a );
			push_edge ( edges, c, b );
			push_edge ( edges, a, c );

		} else {

			if ( extra > safe_end )
				return false;

			uint8_t aux = *extra++;
			int32_t fa = triangle == 0xFE ? 0 : 15;
			int32_t fb = aux >> 4;
			int32_t fc = aux & 15;

			if ( aux == 0 )
				next = 0;

			a = fa == 0 ? next++ : 0;
			b = fb == 0 ? next++ : vertices.value [ ( vertices.offset - static_cast < uint32_t > ( fb ) ) & 15 ];
			c = fc == 0 ? next++ : vertices.value [ ( vertices.offset - static_cast < uint32_t > ( fc ) ) & 15 ];

			if ( fa == 15 ) {

				a = read_index_delta ( extra, last );
				last = a;

			}

			if ( fb == 15 ) {

				b = read_index_delta ( extra, last );
				last = b;

			}

			if ( fc == 15 ) {

				c = read_index_delta ( extra, last );
				last = c;

			}

			push_vertex ( vertices, a, true );
			push_vertex ( vertices, b, fb == 0 || fb == 15 );
			push_vertex ( vertices, c, fc == 0 || fc == 15 );
			push_edge ( edges, b, a );
			push_edge ( edges, c, b );
			push_edge ( edges, a, c );

		}

		out.push ( a );
		out.push ( b );
		out.push ( c );

	}

	return extra == safe_end;

}