#include "loader/dwarf/types/types.h"
#include "loader/dwarf/forms/forms.h"
#include "loader/dwarf/lines/lines.h"
#include "loader/dwarf/expressions/expressions.h"
#include "loader/dwarf/constants/constants.h"
#include "base/strings/strings.h"

void loader::dwarf::types_append_list ( base::list < wchar_t >& out, const base::list < wchar_t >& text ) {

	size_t start = out.size ( );

	out.resize ( start + text.size ( ) );

	for ( size_t i = 0; i < text.size ( ); i++ )
		out [ start + i ] = text [ i ];

}

void loader::dwarf::types_attach ( base::list < wchar_t >& out, const base::list < wchar_t >& declarator ) {

	if ( declarator.empty ( ) )
		return;

	if ( declarator [ 0 ] != L'[' )
		out.push ( L' ' );

	types_append_list ( out, declarator );

}

void loader::dwarf::types_wrap ( base::list < wchar_t >& out, const base::list < wchar_t >& declarator ) {

	bool needs = !declarator.empty ( ) && declarator [ 0 ] != L'[' && declarator [ 0 ] != L'(';

	if ( needs )
		out.push ( L'(' );

	types_append_list ( out, declarator );

	if ( needs )
		out.push ( L')' );

}

const wchar_t* loader::dwarf::anonymous_name ( uint32_t tag ) {

	switch ( tag ) {

		case tag_namespace: return L"(anonymous namespace)";
		case tag_class: return L"(anonymous class)";
		case tag_union: return L"(anonymous union)";
		case tag_enumeration: return L"(anonymous enum)";
		default: return L"(anonymous struct)";

	}

}

bool loader::dwarf::scope_tag ( uint32_t tag ) {

	return tag == tag_namespace || tag == tag_structure || tag == tag_class || tag == tag_union || tag == tag_enumeration;

}

uint64_t loader::dwarf::member_offset ( const context& state, const form_value& value ) {

	if ( value.kind == value_kind::CONSTANT || value.kind == value_kind::SIGNED )
		return value.number;

	if ( value.kind != value_kind::BLOCK || !value.block )
		return 0;

	cursor c ( value.block, value.length, 0, state.big );
	uint8_t op = c.u8 ( );
	uint64_t result = 0;

	if ( op == op_plus_uconst )
		result = c.uleb ( );
	else if ( !constant_operation ( c, op, result ) )
		return 0;

	return c.failed ? 0 : result;

}

bool loader::dwarf::pointer_like ( uint32_t tag ) {

	return tag == tag_pointer || tag == tag_reference || tag == tag_rvalue_reference || tag == tag_ptr_to_member;

}

bool loader::dwarf::remembered ( context& state, uint64_t key, base::list < wchar_t >& out ) {

	int32_t index = state.cache.find ( key );

	if ( index < 0 )
		return false;

	const base::text& text = state.rendered [ static_cast < size_t > ( index ) ];

	append_text ( out, text.get ( ) );

	return true;

}

void loader::dwarf::remember ( context& state, uint64_t key, const base::list < wchar_t >& text ) {

	base::list < wchar_t > copy = text;
	int32_t index = state.rendered.count ( );

	finish_text ( copy, state.rendered.emplace ( ) );
	state.cache.add ( key, index );

}

void loader::dwarf::plain_name ( context& state, const die_view& view, base::list < wchar_t >& out ) {

	const uint8_t* text = nullptr;
	uint64_t length = 0;

	if ( view.unit < 0 )
		return;

	const unit& owner = state.units [ static_cast < size_t > ( view.unit ) ];

	if ( text_of ( state, owner, view.name, text, length ) ) {

		append_utf8 ( out, text, length );

		return;

	}

	int32_t other = target_of ( state, view.specification );
	die_view spec;

	if ( other < 0 )
		other = target_of ( state, view.signature );

	if ( other >= 0 && other != view.index && read_die ( state, other, spec ) && spec.unit >= 0 ) {

		const unit& spec_owner = state.units [ static_cast < size_t > ( spec.unit ) ];

		if ( text_of ( state, spec_owner, spec.name, text, length ) )
			append_utf8 ( out, text, length );

	}

}

bool loader::dwarf::cached_name ( context& state, const die_view& view, base::text& out ) {

	const uint8_t* text = nullptr;
	uint64_t length = 0;

	if ( view.unit < 0 || !text_of ( state, state.units [ static_cast < size_t > ( view.unit ) ], view.name, text, length ) )
		return false;

	uint64_t key = static_cast < uint64_t > ( reinterpret_cast < uintptr_t > ( text ) );
	int32_t known = state.names.find ( key );

	if ( known >= 0 ) {

		out = state.rendered [ static_cast < size_t > ( known ) ];

		return true;

	}

	make_text ( state, text, length, out );
	state.names.add ( key, state.rendered.count ( ) );
	state.rendered.push ( out );

	return true;

}

