#pragma once

#include "decompiler/jvm/stack/stack.h"

namespace decompiler::jvm {

	bool source_of ( const loader::jvm::model& source, const loader::binary& file, int32_t method, jvm_source& out );

	void prepare_header ( java::method_state& state, const jvm_source& from );

	bool decode_code ( java::method_state& state, jvm_sim& sim );

	void build_blocks ( java::method_state& state, jvm_sim& sim );

	void read_handlers ( java::method_state& state, jvm_sim& sim );

	void read_locals ( java::method_state& state, jvm_sim& sim );

	void read_parameters ( java::method_state& state, const jvm_source& from );

	bool prepare_method ( java::method_state& state, const loader::jvm::model& source, const loader::binary& file, int32_t method );

	bool build_method ( java::method_state& state, const loader::jvm::model& source, const loader::binary& file, int32_t method );

}
