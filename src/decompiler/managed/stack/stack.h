#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	struct stack_frame {

		base::list < int32_t > values;
		base::list < il_step > steps;
		base::list < int32_t > absorbed;
		exit_kind exit = exit_kind::NONE;
		int32_t condition = -1;
		int32_t value = -1;
		int32_t taken = -1;
		int32_t fall = -1;
		base::list < int32_t > cases;
		uint64_t exit_address = 0;
		int32_t home = -1;

	};

	bool simulate ( method_state& state );

	void raw_predecessors ( method_state& state, base::list < int32_t >& counts );

	bool run_block ( method_state& state, int32_t block, stack_frame& frame, const base::list < int32_t >& counts, int32_t depth );

	bool fold_arm ( method_state& state, int32_t arm, const base::list < int32_t >& entry, int32_t keep, int32_t home, const base::list < int32_t >& counts, int32_t depth, int32_t& value, int32_t& join, base::list < int32_t >& absorbed );

	bool join_owned ( const method_state& state, const stack_frame& frame, int32_t join );

	bool try_fold ( method_state& state, stack_frame& frame, const base::list < int32_t >& counts, int32_t depth );

	void run_instruction ( method_state& state, const cil::instruction& ins, stack_frame& frame );

	int32_t pop_value ( method_state& state, stack_frame& frame );

	void push_value ( stack_frame& frame, int32_t value );

	void emit_step ( method_state& state, stack_frame& frame, step_kind kind, int32_t target, int32_t value, uint64_t address );

	void materialize ( method_state& state, stack_frame& frame, int32_t value, uint64_t address );

	int32_t new_temp ( method_state& state, const sig_type& type );

	void spill_stack ( method_state& state, stack_frame& frame, int32_t successor, uint64_t address );

	int32_t make_store_target ( method_state& state, node_kind kind, int64_t index );

}
