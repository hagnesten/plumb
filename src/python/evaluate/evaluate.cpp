#include "python/evaluate/evaluate.h"
#include "python/dict/dict.h"
#include "python/operators/operators.h"

bool python::interpreter::load_name ( const node& at, value& out ) {

	switch ( at.bound ) {

		case binding::LOCAL: {

			const scope_object* scope = static_cast < const scope_object* > ( top->scope.item );

			for ( int32_t h = 0; h < at.hops; h++ )
				scope = static_cast < const scope_object* > ( scope->parent.item );

			const value& slot = scope->slots [ static_cast < size_t > ( at.slot ) ];

			if ( !slot.empty ( ) ) {

				out = slot;

				return true;

			}

			if ( at.hops == 0 )
				return raise_text ( W_UNBOUND_LOCAL_ERROR, L"local variable '", code.name_text ( at.name ), L"' referenced before assignment" );

			return raise_text ( W_NAME_ERROR, L"free variable '", code.name_text ( at.name ), L"' referenced before assignment in enclosing scope" );

		}

		case binding::CLASS_NAME: {

			if ( top->names ) {

				const entry* found = find_text ( *top->names, as_str ( code.names [ static_cast < size_t > ( at.name ) ] ) );

				if ( found ) {

					out = found->item;

					return true;

				}

			}

			break;

		}

		default:
			break;

	}

	if ( at.name < globals.count ( ) && !globals [ static_cast < size_t > ( at.name ) ].empty ( ) ) {

		out = globals [ static_cast < size_t > ( at.name ) ];

		return true;

	}

	if ( at.name < builtins.count ( ) && !builtins [ static_cast < size_t > ( at.name ) ].empty ( ) ) {

		out = builtins [ static_cast < size_t > ( at.name ) ];

		return true;

	}

	return raise_text ( W_NAME_ERROR, L"name '", code.name_text ( at.name ), L"' is not defined" );

}

bool python::interpreter::make_function ( int32_t function, value& out ) {

	const function_def& def = code.functions [ static_cast < size_t > ( function ) ];
	function_object* made = create < function_object > ( memory, shape::FUNCTION );
	value held = value::adopt ( made );

	made->definition = function;
	made->scope = top->scope;

	for ( int32_t i = 0; i < def.params; i++ ) {

		int32_t fallback = code.params [ static_cast < size_t > ( def.first_param + i ) ].fallback;

		if ( fallback < 0 )
			continue;

		if ( made->defaults.empty ( ) )
			made->defaults.resize ( static_cast < size_t > ( def.params ) );

		if ( !evaluate ( fallback, made->defaults [ static_cast < size_t > ( i ) ] ) )
			return false;

	}

	out = held;

	return true;

}

bool python::interpreter::collect_arguments ( const node& at, base::list < value >& items, base::list < int32_t >& names, base::list < value >& named ) {

	for ( int32_t i = 0; i < at.count; i++ ) {

		const node& arg = code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( at.first + i ) ] ) ];

		if ( arg.type == node_kind::STAR ) {

			value source;

			if ( !evaluate ( arg.a, source ) || !materialize ( source, items ) )
				return false;

			continue;

		}

		if ( arg.type == node_kind::KEYWORD ) {

			value item;

			if ( !evaluate ( arg.a, item ) )
				return false;

			names.push ( arg.name );
			named.push ( base::move ( item ) );

			continue;

		}

		if ( arg.type == node_kind::DOUBLE_STAR ) {

			value source;

			if ( !evaluate ( arg.a, source ) )
				return false;

			if ( !source.is ( shape::DICT ) )
				return type_error ( L"argument after ** must be a mapping" );

			for ( const entry& item : as_dict ( source )->map.entries ) {

				if ( item.key.empty ( ) )
					continue;

				if ( !item.key.is ( shape::STR ) )
					return type_error ( L"keywords must be strings" );

				names.push ( code.intern_value ( item.key ) );
				named.push ( item.item );

			}

			continue;

		}

		value item;

		if ( !evaluate ( code.items [ static_cast < size_t > ( at.first + i ) ], item ) )
			return false;

		items.push ( base::move ( item ) );

	}

	return true;

}

bool python::interpreter::evaluate_call ( const node& at, value& out ) {

	const node& callee = code.nodes [ static_cast < size_t > ( at.a ) ];
	base::list < value > items;
	base::list < int32_t > names;
	base::list < value > named;
	arguments given;

	if ( callee.type == node_kind::ATTRIBUTE ) {

		value self;

		if ( !evaluate ( callee.a, self ) || !collect_arguments ( at, items, names, named ) )
			return false;

		given.items = items.data ( );
		given.count = items.count ( );
		given.names = names.data ( );
		given.named = named.data ( );
		given.named_count = names.count ( );

		return call_attribute ( self, callee.name, given, out );

	}

	value function;

	if ( !evaluate ( at.a, function ) || !collect_arguments ( at, items, names, named ) )
		return false;

	given.items = items.data ( );
	given.count = items.count ( );
	given.names = names.data ( );
	given.named = named.data ( );
	given.named_count = names.count ( );

	return call_value ( function, given, out );

}

