#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "idc/tokens/tokens.h"
#include "idc/values/values.h"
#include "idc/tree/tree.h"
#include "idc/host/host.h"
#include "idc/builtins/table/table.h"
#include "idc/jit/bridge/bridge.h"

namespace idc {

	struct problem {

		bool set = false;
		int32_t line = 0;
		int32_t column = 0;
		wchar_t file [ 260 ] = { };
		wchar_t message [ 400 ] = { };

	};

	enum class flow : uint8_t {

		NEXT,
		BREAK,
		CONTINUE,
		RETURN,
		RAISE,

	};

	struct segment_row {

		uint64_t start = 0;
		uint64_t end = 0;
		value name;
		value rights;

	};

	struct xref_row {

		uint64_t address = 0;
		int64_t type = 0;

	};

	class engine {

	public:

		engine ( ) = default;

		~engine ( );

		engine ( const engine& ) = delete;

		engine& operator= ( const engine& ) = delete;

		bool load ( const wchar_t* source, const wchar_t* path, host& with );

		bool run ( host& with );

		problem error;
		int64_t step_limit = 200000000;
		int64_t steps = 0;
		int32_t max_depth = 200;
		bool stopped = false;
		bool fatal = false;

		base::list < base::list < wchar_t > > strings;
		base::list < int32_t > hash_slots;
		int32_t hashed = 0;
		base::list < base::list < wchar_t > > files;
		base::list < int32_t > included;
		base::list < token > tokens;
		base::list < node > nodes;
		base::list < int32_t > items;
		base::list < function_def > functions;
		base::list < class_def > classes;
		base::list < macro_def > macros;
		base::list < uint8_t > conditions;
		base::list < int32_t > global_names;
		base::list < value > globals;
		base::list < value > stack;
		base::list < scope_name > scope;
		int32_t frame = 0;
		int32_t function_now = -1;
		int32_t depth = 0;
		int32_t position = 0;
		int32_t loops = 0;
		int32_t this_name = -1;
		host* current = nullptr;
		value thrown;
		value returned;
		bool raising = false;
		int32_t raised_line = 0;
		int32_t raised_column = 0;
		int32_t raised_file = 0;
		base::list < uint64_t > function_starts;
		bool have_functions = false;
		base::list < segment_row > segments;
		bool have_segments = false;
		int64_t xref_kind = 0;
		base::writer reason;
		bool jit_enabled = true;
		bool jit_used = false;
		base::list < native_entry > natives;
		void* native_block = nullptr;
		size_t native_bytes = 0;

		bool compile_native ( );

		void release_native ( );

		int32_t intern ( const wchar_t* chars, int32_t length );

		int32_t store_text ( const wchar_t* chars, int32_t length );

		const wchar_t* name_of ( int32_t index ) const;

		int32_t name_length ( int32_t index ) const;

		bool same_name ( int32_t index, const wchar_t* word ) const;

		void define_macro ( const wchar_t* name, const token* body, int32_t count );

		bool lex ( const wchar_t* source, int32_t file, int32_t nesting );

		bool next_raw ( lex_cursor& cursor, token& out );

		bool lex_number ( lex_cursor& cursor, token& out );

		bool lex_quoted ( lex_cursor& cursor, token& out, wchar_t quote );

		bool lex_escape ( lex_cursor& cursor, uint32_t& out );

		bool directive ( lex_cursor& cursor, int32_t nesting );

		bool line_tokens ( lex_cursor& cursor, base::list < token >& out );

		void skip_line ( lex_cursor& cursor );

		bool emit ( lex_cursor& cursor, const token& item );

		bool expand ( const base::list < token >& input, base::list < token >& out, base::list < int32_t >& active, int32_t nesting );

		bool macro_arguments ( lex_cursor* cursor, const base::list < token >* input, int32_t& at, base::list < base::list < token > >& out );

		int32_t find_macro ( int32_t name ) const;

		bool active ( ) const;

		bool condition_value ( const base::list < token >& line, bool& out );

		int64_t condition_expression ( const base::list < token >& line, int32_t& at, int32_t level );

		bool lex_error ( const lex_cursor& cursor, const wchar_t* message );

		const token& peek ( int32_t ahead = 0 ) const;

		bool is ( symbol mark ) const;

		bool is_word ( const wchar_t* word ) const;

		bool accept ( symbol mark );

		bool accept_word ( const wchar_t* word );

		bool expect ( symbol mark, const wchar_t* what );

		bool parse_error ( const wchar_t* message );

		int32_t make ( node_kind type );

		void attach ( int32_t index, const base::list < int32_t >& children );

		bool parse_program ( );

		bool parse_function ( int32_t owner, bool method );

		bool parse_class ( );

		bool parse_extern ( );

		int32_t parse_statement ( );

		int32_t parse_block ( );

