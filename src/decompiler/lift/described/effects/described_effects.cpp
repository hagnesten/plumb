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
		mask |= described_bit ( cpu, described_argument ( cpu, i ) );

	return mask;

}

uint64_t decompiler::described_used_arguments ( const dcpu& cpu, uint64_t live, int32_t window ) {

	int32_t first_end = cpu.split ? cpu.split : cpu.arguments;
	int32_t high_first = 0;
	int32_t high_second = first_end;
	uint64_t mask = 0;

	for ( int32_t p = 0; p < cpu.arguments; p++ ) {

		if ( !( live & described_bit ( cpu, described_argument ( cpu, p ) + window ) ) )
			continue;

		if ( p < first_end )
			high_first = p + 1;
		else
			high_second = p + 1;

	}

	for ( int32_t p = 0; p < high_first; p++ )
		mask |= described_bit ( cpu, described_argument ( cpu, p ) + window );

	for ( int32_t p = first_end; p < high_second; p++ )
		mask |= described_bit ( cpu, described_argument ( cpu, p ) + window );

	return mask;

}

bool decompiler::described_is_call ( const dins& ins ) {

	return ins.control == ::isa::flow::CALL || ( ins.rule && ins.rule->kind == dop::CALL );

}

bool decompiler::described_is_return ( const dins& ins ) {

	return ins.control == ::isa::flow::RETURN || ( ins.rule && ins.rule->kind == dop::RETURN );

}

int32_t decompiler::described_window ( const dcpu& cpu, const dins& ins ) {

	if ( !cpu.windowed || !described_is_call ( ins ) )
		return 0;

	const char* name = ins.raw.name;
	int32_t end = 0;

	while ( name [ end ] )
		end++;

	int32_t start = end;

	while ( start > 0 && name [ start - 1 ] >= '0' && name [ start - 1 ] <= '9' )
		start--;

	int32_t value = 0;

	for ( int32_t i = start; i < end; i++ )
		value = value * 10 + ( name [ i ] - '0' );

	return value < 16 ? value : 0;

}

uint64_t decompiler::described_call_clobbers ( const dcpu& cpu, const dins& ins ) {

	int32_t window = described_window ( cpu, ins );

	if ( !window )
		return cpu.clobbered;

	uint64_t all = cpu.register_count >= 64 ? ~0ull : ( 1ull << cpu.register_count ) - 1;

	return ( all << window ) & all;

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

	if ( ( rule->kind == dop::STM || rule->kind == dop::LM ) && ins.count == 3 && ins.ops [ 0 ].kind == dkind::REG && ins.ops [ 1 ].kind == dkind::REG ) {

		uint64_t range = 0;
		int32_t limit = cpu.register_count > 0 ? cpu.register_count : 16;

		for ( int32_t r = ins.ops [ 0 ].reg, n = 0; n < limit; r = ( r + 1 ) % limit, n++ ) {

			range |= described_bit ( cpu, r );

			if ( r == ins.ops [ 1 ].reg )
				break;

		}

		use = reg_of ( 2 );

		if ( rule->kind == dop::STM )
			use |= range;
		else
			def = range;

		return;

	}

	switch ( rule->form ) {

		case dform::TWO:

			use = reg_of ( 1 );

			if ( rule->kind != dop::MOVE || ( ins.count > 0 && ins.ops [ 0 ].kind == dkind::MEM ) )
				use |= reg_of ( 0 );

			if ( rule->kind != dop::CMP && rule->kind != dop::TEST && ins.count > 0 && ins.ops [ 0 ].kind == dkind::REG )
				def = reg_of ( 0 );

			break;

		case dform::THREE:

			use = reg_of ( 1 ) | reg_of ( 2 );
			def = reg_of ( 0 );

			if ( rule->kind == dop::SAVE )
				def |= described_bit ( cpu, cpu.stack + 16 );

			if ( rule->kind == dop::RESTORE && ins.count > 0 && ins.ops [ 0 ].kind == dkind::REG && ins.ops [ 0 ].reg >= 8 && ins.ops [ 0 ].reg < 16 )
				def = described_bit ( cpu, ins.ops [ 0 ].reg + 16 );

			break;

		case dform::PAIR:

			use = reg_of ( 0 ) | reg_of ( 1 );

			if ( rule->kind == dop::LINK )
				def = reg_of ( 0 );

			if ( rule->kind == dop::MOVEM && ins.count == 2 ) {

				int32_t list = ins.ops [ 0 ].kind == dkind::LIST ? 0 : 1;
				int32_t memory = 1 - list;
				uint64_t mask = 0;

				for ( int32_t r = 0; r < 64; r++ ) {

					if ( ( static_cast < uint64_t > ( ins.ops [ list ].value ) >> r ) & 1 )
						mask |= described_bit ( cpu, r );

				}

				if ( ins.ops [ list ].kind == dkind::LIST && ins.ops [ memory ].kind == dkind::MEM ) {

					if ( list == 0 )
						use |= mask;
					else
						def |= mask;

				}

			}

			break;

		case dform::UNARY:

			if ( rule->kind == dop::CLEAR )
				def = reg_of ( 0 );
			else if ( rule->kind == dop::PUSH )
				use = reg_of ( 0 );
			else if ( rule->kind == dop::POP )
				def = reg_of ( 0 );
			else if ( rule->kind != dop::NOP ) {

				use = reg_of ( 0 );

				if ( rule->kind != dop::CMP && rule->kind != dop::TEST && ins.count > 0 && ins.ops [ 0 ].kind == dkind::REG )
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

			if ( ( rule->kind == dop::ADD || rule->kind == dop::SUB ) && ins.count > 0 && ins.ops [ 0 ].kind == dkind::REG )
				def = reg_of ( 0 );

			break;

		case dform::TARGET:

			for ( int32_t i = ins.count > 1 ? 1 : 0; i < ins.count; i++ )
				use |= reg_of ( i );

			break;

		default:
			break;

	}

	for ( int32_t i = 0; i < ins.count; i++ ) {

		if ( ins.ops [ i ].kind == dkind::MEM && ( ins.ops [ i ].post || ins.ops [ i ].pre ) ) {

			use |= described_bit ( cpu, ins.ops [ i ].reg );
			def |= described_bit ( cpu, ins.ops [ i ].reg );

		}

	}

}