bool python::interpreter::evaluate_display ( const node& at, value& out ) {

	if ( at.type == node_kind::SET ) {

		dict_object* made = new_dict ( memory, shape::SET );
		value held = value::adopt ( made );

		for ( int32_t i = 0; i < at.count; i++ ) {

			int32_t part = code.items [ static_cast < size_t > ( at.first + i ) ];
			const node& item = code.nodes [ static_cast < size_t > ( part ) ];

			if ( item.type == node_kind::STAR ) {

				value source;
				base::list < value > given;

				if ( !evaluate ( item.a, source ) || !materialize ( source, given ) )
					return false;

				for ( const value& element : given ) {

					if ( !table_set ( made->map, element, value::none ( ) ) )
						return false;

				}

				continue;

			}

			value element;

			if ( !evaluate ( part, element ) || !table_set ( made->map, element, value::none ( ) ) )
				return false;

		}

		out = held;

		return true;

	}

	sequence_object* made = new_sequence ( memory, at.type == node_kind::LIST ? shape::LIST : shape::TUPLE );
	value held = value::adopt ( made );

	made->items.reserve ( static_cast < size_t > ( at.count ) );

	for ( int32_t i = 0; i < at.count; i++ ) {

		int32_t part = code.items [ static_cast < size_t > ( at.first + i ) ];
		const node& item = code.nodes [ static_cast < size_t > ( part ) ];

		if ( item.type == node_kind::STAR ) {

			value source;

			if ( !evaluate ( item.a, source ) || !materialize ( source, made->items ) )
				return false;

			continue;

		}

		value element;

		if ( !evaluate ( part, element ) )
			return false;

		made->items.push ( base::move ( element ) );

	}

	out = held;

	return true;

}

bool python::interpreter::evaluate_dict ( const node& at, value& out ) {

	dict_object* made = new_dict ( memory, shape::DICT );
	value held = value::adopt ( made );

	for ( int32_t i = 0; i + 1 < at.count; i += 2 ) {

		int32_t key_node = code.items [ static_cast < size_t > ( at.first + i ) ];
		int32_t item_node = code.items [ static_cast < size_t > ( at.first + i + 1 ) ];

		if ( key_node < 0 ) {

			value source;

			if ( !evaluate ( item_node, source ) )
				return false;

			if ( !source.is ( shape::DICT ) )
				return type_error ( L"'", type_name ( source ), L"' object is not a mapping" );

			for ( const entry& item : as_dict ( source )->map.entries ) {

				if ( !item.key.empty ( ) && !table_set ( made->map, item.key, item.item ) )
					return false;

			}

			continue;

		}

		value key;
		value item;

		if ( !evaluate ( key_node, key ) || !evaluate ( item_node, item ) || !table_set ( made->map, key, item ) )
			return false;

	}

	out = held;

	return true;

}

bool python::interpreter::evaluate_slice ( const node& at, value& out ) {

	slice_object* made = create < slice_object > ( memory, shape::SLICE );
	value held = value::adopt ( made );

	made->start = value::none ( );
	made->stop = value::none ( );
	made->step = value::none ( );

	if ( at.a >= 0 && !evaluate ( at.a, made->start ) )
		return false;

	if ( at.b >= 0 && !evaluate ( at.b, made->stop ) )
		return false;

	if ( at.c >= 0 && !evaluate ( at.c, made->step ) )
		return false;

	out = held;

	return true;

}

bool python::interpreter::evaluate_compare ( const node& at, value& out ) {

	value left;

	if ( !evaluate ( code.items [ static_cast < size_t > ( at.first ) ], left ) )
		return false;

	for ( int32_t i = 1; i < at.count; i++ ) {

		value right;
		op mark = static_cast < op > ( ( at.number >> ( ( i - 1 ) * 8 ) ) & 0xFF );
		bool holds = false;

		if ( !evaluate ( code.items [ static_cast < size_t > ( at.first + i ) ], right ) || !compare_one ( mark, left, right, holds ) )
			return false;

		if ( !holds ) {

			out = value::boolean ( false );

			return true;

		}

		left = base::move ( right );

	}

	out = value::boolean ( true );

	return true;

}

