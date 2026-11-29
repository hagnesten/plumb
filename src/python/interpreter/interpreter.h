#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "python/values/values.h"
#include "python/tokens/tokens.h"
#include "python/tree/tree.h"
#include "python/words/words.h"
#include "python/host/host.h"

namespace python {

	enum class mode : uint8_t {

		INTERPRET,
		JIT,
		AOT,

	};

	enum class flow : uint8_t {

		NEXT,
		BREAK,
		CONTINUE,
		RETURN,
		RAISE,
		YIELD,

	};

	struct frame {

		value scope;
		value function;
		table* names = nullptr;
		generator_object* generator = nullptr;
		bool resuming = false;
		value returned;
		frame* caller = nullptr;

	};

	struct arguments {

		const value* items = nullptr;
		int32_t count = 0;
		const int32_t* names = nullptr;
		const value* named = nullptr;
		int32_t named_count = 0;

	};

	struct exception_lineage {

		int32_t name;
		int32_t parent;

	};

	struct compiler_hook {

		virtual bool compile ( interpreter& owner, int32_t function ) = 0;

		virtual void release ( interpreter& owner ) = 0;

	};

	class interpreter {

	public:

		interpreter ( );

		interpreter ( const interpreter& ) = delete;

		interpreter& operator= ( const interpreter& ) = delete;

		~interpreter ( );

		bool load ( const wchar_t* source );

		bool run ( host& with );

		bool execute_text ( const wchar_t* source, host& with );

		void select_mode ( mode wanted );

		mode current_mode ( ) const {

			return chosen;

		}

		value make_str ( const wchar_t* chars, int32_t length = -1 );

		value make_list ( );

		value make_tuple ( );

		value make_dict ( );

		value make_bytes ( const uint8_t* data, int32_t size );

		value make_int ( int64_t number );

		value make_unsigned ( uint64_t number );

		void push_item ( const value& sequence, const value& item );

		bool put_item ( const value& dict, const value& key, const value& item );

		bool text_of ( const value& item, const wchar_t*& chars, int32_t& length ) const;

		bool integer_of ( const value& item, int64_t& out ) const;

		bool fail ( const wchar_t* message );

		bool raise_error ( int32_t exception, const wchar_t* message );

		bool call_value ( const value& callee, const arguments& given, value& out );

		flow run_function_body ( frame& at, int32_t function );

		problem error;
		int64_t step_limit = 200000000;
		int64_t steps = 0;
		int32_t depth_limit = 1000;
		int32_t compile_threshold = 2;
		compiler_hook* compiler = nullptr;
		heap memory;
		program code;

	private:

		friend struct compiled_access;

		bool start ( );

		void install_builtins ( );

		value make_class ( int32_t name, const value& base, int32_t native, bool exception );

		value builtin_value ( int32_t name );

		value new_exception ( int32_t exception, const value& message );

		bool raise_value ( const value& thrown );

		bool raise_text ( int32_t exception, const wchar_t* first, const wchar_t* second = nullptr, const wchar_t* third = nullptr );

		bool type_error ( const wchar_t* first, const wchar_t* second = nullptr, const wchar_t* third = nullptr );

		bool raised_is ( int32_t exception ) const;

		bool operand_error ( op mark, const value& a, const value& b, bool comparison );

		bool update_pairs ( table& map, const base::list < value >& pairs );

		void report ( );

		void maybe_collect ( );

		flow execute ( int32_t index );

		flow run_block ( int32_t index );

		flow execute_for ( const node& at );

		flow execute_while ( const node& at );

		flow execute_if ( const node& at );

		flow execute_try ( const node& at );

		flow execute_with ( const node& at );

		flow execute_class ( const node& at );

		flow execute_import ( const node& at );

		flow execute_yield ( const node& at );

		flow execute_yield_from ( const node& at );

		void push_position ( int32_t position );

		int32_t pop_position ( );

		void push_saved ( const value& item );

		value pop_saved ( );

		bool resuming ( ) const;

		bool store ( int32_t target, const value& item );

		bool store_name ( const node& at, const value& item );

		bool delete_target ( int32_t target );

		bool unpack ( const node& at, const value& item );

		bool evaluate ( int32_t index, value& out );

		bool load_name ( const node& at, value& out );

		bool evaluate_call ( const node& at, value& out );

		bool collect_arguments ( const node& at, base::list < value >& items, base::list < int32_t >& names, base::list < value >& named );

		bool evaluate_display ( const node& at, value& out );

		bool evaluate_dict ( const node& at, value& out );

		bool evaluate_compare ( const node& at, value& out );

		bool compare_one ( op mark, const value& left, const value& right, bool& holds );

		bool evaluate_comprehension ( const node& at, value& out );

		bool comprehension_loop ( const node& at, int32_t clause, const value& result, const value& source );

		bool evaluate_format ( const node& at, value& out );

		bool evaluate_slice ( const node& at, value& out );

		bool make_function ( int32_t function, value& out );

		bool call_function ( const value& callee, const arguments& given, value& out );

		bool bind_arguments ( const function_def& def, function_object* function, const arguments& given, scope_object* scope );

		bool call_with_self ( const value& function, const value& self, const arguments& given, value& out );

		bool instantiate ( const value& owner, const arguments& given, value& out );

		int32_t resume ( generator_object* generator, const value& sent, value& item );

		bool lookup_class ( const value& owner, const value& name, value& out ) const;

		bool lookup_word ( const value& owner, int32_t name, value& out ) const;

