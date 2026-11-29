#include "decompiler/managed/statements/statements.h"
#include "decompiler/managed/types/types.h"
#include "decompiler/managed/refine/refine.h"
#include "decompiler/managed/structure/structure.h"
#include "decompiler/managed/closures/closures.h"

uint8_t* decompiler::managed::seen_flag ( declaration_plan& plan, const il_node& item ) {

	int32_t family = item.kind == node_kind::LOCAL ? 0 : ( item.kind == node_kind::TEMP ? 1 : ( item.kind == node_kind::SLOT ? 2 : ( item.kind == node_kind::CAPTURED ? 3 : -1 ) ) );

	if ( family < 0 || item.value < 0 || item.value > 1000000 )
		return nullptr;

	base::list < uint8_t >& flags = plan.seen [ family ];

	if ( item.value >= flags.count ( ) ) {

		while ( flags.count ( ) <= item.value )
			flags.push ( 0 );

	}

	return &flags [ static_cast < size_t > ( item.value ) ];

}

bool decompiler::managed::declared_capture ( const method_state& state, const il_node& item ) {

	if ( item.value < 0 || item.value >= state.captured.count ( ) )
		return false;

	const captured_var& entry = state.captured [ static_cast < size_t > ( item.value ) ];

	return entry.declare && entry.mapped < 0 && !entry.self && !entry.parameter;

}

decompiler::managed::sig_type decompiler::managed::variable_type ( const method_state& state, const il_node& item ) {

	if ( item.kind == node_kind::CAPTURED && item.value >= 0 && item.value < state.captured.count ( ) )
		return state.captured [ static_cast < size_t > ( item.value ) ].type;


	if ( item.kind == node_kind::LOCAL && item.value >= 0 && item.value < state.locals.count ( ) )
		return state.locals [ static_cast < size_t > ( item.value ) ];

	if ( item.kind == node_kind::TEMP && item.value >= 0 && item.value < state.temps.count ( ) )
		return state.temps [ static_cast < size_t > ( item.value ) ];

	if ( item.kind == node_kind::SLOT && item.value >= 0 && item.value < state.slots.count ( ) )
		return state.slots [ static_cast < size_t > ( item.value ) ];

	return item.type;

}

void decompiler::managed::plan_node ( const method_state& state, declaration_plan& plan, int32_t node ) {

	if ( node < 0 )
		return;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	if ( item.kind == node_kind::CAPTURED && !declared_capture ( state, item ) )
		return;

	if ( item.kind == node_kind::LOCAL && display_local ( state, item.value ) )
		return;

	uint8_t* flag = seen_flag ( plan, item );

	if ( flag ) {

		if ( !*flag ) {

			*flag = 1;
			plan.top.push ( node );

		}

		return;

	}

	plan_node ( state, plan, item.a );
	plan_node ( state, plan, item.b );

	if ( item.kind == node_kind::NEW_OBJECT || item.kind == node_kind::NEW_ARRAY ) {

		for ( int32_t at = item.c; at >= 0; at = state.nodes [ static_cast < size_t > ( at ) ].b )
			plan_node ( state, plan, state.nodes [ static_cast < size_t > ( at ) ].a );

	} else
		plan_node ( state, plan, item.c );

	for ( int32_t i = 0; i < item.count; i++ )
		plan_node ( state, plan, state.arguments [ static_cast < size_t > ( item.first + i ) ] );

}

