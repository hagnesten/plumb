#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"
#include "wire/crypt/automatic/automatic.h"

namespace host {

	bool crypt_test_mode ( );

	void fresh_key ( uint8_t* out, int32_t size, int32_t salt );

	void direction_pass ( bool outgoing, const wire::capture& session, wire::decryptor& state, const base::list < wire::message_ref >& frames, base::writer& line );

}