void loader::dwarf::scope_prefix ( context& state, int32_t die, base::list < wchar_t >& out ) {

	int32_t parent = parent_of ( state, die );

	if ( parent < 0 || !scope_tag ( tag_of ( state, parent ) ) )
		return;

	int32_t owner = unit_of ( state, die );

	if ( owner >= 0 && state.units [ static_cast < size_t > ( owner ) ].c_family )
		return;

	uint64_t key = scope_key | static_cast < uint64_t > ( parent );

	if ( remembered ( state, key, out ) )
		return;

	int32_t chain [ scope_limit ];
	int32_t count = 0;

	for ( int32_t at = parent; at >= 0 && count < scope_limit && scope_tag ( tag_of ( state, at ) ); at = parent_of ( state, at ) )
		chain [ count++ ] = at;

	base::list < wchar_t > made;

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		die_view view;
		size_t before = made.size ( );

		if ( read_die ( state, chain [ i ], view ) )
			plain_name ( state, view, made );

		if ( made.size ( ) == before )
			append_text ( made, anonymous_name ( tag_of ( state, chain [ i ] ) ) );

		append_text ( made, L"::" );

	}

	remember ( state, key, made );
	types_append_list ( out, made );

}

void loader::dwarf::qualified_name ( context& state, const die_view& view, base::list < wchar_t >& out ) {

	int32_t scope = view.index;

	if ( !view.name.present ( ) ) {

		int32_t other = target_of ( state, view.specification );

		if ( other >= 0 )
			scope = other;

	}

	scope_prefix ( state, scope, out );
	plain_name ( state, view, out );

}

void loader::dwarf::named_text ( context& state, int32_t die, base::list < wchar_t >& out ) {

	uint64_t key = name_key | static_cast < uint64_t > ( die );

	if ( remembered ( state, key, out ) )
		return;

	die_view view;
	base::list < wchar_t > made;

	if ( !read_die ( state, die, view ) ) {

		out.push ( L'?' );

		return;

	}

	int32_t signed_type = target_of ( state, view.signature );
	die_view definition;

	if ( signed_type >= 0 && signed_type != die && read_die ( state, signed_type, definition ) && !definition.signature.present ( ) )
		view = definition;

	bool record = view.tag == tag_structure || view.tag == tag_class || view.tag == tag_union || view.tag == tag_enumeration;

	if ( record ) {

		base::list < wchar_t > name;

		plain_name ( state, view, name );

		if ( name.empty ( ) ) {

			scope_prefix ( state, view.index, made );
			append_text ( made, anonymous_name ( view.tag ) );

		} else {

			if ( view.unit >= 0 && state.units [ static_cast < size_t > ( view.unit ) ].c_family )
				append_text ( made, view.tag == tag_union ? L"union " : ( view.tag == tag_enumeration ? L"enum " : L"struct " ) );

			qualified_name ( state, view, made );

		}

	} else if ( view.tag == tag_base )
		plain_name ( state, view, made );
	else
		qualified_name ( state, view, made );

	if ( made.empty ( ) )
		made.push ( L'?' );

	remember ( state, key, made );
	types_append_list ( out, made );

}

