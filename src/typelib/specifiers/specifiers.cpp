#include "typelib/specifiers/specifiers.h"
#include "typelib/layout/layout.h"

const char* const typelib::sal_prefixes [ ] = {
	"__drv_", "_IRQL_", "__in", "__out", "__inout", "__deref", "__ecount", "__bcount", "__xcount", "__success", "__checkReturn",
	"__nullterminated", "__nullnullterminated", "__reserved", "__callback", "__format_string", "__field_", "__opt", "__control_entrypoint",
	"__data_entrypoint", "__analysis_", "__typefix", "__override", "__allocator", "__bound", "__range", "__post", "__pre", "__valid",
	"__notvalid", "__possibly_notnullterminated", "__declspec_"
};

const int32_t typelib::sal_prefix_count = static_cast < int32_t > ( sizeof ( sal_prefixes ) / sizeof ( sal_prefixes [ 0 ] ) );

bool typelib::sal_like ( const char* text, int32_t length, bool msvc ) {

	if ( length < 3 )
		return false;

	if ( text [ 0 ] == '_' && text [ 1 ] >= 'A' && text [ 1 ] <= 'Z' && text [ length - 1 ] == '_' )
		return true;

	if ( !msvc )
		return false;

	for ( int32_t i = 0; i < sal_prefix_count; i++ ) {

		const char* prefix = sal_prefixes [ i ];
		int32_t k = 0;

		while ( prefix [ k ] && k < length && prefix [ k ] == text [ k ] )
			k++;

		if ( !prefix [ k ] )
			return true;

	}

	return false;

}

bool typelib::attribute_named ( const char* text, int32_t length, const char* wanted ) {

	int32_t from = 0;
	int32_t to = length;

	if ( length > 4 && text [ 0 ] == '_' && text [ 1 ] == '_' && text [ length - 1 ] == '_' && text [ length - 2 ] == '_' ) {

		from = 2;
		to = length - 2;

	}

	int32_t k = 0;

	for ( int32_t i = from; i < to; i++, k++ ) {

		if ( !wanted [ k ] || wanted [ k ] != text [ i ] )
			return false;

	}

	return !wanted [ k ];

}

int32_t typelib::mode_bytes ( const char* text, int32_t length, int32_t pointer_size ) {

	if ( attribute_named ( text, length, "QI" ) || attribute_named ( text, length, "byte" ) )
		return 1;

	if ( attribute_named ( text, length, "HI" ) )
		return 2;

	if ( attribute_named ( text, length, "SI" ) || attribute_named ( text, length, "SF" ) )
		return 4;

	if ( attribute_named ( text, length, "DI" ) || attribute_named ( text, length, "DF" ) || attribute_named ( text, length, "word" ) || attribute_named ( text, length, "unwind_word" ) )
		return 8;

	if ( attribute_named ( text, length, "TI" ) || attribute_named ( text, length, "TF" ) || attribute_named ( text, length, "XF" ) )
		return 16;

	if ( attribute_named ( text, length, "pointer" ) )
		return pointer_size;

	return 0;

}

int32_t typelib::parser::mode_type ( int32_t base, int32_t bytes ) {

	int32_t stripped = db.strip ( base );

	if ( stripped < 0 )
		return base;

	const type_entry& entry = db.types [ static_cast < size_t > ( stripped ) ];

	if ( entry.kind == type_kind::BUILTIN && basic_floating ( entry.primitive ) ) {

		if ( bytes == 4 )
			return db.builtin ( basic::SINGLE_FLOAT );

		if ( bytes == 8 )
			return db.builtin ( basic::DOUBLE_FLOAT );

		if ( bytes == 16 )
			return db.builtin ( basic::QUAD_FLOAT );

		return base;

	}

	if ( !db.is_integer ( base ) )
		return base;

	bool wide = db.is_unsigned ( base );

	switch ( bytes ) {

		case 1: return db.builtin ( wide ? basic::UNSIGNED_CHAR : basic::SIGNED_CHAR );
		case 2: return db.builtin ( wide ? basic::UNSIGNED_SHORT : basic::SHORT_INT );
		case 4: return db.builtin ( wide ? basic::UNSIGNED_INT : basic::PLAIN_INT );
		case 8: return db.builtin ( db.info.long_size == 8 ? ( wide ? basic::UNSIGNED_LONG : basic::LONG_INT ) : ( wide ? basic::UNSIGNED_LONG_LONG : basic::LONG_LONG ) );
		case 16: return db.builtin ( wide ? basic::UNSIGNED_INT128 : basic::INT128 );
		default: return base;

	}

}

