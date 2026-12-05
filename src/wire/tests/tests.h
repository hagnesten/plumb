#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace wire {

	struct proto_builder {

		base::list < uint8_t > bytes;

		void varint ( uint64_t value );

		void tag ( int32_t field, int32_t kind );

		void number ( int32_t field, uint64_t value );

		void text ( int32_t field, const char* value );

		void nested ( int32_t field, const proto_builder& inner );

	};

	int32_t wire_self_test ( wchar_t* report, int32_t room );

}