#include "loader/dwarf/info/info.h"
#include "loader/dwarf/forms/forms.h"
#include "loader/dwarf/ranges/ranges.h"
#include "loader/dwarf/expressions/expressions.h"
#include "loader/dwarf/lines/lines.h"
#include "loader/dwarf/types/types.h"
#include "loader/dwarf/constants/constants.h"
#include "base/sort/sort.h"

namespace {

	template < typename type, typename less >
	void sort_once ( base::list < type >& items, less before ) {

		for ( size_t i = 1; i < items.size ( ); i++ ) {

			if ( before ( items [ i ], items [ i - 1 ] ) ) {

				base::sort ( items.data ( ), items.count ( ), before );

				return;

			}

		}

	}

	void set_text ( loader::dwarf::context& state, const loader::dwarf::die_view& view, bool qualified, base::text& out ) {

		base::list < wchar_t > made;

		if ( view.index < 0 )
			return;

		if ( !qualified && loader::dwarf::cached_name ( state, view, out ) )
			return;

		if ( qualified )
			loader::dwarf::qualified_name ( state, view, made );
		else
			loader::dwarf::plain_name ( state, view, made );

		loader::dwarf::finish_text ( made, out );

	}

	void set_linkage ( loader::dwarf::context& state, const loader::dwarf::origin_facts& facts, base::text& out ) {

		const uint8_t* text = nullptr;
		uint64_t length = 0;

		if ( facts.type_unit < 0 || !facts.linkage.present ( ) )
			return;

		const loader::dwarf::unit& owner = state.units [ static_cast < size_t > ( facts.type_unit ) ];

		if ( loader::dwarf::text_of ( state, owner, facts.linkage, text, length ) )
			loader::dwarf::make_text ( state, text, length, out );

	}

	void name_texts ( loader::dwarf::context& state, const loader::dwarf::die_view& view, const loader::dwarf::origin_facts& facts, base::text* plain, base::text* qualified ) {

		if ( facts.name_die < 0 )
			return;

		if ( facts.name_die == view.index ) {

			if ( plain )
				set_text ( state, view, false, *plain );

			if ( qualified )
				set_text ( state, view, true, *qualified );

			return;

		}

		loader::dwarf::die_view named;

		if ( !loader::dwarf::read_die ( state, facts.name_die, named ) )
			return;

		if ( plain )
			set_text ( state, named, false, *plain );

		if ( qualified )
			set_text ( state, named, true, *qualified );

	}

}

int32_t loader::dwarf::absorb_origin ( context& state, const die_view& current, origin_facts& out ) {

	const unit& owner = state.units [ static_cast < size_t > ( current.unit ) ];
	uint64_t value = 0;

	if ( out.name_die < 0 && current.name.present ( ) )
		out.name_die = current.index;

	if ( !out.linkage.present ( ) && current.linkage.present ( ) ) {

		out.linkage = current.linkage;
		out.type_unit = current.unit;

	}

	if ( !out.located && ( current.decl_file.present ( ) || current.decl_line.present ( ) ) ) {

		out.located = true;

		if ( unsigned_of ( current.decl_file, value ) )
			out.file = unit_file ( state, owner, value );

		if ( unsigned_of ( current.decl_line, value ) )
			out.line = static_cast < uint32_t > ( value );

	}

	if ( !out.type.present ( ) && current.type.present ( ) )
		out.type = current.type;

	if ( unsigned_of ( current.inline_kind, value ) && ( value == inl_inlined || value == inl_declared_inlined ) )
		out.inlined = true;

	out.external = out.external || current.external;
	out.artificial = out.artificial || current.artificial;

	int32_t next = target_of ( state, current.specification );

	if ( next < 0 )
		next = target_of ( state, current.origin );

	return next == current.index ? -1 : next;

}

void loader::dwarf::gather_origin ( context& state, const die_view& view, origin_facts& out ) {

	if ( view.unit < 0 )
		return;

	int32_t next = absorb_origin ( state, view, out );

	if ( next < 0 )
		return;

	die_view current;

	for ( int32_t hop = 1; hop < chain_limit && next >= 0; hop++ ) {

		if ( !read_die ( state, next, current ) )
			return;

		next = absorb_origin ( state, current, out );

	}

}

bool loader::dwarf::global_scope ( const context& state, int32_t die ) {

	int32_t parent = parent_of ( state, die );

	if ( parent < 0 )
		return true;

	uint32_t tag = tag_of ( state, parent );

	return tag == tag_compile_unit || tag == tag_partial_unit || tag == tag_namespace || tag == tag_type_unit || tag == tag_skeleton_unit;

}

