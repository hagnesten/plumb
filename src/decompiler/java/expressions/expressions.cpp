#include "decompiler/java/expressions/expressions.h"
#include "decompiler/java/statements/statements.h"
#include "decompiler/java/types/types.h"
#include "decompiler/java/typing/typing.h"
#include "base/reals/reals.h"
#include "base/strings/strings.h"

bool decompiler::java::owner_is_self ( const method_state& state, int32_t owner ) {

	return owner >= 0 && state.owner >= 0 && same_text_at ( state, owner, state.owner );

}

void decompiler::java::print_class_name ( const method_state& state, text_sink& sink, int32_t name ) {

	base::writer shown;
	const wchar_t* full = text_at ( state, name );

	simple_name ( full, shown );
	sink_put ( sink, shown.text ( ), syntax::TYPE );

	base::writer package;
	base::writer own;

	package_of ( full, package );

	if ( state.owner >= 0 )
		package_of ( text_at ( state, state.owner ), own );

	if ( !package.size ( ) || base::same_text ( package.text ( ), L"java.lang" ) || base::same_text ( package.text ( ), own.text ( ) ) )
		return;

	base::writer outer;

	for ( int32_t i = 0; full [ i ]; i++ ) {

		if ( full [ i ] == L'$' && i > 0 && full [ i + 1 ] )
			break;

		outer.add ( full [ i ] );

	}

	note_import ( sink, outer.text ( ) );

}

void decompiler::java::print_type ( const method_state& state, text_sink& sink, const java_type& type ) {

	if ( type.generic >= 0 && text_at ( state, type.generic ) [ 0 ] ) {

		if ( type.kind == type_kind::OBJECT && type.name >= 0 ) {

			base::writer package;
			base::writer own;
			const wchar_t* full = text_at ( state, type.name );

			package_of ( full, package );

			if ( state.owner >= 0 )
				package_of ( text_at ( state, state.owner ), own );

			if ( package.size ( ) && !base::same_text ( package.text ( ), L"java.lang" ) && !base::same_text ( package.text ( ), own.text ( ) ) ) {

				base::writer outer;

				for ( int32_t i = 0; full [ i ]; i++ ) {

					if ( full [ i ] == L'$' && i > 0 && full [ i + 1 ] )
						break;

					outer.add ( full [ i ] );

				}

				note_import ( sink, outer.text ( ) );

			}

		}

		sink_put ( sink, text_at ( state, type.generic ), syntax::TYPE );

		return;

	}

	if ( type.kind == type_kind::OBJECT && type.name >= 0 ) {

		print_class_name ( state, sink, type.name );

		for ( int32_t i = 0; i < type.dims; i++ )
			sink_put ( sink, L"[]" );

		return;

	}

	base::writer shown;

	erased_text ( state, type, shown );
	sink_put ( sink, shown.text ( ), syntax::TYPE );

}

void decompiler::java::print_variable ( const method_state& state, text_sink& sink, int32_t variable ) {

	if ( variable < 0 || variable >= state.variables.count ( ) ) {

		sink_put ( sink, L"var", syntax::LOCAL );

		return;

	}

	const variable_info& item = state.variables [ static_cast < size_t > ( variable ) ];

	if ( state.outer && item.parameter && item.param_index < state.captured ) {

		int32_t argument = state.outer_first + state.outer_shift + item.param_index;

		if ( argument >= 0 && argument < state.outer->arguments.count ( ) ) {

			print_node ( *state.outer, sink, state.outer->arguments [ static_cast < size_t > ( argument ) ], 16 );

			return;

		}

	}

	if ( item.self ) {

		sink_put ( sink, L"this", syntax::KEYWORD );

		return;

	}

	sink_put ( sink, item.name >= 0 ? text_at ( state, item.name ) : L"var", item.parameter ? syntax::PARAMETER : syntax::LOCAL );

}

