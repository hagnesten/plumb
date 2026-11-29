#include "x86/assembler16_tests/assembler16_tests.h"
#include "x86/tests/tests.h"
#include "x86/printer/printer.h"
#include "x86/decoder/decoder.h"

const x86::asm16_case x86::asm16_cases [ ] = {
	{ L"mov ax, 1234h", 0x100, 0, "B8 34 12" },
	{ L"mov al, 5", 0x100, 0, "B0 05" },
	{ L"mov ah, 0x4C", 0x100, 0, "B4 4C" },
	{ L"mov eax, 12345678h", 0x100, 0, "66 B8 78 56 34 12" },
	{ L"mov ax, [bx]", 0x100, 0, "8B 07" },
	{ L"mov ax, [bx+si]", 0x100, 0, "8B 00" },
	{ L"mov ax, [bx+di+4]", 0x100, 0, "8B 41 04" },
	{ L"mov ax, [bp+si-2]", 0x100, 0, "8B 42 FE" },
	{ L"mov ax, [bp+di+1234h]", 0x100, 0, "8B 83 34 12" },
	{ L"mov ax, [si]", 0x100, 0, "8B 04" },
	{ L"mov ax, [di+80h]", 0x100, 0, "8B 85 80 00" },
	{ L"mov ax, [bp]", 0x100, 0, "8B 46 00" },
	{ L"mov ax, [bx-1]", 0x100, 0, "8B 47 FF" },
	{ L"mov ax, [bx+0FFFFh]", 0x100, 0, "8B 47 FF" },
	{ L"mov ax, [1234h]", 0x100, 0, "A1 34 12" },
	{ L"mov bx, [1234h]", 0x100, 0, "8B 1E 34 12" },
	{ L"mov [1234h], al", 0x100, 0, "A2 34 12" },
	{ L"mov word ptr [bx], 5", 0x100, 0, "C7 07 05 00" },
	{ L"mov byte ptr es:[di], 0", 0x100, 0, "26 C6 05 00" },
	{ L"mov ax, es:[bx]", 0x100, 0, "26 8B 07" },
	{ L"mov ax, [es:bx]", 0x100, 0, "26 8B 07" },
	{ L"mov ax, cs:[1234h]", 0x100, 0, "2E A1 34 12" },
	{ L"mov ax, ss:[bp+4]", 0x100, 0, "36 8B 46 04" },
	{ L"mov dx, ds:[si]", 0x100, 0, "3E 8B 14" },
	{ L"mov ax, fs:[bx]", 0x100, 0, "64 8B 07" },
	{ L"mov ax, gs:[bx]", 0x100, 0, "65 8B 07" },
	{ L"MOV DS, AX", 0x100, 0, "8E D8" },
	{ L"mov es, bx", 0x100, 0, "8E C3" },
	{ L"mov ss, word ptr [bp+2]", 0x100, 0, "8E 56 02" },
	{ L"mov ax, cs", 0x100, 0, "8C C8" },
	{ L"mov word ptr [bx], ds", 0x100, 0, "8C 1F" },
	{ L"mov eax, cr0", 0x100, 0, "0F 20 C0" },
	{ L"mov cr3, eax", 0x100, 0, "0F 22 D8" },
	{ L"mov dr7, ebx", 0x100, 0, "0F 23 FB" },
	{ L"mov eax, [bx]", 0x100, 0, "66 8B 07" },
	{ L"mov ax, [eax]", 0x100, 0, "67 8B 00" },
	{ L"mov ax, [esp+8]", 0x100, 0, "67 8B 44 24 08" },
	{ L"mov eax, [ebx+ecx*4+10h]", 0x100, 0, "66 67 8B 44 8B 10" },
	{ L"mov ax, [12345678h]", 0x100, 0, "67 A1 78 56 34 12" },
	{ L"lea ax, [eax+eax*2]", 0x100, 0, "67 8D 04 40" },
	{ L"lea si, [bp+di+2]", 0x100, 0, "8D 73 02" },
	{ L"les bx, [1234h]", 0x100, 0, "C4 1E 34 12" },
	{ L"lds si, [bp+4]", 0x100, 0, "C5 76 04" },
	{ L"lss sp, [1234h]", 0x100, 0, "0F B2 26 34 12" },
	{ L"les ebx, fword ptr [1234h]", 0x100, 0, "66 C4 1E 34 12" },
	{ L"add ax, 1234h", 0x100, 0, "05 34 12" },
	{ L"add al, 10h", 0x100, 0, "04 10" },
	{ L"add bx, -1", 0x100, 0, "83 C3 FF" },
	{ L"add bx, 0FFFFh", 0x100, 0, "81 C3 FF FF" },
	{ L"sub word ptr [bp-2], 1", 0x100, 0, "83 6E FE 01" },
	{ L"cmp cl, 0Ah", 0x100, 0, "80 F9 0A" },
	{ L"xor ax, ax", 0x100, 0, "31 C0" },
	{ L"or ah, [bx]", 0x100, 0, "0A 27" },
	{ L"and byte ptr [si], 7Fh", 0x100, 0, "80 24 7F" },
	{ L"adc dx, 0", 0x100, 0, "83 D2 00" },
	{ L"test al, 1", 0x100, 0, "A8 01" },
	{ L"test word ptr [1234h], 1", 0x100, 0, "F7 06 34 12 01 00" },
	{ L"test bx, cx", 0x100, 0, "85 CB" },
	{ L"xchg ax, cx", 0x100, 0, "91" },
	{ L"xchg bx, cx", 0x100, 0, "87 D9" },
	{ L"xchg [bx], al", 0x100, 0, "86 07" },
	{ L"inc ax", 0x100, 0, "40" },
	{ L"dec di", 0x100, 0, "4F" },
	{ L"inc byte ptr [bx]", 0x100, 0, "FE 07" },
	{ L"inc eax", 0x100, 0, "66 40" },
	{ L"neg ax", 0x100, 0, "F7 D8" },
	{ L"mul bl", 0x100, 0, "F6 E3" },
	{ L"idiv word ptr [bx]", 0x100, 0, "F7 3F" },
	{ L"imul ax, bx, -2", 0x100, 0, "6B C3 FE" },
	{ L"imul ax, bx, 1234h", 0x100, 0, "69 C3 34 12" },
	{ L"imul ax, bx", 0x100, 0, "0F AF C3" },
	{ L"shl ax, 1", 0x100, 0, "D1 E0" },
	{ L"shl ax, 4", 0x100, 0, "C1 E0 04" },
	{ L"shr dx, cl", 0x100, 0, "D3 EA" },
	{ L"sar byte ptr [bx], 1", 0x100, 0, "D0 3F" },
	{ L"rcl word ptr [bp+6], cl", 0x100, 0, "D3 56 06" },
	{ L"movzx ax, al", 0x100, 0, "0F B6 C0" },
	{ L"movsx eax, word ptr [bx]", 0x100, 0, "66 0F BF 07" },
	{ L"push ax", 0x100, 0, "50" },
	{ L"push es", 0x100, 0, "06" },
	{ L"push cs", 0x100, 0, "0E" },
	{ L"push fs", 0x100, 0, "0F A0" },
	{ L"pop ds", 0x100, 0, "1F" },
	{ L"pop ss", 0x100, 0, "17" },
	{ L"pop gs", 0x100, 0, "0F A9" },
	{ L"push 1234h", 0x100, 0, "68 34 12" },
	{ L"push -1", 0x100, 0, "6A FF" },
	{ L"push word ptr [bx+2]", 0x100, 0, "FF 77 02" },
	{ L"pop word ptr [1234h]", 0x100, 0, "8F 06 34 12" },
	{ L"push eax", 0x100, 0, "66 50" },
	{ L"pusha", 0x100, 0, "60" },
	{ L"popad", 0x100, 0, "66 61" },
	{ L"pushf", 0x100, 0, "9C" },
	{ L"jmp 105h", 0x100, 0, "EB 03" },
	{ L"jmp 1000h", 0x100, 0, "E9 FD 0E" },
	{ L"jmp near 102h", 0x100, 0, "E9 FF FF" },
	{ L"jmp short 180h", 0x100, 0, "EB 7E" },
	{ L"call 200h", 0x100, 0, "E8 FD 00" },
	{ L"call 0", 0x100, 0, "E8 FD FE" },
	{ L"je 110h", 0x100, 0, "74 0E" },
	{ L"jne 300h", 0x100, 0, "0F 85 FC 01" },
	{ L"jl 100h", 0x100, 0, "7C FE" },
	{ L"loop 100h", 0x100, 0, "E2 FE" },
	{ L"loopnz 104h", 0x100, 0, "E0 02" },
	{ L"jcxz 120h", 0x100, 0, "E3 1E" },
	{ L"jecxz 100h", 0x100, 0, "67 E3 FD" },
	{ L"jmp 10105h", 0x10100, 0x10000, "EB 03" },
	{ L"jmp 105h", 0x10100, 0x10000, "EB 03" },
	{ L"jmp 10005h", 0x1FFFE, 0x10000, "EB 05" },
	{ L"call 10010h", 0x1FFFD, 0x10000, "E8 10 00" },
	{ L"jmp 1FFF0h", 0x10002, 0x10000, "EB EC" },
	{ L"jmp 18000h", 0x10000, 0x10000, "E9 FD 7F" },
	{ L"jmp 18100h", 0x10000, 0x10000, "E9 FD 80" },
	{ L"jne 10000h", 0x1FFF0, 0x10000, "75 0E" },
	{ L"jne 10100h", 0x1FFF0, 0x10000, "0F 85 0C 01" },
	{ L"jmp far 0F000h:0E05Bh", 0x100, 0, "EA 5B E0 00 F0" },
	{ L"call far 1234h:5678h", 0x100, 0, "9A 78 56 34 12" },
	{ L"jmp far 0:7C00h", 0x100, 0, "EA 00 7C 00 00" },
	{ L"jmp far 8:12345678h", 0x100, 0, "66 EA 78 56 34 12 08 00" },
	{ L"call far [bx]", 0x100, 0, "FF 1F" },
	{ L"jmp far [1234h]", 0x100, 0, "FF 2E 34 12" },
	{ L"jmp dword ptr cs:[1234h]", 0x100, 0, "2E FF 2E 34 12" },
	{ L"call word ptr [bx]", 0x100, 0, "FF 17" },
	{ L"jmp word ptr cs:[bx+1234h]", 0x100, 0, "2E FF A7 34 12" },
	{ L"jmp ax", 0x100, 0, "FF E0" },
	{ L"call fword ptr [1234h]", 0x100, 0, "66 FF 1E 34 12" },
	{ L"retf", 0x100, 0, "CB" },
	{ L"retf 2", 0x100, 0, "CA 02 00" },
	{ L"ret 4", 0x100, 0, "C2 04 00" },
	{ L"ret", 0x100, 0, "C3" },
	{ L"iret", 0x100, 0, "CF" },
	{ L"int 21h", 0x100, 0, "CD 21" },
	{ L"int 3", 0x100, 0, "CD 03" },
	{ L"int3", 0x100, 0, "CC" },
	{ L"into", 0x100, 0, "CE" },
	{ L"rep movsb", 0x100, 0, "F3 A4" },
	{ L"rep stosw", 0x100, 0, "F3 AB" },
	{ L"repne scasb", 0x100, 0, "F2 AE" },
	{ L"repe cmpsw", 0x100, 0, "F3 A7" },
	{ L"rep movsd", 0x100, 0, "F3 66 A5" },
	{ L"lodsb", 0x100, 0, "AC" },
	{ L"lods byte ptr cs:[si]", 0x100, 0, "2E AC" },
	{ L"movs word ptr es:[di], word ptr cs:[si]", 0x100, 0, "2E A5" },
	{ L"rep movs byte ptr es:[di], byte ptr [si]", 0x100, 0, "F3 A4" },
	{ L"cmps byte ptr ss:[si], byte ptr es:[di]", 0x100, 0, "36 A6" },
	{ L"outs dx, byte ptr es:[si]", 0x100, 0, "26 6E" },
	{ L"ins word ptr es:[di], dx", 0x100, 0, "6D" },
	{ L"xlat byte ptr cs:[bx]", 0x100, 0, "2E D7" },
	{ L"lods byte ptr [esi]", 0x100, 0, "67 AC" },
	{ L"enter 4, 0", 0x100, 0, "C8 04 00 00" },
	{ L"leave", 0x100, 0, "C9" },
	{ L"in al, 60h", 0x100, 0, "E4 60" },
	{ L"out 64h, al", 0x100, 0, "E6 64" },
	{ L"out dx, ax", 0x100, 0, "EF" },
	{ L"in eax, dx", 0x100, 0, "66 ED" },
	{ L"aam", 0x100, 0, "D4 0A" },
	{ L"aad 10h", 0x100, 0, "D5 10" },
	{ L"lock inc word ptr [bx]", 0x100, 0, "F0 FF 07" },
	{ L"cbw", 0x100, 0, "98" },
	{ L"cwd", 0x100, 0, "99" },
	{ L"cli", 0x100, 0, "FA" },
	{ L"hlt", 0x100, 0, "F4" },
	{ L"lgdt [1234h]", 0x100, 0, "0F 01 16 34 12" },
	{ L"smsw ax", 0x100, 0, "0F 01 E0" },
	{ L"ltr ax", 0x100, 0, "0F 00 D8" },
	{ L"lar ax, bx", 0x100, 0, "0F 02 C3" },
	{ L"lsl ax, bx", 0x100, 0, "0F 03 C3" },
	{ L"arpl ax, cx", 0x100, 0, "63 C8" },
	{ L"bt ax, 5", 0x100, 0, "0F BA E0 05" },
	{ L"bts bx, ax", 0x100, 0, "0F AB C3" },
	{ L"bsf ax, bx", 0x100, 0, "0F BC C3" },
	{ L"shld bx, ax, 4", 0x100, 0, "0F A4 C3 04" },
	{ L"shrd bx, ax, cl", 0x100, 0, "0F AD C3" },
	{ L"bswap eax", 0x100, 0, "66 0F C8" },
	{ L"sete al", 0x100, 0, "0F 94 C0" },
	{ L"cmove ax, bx", 0x100, 0, "0F 44 C3" },
	{ L"xadd bx, ax", 0x100, 0, "0F C1 C3" },
	{ L"fld qword ptr [bx]", 0x100, 0, "DD 07" },
	{ L"fld tbyte ptr [1234h]", 0x100, 0, "DB 2E 34 12" },
	{ L"fstp dword ptr [bp-4]", 0x100, 0, "D9 5E FC" },
	{ L"fnstsw ax", 0x100, 0, "DF E0" },
	{ L"fnstcw word ptr [bp-2]", 0x100, 0, "D9 7E FE" },
	{ L"fldcw word ptr [bx]", 0x100, 0, "D9 2F" },
	{ L"fild word ptr [si]", 0x100, 0, "DF 04" },
	{ L"fadd dword ptr [bx]", 0x100, 0, "D8 07" },
	{ L"mov dx, message", 0x10100, 0x10000, "BA 20 01" },
	{ L"mov al, [message]", 0x10100, 0x10000, "A0 20 01" },
	{ L"mov si, [Message+2]", 0x10100, 0x10000, "8B 36 22 01" },
	{ L"jmp target", 0x10100, 0x10000, "EB 7E" },
	{ L"call target", 0x10100, 0x10000, "E8 7D 00" },
	{ L"call far target", 0x10100, 0x10000, "9A 80 01 00 10" },
	{ L"jmp far elsewhere", 0x10100, 0x10000, "EA 05 00 00 20" },
};

