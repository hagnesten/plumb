#include "arm64/tests/tests.h"
#include "arm64/decoder/decoder.h"
#include "arm64/printer/printer.h"
#include "base/strings/strings.h"

const arm64::text_case arm64::text_cases [ ] = {
	{ 0x10000800, L"adr x0, loc_400100" },
	{ 0x90000001, L"adrp x1, loc_400000" },
	{ 0x91004020, L"add x0, x1, #0x10" },
	{ 0x910083FF, L"add sp, sp, #0x20" },
	{ 0xD10103FF, L"sub sp, sp, #0x40" },
	{ 0x31000462, L"adds w2, w3, #1" },
	{ 0xF1448CA4, L"subs x4, x5, #0x123,lsl#12" },
	{ 0xF100401F, L"cmp x0, #0x10" },
	{ 0x3100143F, L"cmn w1, #5" },
	{ 0x910003FD, L"mov x29, sp" },
	{ 0x9100003F, L"mov sp, x1" },
	{ 0x92401C20, L"and x0, x1, #0xff" },
	{ 0x3204CC62, L"orr w2, w3, #0xf0f0f0f0" },
	{ 0xD200F0A4, L"eor x4, x5, #0x5555555555555555" },
	{ 0x720000E6, L"ands w6, w7, #1" },
	{ 0xF27D001F, L"tst x0, #8" },
	{ 0x32009FE0, L"mov w0, #0xff00ff" },
	{ 0xD2824680, L"mov x0, #0x1234" },
	{ 0xD2AACF01, L"mov x1, #0x56780000" },
	{ 0x12800002, L"mov w2, #-1" },
	{ 0x92800203, L"mov x3, #-0x11" },
	{ 0xF2D7DDE4, L"movk x4, #0xbeef,lsl#32" },
	{ 0x72800025, L"movk w5, #1" },
	{ 0xD2A00006, L"movz x6, #0,lsl#16" },
	{ 0x9343FC20, L"asr x0, x1, #3" },
	{ 0x13077C62, L"asr w2, w3, #7" },
	{ 0xD37CECA4, L"lsl x4, x5, #4" },
	{ 0x53097CE6, L"lsr w6, w7, #9" },
	{ 0x937E2420, L"sbfiz x0, x1, #2, #0xa" },
	{ 0x13042C62, L"sbfx w2, w3, #4, #8" },
	{ 0xD37D10A4, L"ubfiz x4, x5, #3, #5" },
	{ 0xD3485CE6, L"ubfx x6, x7, #8, #0x10" },
	{ 0x93401C20, L"sxtb x0, w1" },
	{ 0x13003C62, L"sxth w2, w3" },
	{ 0x93407CA4, L"sxtw x4, w5" },
	{ 0x53001CE6, L"uxtb w6, w7" },
	{ 0x53003D28, L"uxth w8, w9" },
	{ 0xB3780C20, L"bfi x0, x1, #8, #4" },
	{ 0x33021C62, L"bfxil w2, w3, #2, #6" },
	{ 0xB3701FE4, L"bfc x4, #0x10, #8" },
	{ 0x93C23020, L"extr x0, x1, x2, #0xc" },
	{ 0x13841483, L"ror w3, w4, #5" },
	{ 0x14000020, L"b loc_400128" },
	{ 0x97FFFFF0, L"bl loc_40006C" },
	{ 0x54000100, L"b.eq loc_4000D0" },
	{ 0x54FFFF81, L"b.ne loc_4000A4" },
	{ 0x54000042, L"b.hs loc_4000C0" },
	{ 0x5400200B, L"b.lt loc_4004BC" },
	{ 0x34000180, L"cbz w0, loc_4000F0" },
	{ 0xB5FFFFC1, L"cbnz x1, loc_4000BC" },
	{ 0x36180082, L"tbz w2, #3, loc_4000D8" },
	{ 0xB7F80103, L"tbnz x3, #0x3f, loc_4000EC" },
	{ 0xD61F0200, L"br x16" },
	{ 0xD63F0100, L"blr x8" },
	{ 0xD65F03C0, L"ret" },
	{ 0xD65F0020, L"ret x1" },
	{ 0xD61F083F, L"braaz x1" },
	{ 0xD73F0843, L"blraa x2, x3" },
	{ 0xD65F0BFF, L"retaa" },
	{ 0xD65F0FFF, L"retab" },
	{ 0xD69F03E0, L"eret" },
	{ 0xD4000001, L"svc #0" },
	{ 0xD4000022, L"hvc #1" },
	{ 0xD4000043, L"smc #2" },
	{ 0xD43E0000, L"brk #0xf000" },
	{ 0xD4407D00, L"hlt #0x3e8" },
	{ 0x00000012, L"udf #0x12" },
	{ 0xD503201F, L"nop" },
	{ 0xD503203F, L"yield" },
	{ 0xD503205F, L"wfe" },
	{ 0xD503207F, L"wfi" },
	{ 0xD503209F, L"sev" },
	{ 0xD50320BF, L"sevl" },
	{ 0xD503233F, L"paciasp" },
	{ 0xD50323BF, L"autiasp" },
	{ 0xD503237F, L"pacibsp" },
	{ 0xD50320FF, L"xpaclri" },
	{ 0xD503241F, L"bti" },
	{ 0xD503245F, L"bti c" },
	{ 0xD503249F, L"bti j" },
	{ 0xD50324DF, L"bti jc" },
	{ 0xD503229F, L"csdb" },
	{ 0xD5032BFF, L"hint #0x5f" },
	{ 0xD5033BBF, L"dmb ish" },
	{ 0xD50339BF, L"dmb ishld" },
	{ 0xD5033F9F, L"dsb sy" },
	{ 0xD5033B9F, L"dsb ish" },
	{ 0xD5033FDF, L"isb" },
	{ 0xD5033F5F, L"clrex" },
	{ 0xD53BD040, L"mrs x0, tpidr_el0" },
	{ 0xD51BD041, L"msr tpidr_el0, x1" },
	{ 0xD53B4202, L"mrs x2, nzcv" },
	{ 0xD51B4403, L"msr fpcr, x3" },
	{ 0xD53BE044, L"mrs x4, cntvct_el0" },
	{ 0xD5380005, L"mrs x5, midr_el1" },
	{ 0xD50342DF, L"msr daifset, #2" },
	{ 0xD5034FFF, L"msr daifclr, #0xf" },
	{ 0xD50041BF, L"msr spsel, #1" },
	{ 0xD50B7420, L"dc zva, x0" },
	{ 0xD50B7E21, L"dc civac, x1" },
	{ 0xD50B7522, L"ic ivau, x2" },
	{ 0xD508751F, L"ic iallu" },
	{ 0xD508831F, L"tlbi vmalle1is" },
	{ 0xD5088723, L"tlbi vae1, x3" },
	{ 0xD5087804, L"at s1e1r, x4" },
	{ 0xD50B7F05, L"sys #3, c7, c15, #0, x5" },
	{ 0xF9400020, L"ldr x0, [x1]" },
	{ 0xF9400420, L"ldr x0, [x1,#8]" },
	{ 0xB9407C62, L"ldr w2, [x3,#0x7c]" },
	{ 0x394004A4, L"ldrb w4, [x5,#1]" },
	{ 0x794020E6, L"ldrh w6, [x7,#0x10]" },
	{ 0x39800128, L"ldrsb x8, [x9]" },
	{ 0x79C0056A, L"ldrsh w10, [x11,#2]" },
	{ 0xB98005AC, L"ldrsw x12, [x13,#4]" },
	{ 0xF9000FEE, L"str x14, [sp,#0x18]" },
	{ 0x3900020F, L"strb w15, [x16]" },
	{ 0x79000E51, L"strh w17, [x18,#6]" },
	{ 0xF8410C20, L"ldr x0, [x1,#0x10]!" },
	{ 0xF8408462, L"ldr x2, [x3],#8" },
	{ 0xB81FCCA4, L"str w4, [x5,#-4]!" },
	{ 0xF81F07E6, L"str x6, [sp],#-0x10" },
	{ 0xF85F8107, L"ldur x7, [x8,#-8]" },
	{ 0xB8003149, L"stur w9, [x10,#3]" },
	{ 0x385FF18B, L"ldurb w11, [x12,#-1]" },
	{ 0xF84009CD, L"ldtr x13, [x14]" },
	{ 0x38002A0F, L"sttrb w15, [x16,#2]" },
	{ 0xF8626820, L"ldr x0, [x1,x2]" },
	{ 0xF8657883, L"ldr x3, [x4,x5,lsl#3]" },
	{ 0xB868D8E6, L"ldr w6, [x7,w8,sxtw#2]" },
	{ 0x386B6949, L"ldrb w9, [x10,x11]" },
	{ 0x782E59AC, L"strh w12, [x13,w14,uxtw#1]" },
	{ 0xF8714A0F, L"ldr x15, [x16,w17,uxtw]" },
	{ 0xF9800000, L"prfm pldl1keep, [x0]" },
	{ 0xF9802033, L"prfm pstl2strm, [x1,#0x40]" },
	{ 0xF89FF044, L"prfum pldl3keep, [x2,#-1]" },
	{ 0xFD400020, L"ldr d0, [x1]" },
	{ 0x3DC00841, L"ldr q1, [x2,#0x20]" },
	{ 0xBD000462, L"str s2, [x3,#4]" },
	{ 0x3D400083, L"ldr b3, [x4]" },
	{ 0x7D0004A4, L"str h4, [x5,#2]" },
	{ 0x3CE778C5, L"ldr q5, [x6,x7,lsl#4]" },
	{ 0x3C9F00E6, L"stur q6, [x7,#-0x10]" },
	{ 0x58000200, L"ldr x0, loc_400278" },
	{ 0x18FFFF01, L"ldr w1, loc_40021C" },
	{ 0x98000802, L"ldrsw x2, loc_400340" },
	{ 0x9C000083, L"ldr q3, loc_400254" },
	{ 0xA9BE7BFD, L"stp x29, x30, [sp,#-0x20]!" },
	{ 0xA8C27BFD, L"ldp x29, x30, [sp],#0x20" },
	{ 0xA90153F3, L"stp x19, x20, [sp,#0x10]" },
	{ 0x29400440, L"ldp w0, w1, [x2]" },
	{ 0x694110A3, L"ldpsw x3, x4, [x5,#8]" },
	{ 0xA8011D06, L"stnp x6, x7, [x8,#0x10]" },
	{ 0xAC400520, L"ldnp q0, q1, [x9]" },
	{ 0x6DBF27E8, L"stp d8, d9, [sp,#-0x10]!" },
	{ 0x2D410400, L"ldp s0, s1, [x0,#8]" },
	{ 0xC85F7C20, L"ldxr x0, [x1]" },
	{ 0x085F7C62, L"ldxrb w2, [x3]" },
	{ 0xC8047CC5, L"stxr w4, x5, [x6]" },
	{ 0x8807FD28, L"stlxr w7, w8, [x9]" },
	{ 0x885FFD6A, L"ldaxr w10, [x11]" },
	{ 0xC8DFFDAC, L"ldar x12, [x13]" },
	{ 0x48DFFDEE, L"ldarh w14, [x15]" },
	{ 0xC89FFE30, L"stlr x16, [x17]" },
	{ 0x089FFE72, L"stlrb w18, [x19]" },
	{ 0xC87F0440, L"ldxp x0, x1, [x2]" },
	{ 0xC82394C4, L"stlxp w3, x4, x5, [x6]" },
	{ 0xC8A07C41, L"cas x0, x1, [x2]" },
	{ 0x88E3FCA4, L"casal w3, w4, [x5]" },
	{ 0x08E67D07, L"casab w6, w7, [x8]" },
	{ 0x48207C82, L"casp x0, x1, x2, x3, [x4]" },
	{ 0xF8200041, L"ldadd x0, x1, [x2]" },
	{ 0xB8E300A4, L"ldaddal w3, w4, [x5]" },
	{ 0x38260107, L"ldaddb w6, w7, [x8]" },
	{ 0xF8E9116A, L"ldclral x9, x10, [x11]" },
	{ 0xB82C31CD, L"ldset w12, w13, [x14]" },
	{ 0xF86F2230, L"ldeorl x15, x16, [x17]" },
	{ 0xB8204041, L"ldsmax w0, w1, [x2]" },
	{ 0xF82370A4, L"ldumin x3, x4, [x5]" },
	{ 0xF8268107, L"swp x6, x7, [x8]" },
	{ 0xB8E9816A, L"swpal w9, w10, [x11]" },
	{ 0xB820003F, L"stadd w0, [x1]" },
	{ 0xF862007F, L"staddl x2, [x3]" },
	{ 0x382410BF, L"stclrb w4, [x5]" },
	{ 0xF8BFC0E6, L"ldapr x6, [x7]" },
	{ 0xF8201420, L"ldraa x0, [x1,#8]" },
	{ 0xF8FFEC62, L"ldrab x2, [x3,#-0x10]!" },
	{ 0x8B020020, L"add x0, x1, x2" },
	{ 0x0B050883, L"add w3, w4, w5,lsl#2" },
	{ 0xCB880CE6, L"sub x6, x7, x8,asr#3" },
	{ 0xAB4B0549, L"adds x9, x10, x11,lsr#1" },
	{ 0x6B0E01AC, L"subs w12, w13, w14" },
	{ 0xEB01001F, L"cmp x0, x1" },
	{ 0x2B03105F, L"cmn w2, w3,lsl#4" },
	{ 0xCB0503E4, L"neg x4, x5" },
	{ 0x6B0703E6, L"negs w6, w7" },
	{ 0x8B2163E0, L"add x0, sp, x1" },
	{ 0x8B244062, L"add x2, x3, w4,uxtw" },
	{ 0x8B256BFF, L"add sp, sp, x5,lsl#2" },
	{ 0xCB28CCE6, L"sub x6, x7, w8,sxtw#3" },
	{ 0xEB2A013F, L"cmp x9, w10,uxtb" },
	{ 0x2B2DA58B, L"adds w11, w12, w13,sxth#1" },
	{ 0x8A020020, L"and x0, x1, x2" },
	{ 0x2A052083, L"orr w3, w4, w5,lsl#8" },
	{ 0xCAC810E6, L"eor x6, x7, x8,ror#4" },
	{ 0x0A2B0149, L"bic w9, w10, w11" },
	{ 0xAA2E01AC, L"orn x12, x13, x14" },
	{ 0x4A710A0F, L"eon w15, w16, w17,lsr#2" },
	{ 0xEA140272, L"ands x18, x19, x20" },
	{ 0x6A3702D5, L"bics w21, w22, w23" },
	{ 0xAA0103E0, L"mov x0, x1" },
	{ 0x2A0303E2, L"mov w2, w3" },
	{ 0xAA2503E4, L"mvn x4, x5" },
	{ 0x6A0700DF, L"tst w6, w7" },
	{ 0xEA090D1F, L"tst x8, x9,lsl#3" },
	{ 0x9A020020, L"adc x0, x1, x2" },
	{ 0x3A050083, L"adcs w3, w4, w5" },
	{ 0xDA0800E6, L"sbc x6, x7, x8" },
	{ 0x7A0B0149, L"sbcs w9, w10, w11" },
	{ 0xDA0D03EC, L"ngc x12, x13" },
	{ 0x9A820020, L"csel x0, x1, x2, eq" },
	{ 0x1A85B083, L"csel w3, w4, w5, lt" },
	{ 0x9A8814E6, L"csinc x6, x7, x8, ne" },
	{ 0x5A8BA149, L"csinv w9, w10, w11, ge" },
	{ 0xDA8E85AC, L"csneg x12, x13, x14, hi" },
	{ 0x1A9F17E0, L"cset w0, eq" },
	{ 0x9A9F27E1, L"cset x1, lo" },
	{ 0xDA9F03E2, L"csetm x2, ne" },
	{ 0x1A84D483, L"cinc w3, w4, gt" },
	{ 0xDA86C0C5, L"cinv x5, x6, le" },
	{ 0x5A885507, L"cneg w7, w8, mi" },
	{ 0xFA411004, L"ccmp x0, x1, #4, ne" },
	{ 0x7A430840, L"ccmp w2, #3, #0, eq" },
	{ 0xBA5FB868, L"ccmn x3, #0x1f, #8, lt" },
	{ 0x9B020C20, L"madd x0, x1, x2, x3" },
	{ 0x1B069CA4, L"msub w4, w5, w6, w7" },
	{ 0x9B0A7D28, L"mul x8, x9, x10" },
	{ 0x1B0DFD8B, L"mneg w11, w12, w13" },
	{ 0x9B220C20, L"smaddl x0, w1, w2, x3" },
	{ 0x9B267CA4, L"smull x4, w5, w6" },
	{ 0x9BA97D07, L"umull x7, w8, w9" },
	{ 0x9BACB56A, L"umsubl x10, w11, w12, x13" },
	{ 0x9B507DEE, L"smulh x14, x15, x16" },
	{ 0x9BD37E51, L"umulh x17, x18, x19" },
	{ 0x9AC20C20, L"sdiv x0, x1, x2" },
	{ 0x1AC50883, L"udiv w3, w4, w5" },
	{ 0x9AC820E6, L"lsl x6, x7, x8" },
	{ 0x1ACB2549, L"lsr w9, w10, w11" },
	{ 0x9ACE29AC, L"asr x12, x13, x14" },
	{ 0x1AD12E0F, L"ror w15, w16, w17" },
	{ 0x1AC24020, L"crc32b w0, w1, w2" },
	{ 0x9AC55C83, L"crc32cx w3, w4, x5" },
	{ 0xDAC01020, L"clz x0, x1" },
	{ 0x5AC01462, L"cls w2, w3" },
	{ 0xDAC000A4, L"rbit x4, x5" },
	{ 0x5AC008E6, L"rev w6, w7" },
	{ 0xDAC00D28, L"rev x8, x9" },
	{ 0xDAC0056A, L"rev16 x10, x11" },
	{ 0xDAC009AC, L"rev32 x12, x13" },
	{ 0xDAC10020, L"pacia x0, x1" },
	{ 0xDAC117E2, L"autib x2, sp" },
	{ 0xDAC123E3, L"paciza x3" },
	{ 0xDAC143E4, L"xpaci x4" },
	{ 0x1E204020, L"fmov s0, s1" },
	{ 0x1E604062, L"fmov d2, d3" },
	{ 0x1E20C0A4, L"fabs s4, s5" },
	{ 0x1E6140E6, L"fneg d6, d7" },
	{ 0x1E21C128, L"fsqrt s8, s9" },
	{ 0x1E22C020, L"fcvt d0, s1" },
	{ 0x1E624062, L"fcvt s2, d3" },
	{ 0x1E23C0A4, L"fcvt h4, s5" },
	{ 0x1E6540E6, L"frintm d6, d7" },
	{ 0x1E25C128, L"frintz s8, s9" },
	{ 0x1E222820, L"fadd s0, s1, s2" },
	{ 0x1E653883, L"fsub d3, d4, d5" },
	{ 0x1E2808E6, L"fmul s6, s7, s8" },
	{ 0x1E6B1949, L"fdiv d9, d10, d11" },
	{ 0x1E2E49AC, L"fmax s12, s13, s14" },
	{ 0x1E717A0F, L"fminnm d15, d16, d17" },
	{ 0x1E348A72, L"fnmul s18, s19, s20" },
	{ 0x1F420C20, L"fmadd d0, d1, d2, d3" },
	{ 0x1F069CA4, L"fmsub s4, s5, s6, s7" },
	{ 0x1F6A2D28, L"fnmadd d8, d9, d10, d11" },
	{ 0x1E212000, L"fcmp s0, s1" },
	{ 0x1E602048, L"fcmp d2, #0.0" },
	{ 0x1E242070, L"fcmpe s3, s4" },
	{ 0x1E611404, L"fccmp d0, d1, #4, ne" },
	{ 0x1E24CC62, L"fcsel s2, s3, s4, gt" },
	{ 0x1E2E1000, L"fmov s0, #1.0" },
	{ 0x1E709001, L"fmov d1, #-2.5" },
	{ 0x1E281002, L"fmov s2, #0.125" },
	{ 0x1E67F003, L"fmov d3, #31.0" },
	{ 0x1E260020, L"fmov w0, s1" },
	{ 0x9E660062, L"fmov x2, d3" },
	{ 0x1E2700A4, L"fmov s4, w5" },
	{ 0x9E6700E6, L"fmov d6, x7" },
	{ 0x9EAE0128, L"fmov x8, v9.d[1]" },
	{ 0x9EAF016A, L"fmov v10.d[1], x11" },
	{ 0x1E380020, L"fcvtzs w0, s1" },
	{ 0x9E780062, L"fcvtzs x2, d3" },
	{ 0x1E7900A4, L"fcvtzu w4, d5" },
	{ 0x9E2000E6, L"fcvtns x6, s7" },
	{ 0x1E700128, L"fcvtms w8, d9" },
	{ 0x9E64016A, L"fcvtas x10, d11" },
	{ 0x1E220020, L"scvtf s0, w1" },
	{ 0x9E620062, L"scvtf d2, x3" },
	{ 0x9E2300A4, L"ucvtf s4, x5" },
	{ 0x1E42C0E6, L"scvtf d6, w7, #0x10" },
	{ 0x1E18E128, L"fcvtzs w8, s9, #8" },
	{ 0x1E7E016A, L"fjcvtzs w10, d11" },
	{ 0x4C407000, L"ld1 {v0.16b}, [x0]" },
	{ 0x4C40A821, L"ld1 {v1.4s, v2.4s}, [x1]" },
	{ 0x4C002C43, L"st1 {v3.2d, v4.2d, v5.2d, v6.2d}, [x2]" },
	{ 0x0CDF7067, L"ld1 {v7.8b}, [x3],#8" },
	{ 0x4C857088, L"st1 {v8.16b}, [x4],x5" },
	{ 0x4C408800, L"ld2 {v0.4s, v1.4s}, [x0]" },
	{ 0x4C9F0424, L"st4 {v4.8h, v5.8h, v6.8h, v7.8h}, [x1],#0x40" },
	{ 0x0D409000, L"ld1 {v0.s}[1], [x0]" },
	{ 0x4D001C21, L"st1 {v1.b}[15], [x1]" },
	{ 0x4DDF8442, L"ld1 {v2.d}[1], [x2],#8" },
	{ 0x4D40C863, L"ld1r {v3.4s}, [x3]" },
	{ 0x0DFFC084, L"ld2r {v4.8b, v5.8b}, [x4],#2" },
	{ 0x4E040C20, L"dup v0.4s, w1" },
	{ 0x4E080C62, L"dup v2.2d, x3" },
	{ 0x4E0E04A4, L"dup v4.8h, v5.h[3]" },
	{ 0x4E0C1CE6, L"mov v6.s[1], w7" },
	{ 0x6E084528, L"mov v8.d[0], v9.d[1]" },
	{ 0x0E073D6A, L"umov w10, v11.b[3]" },
	{ 0x0E143DAC, L"mov w12, v13.s[2]" },
	{ 0x4E183DEE, L"mov x14, v15.d[1]" },
	{ 0x4E062E30, L"smov x16, v17.h[1]" },
	{ 0x4F07E7E0, L"movi v0.16b, #0xff" },
	{ 0x4F002601, L"movi v1.4s, #0x10,lsl#8" },
	{ 0x6F05E542, L"movi v2.2d, #0xff00ff00ff00ff00" },
	{ 0x2F00E463, L"movi d3, #0xffff" },
	{ 0x6F008424, L"mvni v4.8h, #1" },
	{ 0x0F01C405, L"movi v5.2s, #0x20,msl#8" },
	{ 0x4F005426, L"orr v6.4s, #1,lsl#16" },
	{ 0x2F009447, L"bic v7.4h, #2" },
	{ 0x4F03F608, L"fmov v8.4s, #1.0" },
	{ 0x6F07F409, L"fmov v9.2d, #-0.5" },
	{ 0x4EA28420, L"add v0.4s, v1.4s, v2.4s" },
	{ 0x6EE58483, L"sub v3.2d, v4.2d, v5.2d" },
	{ 0x4E689CE6, L"mul v6.8h, v7.8h, v8.8h" },
	{ 0x4E2B1D49, L"and v9.16b, v10.16b, v11.16b" },
	{ 0x0EAE1DAC, L"orr v12.8b, v13.8b, v14.8b" },
	{ 0x6E311E0F, L"eor v15.16b, v16.16b, v17.16b" },
	{ 0x4E741E72, L"bic v18.16b, v19.16b, v20.16b" },
	{ 0x4EB61ED5, L"mov v21.16b, v22.16b" },
	{ 0x2E621C20, L"bsl v0.8b, v1.8b, v2.8b" },
	{ 0x6EA58C83, L"cmeq v3.4s, v4.4s, v5.4s" },
	{ 0x4E6834E6, L"cmgt v6.8h, v7.8h, v8.8h" },
	{ 0x6EEB3549, L"cmhi v9.2d, v10.2d, v11.2d" },
	{ 0x6E2E65AC, L"umax v12.16b, v13.16b, v14.16b" },
	{ 0x4EB1BE0F, L"addp v15.4s, v16.4s, v17.4s" },
	{ 0x4E22D420, L"fadd v0.4s, v1.4s, v2.4s" },
	{ 0x6E65DC83, L"fmul v3.2d, v4.2d, v5.2d" },
	{ 0x0E28CCE6, L"fmla v6.2s, v7.2s, v8.2s" },
	{ 0x6E2BE549, L"fcmge v9.4s, v10.4s, v11.4s" },
	{ 0x6E6EFDAC, L"fdiv v12.2d, v13.2d, v14.2d" },
	{ 0x4E209820, L"cmeq v0.16b, v1.16b, #0" },
	{ 0x4EA0A862, L"cmlt v2.4s, v3.4s, #0" },
	{ 0x4EE0B8A4, L"abs v4.2d, v5.2d" },
	{ 0x6E60B8E6, L"neg v6.8h, v7.8h" },
	{ 0x0E205928, L"cnt v8.8b, v9.8b" },
	{ 0x6E20596A, L"mvn v10.16b, v11.16b" },
	{ 0x4EA009AC, L"rev64 v12.4s, v13.4s" },
	{ 0x0E2129EE, L"xtn v14.8b, v15.8h" },
	{ 0x4E212A30, L"xtn2 v16.16b, v17.8h" },
	{ 0x4EA0FA72, L"fabs v18.4s, v19.4s" },
	{ 0x6EE0FAB4, L"fneg v20.2d, v21.2d" },
	{ 0x6EA1FAF6, L"fsqrt v22.4s, v23.4s" },
	{ 0x4E21DB38, L"scvtf v24.4s, v25.4s" },
	{ 0x4EE1BB7A, L"fcvtzs v26.2d, v27.2d" },
	{ 0x4EA0DBBC, L"fcmeq v28.4s, v29.4s, #0.0" },
	{ 0x6E202820, L"uaddlp v0.8h, v1.16b" },
	{ 0x4E31B820, L"addv b0, v1.16b" },
	{ 0x4EB1B862, L"addv s2, v3.4s" },
	{ 0x6E3038A4, L"uaddlv h4, v5.16b" },
	{ 0x4E70A8E6, L"smaxv h6, v7.8h" },
	{ 0x6E30F928, L"fmaxv s8, v9.4s" },
	{ 0x0E220020, L"saddl v0.8h, v1.8b, v2.8b" },
	{ 0x6E65C083, L"umull2 v3.4s, v4.8h, v5.8h" },
	{ 0x0EA810E6, L"saddw v6.2d, v7.2d, v8.2s" },
	{ 0x0EEBE149, L"pmull v9.1q, v10.1d, v11.1d" },
	{ 0x0E2E41AC, L"addhn v12.8b, v13.8h, v14.8h" },
	{ 0x4E823820, L"zip1 v0.4s, v1.4s, v2.4s" },
	{ 0x4E055883, L"uzp2 v3.16b, v4.16b, v5.16b" },
	{ 0x4E4828E6, L"trn1 v6.8h, v7.8h, v8.8h" },
	{ 0x6E0B4149, L"ext v9.16b, v10.16b, v11.16b, #8" },
	{ 0x4E0E01AC, L"tbl v12.16b, {v13.16b}, v14.16b" },
	{ 0x0E12320F, L"tbx v15.8b, {v16.16b, v17.16b}, v18.8b" },
	{ 0x4F235420, L"shl v0.4s, v1.4s, #3" },
	{ 0x4F410462, L"sshr v2.2d, v3.2d, #0x3f" },
	{ 0x6F1F04A4, L"ushr v4.8h, v5.8h, #1" },
	{ 0x6F0E14E6, L"usra v6.16b, v7.16b, #2" },
	{ 0x2F255528, L"sli v8.2s, v9.2s, #5" },
	{ 0x0F0C856A, L"shrn v10.8b, v11.8h, #4" },
	{ 0x4F108DAC, L"rshrn2 v12.8h, v13.4s, #0x10" },
	{ 0x0F12A5EE, L"sshll v14.4s, v15.4h, #2" },
	{ 0x2F08A630, L"uxtl v16.8h, v17.8b" },
	{ 0x4F20A672, L"sxtl2 v18.2d, v19.4s" },
	{ 0x4F38E6B4, L"scvtf v20.4s, v21.4s, #8" },
	{ 0x4FA28020, L"mul v0.4s, v1.4s, v2.s[1]" },
	{ 0x6F750883, L"mla v3.8h, v4.8h, v5.h[7]" },
	{ 0x4FC898E6, L"fmul v6.2d, v7.2d, v8.d[1]" },
	{ 0x4FAB1949, L"fmla v9.4s, v10.4s, v11.s[3]" },
	{ 0x0F8EA1AC, L"smull v12.2d, v13.2s, v14.s[0]" },
	{ 0x4FB1E20F, L"sdot v15.4s, v16.16b, v17.4b[1]" },
	{ 0x4E949672, L"sdot v18.4s, v19.16b, v20.16b" },
	{ 0x4E284820, L"aese v0.16b, v1.16b" },
	{ 0x4E286862, L"aesmc v2.16b, v3.16b" },
	{ 0x5E024020, L"sha256h q0, q1, v2.4s" },
	{ 0x5E282883, L"sha256su0 v3.4s, v4.4s" },
	{ 0x5E0700C5, L"sha1c q5, s6, v7.4s" },
	{ 0x5EE28420, L"add d0, d1, d2" },
	{ 0x7EE58483, L"sub d3, d4, d5" },
	{ 0x7EE88CE6, L"cmeq d6, d7, d8" },
	{ 0x5F445549, L"shl d9, d10, #4" },
	{ 0x7F60058B, L"ushr d11, d12, #0x20" },
	{ 0x5EF1B9CD, L"addp d13, v14.2d" },
	{ 0x7E30DA0F, L"faddp s15, v16.2s" },
	{ 0x5E140651, L"mov s17, v18.s[2]" },
	{ 0x5E180693, L"mov d19, v20.d[1]" },
	{ 0x5EA20C20, L"sqadd s0, s1, s2" },
	{ 0x7E252C83, L"uqsub b3, b4, b5" },
	{ 0x7EE8D4E6, L"fabd d6, d7, d8" },
	{ 0x7EABE549, L"fcmgt s9, s10, s11" },
	{ 0x5EE1B9AC, L"fcvtzs d12, d13" },
	{ 0x5E21D9EE, L"scvtf s14, s15" },
	{ 0x5FB29A30, L"fmul s16, s17, v18.s[3]" },
	{ 0x5FB5B293, L"sqdmull d19, s20, v21.s[1]" },
	{ 0x5E614AF6, L"sqxtn h22, s23" },
	{ 0x32800000, nullptr },
	{ 0x8BC00020, nullptr },
	{ 0xFFFFFFFF, nullptr },
	{ 0x1EA00000, nullptr },
	{ 0xB8A00C00, nullptr },
	{ 0xD4000000, nullptr },
	{ 0xF9C00000, nullptr },
	{ 0x38E0C000, nullptr },
};

