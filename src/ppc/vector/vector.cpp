#include "ppc/vector/vector.h"

const ppc::entry ppc::vector_a_entries [ ] = {
	{ 32, "vmhaddshs", "vwxy", 0 },
	{ 33, "vmhraddshs", "vwxy", 0 },
	{ 34, "vmladduhm", "vwxy", 0 },
	{ 36, "vmsumubm", "vwxy", 0 },
	{ 37, "vmsummbm", "vwxy", 0 },
	{ 38, "vmsumuhm", "vwxy", 0 },
	{ 39, "vmsumuhs", "vwxy", 0 },
	{ 40, "vmsumshm", "vwxy", 0 },
	{ 41, "vmsumshs", "vwxy", 0 },
	{ 42, "vsel", "vwxy", 0 },
	{ 43, "vperm", "vwxy", 0 },
	{ 45, "vpermxor", "vwxy", 0 },
	{ 46, "vmaddfp", "vwyx", 0 },
	{ 47, "vnmsubfp", "vwyx", 0 },
	{ 48, "maddhd", "dabc", 0 },
	{ 49, "maddhdu", "dabc", 0 },
	{ 51, "maddld", "dabc", 0 },
	{ 59, "vpermr", "vwxy", 0 },
	{ 60, "vaddeuqm", "vwxy", 0 },
	{ 61, "vaddecuq", "vwxy", 0 },
	{ 62, "vsubeuqm", "vwxy", 0 },
	{ 63, "vsubecuq", "vwxy", 0 },
};

const int32_t ppc::vector_a_count = sizeof ( vector_a_entries ) / sizeof ( vector_a_entries [ 0 ] );

