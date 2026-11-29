#include "python/values/values.h"

void python::unlink ( object* item ) {

	if ( item->prev ) {

		item->prev->next = item->next;
		item->next->prev = item->prev;
		item->prev = nullptr;
		item->next = nullptr;

	}

}

void python::destroy ( object* item ) {

	unlink ( item );

	switch ( item->type ) {

		case shape::BIG:
			delete static_cast < big_object* > ( item );
			break;

		case shape::STR:
			delete static_cast < str_object* > ( item );
			break;

		case shape::BYTES:
			delete static_cast < bytes_object* > ( item );
			break;

		case shape::LIST:
		case shape::TUPLE:
			delete static_cast < sequence_object* > ( item );
			break;

		case shape::DICT:
		case shape::SET:
			delete static_cast < dict_object* > ( item );
			break;

		case shape::FUNCTION:
			delete static_cast < function_object* > ( item );
			break;

		case shape::BUILTIN:
			delete static_cast < builtin_object* > ( item );
			break;

		case shape::CLASS:
			delete static_cast < class_object* > ( item );
			break;

		case shape::INSTANCE:
			delete static_cast < instance_object* > ( item );
			break;

		case shape::METHOD:
			delete static_cast < method_object* > ( item );
			break;

		case shape::RANGE:
			delete static_cast < range_object* > ( item );
			break;

		case shape::ITERATOR:
			delete static_cast < iterator_object* > ( item );
			break;

		case shape::GENERATOR:
			delete static_cast < generator_object* > ( item );
			break;

		case shape::MODULE:
			delete static_cast < module_object* > ( item );
			break;

		case shape::SCOPE:
			delete static_cast < scope_object* > ( item );
			break;

		case shape::SLICE:
			delete static_cast < slice_object* > ( item );
			break;

		case shape::WRAPPER:
			delete static_cast < wrapper_object* > ( item );
			break;

		case shape::SUPER:
			delete static_cast < super_object* > ( item );
			break;

	}

}

void python::clear_contents ( object* item ) {

	switch ( item->type ) {

		case shape::LIST:
		case shape::TUPLE: {

			base::list < value > held = base::move ( static_cast < sequence_object* > ( item )->items );

			break;

		}

		case shape::DICT:
		case shape::SET: {

			table held = base::move ( static_cast < dict_object* > ( item )->map );

			break;

		}

		case shape::FUNCTION: {

			function_object* f = static_cast < function_object* > ( item );
			base::list < value > held = base::move ( f->defaults );

			f->scope.clear ( );
			f->owner.clear ( );

			break;

		}

		case shape::BUILTIN: {

			builtin_object* b = static_cast < builtin_object* > ( item );

			b->self.clear ( );
			b->label.clear ( );

			break;

		}

		case shape::CLASS: {

			class_object* c = static_cast < class_object* > ( item );
			table held = base::move ( c->attributes );

			c->name.clear ( );
			c->base.clear ( );

			break;

		}

		case shape::INSTANCE: {

			instance_object* i = static_cast < instance_object* > ( item );
			table held = base::move ( i->attributes );

			i->owner.clear ( );

			break;

		}

		case shape::METHOD: {

			method_object* m = static_cast < method_object* > ( item );

			m->function.clear ( );
			m->self.clear ( );

			break;

		}

		case shape::ITERATOR: {

			iterator_object* i = static_cast < iterator_object* > ( item );
			base::list < value > held = base::move ( i->parts );

			i->source.clear ( );
			i->function.clear ( );

			break;

		}

		case shape::SCOPE: {

			scope_object* s = static_cast < scope_object* > ( item );
			base::list < value > held = base::move ( s->slots );

			s->parent.clear ( );

			break;

		}

		case shape::GENERATOR: {

			generator_object* g = static_cast < generator_object* > ( item );
			base::list < value > held = base::move ( g->saved );

			g->function.clear ( );
			g->scope.clear ( );
			g->yielded.clear ( );
			g->sent.clear ( );

			break;

		}

		case shape::MODULE: {

			module_object* m = static_cast < module_object* > ( item );
			table held = base::move ( m->attributes );

			m->name.clear ( );

			break;

		}

		case shape::SLICE: {

			slice_object* s = static_cast < slice_object* > ( item );

			s->start.clear ( );
			s->stop.clear ( );
			s->step.clear ( );

			break;

		}

		case shape::WRAPPER: {

			wrapper_object* w = static_cast < wrapper_object* > ( item );

			w->function.clear ( );
			w->setter.clear ( );

			break;

		}

		case shape::SUPER: {

			super_object* s = static_cast < super_object* > ( item );

			s->start.clear ( );
			s->self.clear ( );

			break;

		}

		default:
			break;

	}

}

