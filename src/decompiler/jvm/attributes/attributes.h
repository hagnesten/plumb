#pragma once

#include "loader/jvm/classfile/classfile.h"
#include "base/writer/writer.h"

namespace decompiler::jvm {

	struct class_layout {

		bool ok = false;
		base::list < uint64_t > fields;
		base::list < uint64_t > methods;
		uint64_t attributes = 0;
		uint64_t end = 0;

	};

	struct bootstrap_info {

		uint16_t method = 0;
		base::list < uint16_t > args;

	};

	uint64_t pool_end ( const loader::jvm::model& source, int32_t owner );

	bool skip_table ( const loader::jvm::model& source, uint64_t& at, uint64_t end );

	bool read_layout ( const loader::jvm::model& source, int32_t owner, class_layout& out );

	bool find_attribute ( const loader::jvm::model& source, int32_t owner, uint64_t at, uint64_t end, const char* name, uint64_t& body, uint32_t& length );

	uint64_t code_attributes ( const loader::jvm::model& source, int32_t method );

	bool read_bootstrap ( const loader::jvm::model& source, int32_t owner, const class_layout& layout, uint32_t index, bootstrap_info& out );

	void utf8_text ( const loader::jvm::model& source, int32_t owner, uint32_t index, base::writer& out );

	void class_text ( const loader::jvm::model& source, int32_t owner, uint32_t index, base::writer& out );

	int32_t method_index ( const loader::jvm::model& source, int32_t owner, int32_t method );

}
