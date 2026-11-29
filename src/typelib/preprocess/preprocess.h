#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "typelib/pool/pool.h"
#include "typelib/lexer/lexer.h"
#include "typelib/report/report.h"
#include "typelib/targets/targets.h"

namespace typelib {

	enum class builtin_macro : uint8_t {

		NONE,
		FILE_NAME,
		LINE_NUMBER,
		COUNTER,
		DATE,
		TIME,

	};

	struct macro_def {

		uint32_t name = 0;
		bool function = false;
		bool variadic = false;
		bool defined = true;
		builtin_macro builtin = builtin_macro::NONE;
		int32_t disabled = 0;
		base::list < uint32_t > params;
		base::list < token > body;

	};

	struct saved_macro {

		uint32_t name = 0;
		bool had = false;
		macro_def value;

	};

	struct source_file {

		base::text path;
		base::text folder;
		base::list < char > data;
		base::list < int32_t > splices;
		uint32_t guard = 0;
		bool once = false;
		bool entered = false;
		int32_t lines = 0;

	};

	struct include_frame {

		int32_t file = 0;
		int32_t search = -1;
		lexer scan;
		token held;
		bool has_held = false;
		int32_t conditions = 0;
		uint32_t guard_name = 0;
		int32_t guard_state = 0;
		int32_t guard_depth = 0;

	};

	struct condition_state {

		bool outer = true;
		bool active = true;
		bool taken = false;
		bool seen_else = false;
		int32_t file = 0;
		int32_t line = 0;

	};

	struct expansion_frame {

		base::list < token > tokens;
		int32_t at = 0;
		int32_t macro = -1;
		bool fence = false;

	};

	struct pack_entry {

		int32_t value = 0;
		uint32_t label = 0;

	};

	struct pp_value {

		int64_t value = 0;
		bool is_unsigned = false;

	};

	enum class directive_word : uint8_t {

		NONE,
		DEFINE,
		UNDEF,
		INCLUDE,
		INCLUDE_NEXT,
		IMPORT,
		IF,
		IFDEF,
		IFNDEF,
		ELIF,
		ELIFDEF,
		ELIFNDEF,
		ELSE,
		ENDIF,
		PRAGMA,
		ERROR_WORD,
		WARNING_WORD,
		LINE_WORD,
		IDENT,
		SCCS,
		ASSERT,
		UNASSERT,
		COUNT,

	};

	extern const char* const directive_names [ static_cast < int32_t > ( directive_word::COUNT ) ];

	class preprocessor {

	public:

		preprocessor ( pool& names_ref, report& problems_ref );

		~preprocessor ( );

		preprocessor ( const preprocessor& ) = delete;

		preprocessor& operator= ( const preprocessor& ) = delete;

		void set_target ( target_kind kind );

		void add_include ( const wchar_t* folder );

		void define ( const char* text );

		bool run_file ( const wchar_t* path, base::list < token >& out );

		bool run_text ( const char* text, int32_t length, const wchar_t* label, base::list < token >& out );

		bool is_defined ( const char* name ) const;

		int32_t files_read = 0;
		int64_t lines_read = 0;
		int64_t expansions_done = 0;

		static constexpr int32_t include_limit = 200;
		static constexpr int32_t expansion_limit = 20000;
		static constexpr int32_t argument_depth_limit = 160;
		static constexpr int64_t token_budget = 200000000;

	private:

		pool& names;
		report& problems;
		target_kind target = target_kind::WINDOWS_X64;
		bool started = false;
		bool stop_at_file_end = false;
		int32_t argument_depth = 0;
		int32_t counter = 0;
		int64_t budget = token_budget;
		int32_t pack_value = 0;
		base::list < token >* output = nullptr;
		bool budget_spent = false;
		base::list < base::text > include_dirs;
		base::list < char > extra_defines;
		base::list < source_file > files;
		base::list < int32_t > file_by_key;
		base::list < include_frame > frames;
		base::list < condition_state > conditions;
		base::list < expansion_frame* > expansions;
		base::list < expansion_frame* > spare;
		base::list < macro_def > macros;
		base::list < int32_t > macro_of;
		base::list < saved_macro > saved;
		base::list < pack_entry > packs;
		base::list < uint8_t > directive_of;
		uint32_t mark_ids [ static_cast < int32_t > ( mark::COUNT ) ] = { };
		uint32_t id_defined = 0;
		uint32_t id_va_args = 0;
		uint32_t id_va_opt = 0;
		uint32_t id_pragma_operator = 0;
		uint32_t id_ms_pragma = 0;
		uint32_t id_once = 0;
		uint32_t id_pack = 0;
		uint32_t id_push = 0;
		uint32_t id_pop = 0;
		uint32_t id_push_macro = 0;
		uint32_t id_pop_macro = 0;
		uint32_t id_has_include = 0;
		uint32_t id_has_include_next = 0;
		uint32_t id_true = 0;
		uint32_t id_false = 0;
		uint32_t id_zero = 0;
		uint32_t id_one = 0;
		base::list < uint32_t > zero_probes;

