#pragma once

#include "debugger/control/session/session.h"

namespace debugger::trace {

	constexpr int32_t xstate_room = 4096;

	constexpr int32_t xstate_mxcsr = 24;

	constexpr int32_t xstate_xmm = 160;

	constexpr int32_t xstate_header = 512;

	constexpr int32_t xstate_features = 464;

	constexpr int32_t xstate_ymm = 576;

	struct io_span {

		void* base = nullptr;
		uint64_t length = 0;

	};

	struct xstate_area {

		alignas ( 64 ) uint8_t bytes [ xstate_room ] = { };
		int32_t size = 0;
		bool extended = false;

	};

	struct register_change {

		int32_t index = 0;
		bool vector = false;
		int32_t size = 0;
		uint64_t value = 0;
		uint8_t bytes [ 32 ] = { };

	};

	bool read_xstate ( int32_t thread, xstate_area& out );

	bool write_xstate ( int32_t thread, xstate_area& in );

	bool avx_present ( const xstate_area& area );

	bool read_vectors ( int32_t thread, bool wide, snapshot& out );

	bool write_vector_bytes ( int32_t thread, bool wide, int32_t index, const uint8_t* bytes, int32_t size );

	bool write_general ( int32_t thread, int32_t index, uint64_t value );

	bool queue_change ( const register_change& change );

	bool apply_changes ( int32_t thread );

}