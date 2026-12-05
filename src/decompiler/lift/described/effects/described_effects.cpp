#include "decompiler/lift/described/effects/described_effects.h"

uint64_t decompiler::described_bit ( const dcpu& cpu, int32_t reg ) {

	if ( reg < 0 || reg >= 64 || reg == cpu.zero || reg == cpu.stack )
		return 0;

	return 1ull << reg;

}

uint64_t decompiler::described_arguments ( const dcpu& cpu ) {

	return described_argument_mask ( cpu, cpu.arguments );

}

uint64_t decompiler::described_argument_mask ( const dcpu& cpu, int32_t count ) {

	uint64_t mask = 0;

	for ( int32_t i = 0; i < count && i < cpu.arguments; i++ )
		mask |= described_bit ( cpu, cpu.first_argument + i );

	return mask;

}

bool decompiler::described_is_call ( const dins& ins ) {

	return ins.control == ::isa::flow::CALL || ( ins.rule && ins.rule->kind == dop::CALL );

}

bool decompiler::described_is_return ( const dins& ins ) {

	return ins.control == ::isa::flow::RETURN || ( ins.rule && ins.rule->kind == dop::RETURN );

}

void decompiler::described_effects ( const dcpu& cpu, const dins& ins, uint64_t& use, uint64_t& def ) {

	use = 0;
	def = 0;

	auto reg_of = [ & ] ( int32_t index ) {

		if ( index >= ins.count || ( ins.ops [ index ].kind != dkind::REG && ins.ops [ index ].kind != dkind::MEM ) )
			return 0ull;

		return described_bit ( cpu, ins.ops [ index ].reg ) | ( ins.ops [ index ].kind == dkind::MEM ? described_bit ( cpu, ins.ops [ index ].index ) : 0ull );

	};

	const drule* rule = ins.rule;

	if ( !rule ) {

		for ( int32_t i = 0; i < ins.count; i++ ) {

			use |= reg_of ( i );

			if ( ins.ops [ i ].kind == dkind::REG )
				def |= reg_of ( i );

		}

		return;

	}

	switch ( rule->form ) {

		case dform::TWO:

			use = reg_of ( 1 );

			if ( rule->kind != dop::MOVE )
				use |= reg_of ( 0 );

			def = reg_of ( 0 );

			break;

		case dform::THREE:
			use = reg_of ( 1 ) | reg_of ( 2 );
			def = reg_of ( 0 );
			break;

		case dform::UNARY:

			if ( rule->kind != dop::NOP ) {

				use = reg_of ( 0 );
				def = reg_of ( 0 );

			}

			break;

		case dform::MEMORY_LOAD:
			use = reg_of ( 1 );
			def = reg_of ( 0 );
			break;

		case dform::MEMORY_STORE:

			use = reg_of ( 0 ) | reg_of ( 1 );

			if ( rule->fetch )
				def = reg_of ( 1 );

			if ( rule->kind == dop::CMPXCHG ) {

				use |= described_bit ( cpu, cpu.result );
				def = described_bit ( cpu, cpu.result );

			}

			break;

		case dform::COMPARE_BRANCH:
			use = reg_of ( 0 ) | reg_of ( 1 );
			break;

		case dform::ZERO_BRANCH:
			use = reg_of ( 0 );
			break;

		case dform::TARGET:

			for ( int32_t i = ins.count > 1 ? 1 : 0; i < ins.count; i++ )
				use |= reg_of ( i );

			break;

		default:
			break;

	}

}