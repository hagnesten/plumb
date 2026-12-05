#pragma once

#include "inspect/report/report.h"

namespace inspect {

	struct der_item {

		uint8_t tag = 0;
		uint64_t start = 0;
		uint64_t length = 0;
		uint64_t next = 0;

	};

	struct certificate_info {

		base::text subject;
		base::text issuer;
		base::text serial;
		base::text valid_from;
		base::text valid_to;
		base::text algorithm;

	};

	struct signature_info {

		base::text digest;
		base::list < certificate_info > certificates;

	};

	struct oid_entry {

		const char* bytes;
		int32_t size;
		const wchar_t* name;

	};

	constexpr int32_t oid_count = 19;

	extern const oid_entry oid_table [ oid_count ];

	bool name_wanted ( const wchar_t* name );

	bool der_read ( const byte_view& view, uint64_t offset, uint64_t end, der_item& out );

	bool der_child ( const byte_view& view, const der_item& parent, int32_t index, der_item& out );

	const wchar_t* oid_name ( const byte_view& view, const der_item& item );

	void der_name ( const byte_view& view, const der_item& name, base::writer& out );

	void der_time ( const byte_view& view, const der_item& item, base::writer& out );

	bool read_signature ( const byte_view& view, uint64_t offset, uint64_t size, signature_info& out );

}
