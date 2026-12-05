#pragma once

#include "decompiler/jvm/stack/stack.h"

namespace decompiler::jvm {

	struct handle_info {

		uint8_t kind = 0;
		uint32_t member = 0;
		bool ok = false;

	};

	handle_info read_handle ( const jvm_source& from, uint32_t index );

	bool class_is ( const jvm_source& from, uint32_t member, const char* name );

	bool member_named ( const jvm_source& from, uint32_t member, const char* owner, const char* name );

	bool null_check_idiom ( const jvm_sim& sim, int32_t at, int32_t end );

	int32_t concat_node ( java::method_state& state, jvm_sim& sim, const bootstrap_info& boot, const base::list < int32_t >& args, bool constants );

	int32_t lambda_node ( java::method_state& state, jvm_sim& sim, const bootstrap_info& boot, const base::list < int32_t >& args, const java::java_type& type );

	int32_t dynamic_call ( java::method_state& state, jvm_sim& sim, uint32_t index );

}