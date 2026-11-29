#include "python/calls/calls.h"
#include "python/dict/dict.h"
#include "python/operators/operators.h"

bool python::interpreter::call_value ( const value& callee, const arguments& given, value& out ) {

	if ( callee.tag != kind::OBJECT )
		return type_error ( L"'", type_name ( callee ), L"' object is not callable" );

	switch ( callee.item->type ) {

		case shape::FUNCTION:
			return call_function ( callee, given, out );

		case shape::BUILTIN:
			return call_builtin ( static_cast < const builtin_object* > ( callee.item ), given, out );

		case shape::CLASS:
			return instantiate ( callee, given, out );

		case shape::METHOD: {

			const method_object* method = static_cast < const method_object* > ( callee.item );
			value function = method->function;
			value self = method->self;

			return call_with_self ( function, self, given, out );

		}

		case shape::WRAPPER: {

			value function = static_cast < const wrapper_object* > ( callee.item )->function;

			return call_value ( function, given, out );

		}

		case shape::INSTANCE: {

			bool found = false;

			if ( !dunder ( callee, W_D_CALL, given, out, found ) )
				return false;

			if ( found )
				return true;

			break;

		}

		default:
			break;

	}

	return type_error ( L"'", type_name ( callee ), L"' object is not callable" );

}

bool python::interpreter::call_with_self ( const value& function, const value& self, const arguments& given, value& out ) {

	base::list < value > items;

	items.reserve ( static_cast < size_t > ( given.count + 1 ) );
	items.push ( self );

	for ( int32_t i = 0; i < given.count; i++ )
		items.push ( given.items [ i ] );

	arguments call = given;

	call.items = items.data ( );
	call.count = items.count ( );

	return call_value ( function, call, out );

}

bool python::interpreter::bind_arguments ( const function_def& def, function_object* function, const arguments& given, scope_object* scope ) {

	const wchar_t* name = code.name_text ( def.name );
	int32_t positional = def.positional;
	int32_t taken = given.count < positional ? given.count : positional;

	for ( int32_t i = 0; i < taken; i++ )
		scope->slots [ static_cast < size_t > ( i ) ] = given.items [ i ];

	if ( given.count > positional ) {

		if ( def.star < 0 ) {

			base::list < wchar_t > text;
			wchar_t digits [ 24 ];
			int32_t n = 0;
			int32_t number = positional;

			do {

				digits [ n++ ] = static_cast < wchar_t > ( L'0' + number % 10 );
				number /= 10;

			} while ( number );

			while ( n )
				text.push ( digits [ --n ] );

			text.push ( 0 );

			return type_error ( name, L"() takes too many positional arguments; it accepts ", text.data ( ) );

		}

		sequence_object* rest = new_sequence ( memory, shape::TUPLE );

		for ( int32_t i = positional; i < given.count; i++ )
			rest->items.push ( given.items [ i ] );

		scope->slots [ static_cast < size_t > ( def.star ) ] = value::adopt ( rest );

	} else if ( def.star >= 0 )
		scope->slots [ static_cast < size_t > ( def.star ) ] = make_tuple ( );

	dict_object* extra = nullptr;

	if ( def.double_star >= 0 ) {

		extra = new_dict ( memory, shape::DICT );
		scope->slots [ static_cast < size_t > ( def.double_star ) ] = value::adopt ( extra );

	}

	for ( int32_t k = 0; k < given.named_count; k++ ) {

		int32_t wanted = given.names [ k ];
		int32_t slot = -1;

		for ( int32_t i = 0; i < def.params; i++ ) {

			const param& item = code.params [ static_cast < size_t > ( def.first_param + i ) ];

			if ( item.name == wanted && ( item.type == param_kind::NORMAL || item.type == param_kind::KEYWORD_ONLY ) ) {

				slot = i;

				break;

			}

		}

		if ( slot < 0 ) {

			if ( !extra )
				return type_error ( name, L"() got an unexpected keyword argument ", code.name_text ( wanted ) );

			if ( !table_set ( extra->map, code.names [ static_cast < size_t > ( wanted ) ], given.named [ k ] ) )
				return false;

			continue;

		}

		if ( !scope->slots [ static_cast < size_t > ( slot ) ].empty ( ) )
			return type_error ( name, L"() got multiple values for argument ", code.name_text ( wanted ) );

		scope->slots [ static_cast < size_t > ( slot ) ] = given.named [ k ];

	}

	for ( int32_t i = 0; i < def.params; i++ ) {

		const param& item = code.params [ static_cast < size_t > ( def.first_param + i ) ];

		if ( item.type != param_kind::NORMAL && item.type != param_kind::KEYWORD_ONLY )
			continue;

		value& slot = scope->slots [ static_cast < size_t > ( i ) ];

		if ( !slot.empty ( ) )
			continue;

		if ( i < function->defaults.count ( ) && !function->defaults [ static_cast < size_t > ( i ) ].empty ( ) ) {

			slot = function->defaults [ static_cast < size_t > ( i ) ];

			continue;

		}

		return type_error ( name, L"() missing required argument: ", code.name_text ( item.name ) );

	}

	return true;

}