const ppc::entry ppc::vector_x_entries [ ] = {
	{ 0, "vaddubm", "vwx", 0 },
	{ 64, "vadduhm", "vwx", 0 },
	{ 128, "vadduwm", "vwx", 0 },
	{ 192, "vaddudm", "vwx", 0 },
	{ 256, "vadduqm", "vwx", 0 },
	{ 320, "vaddcuq", "vwx", 0 },
	{ 384, "vaddcuw", "vwx", 0 },
	{ 512, "vaddubs", "vwx", 0 },
	{ 576, "vadduhs", "vwx", 0 },
	{ 640, "vadduws", "vwx", 0 },
	{ 768, "vaddsbs", "vwx", 0 },
	{ 832, "vaddshs", "vwx", 0 },
	{ 896, "vaddsws", "vwx", 0 },
	{ 1024, "vsububm", "vwx", 0 },
	{ 1088, "vsubuhm", "vwx", 0 },
	{ 1152, "vsubuwm", "vwx", 0 },
	{ 1216, "vsubudm", "vwx", 0 },
	{ 1280, "vsubuqm", "vwx", 0 },
	{ 1344, "vsubcuq", "vwx", 0 },
	{ 1408, "vsubcuw", "vwx", 0 },
	{ 1536, "vsububs", "vwx", 0 },
	{ 1600, "vsubuhs", "vwx", 0 },
	{ 1664, "vsubuws", "vwx", 0 },
	{ 1792, "vsubsbs", "vwx", 0 },
	{ 1856, "vsubshs", "vwx", 0 },
	{ 1920, "vsubsws", "vwx", 0 },
	{ 2, "vmaxub", "vwx", 0 },
	{ 66, "vmaxuh", "vwx", 0 },
	{ 130, "vmaxuw", "vwx", 0 },
	{ 194, "vmaxud", "vwx", 0 },
	{ 258, "vmaxsb", "vwx", 0 },
	{ 322, "vmaxsh", "vwx", 0 },
	{ 386, "vmaxsw", "vwx", 0 },
	{ 450, "vmaxsd", "vwx", 0 },
	{ 514, "vminub", "vwx", 0 },
	{ 578, "vminuh", "vwx", 0 },
	{ 642, "vminuw", "vwx", 0 },
	{ 706, "vminud", "vwx", 0 },
	{ 770, "vminsb", "vwx", 0 },
	{ 834, "vminsh", "vwx", 0 },
	{ 898, "vminsw", "vwx", 0 },
	{ 962, "vminsd", "vwx", 0 },
	{ 1026, "vavgub", "vwx", 0 },
	{ 1090, "vavguh", "vwx", 0 },
	{ 1154, "vavguw", "vwx", 0 },
	{ 1282, "vavgsb", "vwx", 0 },
	{ 1346, "vavgsh", "vwx", 0 },
	{ 1410, "vavgsw", "vwx", 0 },
	{ 4, "vrlb", "vwx", 0 },
	{ 68, "vrlh", "vwx", 0 },
	{ 132, "vrlw", "vwx", 0 },
	{ 196, "vrld", "vwx", 0 },
	{ 260, "vslb", "vwx", 0 },
	{ 324, "vslh", "vwx", 0 },
	{ 388, "vslw", "vwx", 0 },
	{ 452, "vsl", "vwx", 0 },
	{ 516, "vsrb", "vwx", 0 },
	{ 580, "vsrh", "vwx", 0 },
	{ 644, "vsrw", "vwx", 0 },
	{ 708, "vsr", "vwx", 0 },
	{ 772, "vsrab", "vwx", 0 },
	{ 836, "vsrah", "vwx", 0 },
	{ 900, "vsraw", "vwx", 0 },
	{ 964, "vsrad", "vwx", 0 },
	{ 1476, "vsld", "vwx", 0 },
	{ 1732, "vsrd", "vwx", 0 },
	{ 1028, "vand", "vwx", 0 },
	{ 1092, "vandc", "vwx", 0 },
	{ 1156, "vor", "vwx", 0 },
	{ 1220, "vxor", "vwx", 0 },
	{ 1284, "vnor", "vwx", 0 },
	{ 1348, "vorc", "vwx", 0 },
	{ 1412, "vnand", "vwx", 0 },
	{ 1668, "veqv", "vwx", 0 },
	{ 8, "vmuloub", "vwx", 0 },
	{ 72, "vmulouh", "vwx", 0 },
	{ 136, "vmulouw", "vwx", 0 },
	{ 137, "vmuluwm", "vwx", 0 },
	{ 264, "vmulosb", "vwx", 0 },
	{ 328, "vmulosh", "vwx", 0 },
	{ 392, "vmulosw", "vwx", 0 },
	{ 520, "vmuleub", "vwx", 0 },
	{ 584, "vmuleuh", "vwx", 0 },
	{ 648, "vmuleuw", "vwx", 0 },
	{ 776, "vmulesb", "vwx", 0 },
	{ 840, "vmulesh", "vwx", 0 },
	{ 904, "vmulesw", "vwx", 0 },
	{ 12, "vmrghb", "vwx", 0 },
	{ 76, "vmrghh", "vwx", 0 },
	{ 140, "vmrghw", "vwx", 0 },
	{ 268, "vmrglb", "vwx", 0 },
	{ 332, "vmrglh", "vwx", 0 },
	{ 396, "vmrglw", "vwx", 0 },
	{ 1676, "vmrgow", "vwx", 0 },
	{ 1932, "vmrgew", "vwx", 0 },
	{ 780, "vspltisb", "vn", zero_b },
	{ 844, "vspltish", "vn", zero_b },
	{ 908, "vspltisw", "vn", zero_b },
	{ 14, "vpkuhum", "vwx", 0 },
	{ 78, "vpkuwum", "vwx", 0 },
	{ 142, "vpkuhus", "vwx", 0 },
	{ 206, "vpkuwus", "vwx", 0 },
	{ 270, "vpkshus", "vwx", 0 },
	{ 334, "vpkswus", "vwx", 0 },
	{ 398, "vpkshss", "vwx", 0 },
	{ 462, "vpkswss", "vwx", 0 },
	{ 782, "vpkpx", "vwx", 0 },
	{ 1102, "vpkudum", "vwx", 0 },
	{ 1230, "vpkudus", "vwx", 0 },
	{ 1358, "vpksdus", "vwx", 0 },
	{ 1486, "vpksdss", "vwx", 0 },
	{ 526, "vupkhsb", "vx", zero_a },
	{ 590, "vupkhsh", "vx", zero_a },
	{ 654, "vupklsb", "vx", zero_a },
	{ 718, "vupklsh", "vx", zero_a },
	{ 846, "vupkhpx", "vx", zero_a },
	{ 974, "vupklpx", "vx", zero_a },
	{ 1614, "vupkhsw", "vx", zero_a },
	{ 1742, "vupklsw", "vx", zero_a },
	{ 1036, "vslo", "vwx", 0 },
	{ 1100, "vsro", "vwx", 0 },
	{ 10, "vaddfp", "vwx", 0 },
	{ 74, "vsubfp", "vwx", 0 },
	{ 1034, "vmaxfp", "vwx", 0 },
	{ 1098, "vminfp", "vwx", 0 },
	{ 266, "vrefp", "vx", zero_a },
	{ 330, "vrsqrtefp", "vx", zero_a },
	{ 394, "vexptefp", "vx", zero_a },
	{ 458, "vlogefp", "vx", zero_a },
	{ 522, "vrfin", "vx", zero_a },
	{ 586, "vrfiz", "vx", zero_a },
	{ 650, "vrfip", "vx", zero_a },
	{ 714, "vrfim", "vx", zero_a },
	{ 778, "vcfux", "vxu", 0 },
	{ 842, "vcfsx", "vxu", 0 },
	{ 906, "vctuxs", "vxu", 0 },
	{ 970, "vctsxs", "vxu", 0 },
	{ 1544, "vsum4ubs", "vwx", 0 },
	{ 1608, "vsum4shs", "vwx", 0 },
	{ 1672, "vsum2sws", "vwx", 0 },
	{ 1800, "vsum4sbs", "vwx", 0 },
	{ 1928, "vsumsws", "vwx", 0 },
	{ 1540, "mfvscr", "v", zero_a | zero_b },
	{ 1604, "mtvscr", "x", zero_a | zero_d },
	{ 1794, "vclzb", "vx", zero_a },
	{ 1858, "vclzh", "vx", zero_a },
	{ 1922, "vclzw", "vx", zero_a },
	{ 1986, "vclzd", "vx", zero_a },
	{ 1795, "vpopcntb", "vx", zero_a },
	{ 1859, "vpopcnth", "vx", zero_a },
	{ 1923, "vpopcntw", "vx", zero_a },
	{ 1987, "vpopcntd", "vx", zero_a },
	{ 1292, "vgbbd", "vx", zero_a },
	{ 1356, "vbpermq", "vwx", 0 },
	{ 1288, "vcipher", "vwx", 0 },
	{ 1289, "vcipherlast", "vwx", 0 },
	{ 1352, "vncipher", "vwx", 0 },
	{ 1353, "vncipherlast", "vwx", 0 },
	{ 1480, "vsbox", "vw", zero_b },
	{ 1032, "vpmsumb", "vwx", 0 },
	{ 1096, "vpmsumh", "vwx", 0 },
	{ 1160, "vpmsumw", "vwx", 0 },
	{ 1224, "vpmsumd", "vwx", 0 },
};