bool decompiler::managed::plan_target ( const method_state& state, declaration_plan& plan, int32_t node, int32_t statement, bool allow ) {

	if ( node < 0 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	if ( item.kind == node_kind::CAPTURED && !declared_capture ( state, item ) )
		return false;

	uint8_t* flag = seen_flag ( plan, item );

	if ( !flag ) {

		plan_node ( state, plan, node );

		return false;

	}

	if ( *flag )
		return false;

	*flag = 1;

	if ( allow ) {

		plan.inline_at [ static_cast < size_t > ( statement ) ] = 1;

		return true;

	}

	plan.top.push ( node );

	return false;

}

void decompiler::managed::plan_statement ( const method_state& state, declaration_plan& plan, int32_t statement, bool root ) {

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

	switch ( item.kind ) {

		case statement_kind::STEP:

			if ( item.step.kind == step_kind::STORE ) {

				plan_node ( state, plan, item.step.value );
				plan_target ( state, plan, item.step.target, statement, root );

			} else {

				plan_node ( state, plan, item.step.value );
				plan_node ( state, plan, item.step.target );

			}

			break;

		case statement_kind::IF:
			plan_node ( state, plan, item.condition );
			plan_list ( state, plan, item.body, false );
			plan_list ( state, plan, item.other, false );
			break;

		case statement_kind::WHILE:
			plan_node ( state, plan, item.condition );
			plan_list ( state, plan, item.body, false );
			break;

		case statement_kind::DO_WHILE:
			plan_list ( state, plan, item.body, false );
			plan_node ( state, plan, item.condition );
			break;

		case statement_kind::FOR: {

			const cs_statement& init = state.statements [ static_cast < size_t > ( item.init ) ];

			plan_node ( state, plan, init.step.value );
			plan_target ( state, plan, init.step.target, item.init, true );
			plan_node ( state, plan, item.condition );
			plan_list ( state, plan, item.body, false );
			plan_statement ( state, plan, item.next, false );

			break;

		}

		case statement_kind::SWITCH:

			plan_node ( state, plan, item.condition );

			for ( int32_t s = 0; s < item.section_count; s++ )
				plan_list ( state, plan, state.sections [ static_cast < size_t > ( item.first_section + s ) ].body, false );

			break;

		case statement_kind::FOREACH:
		case statement_kind::USING:
		case statement_kind::LOCK:

			plan_node ( state, plan, item.condition );

			if ( item.kind != statement_kind::LOCK && item.step.target >= 0 ) {

				uint8_t* flag = seen_flag ( plan, state.nodes [ static_cast < size_t > ( item.step.target ) ] );

				if ( flag )
					*flag = 1;

			}

			plan_list ( state, plan, item.body, false );

			break;

		case statement_kind::TRY:

			plan_list ( state, plan, item.body, false );

			for ( int32_t c = 0; c < item.catch_count; c++ ) {

				const cs_catch& part = state.catches [ static_cast < size_t > ( item.first_catch + c ) ];

				if ( part.variable >= 0 ) {

					il_node probe;

					probe.kind = node_kind::LOCAL;
					probe.value = part.variable;

					uint8_t* flag = seen_flag ( plan, probe );

					if ( flag )
						*flag = 1;

				}

				plan_node ( state, plan, part.filter );
				plan_list ( state, plan, part.body, false );

			}

			break;

		default:
			break;

	}

}

void decompiler::managed::plan_list ( const method_state& state, declaration_plan& plan, int32_t list, bool root ) {

	if ( list < 0 )
		return;

	for ( int32_t statement : state.lists [ static_cast < size_t > ( list ) ].items )
		plan_statement ( state, plan, statement, root );

}

void decompiler::managed::plan_declarations ( method_state& state, declaration_plan& plan ) {

	plan.inline_at.fill ( static_cast < size_t > ( state.statements.count ( ) ), 0 );
	plan_list ( state, plan, state.body, true );

}

void decompiler::managed::print_label ( const method_state& state, text_sink& sink, int32_t block ) {

	base::writer text;

	text.add ( L"IL_" ).hex ( state.blocks [ static_cast < size_t > ( block ) ].start, 4 );
	sink_put ( sink, text.text ( ), syntax::LABEL );

}

void decompiler::managed::print_store ( const method_state& state, text_sink& sink, const declaration_plan& plan, int32_t statement ) {

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];
	int32_t target = item.step.target;
	int32_t value = item.step.value;
	const il_node& stored = state.nodes [ static_cast < size_t > ( value ) ];

	if ( plan.inline_at [ static_cast < size_t > ( statement ) ] ) {

		print_type ( state, sink, variable_type ( state, state.nodes [ static_cast < size_t > ( target ) ] ) );
		sink_put ( sink, L" " );
		print_node ( state, sink, target, 1 );
		sink_put ( sink, L" = " );
		print_node ( state, sink, value, 1 );

		return;

	}

	if ( stored.kind == node_kind::BINARY && same_node ( state, stored.a, target ) && stored.op != op_kind::NONE && !( stored.flags & node_checked ) ) {

		const il_node& right = state.nodes [ static_cast < size_t > ( stored.b ) ];

		if ( ( stored.op == op_kind::ADD || stored.op == op_kind::SUB ) && ( right.kind == node_kind::INT || right.kind == node_kind::LONG ) && right.value == 1 ) {

			print_node ( state, sink, target, 14 );
			sink_put ( sink, stored.op == op_kind::ADD ? L"++" : L"--", syntax::OPERATOR );

			return;

		}

		const wchar_t* text = op_text ( stored.op );
		wchar_t compound [ 8 ];
		int32_t length = 0;

		for ( int32_t i = 0; text [ i ] && length < 5; i++ ) {

			if ( text [ i ] != L' ' )
				compound [ length++ ] = text [ i ];

		}

		compound [ length++ ] = L'=';
		compound [ length ] = 0;
		print_node ( state, sink, target, 1 );
		sink_put ( sink, L" " );
		sink_put ( sink, compound, syntax::OPERATOR );
		sink_put ( sink, L" " );
		print_node ( state, sink, stored.b, 1 );

		return;

	}

	if ( stored.kind == node_kind::CALL && stored.shape == call_shape::CONCAT && stored.count == 2 && same_node ( state, state.arguments [ static_cast < size_t > ( stored.first ) ], target ) ) {

		print_node ( state, sink, target, 1 );
		sink_put ( sink, L" += ", syntax::OPERATOR );
		print_node ( state, sink, state.arguments [ static_cast < size_t > ( stored.first + 1 ) ], 1 );

		return;

	}

	print_node ( state, sink, target, 1 );
	sink_put ( sink, L" = " );
	print_node ( state, sink, value, 1 );

}