bool typelib::parser::parse_attribute ( attribute_set& attrs ) {

	at++;

	if ( !is ( mark::OPEN_PAREN ) )
		return true;

	int32_t outer = at;
	int32_t close = matching ( outer );

	if ( close < 0 ) {

		at = tokens.count ( );

		return false;

	}

	int32_t from = outer + 1;
	int32_t to = close;

	if ( from < to && is ( mark::OPEN_PAREN, from - at ) ) {

		int32_t inner = matching ( from );

		if ( inner > from && inner < close ) {

			to = inner;
			from++;

		}

	}

	int32_t i = from;

	while ( i < to ) {

		const token& item = tokens [ static_cast < size_t > ( i ) ];

		if ( item.kind != token_kind::NAME ) {

			i++;

			continue;

		}

		const char* text = db.names.text ( item.text );
		int32_t length = db.names.length ( item.text );
		int32_t args = -1;
		int32_t args_end = -1;

		if ( i + 1 < to && tokens [ static_cast < size_t > ( i + 1 ) ].kind == token_kind::PUNCT && tokens [ static_cast < size_t > ( i + 1 ) ].punct == mark::OPEN_PAREN ) {

			args = i + 1;
			args_end = matching ( args );

			if ( args_end < 0 || args_end > to )
				args_end = to;

		}

		auto argument = [ & ] ( int32_t fallback ) {

			if ( args < 0 )
				return fallback;

			int32_t saved = at;

			at = args + 1;

			cvalue value = constant_expression ( );

			at = saved;

			return value.ok && value.value > 0 && value.value <= 65536 ? static_cast < int32_t > ( value.value ) : fallback;

		};

		if ( attribute_named ( text, length, "packed" ) )
			attrs.packed = true;
		else if ( attribute_named ( text, length, "aligned" ) ) {

			int32_t value = argument ( db.info.max_align );

			if ( value > attrs.align )
				attrs.align = value;

		} else if ( attribute_named ( text, length, "mode" ) && args >= 0 && args + 1 < args_end ) {

			const token& kind = tokens [ static_cast < size_t > ( args + 1 ) ];

			attrs.mode = mode_bytes ( db.names.text ( kind.text ), db.names.length ( kind.text ), db.info.pointer_size );

		} else if ( attribute_named ( text, length, "vector_size" ) )
			attrs.vector = argument ( 0 );
		else if ( attribute_named ( text, length, "stdcall" ) )
			attrs.call = convention::STDCALL_CONV;
		else if ( attribute_named ( text, length, "cdecl" ) )
			attrs.call = convention::CDECL_CONV;
		else if ( attribute_named ( text, length, "fastcall" ) )
			attrs.call = convention::FASTCALL_CONV;
		else if ( attribute_named ( text, length, "thiscall" ) )
			attrs.call = convention::THISCALL_CONV;
		else if ( attribute_named ( text, length, "vectorcall" ) )
			attrs.call = convention::VECTORCALL_CONV;
		else if ( attribute_named ( text, length, "ms_abi" ) )
			attrs.call = convention::MS_ABI_CONV;
		else if ( attribute_named ( text, length, "sysv_abi" ) )
			attrs.call = convention::SYSV_ABI_CONV;

		i = args_end >= 0 ? args_end + 1 : i + 1;

	}

	at = close + 1;

	return true;

}

bool typelib::parser::parse_declspec ( attribute_set& attrs ) {

	at++;

	if ( !is ( mark::OPEN_PAREN ) )
		return true;

	int32_t open = at;
	int32_t close = matching ( open );

	if ( close < 0 ) {

		at = tokens.count ( );

		return false;

	}

	for ( int32_t i = open + 1; i < close; ) {

		const token& item = tokens [ static_cast < size_t > ( i ) ];
		int32_t args = -1;
		int32_t end = -1;

		if ( i + 1 < close && tokens [ static_cast < size_t > ( i + 1 ) ].kind == token_kind::PUNCT && tokens [ static_cast < size_t > ( i + 1 ) ].punct == mark::OPEN_PAREN ) {

			args = i + 1;
			end = matching ( args );

			if ( end < 0 || end > close )
				end = close;

		}

		if ( item.kind == token_kind::NAME && db.names.is ( item.text, "align" ) && args >= 0 ) {

			int32_t saved = at;

			at = args + 1;

			cvalue value = constant_expression ( );

			at = saved;

			if ( value.ok && value.value > attrs.align && value.value <= 8192 )
				attrs.align = static_cast < int32_t > ( value.value );

		}

		i = end >= 0 ? end + 1 : i + 1;

	}

	at = close + 1;

	return true;

}

