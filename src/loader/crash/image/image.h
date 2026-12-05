#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct crash_layout {

		const wchar_t* name;
		uint16_t offset;
		uint8_t width;
		uint8_t role;

	};

	struct crash_register {

		wchar_t name [ 12 ] = { };
		uint64_t value = 0;
		uint8_t width = 8;

	};

	struct crash_vector {

		wchar_t name [ 12 ] = { };
		uint8_t bytes [ 64 ] = { };
		uint8_t width = 16;
		uint8_t kind = 0;

	};

	enum class frame_source : uint8_t {

		CONTEXT,
		TABLE,
		CFI,
		CHAIN,
		LEAF,
		SCAN,

	};

	struct crash_frame {

		uint64_t pc = 0;
		uint64_t sp = 0;
		uint64_t frame = 0;
		frame_source how = frame_source::CONTEXT;

	};

	struct crash_thread {

		uint32_t id = 0;
		uint32_t suspend = 0;
		uint32_t priority = 0;
		uint64_t teb = 0;
		uint64_t stack = 0;
		uint64_t stack_size = 0;
		uint64_t pc = 0;
		uint64_t sp = 0;
		int32_t first = 0;
		int32_t count = 0;
		int32_t first_vector = 0;
		int32_t vector_count = 0;
		int32_t first_frame = 0;
		int32_t frame_count = 0;
		int32_t signal = 0;
		bool context = false;

	};

	struct crash_module {

		base::text name;
		base::text path;
		uint64_t base = 0;
		uint64_t size = 0;
		uint32_t stamp = 0;
		uint32_t checksum = 0;
		uint32_t version_high = 0;
		uint32_t version_low = 0;
		base::text pdb;
		uint8_t guid [ 16 ] = { };
		uint32_t age = 0;
		bool codeview = false;
		bool unloaded = false;
		bool mapped = false;
		bool present = false;
		bool from_disk = false;
		int32_t symbols = 0;
		base::text disk_path;
		base::list < uint8_t > debug_frame;
		uint64_t debug_frame_bias = 0;
		uint64_t eh_frame_header = 0;
		bool eh_frame_probed = false;

	};

	struct crash_image {

		base::list < crash_thread > threads;
		base::list < crash_register > registers;
		base::list < crash_vector > vectors;
		base::list < crash_frame > frames;
		base::list < crash_module > modules;
		base::list < base::text > comments;
		base::text process;
		base::text arguments;
		base::text build;
		uint32_t process_id = 0;
		uint32_t parent_id = 0;
		uint32_t created = 0;
		int32_t faulting = -1;
		uint32_t code = 0;
		uint32_t code_detail = 0;
		uint32_t flags = 0;
		uint64_t fault_address = 0;
		uint64_t fault_data = 0;
		uint64_t parameters [ 15 ] = { };
		uint32_t parameter_count = 0;
		uint32_t fault_thread = 0;
		bool has_exception = false;
		bool has_signal = false;
		uint32_t os_major = 0;
		uint32_t os_minor = 0;
		uint32_t os_build = 0;
		uint32_t processors = 0;
		uint64_t memory_bytes = 0;
		int32_t memory_ranges = 0;
		uint32_t handle_count = 0;
		uint64_t entry_point = 0;
		uint64_t interpreter = 0;
		uint64_t vdso = 0;
		uint64_t page_size = 0;
		int32_t stack_note_first = -1;

	};

	crash_image& crash_attach ( binary& file );

	void crash_release ( binary& file );

	const wchar_t* crash_base_name ( const wchar_t* path );

	void crash_label_text ( const wchar_t* path, wchar_t* out, int32_t room );

	void crash_add_label ( binary& file, const wchar_t* name, uint64_t address );

	void crash_sort_labels ( binary& file );

	void crash_section_name ( section& item, const wchar_t* text );

	int32_t crash_module_at ( const crash_image& image, uint64_t address );

	void crash_place ( const crash_image& image, uint64_t address, base::writer& out );

	void crash_apply_layout ( crash_image& image, crash_thread& thread, const crash_layout* layout, int32_t count, const uint8_t* bytes, uint64_t room, bool big );

	void crash_register_notes ( binary& file, const crash_image& image, int32_t thread );

	void crash_begin_vectors ( crash_image& image, crash_thread& thread );

	void crash_add_vector ( crash_image& image, crash_thread& thread, const wchar_t* name, int32_t number, const uint8_t* bytes, uint8_t width, uint8_t kind );

	const crash_vector* crash_vector_named ( const crash_image& image, int32_t thread, const wchar_t* name );

	void crash_vector_text ( const crash_vector& item, base::writer& out );

	void crash_vector_notes ( binary& file, const crash_image& image, int32_t thread );

	void crash_sort_sections ( binary& file );

	void crash_symbol_notes ( binary& file, const crash_image& image );

	void crash_name_sections ( binary& file, const crash_image& image, bool decimal );

}