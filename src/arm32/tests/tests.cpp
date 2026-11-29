#include "arm32/tests/tests.h"
#include "arm32/decoder/decoder.h"
#include "arm32/printer/printer.h"
#include "base/strings/strings.h"

const arm32::text_case arm32::text_cases [ ] = {
	{ mode::ARM, 0, 0xE0A51001, L"adc r1, r5, r1" },
	{ mode::ARM, 0, 0xE0800FA0, L"add r0, r0, r0,lsr#31" },
	{ mode::ARM, 0, 0xE0900001, L"adds r0, r0, r1" },
	{ mode::ARM, 0, 0xE28F2030, L"adr r2, loc_400044" },
	{ mode::ARM, 0, 0xE00220A0, L"and r2, r2, r0,lsr#1" },
	{ mode::ARM, 0, 0x00157007, L"andseq r7, r5, r7" },
	{ mode::ARM, 0, 0xE1A051C5, L"asr r5, r5, #3" },
	{ mode::ARM, 0, 0x9A000009, L"bls loc_400048" },
	{ mode::ARM, 0, 0xE7D5061F, L"bfc r0, #0xc, #0xa" },
	{ mode::ARM, 0, 0xE7CF0411, L"bfi r0, r1, #8, #8" },
	{ mode::ARM, 0, 0xE3C2E007, L"bic lr, r2, #7" },
	{ mode::ARM, 0, 0xEBFFFFFE, L"bl loc_40002C" },
	{ mode::ARM, 0, 0xE12FFF1E, L"bx lr" },
	{ mode::ARM, 0, 0xF57FF01F, L"clrex" },
	{ mode::ARM, 0, 0xE16F0F10, L"clz r0, r0" },
	{ mode::ARM, 0, 0xE3700001, L"cmn r0, #1" },
	{ mode::ARM, 0, 0xE3520001, L"cmp r2, #1" },
	{ mode::ARM, 0, 0xF57FF05B, L"dmb ish" },
	{ mode::ARM, 0, 0xE2211055, L"eor r1, r1, #0x55" },
	{ mode::ARM, 0, 0xED397B39, L"fldmdbx r9!, {d7, d8, d9, d10, d11, d12, d13, d14, d15, d16, d17, d18, d19, d20, d21, d22}" },
	{ mode::ARM, 0, 0xECBE4B23, L"fldmiax lr!, {d4, d5, d6, d7, d8, d9, d10, d11, d12, d13, d14, d15, d16, d17, d18, d19}" },
	{ mode::ARM, 0, 0xED266B55, L"fstmdbx r6!, {d6, d7, d8, d9, d10, d11, d12, d13, d14, d15, d16, d17, d18, d19, d20, d21}" },
	{ mode::ARM, 0, 0xECAA2B03, L"fstmiax r10!, {d2}" },
	{ mode::ARM, 0, 0xE89C100C, L"ldm r12, {r2, r3, r12}" },
	{ mode::ARM, 0, 0xE4924004, L"ldr r4, [r2],#4" },
	{ mode::ARM, 0, 0xE5D2300A, L"ldrb r3, [r2,#0xa]" },
	{ mode::ARM, 0, 0xE1903F9F, L"ldrex r3, [r0]" },
	{ mode::ARM, 0, 0xE1D01F9F, L"ldrexb r1, [r0]" },
	{ mode::ARM, 0, 0xE1BC0F9F, L"ldrexd r0, r1, [r12]" },
	{ mode::ARM, 0, 0xE1F01F9F, L"ldrexh r1, [r0]" },
	{ mode::ARM, 0, 0xE0D250B2, L"ldrh r5, [r2],#2" },
	{ mode::ARM, 0, 0xE1D0C6D3, L"ldrsb r12, [r0,#0x63]" },
	{ mode::ARM, 0, 0xE1D0CCF6, L"ldrsh r12, [r0,#0xc6]" },
	{ mode::ARM, 0, 0xE1A01101, L"lsl r1, r1, #2" },
	{ mode::ARM, 0, 0xE1A01231, L"lsr r1, r1, r2" },
	{ mode::ARM, 0, 0xE0600192, L"mls r0, r2, r1, r0" },
	{ mode::ARM, 0, 0xE0200195, L"mla r0, r5, r1, r0" },
	{ mode::ARM, 0, 0xE1A02000, L"mov r2, r0" },
	{ mode::ARM, 0, 0xE34ECDB8, L"movt r12, #0xedb8" },
	{ mode::ARM, 0, 0xB300C001, L"movwlt r12, #1" },
	{ mode::ARM, 0, 0xE0010192, L"mul r1, r2, r1" },
	{ mode::ARM, 0, 0xE3E03000, L"mvn r3, #0" },
	{ mode::ARM, 0, 0xE320F000, L"nop" },
	{ mode::ARM, 0, 0xE1830002, L"orr r0, r3, r2" },
	{ mode::ARM, 0, 0xE8BD8800, L"pop {r11, pc}" },
	{ mode::ARM, 0, 0xE92D4070, L"push {r4, r5, r6, lr}" },
	{ mode::ARM, 0, 0xE6FF0F30, L"rbit r0, r0" },
	{ mode::ARM, 0, 0xE6BF0F30, L"rev r0, r0" },
	{ mode::ARM, 0, 0xE6BF0FB0, L"rev16 r0, r0" },
	{ mode::ARM, 0, 0xE1A00170, L"ror r0, r0, r1" },
	{ mode::ARM, 0, 0xE2611020, L"rsb r1, r1, #0x20" },
	{ mode::ARM, 0, 0xE0C21FC1, L"sbc r1, r2, r1,asr#31" },
	{ mode::ARM, 0, 0xE0D3E001, L"sbcs lr, r3, r1" },
	{ mode::ARM, 0, 0xE7AB08D0, L"sbfx r0, r0, #0x11, #0xc" },
	{ mode::ARM, 0, 0xE712F110, L"sdiv r2, r0, r1" },
	{ mode::ARM, 0, 0xE1033486, L"smlabb r3, r6, r4, r3" },
	{ mode::ARM, 0, 0xE0E10293, L"smlal r0, r1, r3, r2" },
	{ mode::ARM, 0, 0xE7500110, L"smmla r0, r0, r1, r0" },
	{ mode::ARM, 0, 0xE750F110, L"smmul r0, r0, r1" },
	{ mode::ARM, 0, 0xE1660685, L"smulbb r6, r5, r6" },
	{ mode::ARM, 0, 0xE0C10091, L"smull r0, r1, r1, r0" },
	{ mode::ARM, 0, 0xE6A70010, L"ssat r0, #8, r0" },
	{ mode::ARM, 0, 0xE88D000F, L"stm sp, {r0, r1, r2, r3}" },
	{ mode::ARM, 0, 0xE5834004, L"str r4, [r3,#4]" },
	{ mode::ARM, 0, 0xE5402001, L"strb r2, [r0,#-1]" },
	{ mode::ARM, 0, 0xE14021F0, L"strd r2, r3, [r0,#-0x10]" },
	{ mode::ARM, 0, 0xE1803F92, L"strex r3, r2, [r0]" },
	{ mode::ARM, 0, 0xE1C03F92, L"strexb r3, r2, [r0]" },
	{ mode::ARM, 0, 0xE1ACEF92, L"strexd lr, r2, r3, [r12]" },
	{ mode::ARM, 0, 0xE1E03F92, L"strexh r3, r2, [r0]" },
	{ mode::ARM, 0, 0xE0C030B2, L"strh r3, [r0],#2" },
	{ mode::ARM, 0, 0xE2401061, L"sub r1, r0, #0x61" },
	{ mode::ARM, 0, 0xE2533008, L"subs r3, r3, #8" },
	{ mode::ARM, 0, 0xE6AF0070, L"sxtb r0, r0" },
	{ mode::ARM, 0, 0xE6BF0070, L"sxth r0, r0" },
	{ mode::ARM, 0, 0xE7FFDEFE, L"trap" },
	{ mode::ARM, 0, 0xE3120001, L"tst r2, #1" },
	{ mode::ARM, 0, 0xE7E403D0, L"ubfx r0, r0, #7, #5" },
	{ mode::ARM, 0, 0xE730F110, L"udiv r0, r0, r1" },
	{ mode::ARM, 0, 0xE0845692, L"umull r5, r4, r2, r6" },
	{ mode::ARM, 0, 0xE6E80010, L"usat r0, #8, r0" },
	{ mode::ARM, 0, 0xE6EF0070, L"uxtb r0, r0" },
	{ mode::ARM, 0, 0xE6FF0070, L"uxth r0, r0" },
	{ mode::ARM, 0, 0xF2020754, L"vaba.s8 q0, q1, q2" },
	{ mode::ARM, 0, 0xF3820503, L"vabal.u8 q0, d2, d3" },
	{ mode::ARM, 0, 0xF3000742, L"vabd.u8 q0, q0, q1" },
	{ mode::ARM, 0, 0xF3800701, L"vabdl.u8 q0, d0, d1" },
	{ mode::ARM, 0, 0xEEB00AC0, L"vabs.f32 s0, s0" },
	{ mode::ARM, 0, 0xF3200E52, L"vacgt.f32 q0, q0, q1" },
	{ mode::ARM, 0, 0xF27808E0, L"vadd.i64 q8, q12, q8" },
	{ mode::ARM, 0, 0xF2CE64A4, L"vaddhn.i16 d22, q15, q10" },
	{ mode::ARM, 0, 0xF2D160A3, L"vaddl.s16 q11, d17, d19" },
	{ mode::ARM, 0, 0xF2D661A3, L"vaddw.s16 q11, q11, d19" },
	{ mode::ARM, 0, 0xF24101B0, L"vand d16, d17, d16" },
	{ mode::ARM, 0, 0xF25441F6, L"vbic q10, q10, q11" },
	{ mode::ARM, 0, 0xF36021F4, L"vbit q9, q8, q10" },
	{ mode::ARM, 0, 0xF3120154, L"vbsl q0, q1, q2" },
	{ mode::ARM, 0, 0xF3B40440, L"vcls.s16 q0, q0" },
	{ mode::ARM, 0, 0xF3B004C0, L"vclz.i8 q0, q0" },
	{ mode::ARM, 0, 0xEEB40B41, L"vcmp.f64 d0, d1" },
	{ mode::ARM, 0, 0xEEB4FAE1, L"vcmpe.f32 s30, s3" },
	{ mode::ARM, 0, 0xF3B00540, L"vcnt.8 q0, q0" },
	{ mode::ARM, 0, 0xEEBD0AC0, L"vcvt.s32.f32 s0, s0" },
	{ mode::ARM, 0, 0xEEB29A4B, L"vcvtb.f32.f16 s18, s22" },
	{ mode::ARM, 0, 0xEEFCDB69, L"vcvtr.u32.f64 s27, d25" },
	{ mode::ARM, 0, 0xEEF3CAC7, L"vcvtt.f16.f32 s25, s14" },
	{ mode::ARM, 0, 0xEE800B01, L"vdiv.f64 d0, d0, d1" },
	{ mode::ARM, 0, 0xEEA02B90, L"vdup.32 q8, r2" },
	{ mode::ARM, 0, 0xF3020150, L"veor q0, q1, q0" },
	{ mode::ARM, 0, 0xF2F228E2, L"vext.64 q9, q9, q9, #1" },
	{ mode::ARM, 0, 0xEEA20A83, L"vfma.f32 s0, s5, s6" },
	{ mode::ARM, 0, 0xEEA10AC2, L"vfms.f32 s0, s3, s4" },
	{ mode::ARM, 0, 0xEE97FA6B, L"vfnma.f32 s30, s14, s23" },
	{ mode::ARM, 0, 0xEE91FB09, L"vfnms.f64 d15, d1, d9" },
	{ mode::ARM, 0, 0xF3400042, L"vhadd.u8 q8, q0, q1" },
	{ mode::ARM, 0, 0xF2100242, L"vhsub.s16 q0, q0, q1" },
	{ mode::ARM, 0, 0xF4640A8D, L"vld1.32 {d16, d17}, [r4]!" },
	{ mode::ARM, 0, 0xF4A105CF, L"vld2.16 {d0[3], d1[3]}, [r1]" },
	{ mode::ARM, 0, 0xF464440D, L"vld3.8 {d20, d21, d22}, [r4]!" },
	{ mode::ARM, 0, 0xF461118F, L"vld4.32 {d17, d19, d21, d23}, [r1]" },
	{ mode::ARM, 0, 0xED3B7AFE, L"vldmdb r11!, {s14, s15, s16, s17, s18, s19, s20, s21, s22, s23, s24, s25, s26, s27, s28, s29, s30, s31}" },
	{ mode::ARM, 0, 0xECB11A01, L"vldmia r1!, {s2}" },
	{ mode::ARM, 0, 0xEDD12B00, L"vldr d18, [r1]" },
	{ mode::ARM, 0, 0xF3A20544, L"vmls.f32 q0, q1, d4[0]" },
	{ mode::ARM, 0, 0xF26606E0, L"vmax.s32 q8, q11, q8" },
	{ mode::ARM, 0, 0xF2200652, L"vmin.s32 q0, q0, q1" },
	{ mode::ARM, 0, 0xF26849E0, L"vmla.i32 q10, q12, q8" },
	{ mode::ARM, 0, 0xF2920803, L"vmlal.s16 q0, d2, d3" },
	{ mode::ARM, 0, 0xF2920A03, L"vmlsl.s16 q0, d2, d3" },
	{ mode::ARM, 0, 0xEC510B11, L"vmov r0, r1, d1" },
	{ mode::ARM, 0, 0xF2C8EA3F, L"vmovl.s8 q15, d31" },
	{ mode::ARM, 0, 0xF3F25226, L"vmovn.i16 d21, q11" },
	{ mode::ARM, 0, 0xEEF1FA10, L"vmrs apsr_nzcv, fpscr" },
	{ mode::ARM, 0, 0xEEE06A76, L"vmsr fpsid, r6" },
	{ mode::ARM, 0, 0xEE200A01, L"vmul.f32 s0, s0, s2" },
	{ mode::ARM, 0, 0xF3A00C01, L"vmull.u32 q0, d0, d1" },
	{ mode::ARM, 0, 0xF3B005C0, L"vmvn q0, q0" },
	{ mode::ARM, 0, 0xEEB10A40, L"vneg.f32 s0, s0" },
	{ mode::ARM, 0, 0xEE116B6E, L"vnmla.f64 d6, d1, d30" },
	{ mode::ARM, 0, 0xEE200A60, L"vnmul.f32 s0, s0, s1" },
	{ mode::ARM, 0, 0xF2300152, L"vorn q0, q0, q1" },
	{ mode::ARM, 0, 0xF2220150, L"vorr q0, q1, q0" },
	{ mode::ARM, 0, 0xF3B40642, L"vpadal.s16 q0, q1" },
	{ mode::ARM, 0, 0xF2100B11, L"vpadd.i16 d0, d0, d1" },
	{ mode::ARM, 0, 0xF3B002C0, L"vpaddl.u8 q0, q0" },
	{ mode::ARM, 0, 0xF3000A81, L"vpmax.u8 d0, d16, d1" },
	{ mode::ARM, 0, 0xF3200F81, L"vpmin.f32 d0, d16, d1" },
	{ mode::ARM, 0, 0xECBD8B08, L"vpop {d8, d9, d10, d11}" },
	{ mode::ARM, 0, 0xED2D8B08, L"vpush {d8, d9, d10, d11}" },
	{ mode::ARM, 0, 0xF3F40740, L"vqabs.s16 q8, q0" },
	{ mode::ARM, 0, 0xF23000D0, L"vqadd.s64 q0, q8, q0" },
	{ mode::ARM, 0, 0xF2A20903, L"vqdmlal.s32 q0, d2, d3" },
	{ mode::ARM, 0, 0xF292074B, L"vqdmlsl.s16 q0, d2, d3[1]" },
	{ mode::ARM, 0, 0xF2500B42, L"vqdmulh.s16 q8, q0, q1" },
	{ mode::ARM, 0, 0xF2900D01, L"vqdmull.s16 q0, d0, d1" },
	{ mode::ARM, 0, 0xF3B602C0, L"vqmovn.u32 d0, q0" },
	{ mode::ARM, 0, 0xF3B20240, L"vqmovun.s16 d0, q0" },
	{ mode::ARM, 0, 0xF3B407E0, L"vqneg.s16 q0, q8" },
	{ mode::ARM, 0, 0xF3100BC2, L"vqrdmulh.s16 q0, q8, q1" },
	{ mode::ARM, 0, 0xF3220550, L"vqrshl.u32 q0, q0, q1" },
	{ mode::ARM, 0, 0xF39D0950, L"vqrshrn.u32 d0, q0, #3" },
	{ mode::ARM, 0, 0xF38A0850, L"vqrshrun.s16 d0, q0, #6" },
	{ mode::ARM, 0, 0xF38B0750, L"vqshl.u8 q0, q0, #3" },
	{ mode::ARM, 0, 0xF3920650, L"vqshlu.s16 q0, q0, #2" },
	{ mode::ARM, 0, 0xF2950910, L"vqshrn.s32 d0, q0, #0xb" },
	{ mode::ARM, 0, 0xF38F0810, L"vqshrun.s16 d0, q0, #1" },
	{ mode::ARM, 0, 0xF2100252, L"vqsub.s16 q0, q0, q1" },
	{ mode::ARM, 0, 0xF3900402, L"vraddhn.i32 d0, q0, q1" },
	{ mode::ARM, 0, 0xF3FB0440, L"vrecpe.u32 q8, q0" },
	{ mode::ARM, 0, 0xF2402F70, L"vrecps.f32 q9, q0, q8" },
	{ mode::ARM, 0, 0xF3B00100, L"vrev16.8 d0, d0" },
	{ mode::ARM, 0, 0xF3B400C0, L"vrev32.16 q0, q0" },
	{ mode::ARM, 0, 0xF3F00060, L"vrev64.8 q8, q8" },
	{ mode::ARM, 0, 0xF30001C2, L"vrhadd.u8 q0, q8, q1" },
	{ mode::ARM, 0, 0xF3120540, L"vrshl.u16 q0, q0, q1" },
	{ mode::ARM, 0, 0xF3B90250, L"vrshr.u32 q0, q0, #7" },
	{ mode::ARM, 0, 0xF2970850, L"vrshrn.i32 d0, q0, #9" },
	{ mode::ARM, 0, 0xF3BB04E0, L"vrsqrte.u32 q0, q8" },
	{ mode::ARM, 0, 0xF2622FF0, L"vrsqrts.f32 q9, q9, q8" },
	{ mode::ARM, 0, 0xF29F03D2, L"vrsra.s64 q0, q1, #0x21" },
	{ mode::ARM, 0, 0xF3800602, L"vrsubhn.i16 d0, q0, q1" },
	{ mode::ARM, 0, 0xF2E30570, L"vshl.i32 q8, q8, #3" },
	{ mode::ARM, 0, 0xF3B20300, L"vshll.i8 q0, d0, #8" },
	{ mode::ARM, 0, 0xF39D0050, L"vshr.u16 q0, q0, #3" },
	{ mode::ARM, 0, 0xF2DC0830, L"vshrn.i32 d16, q8, #4" },
	{ mode::ARM, 0, 0xF3A40552, L"vsli.32 q0, q1, #4" },
	{ mode::ARM, 0, 0xEEF10BC0, L"vsqrt.f64 d16, d0" },
	{ mode::ARM, 0, 0xF3CF217A, L"vsra.u8 q9, q13, #1" },
	{ mode::ARM, 0, 0xF3BC0452, L"vsri.32 q0, q1, #4" },
	{ mode::ARM, 0, 0xF4400A0F, L"vst1.8 {d16, d17}, [r0]" },
	{ mode::ARM, 0, 0xF446438D, L"vst2.32 {d20, d21, d22, d23}, [r6]!" },
	{ mode::ARM, 0, 0xF48016EF, L"vst3.16 {d1[3], d3[3], d5[3]}, [r0]" },
	{ mode::ARM, 0, 0xF440000F, L"vst4.8 {d16, d17, d18, d19}, [r0]" },
	{ mode::ARM, 0, 0xED6A5A6C, L"vstmdb r10!, {s11, s12, s13, s14, s15, s16, s17, s18, s19, s20, s21, s22, s23, s24, s25, s26, s27, s28, s29, s30, s31}" },
	{ mode::ARM, 0, 0xECA01A01, L"vstmia r0!, {s2}" },
	{ mode::ARM, 0, 0xEDCD5B12, L"vstr d21, [sp,#0x48]" },
	{ mode::ARM, 0, 0xF3100842, L"vsub.i16 q0, q0, q1" },
	{ mode::ARM, 0, 0xF2A00602, L"vsubhn.i64 d0, q0, q1" },
	{ mode::ARM, 0, 0xF2A00201, L"vsubl.s32 q0, d0, d1" },
	{ mode::ARM, 0, 0xF3800302, L"vsubw.u8 q0, q0, d2" },
	{ mode::ARM, 0, 0xF3B00B04, L"vtbl.8 d0, {d0, d1, d2, d3}, d4" },
	{ mode::ARM, 0, 0xF3B10842, L"vtbx.8 d0, {d1}, d2" },
	{ mode::ARM, 0, 0xF3BA0081, L"vtrn.32 d0, d1" },
	{ mode::ARM, 0, 0xF2020850, L"vtst.8 q0, q1, q0" },
	{ mode::ARM, 0, 0xF3B60142, L"vuzp.16 q0, q1" },
	{ mode::ARM, 0, 0xF3BA01C2, L"vzip.32 q0, q1" },
	{ mode::THUMB, 0, 0xF1430200, L"adc r2, r3, #0" },
	{ mode::THUMB, 0, 0x4159, L"adcs r1, r3" },
	{ mode::THUMB, 0, 0x4478, L"add r0, pc" },
	{ mode::THUMB, 0, 0x3001, L"adds r0, #1" },
	{ mode::THUMB, 0, 0xA220, L"adr r2, loc_4003CC" },
	{ mode::THUMB, 0, 0xEA030C07, L"and.w r12, r3, r7" },
	{ mode::THUMB, 0, 0x4034, L"ands r4, r6" },
	{ mode::THUMB, 0, 0xEA4F03E3, L"asr.w r3, r3, #3" },
	{ mode::THUMB, 0, 0x1081, L"asrs r1, r0, #2" },
	{ mode::THUMB, 0, 0xD1F0, L"bne loc_400340" },
	{ mode::THUMB, 0, 0xF36F3015, L"bfc r0, #0xc, #0xa" },
	{ mode::THUMB, 0, 0xF361200F, L"bfi r0, r1, #8, #8" },
	{ mode::THUMB, 0, 0xF023041F, L"bic r4, r3, #0x1f" },
	{ mode::THUMB, 0, 0xEA3414DB, L"bics.w r4, r4, r11,lsr#7" },
	{ mode::THUMB, 0, 0xBE6E, L"bkpt #0x6e" },
	{ mode::THUMB, 0, 0xF7FFFFFE, L"bl loc_400374" },
	{ mode::THUMB, 0, 0x47C0, L"blx r8" },
	{ mode::THUMB, 0, 0x4770, L"bx lr" },
	{ mode::THUMB, 0, 0xBBEB, L"cbnz r3, loc_4003FE" },
	{ mode::THUMB, 0, 0xB148, L"cbz r0, loc_40039A" },
	{ mode::THUMB, 0, 0xEECD9140, L"cdp p1, #0xc, c9, c13, c0, #2" },
	{ mode::THUMB, 0, 0xF3BF8F2F, L"clrex" },
	{ mode::THUMB, 0, 0xFAB0F080, L"clz r0, r0" },
	{ mode::THUMB, 0, 0x42F6, L"cmn r6, r6" },
	{ mode::THUMB, 0, 0x4297, L"cmp r7, r2" },
	{ mode::THUMB, 0, 0xF3BF8F5B, L"dmb ish" },
	{ mode::THUMB, 0, 0xF0810005, L"eor r0, r1, #5" },
	{ mode::THUMB, 0, 0xEA9EE398, L"eors.w r3, lr, r8,lsr#26" },
	{ mode::THUMB, 0, 0xED38CB97, L"fldmdbx r8!, {d12, d13, d14, d15, d16, d17, d18, d19, d20, d21, d22, d23, d24, d25, d26, d27}" },
	{ mode::THUMB, 0, 0xECB17B57, L"fldmiax r1!, {d7, d8, d9, d10, d11, d12, d13, d14, d15, d16, d17, d18, d19, d20, d21, d22}" },
	{ mode::THUMB, 0, 0xED25AB09, L"fstmdbx r5!, {d10, d11, d12, d13}" },
	{ mode::THUMB, 0, 0xEC82DBAF, L"fstmiax r2, {d13, d14, d15, d16, d17, d18, d19, d20, d21, d22, d23, d24, d25, d26, d27, d28}" },
	{ mode::THUMB, 0, 0xBF58, L"it pl" },
	{ mode::THUMB, 0, 0xBF14, L"ite ne" },
	{ mode::THUMB, 0, 0xBF84, L"itt hi" },
	{ mode::THUMB, 0, 0xEDB1C4B1, L"ldc p4, c12, [r1,#0x2c4]!" },
	{ mode::THUMB, 0, 0xEC74FE37, L"ldcl p14, c15, [r4],#-0xdc" },
	{ mode::THUMB, 0, 0xC9AC, L"ldm r1!, {r2, r3, r5, r7}" },
	{ mode::THUMB, 0, 0xE916612F, L"ldmdb r6, {r0, r1, r2, r3, r5, r8, sp, lr}" },
	{ mode::THUMB, 0, 0x6800, L"ldr r0, [r0]" },
	{ mode::THUMB, 0, 0xF8113C02, L"ldrb r3, [r1,#-2]" },
	{ mode::THUMB, 0, 0xE9D22304, L"ldrd r2, r3, [r2,#0x10]" },
	{ mode::THUMB, 0, 0xE8503F00, L"ldrex r3, [r0]" },
	{ mode::THUMB, 0, 0xE8D10F4F, L"ldrexb r0, [r1]" },
	{ mode::THUMB, 0, 0xE8D0C17F, L"ldrexd r12, r1, [r0]" },
	{ mode::THUMB, 0, 0xE8D01F5F, L"ldrexh r1, [r0]" },
	{ mode::THUMB, 0, 0xF8316B02, L"ldrh r6, [r1],#2" },
	{ mode::THUMB, 0, 0xF990C063, L"ldrsb.w r12, [r0,#0x63]" },
	{ mode::THUMB, 0, 0xF9313B02, L"ldrsh r3, [r1],#2" },
	{ mode::THUMB, 0, 0x0089, L"lsls r1, r1, #2" },
	{ mode::THUMB, 0, 0xFA00F103, L"lsl.w r1, r0, r3" },
	{ mode::THUMB, 0, 0x085A, L"lsrs r2, r3, #1" },
	{ mode::THUMB, 0, 0x40D0, L"lsrs r0, r2" },
	{ mode::THUMB, 0, 0xFB012010, L"mls r0, r1, r0, r2" },
	{ mode::THUMB, 0, 0xEE0B53BB, L"mcr p3, #0, r5, c11, c11, #5" },
	{ mode::THUMB, 0, 0xEC4096F0, L"mcrr p6, #0xf, r9, r0, c0" },
	{ mode::THUMB, 0, 0xFB020001, L"mla r0, r2, r1, r0" },
	{ mode::THUMB, 0, 0x2420, L"movs r4, #0x20" },
	{ mode::THUMB, 0, 0x4604, L"mov r4, r0" },
	{ mode::THUMB, 0, 0xF6CC46CC, L"movt r6, #0xcccc" },
	{ mode::THUMB, 0, 0xF64F76F8, L"movw r6, #0xfff8" },
	{ mode::THUMB, 0, 0xEE504F57, L"mrc p15, #2, r4, c0, c7, #2" },
	{ mode::THUMB, 0, 0xEC51A96F, L"mrrc p9, #6, r10, r1, c15" },
	{ mode::THUMB, 0, 0x4348, L"muls r0, r1, r0" },
	{ mode::THUMB, 0, 0xFB00F00C, L"mul r0, r0, r12" },
	{ mode::THUMB, 0, 0xF06F0102, L"mvn r1, #2" },
	{ mode::THUMB, 0, 0x43D8, L"mvns r0, r3" },
	{ mode::THUMB, 0, 0xBF00, L"nop" },
	{ mode::THUMB, 0, 0xEA6E7DF0, L"orn sp, lr, r0,ror#31" },
	{ mode::THUMB, 0, 0xEA790636, L"orns r6, r9, r6,rrx" },
	{ mode::THUMB, 0, 0xF0450530, L"orr r5, r5, #0x30" },
	{ mode::THUMB, 0, 0x4318, L"orrs r0, r3" },
	{ mode::THUMB, 0, 0xEAC3004D, L"pkhbt r0, r3, sp,lsl#1" },
	{ mode::THUMB, 0, 0xEAC713EC, L"pkhtb r3, r7, r12,asr#7" },
	{ mode::THUMB, 0, 0xBDD0, L"pop {r4, r6, r7, pc}" },
	{ mode::THUMB, 0, 0xB510, L"push {r4, lr}" },
	{ mode::THUMB, 0, 0xFA90F0A0, L"rbit r0, r0" },
	{ mode::THUMB, 0, 0xBA00, L"rev r0, r0" },
	{ mode::THUMB, 0, 0xBA40, L"rev16 r0, r0" },
	{ mode::THUMB, 0, 0xBAD0, L"revsh r0, r2" },
	{ mode::THUMB, 0, 0xEA4F60B1, L"ror.w r0, r1, #0x1a" },
	{ mode::THUMB, 0, 0x41C8, L"rors r0, r1" },
	{ mode::THUMB, 0, 0xF1C20320, L"rsb.w r3, r2, #0x20" },
	{ mode::THUMB, 0, 0x4243, L"rsbs r3, r0, #0" },
	{ mode::THUMB, 0, 0xEB6271E1, L"sbc.w r1, r2, r1,asr#31" },
	{ mode::THUMB, 0, 0xEB710003, L"sbcs.w r0, r1, r3" },
	{ mode::THUMB, 0, 0xF340404B, L"sbfx r0, r0, #0x11, #0xc" },
	{ mode::THUMB, 0, 0xFB93F1F1, L"sdiv r1, r3, r1" },
	{ mode::THUMB, 0, 0xFB163304, L"smlabb r3, r6, r4, r3" },
	{ mode::THUMB, 0, 0xFBC30102, L"smlal r0, r1, r3, r2" },
	{ mode::THUMB, 0, 0xFB510000, L"smmla r0, r1, r0, r0" },
	{ mode::THUMB, 0, 0xFB51F000, L"smmul r0, r1, r0" },
	{ mode::THUMB, 0, 0xFB856506, L"smull r6, r5, r5, r6" },
	{ mode::THUMB, 0, 0xF3000007, L"ssat r0, #8, r0" },
	{ mode::THUMB, 0, 0xEDA0E1AE, L"stc p1, c14, [r0,#0x2b8]!" },
	{ mode::THUMB, 0, 0xECEE5194, L"stcl p1, c5, [lr],#0x250" },
	{ mode::THUMB, 0, 0xE88D000F, L"stm.w sp, {r0, r1, r2, r3}" },
	{ mode::THUMB, 0, 0xE9004DBC, L"stmdb r0, {r2, r3, r4, r5, r7, r8, r10, r11, lr}" },
	{ mode::THUMB, 0, 0xF8403022, L"str.w r3, [r0,r2,lsl#2]" },
	{ mode::THUMB, 0, 0x54C5, L"strb r5, [r0,r3]" },
	{ mode::THUMB, 0, 0xE9C02306, L"strd r2, r3, [r0,#0x18]" },
	{ mode::THUMB, 0, 0xE8402300, L"strex r3, r2, [r0]" },
	{ mode::THUMB, 0, 0xE8C12F43, L"strexb r3, r2, [r1]" },
	{ mode::THUMB, 0, 0xE8C0237E, L"strexd lr, r2, r3, [r0]" },
	{ mode::THUMB, 0, 0xE8C02F53, L"strexh r3, r2, [r0]" },
	{ mode::THUMB, 0, 0xF8203B02, L"strh r3, [r0],#2" },
	{ mode::THUMB, 0, 0xEBA1010C, L"sub.w r1, r1, r12" },
	{ mode::THUMB, 0, 0x3B01, L"subs r3, #1" },
	{ mode::THUMB, 0, 0xB240, L"sxtb r0, r0" },
	{ mode::THUMB, 0, 0xB200, L"sxth r0, r0" },
	{ mode::THUMB, 0, 0xE8DFF000, L"tbb [pc,r0]" },
	{ mode::THUMB, 0, 0xDEFE, L"trap" },
	{ mode::THUMB, 0, 0xF0130F18, L"tst.w r3, #0x18" },
	{ mode::THUMB, 0, 0xF3C010C4, L"ubfx r0, r0, #7, #5" },
	{ mode::THUMB, 0, 0xDEDB, L"udf #0xdb" },
	{ mode::THUMB, 0, 0xFBB0F0F1, L"udiv r0, r0, r1" },
	{ mode::THUMB, 0, 0xFBA10100, L"umull r0, r1, r1, r0" },
	{ mode::THUMB, 0, 0xF3800008, L"usat r0, #8, r0" },
	{ mode::THUMB, 0, 0xB2C0, L"uxtb r0, r0" },
	{ mode::THUMB, 0, 0xB280, L"uxth r0, r0" },
	{ mode::THUMB, 0, 0xEF020754, L"vaba.s8 q0, q1, q2" },
	{ mode::THUMB, 0, 0xFF820503, L"vabal.u8 q0, d2, d3" },
	{ mode::THUMB, 0, 0xFF000742, L"vabd.u8 q0, q0, q1" },
	{ mode::THUMB, 0, 0xFF800701, L"vabdl.u8 q0, d0, d1" },
	{ mode::THUMB, 0, 0xEEB00AC0, L"vabs.f32 s0, s0" },
	{ mode::THUMB, 0, 0xFF200E52, L"vacgt.f32 q0, q0, q1" },
	{ mode::THUMB, 0, 0xEF222844, L"vadd.i32 q1, q1, q2" },
	{ mode::THUMB, 0, 0xEFCE64A4, L"vaddhn.i16 d22, q15, q10" },
	{ mode::THUMB, 0, 0xEF810000, L"vaddl.s8 q0, d1, d0" },
	{ mode::THUMB, 0, 0xEFD441A1, L"vaddw.s16 q10, q10, d17" },
	{ mode::THUMB, 0, 0xEF020150, L"vand q0, q1, q0" },
	{ mode::THUMB, 0, 0xFF87097F, L"vbic.i16 q0, #0xff" },
	{ mode::THUMB, 0, 0xFF6401F6, L"vbit q8, q10, q11" },
	{ mode::THUMB, 0, 0xFF120154, L"vbsl q0, q1, q2" },
	{ mode::THUMB, 0, 0xEF200360, L"vcgt.s32 q0, q0, q8" },
	{ mode::THUMB, 0, 0xFFB004C0, L"vclz.i8 q0, q0" },
	{ mode::THUMB, 0, 0xEEF40B60, L"vcmp.f64 d16, d16" },
	{ mode::THUMB, 0, 0xFFB00540, L"vcnt.8 q0, q0" },
	{ mode::THUMB, 0, 0xFFB60700, L"vcvt.f32.f16 q0, d0" },
	{ mode::THUMB, 0, 0xEEB20A61, L"vcvtb.f32.f16 s0, s3" },
	{ mode::THUMB, 0, 0xEE800B01, L"vdiv.f64 d0, d0, d1" },
	{ mode::THUMB, 0, 0xEEA02B90, L"vdup.32 q8, r2" },
	{ mode::THUMB, 0, 0xFF4281F0, L"veor q12, q9, q8" },
	{ mode::THUMB, 0, 0xEFB00C42, L"vext.32 q0, q0, q1, #3" },
	{ mode::THUMB, 0, 0xEEA00A81, L"vfma.f32 s0, s1, s2" },
	{ mode::THUMB, 0, 0xEEA30AC4, L"vfms.f32 s0, s7, s8" },
	{ mode::THUMB, 0, 0xEEDCEB63, L"vfnma.f64 d30, d12, d19" },
	{ mode::THUMB, 0, 0xEEDDEA8F, L"vfnms.f32 s29, s27, s30" },
	{ mode::THUMB, 0, 0xFF400042, L"vhadd.u8 q8, q0, q1" },
	{ mode::THUMB, 0, 0xEF100242, L"vhsub.s16 q0, q0, q1" },
	{ mode::THUMB, 0, 0xF9E1283F, L"vld1.32 {d18[0]}, [r1:32]" },
	{ mode::THUMB, 0, 0xF9A105CF, L"vld2.16 {d0[3], d1[3]}, [r1]" },
	{ mode::THUMB, 0, 0xF965550D, L"vld3.8 {d21, d23, d25}, [r5]!" },
	{ mode::THUMB, 0, 0xF9A11BCF, L"vld4.32 {d1[1], d3[1], d5[1], d7[1]}, [r1]" },
	{ mode::THUMB, 0, 0xED3E6BD6, L"vldmdb lr!, {d6, d7, d8, d9, d10, d11, d12, d13, d14, d15, d16, d17, d18, d19, d20, d21}" },
	{ mode::THUMB, 0, 0xECB11A01, L"vldmia r1!, {s2}" },
	{ mode::THUMB, 0, 0xED9F0A06, L"vldr s0, loc_4005C4" },
	{ mode::THUMB, 0, 0xEF91046A, L"vmls.i16 d0, d1, d2[3]" },
	{ mode::THUMB, 0, 0xEF6426E2, L"vmax.s32 q9, q10, q9" },
	{ mode::THUMB, 0, 0xEF5666F0, L"vmin.s16 q11, q11, q8" },
	{ mode::THUMB, 0, 0xEF6629E0, L"vmla.i32 q9, q11, q8" },
	{ mode::THUMB, 0, 0xFFC488A2, L"vmlal.u8 q12, d20, d18" },
	{ mode::THUMB, 0, 0xEF920A03, L"vmlsl.s16 q0, d2, d3" },
	{ mode::THUMB, 0, 0xEEB03A42, L"vmov.f32 s6, s4" },
	{ mode::THUMB, 0, 0xEF888A14, L"vmovl.s8 q4, d4" },
	{ mode::THUMB, 0, 0xFFF66226, L"vmovn.i32 d22, q11" },
	{ mode::THUMB, 0, 0xEEF1FA10, L"vmrs apsr_nzcv, fpscr" },
	{ mode::THUMB, 0, 0xFF000DF2, L"vmul.f32 q0, q8, q9" },
	{ mode::THUMB, 0, 0xEFE10CA0, L"vmull.s32 q8, d17, d16" },
	{ mode::THUMB, 0, 0xFFF085E6, L"vmvn q12, q11" },
	{ mode::THUMB, 0, 0xFFB103C0, L"vneg.s8 q0, q0" },
	{ mode::THUMB, 0, 0xEE124ACA, L"vnmla.f32 s8, s5, s20" },
	{ mode::THUMB, 0, 0xEE200A60, L"vnmul.f32 s0, s0, s1" },
	{ mode::THUMB, 0, 0xEF300152, L"vorn q0, q0, q1" },
	{ mode::THUMB, 0, 0xEF6021F0, L"vorr q9, q8, q8" },
	{ mode::THUMB, 0, 0xFFB40642, L"vpadal.s16 q0, q1" },
	{ mode::THUMB, 0, 0xEF100B11, L"vpadd.i16 d0, d0, d1" },
	{ mode::THUMB, 0, 0xFFB002C0, L"vpaddl.u8 q0, q0" },
	{ mode::THUMB, 0, 0xEF600AA1, L"vpmax.s32 d16, d16, d17" },
	{ mode::THUMB, 0, 0xFF400A11, L"vpmin.u8 d16, d0, d1" },
	{ mode::THUMB, 0, 0xECBD8B08, L"vpop {d8, d9, d10, d11}" },
	{ mode::THUMB, 0, 0xED2D8B08, L"vpush {d8, d9, d10, d11}" },
	{ mode::THUMB, 0, 0xFFF40740, L"vqabs.s16 q8, q0" },
	{ mode::THUMB, 0, 0xEF3000D0, L"vqadd.s64 q0, q8, q0" },
	{ mode::THUMB, 0, 0xEFA20903, L"vqdmlal.s32 q0, d2, d3" },
	{ mode::THUMB, 0, 0xEF92074B, L"vqdmlsl.s16 q0, d2, d3[1]" },
	{ mode::THUMB, 0, 0xEF500B42, L"vqdmulh.s16 q8, q0, q1" },
	{ mode::THUMB, 0, 0xEF900D01, L"vqdmull.s16 q0, d0, d1" },
	{ mode::THUMB, 0, 0xFFB20280, L"vqmovn.s16 d0, q0" },
	{ mode::THUMB, 0, 0xFFB20240, L"vqmovun.s16 d0, q0" },
	{ mode::THUMB, 0, 0xFFB407E0, L"vqneg.s16 q0, q8" },
	{ mode::THUMB, 0, 0xFF100BC2, L"vqrdmulh.s16 q0, q8, q1" },
	{ mode::THUMB, 0, 0xFF220550, L"vqrshl.u32 q0, q0, q1" },
	{ mode::THUMB, 0, 0xFF9D0950, L"vqrshrn.u32 d0, q0, #3" },
	{ mode::THUMB, 0, 0xFF8A0850, L"vqrshrun.s16 d0, q0, #6" },
	{ mode::THUMB, 0, 0xFF8B0750, L"vqshl.u8 q0, q0, #3" },
	{ mode::THUMB, 0, 0xFF920650, L"vqshlu.s16 q0, q0, #2" },
	{ mode::THUMB, 0, 0xEF950910, L"vqshrn.s32 d0, q0, #0xb" },
	{ mode::THUMB, 0, 0xFF8F0810, L"vqshrun.s16 d0, q0, #1" },
	{ mode::THUMB, 0, 0xEF100252, L"vqsub.s16 q0, q0, q1" },
	{ mode::THUMB, 0, 0xFF900402, L"vraddhn.i32 d0, q0, q1" },
	{ mode::THUMB, 0, 0xFFFB0540, L"vrecpe.f32 q8, q0" },
	{ mode::THUMB, 0, 0xEF402F70, L"vrecps.f32 q9, q0, q8" },
	{ mode::THUMB, 0, 0xFFB00100, L"vrev16.8 d0, d0" },
	{ mode::THUMB, 0, 0xFFB400C0, L"vrev32.16 q0, q0" },
	{ mode::THUMB, 0, 0xFFF02062, L"vrev64.8 q9, q9" },
	{ mode::THUMB, 0, 0xFF0001C2, L"vrhadd.u8 q0, q8, q1" },
	{ mode::THUMB, 0, 0xFF120540, L"vrshl.u16 q0, q0, q1" },
	{ mode::THUMB, 0, 0xFFB90250, L"vrshr.u32 q0, q0, #7" },
	{ mode::THUMB, 0, 0xEF970850, L"vrshrn.i32 d0, q0, #9" },
	{ mode::THUMB, 0, 0xFFBB04E0, L"vrsqrte.u32 q0, q8" },
	{ mode::THUMB, 0, 0xEF622FF0, L"vrsqrts.f32 q9, q9, q8" },
	{ mode::THUMB, 0, 0xEF9F03D2, L"vrsra.s64 q0, q1, #0x21" },
	{ mode::THUMB, 0, 0xFF800602, L"vrsubhn.i16 d0, q0, q1" },
	{ mode::THUMB, 0, 0xEFE30570, L"vshl.i32 q8, q8, #3" },
	{ mode::THUMB, 0, 0xEF950A10, L"vshll.s16 q0, d0, #5" },
	{ mode::THUMB, 0, 0xFF9D0050, L"vshr.u16 q0, q0, #3" },
	{ mode::THUMB, 0, 0xEFDC1832, L"vshrn.i32 d17, q9, #4" },
	{ mode::THUMB, 0, 0xFFA40552, L"vsli.32 q0, q1, #4" },
	{ mode::THUMB, 0, 0xEEF10BC0, L"vsqrt.f64 d16, d0" },
	{ mode::THUMB, 0, 0xFFCF0178, L"vsra.u8 q8, q12, #1" },
	{ mode::THUMB, 0, 0xFFBC0452, L"vsri.32 q0, q1, #4" },
	{ mode::THUMB, 0, 0xF9444A8D, L"vst1.32 {d20, d21}, [r4]!" },
	{ mode::THUMB, 0, 0xF940034F, L"vst2.16 {d16, d17, d18, d19}, [r0]" },
	{ mode::THUMB, 0, 0xF98016EF, L"vst3.16 {d1[3], d3[3], d5[3]}, [r0]" },
	{ mode::THUMB, 0, 0xF945110D, L"vst4.8 {d17, d19, d21, d23}, [r5]!" },
	{ mode::THUMB, 0, 0xED270B08, L"vstmdb r7!, {d0, d1, d2, d3}" },
	{ mode::THUMB, 0, 0xECA00A01, L"vstmia r0!, {s0}" },
	{ mode::THUMB, 0, 0xEDCD5B12, L"vstr d21, [sp,#0x48]" },
	{ mode::THUMB, 0, 0xFF100842, L"vsub.i16 q0, q0, q1" },
	{ mode::THUMB, 0, 0xEFA00602, L"vsubhn.i64 d0, q0, q1" },
	{ mode::THUMB, 0, 0xEFA00201, L"vsubl.s32 q0, d0, d1" },
	{ mode::THUMB, 0, 0xFF800302, L"vsubw.u8 q0, q0, d2" },
	{ mode::THUMB, 0, 0xFFB00B04, L"vtbl.8 d0, {d0, d1, d2, d3}, d4" },
	{ mode::THUMB, 0, 0xFFB10842, L"vtbx.8 d0, {d1}, d2" },
	{ mode::THUMB, 0, 0xFFB20081, L"vtrn.8 d0, d1" },
	{ mode::THUMB, 0, 0xEF020850, L"vtst.8 q0, q1, q0" },
	{ mode::THUMB, 0, 0xFFB60142, L"vuzp.16 q0, q1" },
	{ mode::THUMB, 0, 0xFFBA01C2, L"vzip.32 q0, q1" },
	{ mode::ARM, 0, 0xEE60FB18, nullptr },
	{ mode::ARM, 0, 0xEEEE9ABE, nullptr },
	{ mode::ARM, 0, 0xEEC22B1D, nullptr },
	{ mode::THUMB, 0, 0xEAE74ECE, nullptr },
	{ mode::THUMB, 0, 0xEC19A9DB, nullptr },
	{ mode::ARM, 0, 0xEC5B4A2D, nullptr },
	{ mode::ARM, 0, 0xEE214B57, nullptr },
	{ mode::THUMB, 0, 0xEF2EF7E0, nullptr },
	{ mode::THUMB, 0, 0xEF33ECA1, nullptr },
	{ mode::THUMB, 0, 0xEBF9EEB6, nullptr },
	{ mode::THUMB, 0, 0xB7AE, nullptr },
	{ mode::THUMB, 0, 0xB8E3, nullptr },
	{ mode::THUMB, 0, 0xB818, nullptr },
	{ mode::THUMB, 0, 0xB600, nullptr },
	{ mode::THUMB, 0, 0xB85D, nullptr },
	{ mode::THUMB, 0x08, 0x1888, L"addeq r0, r1, r2" },
	{ mode::THUMB, 0x18, 0xEB010002, L"addne.w r0, r1, r2" },
	{ mode::THUMB, 0x88, 0x4770, L"bxhi lr" },
	{ mode::THUMB, 0x08, 0x2001, L"moveq r0, #1" },
	{ mode::THUMB, 0x08, 0xEE300A20, L"vaddeq.f32 s0, s0, s1" },
	{ mode::THUMB, 0x08, 0xEF222844, L"vaddeq.i32 q1, q1, q2" },
	{ mode::THUMB, 0x08, 0x0008, L"movs r0, r1" },
	{ mode::THUMB, 0x18, 0xBD10, L"popne {r4, pc}" },
};