const int32_t x86::asm16_case_count = static_cast < int32_t > ( sizeof ( asm16_cases ) / sizeof ( asm16_cases [ 0 ] ) );

const x86::asm16_case x86::asm16_failures [ ] = {
	{ L"mov cs, ax", 0x100, 0, nullptr },
	{ L"pop cs", 0x100, 0, nullptr },
	{ L"mov ax, [bx+bp]", 0x100, 0, nullptr },
	{ L"mov ax, [si+di]", 0x100, 0, nullptr },
	{ L"mov ax, [ax]", 0x100, 0, nullptr },
	{ L"mov ax, [bx*2]", 0x100, 0, nullptr },
	{ L"mov ax, [bx+eax]", 0x100, 0, nullptr },
	{ L"mov [bx], [si]", 0x100, 0, nullptr },
	{ L"jmp short 1000h", 0x100, 0, nullptr },
	{ L"loop 1000h", 0x100, 0, nullptr },
	{ L"jmp 20000h", 0x100, 0, nullptr },
	{ L"add byte ptr [bx], 300", 0x100, 0, nullptr },
	{ L"mov al, 1234h", 0x100, 0, nullptr },
	{ L"inc [bx]", 0x100, 0, nullptr },
	{ L"int 256", 0x100, 0, nullptr },
	{ L"movs byte ptr ds:[di], byte ptr [si]", 0x100, 0, nullptr },
	{ L"bswap ax", 0x100, 0, nullptr },
	{ L"mov ax, cr0", 0x100, 0, nullptr },
	{ L"push al", 0x100, 0, nullptr },
	{ L"mov ax, es:bx", 0x100, 0, nullptr },
	{ L"mov ax, unknown_name", 0x100, 0, nullptr },
	{ L"frobnicate ax", 0x100, 0, nullptr },
	{ L"", 0x100, 0, nullptr },
};

