#include "decompiler/java/statements/statements.h"
#include "decompiler/java/expressions/expressions.h"
#include "decompiler/java/typing/typing.h"

void decompiler::java::print_declaration ( const method_state& state, text_sink& sink, int32_t variable ) {

	if ( variable >= 0 && variable < state.variables.count ( ) )
		print_type ( state, sink, state.variables [ static_cast < size_t > ( variable ) ].type );
	else
		sink_put ( sink, L"Object", syntax::TYPE );

	sink_put ( sink, L" " );
	print_variable ( state, sink, variable );

}

void decompiler::java::print_step_text ( const method_state& state, text_sink& sink, const step& item, int32_t declare ) {

	switch ( item.kind ) {

		case step_kind::STORE: {

			if ( declare >= 0 ) {

				print_declaration ( state, sink, declare );
				sink_put ( sink, L" = " );
				print_value ( state, sink, item.value, 2 );

				return;

			}

			const node* value = item.value >= 0 ? &node_at ( state, item.value ) : nullptr;

			if ( value && value->kind == node_kind::BINARY && ( value->flags & node_compound ) ) {

				print_node ( state, sink, item.target, 3 );
				sink_put ( sink, compound_text ( value->op ) );
				print_value ( state, sink, value->b, 2 );

				return;

			}

			print_node ( state, sink, item.target, 3 );
			sink_put ( sink, L" = " );
			print_value ( state, sink, item.value, 2 );

			return;

		}

		case step_kind::EXPRESSION:
			print_node ( state, sink, item.value, 0 );
			return;

		case step_kind::RETURN:
			sink_put ( sink, L"return", syntax::KEYWORD );

			if ( item.value >= 0 ) {

				sink_put ( sink, L" " );
				print_value ( state, sink, item.value, 0 );

			}

			return;

		case step_kind::THROW:
			sink_put ( sink, L"throw", syntax::KEYWORD );
			sink_put ( sink, L" " );
			print_node ( state, sink, item.value, 0 );
			return;

		case step_kind::MONITOR_ENTER:
		case step_kind::MONITOR_EXIT:
			sink_put ( sink, item.kind == step_kind::MONITOR_ENTER ? L"monitorenter" : L"monitorexit", syntax::KEYWORD );
			sink_put ( sink, L"(" );
			print_node ( state, sink, item.value, 0 );
			sink_put ( sink, L")" );
			return;

		case step_kind::COMMENT:
			sink_put ( sink, L"// ", syntax::COMMENT );
			sink_put ( sink, text_at ( state, item.target ), syntax::COMMENT );
			return;

	}

}

void decompiler::java::print_condition ( const method_state& state, text_sink& sink, int32_t condition ) {

	sink_put ( sink, L"(" );
	print_node ( state, sink, condition, 0 );
	sink_put ( sink, L")" );

}

void decompiler::java::print_label_name ( text_sink& sink, int32_t label ) {

	base::writer shown;

	shown.add ( L"loop" ).number ( label + 1 );
	sink_put ( sink, shown.text ( ), syntax::LABEL );

}

void decompiler::java::print_block_label ( text_sink& sink, int32_t block ) {

	base::writer shown;

	shown.add ( L"label_" ).number ( block );
	sink_put ( sink, shown.text ( ), syntax::LABEL );

}

void decompiler::java::open_block ( text_sink& sink ) {

	sink_put ( sink, L" {" );
	sink_end ( sink );
	sink.indent++;

}

void decompiler::java::close_block ( text_sink& sink, uint64_t address ) {

	sink.indent--;
	sink_begin ( sink, address );
	sink_put ( sink, L"}" );

}

void decompiler::java::print_if ( const method_state& state, text_sink& sink, const statement& item ) {

	sink_put ( sink, L"if", syntax::KEYWORD );
	sink_put ( sink, L" " );
	print_condition ( state, sink, item.condition );
	open_block ( sink );
	print_list ( state, sink, item.body );
	close_block ( sink, item.address );

	if ( item.other < 0 || state.lists [ static_cast < size_t > ( item.other ) ].items.empty ( ) ) {

		sink_end ( sink );

		return;

	}

	const statement_list& other = state.lists [ static_cast < size_t > ( item.other ) ];
	int32_t only = -1;
	int32_t real = 0;

	for ( int32_t entry : other.items ) {

		const statement& part = state.statements [ static_cast < size_t > ( entry ) ];

		if ( part.kind == statement_kind::LABEL && ( part.block < 0 || !state.labeled [ static_cast < size_t > ( part.block ) ] ) )
			continue;

		real++;
		only = entry;

	}

	sink_put ( sink, L" " );
	sink_put ( sink, L"else", syntax::KEYWORD );

	if ( real == 1 && state.statements [ static_cast < size_t > ( only ) ].kind == statement_kind::IF ) {

		sink_put ( sink, L" " );
		print_if ( state, sink, state.statements [ static_cast < size_t > ( only ) ] );

		return;

	}

	open_block ( sink );
	print_list ( state, sink, item.other );
	close_block ( sink, item.address );
	sink_end ( sink );

}