void decompiler::managed::print_step ( const method_state& state, text_sink& sink, const declaration_plan& plan, int32_t statement, bool terminate ) {

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

	switch ( item.step.kind ) {

		case step_kind::STORE:
			print_store ( state, sink, plan, statement );
			break;

		case step_kind::RETURN:

			sink_put ( sink, L"return", syntax::CONTROL );

			if ( item.step.value >= 0 ) {

				sink_put ( sink, L" " );
				print_node ( state, sink, item.step.value, 1 );

			}

			break;

		case step_kind::THROW:
			sink_put ( sink, L"throw", syntax::CONTROL );
			sink_put ( sink, L" " );
			print_node ( state, sink, item.step.value, 1 );
			break;

		case step_kind::RETHROW:
			sink_put ( sink, L"throw", syntax::CONTROL );
			break;

		case step_kind::YIELD_RETURN:
			sink_put ( sink, L"yield", syntax::CONTROL );
			sink_put ( sink, L" " );
			sink_put ( sink, L"return", syntax::CONTROL );
			sink_put ( sink, L" " );
			print_node ( state, sink, item.step.value, 1 );
			break;

		case step_kind::YIELD_BREAK:
			sink_put ( sink, L"yield", syntax::CONTROL );
			sink_put ( sink, L" " );
			sink_put ( sink, L"break", syntax::CONTROL );
			break;

		default:
			print_node ( state, sink, item.step.value, 1 );
			break;

	}

	if ( terminate )
		sink_put ( sink, L";" );

}

void decompiler::managed::print_block ( const method_state& state, text_sink& sink, const declaration_plan& plan, int32_t list, uint64_t address ) {

	sink_line ( sink, L"{", syntax::PLAIN, address );
	sink.indent++;
	print_list ( state, sink, plan, list );
	sink.indent--;
	sink_line ( sink, L"}", syntax::PLAIN, address );

}