bool python::interpreter::call_function ( const value& callee, const arguments& given, value& out ) {

	function_object* function = static_cast < function_object* > ( callee.item );
	function_def& def = code.functions [ static_cast < size_t > ( function->definition ) ];

	if ( depth >= depth_limit )
		return raise_text ( W_RECURSION_ERROR, L"maximum recursion depth exceeded" );

	scope_object* scope = create < scope_object > ( memory, shape::SCOPE );
	value scope_value = value::adopt ( scope );

	scope->slots.resize ( static_cast < size_t > ( code.scopes [ static_cast < size_t > ( def.scope ) ].locals.count ( ) ) );
	scope->parent = function->scope;

	if ( !bind_arguments ( def, function, given, scope ) )
		return false;

	if ( def.generator ) {

		generator_object* made = create < generator_object > ( memory, shape::GENERATOR );

		made->function = callee;
		made->scope = scope_value;
		out = value::adopt ( made );

		return true;

	}

	def.calls++;

	if ( chosen != mode::INTERPRET && compiler && !def.compiled && ( def.calls >= compile_threshold || def.loops ) )
		compiler->compile ( *this, function->definition );

	frame at;

	at.scope = scope_value;
	at.function = callee;
	at.caller = top;
	top = &at;
	depth++;

	compiled_entry entry = code.functions [ static_cast < size_t > ( function->definition ) ].compiled;

	if ( entry && chosen != mode::INTERPRET ) {

		bool ok = entry ( *this, at, out );

		top = at.caller;
		depth--;

		return ok;

	}

	flow result = run_block ( def.body );

	top = at.caller;
	depth--;

	if ( result == flow::RAISE )
		return false;

	if ( result == flow::RETURN && !at.returned.empty ( ) )
		out = base::move ( at.returned );
	else
		out = value::none ( );

	return true;

}

python::flow python::interpreter::run_function_body ( frame& at, int32_t function ) {

	frame* saved = top;

	at.caller = saved;
	top = &at;

	flow result = run_block ( code.functions [ static_cast < size_t > ( function ) ].body );

	top = saved;

	return result;

}

bool python::interpreter::instantiate ( const value& owner, const arguments& given, value& out ) {

	const class_object* made_class = as_class ( owner );

	if ( made_class->native >= 0 && !made_class->exception )
		return construct_native ( made_class->native, given, out );

	instance_object* made = create < instance_object > ( memory, shape::INSTANCE );
	value held = value::adopt ( made );

	made->owner = owner;

	if ( made_class->exception ) {

		sequence_object* args = new_sequence ( memory, shape::TUPLE );

		for ( int32_t i = 0; i < given.count; i++ )
			args->items.push ( given.items [ i ] );

		if ( !table_set ( made->attributes, code.names [ W_ARGS ], value::adopt ( args ) ) )
			return false;

	}

	value init;

	if ( lookup_word ( owner, W_D_INIT, init ) ) {

		value result;

		if ( !bind_found ( init, held, owner, init ) )
			return false;

		if ( !call_value ( init, given, result ) )
			return false;

		if ( !result.none_value ( ) )
			return type_error ( L"__init__() should return None" );

	} else if ( !made_class->exception && ( given.count || given.named_count ) )
		return type_error ( as_str ( made_class->name )->text ( ), L"() takes no arguments" );

	out = held;

	return true;

}

