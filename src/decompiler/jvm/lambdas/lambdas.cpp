#include "decompiler/jvm/lambdas/lambdas.h"
#include "decompiler/jvm/body/body.h"
#include "decompiler/java/types/types.h"
#include "loader/jvm/names/names.h"

decompiler::jvm::handle_info decompiler::jvm::read_handle ( const jvm_source& from, uint32_t index ) {

	handle_info made;
	const loader::jvm::pool_entry* item = from.source->entry ( from.owner, index );

	if ( !item || item->tag != loader::jvm::POOL_HANDLE )
		return made;

	made.kind = static_cast < uint8_t > ( item->a );
	made.member = item->b;
	made.ok = true;

	return made;

}

bool decompiler::jvm::class_is ( const jvm_source& from, uint32_t member, const char* name ) {

	const loader::jvm::pool_entry* item = from.source->entry ( from.owner, member );

	if ( !item || ( item->tag != loader::jvm::POOL_METHOD && item->tag != loader::jvm::POOL_INTERFACE_METHOD && item->tag != loader::jvm::POOL_FIELD ) )
		return false;

	const loader::jvm::pool_entry* owner = from.source->entry ( from.owner, item->a );

	return owner && owner->tag == loader::jvm::POOL_CLASS && from.source->same ( from.owner, owner->a, name );

}

bool decompiler::jvm::member_named ( const jvm_source& from, uint32_t member, const char* owner, const char* name ) {

	if ( !class_is ( from, member, owner ) )
		return false;

	const loader::jvm::pool_entry* item = from.source->entry ( from.owner, member );
	const loader::jvm::pool_entry* pair = item ? from.source->entry ( from.owner, item->b ) : nullptr;

	return pair && pair->tag == loader::jvm::POOL_NAME_TYPE && from.source->same ( from.owner, pair->a, name );

}

bool decompiler::jvm::null_check_idiom ( const jvm_sim& sim, int32_t at, int32_t end ) {

	if ( at < 0 || at + 3 >= end || end > sim.code.count ( ) )
		return false;

	const ::jvm::instruction& copy = sim.code [ static_cast < size_t > ( at ) ];
	const ::jvm::instruction& check = sim.code [ static_cast < size_t > ( at + 1 ) ];
	const ::jvm::instruction& drop = sim.code [ static_cast < size_t > ( at + 2 ) ];
	const ::jvm::instruction& site = sim.code [ static_cast < size_t > ( at + 3 ) ];

	if ( copy.code != 0x59 || drop.code != 0x57 || site.code != 0xBA )
		return false;

	if ( check.code == 0xB8 )
		return member_named ( sim.from, check.index, "java/util/Objects", "requireNonNull" );

	if ( check.code == 0xB6 )
		return member_named ( sim.from, check.index, "java/lang/Object", "getClass" );

	return false;

}

int32_t decompiler::jvm::concat_node ( java::method_state& state, jvm_sim& sim, const bootstrap_info& boot, const base::list < int32_t >& args, bool constants ) {

	base::list < int32_t > parts;

	if ( !constants ) {

		for ( int32_t value : args )
			parts.push ( value );

	} else {

		const loader::jvm::pool_entry* recipe = boot.args.empty ( ) ? nullptr : sim.from.source->entry ( sim.from.owner, boot.args [ 0 ] );

		if ( !recipe || recipe->tag != loader::jvm::POOL_STRING )
			return -1;

		base::writer text;
		base::writer literal;
		int32_t next = 0;
		int32_t constant = 1;

		utf8_text ( *sim.from.source, sim.from.owner, recipe->a, text );

		auto flush = [ & ] ( ) {

			if ( !literal.size ( ) )
				return;

			int32_t made = java::add_node ( state, java::node_kind::STRING );
			int32_t offset = java::add_text ( state, literal.text ( ) );

			java::node_at ( state, made ).text = offset;
			java::node_at ( state, made ).type = java::object_type ( state, L"java.lang.String" );
			parts.push ( made );
			literal.clear ( );

		};

		for ( const wchar_t* at = text.text ( ); *at; at++ ) {

			if ( *at == 1 ) {

				flush ( );

				if ( next < args.count ( ) )
					parts.push ( args [ static_cast < size_t > ( next++ ) ] );

				continue;

			}

			if ( *at == 2 ) {

				if ( constant >= boot.args.count ( ) )
					continue;

				uint16_t index = boot.args [ static_cast < size_t > ( constant++ ) ];
				const loader::jvm::pool_entry* fixed = sim.from.source->entry ( sim.from.owner, index );

				if ( fixed && fixed->tag == loader::jvm::POOL_STRING ) {

					base::writer piece;

					utf8_text ( *sim.from.source, sim.from.owner, fixed->a, piece );
					literal.add ( piece.text ( ) );

					continue;

				}

				flush ( );
				parts.push ( constant_node ( state, sim.from, index ) );

				continue;

			}

			literal.add ( *at );

		}

		flush ( );

	}

	state.groups.push ( parts );

	int32_t made = java::add_node ( state, java::node_kind::CONCAT );

	java::node_at ( state, made ).first = state.groups.count ( ) - 1;
	java::node_at ( state, made ).type = java::object_type ( state, L"java.lang.String" );

	return made;

}