const int32_t ppc::vector_x_count = sizeof ( vector_x_entries ) / sizeof ( vector_x_entries [ 0 ] );

const ppc::entry ppc::vector_compare_entries [ ] = {
	{ 6, "vcmpequb", "vwx", 0 },
	{ 70, "vcmpequh", "vwx", 0 },
	{ 134, "vcmpequw", "vwx", 0 },
	{ 199, "vcmpequd", "vwx", 0 },
	{ 198, "vcmpeqfp", "vwx", 0 },
	{ 454, "vcmpgefp", "vwx", 0 },
	{ 518, "vcmpgtub", "vwx", 0 },
	{ 582, "vcmpgtuh", "vwx", 0 },
	{ 646, "vcmpgtuw", "vwx", 0 },
	{ 711, "vcmpgtud", "vwx", 0 },
	{ 710, "vcmpgtfp", "vwx", 0 },
	{ 774, "vcmpgtsb", "vwx", 0 },
	{ 838, "vcmpgtsh", "vwx", 0 },
	{ 902, "vcmpgtsw", "vwx", 0 },
	{ 967, "vcmpgtsd", "vwx", 0 },
	{ 966, "vcmpbfp", "vwx", 0 },
	{ 7, "vcmpneb", "vwx", 0 },
	{ 71, "vcmpneh", "vwx", 0 },
	{ 135, "vcmpnew", "vwx", 0 },
	{ 263, "vcmpnezb", "vwx", 0 },
	{ 327, "vcmpnezh", "vwx", 0 },
	{ 391, "vcmpnezw", "vwx", 0 },
};

