#include "typelib/parser/parser.h"

const typelib::keyword_spelling typelib::keyword_spellings [ ] = {
	{ "typedef", keyword::TYPEDEF_WORD }, { "extern", keyword::EXTERN_WORD }, { "static", keyword::STATIC_WORD }, { "auto", keyword::AUTO_WORD },
	{ "register", keyword::REGISTER_WORD }, { "_Thread_local", keyword::THREAD_WORD }, { "__thread", keyword::THREAD_WORD }, { "thread_local", keyword::THREAD_WORD },
	{ "inline", keyword::INLINE_WORD }, { "__inline", keyword::INLINE_WORD }, { "__inline__", keyword::INLINE_WORD }, { "__forceinline", keyword::INLINE_WORD },
	{ "_inline", keyword::INLINE_WORD }, { "_Noreturn", keyword::NORETURN_WORD }, { "constexpr", keyword::CONSTEXPR_WORD },
	{ "void", keyword::VOID_WORD }, { "char", keyword::CHAR_WORD }, { "short", keyword::SHORT_WORD }, { "int", keyword::INT_WORD }, { "long", keyword::LONG_WORD },
	{ "float", keyword::FLOAT_WORD }, { "double", keyword::DOUBLE_WORD }, { "signed", keyword::SIGNED_WORD }, { "__signed", keyword::SIGNED_WORD },
	{ "__signed__", keyword::SIGNED_WORD }, { "unsigned", keyword::UNSIGNED_WORD }, { "_Bool", keyword::BOOL_WORD }, { "bool", keyword::BOOL_WORD },
	{ "_Complex", keyword::COMPLEX_WORD }, { "__complex__", keyword::COMPLEX_WORD }, { "__complex", keyword::COMPLEX_WORD }, { "_Imaginary", keyword::COMPLEX_WORD },
	{ "__int8", keyword::INT8_WORD }, { "_int8", keyword::INT8_WORD }, { "__int16", keyword::INT16_WORD }, { "_int16", keyword::INT16_WORD },
	{ "__int32", keyword::INT32_WORD }, { "_int32", keyword::INT32_WORD }, { "__int64", keyword::INT64_WORD }, { "_int64", keyword::INT64_WORD },
	{ "__int128", keyword::INT128_WORD }, { "_Float16", keyword::HALF_WORD }, { "__fp16", keyword::HALF_WORD }, { "__bf16", keyword::HALF_WORD },
	{ "_Float32", keyword::FLOAT_WORD }, { "_Float64", keyword::DOUBLE_WORD }, { "_Float32x", keyword::DOUBLE_WORD }, { "_Float128", keyword::QUAD_WORD },
	{ "__float128", keyword::QUAD_WORD }, { "_Float64x", keyword::EXTENDED_WORD }, { "__float80", keyword::EXTENDED_WORD },
	{ "const", keyword::CONST_WORD }, { "__const", keyword::CONST_WORD }, { "__const__", keyword::CONST_WORD },
	{ "volatile", keyword::VOLATILE_WORD }, { "__volatile", keyword::VOLATILE_WORD }, { "__volatile__", keyword::VOLATILE_WORD },
	{ "restrict", keyword::RESTRICT_WORD }, { "__restrict", keyword::RESTRICT_WORD }, { "__restrict__", keyword::RESTRICT_WORD },
	{ "_Atomic", keyword::ATOMIC_WORD }, { "__ptr32", keyword::PTR32_WORD }, { "__ptr64", keyword::IGNORED_QUALIFIER }, { "__unaligned", keyword::IGNORED_QUALIFIER },
	{ "__sptr", keyword::IGNORED_QUALIFIER }, { "__uptr", keyword::IGNORED_QUALIFIER }, { "_Nonnull", keyword::IGNORED_QUALIFIER }, { "_Nullable", keyword::IGNORED_QUALIFIER },
	{ "_Null_unspecified", keyword::IGNORED_QUALIFIER }, { "_Nullable_result", keyword::IGNORED_QUALIFIER }, { "__w64", keyword::IGNORED_QUALIFIER },
	{ "struct", keyword::STRUCT_WORD }, { "union", keyword::UNION_WORD }, { "enum", keyword::ENUM_WORD }, { "class", keyword::CLASS_WORD },
	{ "__cdecl", keyword::CDECL_WORD }, { "_cdecl", keyword::CDECL_WORD }, { "__clrcall", keyword::CDECL_WORD }, { "__stdcall", keyword::STDCALL_WORD },
	{ "_stdcall", keyword::STDCALL_WORD }, { "__fastcall", keyword::FASTCALL_WORD }, { "_fastcall", keyword::FASTCALL_WORD }, { "__thiscall", keyword::THISCALL_WORD },
	{ "__vectorcall", keyword::VECTORCALL_WORD }, { "__pascal", keyword::PASCAL_WORD }, { "_pascal", keyword::PASCAL_WORD }, { "__regcall", keyword::REGCALL_WORD },
	{ "__declspec", keyword::DECLSPEC_WORD }, { "__attribute__", keyword::ATTRIBUTE_WORD }, { "__attribute", keyword::ATTRIBUTE_WORD },
	{ "__extension__", keyword::EXTENSION_WORD }, { "asm", keyword::ASM_WORD }, { "__asm__", keyword::ASM_WORD }, { "__asm", keyword::ASM_WORD }, { "_asm", keyword::ASM_WORD },
	{ "typeof", keyword::TYPEOF_WORD }, { "__typeof__", keyword::TYPEOF_WORD }, { "__typeof", keyword::TYPEOF_WORD }, { "typeof_unqual", keyword::TYPEOF_WORD },
	{ "__typeof_unqual__", keyword::TYPEOF_WORD }, { "_Alignas", keyword::ALIGNAS_WORD }, { "alignas", keyword::ALIGNAS_WORD },
	{ "_Alignof", keyword::ALIGNOF_WORD }, { "alignof", keyword::ALIGNOF_WORD }, { "__alignof", keyword::ALIGNOF_WORD }, { "__alignof__", keyword::ALIGNOF_WORD },
	{ "sizeof", keyword::SIZEOF_WORD }, { "_Static_assert", keyword::STATIC_ASSERT_WORD }, { "static_assert", keyword::STATIC_ASSERT_WORD },
	{ "__builtin_offsetof", keyword::OFFSETOF_WORD }, { "__auto_type", keyword::AUTO_TYPE_WORD }, { "_Generic", keyword::GENERIC_WORD },
	{ "namespace", keyword::NAMESPACE_WORD }, { "template", keyword::TEMPLATE_WORD }, { "typename", keyword::TYPENAME_WORD }, { "using", keyword::USING_WORD },
	{ "public", keyword::ACCESS_WORD }, { "private", keyword::ACCESS_WORD }, { "protected", keyword::ACCESS_WORD },
	{ "virtual", keyword::CPP_SPECIFIER }, { "explicit", keyword::CPP_SPECIFIER }, { "friend", keyword::CPP_SPECIFIER }, { "mutable", keyword::CPP_SPECIFIER },
	{ "consteval", keyword::CPP_SPECIFIER }, { "constinit", keyword::CPP_SPECIFIER }, { "operator", keyword::OPERATOR_WORD }, { "decltype", keyword::DECLTYPE_WORD },
	{ "noexcept", keyword::NOEXCEPT_WORD }, { "throw", keyword::THROW_WORD }
};