void typelib::parser::parse_alignas ( attribute_set& attrs ) {

	at++;

	if ( !is ( mark::OPEN_PAREN ) )
		return;

	int32_t open = at;
	int32_t close = matching ( open );
	int64_t value = 0;

	at++;

	if ( type_name_start ( 0 ) )
		value = db.align_of ( type_name ( ) );
	else {

		cvalue found = constant_expression ( );

		if ( found.ok )
			value = found.value;

	}

	at = close < 0 ? tokens.count ( ) : close + 1;

	if ( value > attrs.align && value <= 8192 )
		attrs.align = static_cast < int32_t > ( value );

}

bool typelib::parser::skip_junk ( attribute_set& attrs, convention& call, bool allow_sal ) {

	bool any = false;

	while ( !at_end ( ) ) {

		keyword found = word ( );

		if ( found == keyword::ATTRIBUTE_WORD ) {

			parse_attribute ( attrs );

			if ( attrs.call != convention::DEFAULT )
				call = attrs.call;

			any = true;

			continue;

		}

		if ( found == keyword::DECLSPEC_WORD ) {

			parse_declspec ( attrs );
			any = true;

			continue;

		}

		convention named = convention_of ( found );

		if ( named != convention::DEFAULT ) {

			call = named;
			at++;
			any = true;

			continue;

		}

		if ( found == keyword::EXTENSION_WORD || found == keyword::IGNORED_QUALIFIER ) {

			at++;
			any = true;

			continue;

		}

		if ( is ( mark::OPEN_BRACKET ) && is ( mark::OPEN_BRACKET, 1 ) ) {

			skip_group ( );
			any = true;

			continue;

		}

		const token& item = peek ( );

		if ( allow_sal && found == keyword::NONE && item.kind == token_kind::NAME && db.typedef_named ( item.text ) < 0 && sal_like ( db.names.text ( item.text ), db.names.length ( item.text ), db.info.msvc ) ) {

			int32_t after = 1;

			if ( is ( mark::OPEN_PAREN, 1 ) ) {

				int32_t close = matching ( at + 1 );

				after = close < 0 ? tokens.count ( ) - at : close - at + 1;

			}

			const token& next = peek ( after );

			if ( next.kind == token_kind::NAME || is ( mark::STAR, after ) || is ( mark::OPEN_PAREN, after ) || is ( mark::AMPERSAND, after ) ) {

				at += after;
				any = true;

				continue;

			}

		}

		break;

	}

	return any;

}

void typelib::parser::skip_trailing ( declared& item ) {

	int32_t stripped = db.strip ( item.type );
	bool function = stripped >= 0 && db.types [ static_cast < size_t > ( stripped ) ].kind == type_kind::FUNCTION;

	while ( !at_end ( ) ) {

		keyword found = word ( );

		if ( found == keyword::ATTRIBUTE_WORD ) {

			parse_attribute ( item.attrs );

			continue;

		}

		if ( found == keyword::DECLSPEC_WORD ) {

			parse_declspec ( item.attrs );

			continue;

		}

		if ( found == keyword::ASM_WORD ) {

			at++;

			while ( word ( ) == keyword::VOLATILE_WORD )
				at++;

			if ( is ( mark::OPEN_PAREN ) )
				skip_group ( );

			continue;

		}

		if ( found == keyword::NOEXCEPT_WORD || found == keyword::THROW_WORD ) {

			at++;

			if ( is ( mark::OPEN_PAREN ) )
				skip_group ( );

			continue;

		}

		if ( found == keyword::IGNORED_QUALIFIER || found == keyword::EXTENSION_WORD ) {

			at++;

			continue;

		}

		if ( function && ( found == keyword::CONST_WORD || found == keyword::VOLATILE_WORD ) ) {

			at++;

			continue;

		}

		if ( is ( mark::OPEN_BRACKET ) && is ( mark::OPEN_BRACKET, 1 ) ) {

			skip_group ( );

			continue;

		}

		if ( found == keyword::NONE && peek ( ).kind == token_kind::NAME && ( db.names.is ( peek ( ).text, "override" ) || db.names.is ( peek ( ).text, "final" ) ) ) {

			at++;

			continue;

		}

		break;

	}

}

