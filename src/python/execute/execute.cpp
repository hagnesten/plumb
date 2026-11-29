#include "python/execute/execute.h"
#include "python/dict/dict.h"
#include "python/operators/operators.h"

bool python::interpreter::resuming ( ) const {

	return top && top->generator && top->resuming;

}

void python::interpreter::push_position ( int32_t position ) {

	if ( top && top->generator )
		top->generator->positions.push ( position );

}

int32_t python::interpreter::pop_position ( ) {

	base::list < int32_t >& positions = top->generator->positions;

	if ( positions.empty ( ) )
		return 0;

	int32_t position = positions.back ( );

	positions.pop ( );

	return position;

}

void python::interpreter::push_saved ( const value& item ) {

	if ( top && top->generator )
		top->generator->saved.push ( item );

}

python::value python::interpreter::pop_saved ( ) {

	base::list < value >& saved = top->generator->saved;

	if ( saved.empty ( ) )
		return value ( );

	value item = base::move ( saved.back ( ) );

	saved.pop ( );

	return item;

}

python::flow python::interpreter::run_block ( int32_t index ) {

	const node& block = code.nodes [ static_cast < size_t > ( index ) ];
	int32_t start = resuming ( ) ? pop_position ( ) : 0;

	for ( int32_t i = start; i < block.count; i++ ) {

		flow result = execute ( code.items [ static_cast < size_t > ( block.first + i ) ] );

		if ( result == flow::NEXT )
			continue;

		if ( result == flow::YIELD )
			push_position ( i );

		return result;

	}

	return flow::NEXT;

}

