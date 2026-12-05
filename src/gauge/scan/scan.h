#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "gauge/value/value.h"
#include "gauge/source/source.h"

namespace gauge {

	struct block {

		uint64_t base = 0;
		uint64_t span = 0;
		base::list < uint8_t > data;
		base::list < uint64_t > live;
		int64_t count = 0;

	};

	struct session {

		query q;
		bool started = false;
		bool snapshot = false;
		bool truncated = false;
		int32_t size = 0;
		int32_t step = 0;
		int32_t rounds = 0;
		int64_t total = 0;
		uint64_t scanned = 0;
		double elapsed = 0.0;
		base::list < uint64_t > addresses;
		base::list < uint8_t > values;
		base::list < block > blocks;

	};

	struct scan_options {

		bool writable_only = true;
		bool skip_images = false;
		uint64_t start = 0;
		uint64_t end = ~0ull;
		int32_t threads = 0;
		int64_t limit = 40000000;
		int64_t list_threshold = 2000000;
		uint64_t snapshot_budget = 6ull << 30;

	};

	struct scan_task {

		uint64_t start = 0;
		uint64_t end = 0;
		uint64_t limit = 0;
		int64_t first = 0;
		int64_t last = 0;
		int32_t index = 0;
		uint64_t scanned = 0;
		base::list < uint64_t > addresses;
		base::list < uint8_t > values;
		block snap;

	};

	struct scan_job {

		const source* from = nullptr;
		const query* q = nullptr;
		session* owner = nullptr;
		base::list < scan_task >* tasks = nullptr;
		int32_t phase = 0;
		int32_t size = 0;
		int32_t step = 0;
		int64_t limit = 0;
		volatile int32_t next = 0;
		volatile int64_t found = 0;

	};

	constexpr uint64_t scan_chunk = 4ull << 20;

	constexpr uint64_t scan_piece = 256ull << 10;

	void reset ( session& s );

	bool first_scan ( session& s, const source& from, const query& q, const scan_options& options, base::writer& problem );

	bool next_scan ( session& s, const source& from, const query& q, const scan_options& options, base::writer& problem );

	uint64_t result_address ( const session& s, int64_t index );

	bool result_previous ( const session& s, int64_t index, uint8_t* out, int32_t room );

	void to_list ( session& s );

	int32_t thread_count ( const scan_options& options, const source& from );

	void run_job ( scan_job& job, int32_t threads );

	uint32_t scan_worker ( void* argument );

	void scan_first_task ( scan_job& job, scan_task& task );

	void scan_list_task ( scan_job& job, scan_task& task );

	void scan_block_task ( scan_job& job, scan_task& task );

	bool bit_live ( const block& b, int64_t position );

	void bit_set ( block& b, int64_t position, bool on );

}