bool python::interpreter::compare_one ( op mark, const value& left, const value& right, bool& holds ) {

	holds = false;

	switch ( mark ) {

		case op::EQUAL:
		case op::NOT_EQUAL: {

			if ( left.tag == kind::INT && right.tag == kind::INT )
				holds = left.number == right.number;
			else if ( mark == op::NOT_EQUAL && left.is ( shape::INSTANCE ) ) {

				value result;
				bool found = false;

				if ( !dunder_one ( left, W_D_NE, right, result, found ) )
					return false;

				if ( found ) {

					if ( !truthy ( result, holds ) )
						return false;

					holds = !holds;

				} else if ( !equal ( left, right, holds ) )
					return false;

			} else if ( !equal ( left, right, holds ) )
				return false;

			if ( mark == op::NOT_EQUAL )
				holds = !holds;

			break;

		}

		case op::LESS:
		case op::LESS_EQUAL:
		case op::GREATER:
		case op::GREATER_EQUAL:

			if ( left.tag == kind::INT && right.tag == kind::INT ) {

				int64_t x = left.number;
				int64_t y = right.number;

				holds = mark == op::LESS ? x < y : ( mark == op::LESS_EQUAL ? x <= y : ( mark == op::GREATER ? x > y : x >= y ) );

			} else if ( !compare ( mark, left, right, holds ) )
				return false;

			break;

		case op::IN_OP:
		case op::NOT_IN:

			if ( !contains ( right, left, holds ) )
				return false;

			if ( mark == op::NOT_IN )
				holds = !holds;

			break;

		case op::IS:
		case op::IS_NOT:
			holds = same_identity ( left, right ) || ( left.tag == kind::NONE && right.tag == kind::NONE );

			if ( mark == op::IS_NOT )
				holds = !holds;

			break;

		default:
			break;

	}

	return true;

}

bool python::interpreter::comprehension_loop ( const node& at, int32_t clause, const value& result, const value& source ) {

	const node& part = code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( at.first + clause ) ] ) ];
	value iterator;

	if ( !iterate ( source, iterator ) )
		return false;

	for ( ;; ) {

		value item;
		int32_t got = step ( iterator, item );

		if ( got < 0 )
			return false;

		if ( got == 0 )
			return true;

		if ( !store ( part.a, item ) )
			return false;

		bool keep = true;

		for ( int32_t c = 0; c < part.count && keep; c++ ) {

			value condition;

			if ( !evaluate ( code.items [ static_cast < size_t > ( part.first + c ) ], condition ) || !truthy ( condition, keep ) )
				return false;

		}

		if ( !keep )
			continue;

		if ( clause + 1 < at.count ) {

			const node& next = code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( at.first + clause + 1 ) ] ) ];
			value inner;

			if ( !evaluate ( next.b, inner ) || !comprehension_loop ( at, clause + 1, result, inner ) )
				return false;

			continue;

		}

		if ( at.type == node_kind::DICT_COMP ) {

			value key;
			value element;

			if ( !evaluate ( at.a, key ) || !evaluate ( at.b, element ) || !table_set ( as_dict ( result )->map, key, element ) )
				return false;

			continue;

		}

		value element;

		if ( !evaluate ( at.a, element ) )
			return false;

		if ( at.type == node_kind::SET_COMP ) {

			if ( !table_set ( as_dict ( result )->map, element, value::none ( ) ) )
				return false;

		} else
			as_sequence ( result )->items.push ( base::move ( element ) );

	}

}

bool python::interpreter::evaluate_comprehension ( const node& at, value& out ) {

	value result;

	if ( at.type == node_kind::LIST_COMP )
		result = make_list ( );
	else
		result = value::adopt ( new_dict ( memory, at.type == node_kind::SET_COMP ? shape::SET : shape::DICT ) );

	const node& first = code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( at.first ) ] ) ];
	value source;

	if ( !evaluate ( first.b, source ) )
		return false;

	scope_object* scope = create < scope_object > ( memory, shape::SCOPE );
	value scope_value = value::adopt ( scope );
	value saved = top->scope;

	scope->slots.resize ( static_cast < size_t > ( code.scopes [ static_cast < size_t > ( at.number ) ].locals.count ( ) ) );
	scope->parent = saved;
	top->scope = scope_value;

	bool ok = comprehension_loop ( at, 0, result, source );

	top->scope = saved;

	if ( !ok )
		return false;

	out = result;

	return true;

}

