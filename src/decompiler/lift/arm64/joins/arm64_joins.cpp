#include "decompiler/lift/arm64/joins/arm64_joins.h"
#include "decompiler/lift/arm64/machine/arm64_machine.h"

bool decompiler::a64_flag_writer ( a64 kind ) {

	switch ( kind ) {

		case a64::CMP:
		case a64::CMN:
		case a64::TST:
		case a64::ADDS:
		case a64::SUBS:
		case a64::ANDS:
		case a64::BICS:
		case a64::NEGS:
		case a64::ADCS:
		case a64::SBCS:
		case a64::CCMP:
		case a64::CCMN:
		case a64::FCMP:
		case a64::FCMPE:
		case a64::FCCMP:
		case a64::FCCMPE:
			return true;

		default:
			return false;

	}

}

bool decompiler::a64_flag_clobber ( a64 kind ) {

	return kind == a64::BL || kind == a64::BLR || kind == a64::SVC || kind == a64::MSR;

}

bool decompiler::a64_flag_reader ( a64 kind ) {

	switch ( kind ) {

		case a64::CSEL:
		case a64::CSINC:
		case a64::CSINV:
		case a64::CSNEG:
		case a64::CSET:
		case a64::CSETM:
		case a64::CINC:
		case a64::CINV:
		case a64::CNEG:
		case a64::CCMP:
		case a64::CCMN:
		case a64::FCCMP:
		case a64::FCCMPE:
		case a64::FCSEL:
		case a64::ADC:
		case a64::ADCS:
		case a64::SBC:
		case a64::SBCS:
		case a64::NGC:
		case a64::BCOND:
			return true;

		default:
			return false;

	}

}

bool decompiler::a64_flag_neutral ( a64 kind ) {

	return !a64_flag_writer ( kind ) && !a64_flag_clobber ( kind ) && !a64_flag_reader ( kind );

}

int32_t decompiler::a64_reader_condition ( const arm64::instruction& ins ) {

	if ( !ins.count || ins.operands [ ins.count - 1 ].type != arm64::kind::COND )
		return -1;

	int32_t cond = static_cast < int32_t > ( ins.operands [ ins.count - 1 ].value );

	return cond >= 0 && cond < 14 ? cond : -1;

}

bool decompiler::a64_flags_ready ( const builder& b, const base::list < base::list < a64 > >& kinds, const base::list < int32_t >& joined, int32_t block, int32_t depth ) {

	if ( block < 0 || block >= kinds.count ( ) || depth > 4 )
		return false;

	const base::list < a64 >& list = kinds [ static_cast < size_t > ( block ) ];

	for ( int32_t k = list.count ( ) - 1; k >= 0; k-- ) {

		a64 kind = list [ static_cast < size_t > ( k ) ];

		if ( a64_flag_writer ( kind ) )
			return true;

		if ( a64_flag_clobber ( kind ) )
			return false;

	}

	if ( joined [ static_cast < size_t > ( block ) ] >= 0 || b.code [ static_cast < size_t > ( block ) ].preds != 1 )
		return false;

	for ( const analysis::edge& link : b.graph.edges ) {

		if ( link.to == block )
			return link.from != block && a64_flags_ready ( b, kinds, joined, link.from, depth + 1 );

	}

	return false;

}

void decompiler::arm64_flag_joins ( builder& b, const base::list < base::list < arm64::instruction > >& listings, const base::list < base::list < a64 > >& kinds, base::list < int32_t >& joined, base::list < int32_t >& set_joined, base::list < int32_t >& set_cond ) {

	int32_t count = listings.count ( );

	joined.fill ( static_cast < size_t > ( count ), -1 );
	set_joined.fill ( static_cast < size_t > ( count ), -1 );
	set_cond.fill ( static_cast < size_t > ( count ), -1 );

	auto preds_ready = [ & ] ( int32_t block, bool through ) {

		bool any = false;

		for ( const analysis::edge& link : b.graph.edges ) {

			if ( link.to != block )
				continue;

			if ( link.from == block ) {

				if ( !through )
					return false;

				continue;

			}

			any = true;

			if ( through && joined [ static_cast < size_t > ( link.from ) ] >= 0 )
				continue;

			if ( !a64_flags_ready ( b, kinds, joined, link.from, 0 ) )
				return false;

		}

		return any;

	};

	for ( int32_t pass = 0; pass < 4; pass++ ) {

		for ( int32_t i = 1; i < count; i++ ) {

			const base::list < arm64::instruction >& list = listings [ static_cast < size_t > ( i ) ];
			const base::list < a64 >& kind_list = kinds [ static_cast < size_t > ( i ) ];

			if ( joined [ static_cast < size_t > ( i ) ] >= 0 || list.empty ( ) || kind_list.back ( ) != a64::BCOND || list.back ( ).control != arm64::flow::BRANCH || list.back ( ).condition >= 14 )
				continue;

			if ( b.code [ static_cast < size_t > ( i ) ].preds < 2 ) {

				bool through = false;

				for ( const analysis::edge& link : b.graph.edges ) {

					if ( link.to == i && link.from != i && joined [ static_cast < size_t > ( link.from ) ] >= 0 )
						through = true;

				}

				if ( !through )
					continue;

			}

			bool neutral = true;

			for ( int32_t k = 0; k + 1 < kind_list.count ( ) && neutral; k++ )
				neutral = a64_flag_neutral ( kind_list [ static_cast < size_t > ( k ) ] );

			if ( !neutral || !preds_ready ( i, true ) )
				continue;

			variable& made = b.vars.emplace ( );

			made.kind = var_kind::REGISTER;
			made.size = 1;
			made.flags = true;
			made.offset = a64_x86_codes [ list.back ( ).condition ];
			joined [ static_cast < size_t > ( i ) ] = b.vars.count ( ) - 1;

		}

	}

	for ( int32_t i = 1; i < count; i++ ) {

		const base::list < arm64::instruction >& list = listings [ static_cast < size_t > ( i ) ];
		const base::list < a64 >& kind_list = kinds [ static_cast < size_t > ( i ) ];

		if ( joined [ static_cast < size_t > ( i ) ] >= 0 || list.empty ( ) || b.code [ static_cast < size_t > ( i ) ].preds < 2 )
			continue;

		int32_t found = -1;

		for ( int32_t k = 0; k < kind_list.count ( ); k++ ) {

			a64 kind = kind_list [ static_cast < size_t > ( k ) ];

			if ( a64_flag_reader ( kind ) && kind != a64::BCOND ) {

				found = a64_reader_condition ( list [ static_cast < size_t > ( k ) ] );

				break;

			}

			if ( !a64_flag_neutral ( kind ) )
				break;

		}

		if ( found < 0 || !preds_ready ( i, false ) )
			continue;

		variable& made = b.vars.emplace ( );

		made.kind = var_kind::REGISTER;
		made.size = 1;
		made.flags = true;
		made.offset = a64_x86_codes [ found ];
		set_joined [ static_cast < size_t > ( i ) ] = b.vars.count ( ) - 1;
		set_cond [ static_cast < size_t > ( i ) ] = found;

	}

}