void decompiler::managed::print_if ( const method_state& state, text_sink& sink, const declaration_plan& plan, int32_t statement, bool chained ) {

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

	sink_begin ( sink, item.address );

	if ( chained ) {

		sink_put ( sink, L"else", syntax::CONTROL );
		sink_put ( sink, L" " );

	}

	sink_put ( sink, L"if", syntax::CONTROL );
	sink_put ( sink, L" (" );
	print_node ( state, sink, item.condition, 1 );
	sink_put ( sink, L")" );
	sink_end ( sink );
	print_block ( state, sink, plan, item.body, item.address );

	if ( item.other < 0 )
		return;

	int32_t only = -1;

	if ( only_statement ( state, item.other, statement_kind::IF, only ) ) {

		print_if ( state, sink, plan, only, true );

		return;

	}

	sink_line ( sink, L"else", syntax::CONTROL, item.address );
	print_block ( state, sink, plan, item.other, item.address );

}

void decompiler::managed::print_catch ( const method_state& state, text_sink& sink, const declaration_plan& plan, const cs_catch& part ) {

	sink_begin ( sink, part.address );

	if ( part.kind == scope_kind::FINALLY ) {

		sink_put ( sink, L"finally", syntax::CONTROL );
		sink_end ( sink );
		print_block ( state, sink, plan, part.body, part.address );

		return;

	}

	if ( part.kind == scope_kind::FAULT ) {

		sink_put ( sink, L"catch", syntax::CONTROL );
		sink_end ( sink );
		sink_line ( sink, L"{", syntax::PLAIN, part.address );
		sink.indent++;
		print_list ( state, sink, plan, part.body );

		if ( !ends_flow ( state, part.body ) ) {

			sink_begin ( sink, part.address );
			sink_put ( sink, L"throw", syntax::CONTROL );
			sink_put ( sink, L";" );
			sink_end ( sink );

		}

		sink.indent--;
		sink_line ( sink, L"}", syntax::PLAIN, part.address );

		return;

	}

	sink_put ( sink, L"catch", syntax::CONTROL );

	bool typed = part.type && !type_is ( *state.source, part.type, "System", "Object" );

	if ( typed || part.variable >= 0 || part.named || part.kind == scope_kind::FILTER_HANDLER ) {

		sink_put ( sink, L" (" );

		if ( part.type )
			print_token_type ( state, sink, part.type );
		else
			sink_put ( sink, L"object", syntax::TYPE );

		if ( part.variable >= 0 ) {

			base::writer name;

			name.add ( L" V_" ).number ( part.variable );
			sink_put ( sink, name.text ( ), syntax::LOCAL );

		} else if ( part.named )
			sink_put ( sink, L" ex", syntax::LOCAL );

		sink_put ( sink, L")" );

	}

	if ( part.kind == scope_kind::FILTER_HANDLER ) {

		sink_put ( sink, L" " );
		sink_put ( sink, L"when", syntax::KEYWORD );
		sink_put ( sink, L" (" );

		if ( part.filter >= 0 )
			print_node ( state, sink, part.filter, 1 );
		else
			sink_put ( sink, L"/* filter */", syntax::COMMENT );

		sink_put ( sink, L")" );

	}

	sink_end ( sink );
	print_block ( state, sink, plan, part.body, part.address );

}

