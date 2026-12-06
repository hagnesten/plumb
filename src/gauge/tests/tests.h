#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "gauge/source/source.h"

namespace gauge {

	struct fake_area {

		uint64_t base = 0;
		base::list < uint8_t > bytes;
		bool writable = true;
		bool image = false;
		bool executable = false;

	};

	struct fake_memory {

		base::list < fake_area > areas;
		base::list < module_span > modules;

	};

	struct test_tally {

		int32_t passed = 0;
		int32_t failed = 0;
		base::writer notes;

	};

	fake_area& fake_add ( fake_memory& memory, uint64_t base, uint64_t size, bool writable, bool image );

	void fake_put ( fake_memory& memory, uint64_t address, const void* data, size_t size );

	int32_t fake_regions ( void* context, base::list < region >& out );

	bool fake_read ( void* context, uint64_t address, void* out, size_t size );

	bool fake_write ( void* context, uint64_t address, const void* data, size_t size );

	int32_t fake_modules ( void* context, base::list < module_span >& out );

	source fake_source ( fake_memory& memory, bool threaded );

	void check ( test_tally& tally, bool ok, const wchar_t* what );

	void test_values ( test_tally& tally );

	void test_scans ( test_tally& tally );

	void test_sequences ( test_tally& tally );

	void test_unknown ( test_tally& tally );

	void test_pointers ( test_tally& tally );

	void test_watch ( test_tally& tally );

	void put_word ( fake_memory& memory, uint64_t address, uint64_t value, int32_t size );

	void test_objects ( test_tally& tally );

	void test_anchors ( test_tally& tally );

	void gauge_entry_anchor_line ( test_tally& tally, const wchar_t* anchors );

	int32_t self_test ( wchar_t* report, int32_t room );

}