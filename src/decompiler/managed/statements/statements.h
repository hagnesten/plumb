#pragma once

#include "decompiler/managed/printer/printer.h"

namespace decompiler::managed {

	struct declaration_plan {

		base::list < uint8_t > seen [ 4 ];
		base::list < int32_t > top;
		base::list < uint8_t > inline_at;

	};

	void plan_declarations ( method_state& state, declaration_plan& plan );

	void plan_list ( const method_state& state, declaration_plan& plan, int32_t list, bool root );

	void plan_statement ( const method_state& state, declaration_plan& plan, int32_t statement, bool root );

	void plan_node ( const method_state& state, declaration_plan& plan, int32_t node );

	bool plan_target ( const method_state& state, declaration_plan& plan, int32_t node, int32_t statement, bool allow );

	uint8_t* seen_flag ( declaration_plan& plan, const il_node& item );

	sig_type variable_type ( const method_state& state, const il_node& item );

	bool declared_capture ( const method_state& state, const il_node& item );

	void print_body ( method_state& state, text_sink& sink );

	void print_list ( const method_state& state, text_sink& sink, const declaration_plan& plan, int32_t list );

	void print_statement ( const method_state& state, text_sink& sink, const declaration_plan& plan, int32_t statement, bool last );

	void print_step ( const method_state& state, text_sink& sink, const declaration_plan& plan, int32_t statement, bool terminate );

	void print_store ( const method_state& state, text_sink& sink, const declaration_plan& plan, int32_t statement );

	void print_if ( const method_state& state, text_sink& sink, const declaration_plan& plan, int32_t statement, bool chained );

	void print_block ( const method_state& state, text_sink& sink, const declaration_plan& plan, int32_t list, uint64_t address );

	void print_label ( const method_state& state, text_sink& sink, int32_t block );

	void print_catch ( const method_state& state, text_sink& sink, const declaration_plan& plan, const cs_catch& part );

}
