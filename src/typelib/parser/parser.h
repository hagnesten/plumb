#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "typelib/lexer/lexer.h"
#include "typelib/store/store.h"
#include "typelib/report/report.h"
#include "typelib/numbers/numbers.h"

namespace typelib {

	enum class keyword : uint8_t {

		NONE,
		TYPEDEF_WORD,
		EXTERN_WORD,
		STATIC_WORD,
		AUTO_WORD,
		REGISTER_WORD,
		THREAD_WORD,
		INLINE_WORD,
		NORETURN_WORD,
		CONSTEXPR_WORD,
		VOID_WORD,
		CHAR_WORD,
		SHORT_WORD,
		INT_WORD,
		LONG_WORD,
		FLOAT_WORD,
		DOUBLE_WORD,
		SIGNED_WORD,
		UNSIGNED_WORD,
		BOOL_WORD,
		COMPLEX_WORD,
		INT8_WORD,
		INT16_WORD,
		INT32_WORD,
		INT64_WORD,
		INT128_WORD,
		HALF_WORD,
		QUAD_WORD,
		EXTENDED_WORD,
		CONST_WORD,
		VOLATILE_WORD,
		RESTRICT_WORD,
		ATOMIC_WORD,
		PTR32_WORD,
		IGNORED_QUALIFIER,
		STRUCT_WORD,
		UNION_WORD,
		ENUM_WORD,
		CLASS_WORD,
		CDECL_WORD,
		STDCALL_WORD,
		FASTCALL_WORD,
		THISCALL_WORD,
		VECTORCALL_WORD,
		PASCAL_WORD,
		REGCALL_WORD,
		DECLSPEC_WORD,
		ATTRIBUTE_WORD,
		EXTENSION_WORD,
		ASM_WORD,
		TYPEOF_WORD,
		ALIGNAS_WORD,
		ALIGNOF_WORD,
		SIZEOF_WORD,
		STATIC_ASSERT_WORD,
		OFFSETOF_WORD,
		AUTO_TYPE_WORD,
		GENERIC_WORD,
		NAMESPACE_WORD,
		TEMPLATE_WORD,
		TYPENAME_WORD,
		USING_WORD,
		ACCESS_WORD,
		CPP_SPECIFIER,
		OPERATOR_WORD,
		DECLTYPE_WORD,
		NOEXCEPT_WORD,
		THROW_WORD,
		COUNT,

	};

	struct keyword_spelling {

		const char* text;
		keyword word;

	};

	extern const keyword_spelling keyword_spellings [ ];

	extern const int32_t keyword_spelling_count;

	enum class name_rule : uint8_t {

		REQUIRED,
		OPTIONAL,
		FORBIDDEN,

	};

	struct attribute_set {

		int32_t align = 0;
		bool packed = false;
		int32_t mode = 0;
		convention call = convention::DEFAULT;
		int32_t vector = 0;

	};

	struct spec_set {

		int32_t type = -1;
		int32_t longs = 0;
		bool is_short = false;
		bool is_signed = false;
		bool is_unsigned = false;
		bool is_char = false;
		bool is_int = false;
		bool is_void = false;
		bool is_float = false;
		bool is_double = false;
		bool is_bool = false;
		bool is_complex = false;
		bool is_half = false;
		bool is_quad = false;
		bool is_extended = false;
		int32_t ms_int = 0;
		bool is_int128 = false;
		uint8_t quals = 0;
		bool is_typedef = false;
		bool is_extern = false;
		bool is_static = false;
		bool is_inline = false;
		bool any = false;
		bool basic_seen = false;
		attribute_set attrs;

	};

	struct declared {

		uint32_t name = 0;
		int32_t type = -1;
		int32_t file = 0;
		int32_t line = 0;
		attribute_set attrs;

	};

	struct suffix_op {

		bool function = false;
		int64_t length = 0;
		uint16_t flags = 0;
		convention call = convention::DEFAULT;
		base::list < param_entry > params;

	};

	struct cvalue {