void loader::dwarf::render ( context& state, int32_t die, const base::list < wchar_t >& declarator, base::list < wchar_t >& out, int32_t depth ) {

	if ( die < 0 ) {

		append_text ( out, L"void" );
		types_attach ( out, declarator );

		return;

	}

	if ( depth > render_limit ) {

		out.push ( L'?' );
		types_attach ( out, declarator );

		return;

	}

	bool plain = declarator.empty ( );

	if ( plain && remembered ( state, static_cast < uint64_t > ( die ), out ) )
		return;

	size_t start = out.size ( );
	die_view view;

	if ( !read_die ( state, die, view ) ) {

		out.push ( L'?' );
		types_attach ( out, declarator );

		return;

	}

	int32_t target = target_of ( state, view.type );

	if ( target == die )
		target = -2;

	switch ( view.tag ) {

		case tag_pointer:
		case tag_reference:
		case tag_rvalue_reference: {

			base::list < wchar_t > inner;

			append_text ( inner, view.tag == tag_pointer ? L"*" : ( view.tag == tag_reference ? L"&" : L"&&" ) );
			types_append_list ( inner, declarator );

			if ( target == -2 || ( target < 0 && view.type.present ( ) ) ) {

				out.push ( L'?' );
				types_attach ( out, inner );

			} else
				render ( state, target, inner, out, depth + 1 );

			break;

		}

		case tag_ptr_to_member: {

			base::list < wchar_t > inner;
			int32_t owner = target_of ( state, view.containing );

			if ( owner >= 0 )
				named_text ( state, owner, inner );
			else
				inner.push ( L'?' );

			append_text ( inner, L"::*" );
			types_append_list ( inner, declarator );
			render ( state, target < -1 ? -1 : target, inner, out, depth + 1 );

			break;

		}

		case tag_const:
		case tag_volatile:
		case tag_restrict:
		case tag_atomic:
		case tag_immutable: {

			const wchar_t* word = view.tag == tag_const ? L"const" : ( view.tag == tag_volatile ? L"volatile" : ( view.tag == tag_restrict ? L"restrict" : ( view.tag == tag_atomic ? L"_Atomic" : L"immutable" ) ) );

			if ( target >= 0 && pointer_like ( tag_of ( state, target ) ) ) {

				base::list < wchar_t > inner;

				append_text ( inner, word );

				if ( !declarator.empty ( ) ) {

					inner.push ( L' ' );
					types_append_list ( inner, declarator );

				}

				render ( state, target, inner, out, depth + 1 );

			} else {

				append_text ( out, word );
				out.push ( L' ' );
				render ( state, target < -1 ? -1 : target, declarator, out, depth + 1 );

			}

			break;

		}

		case tag_array: {

			base::list < wchar_t > inner;
			bool any = false;
			int32_t steps = 0;

			types_wrap ( inner, declarator );

			for ( int32_t child = child_after ( state, die, die ); child >= 0 && steps < 64; child = child_after ( state, die, child ), steps++ ) {

				uint32_t kind = tag_of ( state, child );

				if ( kind != tag_subrange && kind != tag_generic_subrange )
					continue;

				die_view range;
				uint64_t count = 0;
				bool known = false;

				any = true;

				if ( read_die ( state, child, range ) ) {

					if ( unsigned_of ( range.count, count ) )
						known = true;
					else if ( range.upper_bound.kind == value_kind::CONSTANT || range.upper_bound.kind == value_kind::SIGNED ) {

						int64_t upper = signed_of ( range.upper_bound, true );
						int64_t lower = range.lower_bound.present ( ) ? signed_of ( range.lower_bound, true ) : 0;

						if ( upper >= lower - 1 ) {

							count = static_cast < uint64_t > ( upper - lower + 1 );
							known = true;

						}

					}

				}

				inner.push ( L'[' );

				if ( known )
					append_number ( inner, count );

				inner.push ( L']' );

			}

			if ( !any )
				append_text ( inner, L"[]" );

			render ( state, target < -1 ? -1 : target, inner, out, depth + 1 );

			break;

		}

		case tag_subroutine: {

			base::list < wchar_t > inner;
			int32_t params = 0;
			int32_t steps = 0;

			types_wrap ( inner, declarator );
			inner.push ( L'(' );

			for ( int32_t child = child_after ( state, die, die ); child >= 0 && steps < 256; child = child_after ( state, die, child ), steps++ ) {

				uint32_t kind = tag_of ( state, child );

				if ( kind == tag_formal_parameter ) {

					die_view param;
					bool readable = read_die ( state, child, param );

					if ( readable && param.artificial )
						continue;

					if ( params++ )
						append_text ( inner, L", " );

					if ( readable ) {

						int32_t type = target_of ( state, param.type );

						if ( type < 0 && param.type.present ( ) )
							inner.push ( L'?' );
						else
							render ( state, type, base::list < wchar_t > ( ), inner, depth + 1 );

					} else
						inner.push ( L'?' );

				} else if ( kind == tag_unspecified_parameters ) {

					if ( params++ )
						append_text ( inner, L", " );

					append_text ( inner, L"..." );

				}

			}

			if ( !params && view.unit >= 0 && state.units [ static_cast < size_t > ( view.unit ) ].c_family )
				append_text ( inner, L"void" );

			inner.push ( L')' );
			render ( state, target < -1 ? -1 : target, inner, out, depth + 1 );

			break;

		}

		default:
			named_text ( state, die, out );
			types_attach ( out, declarator );
			break;

	}

	if ( plain ) {

		base::list < wchar_t > made;

		for ( size_t i = start; i < out.size ( ); i++ )
			made.push ( out [ i ] );

		remember ( state, static_cast < uint64_t > ( die ), made );

	}

}