bool typelib::parser::parse_specifiers ( spec_set& spec, bool member ) {

	while ( !at_end ( ) ) {

		if ( is ( mark::OPEN_BRACKET ) && is ( mark::OPEN_BRACKET, 1 ) ) {

			skip_group ( );

			continue;

		}

		const token& item = peek ( );

		if ( item.kind != token_kind::NAME )
			break;

		keyword found = word ( );
		bool type_word = false;
		bool stop = false;

		switch ( found ) {

			case keyword::TYPEDEF_WORD:
				spec.is_typedef = true;
				break;

			case keyword::EXTERN_WORD:

				spec.is_extern = true;

				if ( peek ( 1 ).kind == token_kind::STRING )
					at++;

				break;

			case keyword::STATIC_WORD:
				spec.is_static = true;
				break;

			case keyword::INLINE_WORD:
				spec.is_inline = true;
				break;

			case keyword::AUTO_WORD:
			case keyword::REGISTER_WORD:
			case keyword::THREAD_WORD:
			case keyword::NORETURN_WORD:
			case keyword::CONSTEXPR_WORD:
			case keyword::CPP_SPECIFIER:
			case keyword::TYPENAME_WORD:
			case keyword::EXTENSION_WORD:
			case keyword::IGNORED_QUALIFIER:
			case keyword::PTR32_WORD:
				break;

			case keyword::VOID_WORD:
				spec.is_void = true;
				type_word = true;
				break;

			case keyword::CHAR_WORD:
				spec.is_char = true;
				type_word = true;
				break;

			case keyword::SHORT_WORD:
				spec.is_short = true;
				type_word = true;
				break;

			case keyword::INT_WORD:
				spec.is_int = true;
				type_word = true;
				break;

			case keyword::LONG_WORD:
				spec.longs++;
				type_word = true;
				break;

			case keyword::FLOAT_WORD:
				spec.is_float = true;
				type_word = true;
				break;

			case keyword::DOUBLE_WORD:
				spec.is_double = true;
				type_word = true;
				break;

			case keyword::SIGNED_WORD:
				spec.is_signed = true;
				type_word = true;
				break;

			case keyword::UNSIGNED_WORD:
				spec.is_unsigned = true;
				type_word = true;
				break;

			case keyword::BOOL_WORD:
				spec.is_bool = true;
				type_word = true;
				break;

			case keyword::COMPLEX_WORD:
				spec.is_complex = true;
				type_word = true;
				break;

			case keyword::INT8_WORD:
				spec.ms_int = 8;
				type_word = true;
				break;

			case keyword::INT16_WORD:
				spec.ms_int = 16;
				type_word = true;
				break;

			case keyword::INT32_WORD:
				spec.ms_int = 32;
				type_word = true;
				break;

			case keyword::INT64_WORD:
				spec.ms_int = 64;
				type_word = true;
				break;

			case keyword::INT128_WORD:
				spec.is_int128 = true;
				type_word = true;
				break;

			case keyword::HALF_WORD:
				spec.is_half = true;
				type_word = true;
				break;

			case keyword::QUAD_WORD:
				spec.is_quad = true;
				type_word = true;
				break;

			case keyword::EXTENDED_WORD:
				spec.is_extended = true;
				type_word = true;
				break;

			case keyword::CONST_WORD:
				spec.quals |= QUAL_CONST;
				break;

			case keyword::VOLATILE_WORD:
				spec.quals |= QUAL_VOLATILE;
				break;

			case keyword::RESTRICT_WORD:
				spec.quals |= QUAL_RESTRICT;
				break;

			case keyword::ATOMIC_WORD:

				if ( is ( mark::OPEN_PAREN, 1 ) ) {

					at += 2;
					spec.type = type_name ( );
					accept ( mark::CLOSE_PAREN );
					spec.basic_seen = true;
					spec.any = true;

					continue;

				}

				spec.quals |= QUAL_ATOMIC;
				break;

			case keyword::CDECL_WORD:
			case keyword::STDCALL_WORD:
			case keyword::FASTCALL_WORD:
			case keyword::THISCALL_WORD:
			case keyword::VECTORCALL_WORD:
			case keyword::PASCAL_WORD:
			case keyword::REGCALL_WORD:
				spec.attrs.call = convention_of ( found );
				break;

			case keyword::DECLSPEC_WORD:
				parse_declspec ( spec.attrs );
				spec.any = true;
				continue;

			case keyword::ATTRIBUTE_WORD:
				parse_attribute ( spec.attrs );
				spec.any = true;
				continue;

			case keyword::ALIGNAS_WORD:
				parse_alignas ( spec.attrs );
				spec.any = true;
				continue;

			case keyword::STRUCT_WORD:
			case keyword::CLASS_WORD:
			case keyword::UNION_WORD:

				if ( spec.basic_seen ) {

					stop = true;

					break;

				}

				spec.type = record_specifier ( found == keyword::UNION_WORD ? type_kind::UNIFIED : type_kind::STRUCTURE );
				spec.basic_seen = true;
				spec.any = true;
				continue;

			case keyword::ENUM_WORD:

				if ( spec.basic_seen ) {

					stop = true;

					break;

				}

				spec.type = enum_specifier ( );
				spec.basic_seen = true;
				spec.any = true;
				continue;

			case keyword::TYPEOF_WORD:
				spec.type = typeof_specifier ( );
				spec.basic_seen = true;
				spec.any = true;
				continue;

			case keyword::DECLTYPE_WORD:

				at++;

				if ( is ( mark::OPEN_PAREN ) )
					skip_group ( );

				spec.type = db.builtin ( basic::PLAIN_INT );
				spec.basic_seen = true;
				spec.any = true;
				continue;

			case keyword::AUTO_TYPE_WORD:
				spec.is_int = true;
				type_word = true;
				break;

			case keyword::NONE: {

				const char* text = db.names.text ( item.text );
				int32_t length = db.names.length ( item.text );
				int32_t named = db.typedef_named ( item.text );

				if ( !spec.basic_seen && spec.type < 0 && named >= 0 ) {

					spec.type = named;
					spec.basic_seen = true;
					spec.any = true;
					at++;

					while ( is ( mark::SCOPE ) && peek ( 1 ).kind == token_kind::NAME ) {

						at++;

						int32_t inner = db.typedef_named ( peek ( ).text );

						if ( inner >= 0 )
							spec.type = inner;

						at++;

					}

					continue;

				}

				if ( !spec.basic_seen && named < 0 && sal_like ( text, length, db.info.msvc ) ) {

					attribute_set unused;
					convention call = spec.attrs.call;

					if ( skip_junk ( unused, call, true ) )
						continue;

				}

				keyword after = word ( 1 );
				bool before_type = typedef_name ( 1 ) || type_keyword ( after ) || after == keyword::CONST_WORD || after == keyword::VOLATILE_WORD || after == keyword::EXTERN_WORD || after == keyword::STATIC_WORD || after == keyword::INLINE_WORD || convention_of ( after ) != convention::DEFAULT || after == keyword::DECLSPEC_WORD || after == keyword::ATTRIBUTE_WORD;

				if ( !spec.basic_seen && spec.type < 0 && named < 0 && before_type ) {

					error ( "ignoring unknown word ", text );
					at++;

					continue;

				}

				if ( !spec.basic_seen && spec.type < 0 && named < 0 && !member && ( peek ( 1 ).kind == token_kind::NAME || is ( mark::STAR, 1 ) ) ) {

					error ( "unknown type name ", text );
					spec.type = db.builtin ( basic::PLAIN_INT );
					spec.basic_seen = true;
					spec.any = true;
					at++;

					continue;

				}

				if ( !spec.basic_seen && spec.type < 0 && named < 0 && member && peek ( 1 ).kind == token_kind::NAME && word ( 1 ) == keyword::NONE ) {

					error ( "unknown type name ", text );
					spec.type = db.builtin ( basic::PLAIN_INT );
					spec.basic_seen = true;
					spec.any = true;
					at++;

					continue;

				}

				stop = true;
				break;

			}

			default:
				stop = true;
				break;

		}

		if ( stop )
			break;

		if ( type_word )
			spec.basic_seen = true;

		spec.any = true;
		at++;

	}

	return spec.any;

}

