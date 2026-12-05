#pragma once

#include "wire/decode/tree/tree.h"
#include "wire/schema/model/model.h"

namespace wire {

	bool proto_valid ( const uint8_t* data, int32_t size, int32_t& fields, int32_t& highest );

	void proto_scalar ( const proto_schema* schema, const proto_field* field, int32_t kind, uint64_t value, base::writer& out );

	int32_t decode_protobuf_into ( const uint8_t* data, int32_t size, int32_t offset, int32_t depth, const proto_schema* schema, int32_t message, decoded& out );

	bool decode_protobuf ( const uint8_t* data, int32_t size, const proto_schema* schema, int32_t message, decoded& out );

	int32_t match_message ( const proto_schema& schema, const uint8_t* data, int32_t size );

}