python::flow python::interpreter::execute ( int32_t index ) {

	const node& at = code.nodes [ static_cast < size_t > ( index ) ];

	line = at.line;

	if ( ++steps > step_limit ) {

		raise_text ( W_RUNTIME_ERROR, L"the script ran past its step limit" );

		return flow::RAISE;

	}

	if ( memory.allocated >= collect_threshold )
		maybe_collect ( );

	switch ( at.type ) {

		case node_kind::EXPR_STMT: {

			value result;

			return evaluate ( at.a, result ) ? flow::NEXT : flow::RAISE;

		}

		case node_kind::ASSIGN: {

			value result;

			if ( !evaluate ( at.a, result ) )
				return flow::RAISE;

			for ( int32_t i = 0; i < at.count; i++ ) {

				if ( !store ( code.items [ static_cast < size_t > ( at.first + i ) ], result ) )
					return flow::RAISE;

			}

			return flow::NEXT;

		}

		case node_kind::AUG_ASSIGN: {

			const node& target = code.nodes [ static_cast < size_t > ( at.a ) ];
			value old;
			value right;
			value result;

			if ( target.type == node_kind::NAME ) {

				if ( !load_name ( target, old ) || !evaluate ( at.b, right ) || !inplace ( at.mark, old, right, result ) )
					return flow::RAISE;

				old.clear ( );

				return store_name ( target, result ) ? flow::NEXT : flow::RAISE;

			}

			value self;

			if ( !evaluate ( target.a, self ) )
				return flow::RAISE;

			if ( target.type == node_kind::ATTRIBUTE ) {

				if ( !get_attribute ( self, target.name, old ) || !evaluate ( at.b, right ) || !inplace ( at.mark, old, right, result ) )
					return flow::RAISE;

				return set_attribute ( self, target.name, result ) ? flow::NEXT : flow::RAISE;

			}

			value key;

			if ( !evaluate ( target.b, key ) || !get_item ( self, key, old ) || !evaluate ( at.b, right ) || !inplace ( at.mark, old, right, result ) )
				return flow::RAISE;

			return set_item ( self, key, result ) ? flow::NEXT : flow::RAISE;

		}

		case node_kind::IF:
			return execute_if ( at );

		case node_kind::WHILE:
			return execute_while ( at );

		case node_kind::FOR:
			return execute_for ( at );

		case node_kind::TRY:
			return execute_try ( at );

		case node_kind::WITH:
			return execute_with ( at );

		case node_kind::CLASS:
			return execute_class ( at );

		case node_kind::BREAK:
			return flow::BREAK;

		case node_kind::CONTINUE:
			return flow::CONTINUE;

		case node_kind::PASS:
		case node_kind::GLOBAL:
		case node_kind::NONLOCAL:
			return flow::NEXT;

		case node_kind::RETURN: {

			value result = value::none ( );

			if ( at.a >= 0 && !evaluate ( at.a, result ) )
				return flow::RAISE;

			top->returned = base::move ( result );

			return flow::RETURN;

		}

		case node_kind::RAISE: {

			if ( at.a < 0 ) {

				if ( handling.empty ( ) ) {

					raise_text ( W_RUNTIME_ERROR, L"No active exception to reraise" );

					return flow::RAISE;

				}

				raised_line = 0;
				raise_value ( handling.back ( ) );

				return flow::RAISE;

			}

			value thrown;

			if ( !evaluate ( at.a, thrown ) )
				return flow::RAISE;

			if ( thrown.is ( shape::CLASS ) ) {

				value made;
				arguments none;

				if ( !as_class ( thrown )->exception ) {

					type_error ( L"exceptions must derive from BaseException" );

					return flow::RAISE;

				}

				if ( !instantiate ( thrown, none, made ) )
					return flow::RAISE;

				thrown = made;

			}

			if ( !thrown.is ( shape::INSTANCE ) || !as_class ( as_instance ( thrown )->owner )->exception ) {

				type_error ( L"exceptions must derive from BaseException" );

				return flow::RAISE;

			}

			if ( at.b >= 0 ) {

				value cause;

				if ( !evaluate ( at.b, cause ) || !table_set ( as_instance ( thrown )->attributes, code.names [ W_D_CAUSE ], cause ) )
					return flow::RAISE;

			}

			raised_line = 0;
			raise_value ( thrown );

			return flow::RAISE;

		}

		case node_kind::DEF: {

			value made;

			if ( !make_function ( static_cast < int32_t > ( at.number ), made ) )
				return flow::RAISE;

			for ( int32_t i = at.count - 1; i >= 0; i-- ) {

				value decorator;
				value wrapped;
				arguments call;

				if ( !evaluate ( code.items [ static_cast < size_t > ( at.first + i ) ], decorator ) )
					return flow::RAISE;

				call.items = &made;
				call.count = 1;

				if ( !call_value ( decorator, call, wrapped ) )
					return flow::RAISE;

				made = wrapped;

			}

			return store ( at.d, made ) ? flow::NEXT : flow::RAISE;

		}

		case node_kind::IMPORT:
		case node_kind::IMPORT_FROM:
			return execute_import ( at );

		case node_kind::ASSERT: {

			value condition;
			bool holds = false;

			if ( !evaluate ( at.a, condition ) || !truthy ( condition, holds ) )
				return flow::RAISE;

			if ( holds )
				return flow::NEXT;

			value message;

			if ( at.b >= 0 && !evaluate ( at.b, message ) )
				return flow::RAISE;

			raised_line = 0;
			raise_value ( new_exception ( W_ASSERTION_ERROR, message ) );

			return flow::RAISE;

		}

		case node_kind::DEL: {

			for ( int32_t i = 0; i < at.count; i++ ) {

				if ( !delete_target ( code.items [ static_cast < size_t > ( at.first + i ) ] ) )
					return flow::RAISE;

			}

			return flow::NEXT;

		}

		case node_kind::YIELD_STMT:
		case node_kind::YIELD_ASSIGN:
			return execute_yield ( at );

		case node_kind::YIELD_FROM_STMT:
			return execute_yield_from ( at );

		case node_kind::BLOCK:
		case node_kind::MODULE:
			return run_block ( index );

		default: {

			value result;

			return evaluate ( index, result ) ? flow::NEXT : flow::RAISE;

		}

	}

}