const int32_t ppc::vector_compare_count = sizeof ( vector_compare_entries ) / sizeof ( vector_compare_entries [ 0 ] );

const ppc::entry ppc::vector_memory_entries [ ] = {
	{ 6, "lvsl", "vzb", 0 },
	{ 7, "lvebx", "vzb", 0 },
	{ 38, "lvsr", "vzb", 0 },
	{ 39, "lvehx", "vzb", 0 },
	{ 71, "lvewx", "vzb", 0 },
	{ 103, "lvx", "vzb", 0 },
	{ 359, "lvxl", "vzb", 0 },
	{ 135, "stvebx", "vzb", 0 },
	{ 167, "stvehx", "vzb", 0 },
	{ 199, "stvewx", "vzb", 0 },
	{ 231, "stvx", "vzb", 0 },
	{ 487, "stvxl", "vzb", 0 },
	{ 12, "lxsiwzx", "Tzb", low_free },
	{ 76, "lxsiwax", "Tzb", low_free },
	{ 268, "lxvx", "Tzb", low_free },
	{ 269, "lxvl", "Tzb", low_free },
	{ 301, "lxvll", "Tzb", low_free },
	{ 332, "lxvdsx", "Tzb", low_free },
	{ 524, "lxsspx", "Tzb", low_free },
	{ 588, "lxsdx", "Tzb", low_free },
	{ 780, "lxvw4x", "Tzb", low_free },
	{ 781, "lxsibzx", "Tzb", low_free },
	{ 812, "lxvh8x", "Tzb", low_free },
	{ 813, "lxsihzx", "Tzb", low_free },
	{ 844, "lxvd2x", "Tzb", low_free },
	{ 876, "lxvb16x", "Tzb", low_free },
	{ 140, "stxsiwx", "Tzb", low_free },
	{ 396, "stxvx", "Tzb", low_free },
	{ 397, "stxvl", "Tzb", low_free },
	{ 429, "stxvll", "Tzb", low_free },
	{ 652, "stxsspx", "Tzb", low_free },
	{ 716, "stxsdx", "Tzb", low_free },
	{ 908, "stxvw4x", "Tzb", low_free },
	{ 909, "stxsibx", "Tzb", low_free },
	{ 940, "stxvh8x", "Tzb", low_free },
	{ 941, "stxsihx", "Tzb", low_free },
	{ 972, "stxvd2x", "Tzb", low_free },
	{ 1004, "stxvb16x", "Tzb", low_free },
	{ 51, "mfvsrd", "aT", low_free | zero_b },
	{ 115, "mfvsrwz", "aT", low_free | zero_b },
	{ 179, "mtvsrd", "Ta", low_free | zero_b },
	{ 211, "mtvsrwa", "Ta", low_free | zero_b },
	{ 243, "mtvsrwz", "Ta", low_free | zero_b },
	{ 307, "mfvsrld", "aT", low_free | zero_b },
	{ 403, "mtvsrws", "Ta", low_free | zero_b },
	{ 435, "mtvsrdd", "Tzb", low_free },
};

const int32_t ppc::vector_memory_count = sizeof ( vector_memory_entries ) / sizeof ( vector_memory_entries [ 0 ] );

