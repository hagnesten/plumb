#include "decompiler/managed/printer/printer.h"
#include "decompiler/managed/types/types.h"
#include "decompiler/managed/members/members.h"
#include "decompiler/managed/expressions/expressions.h"
#include "decompiler/managed/statements/statements.h"
#include "decompiler/managed/body/body.h"
#include "decompiler/managed/entry/entry.h"
#include "decompiler/managed/refine/refine.h"
#include "decompiler/managed/closures/closures.h"
#include "loader/clr/names/names.h"
#include "loader/clr/debug/debug.h"
#include "loader/clr/references/references.h"
#include "base/reals/reals.h"
#include "base/strings/strings.h"

void decompiler::managed::sink_begin ( text_sink& sink, uint64_t address ) {

	if ( sink.open )
		sink_end ( sink );

	sink.current = line ( );
	sink.current.text = sink.out->text.count ( );
	sink.current.first_span = sink.out->spans.count ( );
	sink.current.indent = sink.indent;
	sink.current.address = address ? address : sink.address;
	sink.open = true;

}

void decompiler::managed::sink_put ( text_sink& sink, const wchar_t* text, syntax kind, uint64_t target ) {

	if ( !sink.open )
		sink_begin ( sink, sink.address );

	int32_t start = sink.out->text.count ( );

	for ( int32_t i = 0; text && text [ i ] && sink.out->text.count ( ) - sink.current.text < 1800; i++ )
		sink.out->text.push ( text [ i ] );

	int32_t length = sink.out->text.count ( ) - start;

	if ( length <= 0 || kind == syntax::PLAIN )
		return;

	span made;

	made.start = start;
	made.length = length;
	made.kind = kind;
	made.target = target;
	sink.out->spans.push ( made );

}

void decompiler::managed::sink_end ( text_sink& sink ) {

	if ( !sink.open )
		return;

	sink.current.length = sink.out->text.count ( ) - sink.current.text;
	sink.current.span_count = sink.out->spans.count ( ) - sink.current.first_span;
	sink.out->lines.push ( sink.current );
	sink.open = false;

}

void decompiler::managed::sink_line ( text_sink& sink, const wchar_t* text, syntax kind, uint64_t address ) {

	sink_begin ( sink, address );
	sink_put ( sink, text, kind );
	sink_end ( sink );

}

void decompiler::managed::sink_blank ( text_sink& sink, uint64_t address ) {

	sink_begin ( sink, address );
	sink_end ( sink );

}

void decompiler::managed::put_integer ( base::writer& out, int64_t value ) {

	if ( value >= 0 ) {

		out.number ( value );

		return;

	}

	if ( value == -9223372036854775807ll - 1 ) {

		out.add ( L"-9223372036854775808" );

		return;

	}

	out.add ( L'-' ).number ( -value );

}

int32_t decompiler::managed::op_precedence ( op_kind op ) {

	switch ( op ) {

		case op_kind::MUL:
		case op_kind::DIV:
		case op_kind::REM:
			return 12;

		case op_kind::ADD:
		case op_kind::SUB:
			return 11;

		case op_kind::SHL:
		case op_kind::SHR:
			return 10;

		case op_kind::LT:
		case op_kind::LE:
		case op_kind::GT:
		case op_kind::GE:
			return 9;

		case op_kind::EQ:
		case op_kind::NE:
			return 8;

		case op_kind::AND:
			return 7;

		case op_kind::XOR:
			return 6;

		case op_kind::OR:
			return 5;

		default:
			return 13;

	}

}

const wchar_t* decompiler::managed::op_text ( op_kind op ) {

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

		case op_kind::NEG:
			return L"-";

		case op_kind::NOT:
			return L"~";

		default:
			return L" ? ";

	}

}

bool decompiler::managed::is_null_test ( const method_state& state, int32_t condition, int32_t value ) {

	if ( condition < 0 )
		return false;

	const il_node& test = state.nodes [ static_cast < size_t > ( condition ) ];

	return test.kind == node_kind::COMPARE && test.op == op_kind::NE && test.b >= 0 && state.nodes [ static_cast < size_t > ( test.b ) ].kind == node_kind::NULL_REF && same_node ( state, test.a, value );

}

