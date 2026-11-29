#include "typelib/declarators/declarators.h"

bool typelib::pointer_mark ( const token& item ) {

	return item.kind == token_kind::PUNCT && ( item.punct == mark::STAR || item.punct == mark::AMPERSAND || item.punct == mark::AND_AND || item.punct == mark::CARET );

}

bool typelib::parser::nested_follows ( name_rule rule ) const {

	if ( rule == name_rule::REQUIRED )
		return true;

	const token& next = peek ( 1 );

	if ( next.kind == token_kind::PUNCT )
		return pointer_mark ( next ) || next.punct == mark::OPEN_PAREN || next.punct == mark::OPEN_BRACKET;

	if ( next.kind != token_kind::NAME )
		return false;

	keyword found = word ( 1 );

	if ( convention_of ( found ) != convention::DEFAULT || found == keyword::ATTRIBUTE_WORD || found == keyword::DECLSPEC_WORD )
		return true;

	if ( found != keyword::NONE && found < keyword::NAMESPACE_WORD )
		return false;

	if ( db.typedef_named ( next.text ) >= 0 )
		return false;

	return rule == name_rule::OPTIONAL;

}

typelib::convention typelib::parser::inner_convention ( int32_t from, int32_t to ) const {

	int32_t level = 0;

	for ( int32_t i = from; i < to && i < tokens.count ( ); i++ ) {

		const token& item = tokens [ static_cast < size_t > ( i ) ];

		if ( item.kind == token_kind::PUNCT ) {

			if ( item.punct == mark::OPEN_PAREN || item.punct == mark::OPEN_BRACKET )
				level++;
			else if ( item.punct == mark::CLOSE_PAREN || item.punct == mark::CLOSE_BRACKET )
				level--;

			continue;

		}

		if ( level || item.kind != token_kind::NAME || static_cast < int32_t > ( item.text ) >= keyword_of.count ( ) )
			continue;

		convention found = convention_of ( static_cast < keyword > ( keyword_of [ item.text ] ) );

		if ( found != convention::DEFAULT )
			return found;

	}

	return convention::DEFAULT;

}

bool typelib::parser::declarator ( int32_t base, declared& out, name_rule rule, convention call, int32_t level ) {

	if ( level > depth_limit ) {

		error ( "declarator nested too deeply" );

		return false;

	}

	if ( !out.line ) {

		out.file = peek ( ).file;
		out.line = peek ( ).line;

	}

	skip_junk ( out.attrs, call, true );

	while ( pointer_mark ( peek ( ) ) ) {

		at++;
		base = db.pointer_to ( base );

		uint8_t quals = 0;

		while ( !at_end ( ) ) {

			keyword found = word ( );

			if ( found == keyword::CONST_WORD )
				quals |= QUAL_CONST;
			else if ( found == keyword::VOLATILE_WORD )
				quals |= QUAL_VOLATILE;
			else if ( found == keyword::RESTRICT_WORD )
				quals |= QUAL_RESTRICT;
			else if ( found == keyword::ATOMIC_WORD )
				quals |= QUAL_ATOMIC;
			else if ( found == keyword::PTR32_WORD )
				quals |= QUAL_PTR32;
			else if ( found != keyword::IGNORED_QUALIFIER ) {

				if ( skip_junk ( out.attrs, call, true ) )
					continue;

				break;

			}

			at++;

		}

		base = db.qualified ( base, quals );

	}

	skip_junk ( out.attrs, call, true );

	if ( is ( mark::OPEN_PAREN ) && nested_follows ( rule ) ) {

		int32_t open = at;
		int32_t close = matching ( open );

		if ( close < 0 ) {

			error ( "unbalanced parentheses in a declarator" );
			at = tokens.count ( );

			return false;

		}

		convention inner = inner_convention ( open + 1, close );

		at = close + 1;

		int32_t outer = suffixes ( base, inner != convention::DEFAULT ? inner : call );
		int32_t resume = at;

		at = open + 1;

		bool ok = declarator ( outer, out, rule, convention::DEFAULT, level + 1 );

		if ( ok && at != close )
			error ( "unexpected tokens in a declarator" );

		at = resume;

		return ok;

	}

	if ( rule != name_rule::FORBIDDEN && plain_name ( ) ) {

		out.name = peek ( ).text;
		out.file = peek ( ).file;
		out.line = peek ( ).line;
		at++;

		while ( is ( mark::SCOPE ) && peek ( 1 ).kind == token_kind::NAME ) {

			out.name = peek ( 1 ).text;
			at += 2;

		}

	} else if ( word ( ) == keyword::OPERATOR_WORD ) {

		error ( "C++ operator declarations are skipped" );

		return false;

	} else if ( rule == name_rule::REQUIRED ) {

		error ( "expected a name in a declaration" );

		return false;

	}

	skip_junk ( out.attrs, call, false );
	out.type = suffixes ( base, call );

	return true;

}