int32_t typelib::parser::resolve ( spec_set& spec ) {

	int32_t base = -1;

	if ( spec.type >= 0 )
		base = spec.type;
	else {

		basic kind = basic::PLAIN_INT;
		bool wide = spec.is_unsigned;

		if ( spec.is_void )
			kind = basic::NOTHING;
		else if ( spec.is_bool )
			kind = basic::BOOLEAN;
		else if ( spec.is_char || spec.ms_int == 8 )
			kind = wide ? basic::UNSIGNED_CHAR : ( spec.is_signed ? basic::SIGNED_CHAR : basic::PLAIN_CHAR );
		else if ( spec.is_short || spec.ms_int == 16 )
			kind = wide ? basic::UNSIGNED_SHORT : basic::SHORT_INT;
		else if ( spec.ms_int == 32 )
			kind = wide ? basic::UNSIGNED_INT : basic::PLAIN_INT;
		else if ( spec.ms_int == 64 )
			kind = wide ? basic::UNSIGNED_LONG_LONG : basic::LONG_LONG;
		else if ( spec.is_int128 )
			kind = wide ? basic::UNSIGNED_INT128 : basic::INT128;
		else if ( spec.is_half )
			kind = basic::HALF_FLOAT;
		else if ( spec.is_quad )
			kind = basic::QUAD_FLOAT;
		else if ( spec.is_extended )
			kind = basic::LONG_DOUBLE;
		else if ( spec.is_float )
			kind = spec.is_complex ? basic::COMPLEX_FLOAT : basic::SINGLE_FLOAT;
		else if ( spec.is_double )
			kind = spec.longs ? ( spec.is_complex ? basic::COMPLEX_LONG_DOUBLE : basic::LONG_DOUBLE ) : ( spec.is_complex ? basic::COMPLEX_DOUBLE : basic::DOUBLE_FLOAT );
		else if ( spec.longs >= 2 )
			kind = wide ? basic::UNSIGNED_LONG_LONG : basic::LONG_LONG;
		else if ( spec.longs == 1 )
			kind = wide ? basic::UNSIGNED_LONG : basic::LONG_INT;
		else if ( spec.is_complex )
			kind = basic::COMPLEX_DOUBLE;
		else
			kind = wide ? basic::UNSIGNED_INT : basic::PLAIN_INT;

		base = db.builtin ( kind );

	}

	if ( spec.attrs.mode ) {

		base = mode_type ( base, spec.attrs.mode );
		spec.attrs.mode = 0;

	}

	if ( spec.attrs.vector > 0 ) {

		int64_t element = db.size_of ( base );

		if ( element > 0 ) {

			int32_t vector = db.new_typedef ( 0, db.array_of ( base, spec.attrs.vector / element ) );

			db.types [ static_cast < size_t > ( vector ) ].required = spec.attrs.vector;
			base = vector;

		}

		spec.attrs.vector = 0;

	}

	return db.qualified ( base, spec.quals );

}