int32_t decompiler::managed::precedence ( const method_state& state, int32_t node ) {

	if ( node < 0 )
		return 14;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	switch ( item.kind ) {

		case node_kind::INT:
		case node_kind::LONG:
			return item.value < 0 ? 13 : 14;

		case node_kind::REAL:
		case node_kind::FLOAT:
			return item.real < 0.0 ? 13 : 14;

		case node_kind::UNARY:
		case node_kind::LOGIC_NOT:
		case node_kind::CAST:
		case node_kind::ADDRESS:
			return 13;

		case node_kind::CONVERT:

			if ( implicit_widening ( convert_source ( state, item ), item.type.kind ) && convert_source ( state, item ) == node_value ( state, item.a ) )
				return precedence ( state, item.a );

			return 13;

		case node_kind::AWAIT:
			return 13;

		case node_kind::LAMBDA:
			return 1;

		case node_kind::BOX:
			return precedence ( state, item.a );

		case node_kind::DEREF:

			if ( item.a >= 0 && ( state.nodes [ static_cast < size_t > ( item.a ) ].kind == node_kind::ADDRESS || node_value ( state, item.a ) == value_kind::BYREF ) )
				return 14;

			return 13;

		case node_kind::BINARY:
		case node_kind::COMPARE:
			return op_precedence ( item.op );

		case node_kind::AS:
		case node_kind::IS:
			return 9;

		case node_kind::AND_ALSO:
			return 4;

		case node_kind::OR_ELSE:
			return 3;

		case node_kind::TERNARY:
			return 2;

		case node_kind::CALL:

			switch ( item.shape ) {

				case call_shape::OPERATOR:
					return op_precedence ( item.op );

				case call_shape::CONCAT:
					return 11;

				case call_shape::EXPLICIT:
					return 13;

				case call_shape::IMPLICIT:
					return item.count ? precedence ( state, state.arguments [ static_cast < size_t > ( item.first ) ] ) : 14;

				case call_shape::SETTER:
				case call_shape::INDEX_SET:
				case call_shape::EVENT_ADD:
				case call_shape::EVENT_REMOVE:
					return 1;

				default:
					return 14;

			}

		default:
			return 14;

	}

}

void decompiler::managed::print_char ( text_sink& sink, int64_t value ) {

	base::writer text;
	wchar_t c = static_cast < wchar_t > ( value & 0xFFFF );

	text.add ( L'\'' );

	switch ( c ) {

		case L'\'':
			text.add ( L"\\'" );
			break;

		case L'\\':
			text.add ( L"\\\\" );
			break;

		case L'\n':
			text.add ( L"\\n" );
			break;

		case L'\r':
			text.add ( L"\\r" );
			break;

		case L'\t':
			text.add ( L"\\t" );
			break;

		case 0:
			text.add ( L"\\0" );
			break;

		default:

			if ( c < 0x20 || c >= 0x7F )
				text.add ( L"\\u" ).hex ( c, 4 );
			else
				text.add ( c );

			break;

	}

	text.add ( L'\'' );
	sink_put ( sink, text.text ( ), syntax::STRING );

}

void decompiler::managed::print_number ( const method_state& state, text_sink& sink, const il_node& item ) {

	base::writer text;

	if ( item.kind == node_kind::REAL || item.kind == node_kind::FLOAT ) {

		bool single = item.kind == node_kind::FLOAT;
		double value = item.real;

		if ( value != value )
			text.add ( single ? L"float.NaN" : L"double.NaN" );
		else if ( value > 1.7976931348623157e308 )
			text.add ( single ? L"float.PositiveInfinity" : L"double.PositiveInfinity" );
		else if ( value < -1.7976931348623157e308 )
			text.add ( single ? L"float.NegativeInfinity" : L"double.NegativeInfinity" );
		else {

			wchar_t digits [ 64 ];

			base::real_text ( value, single, digits, 64 );
			text.add ( digits );

			if ( single )
				text.add ( L'f' );

		}

		sink_put ( sink, text.text ( ), syntax::NUMBER );

		return;

	}

	value_kind kind = item.type.kind;

	if ( kind == value_kind::UINT64 ) {

		if ( item.value < 0 )
			text.add ( L"0x" ).hex ( static_cast < uint64_t > ( item.value ) );
		else
			text.number ( item.value );

		text.add ( L"UL" );

	} else if ( kind == value_kind::INT64 || item.kind == node_kind::LONG ) {

		put_integer ( text, item.value );
		text.add ( L"L" );

	} else if ( kind == value_kind::UINT32 && ( item.value > 0x7FFFFFFF || item.value < 0 ) )
		text.number ( static_cast < int64_t > ( static_cast < uint32_t > ( item.value ) ) ).add ( L"u" );
	else
		put_integer ( text, item.value );

	sink_put ( sink, text.text ( ), syntax::NUMBER );

}

void decompiler::managed::renamed_label ( const method_state& state, base::writer& out ) {

	if ( !state.names )
		return;

	const wchar_t* user = state.names->local_name ( state.rename_key ? state.rename_key : state.code, out.text ( ) );

	if ( !user || !user [ 0 ] )
		return;

	out.clear ( );
	out.add ( user );

}

void decompiler::managed::param_label ( const method_state& state, int64_t index, base::writer& out ) {

	int64_t sequence = index - ( state.has_this ? 1 : 0 ) + 1;

	if ( !param_name ( *state.source, state.method, static_cast < int32_t > ( sequence ), out ) )
		out.add ( L"A_" ).number ( index );

	renamed_label ( state, out );

}

