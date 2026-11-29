#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "python/tokens/tokens.h"
#include "python/tree/tree.h"

namespace python {

	op augmented_operator ( op mark );

	class parser {

	public:

		parser ( program& target, problem& report ) : code ( target ), error ( report ) { }

		bool run ( const base::list < token >& source );

	private:

		const token& peek ( int32_t ahead = 0 ) const;

		bool is_op ( op mark ) const;

		bool is_word ( int32_t name ) const;

		bool at_kind ( token_kind type ) const;

		bool accept_op ( op mark );

		bool accept_word ( int32_t name );

		bool expect_op ( op mark, const wchar_t* what );

		bool expect_word ( int32_t name, const wchar_t* what );

		bool fail ( const wchar_t* message );

		int32_t make ( node_kind type );

		int32_t make_at ( node_kind type, int32_t line, int32_t column );

		int32_t store_items ( const base::list < int32_t >& list );

		int32_t new_scope ( scope_kind type, int32_t function );

		int32_t name_target ( int32_t name, int32_t line, int32_t column );

		int32_t constant_node ( const value& item, int32_t line, int32_t column );

		bool mark_target ( int32_t index, bool deleting );

		bool statement ( base::list < int32_t >& out );

		bool simple_statements ( base::list < int32_t >& out );

		int32_t small_statement ( );

		int32_t expression_statement ( );

		int32_t block ( );

		int32_t if_statement ( );

		int32_t while_statement ( );

		int32_t for_statement ( );

		int32_t try_statement ( );

		int32_t with_statement ( );

		int32_t def_statement ( const base::list < int32_t >& decorators );

		int32_t class_statement ( const base::list < int32_t >& decorators );

		int32_t import_statement ( );

		int32_t from_statement ( );

		int32_t scope_statement ( node_kind type );

		int32_t function ( int32_t name, bool lambda, int32_t line );

		bool parameters ( base::list < param >& out, op closing, bool lambda );

		int32_t test ( );

		int32_t or_test ( );

		int32_t and_test ( );

		int32_t not_test ( );

		int32_t comparison ( );

		int32_t binary_level ( int32_t level );

		int32_t factor ( );

		int32_t power ( );

		int32_t postfix ( );

		int32_t atom ( );

		int32_t lambda_expression ( );

		int32_t star_or_test ( );

		int32_t testlist_star ( );

		int32_t testlist ( );

		int32_t target_list ( );

		int32_t yield_expression ( );

		int32_t call ( int32_t callee );

		int32_t subscript_list ( );

		int32_t subscript_item ( );

		bool comprehension_clauses ( base::list < int32_t >& fors );

		int32_t comprehension ( node_kind type, int32_t element, int32_t second, int32_t line, int32_t column );

		int32_t generator_expression ( int32_t element, int32_t line, int32_t column );

		int32_t strings ( );

		bool format_parts ( const wchar_t* text, int32_t length, bool raw, int32_t line, int32_t column, base::list < int32_t >& parts );

		int32_t format_expression ( const wchar_t* text, int32_t length, int32_t line, int32_t column );

		program& code;
		problem& error;
		const base::list < token >* tokens = nullptr;
		int32_t position = 0;
		base::list < int32_t > scope_stack;
		base::list < int32_t > function_stack;

	};

}
