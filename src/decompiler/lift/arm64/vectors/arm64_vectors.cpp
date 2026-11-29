#include "decompiler/lift/arm64/vectors/arm64_vectors.h"

const decompiler::a64_vector_op decompiler::a64_vector_ops [ ] = {
	{ "add", L"vadd", 0, 0, false, false }, { "sub", L"vsub", 0, 0, false, false }, { "mul", L"vmul", 0, 0, false, false },
	{ "mla", L"vmla", 0, 0, true, false }, { "mls", L"vmls", 0, 0, true, false }, { "and", L"vand", 3, 0, false, false },
	{ "orr", L"vorr", 3, 0, false, false }, { "eor", L"veor", 3, 0, false, false }, { "bic", L"vbic", 3, 0, false, false },
	{ "orn", L"vorn", 3, 0, false, false }, { "not", L"vmvn", 3, 0, false, false }, { "mvn", L"vmvn", 3, 0, false, false },
	{ "neg", L"vneg", 0, 0, false, false }, { "abs", L"vabs", 0, 0, false, false }, { "smax", L"vmax", 0, 0, false, false },
	{ "smin", L"vmin", 0, 0, false, false }, { "umax", L"vmax", 1, 0, false, false }, { "umin", L"vmin", 1, 0, false, false },
	{ "cmeq", L"vceq", 0, 0, false, false }, { "cmgt", L"vcgt", 0, 0, false, false }, { "cmge", L"vcge", 0, 0, false, false },
	{ "cmhi", L"vcgt", 1, 0, false, false }, { "cmhs", L"vcge", 1, 0, false, false }, { "cmtst", L"vtst", 0, 0, false, false },
	{ "addv", L"vaddv", 0, 0, false, true }, { "smaxv", L"vmaxv", 0, 0, false, true }, { "sminv", L"vminv", 0, 0, false, true },
	{ "umaxv", L"vmaxv", 1, 0, false, true }, { "uminv", L"vminv", 1, 0, false, true }, { "addp", L"vpadd", 0, 0, false, true },
	{ "uaddlv", L"vaddlv", 1, 0, false, true }, { "saddlv", L"vaddlv", 0, 0, false, true }, { "cnt", L"vcnt", 1, 0, false, false },
	{ "rev64", L"vrev64", 0, 0, false, false }, { "rev32", L"vrev32", 0, 0, false, false }, { "rev16", L"vrev16", 0, 0, false, false },
	{ "ext", L"vext", 0, 0, false, false }, { "zip1", L"vzip1", 0, 0, false, false }, { "zip2", L"vzip2", 0, 0, false, false },
	{ "uzp1", L"vuzp1", 0, 0, false, false }, { "uzp2", L"vuzp2", 0, 0, false, false }, { "trn1", L"vtrn1", 0, 0, false, false },
	{ "trn2", L"vtrn2", 0, 0, false, false }, { "tbl", L"vqtbl1", 1, 0, false, false }, { "bsl", L"vbsl", 3, 0, true, false },
	{ "bit", L"vbit", 3, 0, true, false }, { "bif", L"vbif", 3, 0, true, false }, { "dup", L"vdup", 0, 1, false, false },
	{ "movi", L"vdup", 1, 1, false, false }, { "mvni", L"vmvn", 1, 1, false, false }, { "shl", L"vshl", 0, 1, false, false },
	{ "ushr", L"vshr", 1, 1, false, false }, { "sshr", L"vshr", 0, 1, false, false }, { "usra", L"vsra", 1, 1, true, false },
	{ "ssra", L"vsra", 0, 1, true, false }, { "xtn", L"vmovn", 0, 0, false, true }, { "uxtl", L"vmovl", 1, 0, false, true },
	{ "sxtl", L"vmovl", 0, 0, false, true }, { "uxtl2", L"vmovl_high", 1, 0, false, true }, { "sxtl2", L"vmovl_high", 0, 0, false, true },
	{ "ushll", L"vshll", 1, 1, false, true }, { "sshll", L"vshll", 0, 1, false, true }, { "umull", L"vmull", 1, 0, false, true },
	{ "smull", L"vmull", 0, 0, false, true }, { "umull2", L"vmull_high", 1, 0, false, true }, { "smull2", L"vmull_high", 0, 0, false, true },
	{ "umlal", L"vmlal", 1, 0, true, true }, { "smlal", L"vmlal", 0, 0, true, true }, { "uaddw", L"vaddw", 1, 0, false, true },
	{ "saddw", L"vaddw", 0, 0, false, true }, { "uaddl", L"vaddl", 1, 0, false, true }, { "saddl", L"vaddl", 0, 0, false, true },
	{ "fadd", L"vadd", 2, 0, false, false }, { "fsub", L"vsub", 2, 0, false, false }, { "fmul", L"vmul", 2, 0, false, false },
	{ "fdiv", L"vdiv", 2, 0, false, false }, { "fmax", L"vmax", 2, 0, false, false }, { "fmin", L"vmin", 2, 0, false, false },
	{ "fmaxnm", L"vmaxnm", 2, 0, false, false }, { "fminnm", L"vminnm", 2, 0, false, false }, { "fneg", L"vneg", 2, 0, false, false },
	{ "fabs", L"vabs", 2, 0, false, false }, { "fsqrt", L"vsqrt", 2, 0, false, false }, { "fmla", L"vfma", 2, 0, true, false },
	{ "fmls", L"vfms", 2, 0, true, false }, { "faddp", L"vpadd", 2, 0, false, true }, { "fcmeq", L"vceq", 2, 0, false, false },
	{ "fcmgt", L"vcgt", 2, 0, false, false }, { "fcmge", L"vcge", 2, 0, false, false }, { "fmaxp", L"vpmax", 2, 0, false, true },
	{ "fminp", L"vpmin", 2, 0, false, true }, { "fmaxv", L"vmaxv", 2, 0, false, true }, { "fminv", L"vminv", 2, 0, false, true },
	{ "scvtf", L"vcvt_f", 0, 0, false, false }, { "ucvtf", L"vcvt_f", 1, 0, false, false }, { "fcvtzs", L"vcvt_s", 2, 0, false, false },
	{ "fcvtzu", L"vcvt_u", 2, 0, false, false }, { "ins", L"vset", 0, 2, true, false }, { "umov", L"vget", 1, 2, false, true },
	{ "smov", L"vget", 0, 2, false, true }, { "mov", L"vget", 0, 2, false, true }, { "fmov", L"vget", 2, 2, false, true },
	{ "uqadd", L"vqadd", 1, 0, false, false }, { "sqadd", L"vqadd", 0, 0, false, false }, { "uqsub", L"vqsub", 1, 0, false, false },
	{ "sqsub", L"vqsub", 0, 0, false, false }, { "urhadd", L"vrhadd", 1, 0, false, false }, { "uabd", L"vabd", 1, 0, false, false },
	{ "sabd", L"vabd", 0, 0, false, false }, { "fmulx", L"vmulx", 2, 0, false, false },
	{ "uaddlp", L"vpaddl", 1, 0, false, true }, { "saddlp", L"vpaddl", 0, 0, false, true }, { "uadalp", L"vpadal", 1, 0, true, true },
	{ "sadalp", L"vpadal", 0, 0, true, true }, { "cmlt", L"vcltz", 0, 0, false, false }, { "cmle", L"vclez", 0, 0, false, false },
	{ "fminnmv", L"vminnmv", 2, 0, false, true }, { "fmaxnmv", L"vmaxnmv", 2, 0, false, true }, { "sshl", L"vshl", 0, 0, false, false },
	{ "ushl", L"vshl", 1, 0, false, false }, { "shrn", L"vshrn", 0, 1, false, true }, { "sqxtn", L"vqmovn", 0, 0, false, true },
	{ "uqxtn", L"vqmovn", 1, 0, false, true }, { "fcvtl", L"vcvt_f64", 2, 0, false, true },
};

