#include "wire/crypt/recover/recover.h"

const wchar_t* wire::cipher_name ( cipher_kind kind ) {

	switch ( kind ) {

	case cipher_kind::AES_GCM:
		return L"AES-GCM";

	case cipher_kind::AES_CBC:
		return L"AES-CBC";

	case cipher_kind::CHACHA_POLY:
		return L"ChaCha20-Poly1305";

	case cipher_kind::RC4:
		return L"RC4";

	case cipher_kind::XOR_ROLLING:
		return L"rolling XOR";

	case cipher_kind::NONE:
		break;

	}

	return L"none";

}

bool wire::structured_plaintext ( const uint8_t* data, int32_t size ) {

	if ( size < 4 )
		return false;

	uint32_t length16 = static_cast < uint32_t > ( data [ 0 ] ) | ( static_cast < uint32_t > ( data [ 1 ] ) << 8 );
	uint32_t length16_big = ( static_cast < uint32_t > ( data [ 0 ] ) << 8 ) | data [ 1 ];
	uint32_t length32 = length16 | ( static_cast < uint32_t > ( data [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( data [ 3 ] ) << 24 );
	uint32_t length32_big = ( length16_big << 16 ) | ( static_cast < uint32_t > ( data [ 2 ] ) << 8 ) | data [ 3 ];
	uint32_t wanted = static_cast < uint32_t > ( size );

	if ( length16 == wanted || length16_big == wanted || length32 == wanted || length32_big == wanted || data [ 0 ] == wanted )
		return true;

	int32_t zeros = 0;
	int32_t printable = 0;

	for ( int32_t i = 0; i < size; i++ ) {

		zeros += data [ i ] == 0 ? 1 : 0;
		printable += ( data [ i ] >= 32 && data [ i ] < 127 ) || data [ i ] == 10 || data [ i ] == 13 || data [ i ] == 9 ? 1 : 0;

	}

	return zeros * 4 >= size || ( size >= 8 && printable * 10 >= size * 9 );

}

int32_t wire::distinct_bytes ( const uint8_t* data, int32_t size ) {

	bool seen [ 256 ] = { };
	int32_t count = 0;

	for ( int32_t i = 0; i < size; i++ ) {

		if ( !seen [ data [ i ] ] ) {

			seen [ data [ i ] ] = true;
			count++;

		}

	}

	return count;

}

int32_t wire::open_frame ( cipher_kind kind, const uint8_t* key, int32_t length, const uint8_t* in, int32_t size, uint8_t* out ) {

	if ( kind == cipher_kind::AES_GCM ) {

		aes_key schedule;

		if ( size < 28 || !aes_expand ( key, length, schedule ) )
			return -1;

		return aes_gcm_open ( schedule, in, in + 12, size - 28, in + size - 16, out ) ? size - 28 : -1;

	}

	if ( kind == cipher_kind::AES_CBC ) {

		aes_key schedule;
		int32_t produced = 0;

		if ( size < 32 || ( size - 16 ) % 16 || !aes_expand ( key, length, schedule ) || size > 2048 )
			return -1;

		uint8_t buffer [ 2048 ];

		if ( !aes_cbc_decrypt ( schedule, in, in + 16, size - 16, buffer, produced ) )
			return -1;

		for ( int32_t i = 0; i < produced; i++ )
			out [ i ] = buffer [ i ];

		return produced;

	}

	if ( kind == cipher_kind::CHACHA_POLY ) {

		if ( size < 28 || length != 32 )
			return -1;

		return chacha_poly_open ( key, in, in + 12, size - 28, in + size - 16, out ) ? size - 28 : -1;

	}

	return -1;

}

bool wire::stream_frames ( cipher_kind kind, const uint8_t* key, int32_t length, const base::list < message_ref >& frames, int32_t from, int32_t to, base::list < base::list < uint8_t > >& plain ) {

	rc4_context context;
	uint64_t position = 0;

	plain.clear ( );

	if ( from < 0 || to >= frames.count ( ) || from > to )
		return false;

	if ( kind == cipher_kind::RC4 )
		rc4_start ( context, key, length );

	for ( int32_t i = from; i <= to; i++ ) {

		const message_ref& frame = frames [ static_cast < size_t > ( i ) ];
		base::list < uint8_t >& made = plain.emplace ( );
		int32_t size = frame.bytes.count ( );

		for ( int32_t k = 0; k < size; k++ )
			made.push ( frame.bytes [ static_cast < size_t > ( k ) ] );

		if ( kind == cipher_kind::RC4 )
			rc4_apply ( context, made.data ( ), size );
		else if ( kind == cipher_kind::XOR_ROLLING )
			xor_rolling ( key, length, position, frame.bytes.data ( ), made.data ( ), size );
		else
			return false;

		position += static_cast < uint64_t > ( size );

	}

	return true;

}

bool wire::test_stream_key ( cipher_kind kind, const uint8_t* key, int32_t length, const base::list < message_ref >& frames, int32_t from, int32_t last, int32_t& start ) {

	rc4_context base_context;

	if ( kind == cipher_kind::RC4 )
		rc4_start ( base_context, key, length );

	for ( int32_t s = last - 1; s >= from; s-- ) {

		int32_t take = last - s + 1 < oracle_frames ? last - s + 1 : oracle_frames;
		rc4_context context = base_context;
		uint64_t position = 0;
		bool all = true;

		for ( int32_t i = 0; i < take && all; i++ ) {

			const message_ref& frame = frames [ static_cast < size_t > ( s + i ) ];
			int32_t size = frame.bytes.count ( );
			uint8_t buffer [ 256 ];

			if ( size < 4 || size > 256 ) {

				all = false;

				break;

			}

			for ( int32_t k = 0; k < size; k++ )
				buffer [ k ] = frame.bytes [ static_cast < size_t > ( k ) ];

			if ( kind == cipher_kind::RC4 )
				rc4_apply ( context, buffer, size );
			else
				xor_rolling ( key, length, position, buffer, buffer, size );

			position += static_cast < uint64_t > ( size );
			all = structured_plaintext ( buffer, size );

		}

		if ( all && take >= ( last - from + 1 >= 3 ? 3 : 2 ) ) {

			start = s;

			return true;

		}

	}

	return false;

}

bool wire::test_stream_at ( cipher_kind kind, const uint8_t* key, int32_t length, const base::list < message_ref >& frames, int32_t at, int32_t take ) {

	rc4_context context;
	uint64_t position = 0;

	if ( at < 0 || take < 3 || at + take > frames.count ( ) )
		return false;

	if ( kind == cipher_kind::RC4 )
		rc4_start ( context, key, length );

	for ( int32_t i = 0; i < take; i++ ) {

		const message_ref& frame = frames [ static_cast < size_t > ( at + i ) ];
		int32_t size = frame.bytes.count ( );
		uint8_t buffer [ 256 ];

		if ( size < 4 || size > 256 )
			return false;

		for ( int32_t k = 0; k < size; k++ )
			buffer [ k ] = frame.bytes [ static_cast < size_t > ( k ) ];

		if ( kind == cipher_kind::RC4 )
			rc4_apply ( context, buffer, size );
		else
			xor_rolling ( key, length, position, buffer, buffer, size );

		position += static_cast < uint64_t > ( size );

		if ( !structured_plaintext ( buffer, size ) )
			return false;

	}

	return true;

}

bool wire::test_message_key ( cipher_kind kind, const uint8_t* key, int32_t length, const base::list < message_ref >& frames, int32_t at ) {

	const message_ref& frame = frames [ static_cast < size_t > ( at ) ];
	uint8_t buffer [ 2048 ];
	int32_t size = frame.bytes.count ( );

	if ( size > 2000 )
		return false;

	int32_t produced = open_frame ( kind, key, length, frame.bytes.data ( ), size, buffer );

	if ( produced < 0 )
		return false;

	return kind != cipher_kind::AES_CBC || structured_plaintext ( buffer, produced );

}

int32_t wire::extend_key ( cipher_key& key, const base::list < message_ref >& frames, int32_t from ) {

	int32_t total = frames.count ( );

	if ( key.kind == cipher_kind::AES_GCM || key.kind == cipher_kind::AES_CBC || key.kind == cipher_kind::CHACHA_POLY ) {

		while ( key.first > from && test_message_key ( key.kind, key.bytes, key.length, frames, key.first - 1 ) )
			key.first--;

		while ( key.last + 1 < total && test_message_key ( key.kind, key.bytes, key.length, frames, key.last + 1 ) )
			key.last++;

		return key.last - key.first + 1;

	}

	int32_t start = 0;

	for ( int32_t end = key.last + 1; end < total; end++ ) {

		base::list < base::list < uint8_t > > plain;

		if ( !stream_frames ( key.kind, key.bytes, key.length, frames, key.first, end, plain ) || !structured_plaintext ( plain [ plain.count ( ) - 1 ].data ( ), plain [ plain.count ( ) - 1 ].count ( ) ) )
			break;

		key.last = end;

	}

	( void ) start;

	return key.last - key.first + 1;

}

int32_t wire::recover_keys ( const base::list < message_ref >& frames, int32_t from, const base::list < memory_block >& image, base::list < cipher_key >& found ) {

	int32_t total = frames.count ( );
	int32_t last = total - 1;
	bool authenticated = total - from >= 1;
	bool all_aead = authenticated;
	bool all_block = authenticated;

	if ( total - from < 2 || from < 0 )
		return 0;

	for ( int32_t i = from; i < total; i++ ) {

		int32_t size = frames [ static_cast < size_t > ( i ) ].bytes.count ( );

		all_aead = all_aead && size >= 28;
		all_block = all_block && size >= 32 && ( size - 16 ) % 16 == 0;

	}

	int32_t lengths [ 3 ] = { 32, 16, 8 };
	int32_t thresholds [ 3 ] = { 22, 11, 6 };

	for ( const memory_block& block : image ) {

		int32_t size = block.bytes.count ( );
		const uint8_t* data = block.bytes.data ( );

		for ( int32_t pass = 0; pass < 3; pass++ ) {

			int32_t length = lengths [ pass ];
			int32_t counts [ 256 ] = { };
			int32_t distinct = 0;

			if ( size < length )
				continue;

			for ( int32_t i = 0; i < size; i++ ) {

				if ( counts [ data [ i ] ]++ == 0 )
					distinct++;

				if ( i >= length ) {

					if ( --counts [ data [ i - length ] ] == 0 )
						distinct--;

				}

				if ( i + 1 < length || distinct < thresholds [ pass ] )
					continue;

				const uint8_t* key = data + i + 1 - length;
				cipher_key made;
				bool hit = false;

				made.length = length;
				made.source = block.address + static_cast < uint64_t > ( i + 1 - length );

				for ( int32_t k = 0; k < length; k++ )
					made.bytes [ k ] = key [ k ];

				if ( length == 32 && all_aead && test_message_key ( cipher_kind::CHACHA_POLY, key, 32, frames, last ) ) {

					made.kind = cipher_kind::CHACHA_POLY;
					hit = true;

				} else if ( length >= 16 && all_aead && test_message_key ( cipher_kind::AES_GCM, key, length, frames, last ) ) {

					made.kind = cipher_kind::AES_GCM;
					hit = true;

				} else if ( length >= 16 && all_block && test_message_key ( cipher_kind::AES_CBC, key, length, frames, last ) && test_message_key ( cipher_kind::AES_CBC, key, length, frames, last - 1 ) ) {

					made.kind = cipher_kind::AES_CBC;
					hit = true;

				} else if ( length == 16 ) {

					int32_t start = 0;

					if ( test_stream_key ( cipher_kind::RC4, key, length, frames, from, last, start ) ) {

						made.kind = cipher_kind::RC4;
						made.first = start;
						hit = true;

					}

				}

				if ( !hit && length == 8 ) {

					int32_t start = 0;

					if ( test_stream_key ( cipher_kind::XOR_ROLLING, key, length, frames, from, last, start ) ) {

						made.kind = cipher_kind::XOR_ROLLING;
						made.first = start;
						hit = true;

					}

				}

				if ( !hit )
					continue;

				if ( made.kind == cipher_kind::AES_GCM || made.kind == cipher_kind::AES_CBC || made.kind == cipher_kind::CHACHA_POLY )
					made.first = last;

				made.last = made.kind == cipher_kind::AES_GCM || made.kind == cipher_kind::AES_CBC || made.kind == cipher_kind::CHACHA_POLY ? last : made.first;

				extend_key ( made, frames, from );

				bool known = false;

				for ( const cipher_key& item : found )
					known = known || ( item.kind == made.kind && item.length == made.length && item.first == made.first && item.bytes [ 0 ] == made.bytes [ 0 ] && item.bytes [ length - 1 ] == made.bytes [ length - 1 ] );

				if ( !known )
					found.push ( made );

				if ( found.count ( ) >= 8 )
					return found.count ( );

			}

		}

	}

	return found.count ( );

}

bool wire::ratchet_key ( const cipher_key& key, const base::list < message_ref >& frames, int32_t at, uint32_t limit, cipher_key& next ) {

	bool message_cipher = key.kind == cipher_kind::AES_GCM || key.kind == cipher_kind::AES_CBC || key.kind == cipher_kind::CHACHA_POLY;
	bool stream_cipher = key.kind == cipher_kind::RC4 || key.kind == cipher_kind::XOR_ROLLING;

	if ( ( !message_cipher && !stream_cipher ) || at < 0 || at >= frames.count ( ) )
		return false;

	int32_t take = frames.count ( ) - at < oracle_frames ? frames.count ( ) - at : oracle_frames;

	uint32_t first = key.generation >= 0 ? static_cast < uint32_t > ( key.generation ) : 0;
	uint32_t end = key.generation >= 0 ? first : limit;

	for ( uint32_t g = first; g <= end; g++ ) {

		uint8_t derived [ key_room ];

		derive_key ( key.bytes, key.length, g, derived );

		if ( message_cipher ? !test_message_key ( key.kind, derived, key.length, frames, at ) : !test_stream_at ( key.kind, derived, key.length, frames, at, take ) )
			continue;

		next = cipher_key ( );
		next.kind = key.kind;
		next.length = key.length;
		next.first = at;
		next.last = at;
		next.generation = static_cast < int32_t > ( g + 1 );

		for ( int32_t i = 0; i < key.length; i++ )
			next.bytes [ i ] = derived [ i ];

		return true;

	}

	return false;

}

int32_t wire::decrypt_all ( const base::list < cipher_key >& keys, const base::list < message_ref >& frames, base::list < base::list < uint8_t > >& plain, base::list < int32_t >& covered ) {

	int32_t total = frames.count ( );
	int32_t done = 0;

	plain.clear ( );
	covered.clear ( );

	for ( int32_t i = 0; i < total; i++ ) {

		plain.emplace ( );
		covered.push ( -1 );

	}

	for ( int32_t k = 0; k < keys.count ( ); k++ ) {

		const cipher_key& key = keys [ static_cast < size_t > ( k ) ];

		if ( key.last < key.first || key.last >= total )
			continue;

		if ( key.kind == cipher_kind::RC4 || key.kind == cipher_kind::XOR_ROLLING ) {

			base::list < base::list < uint8_t > > run;

			if ( !stream_frames ( key.kind, key.bytes, key.length, frames, key.first, key.last, run ) )
				continue;

			for ( int32_t i = key.first; i <= key.last; i++ ) {

				if ( covered [ static_cast < size_t > ( i ) ] >= 0 )
					continue;

				plain [ static_cast < size_t > ( i ) ] = run [ static_cast < size_t > ( i - key.first ) ];
				covered [ static_cast < size_t > ( i ) ] = k;
				done++;

			}

			continue;

		}

		for ( int32_t i = key.first; i <= key.last; i++ ) {

			uint8_t buffer [ 2048 ];
			const message_ref& frame = frames [ static_cast < size_t > ( i ) ];
			int32_t size = frame.bytes.count ( );

			if ( covered [ static_cast < size_t > ( i ) ] >= 0 || size > 2000 )
				continue;

			int32_t produced = open_frame ( key.kind, key.bytes, key.length, frame.bytes.data ( ), size, buffer );

			if ( produced < 0 )
				continue;

			for ( int32_t b = 0; b < produced; b++ )
				plain [ static_cast < size_t > ( i ) ].push ( buffer [ b ] );

			covered [ static_cast < size_t > ( i ) ] = k;
			done++;

		}

	}

	return done;

}