void decompiler::managed::local_label ( const method_state& state, int64_t index, base::writer& out ) {

	const char* name = loader::clr::local_debug_name ( *state.source, state.method, static_cast < int32_t > ( index ) );
	bool usable = name && ( ( name [ 0 ] >= 'a' && name [ 0 ] <= 'z' ) || ( name [ 0 ] >= 'A' && name [ 0 ] <= 'Z' ) || name [ 0 ] == '_' || static_cast < uint8_t > ( name [ 0 ] ) >= 0x80 );

	for ( int32_t i = 0; usable && name [ i ]; i++ )
		usable = name [ i ] != '<' && name [ i ] != '>' && name [ i ] != '$' && name [ i ] != '.' && name [ i ] != ' ';

	if ( !usable ) {

		out.add ( L"V_" ).number ( index );
		renamed_label ( state, out );

		return;

	}

	loader::clr::put_utf8 ( out, name );

	bool repeated = false;

	for ( int32_t other = 0; other < index && !repeated; other++ )
		repeated = loader::clr::same_utf8 ( loader::clr::local_debug_name ( *state.source, state.method, other ), name );

	if ( repeated )
		out.number ( index );

	renamed_label ( state, out );

}

void decompiler::managed::captured_label ( const method_state& state, int32_t index, base::writer& out ) {

	const char* name = index >= 0 && index < state.captured.count ( ) ? state.captured [ static_cast < size_t > ( index ) ].name : "";

	if ( name [ 0 ] == '<' && name [ 1 ] != '>' ) {

		int32_t end = 1;

		while ( name [ end ] && name [ end ] != '>' && end < 200 )
			end++;

		char cut [ 256 ];
		int32_t length = 0;

		for ( int32_t i = 1; i < end && length < 255; i++ )
			cut [ length++ ] = name [ i ];

		cut [ length ] = 0;
		loader::clr::put_utf8 ( out, cut );

	} else if ( name [ 0 ] )
		loader::clr::put_utf8 ( out, name );
	else
		out.add ( L"C_" ).number ( index );

	renamed_label ( state, out );

}

void decompiler::managed::print_variable ( const method_state& state, text_sink& sink, const il_node& item ) {

	base::writer text;

	switch ( item.kind ) {

		case node_kind::ARG:
			param_label ( state, item.value, text );
			sink_put ( sink, text.text ( ), syntax::PARAMETER );
			return;

		case node_kind::CAPTURED:
			captured_label ( state, static_cast < int32_t > ( item.value ), text );
			break;

		case node_kind::LOCAL:
			local_label ( state, item.value, text );
			break;

		case node_kind::SLOT:
			text.add ( L"S_" ).number ( item.value );
			renamed_label ( state, text );
			break;

		case node_kind::TEMP:
			text.add ( L"T_" ).number ( item.value );
			renamed_label ( state, text );
			break;

		default:
			text.add ( L"ex" );
			break;

	}

	sink_put ( sink, text.text ( ), syntax::LOCAL );

}

void decompiler::managed::print_type ( const method_state& state, text_sink& sink, const sig_type& type ) {

	base::writer text;

	if ( type.kind == value_kind::UNKNOWN && !type.at && !type.token )
		text.add ( L"object" );
	else
		type_text ( state, type, text );

	sink_put ( sink, text.text ( ), syntax::TYPE );

}

void decompiler::managed::print_token_type ( const method_state& state, text_sink& sink, uint32_t token ) {

	base::writer text;

	token_text ( state, token, -1, text, false );
	sink_put ( sink, text.text ( ), syntax::TYPE );

}

void decompiler::managed::print_member_name ( const method_state& state, text_sink& sink, const il_node& item, syntax kind ) {

	base::writer text;
	const char* name = item.name ? item.name : "";
	wchar_t user [ 200 ];

	if ( item.target && state.names && state.names->user_label ( item.target, user, 200 ) ) {

		sink_put ( sink, user, kind, item.target );

		return;

	}

	if ( static_cast < int32_t > ( base::text_length ( name ) ) > item.skip )
		loader::clr::put_utf8 ( text, name + item.skip );
	else
		loader::clr::put_utf8 ( text, name );

	sink_put ( sink, text.text ( ), kind, item.target );

}

void decompiler::managed::print_receiver ( const method_state& state, text_sink& sink, int32_t receiver, uint32_t owner ) {

	if ( receiver < 0 ) {

		if ( same_owner ( state, owner ) || !owner )
			return;

		print_token_type ( state, sink, owner );
		sink_put ( sink, L"." );

		return;

	}

	const il_node& item = state.nodes [ static_cast < size_t > ( receiver ) ];

	if ( item.kind == node_kind::ADDRESS || item.kind == node_kind::BOX ) {

		print_receiver ( state, sink, item.a, owner );

		return;

	}

	print_node ( state, sink, receiver, 14 );
	sink_put ( sink, L"." );

}

void decompiler::managed::print_arguments ( const method_state& state, text_sink& sink, const il_node& item, int32_t first, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t arg = state.arguments [ static_cast < size_t > ( item.first + first + i ) ];
		const il_node& value = state.nodes [ static_cast < size_t > ( arg ) ];

		if ( i )
			sink_put ( sink, L", " );

		if ( value.kind == node_kind::ADDRESS ) {

			uint32_t flags = item.member.method >= 0 ? param_flags ( *state.source, item.member.method, first + i + 1 ) : 0;
			bool out = ( value.flags & node_out ) || ( ( flags & 2 ) && !( flags & 1 ) );

			sink_put ( sink, out ? L"out " : L"ref ", syntax::KEYWORD );
			print_node ( state, sink, value.a, 1 );

			continue;

		}

		print_node ( state, sink, arg, 1 );

	}

}

