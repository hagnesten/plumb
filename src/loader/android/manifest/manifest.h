#pragma once

#include "loader/binary/binary.h"
#include "loader/jvm/archive/archive.h"

namespace loader {

	struct manifest_info {

		base::text package;
		base::text version_name;
		base::text application;
		base::text main_activity;
		int64_t version_code = -1;
		int64_t min_sdk = 0;
		int64_t target_sdk = 0;
		base::list < base::text > permissions;
		int32_t activities = 0;
		int32_t services = 0;
		int32_t receivers = 0;
		int32_t providers = 0;
		bool debuggable = false;
		bool found = false;

	};

	struct axml_reader {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t pool = 0;
		uint32_t pool_header = 0;
		uint32_t count = 0;
		uint32_t starts = 0;
		bool utf8 = false;
		uint64_t ids = 0;
		uint32_t id_count = 0;

	};

	uint32_t axml_u32 ( const axml_reader& r, uint64_t at );

	uint32_t axml_u16 ( const axml_reader& r, uint64_t at );

	bool axml_string ( const axml_reader& r, uint32_t index, base::writer& out );

	bool axml_attribute ( const axml_reader& r, uint64_t element, const wchar_t* name, uint32_t resource, base::writer& text, int64_t& number );

	void manifest_class ( const manifest_info& info, const wchar_t* name, base::writer& out );

	bool read_manifest ( const uint8_t* data, uint64_t size, manifest_info& out );

	void manifest_notes ( const manifest_info& info, base::list < base::text >& out );

	void apk_libraries ( const uint8_t* data, const base::list < jvm::zip_entry >& entries, base::writer& out );

	void apk_details ( binary& file, const base::list < jvm::zip_entry >& entries );

}