int32_t typelib::parser::typeof_specifier ( ) {

	at++;

	if ( !is ( mark::OPEN_PAREN ) )
		return db.builtin ( basic::PLAIN_INT );

	int32_t open = at;
	int32_t close = matching ( open );
	int32_t found = -1;

	at++;

	if ( type_name_start ( 0 ) )
		found = type_name ( );
	else {

		cvalue value = expr_comma ( );

		found = value.type;

	}

	at = close < 0 ? tokens.count ( ) : close + 1;

	return found >= 0 ? found : db.builtin ( basic::PLAIN_INT );

}

int32_t typelib::parser::record_specifier ( type_kind kind ) {

	const token site = peek ( );
	attribute_set attrs;
	convention ignored = convention::DEFAULT;

	at++;
	skip_junk ( attrs, ignored, false );

	uint32_t name = 0;

	if ( plain_name ( ) ) {

		name = peek ( ).text;
		at++;

		while ( is ( mark::SCOPE ) && peek ( 1 ).kind == token_kind::NAME ) {

			name = peek ( 1 ).text;
			at += 2;

		}

	}

	skip_junk ( attrs, ignored, false );

	if ( name && ( db.names.is ( peek ( ).text, "final" ) ) && peek ( ).kind == token_kind::NAME )
		at++;

	if ( is ( mark::COLON ) && name ) {

		while ( !at_end ( ) && !is ( mark::OPEN_BRACE ) && !is ( mark::SEMICOLON ) )
			at++;

	}

	if ( !is ( mark::OPEN_BRACE ) ) {

		if ( !name ) {

			error ( "expected a struct name or body" );

			return db.builtin ( basic::PLAIN_INT );

		}

		int32_t existing = db.tag ( name );

		if ( existing >= 0 )
			return existing;

		int32_t made = db.new_record ( kind, name );

		db.types [ static_cast < size_t > ( made ) ].file = site.file;
		db.types [ static_cast < size_t > ( made ) ].line = site.line;
		db.set_tag ( name, made );

		return made;

	}

	int32_t pack = pack_here ( );
	int32_t record = name ? db.tag ( name ) : -1;

	if ( record < 0 || ( db.types [ static_cast < size_t > ( record ) ].flags & TYPE_COMPLETE ) || ( db.types [ static_cast < size_t > ( record ) ].kind != type_kind::STRUCTURE && db.types [ static_cast < size_t > ( record ) ].kind != type_kind::UNIFIED ) ) {

		record = db.new_record ( kind, name );

		if ( name )
			db.set_tag ( name, record );

	} else
		db.types [ static_cast < size_t > ( record ) ].kind = kind;

	db.types [ static_cast < size_t > ( record ) ].file = site.file;
	db.types [ static_cast < size_t > ( record ) ].line = site.line;

	if ( depth >= depth_limit ) {

		error ( "structure nested too deeply" );
		skip_group ( );

		return record;

	}

	depth++;
	at++;

	base::list < field_entry > members;

	member_declarations ( record, members );
	depth--;

	if ( !accept ( mark::CLOSE_BRACE ) )
		error ( "expected '}' at the end of a structure" );

	skip_junk ( attrs, ignored, false );

	type_entry& entry = db.types [ static_cast < size_t > ( record ) ];

	entry.first = db.fields.count ( );
	entry.count = members.count ( );
	entry.pack = static_cast < int16_t > ( pack );
	entry.flags |= TYPE_COMPLETE;

	if ( attrs.packed )
		entry.flags |= TYPE_PACKED;

	if ( attrs.align > entry.required )
		entry.required = attrs.align;

	for ( const field_entry& item : members )
		db.fields.push ( item );

	layout_record ( db, record );
	stats.records++;

	return record;

}