const int32_t arm64::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const arm64::flow_case arm64::flow_cases [ ] = {
	{ 0x94000010, flow::CALL, 0x400040 },
	{ 0x14000020, flow::JUMP, 0x400080 },
	{ 0x54000100, flow::BRANCH, 0x400020 },
	{ 0x34000180, flow::BRANCH, 0x400030 },
	{ 0x36180082, flow::BRANCH, 0x400010 },
	{ 0xD65F03C0, flow::RETURN, 0 },
	{ 0xD65F0BFF, flow::RETURN, 0 },
	{ 0xD61F0200, flow::JUMP, 0 },
	{ 0xD63F0100, flow::CALL, 0 },
	{ 0x00000012, flow::STOP, 0 },
	{ 0x91004020, flow::NONE, 0 },
};

const int32_t arm64::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

bool arm64::test_name ( void* context, uint64_t address, wchar_t* out, int32_t room ) {

	static const wchar_t digits [ ] = L"0123456789ABCDEF";

	if ( address < test_base || address >= test_base + 0x100000 || room < 24 )
		return false;

	wchar_t reverse [ 20 ];
	int32_t count = 0;
	int32_t length = 0;

	do {

		reverse [ count++ ] = digits [ address & 15 ];
		address >>= 4;

	} while ( address );

	out [ length++ ] = L'l';
	out [ length++ ] = L'o';
	out [ length++ ] = L'c';
	out [ length++ ] = L'_';

	while ( count )
		out [ length++ ] = reverse [ --count ];

	out [ length ] = 0;

	return true;

}