const int32_t typelib::keyword_spelling_count = static_cast < int32_t > ( sizeof ( keyword_spellings ) / sizeof ( keyword_spellings [ 0 ] ) );

typelib::parser::parser ( store& db_ref, report& problems_ref, base::list < token >& tokens_ref ) : db ( db_ref ), problems ( problems_ref ), tokens ( tokens_ref ) {

	int32_t kept = 0;
	int8_t current = 0;

	packs.reserve ( tokens.size ( ) );

	for ( int32_t i = 0; i < tokens.count ( ); i++ ) {

		const token item = tokens [ static_cast < size_t > ( i ) ];

		if ( item.kind == token_kind::PACK ) {

			current = static_cast < int8_t > ( item.text > 64 ? 0 : item.text );

			continue;

		}

		if ( item.kind == token_kind::END || item.kind == token_kind::PLACEMARKER )
			continue;

		tokens [ static_cast < size_t > ( kept++ ) ] = item;
		packs.push ( current );

	}

	tokens.resize ( static_cast < size_t > ( kept ) );

	for ( int32_t i = 0; i < keyword_spelling_count; i++ ) {

		uint32_t id = db.names.intern ( keyword_spellings [ i ].text );

		while ( keyword_of.count ( ) <= static_cast < int32_t > ( id ) )
			keyword_of.push ( 0 );

		keyword_of [ id ] = static_cast < uint8_t > ( keyword_spellings [ i ].word );

	}

	end_token.kind = token_kind::END;

	if ( !tokens.empty ( ) ) {

		end_token.file = tokens.back ( ).file;
		end_token.line = tokens.back ( ).line;

	}

}