void decompiler::managed::print_statement ( const method_state& state, text_sink& sink, const declaration_plan& plan, int32_t statement, bool last ) {

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

	switch ( item.kind ) {

		case statement_kind::LABEL:

			if ( !state.labeled [ static_cast < size_t > ( item.block ) ] )
				return;

			sink_begin ( sink, item.address );
			print_label ( state, sink, item.block );
			sink_put ( sink, L":" );
			sink_end ( sink );

			if ( last )
				sink_line ( sink, L";", syntax::PLAIN, item.address );

			return;

		case statement_kind::STEP:
			sink_begin ( sink, item.address );
			print_step ( state, sink, plan, statement, true );
			sink_end ( sink );
			return;

		case statement_kind::GOTO:
			sink_begin ( sink, item.address );
			sink_put ( sink, L"goto", syntax::CONTROL );
			sink_put ( sink, L" " );
			print_label ( state, sink, item.block );
			sink_put ( sink, L";" );
			sink_end ( sink );
			return;

		case statement_kind::BREAK:
		case statement_kind::CONTINUE:
			sink_begin ( sink, item.address );
			sink_put ( sink, item.kind == statement_kind::BREAK ? L"break" : L"continue", syntax::CONTROL );
			sink_put ( sink, L";" );
			sink_end ( sink );
			return;

		case statement_kind::IF:
			print_if ( state, sink, plan, statement, false );
			return;

		case statement_kind::WHILE:
			sink_begin ( sink, item.address );
			sink_put ( sink, L"while", syntax::CONTROL );
			sink_put ( sink, L" (" );

			if ( item.condition >= 0 )
				print_node ( state, sink, item.condition, 1 );
			else
				sink_put ( sink, L"true", syntax::KEYWORD );

			sink_put ( sink, L")" );
			sink_end ( sink );
			print_block ( state, sink, plan, item.body, item.address );
			return;

		case statement_kind::DO_WHILE:
			sink_line ( sink, L"do", syntax::CONTROL, item.address );
			print_block ( state, sink, plan, item.body, item.address );
			sink_begin ( sink, item.address );
			sink_put ( sink, L"while", syntax::CONTROL );
			sink_put ( sink, L" (" );
			print_node ( state, sink, item.condition, 1 );
			sink_put ( sink, L");" );
			sink_end ( sink );
			return;

		case statement_kind::FOR:
			sink_begin ( sink, item.address );
			sink_put ( sink, L"for", syntax::CONTROL );
			sink_put ( sink, L" (" );
			print_step ( state, sink, plan, item.init, false );
			sink_put ( sink, L"; " );
			print_node ( state, sink, item.condition, 1 );
			sink_put ( sink, L"; " );
			print_step ( state, sink, plan, item.next, false );
			sink_put ( sink, L")" );
			sink_end ( sink );
			print_block ( state, sink, plan, item.body, item.address );
			return;

		case statement_kind::SWITCH: {

			sink_begin ( sink, item.address );
			sink_put ( sink, L"switch", syntax::CONTROL );
			sink_put ( sink, L" (" );
			print_node ( state, sink, item.condition, 1 );
			sink_put ( sink, L")" );
			sink_end ( sink );
			sink_line ( sink, L"{", syntax::PLAIN, item.address );

			for ( int32_t s = 0; s < item.section_count; s++ ) {

				const cs_section& section = state.sections [ static_cast < size_t > ( item.first_section + s ) ];

				sink.indent++;

				for ( int64_t label : section.labels ) {

					base::writer text;
					base::writer member;
					const sig_type& switched = state.nodes [ static_cast < size_t > ( item.condition ) ].type;

					sink_begin ( sink, item.address );
					sink_put ( sink, L"case", syntax::CONTROL );
					sink_put ( sink, L" " );

					if ( enum_member ( state, switched, label, member ) )
						sink_put ( sink, member.text ( ), syntax::GLOBAL );
					else if ( switched.kind == value_kind::CHAR ) {

						print_char ( sink, label );

					} else {

						put_integer ( text, label );
						sink_put ( sink, text.text ( ), syntax::NUMBER );

					}

					sink_put ( sink, L":" );
					sink_end ( sink );

				}

				for ( uint32_t label : section.strings ) {

					sink_begin ( sink, item.address );
					sink_put ( sink, L"case", syntax::CONTROL );
					sink_put ( sink, L" " );
					print_string_label ( state, sink, label );
					sink_put ( sink, L":" );
					sink_end ( sink );

				}

				if ( section.fallback ) {

					sink_begin ( sink, item.address );
					sink_put ( sink, L"default", syntax::CONTROL );
					sink_put ( sink, L":" );
					sink_end ( sink );

				}

				sink.indent++;
				print_list ( state, sink, plan, section.body );
				sink.indent -= 2;

			}

			sink_line ( sink, L"}", syntax::PLAIN, item.address );

			return;

		}

		case statement_kind::TRY:

			sink_line ( sink, L"try", syntax::CONTROL, item.address );
			print_block ( state, sink, plan, item.body, item.address );

			for ( int32_t c = 0; c < item.catch_count; c++ )
				print_catch ( state, sink, plan, state.catches [ static_cast < size_t > ( item.first_catch + c ) ] );

			return;

		case statement_kind::FOREACH:
			sink_begin ( sink, item.address );
			sink_put ( sink, L"foreach", syntax::CONTROL );
			sink_put ( sink, L" (" );
			print_type ( state, sink, variable_type ( state, state.nodes [ static_cast < size_t > ( item.step.target ) ] ) );
			sink_put ( sink, L" " );
			print_node ( state, sink, item.step.target, 1 );
			sink_put ( sink, L" " );
			sink_put ( sink, L"in", syntax::KEYWORD );
			sink_put ( sink, L" " );
			print_node ( state, sink, item.condition, 1 );
			sink_put ( sink, L")" );
			sink_end ( sink );
			print_block ( state, sink, plan, item.body, item.address );
			return;

		case statement_kind::USING:
		case statement_kind::LOCK: {

			int32_t at = statement;

			for ( int32_t guard = 0; guard < 32; guard++ ) {

				const cs_statement& part = state.statements [ static_cast < size_t > ( at ) ];
				int32_t inner = -1;

				sink_begin ( sink, part.address );
				sink_put ( sink, part.kind == statement_kind::LOCK ? L"lock" : L"using", syntax::CONTROL );
				sink_put ( sink, L" (" );

				if ( part.kind == statement_kind::USING && part.step.target >= 0 ) {

					print_type ( state, sink, variable_type ( state, state.nodes [ static_cast < size_t > ( part.step.target ) ] ) );
					sink_put ( sink, L" " );
					print_node ( state, sink, part.step.target, 1 );
					sink_put ( sink, L" = " );

				}

				print_node ( state, sink, part.condition, 1 );
				sink_put ( sink, L")" );
				sink_end ( sink );

				if ( part.kind == statement_kind::USING && only_statement ( state, part.body, statement_kind::USING, inner ) ) {

					at = inner;

					continue;

				}

				print_block ( state, sink, plan, part.body, part.address );

				break;

			}

			return;

		}

		default:
			return;

	}

}

void decompiler::managed::print_list ( const method_state& state, text_sink& sink, const declaration_plan& plan, int32_t list ) {

	if ( list < 0 )
		return;

	const base::list < int32_t >& items = state.lists [ static_cast < size_t > ( list ) ].items;
	int32_t last = -1;

	for ( int32_t i = 0; i < items.count ( ); i++ ) {

		if ( !hidden_label ( state, items [ static_cast < size_t > ( i ) ] ) )
			last = i;

	}

	for ( int32_t i = 0; i < items.count ( ); i++ )
		print_statement ( state, sink, plan, items [ static_cast < size_t > ( i ) ], i == last );

}

void decompiler::managed::print_body ( method_state& state, text_sink& sink ) {

	declaration_plan plan;

	plan_declarations ( state, plan );

	for ( int32_t node : plan.top ) {

		const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

		sink_begin ( sink, state.code );
		print_type ( state, sink, variable_type ( state, item ) );
		sink_put ( sink, L" " );
		print_variable ( state, sink, item );
		sink_put ( sink, L";" );
		sink_end ( sink );

	}

	if ( !plan.top.empty ( ) )
		sink_blank ( sink, state.code );

	print_list ( state, sink, plan, state.body );

}