		bool bind_found ( const value& found, const value& self, const value& owner, value& out );

		bool get_attribute ( const value& self, int32_t name, value& out );

		bool find_attribute ( const value& self, int32_t name, value& out, bool& found );

		bool set_attribute ( const value& self, int32_t name, const value& item );

		bool delete_attribute ( const value& self, int32_t name );

		bool call_attribute ( const value& self, int32_t name, const arguments& given, value& out );

		bool dunder ( const value& self, int32_t name, const arguments& given, value& out, bool& found );

		bool dunder_one ( const value& self, int32_t name, const value& other, value& out, bool& found );

		value class_of ( const value& item );

		bool is_subclass ( const value& owner, const value& base_class ) const;

		bool is_instance ( const value& item, const value& owner );

		bool truthy ( const value& item, bool& out );

		bool equal ( const value& a, const value& b, bool& out );

		bool compare ( op mark, const value& a, const value& b, bool& out );

		bool binary ( op mark, const value& a, const value& b, value& out );

		bool inplace ( op mark, const value& a, const value& b, value& out );

		bool unary ( op mark, const value& a, value& out );

		bool arithmetic ( op mark, const value& a, const value& b, value& out, bool& handled );

		bool big_arithmetic ( op mark, const value& a, const value& b, value& out );

		bool float_arithmetic ( op mark, double x, double y, value& out );

		bool contains ( const value& container, const value& item, bool& out );

		bool hash_of ( const value& item, uint64_t& out );

		bool iterate ( const value& source, value& out );

		int32_t step ( const value& iterator, value& item );

		bool materialize ( const value& source, base::list < value >& out );

		bool get_item ( const value& self, const value& key, value& out );

		bool set_item ( const value& self, const value& key, const value& item );

		bool delete_item ( const value& self, const value& key );

		bool slice_bounds ( const value& slice, int64_t length, int64_t& start, int64_t& stop, int64_t& stride, int64_t& count );

		bool length_of ( const value& item, int64_t& out );

		bool index_of ( const value& item, int64_t& out );

		bool sequence_index ( const value& key, int64_t length, int64_t& out );

		value big_value ( big& number );

		bool to_big ( const value& item, big& out ) const;

		bool to_float ( const value& item, double& out );

		bool is_integer ( const value& item ) const;

		bool is_number ( const value& item ) const;

		bool table_find ( const table& map, const value& key, uint64_t hash, int32_t& index );

		bool table_get ( const table& map, const value& key, value& out, bool& found );

		bool table_set ( table& map, const value& key, const value& item );

		bool table_remove ( table& map, const value& key, bool& found, value& removed );

		void table_insert_new ( table& map, uint64_t hash, const value& key, const value& item );

		void table_rebuild ( table& map );

		bool table_has ( const table& map, const value& key, bool& found );

		bool stringify ( const value& item, base::list < wchar_t >& out, bool quoted );

		bool format_value ( const value& item, const wchar_t* spec, int32_t length, base::list < wchar_t >& out );

		bool format_number ( const value& item, const wchar_t* spec, int32_t length, base::list < wchar_t >& out );

		bool percent_format ( const value& pattern, const value& given, value& out );

		bool format_method ( const value& pattern, const arguments& given, value& out );

		value text_value ( const base::list < wchar_t >& chars );

		const wchar_t* type_name ( const value& item );

		bool call_builtin ( const builtin_object* builtin, const arguments& given, value& out );

		bool call_function_word ( int32_t name, const arguments& given, value& out );

		bool construct_native ( int32_t native, const arguments& given, value& out );

		bool sort_items ( base::list < value >& items, const value& key, bool reverse );

		bool extreme ( const arguments& given, bool maximum, value& out );

		bool has_native_method ( const value& self, int32_t name );

		bool call_native_method ( int32_t name, const value& self, const arguments& given, value& out );

		bool str_method ( int32_t name, const value& self, const arguments& given, value& out );

		bool list_method ( int32_t name, const value& self, const arguments& given, value& out );

		bool dict_method ( int32_t name, const value& self, const arguments& given, value& out );

		bool set_method ( int32_t name, const value& self, const arguments& given, value& out );

		bool bytes_method ( int32_t name, const value& self, const arguments& given, value& out );

		bool number_method ( int32_t name, const value& self, const arguments& given, value& out );

		bool import_module ( int32_t name, value& out );

		bool call_host ( const builtin_object* builtin, const arguments& given, value& out );

		bool call_math ( const builtin_object* builtin, const arguments& given, value& out );

		bool module_attribute ( module_object* module, int32_t name, value& out, bool& found );

		bool expect_count ( const arguments& given, int32_t low, int32_t high, const wchar_t* name );

		const value* keyword ( const arguments& given, int32_t name ) const;

		bool no_keywords ( const arguments& given, const wchar_t* name );

		bool write_output ( const base::list < wchar_t >& text );

		host* current = nullptr;
		mode chosen = mode::INTERPRET;
		frame* top = nullptr;
		frame module_frame;
		value raised;
		int32_t raised_line = 0;
		int32_t line = 0;
		int32_t depth = 0;
		int32_t format_depth = 0;
		bool loaded = false;
		bool installed = false;
		bool owns_compiler = false;
		base::list < value > globals;
		base::list < value > builtins;
		base::list < value > natives;
		base::list < value > handling;
		base::list < value > modules;
		int64_t collect_threshold = 20000;

	};

}