int32_t python::interpreter::resume ( generator_object* generator, const value& sent, value& item ) {

	if ( generator->state == run_state::DONE )
		return 0;

	if ( generator->state == run_state::RUNNING ) {

		raise_text ( W_VALUE_ERROR, L"generator already executing" );

		return -1;

	}

	bool fresh = generator->state == run_state::FRESH;

	if ( fresh && !sent.none_value ( ) && !sent.empty ( ) ) {

		type_error ( L"can't send non-None value to a just-started generator" );

		return -1;

	}

	if ( depth >= depth_limit ) {

		raise_text ( W_RECURSION_ERROR, L"maximum recursion depth exceeded" );

		return -1;

	}

	value keep = value::share ( generator );
	const function_object* function = static_cast < const function_object* > ( generator->function.item );
	int32_t body = code.functions [ static_cast < size_t > ( function->definition ) ].body;
	frame at;

	generator->sent = sent;
	at.scope = generator->scope;
	at.function = generator->function;
	at.generator = generator;
	at.resuming = !fresh;
	at.caller = top;
	top = &at;
	depth++;
	generator->state = run_state::RUNNING;

	flow result = run_block ( body );

	top = at.caller;
	depth--;

	if ( result == flow::YIELD ) {

		generator->state = run_state::SUSPENDED;
		item = base::move ( generator->yielded );
		generator->yielded.clear ( );

		return 1;

	}

	generator->state = run_state::DONE;
	generator->positions.clear ( );
	generator->saved.clear ( );
	generator->scope.clear ( );

	if ( result == flow::RAISE ) {

		if ( raised_is ( W_STOP_ITERATION ) ) {

			raised.clear ( );
			raised_line = 0;
			raise_text ( W_RUNTIME_ERROR, L"generator raised StopIteration" );

		}

		return -1;

	}

	return 0;

}

bool python::interpreter::lookup_class ( const value& owner, const value& name, value& out ) const {

	const str_object* key = as_str ( name );

	for ( const class_object* at = owner.is ( shape::CLASS ) ? as_class ( owner ) : nullptr; at; ) {

		const entry* found = find_text ( at->attributes, key );

		if ( found ) {

			out = found->item;

			return true;

		}

		if ( !at->base.is ( shape::CLASS ) )
			break;

		at = as_class ( at->base );

	}

	return false;

}

bool python::interpreter::lookup_word ( const value& owner, int32_t name, value& out ) const {

	return lookup_class ( owner, code.names [ static_cast < size_t > ( name ) ], out );

}

bool python::interpreter::bind_found ( const value& found, const value& self, const value& owner, value& out ) {

	if ( found.is ( shape::FUNCTION ) ) {

		if ( self.empty ( ) ) {

			out = found;

			return true;

		}

		method_object* made = create < method_object > ( memory, shape::METHOD );

		made->function = found;
		made->self = self;
		out = value::adopt ( made );

		return true;

	}

	if ( found.is ( shape::WRAPPER ) ) {

		const wrapper_object* wrapper = static_cast < const wrapper_object* > ( found.item );

		if ( wrapper->mode == wrap::STATIC ) {

			out = wrapper->function;

			return true;

		}

		if ( wrapper->mode == wrap::CLASS ) {

			method_object* made = create < method_object > ( memory, shape::METHOD );

			made->function = wrapper->function;
			made->self = owner;
			out = value::adopt ( made );

			return true;

		}

		if ( self.empty ( ) ) {

			out = found;

			return true;

		}

		value getter = wrapper->function;
		arguments call;

		call.items = &self;
		call.count = 1;

		return call_value ( getter, call, out );

	}

	out = found;

	return true;

}