const int32_t arm32::text_case_count = sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] );

const arm32::flow_case arm32::flow_cases [ ] = {
	{ mode::ARM, 0xE12FFF1E, flow::RETURN, 0, 0 },
	{ mode::ARM, 0xE8BD8010, flow::RETURN, 0, 0 },
	{ mode::ARM, 0xE49DF004, flow::RETURN, 0, 0 },
	{ mode::ARM, 0xE1A0F00E, flow::RETURN, 0, 0 },
	{ mode::ARM, 0xE25EF004, flow::RETURN, 0, 0 },
	{ mode::ARM, 0x012FFF1E, flow::RETURN, 0, 0 },
	{ mode::ARM, 0xEB000010, flow::CALL, 0x400048, 0 },
	{ mode::ARM, 0xFA000002, flow::CALL, 0x400010, 0 },
	{ mode::ARM, 0xE12FFF33, flow::CALL, 0, 0 },
	{ mode::ARM, 0xEA000020, flow::JUMP, 0x400088, 0 },
	{ mode::ARM, 0x0A000004, flow::BRANCH, 0x400018, 0 },
	{ mode::ARM, 0xE12FFF13, flow::JUMP, 0, 0 },
	{ mode::ARM, 0xE79FF100, flow::JUMP, 0, 0 },
	{ mode::ARM, 0x908FF100, flow::BRANCH, 0, 0 },
	{ mode::ARM, 0xE59FF008, flow::JUMP, 0, 0x400010 },
	{ mode::ARM, 0xE59F0008, flow::NONE, 0, 0x400010 },
	{ mode::ARM, 0xE28F0010, flow::NONE, 0, 0x400018 },
	{ mode::ARM, 0xED9F0B02, flow::NONE, 0, 0x400010 },
	{ mode::ARM, 0xE7F000F0, flow::STOP, 0, 0 },
	{ mode::ARM, 0xE0800001, flow::NONE, 0, 0 },
	{ mode::THUMB, 0x4770, flow::RETURN, 0, 0 },
	{ mode::THUMB, 0xBD10, flow::RETURN, 0, 0 },
	{ mode::THUMB, 0x46F7, flow::RETURN, 0, 0 },
	{ mode::THUMB, 0xE8BD8010, flow::RETURN, 0, 0 },
	{ mode::THUMB, 0xF85DFB04, flow::RETURN, 0, 0 },
	{ mode::THUMB, 0xF000F808, flow::CALL, 0x400014, 0 },
	{ mode::THUMB, 0xF000E800, flow::CALL, 0x400004, 0 },
	{ mode::THUMB, 0x4798, flow::CALL, 0, 0 },
	{ mode::THUMB, 0xD003, flow::BRANCH, 0x40000A, 0 },
	{ mode::THUMB, 0xF0008000, flow::BRANCH, 0x400004, 0 },
	{ mode::THUMB, 0xB118, flow::BRANCH, 0x40000A, 0 },
	{ mode::THUMB, 0xE004, flow::JUMP, 0x40000C, 0 },
	{ mode::THUMB, 0xF000B800, flow::JUMP, 0x400004, 0 },
	{ mode::THUMB, 0xE8DFF000, flow::JUMP, 0, 0 },
	{ mode::THUMB, 0xE8DFF010, flow::JUMP, 0, 0 },
	{ mode::THUMB, 0x4487, flow::JUMP, 0, 0 },
	{ mode::THUMB, 0xF85FF004, flow::JUMP, 0, 0x400000 },
	{ mode::THUMB, 0x4802, flow::NONE, 0, 0x40000C },
	{ mode::THUMB, 0xA002, flow::NONE, 0, 0x40000C },
	{ mode::THUMB, 0xF20F0010, flow::NONE, 0, 0x400014 },
	{ mode::THUMB, 0xDE00, flow::STOP, 0, 0 },
};

