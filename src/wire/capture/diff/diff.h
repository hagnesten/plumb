#pragma once

#include "wire/capture/model/model.h"

namespace wire {

	struct packet_pair {

		int32_t left = -1;
		int32_t right = -1;
		int32_t changed = 0;

	};

	uint64_t packet_key ( const packet& item );

	int32_t byte_changes ( const packet& left, const packet& right, base::list < uint8_t >* mask );

	void align_captures ( const capture& left, const capture& right, base::list < packet_pair >& out );

}