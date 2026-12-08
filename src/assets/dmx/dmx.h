#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace assets {

	enum class dmx_kind : int32_t {

		NONE,
		ELEMENT,
		INTEGER,
		REAL,
		BOOLEAN,
		STRING,
		BINARY,
		TIME,
		COLOR,
		VECTOR2,
		VECTOR3,
		VECTOR4,
		ANGLE,
		QUATERNION,
		MATRIX,

	};

	constexpr int32_t dmx_kind_count = 15;

	extern const wchar_t* const dmx_kind_names [ dmx_kind_count ];

	extern const int32_t dmx_kind_widths [ dmx_kind_count ];

	struct dmx_attribute {

		base::text name;
		dmx_kind kind = dmx_kind::NONE;
		bool array = false;
		base::list < double > numbers;
		base::list < base::text > strings;
		base::list < int32_t > elements;
		base::list < base::text > references;

	};

	struct dmx_element {

		base::text type;
		base::text name;
		base::text id;
		base::list < dmx_attribute > attributes;

	};

	struct dmx_document {

		base::list < dmx_element > elements;
		int32_t root = -1;
		base::text format;
		int32_t format_version = 0;

	};

	struct dmx_token {

		int32_t kind = 0;
		base::text text;

	};

	dmx_kind dmx_kind_from_name ( const wchar_t* name, bool& array );

	const dmx_attribute* dmx_find ( const dmx_element& element, const wchar_t* name );

	int32_t dmx_element_ref ( const dmx_document& doc, const dmx_element& element, const wchar_t* name );

	const wchar_t* dmx_string ( const dmx_element& element, const wchar_t* name );

	bool read_dmx_text ( const uint8_t* data, uint64_t size, dmx_document& out, base::text& problem );

	void write_dmx_text ( const dmx_document& doc, base::list < char >& out );

	bool read_dmx_binary ( const uint8_t* data, uint64_t size, dmx_document& out, base::text& problem );

	void write_dmx_binary ( const dmx_document& doc, base::list < uint8_t >& out );

	bool read_dmx ( const uint8_t* data, uint64_t size, dmx_document& out, base::text& problem );

	int32_t dmx_add_element ( dmx_document& doc, const wchar_t* type, const wchar_t* name );

	dmx_attribute& dmx_add_attribute ( dmx_document& doc, int32_t element, const wchar_t* name, dmx_kind kind, bool array );

}