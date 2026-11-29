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
		uint16_t registers = 0;
		uint16_t ins = 0;
		uint16_t outs = 0;
		uint16_t tries = 0;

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
		uint32_t classes = 0;
		uint32_t fields = 0;
		bool archive = false;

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

	uint64_t dex_method_tail ( const binary& file, const dex_part& part, uint64_t code, uint32_t units, uint32_t tries, uint64_t end );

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