python::flow python::interpreter::execute_if ( const node& at ) {

	int32_t branch = 0;

	if ( resuming ( ) )
		branch = pop_position ( );
	else {

		value condition;
		bool holds = false;

		if ( !evaluate ( at.a, condition ) || !truthy ( condition, holds ) )
			return flow::RAISE;

		branch = holds ? 0 : 1;

	}

	flow result = flow::NEXT;

	if ( branch == 0 )
		result = run_block ( at.b );
	else if ( at.c >= 0 )
		result = code.nodes [ static_cast < size_t > ( at.c ) ].type == node_kind::IF ? execute ( at.c ) : run_block ( at.c );

	if ( result == flow::YIELD )
		push_position ( branch );

	return result;

}

python::flow python::interpreter::execute_while ( const node& at ) {

	int32_t part = resuming ( ) ? pop_position ( ) : 0;

	if ( part == 0 ) {

		for ( ;; ) {

			if ( !resuming ( ) ) {

				value condition;
				bool holds = false;

				if ( !evaluate ( at.a, condition ) || !truthy ( condition, holds ) )
					return flow::RAISE;

				if ( !holds )
					break;

			}

			flow result = run_block ( at.b );

			if ( result == flow::YIELD ) {

				push_position ( 0 );

				return result;

			}

			if ( result == flow::BREAK )
				return flow::NEXT;

			if ( result == flow::NEXT || result == flow::CONTINUE )
				continue;

			return result;

		}

	}

	if ( at.c < 0 )
		return flow::NEXT;

	flow result = run_block ( at.c );

	if ( result == flow::YIELD )
		push_position ( 1 );

	return result;

}

python::flow python::interpreter::execute_for ( const node& at ) {

	int32_t part = 0;
	value iterator;
	bool middle = false;

	if ( resuming ( ) ) {

		part = pop_position ( );

		if ( part == 0 ) {

			iterator = pop_saved ( );
			middle = true;

		}

	} else {

		value source;

		if ( !evaluate ( at.b, source ) || !iterate ( source, iterator ) )
			return flow::RAISE;

	}

	if ( part == 0 ) {

		for ( ;; ) {

			if ( !middle ) {

				value item;
				int32_t got = step ( iterator, item );

				if ( got < 0 )
					return flow::RAISE;

				if ( got == 0 )
					break;

				if ( !store ( at.a, item ) )
					return flow::RAISE;

			}

			middle = false;

			flow result = run_block ( at.c );

			if ( result == flow::YIELD ) {

				push_saved ( iterator );
				push_position ( 0 );

				return result;

			}

			if ( result == flow::BREAK )
				return flow::NEXT;

			if ( result == flow::NEXT || result == flow::CONTINUE )
				continue;

			return result;

		}

	}

	if ( at.d < 0 )
		return flow::NEXT;

	flow result = run_block ( at.d );

	if ( result == flow::YIELD )
		push_position ( 1 );

	return result;

}

