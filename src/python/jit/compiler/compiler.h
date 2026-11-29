#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "python/interpreter/interpreter.h"
#include "python/jit/encoder/encoder.h"
#include "python/jit/arena/arena.h"
#include "python/jit/helpers/helpers.h"

namespace python {

	enum class operand_kind : uint8_t {

		SLOT,
		TEMP,
		CONSTANT,

	};

	struct jit_operand {

		operand_kind kind = operand_kind::TEMP;
		int32_t index = 0;

	};

	struct jit_loop {

		int32_t again = -1;
		int32_t exit = -1;

	};

	class jit_compiler {

	public:

		jit_compiler ( interpreter& target, int32_t function );

		bool build ( );

		encoder out;
		int32_t temps = 0;

	private:

		const node& at ( int32_t index ) const;

		bool local ( const node& item ) const;

		bool simple ( int32_t index ) const;

		void note_temp ( int32_t index );

		int32_t base_of ( jit_operand item, int32_t scratch, int32_t& displacement );

		void pointer ( jit_operand item, int32_t reg );

		const value& constant ( jit_operand item ) const;

		void call_helper ( const void* target );

		void check_status ( );

		void set_line ( );

		void step_check ( int32_t line );

		void safepoint ( );

		void block ( int32_t index );

		void statement ( int32_t index );

		void delegate ( int32_t index );

		void assign ( const node& item );

		void augmented ( int32_t index );

		void if_statement ( const node& item );

		void while_statement ( const node& item );

		void for_statement ( const node& item );

		void return_statement ( const node& item );

		jit_operand expression ( int32_t index, int32_t temp );

		jit_operand generic ( int32_t index, int32_t temp );

		jit_operand arithmetic ( op mark, int32_t temp, bool in_place, jit_operand left, jit_operand right );

		jit_operand negate ( int32_t index, int32_t temp );

		jit_operand call ( int32_t index, int32_t temp );

		void copy_into ( int32_t base_reg, int32_t displacement, jit_operand item, bool slot_target );

		void copy_to_temp ( int32_t temp, jit_operand item );

		void store_local ( int32_t slot, jit_operand item );

		void guard_int ( jit_operand item, int32_t slow );

		void load_number ( jit_operand item, int32_t reg );

		void write_int ( int32_t temp, int32_t slow );

		void branch ( int32_t index, int32_t target, bool when, int32_t temp );

		void truth ( jit_operand item, int32_t target, bool when );

		interpreter& owner;
		int32_t function = -1;
		jit_offsets offsets;
		base::list < jit_loop > loops;
		int32_t floor = 0;
		int32_t line = 0;
		int32_t return_label = -1;
		int32_t raise_label = -1;
		int32_t overrun_label = -1;
		bool failed = false;

	};

	class jit_backend final : public compiler_hook {

	public:

		bool compile ( interpreter& owner, int32_t function ) override;

		void release ( interpreter& owner ) override;

		int32_t compiled_count ( ) const {

			return made.count ( );

		}

	private:

		jit_arena arena;
		base::list < jit_function* > made;
		base::list < uint8_t > tried;

	};

	int32_t jit_condition_for ( op mark );

	compiler_hook* create_jit_backend ( );

	void destroy_jit_backend ( compiler_hook* hook );

}