void decompiler::managed::print_generic_args ( const method_state& state, text_sink& sink, const member_ref& member ) {

	if ( ( member.token >> 24 ) != 0x2B || member.context < 0 )
		return;

	const generic_args& args = state.contexts [ static_cast < size_t > ( member.context ) ];

	if ( !args.method_count )
		return;

	sink_put ( sink, L"<" );

	for ( int32_t i = 0; i < args.method_count; i++ ) {

		base::writer text;
		const uint8_t* at = args.method_args [ i ];

		if ( i )
			sink_put ( sink, L", " );

		sig_text ( state, at, args.method_ends [ i ], args.parent, text, 0 );
		sink_put ( sink, text.text ( ), syntax::TYPE );

	}

	sink_put ( sink, L">" );

}

void decompiler::managed::print_function ( const method_state& state, text_sink& sink, const il_node& item, int32_t owner ) {

	if ( owner >= 0 && state.nodes [ static_cast < size_t > ( owner ) ].kind != node_kind::NULL_REF )
		print_receiver ( state, sink, owner, item.member.owner );
	else if ( item.a >= 0 )
		print_receiver ( state, sink, item.a, item.member.owner );
	else
		print_receiver ( state, sink, -1, item.member.owner );

	print_member_name ( state, sink, item, syntax::FUNCTION );

}

void decompiler::managed::print_initializer ( const method_state& state, text_sink& sink, int32_t first ) {

	sink_put ( sink, L" { " );

	int32_t count = 0;

	for ( int32_t at = first; at >= 0 && count < 100000; at = state.nodes [ static_cast < size_t > ( at ) ].b ) {

		const il_node& element = state.nodes [ static_cast < size_t > ( at ) ];

		if ( count++ )
			sink_put ( sink, L", " );

		if ( element.name ) {

			print_member_name ( state, sink, element, syntax::GLOBAL );
			sink_put ( sink, L" = " );

		}

		const il_node& value = state.nodes [ static_cast < size_t > ( element.a ) ];

		if ( value.kind == node_kind::INTRINSIC && value.name && !value.name [ 0 ] ) {

			sink_put ( sink, L"{ " );
			print_arguments ( state, sink, value, 0, value.count );
			sink_put ( sink, L" }" );

		} else
			print_node ( state, sink, element.a, 1 );

	}

	sink_put ( sink, L" }" );

}

void decompiler::managed::print_new ( const method_state& state, text_sink& sink, int32_t node ) {

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	if ( item.kind == node_kind::NEW_OBJECT && item.shape == call_shape::DELEGATE && item.count == 2 ) {

		int32_t owner = state.arguments [ static_cast < size_t > ( item.first ) ];
		int32_t function = state.arguments [ static_cast < size_t > ( item.first + 1 ) ];

		if ( lambda_function ( state, state.nodes [ static_cast < size_t > ( function ) ] ) && print_lambda ( state, sink, function, owner ) )
			return;

	}

	sink_put ( sink, L"new ", syntax::KEYWORD );

	if ( item.kind == node_kind::NEW_ARRAY ) {

		base::writer text;
		sig_type element = token_type ( state, item.token, -1 );

		type_text ( state, element, text );

		const wchar_t* written = text.text ( );
		int32_t split = -1;

		for ( int32_t i = 0; written [ i ]; i++ ) {

			if ( written [ i ] == L'[' && split < 0 )
				split = i;

		}

		wchar_t head [ 512 ];
		int32_t length = 0;

		for ( ; written [ length ] && ( split < 0 || length < split ) && length < 511; length++ )
			head [ length ] = written [ length ];

		head [ length ] = 0;
		sink_put ( sink, head, syntax::TYPE );
		sink_put ( sink, L"[" );

		if ( !( item.flags & node_initialized ) )
			print_node ( state, sink, item.a, 1 );

		sink_put ( sink, L"]" );

		if ( split >= 0 )
			sink_put ( sink, written + split, syntax::TYPE );

		if ( item.flags & node_initialized )
			print_initializer ( state, sink, item.c );

		return;

	}

	print_type ( state, sink, item.type );

	if ( item.shape == call_shape::DELEGATE && item.count == 2 ) {

		int32_t owner = state.arguments [ static_cast < size_t > ( item.first ) ];
		int32_t function = state.arguments [ static_cast < size_t > ( item.first + 1 ) ];

		sink_put ( sink, L"(" );
		print_function ( state, sink, state.nodes [ static_cast < size_t > ( function ) ], owner );
		sink_put ( sink, L")" );

		return;

	}

	if ( !( item.flags & node_initialized ) || item.count ) {

		sink_put ( sink, L"(" );
		print_arguments ( state, sink, item, 0, item.count );
		sink_put ( sink, L")" );

	}

	if ( item.flags & node_initialized )
		print_initializer ( state, sink, item.c );

}

