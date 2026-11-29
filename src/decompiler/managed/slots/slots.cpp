#include "decompiler/managed/slots/slots.h"

int32_t decompiler::managed::count_stores ( const method_state& state, node_kind kind, int64_t index ) {

	int32_t total = 0;

	for ( const il_block& block : state.blocks ) {

		if ( block.absorbed || !block.simulated )
			continue;

		for ( const il_step& step : block.steps ) {

			if ( step.kind != step_kind::STORE || step.target < 0 )
				continue;

			const il_node& target = state.nodes [ static_cast < size_t > ( step.target ) ];

			if ( target.kind == kind && target.value == index )
				total++;

		}

	}

	return total;

}

bool decompiler::managed::slot_value ( const method_state& state, int64_t slot, int32_t& value ) {

	value = -1;

	for ( const il_block& block : state.blocks ) {

		if ( block.absorbed || !block.simulated )
			continue;

		for ( const il_step& step : block.steps ) {

			if ( step.kind != step_kind::STORE || step.target < 0 )
				continue;

			const il_node& target = state.nodes [ static_cast < size_t > ( step.target ) ];

			if ( target.kind != node_kind::SLOT || target.value != slot )
				continue;

			if ( value < 0 )
				value = step.value;
			else if ( !same_node ( state, value, step.value ) )
				return false;

		}

	}

	if ( value < 0 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( value ) ];

	if ( is_constant ( item ) || item.kind == node_kind::SELF )
		return true;

	if ( item.kind == node_kind::ARG )
		return count_stores ( state, node_kind::ARG, item.value ) == 0;

	if ( item.kind == node_kind::LOCAL )
		return count_stores ( state, node_kind::LOCAL, item.value ) <= 1;

	return false;

}

void decompiler::managed::inline_slots ( method_state& state ) {

	for ( int32_t slot = 0; slot < state.slots.count ( ); slot++ ) {

		int32_t value = -1;

		if ( !slot_value ( state, slot, value ) )
			continue;

		il_node replacement = state.nodes [ static_cast < size_t > ( value ) ];

		for ( il_block& block : state.blocks ) {

			for ( int32_t i = block.steps.count ( ) - 1; i >= 0; i-- ) {

				const il_step& step = block.steps [ static_cast < size_t > ( i ) ];

				if ( step.kind == step_kind::STORE && step.target >= 0 && state.nodes [ static_cast < size_t > ( step.target ) ].kind == node_kind::SLOT && state.nodes [ static_cast < size_t > ( step.target ) ].value == slot )
					block.steps.remove_at ( static_cast < size_t > ( i ) );

			}

		}

		for ( il_node& item : state.nodes ) {

			if ( item.kind == node_kind::SLOT && item.value == slot )
				item = replacement;

		}

	}

}
