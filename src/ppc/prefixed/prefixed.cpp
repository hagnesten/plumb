#include "ppc/prefixed/prefixed.h"
#include "ppc/decoder/decoder.h"

const ppc::form ppc::prefixed_forms [ ] = {
	{ 0xFFFC0000FC1F0000ull, 0x0600000038000000ull, "pli", { gpr_21w5, simm_0w16_32w18 } },
	{ 0xFFEC0000FC000000ull, 0x0600000038000000ull, "paddi", { gpr_21w5, ra0_16w5, simm_0w16_32w18, imm_52w1 } },
	{ 0xFFFF0000FC1E0000ull, 0x0500000080040000ull, "xxspltidp", { vsr_21w5_16w1, imm_0w16_32w16 } },
	{ 0xFFFF0000FC1E0000ull, 0x0500000080060000ull, "xxspltiw", { vsr_21w5_16w1, imm_0w16_32w16 } },
	{ 0xFFFF0000FC1C0000ull, 0x0500000080000000ull, "xxsplti32dx", { vsr_21w5_16w1, imm_17w1, imm_0w16_32w16 } },
	{ 0xFFEC0000FC000000ull, 0x0600000080000000ull, "plwz", { gpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFFFFFFFFC000030ull, 0x0500000084000000ull, "xxblendvb", { vsr_21w5_0w1, vsr_16w5_2w1, vsr_11w5_1w1, vsr_6w5_3w1 } },
	{ 0xFFFFFFFFFC000030ull, 0x0500000084000030ull, "xxblendvd", { vsr_21w5_0w1, vsr_16w5_2w1, vsr_11w5_1w1, vsr_6w5_3w1 } },
	{ 0xFFFFFFFFFC000030ull, 0x0500000084000010ull, "xxblendvh", { vsr_21w5_0w1, vsr_16w5_2w1, vsr_11w5_1w1, vsr_6w5_3w1 } },
	{ 0xFFFFFFFFFC000030ull, 0x0500000084000020ull, "xxblendvw", { vsr_21w5_0w1, vsr_16w5_2w1, vsr_11w5_1w1, vsr_6w5_3w1 } },
	{ 0xFFFFFFF8FC000030ull, 0x0500000088000000ull, "xxpermx", { vsr_21w5_0w1, vsr_16w5_2w1, vsr_11w5_1w1, vsr_6w5_3w1, imm_32w3 } },
	{ 0xFFFFFF00FC000030ull, 0x0500000088000010ull, "xxeval", { vsr_21w5_0w1, vsr_16w5_2w1, vsr_11w5_1w1, vsr_6w5_3w1, imm_32w8 } },
	{ 0xFFEC0000FC000000ull, 0x0600000088000000ull, "plbz", { gpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x0600000090000000ull, "pstw", { gpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x0600000098000000ull, "pstb", { gpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x06000000A0000000ull, "plhz", { gpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000A4000000ull, "plwa", { gpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x06000000A8000000ull, "plha", { gpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000A8000000ull, "plxsd", { vr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000AC000000ull, "plxssp", { vr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x06000000B0000000ull, "psth", { gpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000B8000000ull, "pstxsd", { vr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000BC000000ull, "pstxssp", { vr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x06000000C0000000ull, "plfs", { fpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x06000000C8000000ull, "plfd", { fpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000C8000000ull, "plxv", { vsr_21w6, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000CC000000ull, "plxv", { vsr_21w6, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x06000000D0000000ull, "pstfs", { fpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x06000000D8000000ull, "pstfd", { fpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000D8000000ull, "pstxv", { vsr_21w6, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000DC000000ull, "pstxv", { vsr_21w6, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000E0000000ull, "plq", { gpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000E4000000ull, "pld", { gpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000E8000000ull, "plxvp", { vsp_22w4_21w1, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFFFFF03FC6107F9ull, 0x07900000EC0001D8ull, "pmxvf64ger", { acc_23w3, vsp_17w4_2w1, vsr_11w5_1w1, imm_36w4, imm_34w2 } },
	{ 0xFFFFFF03FC6107F9ull, 0x07900000EC0007D0ull, "pmxvf64gernn", { acc_23w3, vsp_17w4_2w1, vsr_11w5_1w1, imm_36w4, imm_34w2 } },
	{ 0xFFFFFF03FC6107F9ull, 0x07900000EC0003D0ull, "pmxvf64gernp", { acc_23w3, vsp_17w4_2w1, vsr_11w5_1w1, imm_36w4, imm_34w2 } },
	{ 0xFFFFFF03FC6107F9ull, 0x07900000EC0005D0ull, "pmxvf64gerpn", { acc_23w3, vsp_17w4_2w1, vsr_11w5_1w1, imm_36w4, imm_34w2 } },
	{ 0xFFFFFF03FC6107F9ull, 0x07900000EC0001D0ull, "pmxvf64gerpp", { acc_23w3, vsp_17w4_2w1, vsr_11w5_1w1, imm_36w4, imm_34w2 } },
	{ 0xFFFFFF00FC6007F9ull, 0x07900000EC0000D8ull, "pmxvf32ger", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4 } },
	{ 0xFFFFFF00FC6007F9ull, 0x07900000EC0006D0ull, "pmxvf32gernn", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4 } },
	{ 0xFFFFFF00FC6007F9ull, 0x07900000EC0002D0ull, "pmxvf32gernp", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4 } },
	{ 0xFFFFFF00FC6007F9ull, 0x07900000EC0004D0ull, "pmxvf32gerpn", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4 } },
	{ 0xFFFFFF00FC6007F9ull, 0x07900000EC0000D0ull, "pmxvf32gerpp", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000198ull, "pmxvbf16ger2", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000790ull, "pmxvbf16ger2nn", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000390ull, "pmxvbf16ger2np", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000590ull, "pmxvbf16ger2pn", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000190ull, "pmxvbf16ger2pp", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000098ull, "pmxvf16ger2", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000690ull, "pmxvf16ger2nn", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000290ull, "pmxvf16ger2np", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000490ull, "pmxvf16ger2pn", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000090ull, "pmxvf16ger2pp", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000258ull, "pmxvi16ger2", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000358ull, "pmxvi16ger2pp", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000158ull, "pmxvi16ger2s", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF3F00FC6007F9ull, 0x07900000EC000150ull, "pmxvi16ger2spp", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_46w2 } },
	{ 0xFFFF0F00FC6007F9ull, 0x07900000EC000018ull, "pmxvi8ger4", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_44w4 } },
	{ 0xFFFF0F00FC6007F9ull, 0x07900000EC000010ull, "pmxvi8ger4pp", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_44w4 } },
	{ 0xFFFF0F00FC6007F9ull, 0x07900000EC000318ull, "pmxvi8ger4spp", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_44w4 } },
	{ 0xFFFF0000FC6007F9ull, 0x07900000EC000118ull, "pmxvi4ger8", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_40w8 } },
	{ 0xFFFF0000FC6007F9ull, 0x07900000EC000110ull, "pmxvi4ger8pp", { acc_23w3, vsr_16w5_2w1, vsr_11w5_1w1, imm_36w4, imm_32w4, imm_40w8 } },
	{ 0xFFEC0000FC000000ull, 0x04000000F0000000ull, "pstq", { gpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000F4000000ull, "pstd", { gpr_21w5, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
	{ 0xFFEC0000FC000000ull, 0x04000000F8000000ull, "pstxvp", { vsp_22w4_21w1, sdisp_0w16_32w18, ra0_16w5, imm_52w1 } },
};

const int32_t ppc::prefixed_form_count = sizeof ( prefixed_forms ) / sizeof ( prefixed_forms [ 0 ] );

bool ppc::prefixed ( uint32_t prefix, uint32_t suffix, instruction& out ) {

	out.prefix = prefix;
	out.code = suffix;
	out.length = 8;

	if ( prefix == 0x07000000u ) {

		uint32_t opcode = suffix >> 26;

		if ( opcode == 16 || opcode == 18 || opcode == 19 || opcode == 1 )
			return false;

		set_name ( out, "pnop" );

		return true;

	}

	uint64_t code = ( static_cast < uint64_t > ( prefix ) << 32 ) | suffix;
	bool storage = ( ( prefix >> 24 ) & 1 ) == 0;
	bool relative = storage && ( ( prefix >> 20 ) & 1 ) != 0;

	if ( relative && ( ( suffix >> 16 ) & 31 ) )
		return false;

	if ( !match_table ( prefixed_forms, prefixed_form_count, code, out ) )
		return false;

	out.relative = relative;

	return true;

}