void decompiler::managed::print_call ( const method_state& state, text_sink& sink, int32_t node, int32_t parent ) {

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];
	auto arg = [ & ] ( int32_t index ) {

		return state.arguments [ static_cast < size_t > ( item.first + index ) ];

	};

	switch ( item.shape ) {

		case call_shape::GETTER:
			print_receiver ( state, sink, item.a, item.member.owner );
			print_member_name ( state, sink, item, syntax::FUNCTION );
			return;

		case call_shape::SETTER:
			print_receiver ( state, sink, item.a, item.member.owner );
			print_member_name ( state, sink, item, syntax::FUNCTION );
			sink_put ( sink, L" = " );
			print_node ( state, sink, arg ( 0 ), 1 );
			return;

		case call_shape::INDEX_GET:
		case call_shape::INDEX_SET: {

			int32_t keys = item.shape == call_shape::INDEX_SET ? item.count - 1 : item.count;

			if ( item.a >= 0 && state.nodes [ static_cast < size_t > ( item.a ) ].kind == node_kind::ADDRESS )
				print_node ( state, sink, state.nodes [ static_cast < size_t > ( item.a ) ].a, 14 );
			else
				print_node ( state, sink, item.a, 14 );

			sink_put ( sink, L"[" );
			print_arguments ( state, sink, item, 0, keys );
			sink_put ( sink, L"]" );

			if ( item.shape == call_shape::INDEX_SET ) {

				sink_put ( sink, L" = " );
				print_node ( state, sink, arg ( item.count - 1 ), 1 );

			}

			return;

		}

		case call_shape::EVENT_ADD:
		case call_shape::EVENT_REMOVE:
			print_receiver ( state, sink, item.a, item.member.owner );
			print_member_name ( state, sink, item, syntax::GLOBAL );
			sink_put ( sink, item.shape == call_shape::EVENT_ADD ? L" += " : L" -= " );
			print_node ( state, sink, arg ( 0 ), 1 );
			return;

		case call_shape::OPERATOR: {

			int32_t own = op_precedence ( item.op );

			if ( own < parent )
				sink_put ( sink, L"(" );

			if ( item.count == 1 ) {

				sink_put ( sink, op_text ( item.op ), syntax::OPERATOR );
				print_node ( state, sink, arg ( 0 ), 13 );

			} else {

				print_node ( state, sink, arg ( 0 ), own );
				sink_put ( sink, op_text ( item.op ), syntax::OPERATOR );
				print_node ( state, sink, arg ( 1 ), own + 1 );

			}

			if ( own < parent )
				sink_put ( sink, L")" );

			return;

		}

		case call_shape::IMPLICIT:
			print_node ( state, sink, arg ( 0 ), parent );
			return;

		case call_shape::EXPLICIT:

			if ( parent > 13 )
				sink_put ( sink, L"(" );

			sink_put ( sink, L"(" );
			print_type ( state, sink, item.type );
			sink_put ( sink, L")" );
			print_node ( state, sink, arg ( 0 ), 13 );

			if ( parent > 13 )
				sink_put ( sink, L")" );

			return;

		case call_shape::CONCAT:

			if ( parent > 11 )
				sink_put ( sink, L"(" );

			for ( int32_t i = 0; i < item.count; i++ ) {

				if ( i )
					sink_put ( sink, L" + ", syntax::OPERATOR );

				print_node ( state, sink, arg ( i ), i ? 12 : 11 );

			}

			if ( parent > 11 )
				sink_put ( sink, L")" );

			return;

		case call_shape::BASE_CTOR:
		case call_shape::THIS_CTOR:
			sink_put ( sink, item.shape == call_shape::BASE_CTOR ? L"base" : L"this", syntax::KEYWORD, item.target );
			sink_put ( sink, L"(" );
			print_arguments ( state, sink, item, 0, item.count );
			sink_put ( sink, L")" );
			return;

		case call_shape::INVOKE:
			print_node ( state, sink, item.a, 14 );
			sink_put ( sink, L"(" );
			print_arguments ( state, sink, item, 0, item.count );
			sink_put ( sink, L")" );
			return;

		default:
			break;

	}

	print_receiver ( state, sink, item.a, item.member.owner );
	print_member_name ( state, sink, item, syntax::FUNCTION );
	print_generic_args ( state, sink, item.member );
	sink_put ( sink, L"(" );
	print_arguments ( state, sink, item, 0, item.count );
	sink_put ( sink, L")" );

}