void decompiler::java::print_string_literal ( text_sink& sink, const wchar_t* text ) {

	base::writer shown;

	shown.add ( L'"' );

	for ( int32_t i = 0; text [ i ] && shown.size ( ) < base::writer::capacity - 16; i++ ) {

		wchar_t c = text [ i ];

		switch ( c ) {

			case L'\n':
				shown.add ( L"\\n" );
				break;

			case L'\t':
				shown.add ( L"\\t" );
				break;

			case L'\r':
				shown.add ( L"\\r" );
				break;

			case L'\b':
				shown.add ( L"\\b" );
				break;

			case L'\f':
				shown.add ( L"\\f" );
				break;

			case L'"':
				shown.add ( L"\\\"" );
				break;

			case L'\\':
				shown.add ( L"\\\\" );
				break;

			default:

				if ( c < 0x20 || c == 0x7F || ( c >= 0xD800 && c < 0xE000 ) ) {

					shown.add ( L"\\u" ).hex ( static_cast < uint64_t > ( c ), 4 );

					break;

				}

				shown.add ( c );

				break;

		}

	}

	shown.add ( L'"' );
	sink_put ( sink, shown.text ( ), syntax::STRING );

}

void decompiler::java::print_char_literal ( text_sink& sink, int64_t value ) {

	base::writer shown;
	wchar_t c = static_cast < wchar_t > ( value & 0xFFFF );

	shown.add ( L'\'' );

	switch ( c ) {

		case L'\n':
			shown.add ( L"\\n" );
			break;

		case L'\t':
			shown.add ( L"\\t" );
			break;

		case L'\r':
			shown.add ( L"\\r" );
			break;

		case L'\b':
			shown.add ( L"\\b" );
			break;

		case L'\f':
			shown.add ( L"\\f" );
			break;

		case L'\'':
			shown.add ( L"\\'" );
			break;

		case L'\\':
			shown.add ( L"\\\\" );
			break;

		default:

			if ( c < 0x20 || c >= 0x7F )
				shown.add ( L"\\u" ).hex ( static_cast < uint64_t > ( c ), 4 );
			else
				shown.add ( c );

			break;

	}

	shown.add ( L'\'' );
	sink_put ( sink, shown.text ( ), syntax::STRING );

}

void decompiler::java::print_real ( text_sink& sink, double value, bool single ) {

	uint64_t raw = __builtin_bit_cast ( uint64_t, value );
	uint64_t bits = raw & 0x7FFFFFFFFFFFFFFFull;

	if ( ( bits >> 52 ) == 0x7FF ) {

		const wchar_t* name = ( bits & 0xFFFFFFFFFFFFFull ) ? L"NaN" : ( ( raw >> 63 ) ? L"NEGATIVE_INFINITY" : L"POSITIVE_INFINITY" );

		sink_put ( sink, single ? L"Float" : L"Double", syntax::TYPE );
		sink_put ( sink, L"." );
		sink_put ( sink, name, syntax::GLOBAL );

		return;

	}

	wchar_t text [ 64 ];
	base::writer shown;

	base::real_text ( value, single, text, 64 );
	shown.add ( text );

	bool dotted = false;

	for ( int32_t i = 0; text [ i ]; i++ )
		dotted = dotted || text [ i ] == L'.' || text [ i ] == L'e' || text [ i ] == L'E';

	if ( !dotted )
		shown.add ( L".0" );

	if ( single )
		shown.add ( L'f' );

	sink_put ( sink, shown.text ( ), syntax::NUMBER );

}

int32_t decompiler::java::node_precedence ( const method_state& state, int32_t tree ) {

	if ( tree < 0 )
		return 16;

	const node& item = node_at ( state, tree );

	switch ( item.kind ) {

		case node_kind::INCREMENT:
			return ( item.flags & node_compound ) ? 2 : ( ( item.flags & node_postfix ) ? 15 : 14 );

		case node_kind::UNARY:
		case node_kind::LOGIC_NOT:
		case node_kind::CAST:
			return 14;

		case node_kind::INT:
		case node_kind::LONG:
			return item.value < 0 ? 14 : 16;

		case node_kind::FLOAT:
		case node_kind::DOUBLE:
			return item.real < 0.0 ? 14 : 16;

		case node_kind::BINARY:

			switch ( item.op ) {

				case op_kind::MUL:
				case op_kind::DIV:
				case op_kind::REM:
					return 13;

				case op_kind::ADD:
				case op_kind::SUB:
					return 12;

				case op_kind::SHL:
				case op_kind::SHR:
				case op_kind::USHR:
					return 11;

				case op_kind::LT:
				case op_kind::LE:
				case op_kind::GT:
				case op_kind::GE:
					return 10;

				case op_kind::EQ:
				case op_kind::NE:
					return 9;

				case op_kind::AND:
					return 8;

				case op_kind::XOR:
					return 7;

				case op_kind::OR:
					return 6;

				default:
					return 13;

			}

		case node_kind::INSTANCE_OF:
			return 10;

		case node_kind::CONCAT:
			return 12;

		case node_kind::AND_ALSO:
			return 5;

		case node_kind::OR_ELSE:
			return 4;

		case node_kind::TERNARY:
			return 3;

		case node_kind::ASSIGN:
			return 2;

		case node_kind::LAMBDA:
			return 2;

		default:
			return 16;

	}

}

