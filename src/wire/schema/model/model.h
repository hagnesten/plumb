#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace wire {

	enum class proto_type : int32_t {

		NONE = 0,
		DOUBLE = 1,
		FLOAT = 2,
		INT64 = 3,
		UINT64 = 4,
		INT32 = 5,
		FIXED64 = 6,
		FIXED32 = 7,
		BOOL = 8,
		STRING = 9,
		GROUP = 10,
		MESSAGE = 11,
		BYTES = 12,
		UINT32 = 13,
		ENUM = 14,
		SFIXED32 = 15,
		SFIXED64 = 16,
		SINT32 = 17,
		SINT64 = 18,

	};

	struct proto_field {

		base::text name;
		int32_t number = 0;
		int32_t label = 1;
		proto_type type = proto_type::NONE;
		base::text type_name;
		int32_t oneof = -1;
		bool packed = false;

	};

	struct proto_enum_value {

		base::text name;
		int32_t number = 0;

	};

	struct proto_enum {

		base::text name;
		base::text full;
		int32_t file = -1;
		int32_t parent = -1;
		base::list < proto_enum_value > values;

	};

	struct proto_message {

		base::text name;
		base::text full;
		int32_t file = -1;
		int32_t parent = -1;
		base::list < proto_field > fields;
		base::list < base::text > oneofs;
		bool map_entry = false;

	};

	struct proto_method {

		base::text name;
		base::text input;
		base::text output;
		bool client_streaming = false;
		bool server_streaming = false;

	};

	struct proto_service {

		base::text name;
		int32_t file = -1;
		base::list < proto_method > methods;

	};

	struct proto_file {

		base::text name;
		base::text package;
		base::text syntax;
		base::list < base::text > dependencies;
		uint64_t offset = 0;
		uint64_t size = 0;

	};

	struct proto_schema {

		base::list < proto_file > files;
		base::list < proto_message > messages;
		base::list < proto_enum > enums;
		base::list < proto_service > services;

	};

	const wchar_t* proto_type_name ( proto_type type );

	int32_t find_message ( const proto_schema& schema, const wchar_t* name );

	int32_t find_enum ( const proto_schema& schema, const wchar_t* name );

	const proto_field* message_field ( const proto_schema& schema, int32_t message, int32_t number );

}