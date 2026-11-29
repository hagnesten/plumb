#include "riscv/printer/printer.h"

const char* const riscv::integer_names [ 32 ] = {
	"zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2", "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
	"a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6",
};

const char* const riscv::float_names [ 32 ] = {
	"ft0", "ft1", "ft2", "ft3", "ft4", "ft5", "ft6", "ft7", "fs0", "fs1", "fa0", "fa1", "fa2", "fa3", "fa4", "fa5",
	"fa6", "fa7", "fs2", "fs3", "fs4", "fs5", "fs6", "fs7", "fs8", "fs9", "fs10", "fs11", "ft8", "ft9", "ft10", "ft11",
};

const char* const riscv::round_names [ 8 ] = { "rne", "rtz", "rdn", "rup", "rmm", "frm5", "frm6", "dyn" };

const riscv::csr_name riscv::csr_names [ ] = {
	{ 0x001, "fflags", false },
	{ 0x002, "frm", false },
	{ 0x003, "fcsr", false },
	{ 0x008, "vstart", false },
	{ 0x009, "vxsat", false },
	{ 0x00A, "vxrm", false },
	{ 0x00F, "vcsr", false },
	{ 0x015, "seed", false },
	{ 0x017, "jvt", false },
	{ 0xC00, "cycle", false },
	{ 0xC01, "time", false },
	{ 0xC02, "instret", false },
	{ 0xC20, "vl", false },
	{ 0xC21, "vtype", false },
	{ 0xC22, "vlenb", false },
	{ 0xC80, "cycleh", true },
	{ 0xC81, "timeh", true },
	{ 0xC82, "instreth", true },
	{ 0x100, "sstatus", false },
	{ 0x104, "sie", false },
	{ 0x105, "stvec", false },
	{ 0x106, "scounteren", false },
	{ 0x10A, "senvcfg", false },
	{ 0x10C, "sstateen0", false },
	{ 0x10D, "sstateen1", false },
	{ 0x10E, "sstateen2", false },
	{ 0x10F, "sstateen3", false },
	{ 0x140, "sscratch", false },
	{ 0x141, "sepc", false },
	{ 0x142, "scause", false },
	{ 0x143, "stval", false },
	{ 0x144, "sip", false },
	{ 0x14D, "stimecmp", false },
	{ 0x15D, "stimecmph", true },
	{ 0x180, "satp", false },
	{ 0x5A8, "scontext", false },
	{ 0xDA0, "scountovf", false },
	{ 0x200, "vsstatus", false },
	{ 0x204, "vsie", false },
	{ 0x205, "vstvec", false },
	{ 0x240, "vsscratch", false },
	{ 0x241, "vsepc", false },
	{ 0x242, "vscause", false },
	{ 0x243, "vstval", false },
	{ 0x244, "vsip", false },
	{ 0x24D, "vstimecmp", false },
	{ 0x25D, "vstimecmph", true },
	{ 0x280, "vsatp", false },
	{ 0x600, "hstatus", false },
	{ 0x602, "hedeleg", false },
	{ 0x603, "hideleg", false },
	{ 0x604, "hie", false },
	{ 0x605, "htimedelta", false },
	{ 0x606, "hcounteren", false },
	{ 0x607, "hgeie", false },
	{ 0x60A, "henvcfg", false },
	{ 0x60C, "hstateen0", false },
	{ 0x60D, "hstateen1", false },
	{ 0x60E, "hstateen2", false },
	{ 0x60F, "hstateen3", false },
	{ 0x612, "hedelegh", true },
	{ 0x615, "htimedeltah", true },
	{ 0x61A, "henvcfgh", true },
	{ 0x61C, "hstateen0h", true },
	{ 0x61D, "hstateen1h", true },
	{ 0x61E, "hstateen2h", true },
	{ 0x61F, "hstateen3h", true },
	{ 0x643, "htval", false },
	{ 0x644, "hip", false },
	{ 0x645, "hvip", false },
	{ 0x64A, "htinst", false },
	{ 0x680, "hgatp", false },
	{ 0x6A8, "hcontext", false },
	{ 0xE12, "hgeip", false },
	{ 0xF11, "mvendorid", false },
	{ 0xF12, "marchid", false },
	{ 0xF13, "mimpid", false },
	{ 0xF14, "mhartid", false },
	{ 0xF15, "mconfigptr", false },
	{ 0x300, "mstatus", false },
	{ 0x301, "misa", false },
	{ 0x302, "medeleg", false },
	{ 0x303, "mideleg", false },
	{ 0x304, "mie", false },
	{ 0x305, "mtvec", false },
	{ 0x306, "mcounteren", false },
	{ 0x30A, "menvcfg", false },
	{ 0x30C, "mstateen0", false },
	{ 0x30D, "mstateen1", false },
	{ 0x30E, "mstateen2", false },
	{ 0x30F, "mstateen3", false },
	{ 0x310, "mstatush", true },
	{ 0x312, "medelegh", true },
	{ 0x31A, "menvcfgh", true },
	{ 0x31C, "mstateen0h", true },
	{ 0x31D, "mstateen1h", true },
	{ 0x31E, "mstateen2h", true },
	{ 0x31F, "mstateen3h", true },
	{ 0x320, "mcountinhibit", false },
	{ 0x340, "mscratch", false },
	{ 0x341, "mepc", false },
	{ 0x342, "mcause", false },
	{ 0x343, "mtval", false },
	{ 0x344, "mip", false },
	{ 0x34A, "mtinst", false },
	{ 0x34B, "mtval2", false },
	{ 0x747, "mseccfg", false },
	{ 0x757, "mseccfgh", true },
	{ 0xB00, "mcycle", false },
	{ 0xB02, "minstret", false },
	{ 0xB80, "mcycleh", true },
	{ 0xB82, "minstreth", true },
	{ 0x7A0, "tselect", false },
	{ 0x7A1, "tdata1", false },
	{ 0x7A2, "tdata2", false },
	{ 0x7A3, "tdata3", false },
	{ 0x7A4, "tinfo", false },
	{ 0x7A5, "tcontrol", false },
	{ 0x7A8, "mcontext", false },
	{ 0x7B0, "dcsr", false },
	{ 0x7B1, "dpc", false },
	{ 0x7B2, "dscratch0", false },
	{ 0x7B3, "dscratch1", false },
};

