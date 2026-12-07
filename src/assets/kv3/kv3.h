#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace assets {

	constexpr uint32_t kv3_magic_v5 = 0x4B563305;

	constexpr int32_t kv3_header_v5 = 120;

	constexpr int32_t kv3_header_v4 = 72;

	constexpr int32_t kv3_header_v3 = 64;

	constexpr uint32_t kv3_magic_base = 0x4B563300;

	constexpr uint32_t kv3_end_marker = 0xFFEEDD00;

	constexpr int32_t kv3_depth_limit = 64;

	constexpr int32_t kv3_string_shown = 400;

	enum class kv3_kind : uint8_t {

		NONE,
		BOOLEAN,
		INTEGER,
		REAL,
		STRING,
		BLOB,
		ARRAY,
		OBJECT,

	};

	struct kv3_header {

		int32_t version = 0;
		uint32_t header_size = 0;
		uint32_t plain_total = 0;
		uint32_t packed_total = 0;
		uint32_t block_count = 0;
		uint32_t block_total = 0;
		uint32_t frame_size = 0;
		uint32_t compression = 0;
		uint32_t bytes_one = 0;
		uint32_t ints_one = 0;
		uint32_t doubles_one = 0;
		uint32_t types = 0;
		uint32_t objects = 0;
		uint32_t arrays = 0;
		uint32_t shorts_one = 0;
		uint32_t first_plain = 0;
		uint32_t first_packed = 0;
		uint32_t second_plain = 0;
		uint32_t second_packed = 0;
		uint32_t bytes_two = 0;
		uint32_t shorts_two = 0;
		uint32_t ints_two = 0;
		uint32_t doubles_two = 0;

	};

	struct kv3_stream {

		const uint8_t* bytes = nullptr;
		const uint8_t* shorts = nullptr;
		const uint8_t* ints = nullptr;
		const uint8_t* doubles = nullptr;
		uint32_t byte_count = 0;
		uint32_t short_count = 0;
		uint32_t int_count = 0;
		uint32_t double_count = 0;
		uint32_t byte_at = 0;
		uint32_t short_at = 0;
		uint32_t int_at = 0;
		uint32_t double_at = 0;
		bool failed = false;

	};

	struct kv3_node {

		kv3_kind kind = kv3_kind::NONE;
		int32_t key = -1;
		int64_t integer = 0;
		double real = 0.0;
		int32_t first = -1;
		int32_t count = 0;
		uint8_t type = 0;
		uint8_t flag = 0;
		uint8_t element = 0;

	};

	struct kv3_reader {

		kv3_stream main;
		kv3_stream side;
		const uint8_t* types = nullptr;
		uint32_t type_count = 0;
		uint32_t type_at = 0;
		const uint8_t* counts = nullptr;
		uint32_t count_total = 0;
		uint32_t count_at = 0;
		bool inline_counts = false;
		int32_t blob_at = 0;
		bool failed = false;

	};

	struct kv3_document {

		base::list < base::text > strings;
		base::list < kv3_node > nodes;
		base::list < int32_t > links;
		base::list < uint8_t > first;
		base::list < uint8_t > second;
		base::list < base::list < uint8_t > > blobs;
		int32_t error_type = -1;
		uint32_t error_at = 0;

	};

	bool read_kv3_header ( const uint8_t* data, uint64_t size, kv3_header& out );

	bool unpack_kv3_buffer ( const uint8_t* data, uint64_t size, uint32_t method, uint32_t plain, base::list < uint8_t >& out );

	uint32_t align_up ( uint32_t value, uint32_t step );

	bool layout_stream ( const uint8_t* base_at, uint32_t size, uint32_t start, uint32_t bytes, uint32_t shorts, uint32_t ints, uint32_t doubles, kv3_stream& out, uint32_t& end );

	uint8_t stream_byte ( kv3_stream& stream );

	int32_t stream_short ( kv3_stream& stream );

	uint32_t stream_int ( kv3_stream& stream );

	uint64_t stream_double ( kv3_stream& stream );

	uint8_t next_type ( kv3_reader& reader, uint8_t& flag );

	int32_t read_kv3_value ( kv3_reader& reader, kv3_document& document, uint8_t type, kv3_stream& source, int32_t depth );

	bool parse_kv3 ( const uint8_t* data, uint64_t size, kv3_document& out );

	bool parse_kv3_single ( const uint8_t* data, uint64_t size, const kv3_header& header, kv3_document& out );

	bool read_kv3_blobs ( const uint8_t* data, uint64_t size, const kv3_header& header, const base::list < uint8_t >& table, uint64_t blob_at, kv3_document& out );

	const base::list < uint8_t >* kv3_blob ( const kv3_document& document, int32_t node, const wchar_t* key );

	int32_t kv3_child ( const kv3_document& document, int32_t node, const wchar_t* key );

	int32_t kv3_element ( const kv3_document& document, int32_t node, int32_t index );

	int32_t kv3_count ( const kv3_document& document, int32_t node );

	int64_t kv3_integer ( const kv3_document& document, int32_t node, const wchar_t* key, int64_t fallback );

	double kv3_real ( const kv3_document& document, int32_t node, const wchar_t* key, double fallback );

	const wchar_t* kv3_string ( const kv3_document& document, int32_t node, const wchar_t* key );

	const wchar_t* kv3_key ( const kv3_document& document, int32_t node );

	void format_kv3 ( const kv3_document& document, int32_t node, int32_t depth, base::list < wchar_t >& out, int32_t limit );

	void kv3_value_text ( const kv3_document& document, int32_t node, base::writer& out );

}