void decompiler::managed::print_node ( const method_state& state, text_sink& sink, int32_t node, int32_t parent ) {

	if ( node < 0 ) {

		sink_put ( sink, L"?" );

		return;

	}

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];
	bool overflow = overflow_operator ( item );

	if ( overflow != ( sink.checked_depth > 0 ) && ( item.kind == node_kind::BINARY || item.kind == node_kind::CONVERT ) ) {

		bool arithmetic = item.kind == node_kind::BINARY && ( item.op == op_kind::ADD || item.op == op_kind::SUB || item.op == op_kind::MUL ) && is_integer ( item.type.kind );
		bool narrowing = item.kind == node_kind::CONVERT && !implicit_widening ( convert_source ( state, item ), item.type.kind ) && is_integer ( item.type.kind );

		if ( arithmetic || narrowing ) {

			print_checked ( state, sink, node, overflow );

			return;

		}

	}

	int32_t own = precedence ( state, node );
	bool passthrough = item.kind == node_kind::BOX || ( item.kind == node_kind::CONVERT && implicit_widening ( convert_source ( state, item ), item.type.kind ) );

	if ( item.kind == node_kind::DEREF && item.a >= 0 )
		passthrough = state.nodes [ static_cast < size_t > ( item.a ) ].kind == node_kind::ADDRESS || node_value ( state, item.a ) == value_kind::BYREF;

	bool wrap = own < parent && item.kind != node_kind::CALL && !passthrough;

	if ( wrap )
		sink_put ( sink, L"(" );

	switch ( item.kind ) {

		case node_kind::INT:
		case node_kind::LONG:
		case node_kind::REAL:
		case node_kind::FLOAT:
			print_number ( state, sink, item );
			break;

		case node_kind::CHAR:
			print_char ( sink, item.value );
			break;

		case node_kind::BOOL:
			sink_put ( sink, item.value ? L"true" : L"false", syntax::KEYWORD );
			break;

		case node_kind::STRING: {

			base::writer text;

			loader::clr::string_text ( *state.source, item.token, text, 1700 );
			sink_put ( sink, text.text ( ), syntax::STRING );

			break;

		}

		case node_kind::NULL_REF:
			sink_put ( sink, L"null", syntax::KEYWORD );
			break;

		case node_kind::SELF:
			sink_put ( sink, L"this", syntax::KEYWORD );
			break;

		case node_kind::BASE:
			sink_put ( sink, L"base", syntax::KEYWORD );
			break;

		case node_kind::ARG:
		case node_kind::LOCAL:
		case node_kind::SLOT:
		case node_kind::TEMP:
		case node_kind::CATCH_VALUE:
			print_variable ( state, sink, item );
			break;

		case node_kind::UNARY:
			sink_put ( sink, op_text ( item.op ), syntax::OPERATOR );
			print_node ( state, sink, item.a, 13 );
			break;

		case node_kind::BINARY:
		case node_kind::COMPARE:
			print_node ( state, sink, item.a, own );
			sink_put ( sink, op_text ( item.op ), syntax::OPERATOR );
			print_node ( state, sink, item.b, own + 1 );
			break;

		case node_kind::LOGIC_NOT:
			sink_put ( sink, L"!", syntax::OPERATOR );
			print_node ( state, sink, item.a, 13 );
			break;

		case node_kind::AND_ALSO:
		case node_kind::OR_ELSE:
			print_node ( state, sink, item.a, own );
			sink_put ( sink, item.kind == node_kind::AND_ALSO ? L" && " : L" || ", syntax::OPERATOR );
			print_node ( state, sink, item.b, own + 1 );
			break;

		case node_kind::TERNARY:

			if ( is_null_test ( state, item.a, item.b ) && item.b >= 0 && cache_field ( state, state.nodes [ static_cast < size_t > ( item.b ) ] ) ) {

				print_node ( state, sink, item.c, parent );

				break;

			}

			if ( is_null_test ( state, item.a, item.b ) ) {

				print_node ( state, sink, item.b, 3 );
				sink_put ( sink, L" ?? ", syntax::OPERATOR );
				print_node ( state, sink, item.c, 2 );

				break;

			}

			print_node ( state, sink, item.a, 3 );
			sink_put ( sink, L" ? ", syntax::OPERATOR );
			print_node ( state, sink, item.b, 3 );
			sink_put ( sink, L" : ", syntax::OPERATOR );
			print_node ( state, sink, item.c, 2 );
			break;

		case node_kind::CALL:
			print_call ( state, sink, node, parent );
			break;

		case node_kind::NEW_OBJECT:
		case node_kind::NEW_ARRAY:
			print_new ( state, sink, node );
			break;

		case node_kind::FIELD:
			print_receiver ( state, sink, item.a, item.member.owner );
			print_member_name ( state, sink, item, syntax::GLOBAL );
			break;

		case node_kind::STATIC_FIELD:
			print_receiver ( state, sink, -1, item.member.owner );
			print_member_name ( state, sink, item, syntax::GLOBAL );
			break;

		case node_kind::ELEMENT:
			print_node ( state, sink, item.a, 14 );
			sink_put ( sink, L"[" );
			print_node ( state, sink, item.b, 1 );
			sink_put ( sink, L"]" );
			break;

		case node_kind::LENGTH:
			print_node ( state, sink, item.a, 14 );
			sink_put ( sink, L".Length" );
			break;

		case node_kind::CAST: {

			const il_node& inner = state.nodes [ static_cast < size_t > ( item.a ) ];
			base::writer member;

			if ( ( inner.kind == node_kind::INT || inner.kind == node_kind::LONG ) && enum_member ( state, item.type, inner.value, member ) ) {

				sink_put ( sink, member.text ( ), syntax::GLOBAL );

				break;

			}

			sink_put ( sink, L"(" );
			print_type ( state, sink, item.type );
			sink_put ( sink, L")" );
			print_node ( state, sink, item.a, 13 );

			break;

		}

		case node_kind::AS:
		case node_kind::IS:
			print_node ( state, sink, item.a, 10 );
			sink_put ( sink, item.kind == node_kind::AS ? L" as " : L" is ", syntax::KEYWORD );
			print_token_type ( state, sink, item.token );
			break;

		case node_kind::CONVERT: {

			value_kind source = convert_source ( state, item );

			if ( implicit_widening ( source, item.type.kind ) ) {

				if ( source != node_value ( state, item.a ) ) {

					sink_put ( sink, L"(" );
					sink_put ( sink, keyword_name ( source ), syntax::TYPE );
					sink_put ( sink, L")" );
					print_node ( state, sink, item.a, 13 );

				} else
					print_node ( state, sink, item.a, parent );

				break;

			}

			sink_put ( sink, L"(" );
			sink_put ( sink, keyword_name ( item.type.kind ), syntax::TYPE );
			sink_put ( sink, L")" );

			if ( source != node_value ( state, item.a ) ) {

				sink_put ( sink, L"(" );
				sink_put ( sink, keyword_name ( source ), syntax::TYPE );
				sink_put ( sink, L")" );

			}

			print_node ( state, sink, item.a, 13 );

			break;

		}

		case node_kind::CAPTURED: {

			const captured_var* entry = item.value >= 0 && item.value < state.captured.count ( ) ? &state.captured [ static_cast < size_t > ( item.value ) ] : nullptr;

			if ( entry && entry->self )
				sink_put ( sink, L"this", syntax::KEYWORD );
			else if ( entry && entry->mapped >= 0 )
				print_node ( state, sink, entry->mapped, parent );
			else
				print_variable ( state, sink, item );

			break;

		}

		case node_kind::AWAIT:
			sink_put ( sink, L"await ", syntax::KEYWORD );
			print_node ( state, sink, item.a, 13 );
			break;

		case node_kind::LAMBDA:
			print_node ( state, sink, item.a, parent );
			break;

		case node_kind::BOX:
			print_node ( state, sink, item.a, parent );
			break;

		case node_kind::ADDRESS:
			sink_put ( sink, L"ref ", syntax::KEYWORD );
			print_node ( state, sink, item.a, 13 );
			break;

		case node_kind::DEREF: {

			const il_node& inner = state.nodes [ static_cast < size_t > ( item.a ) ];

			if ( inner.kind == node_kind::ADDRESS )
				print_node ( state, sink, inner.a, parent );
			else if ( inner.type.kind == value_kind::BYREF )
				print_node ( state, sink, item.a, parent );
			else {

				sink_put ( sink, L"*", syntax::OPERATOR );
				print_node ( state, sink, item.a, 13 );

			}

			break;

		}

		case node_kind::TYPE_OF:
			sink_put ( sink, L"typeof", syntax::KEYWORD );
			sink_put ( sink, L"(" );
			print_token_type ( state, sink, item.token );
			sink_put ( sink, L")" );
			break;

		case node_kind::TOKEN: {

			base::writer text;

			loader::clr::member_name ( *state.source, item.token, text );
			sink_put ( sink, ( item.token >> 24 ) == 0x04 ? L"fieldof" : L"methodof", syntax::KEYWORD );
			sink_put ( sink, L"(" );
			sink_put ( sink, text.text ( ), syntax::GLOBAL );
			sink_put ( sink, L")" );

			break;

		}

		case node_kind::SIZE_OF:
			sink_put ( sink, L"sizeof", syntax::KEYWORD );
			sink_put ( sink, L"(" );
			print_token_type ( state, sink, item.token );
			sink_put ( sink, L")" );
			break;

		case node_kind::DEFAULT:
			sink_put ( sink, L"default", syntax::KEYWORD );
			sink_put ( sink, L"(" );
			print_token_type ( state, sink, item.token );
			sink_put ( sink, L")" );
			break;

		case node_kind::FUNCTION:
			print_function ( state, sink, item, -1 );
			break;

		case node_kind::STACK_ALLOC:
			sink_put ( sink, L"stackalloc ", syntax::KEYWORD );
			sink_put ( sink, L"byte", syntax::TYPE );
			sink_put ( sink, L"[" );
			print_node ( state, sink, item.a, 1 );
			sink_put ( sink, L"]" );
			break;

		case node_kind::ARG_LIST:
			sink_put ( sink, L"__arglist", syntax::KEYWORD );
			break;

		case node_kind::CALL_INDIRECT:
			sink_put ( sink, L"calli", syntax::KEYWORD );
			sink_put ( sink, L"(" );
			print_node ( state, sink, item.a, 1 );

			if ( item.count )
				sink_put ( sink, L", " );

			print_arguments ( state, sink, item, 0, item.count );
			sink_put ( sink, L")" );
			break;

		case node_kind::INTRINSIC: {

			base::writer text;

			if ( item.name )
				loader::clr::put_utf8 ( text, item.name );

			sink_put ( sink, text.text ( ), syntax::KEYWORD );
			sink_put ( sink, L"(" );
			print_arguments ( state, sink, item, 0, item.count );
			sink_put ( sink, L")" );

			break;

		}

	}

	if ( wrap )
		sink_put ( sink, L")" );

}