const int32_t riscv::csr_name_count = sizeof ( csr_names ) / sizeof ( csr_names [ 0 ] );

const riscv::csr_range riscv::csr_ranges [ ] = {
	{ 0xC03, 0xC1F, 3, "hpmcounter", "", false, false },
	{ 0xC83, 0xC9F, 3, "hpmcounter", "h", true, false },
	{ 0xB03, 0xB1F, 3, "mhpmcounter", "", false, false },
	{ 0xB83, 0xB9F, 3, "mhpmcounter", "h", true, false },
	{ 0x323, 0x33F, 3, "mhpmevent", "", false, false },
	{ 0x723, 0x73F, 3, "mhpmevent", "h", true, false },
	{ 0x3A0, 0x3AF, 0, "pmpcfg", "", false, true },
	{ 0x3B0, 0x3EF, 0, "pmpaddr", "", false, false },
};

const int32_t riscv::csr_range_count = sizeof ( csr_ranges ) / sizeof ( csr_ranges [ 0 ] );

void riscv::put_decimal ( text_line& out, uint64_t value ) {

	wchar_t reverse [ 24 ];
	int32_t count = 0;

	do {

		reverse [ count++ ] = static_cast < wchar_t > ( L'0' + value % 10 );
		value /= 10;

	} while ( value );

	while ( count )
		out.put ( reverse [ --count ] );

}

void riscv::put_hex ( text_line& out, uint64_t value ) {

	static const wchar_t digits [ ] = L"0123456789abcdef";
	wchar_t reverse [ 20 ];
	int32_t count = 0;

	do {

		reverse [ count++ ] = digits [ value & 15 ];
		value >>= 4;

	} while ( value );

	out.put ( L"0x" );

	while ( count )
		out.put ( reverse [ --count ] );

}

void riscv::put_immediate ( text_line& out, int64_t value ) {

	if ( value < 0 ) {

		out.put ( L'-' );
		put_hex ( out, 0 - static_cast < uint64_t > ( value ) );

		return;

	}

	put_hex ( out, static_cast < uint64_t > ( value ) );

}