const int32_t arm32::flow_case_count = sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] );

const arm32::block_case arm32::block_cases [ ] = {
	{ 0xBF08, 0x08, L"it eq" },
	{ 0x4608, 0x00, L"moveq r0, r1" },
	{ 0xBF14, 0x14, L"ite ne" },
	{ 0x4408, 0x08, L"addne r0, r1" },
	{ 0x3801, 0x00, L"subeq r0, #1" },
	{ 0xBF81, 0x81, L"itttt hi" },
	{ 0x2001, 0x82, L"movhi r0, #1" },
	{ 0x0088, 0x84, L"lslhi r0, r1, #2" },
	{ 0x6848, 0x88, L"ldrhi r0, [r1,#4]" },
	{ 0xE00B, 0x00, L"bhi loc_40002C" },
	{ 0x2000, 0x00, L"movs r0, #0" },
	{ 0xBF18, 0x18, L"it ne" },
	{ 0xF1010001, 0x00, L"addne.w r0, r1, #1" },
	{ 0xBF0C, 0x0C, L"ite eq" },
	{ 0x2001, 0x18, L"moveq r0, #1" },
	{ 0x2000, 0x00, L"movne r0, #0" },
};

const int32_t arm32::block_case_count = sizeof ( block_cases ) / sizeof ( block_cases [ 0 ] );