bool python::interpreter::find_attribute ( const value& self, int32_t name, value& out, bool& found ) {

	found = true;

	const value& name_value = code.names [ static_cast < size_t > ( name ) ];

	if ( self.tag == kind::OBJECT ) {

		switch ( self.item->type ) {

			case shape::INSTANCE: {

				instance_object* instance = as_instance ( self );
				value owner = instance->owner;
				value from_class;
				bool in_class = lookup_class ( owner, name_value, from_class );

				if ( in_class && from_class.is ( shape::WRAPPER ) && static_cast < wrapper_object* > ( from_class.item )->mode == wrap::PROPERTY )
					return bind_found ( from_class, self, owner, out );

				const entry* own = find_text ( instance->attributes, as_str ( name_value ) );

				if ( own ) {

					out = own->item;

					return true;

				}

				if ( in_class )
					return bind_found ( from_class, self, owner, out );

				if ( name == W_D_CLASS ) {

					out = owner;

					return true;

				}

				value hook;

				if ( name != W_D_GETATTR && lookup_word ( owner, W_D_GETATTR, hook ) ) {

					value key = name_value;
					arguments call;

					call.items = &key;
					call.count = 1;

					if ( !bind_found ( hook, self, owner, hook ) )
						return false;

					return call_value ( hook, call, out );

				}

				found = false;

				return true;

			}

			case shape::CLASS: {

				class_object* owner = as_class ( self );

				if ( name == W_D_NAME ) {

					out = owner->name;

					return true;

				}

				value from_class;

				if ( lookup_class ( self, name_value, from_class ) ) {

					if ( from_class.is ( shape::WRAPPER ) && static_cast < wrapper_object* > ( from_class.item )->mode == wrap::PROPERTY ) {

						out = from_class;

						return true;

					}

					return bind_found ( from_class, value ( ), self, out );

				}

				if ( owner->native >= 0 && !owner->exception && name >= W_SPLIT && name <= W_SEND ) {

					builtin_object* made = create < builtin_object > ( memory, shape::BUILTIN );

					made->name = name;
					made->self = self;
					out = value::adopt ( made );

					return true;

				}

				found = false;

				return true;

			}

			case shape::MODULE:
				return module_attribute ( static_cast < module_object* > ( self.item ), name, out, found );

			case shape::SUPER: {

				const super_object* proxy = static_cast < const super_object* > ( self.item );
				value start = proxy->start;
				value target = proxy->self;
				value from_class;

				if ( lookup_class ( start, name_value, from_class ) )
					return bind_found ( from_class, target, class_of ( target ), out );

				if ( name == W_D_INIT || name == W_D_STR || name == W_D_REPR ) {

					builtin_object* made = create < builtin_object > ( memory, shape::BUILTIN );

					made->name = name;
					made->self = target;
					made->label = start;
					out = value::adopt ( made );

					return true;

				}

				found = false;

				return true;

			}

			case shape::FUNCTION:

				if ( name == W_D_NAME ) {

					out = code.names [ static_cast < size_t > ( code.functions [ static_cast < size_t > ( static_cast < function_object* > ( self.item )->definition ) ].name ) ];

					return true;

				}

				found = false;

				return true;

			case shape::BUILTIN:

				if ( name == W_D_NAME ) {

					const builtin_object* builtin = static_cast < const builtin_object* > ( self.item );

					out = builtin->name == W_HOST_CALL ? builtin->label : code.names [ static_cast < size_t > ( builtin->name ) ];

					return true;

				}

				found = false;

				return true;

			case shape::RANGE:
			case shape::SLICE: {

				if ( name != W_START && name != W_STOP && name != W_STEP )
					break;

				if ( self.is ( shape::RANGE ) ) {

					const range_object* r = static_cast < const range_object* > ( self.item );

					out = value::integer ( name == W_START ? r->start : ( name == W_STOP ? r->stop : r->step ) );

				} else {

					const slice_object* s = static_cast < const slice_object* > ( self.item );

					out = name == W_START ? s->start : ( name == W_STOP ? s->stop : s->step );

				}

				return true;

			}

			case shape::WRAPPER:

				if ( name == W_SETTER ) {

					builtin_object* made = create < builtin_object > ( memory, shape::BUILTIN );

					made->name = W_SETTER;
					made->self = self;
					out = value::adopt ( made );

					return true;

				}

				break;

			default:
				break;

		}

	}

	if ( name == W_D_CLASS ) {

		out = class_of ( self );

		return true;

	}

	if ( has_native_method ( self, name ) ) {

		builtin_object* made = create < builtin_object > ( memory, shape::BUILTIN );

		made->name = name;
		made->self = self;
		out = value::adopt ( made );

		return true;

	}

	found = false;

	return true;

}

bool python::interpreter::get_attribute ( const value& self, int32_t name, value& out ) {

	bool found = false;

	if ( !find_attribute ( self, name, out, found ) )
		return false;

	if ( found )
		return true;

	if ( self.is ( shape::MODULE ) )
		return raise_text ( W_ATTRIBUTE_ERROR, L"module has no attribute '", code.name_text ( name ), L"'" );

	if ( self.is ( shape::CLASS ) )
		return raise_text ( W_ATTRIBUTE_ERROR, L"type object has no attribute '", code.name_text ( name ), L"'" );

	base::list < wchar_t > text;

	for ( const wchar_t* at = L"'"; *at; at++ )
		text.push ( *at );

	for ( const wchar_t* at = type_name ( self ); *at; at++ )
		text.push ( *at );

	for ( const wchar_t* at = L"' object has no attribute '"; *at; at++ )
		text.push ( *at );

	for ( const wchar_t* at = code.name_text ( name ); *at; at++ )
		text.push ( *at );

	text.push ( L'\'' );
	text.push ( 0 );

	return raise_text ( W_ATTRIBUTE_ERROR, text.data ( ) );

}