void typelib::parser::member_declarations ( int32_t record, base::list < field_entry >& members ) {

	while ( !at_end ( ) && !is ( mark::CLOSE_BRACE ) ) {

		int32_t before = at;

		if ( accept ( mark::SEMICOLON ) )
			continue;

		keyword found = word ( );

		if ( found == keyword::STATIC_ASSERT_WORD ) {

			static_assertion ( );

			continue;

		}

		if ( found == keyword::ACCESS_WORD ) {

			at++;
			accept ( mark::COLON );

			continue;

		}

		if ( found == keyword::TEMPLATE_WORD ) {

			skip_template ( );

			continue;

		}

		if ( found == keyword::USING_WORD || found == keyword::OPERATOR_WORD || is ( mark::TILDE ) ) {

			recover_member ( );

			continue;

		}

		spec_set spec;

		if ( !parse_specifiers ( spec, true ) || !spec.any ) {

			error ( "expected a member declaration" );
			recover_member ( );

			if ( at == before )
				at++;

			continue;

		}

		int32_t base = resolve ( spec );

		if ( spec.is_static ) {

			recover_member ( );

			continue;

		}

		if ( accept ( mark::SEMICOLON ) ) {

			int32_t stripped = db.strip ( base );

			bool embedded = stripped >= 0 && db.is_record ( stripped ) && ( db.types [ static_cast < size_t > ( stripped ) ].name == 0 || ( db.info.msvc && db.complete ( stripped ) ) );

			if ( !spec.is_typedef && embedded ) {

				field_entry item;

				item.type = base;
				item.align = spec.attrs.align;
				members.push ( item );

			}

			continue;

		}

		while ( true ) {

			declared item;
			field_entry field;

			if ( is ( mark::COLON ) )
				item.type = base;
			else if ( !declarator ( base, item, name_rule::OPTIONAL, spec.attrs.call, 0 ) ) {

				recover_member ( );

				break;

			}

			int32_t stripped = db.strip ( item.type );
			bool method = stripped >= 0 && db.types [ static_cast < size_t > ( stripped ) ].kind == type_kind::FUNCTION;

			if ( accept ( mark::COLON ) ) {

				const token site = peek ( );
				cvalue width = constant_expression ( );

				if ( !width.ok || width.value < 0 || width.value > 128 ) {

					error_at ( site, "bad bit-field width" );
					width.value = 1;

				}

				field.flags |= FIELD_BITFIELD;
				field.width = static_cast < int32_t > ( width.value );

			}

			skip_trailing ( item );
			finish_declarator ( spec, item );

			if ( accept ( mark::ASSIGN ) )
				skip_balanced_until ( true );

			if ( spec.is_typedef )
				record_typedef ( spec, item );
			else if ( method ) {

				if ( is ( mark::OPEN_BRACE ) ) {

					skip_group ( );

					break;

				}

			} else {

				field.name = item.name;
				field.type = item.type;
				field.align = item.attrs.align > spec.attrs.align ? item.attrs.align : spec.attrs.align;

				if ( item.attrs.packed || spec.attrs.packed )
					field.flags |= FIELD_PACKED;

				int32_t shape = db.strip ( field.type );
				bool flexible = shape >= 0 && db.types [ static_cast < size_t > ( shape ) ].kind == type_kind::ARRAY && db.types [ static_cast < size_t > ( shape ) ].length <= 0;

				if ( !flexible && !db.complete ( field.type ) )
					error ( "field '", db.names.text ( field.name ), "' has an incomplete type" );

				members.push ( field );

			}

			if ( accept ( mark::COMMA ) )
				continue;

			if ( accept ( mark::SEMICOLON ) )
				break;

			if ( is ( mark::CLOSE_BRACE ) )
				break;

			error ( "expected ';' after a member" );
			recover_member ( );

			break;

		}

		if ( at == before )
			at++;

	}

}