void loader::dwarf::render_type ( context& state, int32_t die, base::list < wchar_t >& out ) {

	render ( state, die, base::list < wchar_t > ( ), out, 0 );

}

void loader::dwarf::type_text ( context& state, const form_value& type, base::text& out ) {

	base::list < wchar_t > made;
	int32_t die = target_of ( state, type );
	int32_t known = die >= 0 ? state.cache.find ( static_cast < uint64_t > ( die ) ) : -1;

	if ( known >= 0 ) {

		out = state.rendered [ static_cast < size_t > ( known ) ];

		return;

	}

	if ( die < 0 && type.present ( ) )
		made.push ( L'?' );
	else
		render_type ( state, die, made );

	finish_text ( made, out );

}

uint64_t loader::dwarf::record_key ( record_kind kind, const wchar_t* name, uint64_t size, int32_t file, uint32_t line ) {

	uint64_t key = hash_text ( name, static_cast < uint64_t > ( kind ) + 1 );

	key = mix_hash ( key ^ size );
	key = mix_hash ( key ^ ( static_cast < uint64_t > ( static_cast < uint32_t > ( file ) ) << 32 | line ) );

	return key;

}

void loader::dwarf::collect_record ( context& state, const die_view& view ) {

	if ( !state.out || view.unit < 0 )
		return;

	record_kind kind = record_kind::STRUCT;

	switch ( view.tag ) {

		case tag_structure: kind = record_kind::STRUCT; break;
		case tag_class: kind = record_kind::CLASS; break;
		case tag_union: kind = record_kind::UNION; break;
		case tag_enumeration: kind = record_kind::ENUM; break;
		case tag_typedef: kind = record_kind::TYPEDEF; break;
		default: return;

	}

	if ( view.declaration && kind != record_kind::TYPEDEF )
		return;

	const unit& owner = state.units [ static_cast < size_t > ( view.unit ) ];
	base::list < wchar_t > name;
	uint64_t size = 0;
	uint64_t line = 0;
	uint64_t file_number = 0;
	int32_t file = -1;

	plain_name ( state, view, name );

	if ( !name.empty ( ) ) {

		name.clear ( );
		qualified_name ( state, view, name );

	}

	name.push ( 0 );
	unsigned_of ( view.byte_size, size );
	unsigned_of ( view.decl_line, line );

	if ( unsigned_of ( view.decl_file, file_number ) )
		file = unit_file ( state, owner, file_number );

	uint64_t key = record_key ( kind, name.data ( ), size, file, static_cast < uint32_t > ( line ) );
	uint64_t slot = ~0ull;

	for ( int32_t candidate = state.record_keys.next ( key, slot ); candidate >= 0; candidate = state.record_keys.next ( key, slot ) ) {

		const type_record& other = state.out->types [ static_cast < size_t > ( candidate ) ];

		if ( other.type == kind && other.size == size && other.file == file && other.line == line && base::same_text ( other.name.get ( ), name.data ( ) ) ) {

			state.record_of_die.add ( static_cast < uint64_t > ( view.index ), candidate );

			return;

		}

	}

	int32_t index = state.out->types.count ( );
	type_record& record = state.out->types.emplace ( );

	record.type = kind;
	record.name.set ( name.data ( ) );
	record.size = size;
	record.file = file;
	record.line = static_cast < uint32_t > ( line );
	state.record_keys.add ( key, index );
	state.record_of_die.add ( static_cast < uint64_t > ( view.index ), index );

	if ( name.size ( ) > 1 && kind != record_kind::TYPEDEF )
		state.record_names.add ( hash_text ( name.data ( ), static_cast < uint64_t > ( kind ) + 1 ), index );

	if ( kind == record_kind::TYPEDEF ) {

		int32_t target = target_of ( state, view.type );

		type_text ( state, view.type, state.out->types [ static_cast < size_t > ( index ) ].target );

		pending_typedef& later = state.typedefs.emplace ( );

		later.record = index;
		later.target = target;

		return;

	}

	bool extend = true;

	if ( kind == record_kind::ENUM && view.type.present ( ) ) {

		int32_t base_die = target_of ( state, view.type );
		die_view base_view;

		type_text ( state, view.type, state.out->types [ static_cast < size_t > ( index ) ].target );

		for ( int32_t hops = 0; base_die >= 0 && hops < chain_limit && read_die ( state, base_die, base_view ); hops++ ) {

			if ( base_view.tag == tag_base ) {

				uint64_t encoding = 0;

				unsigned_of ( base_view.encoding, encoding );
				extend = encoding == ate_signed || encoding == ate_signed_char;

				break;

			}

			base_die = target_of ( state, base_view.type );

		}

	}

	int32_t steps = 0;

	for ( int32_t child = child_after ( state, view.index, view.index ); child >= 0 && steps < ( 1 << 16 ); child = child_after ( state, view.index, child ), steps++ ) {

		uint32_t tag = tag_of ( state, child );

		if ( kind == record_kind::ENUM ) {

			if ( tag != tag_enumerator )
				continue;

			die_view item;

			if ( !read_die ( state, child, item ) )
				continue;

			base::list < wchar_t > text;
			enumerator made;

			plain_name ( state, item, text );
			finish_text ( text, made.name );
			made.value = signed_of ( item.const_value, extend );
			state.out->types [ static_cast < size_t > ( index ) ].values.push ( base::move ( made ) );

			continue;

		}

		if ( tag != tag_member && tag != tag_inheritance )
			continue;

		die_view item;

		if ( !read_die ( state, child, item ) || ( tag == tag_member && item.declaration ) )
			continue;

		member made;
		uint64_t offset = member_offset ( state, item.member_location );
		uint64_t bits = 0;
		uint64_t data_bits = 0;

		type_text ( state, item.type, made.type );
		made.base_class = tag == tag_inheritance;
		made.artificial = item.artificial;

		if ( made.base_class )
			made.name.set ( made.type.get ( ) );
		else {

			base::list < wchar_t > text;

			plain_name ( state, item, text );
			finish_text ( text, made.name );

		}

		made.offset = offset;
		made.bit_offset = offset * 8;

		if ( unsigned_of ( item.bit_size, bits ) && bits ) {

			made.bit_size = static_cast < uint32_t > ( bits );

			if ( unsigned_of ( item.data_bit_offset, data_bits ) )
				made.bit_offset = data_bits;
			else {

				uint64_t old_offset = 0;
				uint64_t storage = 0;

				unsigned_of ( item.bit_offset, old_offset );

				if ( !unsigned_of ( item.byte_size, storage ) ) {

					int32_t type = target_of ( state, item.type );
					die_view type_view;

					for ( int32_t hops = 0; type >= 0 && hops < chain_limit && read_die ( state, type, type_view ); hops++ ) {

						if ( unsigned_of ( type_view.byte_size, storage ) )
							break;

						type = target_of ( state, type_view.type );

					}

				}

				if ( state.big )
					made.bit_offset = offset * 8 + old_offset;
				else
					made.bit_offset = offset * 8 + storage * 8 - old_offset - bits;

			}

			made.offset = made.bit_offset / 8;

		}

		state.out->types [ static_cast < size_t > ( index ) ].members.push ( base::move ( made ) );

	}

}