bool python::interpreter::set_attribute ( const value& self, int32_t name, const value& item ) {

	const value& name_value = code.names [ static_cast < size_t > ( name ) ];

	if ( self.is ( shape::INSTANCE ) ) {

		instance_object* instance = as_instance ( self );
		value from_class;

		if ( lookup_class ( instance->owner, name_value, from_class ) && from_class.is ( shape::WRAPPER ) ) {

			const wrapper_object* wrapper = static_cast < const wrapper_object* > ( from_class.item );

			if ( wrapper->mode == wrap::PROPERTY ) {

				if ( wrapper->setter.empty ( ) )
					return raise_text ( W_ATTRIBUTE_ERROR, L"can't set attribute '", code.name_text ( name ), L"'" );

				value given [ 2 ] = { self, item };
				value setter = wrapper->setter;
				value result;
				arguments call;

				call.items = given;
				call.count = 2;

				return call_value ( setter, call, result );

			}

		}

		return table_set ( instance->attributes, name_value, item );

	}

	if ( self.is ( shape::CLASS ) )
		return table_set ( as_class ( self )->attributes, name_value, item );

	if ( self.is ( shape::MODULE ) )
		return table_set ( static_cast < module_object* > ( self.item )->attributes, name_value, item );

	return raise_text ( W_ATTRIBUTE_ERROR, L"'", type_name ( self ), L"' object attribute is read-only" );

}

bool python::interpreter::delete_attribute ( const value& self, int32_t name ) {

	table* map = nullptr;

	if ( self.is ( shape::INSTANCE ) )
		map = &as_instance ( self )->attributes;
	else if ( self.is ( shape::CLASS ) )
		map = &as_class ( self )->attributes;

	if ( !map )
		return raise_text ( W_ATTRIBUTE_ERROR, L"'", type_name ( self ), L"' object attribute is read-only" );

	bool found = false;
	value removed;

	if ( !table_remove ( *map, code.names [ static_cast < size_t > ( name ) ], found, removed ) )
		return false;

	if ( !found )
		return raise_text ( W_ATTRIBUTE_ERROR, code.name_text ( name ) );

	return true;

}

bool python::interpreter::call_attribute ( const value& self, int32_t name, const arguments& given, value& out ) {

	if ( self.is ( shape::INSTANCE ) ) {

		instance_object* instance = as_instance ( self );
		const value& name_value = code.names [ static_cast < size_t > ( name ) ];
		const entry* own = find_text ( instance->attributes, as_str ( name_value ) );

		if ( own ) {

			value function = own->item;

			return call_value ( function, given, out );

		}

		value owner = instance->owner;
		value from_class;

		if ( lookup_class ( owner, name_value, from_class ) && from_class.is ( shape::FUNCTION ) )
			return call_with_self ( from_class, self, given, out );

	} else if ( self.tag != kind::OBJECT || ( self.item->type != shape::CLASS && self.item->type != shape::MODULE && self.item->type != shape::SUPER ) ) {

		if ( has_native_method ( self, name ) )
			return call_native_method ( name, self, given, out );

	}

	value function;

	if ( !get_attribute ( self, name, function ) )
		return false;

	return call_value ( function, given, out );

}

bool python::interpreter::dunder ( const value& self, int32_t name, const arguments& given, value& out, bool& found ) {

	found = false;

	if ( !self.is ( shape::INSTANCE ) || name < 0 )
		return true;

	value owner = as_instance ( self )->owner;
	value function;

	if ( !lookup_word ( owner, name, function ) )
		return true;

	found = true;

	if ( function.is ( shape::FUNCTION ) )
		return call_with_self ( function, self, given, out );

	if ( !bind_found ( function, self, owner, function ) )
		return false;

	return call_value ( function, given, out );

}

bool python::interpreter::dunder_one ( const value& self, int32_t name, const value& other, value& out, bool& found ) {

	arguments call;

	call.items = &other;
	call.count = 1;

	return dunder ( self, name, call, out, found );

}
