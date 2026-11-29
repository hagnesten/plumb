#pragma once

#include "base/types/types.h"

namespace platform {

	enum class access : int32_t {

		READ_WRITE,
		READ_EXECUTE,
		READ,

	};

	void* heap_allocate ( size_t size, bool zero );

	void heap_release ( void* block );

	void* pool_allocate ( size_t size, bool zero );

	void pool_release ( void* block );

	void* pages_allocate ( size_t size );

	bool pages_protect ( void* at, size_t size, access mode );

	void pages_release ( void* at, size_t size );

	void flush_code ( void* at, size_t size );

	struct heap_header {

		uint32_t size_class;
		uint32_t mark;
		uint64_t mapped;

	};

	struct heap_class {

		volatile int32_t busy;
		void* free;
		uint8_t* next;
		uint8_t* end;

	};

	constexpr int32_t heap_classes = 44;

	constexpr uint32_t heap_large = 0xFFFFu;

	constexpr uint32_t heap_mark = 0x504C4D42u;

	int32_t heap_class_of ( size_t size );

	size_t heap_class_size ( int32_t index );

	extern heap_class heap_pools [ heap_classes ];

	void heap_hold ( volatile int32_t* busy );

	void heap_drop ( volatile int32_t* busy );

}