const ppc::entry ppc::vsx_three_entries [ ] = {
	{ 0, "xsaddsp", "TUW", 0 },
	{ 8, "xssubsp", "TUW", 0 },
	{ 16, "xsmulsp", "TUW", 0 },
	{ 24, "xsdivsp", "TUW", 0 },
	{ 32, "xsadddp", "TUW", 0 },
	{ 40, "xssubdp", "TUW", 0 },
	{ 48, "xsmuldp", "TUW", 0 },
	{ 56, "xsdivdp", "TUW", 0 },
	{ 1, "xsmaddasp", "TUW", 0 },
	{ 9, "xsmaddmsp", "TUW", 0 },
	{ 17, "xsmsubasp", "TUW", 0 },
	{ 25, "xsmsubmsp", "TUW", 0 },
	{ 33, "xsmaddadp", "TUW", 0 },
	{ 41, "xsmaddmdp", "TUW", 0 },
	{ 49, "xsmsubadp", "TUW", 0 },
	{ 57, "xsmsubmdp", "TUW", 0 },
	{ 64, "xvaddsp", "TUW", 0 },
	{ 72, "xvsubsp", "TUW", 0 },
	{ 80, "xvmulsp", "TUW", 0 },
	{ 88, "xvdivsp", "TUW", 0 },
	{ 96, "xvadddp", "TUW", 0 },
	{ 104, "xvsubdp", "TUW", 0 },
	{ 112, "xvmuldp", "TUW", 0 },
	{ 120, "xvdivdp", "TUW", 0 },
	{ 65, "xvmaddasp", "TUW", 0 },
	{ 73, "xvmaddmsp", "TUW", 0 },
	{ 81, "xvmsubasp", "TUW", 0 },
	{ 89, "xvmsubmsp", "TUW", 0 },
	{ 97, "xvmaddadp", "TUW", 0 },
	{ 105, "xvmaddmdp", "TUW", 0 },
	{ 113, "xvmsubadp", "TUW", 0 },
	{ 121, "xvmsubmdp", "TUW", 0 },
	{ 129, "xsnmaddasp", "TUW", 0 },
	{ 137, "xsnmaddmsp", "TUW", 0 },
	{ 145, "xsnmsubasp", "TUW", 0 },
	{ 153, "xsnmsubmsp", "TUW", 0 },
	{ 161, "xsnmaddadp", "TUW", 0 },
	{ 169, "xsnmaddmdp", "TUW", 0 },
	{ 177, "xsnmsubadp", "TUW", 0 },
	{ 185, "xsnmsubmdp", "TUW", 0 },
	{ 193, "xvnmaddasp", "TUW", 0 },
	{ 201, "xvnmaddmsp", "TUW", 0 },
	{ 209, "xvnmsubasp", "TUW", 0 },
	{ 217, "xvnmsubmsp", "TUW", 0 },
	{ 225, "xvnmaddadp", "TUW", 0 },
	{ 233, "xvnmaddmdp", "TUW", 0 },
	{ 241, "xvnmsubadp", "TUW", 0 },
	{ 249, "xvnmsubmdp", "TUW", 0 },
	{ 160, "xsmaxdp", "TUW", 0 },
	{ 168, "xsmindp", "TUW", 0 },
	{ 176, "xscpsgndp", "TUW", 0 },
	{ 192, "xvmaxsp", "TUW", 0 },
	{ 200, "xvminsp", "TUW", 0 },
	{ 208, "xvcpsgnsp", "TUW", 0 },
	{ 224, "xvmaxdp", "TUW", 0 },
	{ 232, "xvmindp", "TUW", 0 },
	{ 240, "xvcpsgndp", "TUW", 0 },
	{ 128, "xsmaxcdp", "TUW", 0 },
	{ 136, "xsmincdp", "TUW", 0 },
	{ 144, "xsmaxjdp", "TUW", 0 },
	{ 152, "xsminjdp", "TUW", 0 },
	{ 3, "xscmpeqdp", "TUW", 0 },
	{ 11, "xscmpgtdp", "TUW", 0 },
	{ 19, "xscmpgedp", "TUW", 0 },
	{ 130, "xxland", "TUW", 0 },
	{ 138, "xxlandc", "TUW", 0 },
	{ 146, "xxlor", "TUW", 0 },
	{ 154, "xxlxor", "TUW", 0 },
	{ 162, "xxlnor", "TUW", 0 },
	{ 170, "xxlorc", "TUW", 0 },
	{ 178, "xxlnand", "TUW", 0 },
	{ 186, "xxleqv", "TUW", 0 },
	{ 18, "xxmrghw", "TUW", 0 },
	{ 50, "xxmrglw", "TUW", 0 },
	{ 35, "xscmpudp", "kUW", 0 },
	{ 43, "xscmpodp", "kUW", 0 },
	{ 61, "xstdivdp", "kUW", 0 },
	{ 93, "xvtdivsp", "kUW", 0 },
	{ 125, "xvtdivdp", "kUW", 0 },
};

