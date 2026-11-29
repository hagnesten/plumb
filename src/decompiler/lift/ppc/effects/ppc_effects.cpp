#include "decompiler/lift/ppc/effects/ppc_effects.h"
#include "decompiler/lift/ppc/callees/ppc_callees.h"

bool decompiler::ppc_starts ( const char* name, const char* head ) {

	for ( ; *head; head++, name++ ) {

		if ( *name != *head )
			return false;

	}

	return true;

}

bool decompiler::ppc_same ( const char* name, const char* text ) {

	for ( ; *name && *text; name++, text++ ) {

		if ( *name != *text )
			return false;

	}

	return *name == *text;

}

uint32_t decompiler::ppc_xo ( uint32_t code ) {

	return ( code >> 1 ) & 0x3FF;

}

bool decompiler::ppc_defines_first ( const ppc::instruction& ins ) {

	const char* n = ins.name;

	if ( !ins.count )
		return false;

	if ( ppc_starts ( n, "mtvsr" ) || ppc_starts ( n, "mtfpr" ) )
		return true;

	if ( ppc_starts ( n, "st" ) || ppc_starts ( n, "pst" ) || ppc_starts ( n, "cmp" ) || ppc_starts ( n, "fcmp" ) || ppc_starts ( n, "dcmp" ) || ppc_starts ( n, "xscmpu" ) || ppc_starts ( n, "xscmpo" ) || ppc_starts ( n, "xscmpexp" ) || ppc_starts ( n, "mt" ) || ppc_starts ( n, "tw" ) || ppc_starts ( n, "td" ) || ppc_starts ( n, "dc" ) || ppc_starts ( n, "icb" ) || ppc_starts ( n, "dst" ) || ppc_starts ( n, "hash" ) || ppc_starts ( n, "tabort" ) || ppc_starts ( n, "tcheck" ) || ppc_starts ( n, "ftst" ) || ppc_starts ( n, "ftdiv" ) || ppc_starts ( n, "ftsqrt" ) || ppc_starts ( n, "dtst" ) || ppc_starts ( n, "xststdc" ) || ppc_starts ( n, "xstdiv" ) || ppc_starts ( n, "xstsqrt" ) || ppc_starts ( n, "xvtdiv" ) || ppc_starts ( n, "xvtsqrt" ) || ppc_starts ( n, "xvtlsbb" ) || ppc_starts ( n, "vcmpuq" ) || ppc_starts ( n, "vcmpsq" ) )
		return false;

	return ins.operands [ 0 ].type != ppc::kind::MEM && ins.operands [ 0 ].type != ppc::kind::IMM && ins.operands [ 0 ].type != ppc::kind::CRF && ins.operands [ 0 ].type != ppc::kind::CRB && ins.operands [ 0 ].type != ppc::kind::LABEL;

}

uint64_t decompiler::ppc_operand_bits ( const ppc::operand& item, bool wide ) {

	switch ( item.type ) {

		case ppc::kind::REG:
		case ppc::kind::RA0:
		case ppc::kind::MEM:
			return item.type == ppc::kind::RA0 && !item.reg ? 0 : ( item.type == ppc::kind::MEM && !item.reg ? 0 : ppc_gpr_bit ( item.reg, wide ) );

		case ppc::kind::FREG:
			return ppc_fpr_bit ( item.reg );

		case ppc::kind::VSREG:
			return item.reg < 32 ? ppc_fpr_bit ( item.reg ) : 0;

		default:
			return 0;

	}

}

bool decompiler::ppc_is_call ( const ppc::instruction& ins ) {

	return ins.control == ppc::flow::CALL;

}

bool decompiler::ppc_is_return ( const ppc::instruction& ins ) {

	return ins.control == ppc::flow::RETURN && ( ins.code >> 26 ) == 19 && ppc_xo ( ins.code ) == 16;

}

bool decompiler::ppc_counter_branch ( const ppc::instruction& ins ) {

	uint32_t opcode = ins.code >> 26;

	if ( opcode != 16 && opcode != 19 )
		return false;

	return ( ( ins.code >> 21 ) & 4 ) == 0;

}

void decompiler::ppc_effects ( const ppc::instruction& ins, bool wide, uint64_t& use, uint64_t& def ) {

	use = 0;
	def = 0;

	const char* n = ins.name;
	uint32_t opcode = ins.code >> 26;
	bool first = ppc_defines_first ( ins );

	bool zeroing = ins.count == 3 && ins.operands [ 1 ].type == ins.operands [ 2 ].type && ins.operands [ 1 ].reg == ins.operands [ 2 ].reg && ( ppc_same ( n, "xxlxor" ) || ppc_same ( n, "vxor" ) || ppc_same ( n, "xor" ) || ppc_same ( n, "subf" ) || ppc_same ( n, "xxlandc" ) || ppc_same ( n, "vsubuwm" ) );

	for ( int32_t i = 0; i < ins.count; i++ ) {

		uint64_t bits = ppc_operand_bits ( ins.operands [ i ], wide );

		if ( i == 0 && first )
			def |= bits;
		else if ( !zeroing )
			use |= bits;

	}

	int32_t length = 0;

	while ( n [ length ] )
		length++;

	bool memory = false;

	for ( int32_t i = 0; i < ins.count; i++ )
		memory = memory || ins.operands [ i ].type == ppc::kind::MEM;

	if ( memory && length > 1 && n [ length - 1 ] == 'u' && ins.length == 4 ) {

		for ( int32_t i = 0; i < ins.count; i++ ) {

			if ( ins.operands [ i ].type == ppc::kind::MEM )
				def |= ppc_gpr_bit ( ins.operands [ i ].reg, wide );

		}

	}

	if ( length > 2 && n [ length - 2 ] == 'u' && n [ length - 1 ] == 'x' && ins.count >= 2 )
		def |= ppc_operand_bits ( ins.operands [ 1 ], wide );

	if ( ( ppc_same ( n, "lmw" ) || ppc_same ( n, "stmw" ) ) && ins.count ) {

		uint64_t range = 0;

		for ( uint32_t r = ins.operands [ 0 ].reg; r < 32; r++ )
			range |= ppc_gpr_bit ( r, wide );

		if ( n [ 0 ] == 'l' )
			def |= range;
		else
			use |= range;

	}

	if ( ( ppc_same ( n, "lq" ) || ppc_same ( n, "plq" ) ) && ins.count )
		def |= ppc_gpr_bit ( ins.operands [ 0 ].reg + 1u, wide );

	if ( ( ppc_same ( n, "stq" ) || ppc_same ( n, "pstq" ) ) && ins.count )
		use |= ppc_gpr_bit ( ins.operands [ 0 ].reg + 1u, wide );

	if ( ppc_same ( n, "mtctr" ) )
		def |= ppc_ctr;

	if ( ppc_same ( n, "mfctr" ) )
		use |= ppc_ctr;

	if ( opcode == 19 && ppc_xo ( ins.code ) == 528 )
		use |= ppc_ctr;

	if ( ppc_counter_branch ( ins ) ) {

		use |= ppc_ctr;
		def |= ppc_ctr;

	}

	if ( ins.control != ppc::flow::NONE && opcode != 19 ) {

		use &= ppc_ctr;
		def &= ppc_ctr;

	}

}