void loader::dwarf::add_static ( context& state, const variable& item ) {

	global& made = state.out->globals.emplace ( );

	made.name.set ( item.name.get ( ) );
	made.qualified.set ( item.name.get ( ) );
	made.type.set ( item.type.get ( ) );
	made.address = item.where.address;
	made.file = item.file;
	made.line = item.line;
	made.local_static = true;

}

void loader::dwarf::collect_statics ( context& state, int32_t scope, int32_t depth ) {

	if ( depth > scope_limit )
		return;

	for ( int32_t child = child_after ( state, scope, scope ); child >= 0; child = child_after ( state, scope, child ) ) {

		uint32_t tag = tag_of ( state, child );

		if ( tag == tag_lexical_block )
			collect_statics ( state, child, depth + 1 );

		if ( tag != tag_variable )
			continue;

		die_view view;

		if ( !read_die ( state, child, view ) || view.location.kind != value_kind::BLOCK )
			continue;

		const unit& owner = state.units [ static_cast < size_t > ( view.unit ) ];
		location where = decode_location ( state, owner, view.location.block, view.location.length );

		if ( where.type != place::ADDRESS || tombstone ( state, owner, where.address ) )
			continue;

		base::list < variable > holder;

		collect_variable ( state, child, holder, false );

		if ( !holder.empty ( ) )
			add_static ( state, holder [ 0 ] );

	}

}

void loader::dwarf::collect_variable ( context& state, int32_t die, base::list < variable >& out, bool inside ) {

	die_view view;

	if ( !read_die ( state, die, view ) )
		return;

	const unit& owner = state.units [ static_cast < size_t > ( view.unit ) ];
	origin_facts facts;

	gather_origin ( state, view, facts );

	variable& item = out.emplace ( );

	name_texts ( state, view, facts, &item.name, nullptr );
	type_text ( state, facts.type, item.type );
	item.file = facts.file;
	item.line = facts.line;
	item.artificial = facts.artificial;

	const form_value& where = view.location;

	if ( where.kind == value_kind::BLOCK ) {

		item.where = decode_location ( state, owner, where.block, where.length );

		if ( inside && state.settings.globals && item.where.type == place::ADDRESS && !tombstone ( state, owner, item.where.address ) )
			add_static ( state, item );

	} else if ( where.kind == value_kind::OFFSET || where.kind == value_kind::LOCLISTX || ( where.kind == value_kind::CONSTANT && owner.shape.version < 4 && ( where.width == 4 || where.width == 8 ) ) ) {

		item.where.type = place::LIST;
		read_locations ( state, owner, where, item.ranges );

	} else if ( view.const_value.kind == value_kind::CONSTANT || view.const_value.kind == value_kind::SIGNED ) {

		item.where.type = place::CONSTANT;
		item.where.offset = signed_of ( view.const_value, true );
		item.where.address = view.const_value.number;

	} else if ( view.const_value.present ( ) )
		item.where.type = place::CONSTANT;

}

void loader::dwarf::collect_inline ( context& state, int32_t die, function& owner, int32_t depth ) {

	die_view view;

	if ( !read_die ( state, die, view ) )
		return;

	const unit& home = state.units [ static_cast < size_t > ( view.unit ) ];
	uint64_t start = 0;
	uint64_t end = 0;
	base::list < address_range > extra;

	if ( !code_ranges ( state, home, view, start, end, extra ) )
		return;

	origin_facts facts;

	gather_origin ( state, view, facts );

	inline_call& call = owner.inlines.emplace ( );
	uint64_t value = 0;

	name_texts ( state, view, facts, &call.name, nullptr );
	set_linkage ( state, facts, call.linkage );
	call.start = start;
	call.end = end;
	call.extra = base::move ( extra );
	call.depth = depth;

	if ( unsigned_of ( view.call_file, value ) )
		call.call_file = unit_file ( state, home, value );

	if ( unsigned_of ( view.call_line, value ) )
		call.call_line = static_cast < uint32_t > ( value );

}

void loader::dwarf::walk_scope ( context& state, int32_t scope, function& owner, int32_t depth, bool top, bool collect, int32_t inline_depth ) {

	if ( depth > scope_limit )
		return;

	for ( int32_t child = child_after ( state, scope, scope ); child >= 0; child = child_after ( state, scope, child ) ) {

		switch ( tag_of ( state, child ) ) {

			case tag_formal_parameter:
				if ( top && collect )
					collect_variable ( state, child, owner.parameters, true );
				break;

			case tag_unspecified_parameters:
				if ( top )
					owner.variadic = true;
				break;

			case tag_variable:
				if ( collect && state.settings.locals )
					collect_variable ( state, child, owner.locals, true );
				break;

			case tag_lexical_block:
				walk_scope ( state, child, owner, depth + 1, false, collect, inline_depth );
				break;

			case tag_inlined_subroutine:
				collect_inline ( state, child, owner, inline_depth );
				walk_scope ( state, child, owner, depth + 1, false, false, inline_depth + 1 );
				break;

			default:
				break;

		}

	}

}