bool arm32::test_name ( void* context, uint64_t address, wchar_t* out, int32_t room ) {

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

bool arm32::decode_word ( mode state, uint32_t code, uint64_t address, uint8_t it, instruction& out ) {

	uint8_t bytes [ 4 ] = { };
	size_t size = 4;

	if ( state == mode::ARM ) {

		bytes [ 0 ] = static_cast < uint8_t > ( code );
		bytes [ 1 ] = static_cast < uint8_t > ( code >> 8 );
		bytes [ 2 ] = static_cast < uint8_t > ( code >> 16 );
		bytes [ 3 ] = static_cast < uint8_t > ( code >> 24 );

	} else if ( code > 0xFFFF ) {

		bytes [ 0 ] = static_cast < uint8_t > ( code >> 16 );
		bytes [ 1 ] = static_cast < uint8_t > ( code >> 24 );
		bytes [ 2 ] = static_cast < uint8_t > ( code );
		bytes [ 3 ] = static_cast < uint8_t > ( code >> 8 );

	} else {

		bytes [ 0 ] = static_cast < uint8_t > ( code );
		bytes [ 1 ] = static_cast < uint8_t > ( code >> 8 );
		size = 2;

	}

	return decode ( bytes, size, address, state, it, out );

}

int32_t arm32::self_test ( wchar_t* report, int32_t room ) {

	text_line out = { report, room, 0 };
	int32_t failures = 0;
	int32_t passed = 0;

	if ( report && room > 0 )
		report [ 0 ] = 0;

	auto fail = [ & ] ( uint32_t code, const wchar_t* got, const wchar_t* want ) {

		failures++;

		if ( !report )
			return;

		out.put ( L"fail " );
		put_hex ( out, code, true );
		out.put ( L": got \"" );
		out.put ( got );
		out.put ( L"\" want \"" );
		out.put ( want ? want : L"(bad)" );
		out.put ( L"\"\n" );

	};

	for ( int32_t i = 0; i < text_case_count; i++ ) {

		const text_case& item = text_cases [ i ];
		instruction ins;
		wchar_t text [ 160 ];
		uint64_t address = test_base + static_cast < uint64_t > ( i ) * 4;
		bool ok = decode_word ( item.state, item.code, address, item.it, ins );

		format_text ( ins, text, 160, test_name, nullptr );

		if ( item.text ? ( ok && base::same_text ( text, item.text ) ) : !ok ) {

			passed++;

			continue;

		}

		fail ( item.code, ok ? text : L"(bad)", item.text );

	}

	for ( int32_t i = 0; i < flow_case_count; i++ ) {

		const flow_case& item = flow_cases [ i ];
		instruction ins;
		uint64_t reference = 0;
		bool ok = decode_word ( item.state, item.code, test_base, 0, ins );
		bool referenced = ins.memory_target ( reference );

		if ( ok && ins.control == item.control && ins.target ( ) == item.target && ins.direct ( ) == ( item.target != 0 ) && ( item.reference ? referenced && reference == item.reference : !referenced ) ) {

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

	uint8_t it = 0;
	uint64_t address = test_base;

	for ( int32_t i = 0; i < block_case_count; i++ ) {

		const block_case& item = block_cases [ i ];
		instruction ins;
		wchar_t text [ 160 ];
		bool ok = decode_word ( mode::THUMB, item.code, address, it, ins );

		format_text ( ins, text, 160, test_name, nullptr );
		address += item.code > 0xFFFF ? 4 : 2;
		it = ins.it;

		if ( ok && ins.it == item.it && base::same_text ( text, item.text ) ) {

			passed++;

			continue;

		}

		fail ( item.code, ok ? text : L"(bad)", item.text );

	}

	if ( report ) {

		out.put ( L"arm32: " );
		put_decimal ( out, static_cast < uint64_t > ( passed ) );
		out.put ( L" passed, " );
		put_decimal ( out, static_cast < uint64_t > ( failures ) );
		out.put ( L" failed\n" );

	}

	return failures;

}