python::flow python::interpreter::execute_try ( const node& at ) {

	int32_t part = 0;
	flow pending = flow::NEXT;
	value pending_raised;
	value pending_return;
	int32_t pending_line = 0;
	value handled;
	flow result = flow::NEXT;

	if ( resuming ( ) ) {

		part = pop_position ( );

		if ( part == -2 ) {

			pending = static_cast < flow > ( pop_position ( ) );
			pending_raised = pop_saved ( );
			pending_return = pop_saved ( );

		} else if ( part >= 1 )
			handled = pop_saved ( );

	}

	if ( part == 0 ) {

		result = run_block ( at.a );

		if ( result == flow::YIELD ) {

			push_position ( 0 );

			return result;

		}

		if ( result == flow::RAISE ) {

			value thrown = raised;
			int32_t thrown_line = raised_line;

			for ( int32_t k = 0; k < at.count; k++ ) {

				const node& handler = code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( at.first + k ) ] ) ];
				bool match = handler.a < 0;

				if ( !match ) {

					value wanted;

					raised.clear ( );

					if ( !evaluate ( handler.a, wanted ) )
						return flow::RAISE;

					if ( wanted.is ( shape::TUPLE ) ) {

						for ( const value& option : as_sequence ( wanted )->items )
							match = match || is_instance ( thrown, option );

					} else if ( wanted.is ( shape::CLASS ) )
						match = is_instance ( thrown, wanted );
					else {

						type_error ( L"catching classes that do not inherit from BaseException is not allowed" );

						return flow::RAISE;

					}

					raised = thrown;
					raised_line = thrown_line;

				}

				if ( match ) {

					raised.clear ( );
					raised_line = 0;
					part = k + 1;
					handled = thrown;

					break;

				}

			}

		} else if ( result == flow::NEXT && at.b >= 0 )
			part = -1;

	}

	if ( part >= 1 ) {

		const node& handler = code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( at.first + part - 1 ) ] ) ];

		if ( handler.c >= 0 && !resuming ( ) && !store ( handler.c, handled ) )
			return flow::RAISE;

		handling.push ( handled );
		result = run_block ( handler.b );
		handling.pop ( );

		if ( result == flow::YIELD ) {

			push_saved ( handled );
			push_position ( part );

			return result;

		}

	} else if ( part == -1 ) {

		result = run_block ( at.b );

		if ( result == flow::YIELD ) {

			push_position ( -1 );

			return result;

		}

	}

	if ( at.c < 0 )
		return result;

	if ( part != -2 ) {

		pending = result;

		if ( result == flow::RAISE ) {

			pending_raised = raised;
			pending_line = raised_line;
			raised.clear ( );
			raised_line = 0;

		} else if ( result == flow::RETURN )
			pending_return = top->returned;

	}

	flow closing = run_block ( at.c );

	if ( closing == flow::YIELD ) {

		push_saved ( pending_return );
		push_saved ( pending_raised );
		push_position ( static_cast < int32_t > ( pending ) );
		push_position ( -2 );

		return closing;

	}

	if ( closing != flow::NEXT )
		return closing;

	if ( pending == flow::RAISE ) {

		raised = pending_raised;
		raised_line = pending_line;

	} else if ( pending == flow::RETURN )
		top->returned = pending_return;

	return pending;

}

python::flow python::interpreter::execute_with ( const node& at ) {

	base::list < value > managers;
	flow result = flow::NEXT;
	bool entered_all = true;

	if ( resuming ( ) ) {

		int32_t count = pop_position ( );

		managers.resize ( static_cast < size_t > ( count ) );

		for ( int32_t i = count - 1; i >= 0; i-- )
			managers [ static_cast < size_t > ( i ) ] = pop_saved ( );

	} else {

		for ( int32_t i = 0; i < at.count && entered_all; i++ ) {

			const node& item = code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( at.first + i ) ] ) ];
			value manager;
			value entered;
			arguments none;

			if ( !evaluate ( item.a, manager ) || !call_attribute ( manager, W_D_ENTER, none, entered ) ) {

				result = flow::RAISE;
				entered_all = false;

				break;

			}

			managers.push ( manager );

			if ( item.b >= 0 && !store ( item.b, entered ) ) {

				result = flow::RAISE;
				entered_all = false;

			}

		}

	}

	if ( entered_all ) {

		result = run_block ( at.a );

		if ( result == flow::YIELD ) {

			for ( const value& manager : managers )
				push_saved ( manager );

			push_position ( managers.count ( ) );

			return result;

		}

	}

	for ( int32_t i = managers.count ( ) - 1; i >= 0; i-- ) {

		value manager = managers [ static_cast < size_t > ( i ) ];
		value outcome;
		value given [ 3 ];
		arguments call;

		call.items = given;
		call.count = 3;

		if ( result == flow::RAISE ) {

			value thrown = raised;
			int32_t thrown_line = raised_line;

			raised.clear ( );
			given [ 0 ] = class_of ( thrown );
			given [ 1 ] = thrown;
			given [ 2 ] = value::none ( );

			if ( !call_attribute ( manager, W_D_EXIT, call, outcome ) )
				continue;

			bool suppress = false;

			if ( !truthy ( outcome, suppress ) )
				continue;

			if ( suppress ) {

				result = flow::NEXT;
				raised_line = 0;

			} else {

				raised = thrown;
				raised_line = thrown_line;

			}

		} else {

			given [ 0 ] = value::none ( );
			given [ 1 ] = value::none ( );
			given [ 2 ] = value::none ( );

			if ( !call_attribute ( manager, W_D_EXIT, call, outcome ) )
				result = flow::RAISE;

		}

	}

	return result;

}

