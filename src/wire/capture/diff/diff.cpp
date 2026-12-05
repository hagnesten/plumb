#include "wire/capture/diff/diff.h"

uint64_t wire::packet_key ( const packet& item ) {

	uint64_t key = static_cast < uint64_t > ( item.call ) * 0x9E3779B97F4A7C15ull;
	int32_t take = item.bytes.count ( ) < 2 ? item.bytes.count ( ) : 2;

	for ( int32_t i = 0; i < take; i++ )
		key = ( key ^ item.bytes [ static_cast < size_t > ( i ) ] ) * 0x100000001B3ull;

	int32_t size = item.bytes.count ( );
	int32_t bucket = 0;

	while ( size > 0 ) {

		bucket++;
		size >>= 1;

	}

	return ( key ^ static_cast < uint64_t > ( bucket ) ) * 0x100000001B3ull;

}

int32_t wire::byte_changes ( const packet& left, const packet& right, base::list < uint8_t >* mask ) {

	int32_t longest = left.bytes.count ( ) > right.bytes.count ( ) ? left.bytes.count ( ) : right.bytes.count ( );
	int32_t changed = 0;

	if ( mask ) {

		mask->clear ( );
		mask->resize ( static_cast < size_t > ( longest ) );

	}

	for ( int32_t i = 0; i < longest; i++ ) {

		bool differs = i >= left.bytes.count ( ) || i >= right.bytes.count ( ) || left.bytes [ static_cast < size_t > ( i ) ] != right.bytes [ static_cast < size_t > ( i ) ];

		if ( differs )
			changed++;

		if ( mask )
			( *mask ) [ static_cast < size_t > ( i ) ] = differs ? 1 : 0;

	}

	return changed;

}

void wire::align_captures ( const capture& left, const capture& right, base::list < packet_pair >& out ) {

	out.clear ( );

	int32_t n = left.packets.count ( );
	int32_t m = right.packets.count ( );

	if ( static_cast < int64_t > ( n + 1 ) * ( m + 1 ) > 16000000 ) {

		int32_t most = n > m ? n : m;

		for ( int32_t i = 0; i < most; i++ ) {

			packet_pair& pair = out.emplace ( );

			pair.left = i < n ? i : -1;
			pair.right = i < m ? i : -1;

			if ( i < n && i < m )
				pair.changed = byte_changes ( left.packets [ static_cast < size_t > ( i ) ], right.packets [ static_cast < size_t > ( i ) ], nullptr );

		}

		return;

	}

	base::list < uint64_t > a;
	base::list < uint64_t > b;

	for ( const packet& item : left.packets )
		a.push ( packet_key ( item ) ^ ( item.outgoing ? 1 : 0 ) );

	for ( const packet& item : right.packets )
		b.push ( packet_key ( item ) ^ ( item.outgoing ? 1 : 0 ) );

	base::list < int32_t > table;

	table.resize ( static_cast < size_t > ( ( n + 1 ) * ( m + 1 ) ) );

	for ( int32_t i = n - 1; i >= 0; i-- ) {

		for ( int32_t j = m - 1; j >= 0; j-- ) {

			size_t here = static_cast < size_t > ( i * ( m + 1 ) + j );

			if ( a [ static_cast < size_t > ( i ) ] == b [ static_cast < size_t > ( j ) ] )
				table [ here ] = table [ static_cast < size_t > ( ( i + 1 ) * ( m + 1 ) + j + 1 ) ] + 1;
			else {

				int32_t down = table [ static_cast < size_t > ( ( i + 1 ) * ( m + 1 ) + j ) ];
				int32_t across = table [ static_cast < size_t > ( i * ( m + 1 ) + j + 1 ) ];

				table [ here ] = down > across ? down : across;

			}

		}

	}

	int32_t i = 0;
	int32_t j = 0;

	while ( i < n || j < m ) {

		packet_pair& pair = out.emplace ( );

		if ( i < n && j < m && a [ static_cast < size_t > ( i ) ] == b [ static_cast < size_t > ( j ) ] ) {

			pair.left = i;
			pair.right = j;
			pair.changed = byte_changes ( left.packets [ static_cast < size_t > ( i ) ], right.packets [ static_cast < size_t > ( j ) ], nullptr );
			i++;
			j++;

		} else if ( j >= m || ( i < n && table [ static_cast < size_t > ( ( i + 1 ) * ( m + 1 ) + j ) ] >= table [ static_cast < size_t > ( i * ( m + 1 ) + j + 1 ) ] ) ) {

			pair.left = i;
			pair.changed = left.packets [ static_cast < size_t > ( i ) ].bytes.count ( );
			i++;

		} else {

			pair.right = j;
			pair.changed = right.packets [ static_cast < size_t > ( j ) ].bytes.count ( );
			j++;

		}

	}

}