const int32_t decompiler::a64_vector_op_count = static_cast < int32_t > ( sizeof ( a64_vector_ops ) / sizeof ( a64_vector_ops [ 0 ] ) );

wchar_t decompiler::a64_vector_names [ 128 * arm64_vector_slots ] [ 40 ] = { };

int32_t decompiler::a64_vector_layout ( const arm64::instruction& ins, bool widens ) {

	int32_t from = -1;

	for ( int32_t i = widens ? 1 : 0; i < ins.count && from < 0; i++ ) {

		if ( ins.operands [ i ].type == arm64::kind::VECTOR || ins.operands [ i ].type == arm64::kind::ELEMENT )
			from = i;

	}

	for ( int32_t i = 0; i < ins.count && from < 0; i++ ) {

		if ( ins.operands [ i ].type == arm64::kind::VECTOR || ins.operands [ i ].type == arm64::kind::ELEMENT )
			from = i;

	}

	if ( from < 0 )
		return 15;

	const arm64::operand& item = ins.operands [ from ];

	if ( item.type == arm64::kind::ELEMENT ) {

		int32_t bits = item.size == arm64::bank::B ? 0 : ( item.size == arm64::bank::H ? 1 : ( item.size == arm64::bank::S ? 2 : 3 ) );

		return bits * 2 + 1;

	}

	switch ( item.form ) {

		case arm64::layout::B8: return 0;
		case arm64::layout::B16: return 1;
		case arm64::layout::H4: return 2;
		case arm64::layout::H8: return 3;
		case arm64::layout::S2: return 4;
		case arm64::layout::S4: return 5;
		case arm64::layout::D1: return 6;
		case arm64::layout::D2: return 7;
		default: return 15;

	}

}