python::flow python::interpreter::execute_class ( const node& at ) {

	value base_class = natives [ W_OBJECT ];

	if ( at.a >= 0 ) {

		if ( !evaluate ( at.a, base_class ) )
			return flow::RAISE;

		if ( !base_class.is ( shape::CLASS ) ) {

			type_error ( L"a class can only inherit from another class" );

			return flow::RAISE;

		}

		const class_object* parent = as_class ( base_class );

		if ( parent->native >= 0 && parent->native != W_OBJECT && !parent->exception ) {

			type_error ( L"subclassing built-in type '", as_str ( parent->name )->text ( ), L"' is not supported" );

			return flow::RAISE;

		}

	}

	value made = make_class ( at.name, base_class, -1, as_class ( base_class )->exception );
	class_object* owner = as_class ( made );
	frame body;

	body.scope = top->scope;
	body.function = top->function;
	body.names = &owner->attributes;
	body.caller = top;
	top = &body;

	flow result = run_block ( at.b );

	top = body.caller;

	if ( result == flow::RAISE )
		return flow::RAISE;

	for ( entry& item : owner->attributes.entries ) {

		if ( item.item.is ( shape::FUNCTION ) )
			static_cast < function_object* > ( item.item.item )->owner = made;
		else if ( item.item.is ( shape::WRAPPER ) ) {

			wrapper_object* wrapper = static_cast < wrapper_object* > ( item.item.item );

			if ( wrapper->function.is ( shape::FUNCTION ) )
				static_cast < function_object* > ( wrapper->function.item )->owner = made;

			if ( wrapper->setter.is ( shape::FUNCTION ) )
				static_cast < function_object* > ( wrapper->setter.item )->owner = made;

		}

	}

	for ( int32_t i = at.count - 1; i >= 0; i-- ) {

		value decorator;
		value wrapped;
		arguments call;

		if ( !evaluate ( code.items [ static_cast < size_t > ( at.first + i ) ], decorator ) )
			return flow::RAISE;

		call.items = &made;
		call.count = 1;

		if ( !call_value ( decorator, call, wrapped ) )
			return flow::RAISE;

		made = wrapped;

	}

	return store ( at.d, made ) ? flow::NEXT : flow::RAISE;

}

python::flow python::interpreter::execute_import ( const node& at ) {

	if ( at.type == node_kind::IMPORT ) {

		for ( int32_t i = 0; i < at.count; i++ ) {

			const node& alias = code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( at.first + i ) ] ) ];
			value module;

			if ( !import_module ( alias.name, module ) || !store ( alias.a, module ) )
				return flow::RAISE;

		}

		return flow::NEXT;

	}

	value module;

	if ( !import_module ( at.name, module ) )
		return flow::RAISE;

	if ( at.number == 1 ) {

		const table& map = static_cast < module_object* > ( module.item )->attributes;

		for ( const entry& item : map.entries ) {

			if ( !item.key.is ( shape::STR ) )
				continue;

			int32_t name = code.intern_value ( item.key );

			if ( globals.count ( ) <= name )
				globals.resize ( static_cast < size_t > ( name + 1 ) );

			globals [ static_cast < size_t > ( name ) ] = item.item;

		}

		return flow::NEXT;

	}

	for ( int32_t i = 0; i < at.count; i++ ) {

		const node& alias = code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( at.first + i ) ] ) ];
		value item;
		bool found = false;

		if ( !find_attribute ( module, alias.name, item, found ) )
			return flow::RAISE;

		if ( !found ) {

			raise_text ( W_IMPORT_ERROR, L"cannot import name '", code.name_text ( alias.name ), L"'" );

			return flow::RAISE;

		}

		if ( !store ( alias.a, item ) )
			return flow::RAISE;

	}

	return flow::NEXT;

}