const wchar_t* decompiler::java::binary_text ( op_kind op ) {

	switch ( op ) {

		case op_kind::ADD:
			return L" + ";

		case op_kind::SUB:
			return L" - ";

		case op_kind::MUL:
			return L" * ";

		case op_kind::DIV:
			return L" / ";

		case op_kind::REM:
			return L" % ";

		case op_kind::AND:
			return L" & ";

		case op_kind::OR:
			return L" | ";

		case op_kind::XOR:
			return L" ^ ";

		case op_kind::SHL:
			return L" << ";

		case op_kind::SHR:
			return L" >> ";

		case op_kind::USHR:
			return L" >>> ";

		case op_kind::EQ:
			return L" == ";

		case op_kind::NE:
			return L" != ";

		case op_kind::LT:
			return L" < ";

		case op_kind::LE:
			return L" <= ";

		case op_kind::GT:
			return L" > ";

		case op_kind::GE:
			return L" >= ";

		default:
			return L" ? ";

	}

}

const wchar_t* decompiler::java::compound_text ( op_kind op ) {

	switch ( op ) {

		case op_kind::ADD:
			return L" += ";

		case op_kind::SUB:
			return L" -= ";

		case op_kind::MUL:
			return L" *= ";

		case op_kind::DIV:
			return L" /= ";

		case op_kind::REM:
			return L" %= ";

		case op_kind::AND:
			return L" &= ";

		case op_kind::OR:
			return L" |= ";

		case op_kind::XOR:
			return L" ^= ";

		case op_kind::SHL:
			return L" <<= ";

		case op_kind::SHR:
			return L" >>= ";

		case op_kind::USHR:
			return L" >>>= ";

		default:
			return L" = ";

	}

}

void decompiler::java::print_value ( const method_state& state, text_sink& sink, int32_t tree, int32_t parent ) {

	if ( tree >= 0 && node_at ( state, tree ).kind == node_kind::CAST && ( node_at ( state, tree ).flags & node_widening ) ) {

		print_node ( state, sink, node_at ( state, tree ).a, parent );

		return;

	}

	print_node ( state, sink, tree, parent );

}

void decompiler::java::print_arguments ( const method_state& state, text_sink& sink, const node& item ) {

	sink_put ( sink, L"(" );

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( i )
			sink_put ( sink, L", " );

		print_value ( state, sink, state.arguments [ static_cast < size_t > ( item.first + i ) ], 2 );

	}

	sink_put ( sink, L")" );

}

void decompiler::java::print_call ( const method_state& state, text_sink& sink, const node& item ) {

	switch ( item.call ) {

		case call_kind::CONSTRUCT_SUPER:
			sink_put ( sink, L"super", syntax::KEYWORD );
			print_arguments ( state, sink, item );
			return;

		case call_kind::CONSTRUCT_THIS:
			sink_put ( sink, L"this", syntax::KEYWORD );
			print_arguments ( state, sink, item );
			return;

		case call_kind::STATIC:

			if ( !owner_is_self ( state, item.member.owner ) ) {

				print_class_name ( state, sink, item.member.owner );
				sink_put ( sink, L"." );

			}

			break;

		case call_kind::SUPER:
			sink_put ( sink, L"super", syntax::KEYWORD );
			sink_put ( sink, L"." );
			break;

		default:

			if ( item.a >= 0 ) {

				print_node ( state, sink, item.a, 16 );
				sink_put ( sink, L"." );

			}

			break;

	}

	sink_put ( sink, text_at ( state, item.member.name ), syntax::FUNCTION, item.member.target );
	print_arguments ( state, sink, item );

}