		int32_t parse_declaration ( );

		int32_t parse_expression ( );

		int32_t parse_assignment ( );

		int32_t parse_ternary ( );

		int32_t parse_binary ( int32_t level );

		int32_t parse_unary ( );

		int32_t parse_postfix ( );

		int32_t parse_primary ( );

		int32_t parse_literal ( );

		bool parse_arguments ( base::list < int32_t >& out );

		bool keyword ( int32_t name ) const;

		bool resolve ( );

		bool resolve_function ( int32_t index );

		void collect ( int32_t index );

		bool resolve_node ( int32_t index, bool callee );

		bool resolve_name ( int32_t index, bool callee );

		int32_t declare ( int32_t name );

		int32_t find_local ( int32_t name ) const;

		int32_t find_global ( int32_t name ) const;

		int32_t find_function ( int32_t name ) const;

		int32_t find_class ( int32_t name ) const;

		int32_t find_method ( int32_t owner, int32_t name ) const;

		int32_t constructor_of ( int32_t owner ) const;

		bool check_arity ( const node& at, int32_t function, int32_t count );

		bool resolve_error ( const node& at, const wchar_t* message );

		void function_label ( int32_t function, base::list < wchar_t >& out ) const;

		flow execute ( int32_t index );

		flow execute_loop ( const node& at );

		value evaluate ( int32_t index );

		value evaluate_call ( const node& at );

		value call_user ( const node& at, int32_t function, value* args, int32_t count, const value* self );

		value call_value ( const node& at, const value& callee, value* args, int32_t count );

		value construct ( const node& at, int32_t owner, value* args, int32_t count );

		bool run_constructor ( const node& at, int32_t owner, const value& self, value* args, int32_t count );

		bool evaluate_arguments ( const node& at, base::list < value >& out );

		value* slot_at ( int64_t slot );

		value* follow ( value* slot );

		value* variable ( const node& at );

		value read_variable ( const node& at );

		bool store ( int32_t target, const value& item );

		value address_of ( const node& at );

		value assignment ( const node& at );

		value step ( const node& at, bool prefix );

		value binary ( const node& at, symbol op, const value& a, const value& b );

		value unary ( const node& at, symbol op, const value& a );

		bool compare ( const node& at, symbol op, const value& a, const value& b, bool& out );

		value index_of ( const node& at, const value& target, const value& index );

		value slice_of ( const node& at, const value& target, const value* from, const value* to );

		bool slice_bounds ( int32_t length, const value* from, const value* to, int32_t& start, int32_t& end ) const;

		value member ( const node& at, const value& object, const value& key );

		bool set_member ( const node& at, const value& object, const value& key, const value& item );

		value method_call ( const node& at );

		value scoped_call ( const node& at );

		void class_name ( const value& object, base::list < wchar_t >& out ) const;

		bool fail ( const node& at, const wchar_t* message );

		bool fail_text ( const node& at, const base::list < wchar_t >& message );

		bool raise_value ( const node& at, const value& item );

		bool tick ( const node& at );

		bool call_builtin ( const node& at, int32_t entry, value* args, int32_t count, value& result );

		bool builtin_language ( builtin_call& call );

		bool builtin_output ( builtin_call& call );

		bool builtin_strings ( builtin_call& call );

		bool builtin_database ( builtin_call& call );

		bool builtin_code ( builtin_call& call );

		bool format ( builtin_call& call, int32_t first, base::list < wchar_t >& out );

		void emit_text ( const wchar_t* chars, int32_t length );

		void address_text ( uint64_t address, base::list < wchar_t >& out );

		bool need_database ( builtin_call& call );

		bool plumb ( const wchar_t* name, const value* args, int32_t count, value& result );

		bool plumb_at ( const wchar_t* name, uint64_t address, value& result );

		bool plumb_at_n ( const wchar_t* name, uint64_t address, int64_t number, value& result );

		bool plumb_strict ( builtin_call& call, const wchar_t* name, const value* args, int32_t count, value& result );

		bool load_functions ( );

		bool load_segments ( );

		int32_t segment_of ( uint64_t address );

		bool instruction_head ( uint64_t address, uint64_t& out );

		bool instruction_size ( uint64_t address, int64_t& out );

		bool data_item ( uint64_t address, uint64_t& head, int64_t& size, int64_t& type );

		bool is_instruction ( uint64_t address );

		bool falls_through ( uint64_t address );

		bool collect_refs ( uint64_t address, bool to, int32_t which, base::list < xref_row >& out );

		int64_t flags_of ( uint64_t address );

		bool operand_text ( uint64_t address, int32_t which, base::list < wchar_t >& out );

		int64_t register_number ( const value& name ) const;

	};

	const wchar_t* operator_text ( symbol mark );

	symbol compound_base ( symbol mark );

}