int32_t decompiler::jvm::lambda_node ( java::method_state& state, jvm_sim& sim, const bootstrap_info& boot, const base::list < int32_t >& args, const java::java_type& type ) {

	if ( boot.args.count ( ) < 2 )
		return -1;

	handle_info impl = read_handle ( sim.from, boot.args [ 1 ] );

	if ( !impl.ok )
		return -1;

	java::member_info member;
	bool field = impl.kind >= 1 && impl.kind <= 4;

	if ( !member_of ( state, sim.from, impl.member, member, !field ) )
		return -1;

	int32_t made = -1;
	const wchar_t* name = java::text_at ( state, member.name );
	bool synthetic = member.own && name [ 0 ] == L'l' && name [ 1 ] == L'a' && name [ 2 ] == L'm' && name [ 3 ] == L'b' && name [ 4 ] == L'd' && name [ 5 ] == L'a' && name [ 6 ] == L'$';

	if ( synthetic && state.nesting < 6 ) {

		int32_t method = sim.from.source->resolve ( sim.from.owner, impl.member );

		if ( method >= 0 ) {

			java::method_state* child = new java::method_state ( );

			child->nesting = state.nesting + 1;

			if ( build_method ( *child, *sim.from.source, *sim.from.file, method ) ) {

				bool instance = impl.kind != 6;

				made = java::add_node ( state, java::node_kind::LAMBDA );
				child->outer = &state;
				child->is_lambda = true;
				child->outer_shift = instance ? 1 : 0;
				child->captured = base::max ( 0, args.count ( ) - child->outer_shift );
				java::node_at ( state, made ).value = state.children.count ( );
				state.children.push ( child );

			} else
				delete child;

		}

	}

	if ( made < 0 ) {

		made = java::add_node ( state, java::node_kind::METHOD_REFERENCE );

		if ( impl.kind == 8 ) {

			java::node_at ( state, made ).call = java::call_kind::CONSTRUCT_THIS;
			member.name = java::add_text ( state, L"new" );

		} else if ( !args.empty ( ) && ( impl.kind == 5 || impl.kind == 7 || impl.kind == 9 ) )
			java::node_at ( state, made ).a = args [ 0 ];

	}

	java::node& item = java::node_at ( state, made );

	item.member = member;
	item.type = type;
	item.first = state.arguments.count ( );
	item.count = args.count ( );

	for ( int32_t value : args )
		state.arguments.push ( value );

	if ( item.kind == java::node_kind::LAMBDA )
		state.children [ static_cast < size_t > ( item.value ) ]->outer_first = item.first;

	return made;

}

int32_t decompiler::jvm::dynamic_call ( java::method_state& state, jvm_sim& sim, uint32_t index ) {

	const loader::jvm::model& source = *sim.from.source;
	const loader::jvm::pool_entry* item = source.entry ( sim.from.owner, index );

	if ( !item || item->tag != loader::jvm::POOL_INVOKE_DYNAMIC )
		return -1;

	const loader::jvm::pool_entry* pair = source.entry ( sim.from.owner, item->b );

	if ( !pair || pair->tag != loader::jvm::POOL_NAME_TYPE )
		return -1;

	base::writer shape;

	utf8_text ( source, sim.from.owner, pair->b, shape );

	java::method_shape parsed;

	if ( !java::parse_method ( state, shape.text ( ), parsed ) )
		return -1;

	base::list < int32_t > args;

	args.resize ( static_cast < size_t > ( parsed.params.count ( ) ) );

	for ( int32_t i = parsed.params.count ( ) - 1; i >= 0; i-- )
		args [ static_cast < size_t > ( i ) ] = pop_value ( state, sim );

	bootstrap_info boot;
	handle_info handle;

	if ( read_bootstrap ( source, sim.from.owner, sim.from.layout, item->a, boot ) )
		handle = read_handle ( sim.from, boot.method );

	if ( handle.ok && class_is ( sim.from, handle.member, "java/lang/invoke/StringConcatFactory" ) ) {

		bool constants = member_named ( sim.from, handle.member, "java/lang/invoke/StringConcatFactory", "makeConcatWithConstants" );
		int32_t made = concat_node ( state, sim, boot, args, constants );

		if ( made >= 0 )
			return made;

	}

	if ( handle.ok && class_is ( sim.from, handle.member, "java/lang/invoke/LambdaMetafactory" ) ) {

		int32_t made = lambda_node ( state, sim, boot, args, parsed.result );

		if ( made >= 0 )
			return made;

	}

	int32_t made = java::add_node ( state, java::node_kind::DYNAMIC );
	int32_t name = pool_text ( state, sim.from, pair->a, false );
	java::node& entry = java::node_at ( state, made );

	entry.member.name = name;
	entry.type = parsed.result;
	entry.first = state.arguments.count ( );
	entry.count = args.count ( );

	for ( int32_t value : args )
		state.arguments.push ( value );

	return made;

}