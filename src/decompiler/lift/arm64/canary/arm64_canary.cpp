#include "decompiler/lift/arm64/canary/arm64_canary.h"
#include "decompiler/lift/arm64/effects/arm64_effects.h"

uint64_t decompiler::arm64_check_cookie ( const analysis::database& db, uint64_t function ) {

	if ( !function || db.function_starting ( function ) < 0 )
		return 0;

	uint8_t page_reg = 0xFF;
	uint64_t page = 0;
	uint8_t cookie_reg = 0xFF;
	uint64_t cookie = 0;
	uint8_t tested = 0xFF;
	bool compared = false;
	bool branched = false;

	for ( int32_t i = 0; i < 8; i++ ) {

		arm64::instruction ins;

		if ( !db.decode_arm ( function + 4 * static_cast < uint64_t > ( i ), ins ) )
			return 0;

		a64 kind = a64_kind ( ins );

		auto general = [ & ] ( int32_t at ) {

			return at < ins.count && ins.operands [ at ].type == arm64::kind::REG && ins.operands [ at ].size == arm64::bank::X && !ins.operands [ at ].stack ? ins.operands [ at ].reg : static_cast < uint8_t > ( 0xFF );

		};

		switch ( kind ) {

			case a64::NOP:
				continue;

			case a64::ADRP:

				if ( ins.count < 2 || page_reg != 0xFF )
					return 0;

				page_reg = general ( 0 );
				page = static_cast < uint64_t > ( ins.operands [ 1 ].value );
				continue;

			case a64::LOAD: {

				int32_t where = a64_memory_index ( ins );

				if ( where < 0 || cookie_reg != 0xFF || page_reg == 0xFF || ins.operands [ where ].reg != page_reg || ins.operands [ where ].mode != arm64::addressing::OFFSET || general ( 0 ) == 0xFF )
					return 0;

				cookie_reg = general ( 0 );
				cookie = page + static_cast < uint64_t > ( ins.operands [ where ].value );
				continue;

			}

			case a64::CMP:

				if ( cookie_reg == 0xFF || compared || !( ( general ( 0 ) == 0 && general ( 1 ) == cookie_reg ) || ( general ( 0 ) == cookie_reg && general ( 1 ) == 0 ) ) )
					return 0;

				compared = true;
				continue;

			case a64::SUBS:
			case a64::EOR:

				if ( cookie_reg == 0xFF || compared || !( ( general ( 1 ) == 0 && general ( 2 ) == cookie_reg ) || ( general ( 1 ) == cookie_reg && general ( 2 ) == 0 ) ) )
					return 0;

				compared = kind == a64::SUBS;
				tested = kind == a64::EOR ? general ( 0 ) : static_cast < uint8_t > ( 0xFF );

				if ( kind == a64::EOR && tested == 0xFF )
					return 0;

				continue;

			case a64::BCOND:

				if ( !compared || ins.condition != 1 || branched )
					return 0;

				branched = true;
				continue;

			case a64::CBNZ:

				if ( tested == 0xFF || branched || general ( 0 ) != tested )
					return 0;

				branched = true;
				continue;

			case a64::RET:
				return branched ? cookie : 0;

			default:
				return 0;

		}

	}

	return 0;

}

bool decompiler::arm64_block_dies ( const analysis::database& db, const base::list < arm64::instruction >& list ) {

	for ( const arm64::instruction& ins : list ) {

		a64 kind = a64_kind ( ins );

		if ( kind == a64::BRK || kind == a64::UDF || kind == a64::HLT )
			return true;

		if ( ( kind == a64::BL || kind == a64::B ) && ins.direct ( ) ) {

			uint64_t target = ins.target ( );

			if ( kind == a64::B && target == ins.address )
				return true;

			int32_t callee = db.function_starting ( target );

			if ( callee >= 0 && ( db.functions [ static_cast < size_t > ( callee ) ].flags & analysis::NORETURN ) )
				return true;

			arm64::instruction first;

			if ( callee >= 0 && db.decode_arm ( target, first ) && a64_kind ( first ) == a64::B && first.direct ( ) && first.target ( ) == target )
				return true;

		}

	}

	return false;

}
