#include "decompiler/managed/closures/closures.h"
#include "decompiler/managed/types/types.h"
#include "decompiler/managed/walk/walk.h"
#include "decompiler/managed/refine/refine.h"
#include "loader/clr/names/names.h"
#include "base/strings/strings.h"

bool decompiler::managed::display_type ( const loader::clr::model& source, int32_t type ) {

	if ( type < 0 || type >= source.types.count ( ) )
		return false;

	const char* name = source.string ( source.types [ static_cast < size_t > ( type ) ].name );

	return name [ 0 ] == '<' && name [ 1 ] == '>' && name [ 2 ] == 'c';

}

bool decompiler::managed::display_local ( const method_state& state, int64_t local ) {

	if ( local < 0 || local >= state.locals.count ( ) )
		return false;

	uint32_t token = signature_token ( state.locals [ static_cast < size_t > ( local ) ] );

	if ( ( token >> 24 ) != 0x02 )
		return false;

	return display_type ( *state.source, static_cast < int32_t > ( token & 0xFFFFFF ) - 1 );

}

int32_t decompiler::managed::capture_index ( method_state& state, int32_t field, const char* name, const sig_type& type ) {

	for ( int32_t i = 0; i < state.captured.count ( ); i++ ) {

		const captured_var& item = state.captured [ static_cast < size_t > ( i ) ];

		if ( ( field >= 0 && item.field == field ) || ( field < 0 && same_text_utf8 ( item.name, name ) ) )
			return i;

	}

	captured_var& made = state.captured.emplace ( );

	made.field = field;
	made.name = name ? name : "";
	made.type = type;

	return state.captured.count ( ) - 1;

}

bool decompiler::managed::link_field ( const char* name ) {

	return starts_utf8 ( name, "CS$<>8__locals" ) || starts_utf8 ( name, "<>8__locals" );

}

bool decompiler::managed::self_chain ( const method_state& state, int32_t node, int32_t depth ) {

	if ( node < 0 || depth > 16 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	if ( item.kind == node_kind::SELF )
		return true;

	return item.kind == node_kind::FIELD && link_field ( item.member.name ) && self_chain ( state, item.a, depth + 1 );

}

void decompiler::managed::capture_nodes ( method_state& state ) {

	bool inner = state.display_self || state.machine != machine_kind::NONE;

	for ( int32_t n = 0; n < state.nodes.count ( ); n++ ) {

		const il_node& item = state.nodes [ static_cast < size_t > ( n ) ];

		if ( item.kind != node_kind::FIELD || item.a < 0 || !item.member.name )
			continue;

		const il_node& owner = state.nodes [ static_cast < size_t > ( item.a ) ];
		const char* name = item.member.name;
		bool outer = !inner && owner.kind == node_kind::LOCAL && display_local ( state, owner.value );
		bool nested = inner && self_chain ( state, item.a, 0 );

		if ( ( !outer && !nested ) || link_field ( name ) )
			continue;

		bool self = same_text_utf8 ( name, "<>4__this" );
		bool machinery = name [ 0 ] == '<' && name [ 1 ] == '>' && !self;
		bool hoisted = name [ 0 ] == '<' && name [ 1 ] != '>';

		if ( machinery )
			continue;

		int32_t index = capture_index ( state, item.member.field, name, item.type );
		captured_var& entry = state.captured [ static_cast < size_t > ( index ) ];

		entry.self = self;

		if ( state.machine != machine_kind::NONE ) {

			entry.declare = hoisted;
			entry.parameter = !hoisted && !self;

		} else
			entry.declare = outer;

		il_node& fixed = state.nodes [ static_cast < size_t > ( n ) ];

		fixed.kind = node_kind::CAPTURED;
		fixed.value = index;
		fixed.a = -1;

	}

}

bool decompiler::managed::capture_removable ( method_state& state, int32_t statement ) {

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

	if ( item.kind != statement_kind::STEP || item.step.kind != step_kind::STORE || item.step.target < 0 || item.step.value < 0 )
		return false;

	const il_node& target = state.nodes [ static_cast < size_t > ( item.step.target ) ];
	const il_node& value = state.nodes [ static_cast < size_t > ( item.step.value ) ];

	if ( target.kind == node_kind::LOCAL && display_local ( state, target.value ) && value.kind == node_kind::NEW_OBJECT && !value.count )
		return true;

	if ( target.kind == node_kind::FIELD && target.member.name && link_field ( target.member.name ) && target.a >= 0 && state.nodes [ static_cast < size_t > ( target.a ) ].kind == node_kind::LOCAL && display_local ( state, state.nodes [ static_cast < size_t > ( target.a ) ].value ) )
		return true;

	if ( target.kind != node_kind::CAPTURED || target.value < 0 || target.value >= state.captured.count ( ) )
		return false;

	captured_var& entry = state.captured [ static_cast < size_t > ( target.value ) ];

	if ( entry.self )
		return true;

	if ( !entry.declare || entry.mapped >= 0 || value.kind != node_kind::ARG )
		return false;

	base::writer name;
	base::writer wanted;
	int64_t sequence = value.value - ( state.has_this ? 1 : 0 ) + 1;

	if ( !param_name ( *state.source, state.method, static_cast < int32_t > ( sequence ), name ) )
		return false;

	loader::clr::put_utf8 ( wanted, entry.name );

	if ( !base::same_text ( name.text ( ), wanted.text ( ) ) )
		return false;

	entry.mapped = item.step.value;

	return true;

}

void decompiler::managed::drop_captures ( method_state& state, int32_t list ) {

	if ( list < 0 )
		return;

	base::list < int32_t > inner;

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		int32_t statement = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( i ) ];

		if ( capture_removable ( state, statement ) ) {

			state.lists [ static_cast < size_t > ( list ) ].items.remove_at ( static_cast < size_t > ( i ) );
			i--;

			continue;

		}

		child_lists ( state, statement, inner );

		base::list < int32_t > copy = inner;

		for ( int32_t child : copy )
			drop_captures ( state, child );

	}

}

void decompiler::managed::rewrite_captures ( method_state& state ) {

	bool any = state.display_self || state.machine != machine_kind::NONE;

	for ( int32_t k = 0; k < state.locals.count ( ) && !any; k++ )
		any = display_local ( state, k );

	if ( !any )
		return;

	capture_nodes ( state );
	drop_captures ( state, state.body );

}
