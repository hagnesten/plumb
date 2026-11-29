#pragma once

#include "base/types/types.h"

namespace platform {

	typedef uint32_t ( *thread_body ) ( void* argument );

	struct lock {

		void* state = nullptr;
		volatile int32_t word = 0;

		void enter ( );

		void leave ( );

		void enter_shared ( );

		void leave_shared ( );

	};

	struct signal {

		void* handle = nullptr;
		volatile int32_t word = 0;

		void prepare ( );

		void raise ( );

		void wait ( );

	};

	void* start_thread ( thread_body body, void* argument );

	void join_threads ( void* const* threads, int32_t count );

	int32_t processors ( );

}
