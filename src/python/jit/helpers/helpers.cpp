#include "python/jit/helpers/helpers.h"

python::jit_offsets python::compiled_access::offsets ( interpreter& owner ) {

	jit_offsets made;
	const char* base_address = reinterpret_cast < const char* > ( &owner );
	jit_context context;
	const char* context_address = reinterpret_cast < const char* > ( &context );
	iterator_object probe;
	const char* probe_address = reinterpret_cast < const char* > ( &probe );

	made.steps = static_cast < int32_t > ( reinterpret_cast < const char* > ( &owner.steps ) - base_address );
	made.limit = static_cast < int32_t > ( reinterpret_cast < const char* > ( &owner.step_limit ) - base_address );
	made.line = static_cast < int32_t > ( reinterpret_cast < const char* > ( &owner.line ) - base_address );
	made.allocated = static_cast < int32_t > ( reinterpret_cast < const char* > ( &owner.memory.allocated ) - base_address );
	made.threshold = static_cast < int32_t > ( reinterpret_cast < const char* > ( &owner.collect_threshold ) - base_address );
	made.context_owner = static_cast < int32_t > ( reinterpret_cast < const char* > ( &context.owner ) - context_address );
	made.context_slots = static_cast < int32_t > ( reinterpret_cast < const char* > ( &context.slots ) - context_address );
	made.context_temps = static_cast < int32_t > ( reinterpret_cast < const char* > ( &context.temps ) - context_address );
	made.value_tag = static_cast < int32_t > ( __builtin_offsetof ( value, tag ) );
	made.value_number = static_cast < int32_t > ( __builtin_offsetof ( value, number ) );
	made.object_type = static_cast < int32_t > ( reinterpret_cast < const char* > ( &probe.type ) - probe_address );
	made.walk_mode = static_cast < int32_t > ( reinterpret_cast < const char* > ( &probe.mode ) - probe_address );
	made.walk_index = static_cast < int32_t > ( reinterpret_cast < const char* > ( &probe.index ) - probe_address );
	made.walk_stop = static_cast < int32_t > ( reinterpret_cast < const char* > ( &probe.stop ) - probe_address );
	made.walk_step = static_cast < int32_t > ( reinterpret_cast < const char* > ( &probe.step ) - probe_address );

	return made;

}

const python::node& python::compiled_access::node_at ( interpreter& owner, int32_t index ) {

	return owner.code.nodes [ static_cast < size_t > ( index ) ];

}

bool python::compiled_access::enter ( interpreter& owner, frame& at, value& result ) {

	const function_object* function = static_cast < const function_object* > ( at.function.item );
	const function_def& def = owner.code.functions [ static_cast < size_t > ( function->definition ) ];
	const jit_function* compiled = static_cast < const jit_function* > ( def.compiled_state );

	if ( !compiled || !compiled->entry ) {

		flow outcome = owner.run_block ( def.body );

		if ( outcome == flow::RAISE )
			return false;

		result = outcome == flow::RETURN && !at.returned.empty ( ) ? base::move ( at.returned ) : value::none ( );

		return true;

	}

	value inline_temps [ 16 ];
	base::list < value > spilled;
	value* temps = inline_temps;

	if ( compiled->temps > 16 ) {

		spilled.resize ( static_cast < size_t > ( compiled->temps ) );
		temps = spilled.data ( );

	}

	jit_context context;
	scope_object* scope = static_cast < scope_object* > ( at.scope.item );

	context.owner = &owner;
	context.slots = scope ? scope->slots.data ( ) : nullptr;
	context.temps = temps;
	context.at = &at;

	int32_t status = reinterpret_cast < jit_native > ( compiled->entry ) ( &context );

	if ( status == jit_status_raise )
		return false;

	result = status == jit_status_return && !at.returned.empty ( ) ? base::move ( at.returned ) : value::none ( );

	return true;

}

int32_t python::compiled_access::evaluate ( jit_context* context, int32_t index, value* out ) {

	value result;

	if ( !context->owner->evaluate ( index, result ) )
		return 0;

	*out = base::move ( result );

	return 1;

}