void loader::dwarf::collect_function ( context& state, int32_t die ) {

	die_view view;

	if ( !read_die ( state, die, view ) || view.declaration )
		return;

	const unit& home = state.units [ static_cast < size_t > ( view.unit ) ];
	uint64_t start = 0;
	uint64_t end = 0;
	base::list < address_range > extra;

	if ( !code_ranges ( state, home, view, start, end, extra ) ) {

		if ( view.children && state.settings.globals && !view.low_pc.present ( ) && !view.ranges.present ( ) )
			collect_statics ( state, die, 0 );

		return;

	}

	origin_facts facts;

	gather_origin ( state, view, facts );

	function& made = state.out->functions.emplace ( );

	made.start = start;
	made.end = end;
	made.extra = base::move ( extra );
	made.unit = home.info;
	name_texts ( state, view, facts, &made.name, &made.qualified );
	set_linkage ( state, facts, made.linkage );
	type_text ( state, facts.type, made.returns );
	made.file = facts.file;
	made.line = facts.line;
	made.inlined = facts.inlined;
	made.external = facts.external;
	made.artificial = facts.artificial;

	if ( view.frame_base.kind == value_kind::BLOCK )
		made.frame_base = decode_location ( state, home, view.frame_base.block, view.frame_base.length );

	walk_scope ( state, die, made, 0, true, true, 0 );

}

void loader::dwarf::collect_global ( context& state, int32_t die ) {

	die_view view;

	if ( !read_die ( state, die, view ) || view.declaration || view.location.kind != value_kind::BLOCK )
		return;

	const unit& home = state.units [ static_cast < size_t > ( view.unit ) ];
	location where = decode_location ( state, home, view.location.block, view.location.length );

	if ( where.type != place::ADDRESS && where.type != place::TLS )
		return;

	if ( where.type == place::ADDRESS && tombstone ( state, home, where.address ) )
		return;

	origin_facts facts;

	gather_origin ( state, view, facts );

	if ( facts.name_die < 0 )
		return;

	global& made = state.out->globals.emplace ( );

	name_texts ( state, view, facts, &made.name, &made.qualified );
	set_linkage ( state, facts, made.linkage );
	type_text ( state, facts.type, made.type );
	made.address = where.address;
	made.file = facts.file;
	made.line = facts.line;
	made.tls = where.type == place::TLS;
	made.external = facts.external;

}

void loader::dwarf::walk_units ( context& state ) {

	for ( int32_t u = 0; u < state.units.count ( ); u++ ) {

		read_lines ( state, state.units [ static_cast < size_t > ( u ) ] );

		const unit& owner = state.units [ static_cast < size_t > ( u ) ];
		int32_t last = owner.first_die + owner.die_count;

		for ( int32_t die = owner.first_die; die < last; die++ ) {

			uint32_t tag = tag_of ( state, die );

			switch ( tag ) {

				case tag_subprogram:
					if ( state.settings.functions )
						collect_function ( state, die );
					break;

				case tag_variable:
					if ( state.settings.globals && global_scope ( state, die ) )
						collect_global ( state, die );
					break;

				case tag_structure:
				case tag_class:
				case tag_union:
				case tag_enumeration:
				case tag_typedef:
					if ( state.settings.types ) {

						die_view view;

						if ( read_die ( state, die, view ) )
							collect_record ( state, view );

					}
					break;

				default:
					break;

			}

		}

	}

	finish_records ( state );

}

void loader::dwarf::finish_result ( context& state ) {

	result& out = *state.out;

	sort_once ( out.lines, [ ] ( const line_row& a, const line_row& b ) {

		return a.address < b.address || ( a.address == b.address && a.end_sequence && !b.end_sequence );

	} );

	sort_once ( out.functions, [ ] ( const function& a, const function& b ) {

		return a.start < b.start;

	} );

	out.spans.clear ( );

	for ( int32_t i = 0; i < out.functions.count ( ); i++ ) {

		const function& item = out.functions [ static_cast < size_t > ( i ) ];
		function_span& span = out.spans.emplace ( );

		span.start = item.start;
		span.end = item.end;
		span.function = i;

		for ( const address_range& range : item.extra ) {

			function_span& more = out.spans.emplace ( );

			more.start = range.start;
			more.end = range.end;
			more.function = i;

		}

	}

	sort_once ( out.spans, [ ] ( const function_span& a, const function_span& b ) {

		return a.start < b.start;

	} );

	sort_once ( out.globals, [ ] ( const global& a, const global& b ) {

		return a.address < b.address;

	} );

	out.found = !state.units.empty ( );

}