bool decompiler::managed::overflow_operator ( const il_node& item ) {

	return ( item.kind == node_kind::BINARY || item.kind == node_kind::CONVERT ) && ( item.flags & node_checked );

}

void decompiler::managed::print_checked ( const method_state& state, text_sink& sink, int32_t node, bool checked ) {

	int32_t saved = sink.checked_depth;

	sink_put ( sink, checked ? L"checked" : L"unchecked", syntax::KEYWORD );
	sink_put ( sink, L"(" );
	sink.checked_depth = checked ? 1 : 0;
	print_node ( state, sink, node, 1 );
	sink.checked_depth = saved;
	sink_put ( sink, L")" );

}

bool decompiler::managed::cache_field ( const method_state& state, const il_node& item ) {

	if ( item.kind != node_kind::STATIC_FIELD || !item.name )
		return false;

	return starts_utf8 ( item.name, "<>9__" ) || starts_utf8 ( item.name, "CS$<>9__CachedAnonymousMethodDelegate" );

}

bool decompiler::managed::lambda_function ( const method_state& state, const il_node& function ) {

	if ( function.kind != node_kind::FUNCTION || function.member.method < 0 || !function.name || function.name [ 0 ] != '<' )
		return false;

	for ( int32_t i = 1; function.name [ i ] && i < 400; i++ ) {

		if ( function.name [ i ] == '>' )
			return function.name [ i + 1 ] == 'b' && function.name [ i + 2 ] == '_' && function.name [ i + 3 ] == '_';

	}

	return false;

}