int32_t typelib::parser::suffixes ( int32_t base, convention call ) {

	base::list < suffix_op > ops;

	while ( !at_end ( ) ) {

		if ( is ( mark::OPEN_BRACKET ) ) {

			if ( is ( mark::OPEN_BRACKET, 1 ) )
				break;

			at++;

			suffix_op& op = ops.emplace ( );

			op.length = -1;

			while ( word ( ) == keyword::STATIC_WORD || word ( ) == keyword::CONST_WORD || word ( ) == keyword::VOLATILE_WORD || word ( ) == keyword::RESTRICT_WORD )
				at++;

			if ( is ( mark::STAR ) && is ( mark::CLOSE_BRACKET, 1 ) )
				at++;

			if ( !is ( mark::CLOSE_BRACKET ) ) {

				const token site = peek ( );
				cvalue value = expr_comma ( );

				if ( !value.ok ) {

					error_at ( site, "array size is not a constant expression" );
					op.length = 1;

				} else if ( value.value < 0 ) {

					error_at ( site, "negative array size (a compile-time layout check failed)" );
					op.length = 0;

				} else
					op.length = value.value > ( 1ll << 40 ) ? ( 1ll << 40 ) : value.value;

			}

			if ( !accept ( mark::CLOSE_BRACKET ) ) {

				error ( "expected ']'" );

				while ( !at_end ( ) && !is ( mark::CLOSE_BRACKET ) && !is ( mark::SEMICOLON ) )
					at++;

				accept ( mark::CLOSE_BRACKET );

			}

			continue;

		}

		if ( is ( mark::OPEN_PAREN ) ) {

			suffix_op& op = ops.emplace ( );

			op.function = true;
			op.call = call;

			if ( !parameter_list ( ops.back ( ) ) )
				break;

			continue;

		}

		break;

	}

	for ( int32_t i = ops.count ( ) - 1; i >= 0; i-- ) {

		const suffix_op& op = ops [ static_cast < size_t > ( i ) ];

		if ( op.function )
			base = db.function_type ( base, op.params, op.flags, op.call );
		else
			base = db.array_of ( base, op.length );

	}

	return base;

}

bool typelib::parser::parameter_list ( suffix_op& op ) {

	int32_t open = at;

	at++;

	if ( accept ( mark::CLOSE_PAREN ) ) {

		op.flags |= TYPE_UNSPECIFIED;

		return true;

	}

	if ( word ( ) == keyword::VOID_WORD && is ( mark::CLOSE_PAREN, 1 ) ) {

		at += 2;

		return true;

	}

	auto bail = [ & ] ( ) {

		int32_t close = matching ( open );

		at = close < 0 ? tokens.count ( ) : close + 1;

		return false;

	};

	while ( !at_end ( ) ) {

		if ( accept ( mark::ELLIPSIS ) ) {

			op.flags |= TYPE_VARIADIC;

			if ( !accept ( mark::CLOSE_PAREN ) ) {

				error ( "expected ')' after '...'" );

				return bail ( );

			}

			return true;

		}

		param_entry param;

		if ( plain_name ( ) && !typedef_name ( ) && ( is ( mark::COMMA, 1 ) || is ( mark::CLOSE_PAREN, 1 ) ) ) {

			param.name = peek ( ).text;
			param.type = db.builtin ( basic::PLAIN_INT );
			at++;

		} else {

			spec_set spec;

			if ( !parse_specifiers ( spec, false ) || !spec.any ) {

				error ( "expected a parameter type" );

				return bail ( );

			}

			int32_t base = resolve ( spec );
			declared item;

			if ( !declarator ( base, item, name_rule::OPTIONAL, spec.attrs.call, 1 ) )
				return bail ( );

			skip_trailing ( item );
			finish_declarator ( spec, item );

			int32_t type = item.type;
			int32_t stripped = db.strip ( type );

			if ( stripped >= 0 && db.types [ static_cast < size_t > ( stripped ) ].kind == type_kind::ARRAY )
				type = db.pointer_to ( db.types [ static_cast < size_t > ( stripped ) ].target );
			else if ( stripped >= 0 && db.types [ static_cast < size_t > ( stripped ) ].kind == type_kind::FUNCTION )
				type = db.pointer_to ( type );

			param.name = item.name;
			param.type = type;

			if ( accept ( mark::ASSIGN ) )
				skip_balanced_until ( true );

		}

		op.params.push ( param );

		if ( accept ( mark::COMMA ) )
			continue;

		if ( accept ( mark::CLOSE_PAREN ) )
			return true;

		error ( "expected ',' or ')' in a parameter list" );

		return bail ( );

	}

	return false;

}

bool typelib::parser::type_name_start ( int32_t ahead ) const {

	const token& item = peek ( ahead );

	if ( item.kind != token_kind::NAME )
		return false;

	keyword found = word ( ahead );

	if ( type_keyword ( found ) || found == keyword::ATOMIC_WORD || found == keyword::ALIGNAS_WORD )
		return true;

	if ( found == keyword::EXTENSION_WORD || found == keyword::ATTRIBUTE_WORD || found == keyword::DECLSPEC_WORD )
		return type_name_start ( ahead + 1 ) || is ( mark::OPEN_PAREN, ahead + 1 );

	return found == keyword::NONE && db.typedef_named ( item.text ) >= 0;

}

int32_t typelib::parser::type_name ( ) {

	spec_set spec;

	if ( !parse_specifiers ( spec, false ) || !spec.any ) {

		error ( "expected a type name" );

		return db.builtin ( basic::PLAIN_INT );

	}

	int32_t base = resolve ( spec );
	declared item;

	if ( !declarator ( base, item, name_rule::FORBIDDEN, spec.attrs.call, 1 ) )
		return base;

	finish_declarator ( spec, item );

	return item.type;

}