const typelib::token& typelib::parser::peek ( int32_t ahead ) const {

	int32_t index = at + ahead;

	return index >= 0 && index < tokens.count ( ) ? tokens [ static_cast < size_t > ( index ) ] : end_token;

}

bool typelib::parser::at_end ( ) const {

	return at >= tokens.count ( );

}

bool typelib::parser::is ( mark value, int32_t ahead ) const {

	const token& item = peek ( ahead );

	return item.kind == token_kind::PUNCT && item.punct == value;

}

bool typelib::parser::accept ( mark value ) {

	if ( !is ( value ) )
		return false;

	at++;

	return true;

}

bool typelib::parser::expect ( mark value, const char* what ) {

	if ( accept ( value ) )
		return true;

	error ( "expected ", what );

	return false;

}

typelib::keyword typelib::parser::word ( int32_t ahead ) const {

	const token& item = peek ( ahead );

	if ( item.kind != token_kind::NAME || static_cast < int32_t > ( item.text ) >= keyword_of.count ( ) )
		return keyword::NONE;

	return static_cast < keyword > ( keyword_of [ item.text ] );

}

bool typelib::parser::plain_name ( int32_t ahead ) const {

	if ( peek ( ahead ).kind != token_kind::NAME )
		return false;

	keyword found = word ( ahead );

	return found == keyword::NONE || found >= keyword::NAMESPACE_WORD;

}

bool typelib::parser::typedef_name ( int32_t ahead ) const {

	return peek ( ahead ).kind == token_kind::NAME && word ( ahead ) == keyword::NONE && db.typedef_named ( peek ( ahead ).text ) >= 0;

}

int32_t typelib::parser::pack_here ( ) const {

	return at < packs.count ( ) ? packs [ static_cast < size_t > ( at ) ] : 0;

}

void typelib::parser::error ( const char* first, const char* second, const char* third ) {

	error_at ( peek ( ), first, second, third );

}

void typelib::parser::error_at ( const token& site, const char* first, const char* second, const char* third ) {

	if ( last_error == at )
		return;

	last_error = at;

	const char* nearby = site.kind == token_kind::END ? "end of input" : db.names.text ( site.text );
	base::list < char > text;

	for ( const char* part = first; part && *part; part++ )
		text.push ( *part );

	for ( const char* part = second; part && *part; part++ )
		text.push ( *part );

	for ( const char* part = third; part && *part; part++ )
		text.push ( *part );

	const char* tail = " (near '";

	for ( const char* part = tail; *part; part++ )
		text.push ( *part );

	for ( int32_t i = 0; nearby [ i ] && i < 40; i++ )
		text.push ( nearby [ i ] );

	text.push ( '\'' );
	text.push ( ')' );
	text.push ( 0 );
	problems.add ( site.file, site.line, text.data ( ) );

}

bool typelib::parser::type_keyword ( keyword value ) const {

	return ( value >= keyword::VOID_WORD && value <= keyword::CLASS_WORD ) || value == keyword::TYPEOF_WORD;

}

typelib::convention typelib::parser::convention_of ( keyword value ) const {

	switch ( value ) {

		case keyword::CDECL_WORD: return convention::CDECL_CONV;
		case keyword::STDCALL_WORD: return convention::STDCALL_CONV;
		case keyword::FASTCALL_WORD: return convention::FASTCALL_CONV;
		case keyword::THISCALL_WORD: return convention::THISCALL_CONV;
		case keyword::VECTORCALL_WORD: return convention::VECTORCALL_CONV;
		case keyword::PASCAL_WORD: return convention::PASCAL_CONV;
		case keyword::REGCALL_WORD: return convention::REGCALL_CONV;
		default: return convention::DEFAULT;

	}

}

int32_t typelib::parser::matching ( int32_t open ) const {

	int32_t level = 0;

	for ( int32_t i = open; i < tokens.count ( ); i++ ) {

		const token& item = tokens [ static_cast < size_t > ( i ) ];

		if ( item.kind != token_kind::PUNCT )
			continue;

		if ( item.punct == mark::OPEN_PAREN || item.punct == mark::OPEN_BRACKET || item.punct == mark::OPEN_BRACE )
			level++;
		else if ( item.punct == mark::CLOSE_PAREN || item.punct == mark::CLOSE_BRACKET || item.punct == mark::CLOSE_BRACE ) {

			level--;

			if ( level <= 0 )
				return i;

		}

	}

	return -1;

}

void typelib::parser::skip_group ( ) {

	int32_t close = matching ( at );

	at = close < 0 ? tokens.count ( ) : close + 1;

}