python::flow python::interpreter::execute_yield ( const node& at ) {

	generator_object* generator = top->generator;

	if ( !generator ) {

		raise_text ( W_RUNTIME_ERROR, L"yield outside a generator" );

		return flow::RAISE;

	}

	if ( top->resuming ) {

		top->resuming = false;

		value sent = generator->sent.empty ( ) ? value::none ( ) : base::move ( generator->sent );

		generator->sent.clear ( );

		if ( at.type == node_kind::YIELD_ASSIGN ) {

			for ( int32_t i = 0; i < at.count; i++ ) {

				if ( !store ( code.items [ static_cast < size_t > ( at.first + i ) ], sent ) )
					return flow::RAISE;

			}

		}

		return flow::NEXT;

	}

	value result = value::none ( );

	if ( at.a >= 0 && !evaluate ( at.a, result ) )
		return flow::RAISE;

	generator->yielded = base::move ( result );

	return flow::YIELD;

}

python::flow python::interpreter::execute_yield_from ( const node& at ) {

	generator_object* generator = top->generator;
	value source;

	if ( !generator ) {

		raise_text ( W_RUNTIME_ERROR, L"yield outside a generator" );

		return flow::RAISE;

	}

	if ( top->resuming ) {

		top->resuming = false;
		source = pop_saved ( );
		generator->sent.clear ( );

	} else {

		value given;

		if ( !evaluate ( at.a, given ) || !iterate ( given, source ) )
			return flow::RAISE;

	}

	value item;
	int32_t got = step ( source, item );

	if ( got < 0 )
		return flow::RAISE;

	if ( got == 0 )
		return flow::NEXT;

	generator->yielded = base::move ( item );
	push_saved ( source );

	return flow::YIELD;

}

bool python::interpreter::store_name ( const node& at, const value& item ) {

	switch ( at.bound ) {

		case binding::LOCAL: {

			scope_object* scope = static_cast < scope_object* > ( top->scope.item );

			for ( int32_t h = 0; h < at.hops; h++ )
				scope = static_cast < scope_object* > ( scope->parent.item );

			scope->slots [ static_cast < size_t > ( at.slot ) ] = item;

			return true;

		}

		case binding::CLASS_NAME:

			if ( top->names )
				return table_set ( *top->names, code.names [ static_cast < size_t > ( at.name ) ], item );

			break;

		default:
			break;

	}

	if ( globals.count ( ) <= at.name )
		globals.resize ( static_cast < size_t > ( at.name + 1 ) );

	globals [ static_cast < size_t > ( at.name ) ] = item;

	return true;

}

bool python::interpreter::unpack ( const node& at, const value& item ) {

	base::list < value > given;

	if ( !materialize ( item, given ) )
		return false;

	int32_t star = -1;

	for ( int32_t i = 0; i < at.count; i++ ) {

		if ( code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( at.first + i ) ] ) ].type == node_kind::STAR )
			star = i;

	}

	auto counted = [ & ] ( const wchar_t* first, int32_t number, const wchar_t* middle, int32_t other, bool with_other ) {

		base::list < wchar_t > text;
		wchar_t digits [ 24 ];

		for ( const wchar_t* c = first; *c; c++ )
			text.push ( *c );

		for ( int32_t pass = 0; pass < ( with_other ? 2 : 1 ); pass++ ) {

			int32_t n = 0;
			int32_t current_number = pass == 0 ? number : other;

			if ( pass == 1 ) {

				for ( const wchar_t* c = middle; *c; c++ )
					text.push ( *c );

			}

			do {

				digits [ n++ ] = static_cast < wchar_t > ( L'0' + current_number % 10 );
				current_number /= 10;

			} while ( current_number );

			while ( n )
				text.push ( digits [ --n ] );

		}

		text.push ( L')' );
		text.push ( 0 );

		return raise_text ( W_VALUE_ERROR, text.data ( ) );

	};

	if ( star < 0 ) {

		if ( given.count ( ) > at.count )
			return counted ( L"too many values to unpack (expected ", at.count, L", got ", given.count ( ), true );

		if ( given.count ( ) < at.count )
			return counted ( L"not enough values to unpack (expected ", at.count, L", got ", given.count ( ), true );

		for ( int32_t i = 0; i < at.count; i++ ) {

			if ( !store ( code.items [ static_cast < size_t > ( at.first + i ) ], given [ static_cast < size_t > ( i ) ] ) )
				return false;

		}

		return true;

	}

	int32_t after = at.count - star - 1;

	if ( given.count ( ) < at.count - 1 )
		return counted ( L"not enough values to unpack (expected at least ", at.count - 1, L", got ", given.count ( ), true );

	for ( int32_t i = 0; i < star; i++ ) {

		if ( !store ( code.items [ static_cast < size_t > ( at.first + i ) ], given [ static_cast < size_t > ( i ) ] ) )
			return false;

	}

	sequence_object* middle = new_sequence ( memory, shape::LIST );
	value middle_value = value::adopt ( middle );

	for ( int32_t i = star; i < given.count ( ) - after; i++ )
		middle->items.push ( given [ static_cast < size_t > ( i ) ] );

	const node& star_node = code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( at.first + star ) ] ) ];

	if ( !store ( star_node.a, middle_value ) )
		return false;

	for ( int32_t i = 0; i < after; i++ ) {

		if ( !store ( code.items [ static_cast < size_t > ( at.first + star + 1 + i ) ], given [ static_cast < size_t > ( given.count ( ) - after + i ) ] ) )
			return false;

	}

	return true;

}

