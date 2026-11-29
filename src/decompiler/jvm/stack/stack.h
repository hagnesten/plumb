#pragma once

#include "decompiler/jvm/members/members.h"
#include "jvm/instruction/instruction.h"

namespace decompiler::jvm {

	struct jvm_sim {

		jvm_source from;
		base::list < ::jvm::instruction > code;
		base::list < int32_t > block_of;
		base::list < int32_t > first;
		base::list < int32_t > count;
		base::list < base::list < java::java_type > > entry_types;
		base::list < int32_t > stack;
		int32_t max_locals = 0;
		int32_t max_stack = 0;
		int32_t slot_base = 0;
		int32_t block = -1;
		uint64_t address = 0;
		uint64_t code_address = 0;
		uint32_t code_size = 0;

	};

	int32_t new_temp ( java::method_state& state );

	int32_t read_storage ( java::method_state& state, int32_t storage, const java::java_type& type );

	bool reads_storage ( const java::method_state& state, int32_t tree, int32_t storage );

	bool needs_spill ( const java::method_state& state, int32_t tree, bool effects, int32_t stored );

	int32_t occurrences ( const jvm_sim& sim, int32_t tree );

	int32_t spill_value ( java::method_state& state, jvm_sim& sim, int32_t tree );

	void spill_stack ( java::method_state& state, jvm_sim& sim, bool effects, int32_t stored );

	void push_value ( jvm_sim& sim, int32_t tree );

	int32_t pop_raw ( java::method_state& state, jvm_sim& sim );

	int32_t pop_value ( java::method_state& state, jvm_sim& sim );

	void add_step ( java::method_state& state, jvm_sim& sim, java::step_kind kind, int32_t target, int32_t value );

	void store_local ( java::method_state& state, jvm_sim& sim, int32_t local, java::java_type type );

	java::java_type load_type ( uint8_t code );

	java::java_type array_element ( java::method_state& state, uint8_t code, int32_t array );

	java::java_type default_type ( java::method_state& state, uint8_t code );

	int32_t default_value ( java::method_state& state, const java::java_type& type );

	void store_element ( java::method_state& state, jvm_sim& sim, uint8_t code );

	int32_t make_call ( java::method_state& state, jvm_sim& sim, const ::jvm::instruction& ins, java::member_info& member );

	void op_invoke ( java::method_state& state, jvm_sim& sim, const ::jvm::instruction& ins );

	void op_dynamic ( java::method_state& state, jvm_sim& sim, const ::jvm::instruction& ins );

	void op_dup ( java::method_state& state, jvm_sim& sim, uint8_t code );

	java::op_kind branch_op ( uint8_t code );

	int32_t make_condition ( java::method_state& state, jvm_sim& sim, uint8_t code );

	int32_t cast_node ( java::method_state& state, int32_t value, java::type_kind kind, bool widening );

	bool step_instruction ( java::method_state& state, jvm_sim& sim, const ::jvm::instruction& ins );

	void finish_block ( java::method_state& state, jvm_sim& sim, int32_t block, base::list < int32_t >& work );

	bool simulate_block ( java::method_state& state, jvm_sim& sim, int32_t block, base::list < int32_t >& work );

	bool simulate ( java::method_state& state, jvm_sim& sim );

}