bool arm64::decode_word ( uint32_t code, uint64_t address, instruction& out ) {

	uint8_t bytes [ 4 ] = { static_cast < uint8_t > ( code ), static_cast < uint8_t > ( code >> 8 ), static_cast < uint8_t > ( code >> 16 ), static_cast < uint8_t > ( code >> 24 ) };

	return decode ( bytes, 4, address, out );

}

int32_t arm64::self_test ( wchar_t* report, int32_t room ) {

	text_line out = { report, room, 0 };
	int32_t failures = 0;
	int32_t passed = 0;

	if ( report && room > 0 )
		report [ 0 ] = 0;

	for ( int32_t i = 0; i < text_case_count; i++ ) {

		const text_case& item = text_cases [ i ];
		instruction ins;
		wchar_t text [ 160 ];
		bool ok = decode_word ( item.code, test_base + static_cast < uint64_t > ( i ) * 4, ins );

		format_text ( ins, text, 160, test_name, nullptr );

		if ( item.text ? ( ok && base::same_text ( text, item.text ) ) : !ok ) {

			passed++;

			continue;

		}

		failures++;

		if ( report ) {

			out.put ( L"fail " );
			put_hex ( out, item.code, true );
			out.put ( L": got \"" );
			out.put ( ok ? text : L"(bad)" );
			out.put ( L"\" want \"" );
			out.put ( item.text ? item.text : L"(bad)" );
			out.put ( L"\"\n" );

		}

	}

	for ( int32_t i = 0; i < flow_case_count; i++ ) {

		const flow_case& item = flow_cases [ i ];
		instruction ins;
		bool ok = decode_word ( item.code, test_base, ins );

		if ( ok && ins.control == item.control && ins.target ( ) == item.target && ins.direct ( ) == ( item.target != 0 ) ) {

			passed++;

			continue;

		}

		failures++;

		if ( report ) {

			out.put ( L"flow fail " );
			put_hex ( out, item.code, true );
			out.put ( L"\n" );

		}

	}

	if ( report ) {

		out.put ( L"arm64: " );
		put_decimal ( out, static_cast < uint64_t > ( passed ) );
		out.put ( L" passed, " );
		put_decimal ( out, static_cast < uint64_t > ( failures ) );
		out.put ( L" failed\n" );

	}

	return failures;

}