bool python::interpreter::store ( int32_t target, const value& item ) {

	const node& at = code.nodes [ static_cast < size_t > ( target ) ];

	switch ( at.type ) {

		case node_kind::NAME:
			return store_name ( at, item );

		case node_kind::ATTRIBUTE: {

			value self;

			if ( !evaluate ( at.a, self ) )
				return false;

			return set_attribute ( self, at.name, item );

		}

		case node_kind::SUBSCRIPT: {

			value self;
			value key;

			if ( !evaluate ( at.a, self ) || !evaluate ( at.b, key ) )
				return false;

			return set_item ( self, key, item );

		}

		case node_kind::TUPLE:
		case node_kind::LIST:
			return unpack ( at, item );

		default:
			return raise_text ( W_RUNTIME_ERROR, L"cannot assign to this expression" );

	}

}

bool python::interpreter::delete_target ( int32_t target ) {

	const node& at = code.nodes [ static_cast < size_t > ( target ) ];

	switch ( at.type ) {

		case node_kind::NAME: {

			if ( at.bound == binding::LOCAL ) {

				scope_object* scope = static_cast < scope_object* > ( top->scope.item );

				for ( int32_t h = 0; h < at.hops; h++ )
					scope = static_cast < scope_object* > ( scope->parent.item );

				value& slot = scope->slots [ static_cast < size_t > ( at.slot ) ];

				if ( slot.empty ( ) )
					return raise_text ( W_UNBOUND_LOCAL_ERROR, L"local variable '", code.name_text ( at.name ), L"' referenced before assignment" );

				slot.clear ( );

				return true;

			}

			if ( at.bound == binding::CLASS_NAME && top->names ) {

				bool found = false;
				value removed;

				if ( !table_remove ( *top->names, code.names [ static_cast < size_t > ( at.name ) ], found, removed ) )
					return false;

				if ( found )
					return true;

			}

			if ( at.name >= globals.count ( ) || globals [ static_cast < size_t > ( at.name ) ].empty ( ) )
				return raise_text ( W_NAME_ERROR, L"name '", code.name_text ( at.name ), L"' is not defined" );

			globals [ static_cast < size_t > ( at.name ) ].clear ( );

			return true;

		}

		case node_kind::ATTRIBUTE: {

			value self;

			if ( !evaluate ( at.a, self ) )
				return false;

			return delete_attribute ( self, at.name );

		}

		case node_kind::SUBSCRIPT: {

			value self;
			value key;

			if ( !evaluate ( at.a, self ) || !evaluate ( at.b, key ) )
				return false;

			return delete_item ( self, key );

		}

		case node_kind::TUPLE:
		case node_kind::LIST: {

			for ( int32_t i = 0; i < at.count; i++ ) {

				if ( !delete_target ( code.items [ static_cast < size_t > ( at.first + i ) ] ) )
					return false;

			}

			return true;

		}

		default:
			return raise_text ( W_RUNTIME_ERROR, L"cannot delete this expression" );

	}

}