		int64_t value = 0;
		bool is_unsigned = false;
		bool ok = false;
		bool lvalue = false;
		int32_t type = -1;

	};

	struct parse_counts {

		int32_t declarations = 0;
		int32_t functions = 0;
		int32_t typedefs = 0;
		int32_t records = 0;
		int32_t enums = 0;
		int32_t skipped = 0;

	};

	bool sal_like ( const char* text, int32_t length, bool msvc );

	class parser {

	public:

		parser ( store& db_ref, report& problems_ref, base::list < token >& tokens_ref );

		void run ( );

		parse_counts stats;

		static constexpr int32_t depth_limit = 160;

	private:

		store& db;
		report& problems;
		base::list < token >& tokens;
		base::list < int8_t > packs;
		base::list < uint8_t > keyword_of;
		token end_token;
		int32_t at = 0;
		int32_t depth = 0;
		int32_t last_error = -1;

		const token& peek ( int32_t ahead = 0 ) const;

		bool at_end ( ) const;

		bool is ( mark value, int32_t ahead = 0 ) const;

		bool accept ( mark value );

		bool expect ( mark value, const char* what );

		keyword word ( int32_t ahead = 0 ) const;

		bool plain_name ( int32_t ahead = 0 ) const;

		bool typedef_name ( int32_t ahead = 0 ) const;

		int32_t pack_here ( ) const;

		void error ( const char* first, const char* second = nullptr, const char* third = nullptr );

		void error_at ( const token& site, const char* first, const char* second = nullptr, const char* third = nullptr );

		int32_t matching ( int32_t open ) const;

		void skip_group ( );

		void skip_balanced_until ( bool stop_comma );

		void recover ( );

		void recover_member ( );

		void external ( );

		void declaration_list ( mark until );

		void declaration ( );

		void skip_template ( );

		void static_assertion ( );

		void finish_declarator ( const spec_set& spec, declared& item );

		void record_typedef ( const spec_set& spec, const declared& item );

		void record_function ( const spec_set& spec, const declared& item, bool body );

		bool parse_specifiers ( spec_set& spec, bool member );

		int32_t resolve ( spec_set& spec );

		int32_t mode_type ( int32_t base, int32_t bytes );

		bool parse_attribute ( attribute_set& attrs );

		bool parse_declspec ( attribute_set& attrs );

		void parse_alignas ( attribute_set& attrs );

		bool skip_junk ( attribute_set& attrs, convention& call, bool allow_sal );

		void skip_trailing ( declared& item );

		int32_t record_specifier ( type_kind kind );

		void member_declarations ( int32_t record, base::list < field_entry >& members );

		int32_t enum_specifier ( );

		int32_t typeof_specifier ( );

		bool declarator ( int32_t base, declared& out, name_rule rule, convention call, int32_t level );

		bool nested_follows ( name_rule rule ) const;

		convention inner_convention ( int32_t from, int32_t to ) const;

		int32_t suffixes ( int32_t base, convention call );

		bool parameter_list ( suffix_op& op );

		int32_t type_name ( );

		bool type_name_start ( int32_t ahead ) const;

		cvalue constant_expression ( );

		cvalue expr_comma ( );

		cvalue expr_conditional ( );

		cvalue expr_binary ( int32_t level );

		cvalue expr_cast ( );

		cvalue expr_unary ( );

		cvalue expr_postfix ( cvalue value );

		cvalue expr_primary ( );

		cvalue convert ( cvalue value, int32_t type );

		cvalue integer_value ( int64_t value, bool is_unsigned, int32_t type );

		cvalue size_value ( int32_t type, const token& site );

		cvalue member_access ( cvalue value, bool arrow );

		cvalue offset_of ( );

		int32_t arithmetic_type ( const cvalue& left, const cvalue& right );

		int32_t size_type ( );

		int32_t literal_type ( const literal_value& number, bool decimal );

		bool type_keyword ( keyword value ) const;

		convention convention_of ( keyword value ) const;

	};

}
