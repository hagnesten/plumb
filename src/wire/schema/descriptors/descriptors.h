#pragma once

#include "wire/schema/model/model.h"

namespace wire {

	int32_t parse_file_descriptor ( const uint8_t* data, int32_t size, proto_schema& schema );

	bool parse_message_descriptor ( const uint8_t* data, int32_t size, const wchar_t* scope, int32_t parent, int32_t file, proto_schema& schema );

	bool parse_field_descriptor ( const uint8_t* data, int32_t size, proto_field& out );

	bool parse_enum_descriptor ( const uint8_t* data, int32_t size, const wchar_t* scope, int32_t parent, int32_t file, proto_schema& schema );

	bool parse_service_descriptor ( const uint8_t* data, int32_t size, int32_t file, proto_schema& schema );

	bool looks_like_proto_name ( const uint8_t* data, int32_t length );

	int32_t find_descriptors ( const uint8_t* image, uint64_t size, proto_schema& schema );

}