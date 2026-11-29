#pragma once

#include "decompiler/dalvik/context/context.h"
#include "dalvik/instruction/instruction.h"

namespace decompiler::dalvik {

	struct dex_sim {

		dex_source from;
		base::list < ::dalvik::instruction > code;
		base::list < int32_t > first;
		base::list < int32_t > count;
		base::list < int32_t > block_of;
		base::list < int32_t > pending;
		uint64_t code_address = 0;
		uint32_t units = 0;
		int32_t block = -1;
		uint64_t address = 0;

	};

	int32_t reg_of ( const ::dalvik::instruction& ins, int32_t index );

	void call_registers ( const ::dalvik::instruction& ins, base::list < int32_t >& out );

	int32_t read_reg ( java::method_state& state, int32_t reg, java::java_type type );

	void emit ( java::method_state& state, dex_sim& sim, java::step_kind kind, int32_t target, int32_t value );

	void store_reg ( java::method_state& state, dex_sim& sim, int32_t reg, int32_t value );

	int32_t raw_constant ( java::method_state& state, int64_t value, bool wide );

	int32_t binary_value ( java::method_state& state, java::op_kind op, int32_t a, int32_t b, java::type_kind kind );

	java::op_kind arithmetic ( int32_t index );

	int32_t invoke_node ( java::method_state& state, dex_sim& sim, const ::dalvik::instruction& ins, int32_t& receiver_reg, bool& constructor );

	int32_t lift_invoke ( java::method_state& state, dex_sim& sim, int32_t index );

	int32_t array_payload ( java::method_state& state, dex_sim& sim, const ::dalvik::instruction& ins );

	bool switch_payload ( java::method_state& state, dex_sim& sim, const ::dalvik::instruction& ins, java::block& item );

	int32_t lift_instruction ( java::method_state& state, dex_sim& sim, int32_t index );

}
