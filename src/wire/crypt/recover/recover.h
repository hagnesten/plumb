#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "wire/protocol/protocol.h"
#include "wire/crypt/aes/aes.h"
#include "wire/crypt/chacha/chacha.h"
#include "wire/crypt/stream/stream.h"

namespace wire {

	constexpr int32_t key_room = 32;

	constexpr int32_t oracle_frames = 5;

	enum class cipher_kind : int32_t {

		NONE,
		AES_GCM,
		AES_CBC,
		CHACHA_POLY,
		RC4,
		XOR_ROLLING,

	};

	struct memory_block {

		uint64_t address = 0;
		base::list < uint8_t > bytes;

	};

	struct cipher_key {

		cipher_kind kind = cipher_kind::NONE;
		uint8_t bytes [ key_room ] = { };
		int32_t length = 0;
		uint64_t source = 0;
		int32_t first = 0;
		int32_t last = -1;
		int32_t generation = -1;

	};

	const wchar_t* cipher_name ( cipher_kind kind );

	bool structured_plaintext ( const uint8_t* data, int32_t size );

	int32_t distinct_bytes ( const uint8_t* data, int32_t size );

	int32_t open_frame ( cipher_kind kind, const uint8_t* key, int32_t length, const uint8_t* in, int32_t size, uint8_t* out );

	bool stream_frames ( cipher_kind kind, const uint8_t* key, int32_t length, const base::list < message_ref >& frames, int32_t from, int32_t to, base::list < base::list < uint8_t > >& plain );

	bool test_stream_key ( cipher_kind kind, const uint8_t* key, int32_t length, const base::list < message_ref >& frames, int32_t from, int32_t last, int32_t& start );

	bool test_stream_at ( cipher_kind kind, const uint8_t* key, int32_t length, const base::list < message_ref >& frames, int32_t at, int32_t take );

	bool test_message_key ( cipher_kind kind, const uint8_t* key, int32_t length, const base::list < message_ref >& frames, int32_t at );

	int32_t recover_keys ( const base::list < message_ref >& frames, int32_t from, const base::list < memory_block >& image, base::list < cipher_key >& found );

	int32_t extend_key ( cipher_key& key, const base::list < message_ref >& frames, int32_t from );

	bool ratchet_key ( const cipher_key& key, const base::list < message_ref >& frames, int32_t at, uint32_t limit, cipher_key& next );

	int32_t decrypt_all ( const base::list < cipher_key >& keys, const base::list < message_ref >& frames, base::list < base::list < uint8_t > >& plain, base::list < int32_t >& covered );

}