void typelib::parser::skip_balanced_until ( bool stop_comma ) {

	while ( !at_end ( ) ) {

		if ( is ( mark::SEMICOLON ) || is ( mark::CLOSE_BRACE ) || is ( mark::CLOSE_PAREN ) || is ( mark::CLOSE_BRACKET ) )
			return;

		if ( stop_comma && is ( mark::COMMA ) )
			return;

		if ( is ( mark::OPEN_PAREN ) || is ( mark::OPEN_BRACKET ) || is ( mark::OPEN_BRACE ) ) {

			skip_group ( );

			continue;

		}

		at++;

	}

}

void typelib::parser::recover ( ) {

	int32_t start = at;

	while ( !at_end ( ) ) {

		if ( accept ( mark::SEMICOLON ) )
			return;

		if ( is ( mark::CLOSE_BRACE ) ) {

			if ( at == start )
				at++;

			return;

		}

		if ( is ( mark::OPEN_BRACE ) || is ( mark::OPEN_PAREN ) || is ( mark::OPEN_BRACKET ) ) {

			bool body = is ( mark::OPEN_BRACE ) && at > 0 && tokens [ static_cast < size_t > ( at - 1 ) ].kind == token_kind::PUNCT && tokens [ static_cast < size_t > ( at - 1 ) ].punct == mark::CLOSE_PAREN;

			skip_group ( );

			if ( body )
				return;

			continue;

		}

		at++;

	}

}

void typelib::parser::recover_member ( ) {

	int32_t start = at;

	while ( !at_end ( ) ) {

		if ( accept ( mark::SEMICOLON ) )
			return;

		if ( is ( mark::CLOSE_BRACE ) )
			return;

		if ( is ( mark::OPEN_BRACE ) || is ( mark::OPEN_PAREN ) || is ( mark::OPEN_BRACKET ) ) {

			skip_group ( );

			continue;

		}

		at++;

	}

	if ( at == start && !at_end ( ) )
		at++;

}

void typelib::parser::run ( ) {

	while ( !at_end ( ) ) {

		int32_t before = at;

		external ( );

		if ( at == before )
			at++;

	}

}

void typelib::parser::declaration_list ( mark until ) {

	while ( !at_end ( ) && !is ( until ) ) {

		int32_t before = at;

		external ( );

		if ( at == before )
			at++;

	}

}

void typelib::parser::skip_template ( ) {

	at++;

	if ( is ( mark::LESS ) ) {

		int32_t level = 0;

		while ( !at_end ( ) ) {

			if ( is ( mark::LESS ) )
				level++;
			else if ( is ( mark::GREATER ) )
				level--;
			else if ( is ( mark::SHIFT_RIGHT ) )
				level -= 2;
			else if ( is ( mark::OPEN_PAREN ) || is ( mark::OPEN_BRACKET ) ) {

				skip_group ( );

				continue;

			}

			at++;

			if ( level <= 0 )
				break;

		}

	}

	stats.skipped++;
	recover ( );

}

void typelib::parser::static_assertion ( ) {

	const token site = peek ( );

	at++;

	if ( !accept ( mark::OPEN_PAREN ) ) {

		recover ( );

		return;

	}

	int32_t open = at - 1;
	cvalue value = constant_expression ( );
	int32_t close = matching ( open );

	at = close < 0 ? tokens.count ( ) : close + 1;
	accept ( mark::SEMICOLON );

	if ( !value.ok )
		error_at ( site, "static assertion could not be evaluated" );
	else if ( value.value == 0 )
		error_at ( site, "static assertion failed" );

}

