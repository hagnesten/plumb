#pragma once

#include "wire/schema/model/model.h"
#include "base/writer/writer.h"

namespace wire {

	void short_type ( const proto_schema& schema, int32_t file, const wchar_t* type_name, base::writer& out );

	void write_field ( const proto_schema& schema, int32_t file, const proto_field& field, bool proto3, int32_t indent, base::text& out );

	void write_enum ( const proto_schema& schema, int32_t index, int32_t indent, base::text& out );

	void write_message ( const proto_schema& schema, int32_t index, bool proto3, int32_t indent, base::text& out );

	void write_proto ( const proto_schema& schema, int32_t file, base::text& out );

}