const int32_t x86::asm16_failure_count = static_cast < int32_t > ( sizeof ( asm16_failures ) / sizeof ( asm16_failures [ 0 ] ) );

const uint8_t x86::asm16_sweep_opcodes [ 5 ] = { 0x8B, 0x8A, 0x89, 0x88, 0x8D };

bool x86::asm16_test_names::lookup ( const wchar_t* name, uint64_t& value ) {

	const wchar_t* const known [ 4 ] = { L"message", L"Message", L"target", L"elsewhere" };
	const uint64_t places [ 4 ] = { 0x10120, 0x10120, 0x10180, 0x20005 };

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( asm16_text_same ( name, known [ i ] ) ) {

			value = places [ i ];

			return true;

		}

	}

	return false;

}

bool x86::asm16_text_same ( const wchar_t* a, const wchar_t* b ) {

	int32_t i = 0;

	while ( a [ i ] && a [ i ] == b [ i ] )
		i++;

	return a [ i ] == b [ i ];

}

int32_t x86::asm16_round_trip ( const uint8_t* bytes, int32_t count, wchar_t* first, wchar_t* second, int32_t room ) {

	instruction ins;

	first [ 0 ] = 0;
	second [ 0 ] = 0;

	if ( !decode ( bytes, static_cast < size_t > ( count ), sixteen_base, mode::M16, 0, ins ) || ins.length != count )
		return -1;

	format_text ( ins, first, room, nullptr, ALWAYS_SIZE | PLAIN_RIP | SIGNED_IMM );

	uint8_t made [ 16 ];
	int32_t length = assemble16 ( first, sixteen_base, 0, 0, nullptr, made, 16, second, room );

	if ( length < 0 )
		return 0;

	instruction again;

	if ( !decode ( made, static_cast < size_t > ( length ), sixteen_base, mode::M16, 0, again ) || again.length != length )
		return 0;

	format_text ( again, second, room, nullptr, ALWAYS_SIZE | PLAIN_RIP | SIGNED_IMM );

	return asm16_text_same ( first, second ) ? 1 : 0;

}