void decompiler::java::print_switch ( const method_state& state, text_sink& sink, const statement& item ) {

	java_type type = node_type ( state, item.condition );
	bool chars = type.kind == type_kind::CHAR && !type.dims;

	sink_put ( sink, L"switch", syntax::KEYWORD );
	sink_put ( sink, L" " );
	print_condition ( state, sink, item.condition );
	open_block ( sink );

	for ( int32_t s = 0; s < item.section_count; s++ ) {

		const switch_section& section = state.sections [ static_cast < size_t > ( item.first_section + s ) ];

		for ( int64_t key : section.keys ) {

			sink_begin ( sink, item.address );
			sink_put ( sink, L"case", syntax::KEYWORD );
			sink_put ( sink, L" " );

			if ( chars && key >= 0 && key < 0x10000 )
				print_char_literal ( sink, key );
			else {

				base::writer shown;

				put_integer ( shown, key );
				sink_put ( sink, shown.text ( ), syntax::NUMBER );

			}

			sink_put ( sink, L":" );
			sink_end ( sink );

		}

		if ( section.fallback ) {

			sink_begin ( sink, item.address );
			sink_put ( sink, L"default", syntax::KEYWORD );
			sink_put ( sink, L":" );
			sink_end ( sink );

		}

		sink.indent++;
		print_list ( state, sink, section.body );
		sink.indent--;

	}

	close_block ( sink, item.address );
	sink_end ( sink );

}

void decompiler::java::print_try ( const method_state& state, text_sink& sink, const statement& item ) {

	sink_put ( sink, L"try", syntax::KEYWORD );
	open_block ( sink );
	print_list ( state, sink, item.body );
	close_block ( sink, item.address );

	for ( int32_t c = 0; c < item.catch_count; c++ ) {

		const catch_clause& part = state.catches [ static_cast < size_t > ( item.first_catch + c ) ];

		sink_put ( sink, L" " );
		sink_put ( sink, L"catch", syntax::KEYWORD );
		sink_put ( sink, L" (" );

		for ( int32_t t = 0; t < part.types.count ( ); t++ ) {

			if ( t )
				sink_put ( sink, L" | " );

			print_type ( state, sink, part.types [ static_cast < size_t > ( t ) ] );

		}

		if ( part.types.empty ( ) )
			sink_put ( sink, L"Throwable", syntax::TYPE );

		sink_put ( sink, L" " );

		if ( part.variable >= 0 )
			print_variable ( state, sink, part.variable );
		else
			sink_put ( sink, L"e", syntax::LOCAL );

		sink_put ( sink, L")" );
		open_block ( sink );
		print_list ( state, sink, part.body );
		close_block ( sink, part.address );

	}

	if ( item.finally_body >= 0 ) {

		sink_put ( sink, L" " );
		sink_put ( sink, L"finally", syntax::KEYWORD );
		open_block ( sink );
		print_list ( state, sink, item.finally_body );
		close_block ( sink, item.address );

	}

	sink_end ( sink );

}

