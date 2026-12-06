#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace wire {

	enum class routine_hint : int32_t {

		CHACHA,
		AES_TABLE,
		AES_INVERSE_TABLE,
		SHA256,
		SHA1,
		MD5,
		RC4_LOOP,
		CNG_CALL,
		TLS_CALL,

	};

	struct crypto_hit {

		uint64_t offset = 0;
		routine_hint hint = routine_hint::CHACHA;

	};

	const wchar_t* hint_name ( routine_hint hint );

	bool bytes_match ( const uint8_t* data, int32_t size, int32_t at, const uint8_t* pattern, int32_t length );

	int32_t find_crypto_constants ( const uint8_t* data, int32_t size, base::list < crypto_hit >& hits );

	bool crypto_import_name ( const wchar_t* name, routine_hint& hint );

}