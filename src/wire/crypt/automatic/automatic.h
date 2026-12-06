#pragma once

#include "base/writer/writer.h"
#include "wire/crypt/recover/recover.h"

namespace wire {

	constexpr uint32_t ratchet_limit = 4096;

	constexpr int32_t rescan_after = 3;

	struct decryptor {

		base::list < cipher_key > keys;
		int32_t recoveries = 0;
		int32_t ratchets = 0;
		int32_t first_recovery = -1;

	};

	int32_t covered_end ( const decryptor& state );

	int32_t refresh_decryptor ( decryptor& state, const base::list < message_ref >& frames );

	void add_recovered ( decryptor& state, const base::list < cipher_key >& found, int32_t frame_count );

	bool needs_rescan ( const decryptor& state, const base::list < message_ref >& frames );

	void format_key ( const cipher_key& key, base::writer& out );

	bool parse_key ( const wchar_t* line, cipher_key& out );

}