void decompiler::java::print_loop ( const method_state& state, text_sink& sink, const statement& item ) {

	if ( item.label >= 0 ) {

		print_label_name ( sink, item.label );
		sink_put ( sink, L": " );

	}

	switch ( item.kind ) {

		case statement_kind::WHILE:
			sink_put ( sink, L"while", syntax::KEYWORD );
			sink_put ( sink, L" " );

			if ( item.condition >= 0 )
				print_condition ( state, sink, item.condition );
			else {

				sink_put ( sink, L"(" );
				sink_put ( sink, L"true", syntax::KEYWORD );
				sink_put ( sink, L")" );

			}

			open_block ( sink );
			print_list ( state, sink, item.body );
			close_block ( sink, item.address );
			sink_end ( sink );

			return;

		case statement_kind::DO_WHILE:
			sink_put ( sink, L"do", syntax::KEYWORD );
			open_block ( sink );
			print_list ( state, sink, item.body );
			close_block ( sink, item.address );
			sink_put ( sink, L" " );
			sink_put ( sink, L"while", syntax::KEYWORD );
			sink_put ( sink, L" " );
			print_condition ( state, sink, item.condition );
			sink_put ( sink, L";" );
			sink_end ( sink );
			return;

		case statement_kind::FOR: {

			sink_put ( sink, L"for", syntax::KEYWORD );
			sink_put ( sink, L" (" );

			if ( item.init >= 0 ) {

				int32_t shown = 0;

				for ( int32_t entry : state.lists [ static_cast < size_t > ( item.init ) ].items ) {

					const statement& part = state.statements [ static_cast < size_t > ( entry ) ];

					if ( part.kind != statement_kind::STEP )
						continue;

					if ( shown++ )
						sink_put ( sink, L", " );

					print_step_text ( state, sink, part.item, part.variable );

				}

			}

			sink_put ( sink, L";" );

			if ( item.condition >= 0 ) {

				sink_put ( sink, L" " );
				print_node ( state, sink, item.condition, 0 );

			}

			sink_put ( sink, L";" );

			if ( item.update >= 0 ) {

				int32_t shown = 0;

				for ( int32_t entry : state.lists [ static_cast < size_t > ( item.update ) ].items ) {

					const statement& part = state.statements [ static_cast < size_t > ( entry ) ];

					if ( part.kind != statement_kind::STEP )
						continue;

					sink_put ( sink, shown++ ? L", " : L" " );
					print_step_text ( state, sink, part.item, -1 );

				}

			}

			sink_put ( sink, L")" );
			open_block ( sink );
			print_list ( state, sink, item.body );
			close_block ( sink, item.address );
			sink_end ( sink );

			return;

		}

		default:
			return;

	}

}

void decompiler::java::print_statement ( const method_state& state, text_sink& sink, int32_t index ) {

	const statement& item = state.statements [ static_cast < size_t > ( index ) ];

	switch ( item.kind ) {

		case statement_kind::LABEL:

			if ( item.block >= 0 && item.block < state.labeled.count ( ) && state.labeled [ static_cast < size_t > ( item.block ) ] ) {

				sink_begin ( sink, item.address );
				print_block_label ( sink, item.block );
				sink_put ( sink, L":" );
				sink_end ( sink );

			}

			return;

		case statement_kind::STEP:
			sink_begin ( sink, item.address );
			print_step_text ( state, sink, item.item, item.variable );
			sink_put ( sink, L";" );
			sink_end ( sink );
			return;

		case statement_kind::DECLARE:
			sink_begin ( sink, item.address );
			print_declaration ( state, sink, item.variable );
			sink_put ( sink, L";" );
			sink_end ( sink );
			return;

		case statement_kind::GOTO:
			sink_begin ( sink, item.address );
			sink_put ( sink, L"goto", syntax::KEYWORD );
			sink_put ( sink, L" " );
			print_block_label ( sink, item.block );
			sink_put ( sink, L";" );
			sink_end ( sink );
			return;

		case statement_kind::BREAK:
		case statement_kind::CONTINUE:
			sink_begin ( sink, item.address );
			sink_put ( sink, item.kind == statement_kind::BREAK ? L"break" : L"continue", syntax::KEYWORD );

			if ( item.label >= 0 ) {

				sink_put ( sink, L" " );
				print_label_name ( sink, item.label );

			}

			sink_put ( sink, L";" );
			sink_end ( sink );

			return;

		case statement_kind::IF:
			sink_begin ( sink, item.address );
			print_if ( state, sink, item );
			return;

		case statement_kind::WHILE:
		case statement_kind::DO_WHILE:
		case statement_kind::FOR:
			sink_begin ( sink, item.address );
			print_loop ( state, sink, item );
			return;

		case statement_kind::SWITCH:
			sink_begin ( sink, item.address );

			if ( item.label >= 0 ) {

				print_label_name ( sink, item.label );
				sink_put ( sink, L": " );

			}

			print_switch ( state, sink, item );

			return;

		case statement_kind::TRY:
			sink_begin ( sink, item.address );
			print_try ( state, sink, item );
			return;

		case statement_kind::SYNCHRONIZED:
			sink_begin ( sink, item.address );
			sink_put ( sink, L"synchronized", syntax::KEYWORD );
			sink_put ( sink, L" " );
			print_condition ( state, sink, item.condition );
			open_block ( sink );
			print_list ( state, sink, item.body );
			close_block ( sink, item.address );
			sink_end ( sink );
			return;

	}

}

void decompiler::java::print_list ( const method_state& state, text_sink& sink, int32_t list ) {

	if ( list < 0 )
		return;

	const statement_list& items = state.lists [ static_cast < size_t > ( list ) ];

	for ( int32_t entry : items.items )
		print_statement ( state, sink, entry );

}