void typelib::parser::external ( ) {

	if ( at_end ( ) )
		return;

	if ( accept ( mark::SEMICOLON ) )
		return;

	if ( is ( mark::CLOSE_BRACE ) ) {

		error ( "unexpected '}'" );
		at++;

		return;

	}

	if ( is ( mark::OPEN_BRACKET ) && is ( mark::OPEN_BRACKET, 1 ) ) {

		skip_group ( );

		return;

	}

	keyword found = word ( );

	if ( found == keyword::EXTERN_WORD && peek ( 1 ).kind == token_kind::STRING ) {

		at += 2;

		if ( accept ( mark::OPEN_BRACE ) ) {

			declaration_list ( mark::CLOSE_BRACE );
			accept ( mark::CLOSE_BRACE );

			return;

		}

		declaration ( );

		return;

	}

	switch ( found ) {

		case keyword::NAMESPACE_WORD:

			at++;

			while ( peek ( ).kind == token_kind::NAME || is ( mark::SCOPE ) )
				at++;

			if ( accept ( mark::OPEN_BRACE ) ) {

				declaration_list ( mark::CLOSE_BRACE );
				accept ( mark::CLOSE_BRACE );

			} else
				recover ( );

			return;

		case keyword::TEMPLATE_WORD:
			skip_template ( );
			return;

		case keyword::USING_WORD:
		case keyword::OPERATOR_WORD:
			stats.skipped++;
			recover ( );
			return;

		case keyword::STATIC_ASSERT_WORD:
			static_assertion ( );
			return;

		case keyword::ASM_WORD:

			at++;

			while ( word ( ) == keyword::VOLATILE_WORD )
				at++;

			if ( is ( mark::OPEN_PAREN ) || is ( mark::OPEN_BRACE ) )
				skip_group ( );

			accept ( mark::SEMICOLON );

			return;

		case keyword::ACCESS_WORD:
			at++;
			accept ( mark::COLON );
			return;

		default:
			break;

	}

	declaration ( );

}

void typelib::parser::declaration ( ) {

	spec_set spec;

	if ( !parse_specifiers ( spec, false ) || !spec.any ) {

		error ( "expected a declaration" );
		stats.skipped++;
		recover ( );

		return;

	}

	int32_t base = resolve ( spec );

	if ( accept ( mark::SEMICOLON ) ) {

		stats.declarations++;

		return;

	}

	while ( true ) {

		declared item;

		if ( !declarator ( base, item, name_rule::REQUIRED, spec.attrs.call, 0 ) ) {

			stats.skipped++;
			recover ( );

			return;

		}

		skip_trailing ( item );
		finish_declarator ( spec, item );

		int32_t stripped = db.strip ( item.type );
		bool function = stripped >= 0 && db.types [ static_cast < size_t > ( stripped ) ].kind == type_kind::FUNCTION;

		if ( spec.is_typedef )
			record_typedef ( spec, item );
		else if ( function )
			record_function ( spec, item, is ( mark::OPEN_BRACE ) );

		if ( accept ( mark::ASSIGN ) )
			skip_balanced_until ( true );

		if ( function && is ( mark::OPEN_BRACE ) ) {

			skip_group ( );
			stats.declarations++;

			return;

		}

		if ( accept ( mark::COMMA ) )
			continue;

		if ( accept ( mark::SEMICOLON ) ) {

			stats.declarations++;

			return;

		}

		error ( "expected ';' after declaration" );
		stats.skipped++;
		recover ( );

		return;

	}

}

void typelib::parser::finish_declarator ( const spec_set& spec, declared& item ) {

	int32_t mode = item.attrs.mode ? item.attrs.mode : spec.attrs.mode;

	if ( mode )
		item.type = mode_type ( item.type, mode );

}

void typelib::parser::record_typedef ( const spec_set& spec, const declared& item ) {

	if ( !item.name ) {

		error ( "typedef needs a name" );

		return;

	}

	int32_t made = db.new_typedef ( item.name, item.type );
	int32_t align = item.attrs.align > spec.attrs.align ? item.attrs.align : spec.attrs.align;
	type_entry& entry = db.types [ static_cast < size_t > ( made ) ];

	entry.required = align;
	entry.file = item.file;
	entry.line = item.line;
	db.set_typedef ( item.name, made );
	stats.typedefs++;

}

void typelib::parser::record_function ( const spec_set& spec, const declared& item, bool body ) {

	if ( !item.name )
		return;

	uint8_t flags = 0;

	if ( spec.is_inline )
		flags |= FUNCTION_INLINE;

	if ( spec.is_static )
		flags |= FUNCTION_STATIC;

	if ( body )
		flags |= FUNCTION_BODY;

	int32_t existing = db.function_named ( item.name );

	if ( existing >= 0 ) {

		function_entry& old = db.functions [ static_cast < size_t > ( existing ) ];
		int32_t before = db.strip ( old.type );

		if ( before >= 0 && ( db.types [ static_cast < size_t > ( before ) ].flags & TYPE_UNSPECIFIED ) ) {

			old.type = item.type;
			old.file = item.file;
			old.line = item.line;

		}

		old.flags |= flags;

		return;

	}

	function_entry entry;

	entry.name = item.name;
	entry.type = item.type;
	entry.file = item.file;
	entry.line = item.line;
	entry.flags = flags;
	db.functions.push ( entry );
	db.set_function ( item.name, db.functions.count ( ) - 1 );
	stats.functions++;

}