void python::visit_children ( object* item, void ( *visit ) ( object* child, void* context ), void* context ) {

	auto one = [ & ] ( const value& held ) {

		if ( held.tag == kind::OBJECT )
			visit ( held.item, context );

	};

	auto many = [ & ] ( const base::list < value >& held ) {

		for ( const value& part : held )
			one ( part );

	};

	auto map = [ & ] ( const table& held ) {

		for ( const entry& part : held.entries ) {

			one ( part.key );
			one ( part.item );

		}

	};

	switch ( item->type ) {

		case shape::LIST:
		case shape::TUPLE:
			many ( static_cast < sequence_object* > ( item )->items );
			break;

		case shape::DICT:
		case shape::SET:
			map ( static_cast < dict_object* > ( item )->map );
			break;

		case shape::FUNCTION: {

			function_object* f = static_cast < function_object* > ( item );

			one ( f->scope );
			one ( f->owner );
			many ( f->defaults );

			break;

		}

		case shape::BUILTIN: {

			builtin_object* b = static_cast < builtin_object* > ( item );

			one ( b->self );
			one ( b->label );

			break;

		}

		case shape::CLASS: {

			class_object* c = static_cast < class_object* > ( item );

			one ( c->name );
			one ( c->base );
			map ( c->attributes );

			break;

		}

		case shape::INSTANCE: {

			instance_object* i = static_cast < instance_object* > ( item );

			one ( i->owner );
			map ( i->attributes );

			break;

		}

		case shape::METHOD: {

			method_object* m = static_cast < method_object* > ( item );

			one ( m->function );
			one ( m->self );

			break;

		}

		case shape::ITERATOR: {

			iterator_object* i = static_cast < iterator_object* > ( item );

			one ( i->source );
			one ( i->function );
			many ( i->parts );

			break;

		}

		case shape::SCOPE: {

			scope_object* s = static_cast < scope_object* > ( item );

			many ( s->slots );
			one ( s->parent );

			break;

		}

		case shape::GENERATOR: {

			generator_object* g = static_cast < generator_object* > ( item );

			one ( g->function );
			one ( g->scope );
			many ( g->saved );
			one ( g->yielded );
			one ( g->sent );

			break;

		}

		case shape::MODULE: {

			module_object* m = static_cast < module_object* > ( item );

			one ( m->name );
			map ( m->attributes );

			break;

		}

		case shape::SLICE: {

			slice_object* s = static_cast < slice_object* > ( item );

			one ( s->start );
			one ( s->stop );
			one ( s->step );

			break;

		}

		case shape::WRAPPER: {

			wrapper_object* w = static_cast < wrapper_object* > ( item );

			one ( w->function );
			one ( w->setter );

			break;

		}

		case shape::SUPER: {

			super_object* s = static_cast < super_object* > ( item );

			one ( s->start );
			one ( s->self );

			break;

		}

		default:
			break;

	}

}

void python::lower_reference ( object* child, void* context ) {

	child->gc_refs--;

}

void python::mark_reachable ( object* child, void* context ) {

	if ( child->marked )
		return;

	child->marked = true;
	static_cast < base::list < object* >* > ( context )->push ( child );

}

int64_t python::collect_cycles ( heap& memory ) {

	base::list < object* > all;
	base::list < object* > work;
	base::list < object* > garbage;

	all.reserve ( static_cast < size_t > ( memory.count ) );

	for ( object* at = memory.head.next; at != &memory.head; at = at->next ) {

		at->gc_refs = at->refs;
		at->marked = false;
		all.push ( at );

	}

	for ( object* at : all )
		visit_children ( at, lower_reference, nullptr );

	for ( object* at : all ) {

		if ( at->gc_refs > 0 && !at->marked ) {

			at->marked = true;
			work.push ( at );

		}

	}

	while ( !work.empty ( ) ) {

		object* at = work.back ( );

		work.pop ( );
		visit_children ( at, mark_reachable, &work );

	}

	for ( object* at : all ) {

		if ( !at->marked )
			garbage.push ( at );

	}

	for ( object* at : garbage )
		at->refs++;

	for ( object* at : garbage )
		clear_contents ( at );

	for ( object* at : garbage )
		drop ( at );

	memory.count = all.count ( ) - garbage.count ( );
	memory.allocated = 0;

	return garbage.count ( );

}

void python::release_all ( heap& memory ) {

	base::list < object* > all;

	for ( object* at = memory.head.next; at != &memory.head; at = at->next )
		all.push ( at );

	for ( object* at : all )
		at->refs++;

	for ( object* at : all )
		clear_contents ( at );

	for ( object* at : all ) {

		at->refs = 1;
		drop ( at );

	}

	memory.count = 0;

}

python::str_object* python::new_str ( heap& memory, const wchar_t* chars, int32_t length ) {

	str_object* made = create < str_object > ( memory, shape::STR );

	if ( length < 0 ) {

		length = 0;

		while ( chars [ length ] )
			length++;

	}

	made->chars.resize ( static_cast < size_t > ( length + 1 ) );

	if ( length )
		__builtin_memcpy ( made->chars.data ( ), chars, static_cast < size_t > ( length ) * sizeof ( wchar_t ) );

	made->chars [ static_cast < size_t > ( length ) ] = 0;

	return made;

}

python::big_object* python::new_big ( heap& memory ) {

	return create < big_object > ( memory, shape::BIG );

}

python::bytes_object* python::new_bytes ( heap& memory ) {

	return create < bytes_object > ( memory, shape::BYTES );

}

python::sequence_object* python::new_sequence ( heap& memory, shape type ) {

	return create < sequence_object > ( memory, type );

}

python::dict_object* python::new_dict ( heap& memory, shape type ) {

	return create < dict_object > ( memory, type );

}