void loader::dwarf::finish_records ( context& state ) {

	if ( !state.out )
		return;

	for ( const pending_typedef& item : state.typedefs ) {

		int32_t target = item.target;
		die_view view;

		for ( int32_t hops = 0; target >= 0 && hops < chain_limit; hops++ ) {

			uint32_t tag = tag_of ( state, target );

			if ( tag != tag_const && tag != tag_volatile && tag != tag_restrict && tag != tag_atomic )
				break;

			if ( !read_die ( state, target, view ) )
				break;

			target = target_of ( state, view.type );

		}

		if ( target < 0 )
			continue;

		int32_t found = state.record_of_die.find ( static_cast < uint64_t > ( target ) );

		if ( found < 0 && read_die ( state, target, view ) && view.signature.present ( ) ) {

			int32_t definition = target_of ( state, view.signature );

			if ( definition >= 0 )
				found = state.record_of_die.find ( static_cast < uint64_t > ( definition ) );

		}

		if ( found < 0 && view.index == target && view.declaration && !view.signature.present ( ) ) {

			record_kind kind = view.tag == tag_union ? record_kind::UNION : ( view.tag == tag_class ? record_kind::CLASS : ( view.tag == tag_enumeration ? record_kind::ENUM : record_kind::STRUCT ) );
			base::list < wchar_t > name;

			qualified_name ( state, view, name );
			name.push ( 0 );

			uint64_t slot = ~0ull;
			uint64_t key = hash_text ( name.data ( ), static_cast < uint64_t > ( kind ) + 1 );

			for ( int32_t candidate = state.record_names.next ( key, slot ); candidate >= 0; candidate = state.record_names.next ( key, slot ) ) {

				const type_record& other = state.out->types [ static_cast < size_t > ( candidate ) ];

				if ( other.type == kind && base::same_text ( other.name.get ( ), name.data ( ) ) ) {

					found = candidate;

					break;

				}

			}

		}

		if ( found >= 0 && found != item.record )
			state.out->types [ static_cast < size_t > ( item.record ) ].refers = found;

	}

}