		void prepare ( );

		bool start_run ( base::list < token >& out );

		void finish_run ( );

		bool load_file ( const wchar_t* path, int32_t& index );

		int32_t add_source ( const wchar_t* path, const char* data, int32_t size );

		void enter_file ( int32_t index, int32_t search );

		void leave_file ( );

		bool pull_file ( token& out );

		bool next_raw ( token& out );

		bool peek_raw ( token& out );

		bool next_expanded ( token& out );

		void pump ( );

		void read_line ( base::list < token >& out );

		bool active ( ) const;

		void directive ( const token& hash );

		void do_define ( const base::list < token >& line );

		void do_undef ( const base::list < token >& line );

		void do_include ( const base::list < token >& line, bool next, bool once );

		void do_if ( directive_word word, const base::list < token >& line, const token& hash );

		void do_else ( directive_word word, const base::list < token >& line, const token& hash );

		void do_endif ( const token& hash );

		void do_pragma ( const base::list < token >& line, int32_t from, const token& site );

		void do_pack ( const base::list < token >& line, int32_t from );

		void do_macro_stack ( const base::list < token >& line, int32_t from, bool push );

		void guard_note ( directive_word word, const base::list < token >& line );

		bool include_name ( const base::list < token >& line, int32_t from, base::list < char >& name, bool& quoted );

		bool resolve_include ( const char* name, int32_t length, bool quoted, bool next, base::list < wchar_t >& path, int32_t& search );

		int32_t find_macro ( uint32_t id ) const;

		int32_t make_macro ( uint32_t id );

		bool known_name ( uint32_t id ) const;

		bool zero_probe ( uint32_t id ) const;

		void push_expansion ( base::list < token >& tokens, int32_t macro, bool fence );

		void pop_expansion ( );

		bool collect_arguments ( int32_t macro, base::list < base::list < token > >& args, const token& site );

		void substitute ( int32_t macro, base::list < base::list < token > >& args, base::list < token >& out, const token& site );

		void substitute_range ( int32_t macro, int32_t from, int32_t to, base::list < base::list < token > >& args, base::list < base::list < token > >& expanded, base::list < uint8_t >& done, base::list < token >& out );

		const base::list < token >& expanded_argument ( int32_t index, base::list < base::list < token > >& args, base::list < base::list < token > >& expanded, base::list < uint8_t >& done );

		void expand_list ( const base::list < token >& in, int32_t from, int32_t to, base::list < token >& out );

		void stringify ( const base::list < token >& in, token& out );

		bool paste ( const token& left, const token& right, token& out );

		bool builtin_token ( builtin_macro kind, token& out );

		bool pragma_operator ( const token& site, bool microsoft );

		bool special_operand ( const base::list < token >& line, int32_t& at, base::list < token >& out );

		void emit_pack ( const token& site );

		bool evaluate_condition ( const base::list < token >& line, int32_t from, const token& site );

		bool eval_comma ( const base::list < token >& expr, int32_t& at, pp_value& out, bool live, int32_t depth );

		bool eval_ternary ( const base::list < token >& expr, int32_t& at, pp_value& out, bool live, int32_t depth );

		bool eval_binary ( const base::list < token >& expr, int32_t& at, pp_value& out, int32_t level, bool live, int32_t depth );

		bool eval_unary ( const base::list < token >& expr, int32_t& at, pp_value& out, bool live, int32_t depth );

		void complain ( const token& site, const char* first, const char* second = nullptr, const char* third = nullptr );

	};

}