bool riscv::put_csr_name ( text_line& out, uint32_t number, uint32_t xlen ) {

	for ( int32_t i = 0; i < csr_name_count; i++ ) {

		if ( csr_names [ i ].number != number )
			continue;

		if ( csr_names [ i ].narrow && xlen != 32 )
			return false;

		out.put ( csr_names [ i ].text );

		return true;

	}

	for ( int32_t i = 0; i < csr_range_count; i++ ) {

		const csr_range& range = csr_ranges [ i ];

		if ( number < range.first || number > range.last )
			continue;

		uint32_t index = range.start + ( number - range.first );

		if ( ( range.narrow || ( range.odd_narrow && ( index & 1 ) ) ) && xlen != 32 )
			return false;

		out.put ( range.prefix );
		put_decimal ( out, index );
		out.put ( range.suffix );

		return true;

	}

	return false;

}

void riscv::put_csr ( text_line& out, uint32_t number, uint32_t xlen ) {

	if ( !put_csr_name ( out, number, xlen ) )
		put_hex ( out, number );

}

void riscv::put_fence ( text_line& out, uint32_t set ) {

	if ( !set ) {

		out.put ( L'0' );

		return;

	}

	if ( set & 8 )
		out.put ( L'i' );

	if ( set & 4 )
		out.put ( L'o' );

	if ( set & 2 )
		out.put ( L'r' );

	if ( set & 1 )
		out.put ( L'w' );

}

void riscv::put_vtype ( text_line& out, uint32_t vtype ) {

	static const char* const multipliers [ 8 ] = { "m1", "m2", "m4", "m8", nullptr, "mf8", "mf4", "mf2" };
	uint32_t multiplier = vtype & 7;
	uint32_t element = ( vtype >> 3 ) & 7;

	if ( ( vtype >> 8 ) || !multipliers [ multiplier ] || element > 3 ) {

		put_hex ( out, vtype );

		return;

	}

	out.put ( L'e' );
	put_decimal ( out, 8u << element );
	out.put ( L", " );
	out.put ( multipliers [ multiplier ] );
	out.put ( ( vtype & 0x40 ) ? L", ta" : L", tu" );
	out.put ( ( vtype & 0x80 ) ? L", ma" : L", mu" );

}

void riscv::put_operand ( text_line& out, const instruction& ins, const operand& item, namer name, void* context ) {

	switch ( item.type ) {

		case kind::REG:
			out.put ( integer_names [ item.reg & 31 ] );

			break;

		case kind::FREG:
			out.put ( float_names [ item.reg & 31 ] );

			break;

		case kind::VREG:
			out.put ( L'v' );
			put_decimal ( out, item.reg & 31 );

			break;

		case kind::IMM:
			put_immediate ( out, item.value );

			break;

		case kind::MEM:

			if ( !item.bare )
				put_immediate ( out, item.value );

			out.put ( L'(' );
			out.put ( integer_names [ item.reg & 31 ] );
			out.put ( L')' );

			break;

		case kind::LABEL: {

			wchar_t text [ 160 ];
			uint64_t address = static_cast < uint64_t > ( item.value );

			if ( name && name ( context, address, text, 160 ) )
				out.put ( text );
			else
				put_hex ( out, address );

			break;

		}

		case kind::CSR:
			put_csr ( out, static_cast < uint32_t > ( item.value ), ins.xlen );

			break;

		case kind::FENCE:
			put_fence ( out, static_cast < uint32_t > ( item.value ) );

			break;

		case kind::ROUND:
			out.put ( round_names [ item.value & 7 ] );

			break;

		case kind::VTYPE:
			put_vtype ( out, static_cast < uint32_t > ( item.value ) );

			break;

		case kind::NAME:
			out.put ( item.text );

			break;

		default:
			break;

	}

}

void riscv::format_text ( const instruction& ins, wchar_t* out, int32_t room, namer name, void* context ) {

	if ( !out || room <= 0 )
		return;

	text_line line = { out, room, 0 };

	out [ 0 ] = 0;

	if ( !ins.valid ( ) ) {

		line.put ( L"(bad)" );

		return;

	}

	line.put ( ins.name );

	for ( int32_t i = 0; i < ins.count; i++ ) {

		line.put ( i ? L", " : L" " );
		put_operand ( line, ins, ins.operands [ i ], name, context );

	}

}