int32_t typelib::parser::enum_specifier ( ) {

	const token site = peek ( );
	attribute_set attrs;
	convention ignored = convention::DEFAULT;

	at++;

	if ( word ( ) == keyword::CLASS_WORD || word ( ) == keyword::STRUCT_WORD )
		at++;

	skip_junk ( attrs, ignored, false );

	uint32_t name = 0;

	if ( plain_name ( ) ) {

		name = peek ( ).text;
		at++;

	}

	skip_junk ( attrs, ignored, false );

	int32_t fixed = -1;

	if ( accept ( mark::COLON ) ) {

		spec_set inner;

		parse_specifiers ( inner, false );
		fixed = resolve ( inner );

	}

	auto apply_fixed = [ & ] ( int32_t made ) {

		if ( fixed < 0 )
			return;

		type_entry& entry = db.types [ static_cast < size_t > ( made ) ];

		entry.target = fixed;
		entry.flags |= TYPE_FIXED_ENUM;
		entry.size = db.size_of ( fixed );
		entry.align = db.align_of ( fixed );

	};

	if ( !is ( mark::OPEN_BRACE ) ) {

		if ( !name ) {

			error ( "expected an enum name or body" );

			return db.builtin ( basic::PLAIN_INT );

		}

		int32_t existing = db.tag ( name );

		if ( existing >= 0 )
			return existing;

		int32_t made = db.new_enum ( name );

		db.types [ static_cast < size_t > ( made ) ].flags |= TYPE_COMPLETE;
		db.types [ static_cast < size_t > ( made ) ].file = site.file;
		db.types [ static_cast < size_t > ( made ) ].line = site.line;
		apply_fixed ( made );
		db.set_tag ( name, made );

		return made;

	}

	int32_t made = name ? db.tag ( name ) : -1;

	if ( made < 0 || db.types [ static_cast < size_t > ( made ) ].kind != type_kind::ENUMERATED || db.types [ static_cast < size_t > ( made ) ].count > 0 ) {

		made = db.new_enum ( name );

		if ( name )
			db.set_tag ( name, made );

	}

	apply_fixed ( made );
	at++;

	int32_t first = db.constants.count ( );
	int64_t next = 0;
	int64_t low = 0;
	int64_t high = 0;
	bool any = false;

	while ( !at_end ( ) && !is ( mark::CLOSE_BRACE ) ) {

		if ( peek ( ).kind != token_kind::NAME ) {

			error ( "expected an enumerator" );

			while ( !at_end ( ) && !is ( mark::COMMA ) && !is ( mark::CLOSE_BRACE ) ) {

				if ( is ( mark::OPEN_PAREN ) || is ( mark::OPEN_BRACKET ) || is ( mark::OPEN_BRACE ) )
					skip_group ( );
				else
					at++;

			}

			if ( accept ( mark::COMMA ) )
				continue;

			break;

		}

		uint32_t constant_name = peek ( ).text;

		at++;

		attribute_set unused;

		skip_junk ( unused, ignored, false );

		if ( accept ( mark::ASSIGN ) ) {

			const token where = peek ( );
			cvalue value = constant_expression ( );

			if ( value.ok )
				next = value.value;
			else
				error_at ( where, "enumerator value for '", db.names.text ( constant_name ), "' is not a constant" );

		}

		constant_entry entry;

		entry.name = constant_name;
		entry.value = next;
		entry.owner = made;
		db.constants.push ( entry );
		db.set_constant ( constant_name, db.constants.count ( ) - 1 );

		if ( !any || next < low )
			low = next;

		if ( !any || next > high )
			high = next;

		any = true;
		next++;

		if ( !accept ( mark::COMMA ) )
			break;

	}

	if ( !accept ( mark::CLOSE_BRACE ) )
		error ( "expected '}' at the end of an enum" );

	skip_junk ( attrs, ignored, false );

	type_entry& entry = db.types [ static_cast < size_t > ( made ) ];

	entry.first = first;
	entry.count = db.constants.count ( ) - first;
	entry.file = site.file;
	entry.line = site.line;
	layout_enum ( db, made, low, high, attrs.packed );
	stats.enums++;

	return made;

}