int32_t x86::assembler16_self_test ( wchar_t* report, int32_t room ) {

	int32_t used = 0;
	int32_t failures = 0;
	int32_t passed = 0;
	int32_t trips = 0;
	int32_t skipped = 0;
	wchar_t first [ 200 ];
	wchar_t second [ 200 ];
	asm16_test_names names;

	prepare ( );

	if ( report && room > 0 )
		report [ 0 ] = 0;

	for ( int32_t i = 0; i < asm16_case_count; i++ ) {

		const asm16_case& item = asm16_cases [ i ];
		uint8_t want [ 16 ];
		uint8_t made [ 16 ];
		int32_t count = parse_bytes ( item.bytes, want, 16 );
		int32_t length = assemble16 ( item.text, item.address, item.code_base, item.code_base, &names, made, 16, first, 200 );
		bool ok = length == count;

		for ( int32_t k = 0; ok && k < count; k++ )
			ok = made [ k ] == want [ k ];

		if ( ok ) {

			passed++;

			continue;

		}

		failures++;
		report_ascii ( report, room, used, "FAIL asm16 \"" );
		report_text ( report, room, used, item.text );
		report_ascii ( report, room, used, "\" want " );
		report_ascii ( report, room, used, item.bytes );
		report_ascii ( report, room, used, " got" );

		if ( length < 0 ) {

			report_ascii ( report, room, used, " error " );
			report_text ( report, room, used, first );

		}

		for ( int32_t k = 0; k < length; k++ ) {

			wchar_t pair [ 4 ] = { L' ', L"0123456789ABCDEF" [ made [ k ] >> 4 ], L"0123456789ABCDEF" [ made [ k ] & 15 ], 0 };

			report_text ( report, room, used, pair );

		}

		report_ascii ( report, room, used, "\n" );

	}

	for ( int32_t i = 0; i < asm16_failure_count; i++ ) {

		const asm16_case& item = asm16_failures [ i ];
		uint8_t made [ 16 ];

		if ( assemble16 ( item.text, item.address, item.code_base, item.code_base, &names, made, 16, first, 200 ) < 0 && first [ 0 ] ) {

			passed++;

			continue;

		}

		failures++;
		report_ascii ( report, room, used, "FAIL asm16 accepted \"" );
		report_text ( report, room, used, item.text );
		report_ascii ( report, room, used, "\"\n" );

	}

	auto trip = [ & ] ( const uint8_t* bytes, int32_t count ) {

		int32_t result = asm16_round_trip ( bytes, count, first, second, 200 );

		if ( result < 0 ) {

			skipped++;

			return;

		}

		if ( result ) {

			passed++;
			trips++;

			return;

		}

		failures++;
		report_ascii ( report, room, used, "FAIL asm16 round trip \"" );
		report_text ( report, room, used, first );
		report_ascii ( report, room, used, "\" gave \"" );
		report_text ( report, room, used, second );
		report_ascii ( report, room, used, "\"\n" );

	};

	for ( int32_t i = 0; i < sixteen_case_count; i++ ) {

		const sixteen_case& item = sixteen_cases [ i ];
		uint8_t bytes [ 16 ];

		if ( item.bits != mode::M16 )
			continue;

		trip ( bytes, parse_bytes ( item.bytes, bytes, 16 ) );

	}

	for ( int32_t o = 0; o < 5; o++ ) {

		for ( int32_t mod = 0; mod < 4; mod++ ) {

			if ( mod == 3 && asm16_sweep_opcodes [ o ] == 0x8D )
				continue;

			for ( int32_t reg = 0; reg < 8; reg++ ) {

				for ( int32_t rm = 0; rm < 8; rm++ ) {

					uint8_t bytes [ 16 ];
					wchar_t expected [ 120 ];

					expected [ 0 ] = 0;
					trip ( bytes, modrm_case ( asm16_sweep_opcodes [ o ], 0, mod, reg, rm, bytes, expected ) );

				}

			}

		}

	}

	for ( int32_t prefix = 1; prefix < 7; prefix++ ) {

		for ( int32_t mod = 0; mod < 3; mod++ ) {

			for ( int32_t rm = 0; rm < 8; rm++ ) {

				uint8_t bytes [ 16 ];
				wchar_t expected [ 120 ];

				expected [ 0 ] = 0;
				trip ( bytes, modrm_case ( 0x8B, prefix, mod, ( rm + prefix ) & 7, rm, bytes, expected ) );

			}

		}

	}

	report_ascii ( report, room, used, "x86-16 assembler: " );
	report_number ( report, room, used, passed );
	report_ascii ( report, room, used, " passed (" );
	report_number ( report, room, used, trips );
	report_ascii ( report, room, used, " round trips), " );
	report_number ( report, room, used, failures );
	report_ascii ( report, room, used, " failed" );

	if ( skipped ) {

		report_ascii ( report, room, used, ", " );
		report_number ( report, room, used, skipped );
		report_ascii ( report, room, used, " undecodable skipped" );

	}

	return failures;

}
