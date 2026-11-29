#pragma once

#include "decompiler/java/model/model.h"
#include "decompiler/jvm/attributes/attributes.h"

namespace loader {

	class binary;

}

namespace decompiler::jvm {

	struct jvm_source {

		const loader::jvm::model* source = nullptr;
		const loader::binary* file = nullptr;
		int32_t owner = -1;
		int32_t method = -1;
		uint64_t base = 0;
		class_layout layout;

	};

	int32_t pool_text ( java::method_state& state, const jvm_source& from, uint32_t index, bool dotted );

	java::java_type class_type ( java::method_state& state, const jvm_source& from, uint32_t index );

	bool member_of ( java::method_state& state, const jvm_source& from, uint32_t index, java::member_info& out, bool method );

	uint64_t method_target ( const jvm_source& from, uint32_t index );

	int32_t constant_node ( java::method_state& state, const jvm_source& from, uint32_t index );

	java::java_type descriptor_type ( java::method_state& state, const wchar_t* text );

}