void decompiler::java::print_lambda ( const method_state& state, text_sink& sink, const node& item ) {

	if ( item.value < 0 || item.value >= state.children.count ( ) ) {

		sink_put ( sink, L"() -> { }" );

		return;

	}

	const method_state& child = *state.children [ static_cast < size_t > ( item.value ) ];
	int32_t captured = child.captured;
	int32_t shown = 0;
	int32_t total = 0;

	for ( const variable_info& variable : child.variables )
		total += variable.parameter && variable.param_index >= captured ? 1 : 0;

	if ( total != 1 )
		sink_put ( sink, L"(" );

	for ( const variable_info& variable : child.variables ) {

		if ( !variable.parameter || variable.param_index < captured )
			continue;

		if ( shown++ )
			sink_put ( sink, L", " );

		sink_put ( sink, text_at ( child, variable.name ), syntax::PARAMETER );

	}

	sink_put ( sink, total != 1 ? L") -> " : L" -> " );

	const statement_list& body = child.lists [ static_cast < size_t > ( child.body ) ];
	int32_t only = -1;
	int32_t real = 0;

	for ( int32_t entry : body.items ) {

		const statement& part = child.statements [ static_cast < size_t > ( entry ) ];

		if ( part.kind == statement_kind::LABEL )
			continue;

		real++;
		only = entry;

	}

	if ( real == 1 ) {

		const statement& part = child.statements [ static_cast < size_t > ( only ) ];

		if ( part.kind == statement_kind::STEP && ( part.item.kind == step_kind::RETURN || part.item.kind == step_kind::EXPRESSION ) && part.item.value >= 0 ) {

			print_value ( child, sink, part.item.value, 2 );

			return;

		}

	}

	if ( real == 0 ) {

		sink_put ( sink, L"{ }" );

		return;

	}

	sink_put ( sink, L"{" );
	sink_end ( sink );
	sink.indent++;
	print_list ( child, sink, child.body );
	sink.indent--;
	sink_begin ( sink, sink.address );
	sink_put ( sink, L"}" );

}