const int32_t ppc::vsx_three_count = sizeof ( vsx_three_entries ) / sizeof ( vsx_three_entries [ 0 ] );

const ppc::entry ppc::vsx_two_entries [ ] = {
	{ 72, "xscvdpuxws", "TW", zero_a },
	{ 73, "xsrdpi", "TW", zero_a },
	{ 74, "xsrsqrtedp", "TW", zero_a },
	{ 75, "xssqrtdp", "TW", zero_a },
	{ 88, "xscvdpsxws", "TW", zero_a },
	{ 89, "xsrdpiz", "TW", zero_a },
	{ 90, "xsredp", "TW", zero_a },
	{ 105, "xsrdpip", "TW", zero_a },
	{ 106, "xstsqrtdp", "kW", zero_a },
	{ 107, "xsrdpic", "TW", zero_a },
	{ 121, "xsrdpim", "TW", zero_a },
	{ 137, "xvrspi", "TW", zero_a },
	{ 139, "xvsqrtsp", "TW", zero_a },
	{ 152, "xvcvspsxws", "TW", zero_a },
	{ 184, "xvcvsxwsp", "TW", zero_a },
	{ 201, "xvrdpi", "TW", zero_a },
	{ 203, "xvsqrtdp", "TW", zero_a },
	{ 216, "xvcvdpsxws", "TW", zero_a },
	{ 248, "xvcvsxwdp", "TW", zero_a },
	{ 265, "xscvdpsp", "TW", zero_a },
	{ 267, "xscvdpspn", "TW", zero_a },
	{ 328, "xscvdpuxds", "TW", zero_a },
	{ 329, "xscvspdp", "TW", zero_a },
	{ 331, "xscvspdpn", "TW", zero_a },
	{ 344, "xscvdpsxds", "TW", zero_a },
	{ 345, "xsabsdp", "TW", zero_a },
	{ 360, "xscvuxddp", "TW", zero_a },
	{ 361, "xsnabsdp", "TW", zero_a },
	{ 376, "xscvsxddp", "TW", zero_a },
	{ 377, "xsnegdp", "TW", zero_a },
	{ 393, "xvcvdpsp", "TW", zero_a },
	{ 409, "xvabssp", "TW", zero_a },
	{ 441, "xvnegsp", "TW", zero_a },
	{ 457, "xvcvspdp", "TW", zero_a },
	{ 473, "xvabsdp", "TW", zero_a },
	{ 488, "xvcvuxddp", "TW", zero_a },
	{ 504, "xvcvsxddp", "TW", zero_a },
	{ 505, "xvnegdp", "TW", zero_a },
};

const int32_t ppc::vsx_two_count = sizeof ( vsx_two_entries ) / sizeof ( vsx_two_entries [ 0 ] );

bool ppc::vector ( uint32_t code, instruction& out ) {

	uint32_t low = code & 0x3F;

	if ( low >= 32 ) {

		if ( low == 44 ) {

			if ( bits ( code, 10, 1 ) )
				return false;

			set_name ( out, "vsldoi" );
			add_shape ( out, code, "vwx" );
			add_imm ( out, bits ( code, 6, 4 ) );

			return true;

		}

		return apply_fields ( out, code, find ( vector_a_entries, vector_a_count, low ) );

	}

	if ( low == 6 || low == 7 ) {

		if ( !apply_fields ( out, code, find ( vector_compare_entries, vector_compare_count, code & 0x3FF ) ) )
			return false;

		if ( bits ( code, 10, 1 ) )
			append_name ( out, "." );

		return true;

	}

	uint32_t xo = code & 0x7FF;

	if ( xo == 524 || xo == 588 || xo == 652 ) {

		int32_t width = xo == 524 ? 4 : ( xo == 588 ? 3 : 2 );

		if ( bits ( code, 16 + width, 5 - width ) )
			return false;

		set_name ( out, xo == 524 ? "vspltb" : ( xo == 588 ? "vsplth" : "vspltw" ) );
		add_shape ( out, code, "vx" );
		add_imm ( out, bits ( code, 16, width ) );

		return true;

	}

	if ( xo == 1666 || xo == 1730 ) {

		set_name ( out, xo == 1666 ? "vshasigmaw" : "vshasigmad" );
		add_shape ( out, code, "vw" );
		add_imm ( out, bits ( code, 15, 1 ) );
		add_imm ( out, bits ( code, 11, 4 ) );

		return true;

	}

	return apply_fields ( out, code, find ( vector_x_entries, vector_x_count, xo ) );

}

