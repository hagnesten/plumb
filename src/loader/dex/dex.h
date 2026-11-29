#pragma once

#include "loader/binary/binary.h"
#include "loader/jvm/archive/archive.h"
#include "dalvik/instruction/instruction.h"

namespace loader {

	struct dex_part {

		base::text name;
		const dex_image* owner = nullptr;
		uint32_t index = 0;
		const uint8_t* data = nullptr;
		uint64_t offset = 0;
		uint64_t size = 0;
		uint32_t version = 0;
		uint32_t string_count = 0;
		uint32_t string_ids = 0;
		uint32_t type_count = 0;
		uint32_t type_ids = 0;
		uint32_t proto_count = 0;
		uint32_t proto_ids = 0;
		uint32_t field_count = 0;
		uint32_t field_ids = 0;
		uint32_t method_count = 0;
		uint32_t method_ids = 0;
		uint32_t class_count = 0;
		uint32_t class_defs = 0;
		uint32_t call_site_count = 0;
		uint32_t call_site_ids = 0;
		uint32_t handle_count = 0;
		uint32_t handles = 0;
		uint32_t map = 0;
		uint64_t data_base = 0;
		uint32_t data_size = 0;
		uint32_t features = 0;
		uint32_t debug_pos = 0;
		uint32_t debug_table = 0;
		uint32_t debug_base = 0;
		uint32_t owned_begin = 0;
		uint32_t owned_end = 0;
		bool compact = false;
		bool checked = false;

	};

	struct dex_method {

		uint64_t code = 0;
		uint64_t end = 0;
		uint64_t item = 0;
		uint64_t tail = 0;
		uint32_t part = 0;
		uint32_t method = 0;
		uint32_t access = 0;
		uint32_t debug = 0;
		uint32_t def = 0;
		uint16_t registers = 0;
		uint16_t ins = 0;
		uint16_t outs = 0;
		uint16_t tries = 0;

	};

	struct dex_code {

		uint64_t item = 0;
		uint64_t insns = 0;
		uint64_t try_items = 0;
		uint32_t units = 0;
		uint32_t debug = 0;
		uint16_t registers = 0;
		uint16_t ins = 0;
		uint16_t outs = 0;
		uint16_t tries = 0;

	};

	struct dex_head {

		uint64_t item = 0;
		uint32_t part = 0;
		uint32_t def = 0;

	};

	struct dex_span {

		uint64_t offset = 0;
		uint64_t size = 0;
		uint64_t extent = 0;
		base::text name;

	};

	struct dex_key {

		uint64_t key = 0;
		uint64_t code = 0;

	};

	struct dex_region {

		uint32_t type = 0;
		uint32_t count = 0;
		uint32_t offset = 0;

	};

	struct dex_image {

		base::list < dex_part > parts;
		base::list < dex_method > methods;
		base::list < dex_key > keys;
		base::list < dex_head > heads;
		base::text container;
		uint32_t classes = 0;
		uint32_t fields = 0;
		bool archive = false;
		bool copied = false;

	};

	struct dex_cursor {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t at = 0;
		bool failed = false;

		uint32_t uleb ( );
		int32_t sleb ( );

	};

	extern const wchar_t dex_hex_digits [ 17 ];

	extern const wchar_t* const dex_handle_kinds [ 9 ];

	uint64_t dex_text_hash ( const base::writer& text );

	void dex_set_name ( section& item, const wchar_t* prefix, const wchar_t* text );

	void dex_put_escaped ( base::writer& out, wchar_t value );

	uint64_t dex_region_end ( const base::list < dex_region >& regions, int32_t index, uint64_t size );

	bool dex_classes_name ( const uint8_t* data, const jvm::zip_entry& item, uint32_t& order );

	void dex_add_label ( binary& file, uint64_t address, const base::writer& text );

	uint64_t dex_method_tail ( const dex_part& part, uint64_t try_items, uint32_t tries, uint64_t end );

	uint64_t dex_data ( const dex_part& part, uint32_t offset );

	bool dex_code_read ( const dex_part& part, uint32_t offset, dex_code& out );

	int32_t dex_mutf8_next ( const uint8_t* bytes, uint64_t length, uint64_t& at, uint16_t* units );

	int32_t dex_mutf8_units ( const uint8_t* bytes, uint64_t length, uint16_t* out, int32_t room );

	void dex_put_units ( base::writer& out, const uint16_t* units, int32_t count, bool quoted );

	bool dex_string_chars ( const binary& file, const found_string& item, wchar_t* out, int32_t room );

	uint32_t dex_read32 ( const uint8_t* data );

	uint32_t dex_checksum ( const dex_part& part );

	bool dex_compact_header ( const uint8_t* data, uint64_t size );

	bool dex_any_header ( const uint8_t* data, uint64_t size );

	uint64_t dex_declared_size ( const uint8_t* data, uint64_t size );

	uint64_t dex_extent ( const uint8_t* data, uint64_t size );

	int32_t dex_method_index ( const dex_image& image, uint64_t address );

	const dex_head* dex_head_at ( const dex_image& image, uint64_t item );

	void dex_collect_heads ( dex_image& image );

	bool dex_load_spans ( binary& file, dex_image& image, base::list < dex_span >& spans );

	void dex_read_regions ( binary& file, dex_part& part, bool prefixed );

	void dex_read_names ( binary& file, const dex_part& part );

	void dex_read_classes ( binary& file, dex_image& image, const dex_part& part );

	bool dex_read_part ( binary& file, dex_image& image, uint64_t offset, uint64_t size, const wchar_t* title, bool prefixed );

	bool dex_parse ( binary& file );

	void dex_release ( binary& file );

	bool dex_resolve ( const void* context, dalvik::kind type, uint32_t index, wchar_t* out, int32_t room );

	int32_t dex_part_at ( const dex_image& image, uint64_t address );

	uint16_t dex_u16 ( const dex_part& part, uint64_t offset );

	uint32_t dex_u32 ( const dex_part& part, uint64_t offset );

	uint64_t dex_string_address ( const dex_part& part, uint32_t index, uint32_t* length );

	void dex_string ( const dex_part& part, uint32_t index, base::writer& out, bool quoted );

	void dex_type ( const dex_part& part, uint32_t index, base::writer& out );

	void dex_proto ( const dex_part& part, uint32_t index, base::writer& out );

	void dex_field ( const dex_part& part, uint32_t index, base::writer& out );

	void dex_method_text ( const dex_part& part, uint32_t index, base::writer& out );

	void dex_handle ( const dex_part& part, uint32_t index, base::writer& out );

	void dex_call_site ( const dex_part& part, uint32_t index, base::writer& out );

	uint64_t dex_reference_address ( const dex_image& image, uint32_t part, dalvik::kind type, uint32_t index );

	uint64_t dex_method_code ( const dex_image& image, uint32_t part, uint32_t method );

	const wchar_t* dex_region_name ( uint32_t type );

	bool dex_header ( const uint8_t* data, uint64_t size );

}