void decompiler::java::print_node ( const method_state& state, text_sink& sink, int32_t tree, int32_t parent ) {

	if ( tree < 0 ) {

		sink_put ( sink, L"?" );

		return;

	}

	const node& item = node_at ( state, tree );
	int32_t own = node_precedence ( state, tree );
	bool wrap = own < parent;

	if ( wrap )
		sink_put ( sink, L"(" );

	switch ( item.kind ) {

		case node_kind::INT: {

			if ( item.type.kind == type_kind::BOOLEAN && !item.type.dims ) {

				sink_put ( sink, item.value ? L"true" : L"false", syntax::KEYWORD );

				break;

			}

			if ( item.type.kind == type_kind::CHAR && !item.type.dims && item.value >= 0 && item.value < 0x10000 ) {

				print_char_literal ( sink, item.value );

				break;

			}

			base::writer shown;

			put_integer ( shown, static_cast < int32_t > ( item.value ) );
			sink_put ( sink, shown.text ( ), syntax::NUMBER );

			break;

		}

		case node_kind::LONG: {

			base::writer shown;

			put_integer ( shown, item.value );
			shown.add ( L'L' );
			sink_put ( sink, shown.text ( ), syntax::NUMBER );

			break;

		}

		case node_kind::FLOAT:
			print_real ( sink, item.real, true );
			break;

		case node_kind::DOUBLE:
			print_real ( sink, item.real, false );
			break;

		case node_kind::STRING:
			print_string_literal ( sink, text_at ( state, item.text ) );
			break;

		case node_kind::CLASS_LITERAL:
			print_type ( state, sink, item.type );
			sink_put ( sink, L"." );
			sink_put ( sink, L"class", syntax::KEYWORD );
			break;

		case node_kind::NULL_REF:
			sink_put ( sink, L"null", syntax::KEYWORD );
			break;

		case node_kind::SELF:
			sink_put ( sink, L"this", syntax::KEYWORD );
			break;

		case node_kind::CAUGHT:
			sink_put ( sink, L"e", syntax::LOCAL );
			break;

		case node_kind::STORAGE:
			print_variable ( state, sink, item.variable );
			break;

		case node_kind::UNARY:
			sink_put ( sink, item.op == op_kind::NEG ? L"-" : L"~" );

			if ( item.op == op_kind::NEG && item.a >= 0 && ( node_at ( state, item.a ).kind == node_kind::UNARY || ( node_precedence ( state, item.a ) == 14 && node_at ( state, item.a ).kind != node_kind::CAST ) ) ) {

				sink_put ( sink, L"(" );
				print_node ( state, sink, item.a, 0 );
				sink_put ( sink, L")" );

			} else
				print_node ( state, sink, item.a, 14 );

			break;

		case node_kind::LOGIC_NOT:
			sink_put ( sink, L"!" );
			print_node ( state, sink, item.a, 14 );
			break;

		case node_kind::BINARY:
			print_node ( state, sink, item.a, own );
			sink_put ( sink, binary_text ( item.op ) );
			print_node ( state, sink, item.b, own + 1 );
			break;

		case node_kind::COMPARE: {

			java_type left = node_type ( state, item.a );

			sink_put ( sink, left.kind == type_kind::LONG ? L"Long" : ( left.kind == type_kind::FLOAT ? L"Float" : L"Double" ), syntax::TYPE );
			sink_put ( sink, L"." );
			sink_put ( sink, L"compare", syntax::FUNCTION );
			sink_put ( sink, L"(" );
			print_node ( state, sink, item.a, 2 );
			sink_put ( sink, L", " );
			print_node ( state, sink, item.b, 2 );
			sink_put ( sink, L")" );

			break;

		}

		case node_kind::AND_ALSO:
		case node_kind::OR_ELSE:
			print_node ( state, sink, item.a, own );
			sink_put ( sink, item.kind == node_kind::AND_ALSO ? L" && " : L" || " );
			print_node ( state, sink, item.b, own + 1 );
			break;

		case node_kind::TERNARY:
			print_node ( state, sink, item.a, own + 1 );
			sink_put ( sink, L" ? " );
			print_value ( state, sink, item.b, own + 1 );
			sink_put ( sink, L" : " );
			print_value ( state, sink, item.c, own );
			break;

		case node_kind::CALL:
			print_call ( state, sink, item );
			break;

		case node_kind::NEW_OBJECT:
			sink_put ( sink, L"new", syntax::KEYWORD );
			sink_put ( sink, L" " );
			print_class_name ( state, sink, item.member.owner );
			print_arguments ( state, sink, item );
			break;

		case node_kind::UNINIT:
			sink_put ( sink, L"new", syntax::KEYWORD );
			sink_put ( sink, L" " );
			print_type ( state, sink, item.type );
			break;

		case node_kind::NEW_ARRAY: {

			java_type inner = item.type;

			inner.dims = 0;
			inner.generic = -1;
			sink_put ( sink, L"new", syntax::KEYWORD );
			sink_put ( sink, L" " );
			print_type ( state, sink, inner );

			for ( int32_t i = 0; i < item.count; i++ ) {

				sink_put ( sink, L"[" );
				print_node ( state, sink, state.arguments [ static_cast < size_t > ( item.first + i ) ], 0 );
				sink_put ( sink, L"]" );

			}

			for ( int32_t i = item.count; i < item.type.dims; i++ )
				sink_put ( sink, L"[]" );

			break;

		}

		case node_kind::ARRAY_LITERAL: {

			java_type inner = item.type;

			inner.generic = -1;
			sink_put ( sink, L"new", syntax::KEYWORD );
			sink_put ( sink, L" " );
			print_type ( state, sink, inner );
			sink_put ( sink, L" { " );

			if ( item.first >= 0 && item.first < state.groups.count ( ) ) {

				const base::list < int32_t >& parts = state.groups [ static_cast < size_t > ( item.first ) ];

				for ( int32_t i = 0; i < parts.count ( ); i++ ) {

					if ( i )
						sink_put ( sink, L", " );

					print_value ( state, sink, parts [ static_cast < size_t > ( i ) ], 2 );

				}

			}

			sink_put ( sink, L" }" );

			break;

		}

		case node_kind::FIELD:
			print_node ( state, sink, item.a, 16 );
			sink_put ( sink, L"." );
			sink_put ( sink, text_at ( state, item.member.name ), syntax::GLOBAL, item.member.target );
			break;

		case node_kind::STATIC_FIELD:

			if ( !owner_is_self ( state, item.member.owner ) ) {

				print_class_name ( state, sink, item.member.owner );
				sink_put ( sink, L"." );

			}

			sink_put ( sink, text_at ( state, item.member.name ), syntax::GLOBAL, item.member.target );

			break;

		case node_kind::ELEMENT:
			print_node ( state, sink, item.a, 16 );
			sink_put ( sink, L"[" );
			print_node ( state, sink, item.b, 0 );
			sink_put ( sink, L"]" );
			break;

		case node_kind::LENGTH:
			print_node ( state, sink, item.a, 16 );
			sink_put ( sink, L"." );
			sink_put ( sink, L"length", syntax::GLOBAL );
			break;

		case node_kind::CAST:
			sink_put ( sink, L"(" );
			print_type ( state, sink, item.type );
			sink_put ( sink, L") " );
			print_node ( state, sink, item.a, 14 );
			break;

		case node_kind::INSTANCE_OF:
			print_node ( state, sink, item.a, 10 );
			sink_put ( sink, L" " );
			sink_put ( sink, L"instanceof", syntax::KEYWORD );
			sink_put ( sink, L" " );
			print_type ( state, sink, item.member.type );
			break;

		case node_kind::CONCAT: {

			if ( item.first < 0 || item.first >= state.groups.count ( ) )
				break;

			const base::list < int32_t >& parts = state.groups [ static_cast < size_t > ( item.first ) ];
			bool leading = parts.count ( ) < 2 || ( !is_string ( state, node_type ( state, parts [ 0 ] ) ) && !is_string ( state, node_type ( state, parts [ 1 ] ) ) );

			if ( leading ) {

				sink_put ( sink, L"\"\"", syntax::STRING );

				if ( !parts.empty ( ) )
					sink_put ( sink, L" + " );

			}

			for ( int32_t i = 0; i < parts.count ( ); i++ ) {

				if ( i )
					sink_put ( sink, L" + " );

				print_node ( state, sink, parts [ static_cast < size_t > ( i ) ], 13 );

			}

			break;

		}

		case node_kind::ASSIGN:
			print_node ( state, sink, item.a, 3 );
			sink_put ( sink, L" = " );
			print_value ( state, sink, item.b, 2 );
			break;

		case node_kind::INCREMENT: {

			bool down = ( item.flags & node_decrement ) != 0;

			if ( item.flags & node_compound ) {

				print_node ( state, sink, item.a, 3 );
				sink_put ( sink, compound_text ( item.op ) );
				print_value ( state, sink, item.b, 2 );

				break;

			}

			if ( !( item.flags & node_postfix ) )
				sink_put ( sink, down ? L"--" : L"++" );

			print_node ( state, sink, item.a, 15 );

			if ( item.flags & node_postfix )
				sink_put ( sink, down ? L"--" : L"++" );

			break;

		}

		case node_kind::LAMBDA:
			print_lambda ( state, sink, item );
			break;

		case node_kind::METHOD_REFERENCE:

			if ( item.a >= 0 )
				print_node ( state, sink, item.a, 16 );
			else
				print_class_name ( state, sink, item.member.owner );

			sink_put ( sink, L"::" );
			sink_put ( sink, text_at ( state, item.member.name ), item.call == call_kind::CONSTRUCT_THIS ? syntax::KEYWORD : syntax::FUNCTION, item.member.target );

			break;

		case node_kind::DYNAMIC:
			sink_put ( sink, L"invokedynamic", syntax::KEYWORD );
			sink_put ( sink, L" " );
			sink_put ( sink, text_at ( state, item.member.name ), syntax::FUNCTION );
			print_arguments ( state, sink, item );
			break;

		case node_kind::METHOD_TYPE:
		case node_kind::METHOD_HANDLE:
			sink_put ( sink, item.kind == node_kind::METHOD_TYPE ? L"MethodType" : L"MethodHandle", syntax::TYPE );
			sink_put ( sink, L"(" );
			print_string_literal ( sink, text_at ( state, item.text ) );
			sink_put ( sink, L")" );
			break;

	}

	if ( wrap )
		sink_put ( sink, L")" );

}