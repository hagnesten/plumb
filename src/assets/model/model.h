#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"
#include "platform/files/files.h"

namespace assets {

	enum class archive_format : int32_t {

		NONE,
		VPK,
		PAK,
		IOSTORE,
		UNITY_BUNDLE,
		UNITY_SERIALIZED,

	};

	enum class asset_kind : int32_t {

		OTHER,
		TEXT,
		TEXTURE,
		MESH,
		SOUND,
		MATERIAL,
		PARTICLE,
		ANIMATION,
		DATA,

	};

	enum class pack_method : int32_t {

		STORED,
		ZLIB,
		LZ4,
		UNSUPPORTED,

	};

	struct asset_entry {

		base::text path;
		asset_kind kind = asset_kind::OTHER;
		uint64_t offset = 0;
		uint64_t packed = 0;
		uint64_t size = 0;
		pack_method method = pack_method::STORED;
		int32_t part = 0;
		uint64_t extra = 0;
		base::list < uint64_t > blocks;
		base::list < uint8_t > preload;

	};

	struct data_view {

		const uint8_t* data = nullptr;
		uint64_t size = 0;

	};

	struct archive_chunk {

		int32_t part = 0;
		uint64_t offset = 0;
		uint64_t size = 0;
		uint8_t md5 [ 16 ] = { };

	};

	struct asset_archive {

		base::list < archive_chunk > chunks;
		archive_format format = archive_format::NONE;
		data_view main_view;
		base::list < data_view > part_views;
		base::list < platform::mapping > maps;
		base::text name;
		base::list < uint8_t > data;
		base::list < base::list < uint8_t > > parts;
		base::list < asset_entry > entries;
		base::text note;

	};

	enum class sort_key : int32_t {

		NAME,
		TYPE,
		SIZE,

	};

	struct sort_options {

		sort_key key = sort_key::NAME;
		bool descending = false;
		bool folders_first = true;

	};

	const wchar_t* format_name ( archive_format format );

	const wchar_t* kind_name ( asset_kind kind );

	asset_kind classify_asset ( const wchar_t* path, const uint8_t* head, int32_t size );

	bool ends_with_folded ( const wchar_t* text, const wchar_t* suffix );

	void widen_ascii ( const char* text, int32_t length, base::text& out );

	uint32_t read_u16 ( const uint8_t* data );

	uint32_t read_u32 ( const uint8_t* data );

	uint64_t read_u64 ( const uint8_t* data );

	uint32_t read_u32_big ( const uint8_t* data );

	bool extract_asset ( const asset_archive& archive, int32_t index, base::list < uint8_t >& out );

	int32_t compare_segment ( const wchar_t* a, int32_t a_length, const wchar_t* b, int32_t b_length );

	int32_t compare_entries ( const asset_entry& a, const asset_entry& b, const sort_options& options );

	void sort_entries ( const asset_archive& archive, const sort_options& options, base::list < int32_t >& order );

	void classify_entries ( asset_archive& archive );

	bool entry_missing ( const asset_archive& archive, const asset_entry& entry );

	bool is_archive_path ( const wchar_t* path );

	const uint8_t* main_bytes ( const asset_archive& archive, uint64_t& size );

	const uint8_t* part_bytes ( const asset_archive& archive, int32_t index, uint64_t& size );

	bool open_archive_view ( const uint8_t* data, uint64_t size, const wchar_t* name, asset_archive& out );

	void release_archive ( asset_archive& archive );

	bool open_archive ( const uint8_t* data, uint64_t size, const wchar_t* name, asset_archive& out );

}