int32_t decompiler::arm64_vector_intrinsic ( const arm64::instruction& ins, const char* mnemonic ) {

	for ( int32_t i = 0; i < a64_vector_op_count && i < 128; i++ ) {

		const char* a = a64_vector_ops [ i ].mnemonic;
		const char* b = mnemonic;

		while ( *a && *a == *b ) {

			a++;
			b++;

		}

		if ( *a || *b )
			continue;

		bool narrow_last = ( mnemonic [ 0 ] == 'u' || mnemonic [ 0 ] == 's' ) && mnemonic [ 1 ] == 'a' && mnemonic [ 2 ] == 'd' && mnemonic [ 3 ] == 'd' && mnemonic [ 4 ] == 'w' && !mnemonic [ 5 ];

		if ( narrow_last && ins.count >= 3 && ins.operands [ ins.count - 1 ].type == arm64::kind::VECTOR ) {

			int32_t shape = -1;

			switch ( ins.operands [ ins.count - 1 ].form ) {

				case arm64::layout::B8: shape = 0; break;
				case arm64::layout::H4: shape = 2; break;
				case arm64::layout::S2: shape = 4; break;
				default: break;

			}

			if ( shape >= 0 )
				return arm64_vector_base + i * arm64_vector_slots + shape;

		}

		return arm64_vector_base + i * arm64_vector_slots + a64_vector_layout ( ins, a64_vector_ops [ i ].widens );

	}

	return -1;

}

bool decompiler::arm64_vector_merges ( int32_t id ) {

	int32_t index = ( id - arm64_vector_base ) / arm64_vector_slots;

	return index >= 0 && index < a64_vector_op_count && a64_vector_ops [ index ].merges;

}

const wchar_t* decompiler::arm64_vector_name ( int32_t id ) {

	int32_t offset = id - arm64_vector_base;
	int32_t index = offset / arm64_vector_slots;
	int32_t shape = offset % arm64_vector_slots;

	if ( offset < 0 || index >= a64_vector_op_count || index >= 128 )
		return L"__neon";

	wchar_t* text = a64_vector_names [ offset ];

	if ( text [ 0 ] )
		return text;

	const a64_vector_op& item = a64_vector_ops [ index ];
	int32_t n = 0;

	auto put = [ & ] ( const wchar_t* part ) {

		while ( *part && n < 38 )
			text [ n++ ] = *part++;

	};

	put ( item.base );

	if ( shape != 15 && ( shape & 1 ) && item.suffix != 2 )
		put ( L"q" );

	if ( item.suffix == 1 )
		put ( L"_n" );
	else if ( item.suffix == 2 )
		put ( ( shape & 1 ) ? L"q_lane" : L"_lane" );

	if ( shape != 15 ) {

		const wchar_t* const widths [ 4 ] = { L"8", L"16", L"32", L"64" };

		put ( L"_" );
		put ( item.flavor == 1 ? L"u" : ( item.flavor == 2 ? L"f" : L"s" ) );
		put ( widths [ ( shape >> 1 ) & 3 ] );

	}

	text [ n ] = 0;

	return text;

}