int32_t python::compiled_access::execute ( jit_context* context, int32_t index ) {

	return static_cast < int32_t > ( context->owner->execute ( index ) );

}

int32_t python::compiled_access::binary ( jit_context* context, int32_t packed, value* left, value* right ) {

	value result;
	value a = *left;
	value b = *right;

	if ( !context->owner->binary ( static_cast < op > ( packed & 0xFF ), a, b, result ) )
		return 0;

	context->temps [ packed >> 8 ] = base::move ( result );

	return 1;

}

int32_t python::compiled_access::inplace ( jit_context* context, int32_t packed, value* left, value* right ) {

	value result;
	value a = *left;
	value b = *right;

	if ( !context->owner->inplace ( static_cast < op > ( packed & 0xFF ), a, b, result ) )
		return 0;

	context->temps [ packed >> 8 ] = base::move ( result );

	return 1;

}

int32_t python::compiled_access::unary ( jit_context* context, int32_t packed, value* operand ) {

	value result;
	value a = *operand;

	if ( !context->owner->unary ( static_cast < op > ( packed & 0xFF ), a, result ) )
		return 0;

	context->temps [ packed >> 8 ] = base::move ( result );

	return 1;

}

int32_t python::compiled_access::truthy ( jit_context* context, value* item ) {

	bool holds = false;
	value held = *item;

	if ( !context->owner->truthy ( held, holds ) )
		return -1;

	return holds ? 1 : 0;

}

int32_t python::compiled_access::compare ( jit_context* context, int32_t mark, value* left, value* right ) {

	bool holds = false;
	value a = *left;
	value b = *right;

	if ( !context->owner->compare_one ( static_cast < op > ( mark ), a, b, holds ) )
		return -1;

	return holds ? 1 : 0;

}

int32_t python::compiled_access::copy ( jit_context* context, value* target, value* source ) {

	if ( target != source )
		*target = *source;

	return 1;

}

int32_t python::compiled_access::store ( jit_context* context, int32_t index, value* source ) {

	value item = *source;

	return context->owner->store ( index, item ) ? 1 : 0;

}

int32_t python::compiled_access::unbound ( jit_context* context, int32_t index ) {

	value probe;

	return context->owner->load_name ( node_at ( *context->owner, index ), probe ) ? 1 : 0;

}

int32_t python::compiled_access::iterate ( jit_context* context, value* item ) {

	value made;
	value source = *item;

	if ( !context->owner->iterate ( source, made ) )
		return 0;

	*item = base::move ( made );

	return 1;

}

int32_t python::compiled_access::step ( jit_context* context, value* iterator, value* out ) {

	value got;
	value source = *iterator;
	int32_t result = context->owner->step ( source, got );

	if ( result == 1 )
		*out = base::move ( got );

	return result;

}

int32_t python::compiled_access::call ( jit_context* context, int32_t packed, int32_t target ) {

	int32_t first = packed & 0xFFFF;
	int32_t count = packed >> 16;
	value callee = context->temps [ first ];
	value result;
	arguments given;

	given.items = context->temps + first + 1;
	given.count = count;

	if ( !context->owner->call_value ( callee, given, result ) )
		return 0;

	context->temps [ target ] = base::move ( result );

	return 1;

}

int32_t python::compiled_access::call_method ( jit_context* context, int32_t index, int32_t first, int32_t target ) {

	interpreter& owner = *context->owner;
	const node& at = node_at ( owner, index );
	const node& callee = node_at ( owner, at.a );
	value self = context->temps [ first ];
	value result;
	arguments given;

	given.items = context->temps + first + 1;
	given.count = at.count;

	if ( !owner.call_attribute ( self, callee.name, given, result ) )
		return 0;

	context->temps [ target ] = base::move ( result );

	return 1;

}

int32_t python::compiled_access::set_return ( jit_context* context, value* source ) {

	context->at->returned = source ? *source : value::none ( );

	return 1;

}

int32_t python::compiled_access::overrun ( jit_context* context ) {

	context->owner->raise_text ( W_RUNTIME_ERROR, L"the script ran past its step limit" );

	return 0;

}

int32_t python::compiled_access::collect ( jit_context* context ) {

	context->owner->maybe_collect ( );

	return 1;

}