bool ppc::vector_memory ( uint32_t code, instruction& out, bool& handled ) {

	const entry* item = find ( vector_memory_entries, vector_memory_count, bits ( code, 1, 10 ) );

	handled = item != nullptr;

	return item && apply_entry ( out, code, item );

}

bool ppc::vsx_permute ( uint32_t code, instruction& out ) {

	uint32_t value = bits ( code, 8, 2 );
	uint32_t a = ( bits ( code, 2, 1 ) << 5 ) | bits ( code, 16, 5 );
	uint32_t b = ( bits ( code, 1, 1 ) << 5 ) | bits ( code, 11, 5 );

	if ( bits ( code, 3, 5 ) == 2 ) {

		set_name ( out, "xxsldwi" );
		add_shape ( out, code, "TUW" );
		add_imm ( out, value );

		return true;

	}

	if ( a == b && value == 2 ) {

		set_name ( out, "xxswapd" );
		add_shape ( out, code, "TU" );

	} else if ( a == b && ( value == 0 || value == 3 ) ) {

		set_name ( out, "xxspltd" );
		add_shape ( out, code, "TU" );
		add_imm ( out, value ? 1 : 0 );

	} else if ( value == 0 || value == 3 ) {

		set_name ( out, value ? "xxmrgld" : "xxmrghd" );
		add_shape ( out, code, "TUW" );

	} else {

		set_name ( out, "xxpermdi" );
		add_shape ( out, code, "TUW" );
		add_imm ( out, value );

	}

	return true;

}

bool ppc::vsx_compare ( uint32_t code, instruction& out ) {

	switch ( bits ( code, 3, 7 ) ) {

		case 67:
			set_name ( out, "xvcmpeqsp" );
			break;

		case 75:
			set_name ( out, "xvcmpgtsp" );
			break;

		case 83:
			set_name ( out, "xvcmpgesp" );
			break;

		case 99:
			set_name ( out, "xvcmpeqdp" );
			break;

		case 107:
			set_name ( out, "xvcmpgtdp" );
			break;

		case 115:
			set_name ( out, "xvcmpgedp" );
			break;

		default:
			return false;

	}

	if ( bits ( code, 10, 1 ) )
		append_name ( out, "." );

	add_shape ( out, code, "TUW" );

	return true;

}

bool ppc::vsx ( uint32_t code, instruction& out ) {

	if ( bits ( code, 4, 2 ) == 3 ) {

		set_name ( out, "xxsel" );
		add_shape ( out, code, "TUWY" );

		return true;

	}

	if ( !bits ( code, 10, 1 ) && ( bits ( code, 3, 5 ) == 2 || bits ( code, 3, 5 ) == 10 ) )
		return vsx_permute ( code, out );

	const entry* item = find ( vsx_three_entries, vsx_three_count, bits ( code, 3, 8 ) );

	if ( item ) {

		if ( item->shape [ 0 ] == 'k' && ( bits ( code, 21, 2 ) || ( code & 1 ) ) )
			return false;

		return apply_fields ( out, code, item );

	}

	if ( vsx_compare ( code, out ) )
		return true;

	uint32_t xo = bits ( code, 2, 9 );

	if ( xo == 164 ) {

		if ( bits ( code, 18, 3 ) )
			return false;

		set_name ( out, "xxspltw" );
		add_shape ( out, code, "TW" );
		add_imm ( out, bits ( code, 16, 2 ) );

		return true;

	}

	item = find ( vsx_two_entries, vsx_two_count, xo );

	if ( item ) {

		if ( item->shape [ 0 ] == 'k' && ( bits ( code, 21, 2 ) || ( code & 1 ) ) )
			return false;

		return apply_fields ( out, code, item );

	}

	if ( bits ( code, 1, 10 ) == 360 && !bits ( code, 19, 2 ) ) {

		set_name ( out, "xxspltib" );
		add_shape ( out, code, "T" );
		add_imm ( out, bits ( code, 11, 8 ) );

		return true;

	}

	return false;

}