bool decompiler::managed::print_lambda ( const method_state& state, text_sink& sink, int32_t function, int32_t owner ) {

	const il_node& item = state.nodes [ static_cast < size_t > ( function ) ];

	if ( state.depth > 6 || !state.file )
		return false;

	method_state* lambda = new method_state ( );

	prepare_method ( *lambda, *state.source, *state.file, item.member.method );
	lambda->names = state.names;
	lambda->rename_key = state.rename_key ? state.rename_key : state.code;
	lambda->depth = state.depth + 1;
	lambda->display_self = display_type ( *state.source, lambda->owner );

	if ( !run_method ( *lambda ) ) {

		delete lambda;

		return false;

	}

	int32_t saved = sink.checked_depth;
	int32_t count = lambda->params.count ( );

	sink.checked_depth = 0;

	if ( count != 1 )
		sink_put ( sink, L"(" );

	for ( int32_t i = 0; i < count; i++ ) {

		base::writer name;

		if ( i )
			sink_put ( sink, L", " );

		param_label ( *lambda, i + ( lambda->has_this ? 1 : 0 ), name );
		sink_put ( sink, name.text ( ), syntax::PARAMETER );

	}

	if ( count != 1 )
		sink_put ( sink, L")" );

	sink_put ( sink, L" => " );

	base::list < int32_t > items;

	real_items ( *lambda, lambda->body, items );

	const cs_statement* only = items.count ( ) == 1 ? &lambda->statements [ static_cast < size_t > ( items [ 0 ] ) ] : nullptr;
	bool simple = only && only->kind == statement_kind::STEP && ( ( only->step.kind == step_kind::RETURN && only->step.value >= 0 ) || ( only->step.kind == step_kind::EXPRESSION && lambda->result.kind == value_kind::NOTHING ) );

	if ( simple )
		print_node ( *lambda, sink, only->step.value, 1 );
	else if ( items.empty ( ) )
		sink_put ( sink, L"{ }" );
	else {

		uint64_t address = lambda->code;

		sink_end ( sink );
		sink_line ( sink, L"{", syntax::PLAIN, address );
		sink.indent++;
		print_body ( *lambda, sink );
		sink.indent--;
		sink_begin ( sink, address );
		sink_put ( sink, L"}" );

	}

	sink.checked_depth = saved;

	if ( sink.out ) {

		sink.out->instructions += lambda->code_items.count ( );
		sink.out->blocks += lambda->blocks.count ( );

		for ( uint8_t flag : lambda->labeled )
			sink.out->gotos += flag ? 1 : 0;

	}

	delete lambda;

	return true;

}

void decompiler::managed::print_string_label ( const method_state& state, text_sink& sink, uint32_t token ) {

	if ( !token ) {

		sink_put ( sink, L"null", syntax::KEYWORD );

		return;

	}

	base::writer text;

	loader::clr::string_text ( *state.source, token, text, 1700 );
	sink_put ( sink, text.text ( ), syntax::STRING );

}