bool python::interpreter::evaluate_format ( const node& at, value& out ) {

	base::list < wchar_t > text;

	for ( int32_t i = 0; i < at.count; i++ ) {

		const node& part = code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( at.first + i ) ] ) ];

		if ( part.type == node_kind::CONSTANT ) {

			const value& literal = code.constants [ static_cast < size_t > ( part.number ) ];

			if ( literal.is ( shape::STR ) ) {

				const str_object* chars = as_str ( literal );

				for ( int32_t k = 0; k < chars->size ( ); k++ )
					text.push ( chars->chars [ static_cast < size_t > ( k ) ] );

			}

			continue;

		}

		value item;

		if ( !evaluate ( part.a, item ) )
			return false;

		if ( part.number == L'r' || part.number == L'a' || part.number == L's' ) {

			base::list < wchar_t > converted;

			if ( !stringify ( item, converted, part.number != L's' ) )
				return false;

			item = text_value ( converted );

		}

		if ( part.b >= 0 ) {

			value spec;

			if ( !evaluate_format ( code.nodes [ static_cast < size_t > ( part.b ) ], spec ) )
				return false;

			if ( !format_value ( item, as_str ( spec )->text ( ), as_str ( spec )->size ( ), text ) )
				return false;

		} else if ( !stringify ( item, text, false ) )
			return false;

	}

	out = text_value ( text );

	return true;

}

bool python::interpreter::evaluate ( int32_t index, value& out ) {

	const node& at = code.nodes [ static_cast < size_t > ( index ) ];

	switch ( at.type ) {

		case node_kind::CONSTANT:
			out = code.constants [ static_cast < size_t > ( at.number ) ];
			return true;

		case node_kind::NAME:
			return load_name ( at, out );

		case node_kind::TUPLE:
		case node_kind::LIST:
		case node_kind::SET:
			return evaluate_display ( at, out );

		case node_kind::DICT:
			return evaluate_dict ( at, out );

		case node_kind::ATTRIBUTE: {

			value self;

			if ( !evaluate ( at.a, self ) )
				return false;

			return get_attribute ( self, at.name, out );

		}

		case node_kind::SUBSCRIPT: {

			value self;
			value key;

			if ( !evaluate ( at.a, self ) || !evaluate ( at.b, key ) )
				return false;

			if ( self.is ( shape::LIST ) && key.tag == kind::INT ) {

				const sequence_object* items = as_sequence ( self );
				int64_t position = key.number < 0 ? key.number + items->items.count ( ) : key.number;

				if ( position >= 0 && position < items->items.count ( ) ) {

					out = items->items [ static_cast < size_t > ( position ) ];

					return true;

				}

			}

			return get_item ( self, key, out );

		}

		case node_kind::SLICE:
			return evaluate_slice ( at, out );

		case node_kind::CALL:
			return evaluate_call ( at, out );

		case node_kind::UNARY: {

			value operand;

			if ( !evaluate ( at.a, operand ) )
				return false;

			return unary ( at.mark, operand, out );

		}

		case node_kind::BINARY: {

			value left;
			value right;

			if ( !evaluate ( at.a, left ) || !evaluate ( at.b, right ) )
				return false;

			return binary ( at.mark, left, right, out );

		}

		case node_kind::AND:
		case node_kind::OR: {

			value left;
			bool holds = false;

			if ( !evaluate ( at.a, left ) || !truthy ( left, holds ) )
				return false;

			if ( holds == ( at.type == node_kind::OR ) ) {

				out = base::move ( left );

				return true;

			}

			return evaluate ( at.b, out );

		}

		case node_kind::NOT: {

			value operand;
			bool holds = false;

			if ( !evaluate ( at.a, operand ) || !truthy ( operand, holds ) )
				return false;

			out = value::boolean ( !holds );

			return true;

		}

		case node_kind::COMPARE:
			return evaluate_compare ( at, out );

		case node_kind::IF_EXP: {

			value condition;
			bool holds = false;

			if ( !evaluate ( at.a, condition ) || !truthy ( condition, holds ) )
				return false;

			return evaluate ( holds ? at.b : at.c, out );

		}

		case node_kind::LAMBDA:
			return make_function ( static_cast < int32_t > ( at.number ), out );

		case node_kind::LIST_COMP:
		case node_kind::SET_COMP:
		case node_kind::DICT_COMP:
			return evaluate_comprehension ( at, out );

		case node_kind::GEN_EXP: {

			value source;
			value iterator;
			value function;

			if ( !evaluate ( at.a, source ) || !iterate ( source, iterator ) || !make_function ( static_cast < int32_t > ( at.number ), function ) )
				return false;

			arguments call;

			call.items = &iterator;
			call.count = 1;

			return call_function ( function, call, out );

		}

		case node_kind::FSTRING:
			return evaluate_format ( at, out );

		case node_kind::STAR:
			return raise_text ( W_RUNTIME_ERROR, L"can't use starred expression here" );

		default:
			return raise_text ( W_RUNTIME_ERROR, L"this expression can't be evaluated" );

	}

}
