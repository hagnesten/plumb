#include "x86/tests/tests.h"
#include "x86/printer/printer.h"

const x86::sixteen_case x86::sixteen_cases [ ] = {
	{ mode::M16, "8B 06 34 12", L"mov ax, word ptr [0x1234]" },
	{ mode::M16, "8B 06 05 00", L"mov ax, word ptr [5]" },
	{ mode::M16, "8B 46 00", L"mov ax, word ptr [bp]" },
	{ mode::M16, "8B 46 FE", L"mov ax, word ptr [bp-2]" },
	{ mode::M16, "8B 47 80", L"mov ax, word ptr [bx-0x80]" },
	{ mode::M16, "8B 44 7F", L"mov ax, word ptr [si+0x7F]" },
	{ mode::M16, "8B 86 00 80", L"mov ax, word ptr [bp-0x8000]" },
	{ mode::M16, "8B 87 FF FF", L"mov ax, word ptr [bx-1]" },
	{ mode::M16, "8B 80 00 00", L"mov ax, word ptr [bx+si]" },
	{ mode::M16, "8A 1F", L"mov bl, byte ptr [bx]" },
	{ mode::M16, "8A 0C", L"mov cl, byte ptr [si]" },
	{ mode::M16, "8A 55 FF", L"mov dl, byte ptr [di-1]" },
	{ mode::M16, "8A 76 06", L"mov dh, byte ptr [bp+6]" },
	{ mode::M16, "8A 3E 00 01", L"mov bh, byte ptr [0x100]" },
	{ mode::M16, "8A E0", L"mov ah, al" },
	{ mode::M16, "88 C4", L"mov ah, al" },
	{ mode::M16, "88 26 34 12", L"mov byte ptr [0x1234], ah" },
	{ mode::M16, "89 07", L"mov word ptr [bx], ax" },
	{ mode::M16, "89 46 FC", L"mov word ptr [bp-4], ax" },
	{ mode::M16, "89 C8", L"mov ax, cx" },
	{ mode::M16, "8B EC", L"mov bp, sp" },
	{ mode::M16, "8B E5", L"mov sp, bp" },
	{ mode::M16, "26 8B 07", L"mov ax, word ptr es:[bx]" },
	{ mode::M16, "2E 8B 07", L"mov ax, word ptr cs:[bx]" },
	{ mode::M16, "36 8B 07", L"mov ax, word ptr ss:[bx]" },
	{ mode::M16, "3E 8B 07", L"mov ax, word ptr ds:[bx]" },
	{ mode::M16, "64 8B 07", L"mov ax, word ptr fs:[bx]" },
	{ mode::M16, "65 8B 07", L"mov ax, word ptr gs:[bx]" },
	{ mode::M16, "36 8B 46 00", L"mov ax, word ptr ss:[bp]" },
	{ mode::M16, "2E A1 34 12", L"mov ax, word ptr cs:[0x1234]" },
	{ mode::M16, "26 A0 00 00", L"mov al, byte ptr es:[0]" },
	{ mode::M16, "26 C6 07 00", L"mov byte ptr es:[bx], 0" },
	{ mode::M16, "2E FF 2E 34 12", L"jmp dword ptr cs:[0x1234]" },
	{ mode::M16, "26 89 1D", L"mov word ptr es:[di], bx" },
	{ mode::M16, "66 8B 07", L"mov eax, dword ptr [bx]" },
	{ mode::M16, "66 B8 78 56 34 12", L"mov eax, 0x12345678" },
	{ mode::M16, "66 40", L"inc eax" },
	{ mode::M16, "66 50", L"push eax" },
	{ mode::M16, "66 0F B6 C0", L"movzx eax, al" },
	{ mode::M16, "66 C1 E0 04", L"shl eax, 4" },
	{ mode::M16, "66 33 C0", L"xor eax, eax" },
	{ mode::M16, "66 89 46 FC", L"mov dword ptr [bp-4], eax" },
	{ mode::M16, "67 8B 00", L"mov ax, word ptr [eax]" },
	{ mode::M16, "67 8B 04 24", L"mov ax, word ptr [esp]" },
	{ mode::M16, "67 8B 44 24 08", L"mov ax, word ptr [esp+8]" },
	{ mode::M16, "67 8B 05 78 56 34 12", L"mov ax, word ptr [0x12345678]" },
	{ mode::M16, "67 8B 04 8D 00 00 00 00", L"mov ax, word ptr [ecx*4]" },
	{ mode::M16, "67 8D 04 40", L"lea ax, [eax+eax*2]" },
	{ mode::M16, "67 66 8B 03", L"mov eax, dword ptr [ebx]" },
	{ mode::M16, "66 67 8B 43 10", L"mov eax, dword ptr [ebx+0x10]" },
	{ mode::M16, "05 34 12", L"add ax, 0x1234" },
	{ mode::M16, "04 10", L"add al, 0x10" },
	{ mode::M16, "80 C1 05", L"add cl, 5" },
	{ mode::M16, "80 C1 FF", L"add cl, -1" },
	{ mode::M16, "81 C3 34 12", L"add bx, 0x1234" },
	{ mode::M16, "81 C3 FF FF", L"add bx, 0xFFFF" },
	{ mode::M16, "83 C3 FF", L"add bx, -1" },
	{ mode::M16, "83 E8 01", L"sub ax, 1" },
	{ mode::M16, "83 F9 0A", L"cmp cx, 0xA" },
	{ mode::M16, "80 3E 34 12 00", L"cmp byte ptr [0x1234], 0" },
	{ mode::M16, "81 3E 34 12 FF FF", L"cmp word ptr [0x1234], 0xFFFF" },
	{ mode::M16, "3D 00 80", L"cmp ax, 0x8000" },
	{ mode::M16, "25 FF 00", L"and ax, 0xFF" },
	{ mode::M16, "0D 01 00", L"or ax, 1" },
	{ mode::M16, "35 FF FF", L"xor ax, 0xFFFF" },
	{ mode::M16, "2D 10 00", L"sub ax, 0x10" },
	{ mode::M16, "15 02 00", L"adc ax, 2" },
	{ mode::M16, "1D 02 00", L"sbb ax, 2" },
	{ mode::M16, "01 D8", L"add ax, bx" },
	{ mode::M16, "03 C3", L"add ax, bx" },
	{ mode::M16, "29 C8", L"sub ax, cx" },
	{ mode::M16, "31 C0", L"xor ax, ax" },
	{ mode::M16, "33 C0", L"xor ax, ax" },
	{ mode::M16, "21 D0", L"and ax, dx" },
	{ mode::M16, "09 C9", L"or cx, cx" },
	{ mode::M16, "39 D8", L"cmp ax, bx" },
	{ mode::M16, "3A C4", L"cmp al, ah" },
	{ mode::M16, "11 C8", L"adc ax, cx" },
	{ mode::M16, "19 C8", L"sbb ax, cx" },
	{ mode::M16, "A8 01", L"test al, 1" },
	{ mode::M16, "A9 00 80", L"test ax, 0x8000" },
	{ mode::M16, "F6 C4 01", L"test ah, 1" },
	{ mode::M16, "F7 06 34 12 01 00", L"test word ptr [0x1234], 1" },
	{ mode::M16, "85 C0", L"test ax, ax" },
	{ mode::M16, "84 C0", L"test al, al" },
	{ mode::M16, "40", L"inc ax" },
	{ mode::M16, "41", L"inc cx" },
	{ mode::M16, "47", L"inc di" },
	{ mode::M16, "48", L"dec ax" },
	{ mode::M16, "4F", L"dec di" },
	{ mode::M16, "50", L"push ax" },
	{ mode::M16, "53", L"push bx" },
	{ mode::M16, "55", L"push bp" },
	{ mode::M16, "5D", L"pop bp" },
	{ mode::M16, "5F", L"pop di" },
	{ mode::M16, "FF 06 34 12", L"inc word ptr [0x1234]" },
	{ mode::M16, "FE 07", L"inc byte ptr [bx]" },
	{ mode::M16, "FE 0F", L"dec byte ptr [bx]" },
	{ mode::M16, "FF 0F", L"dec word ptr [bx]" },
	{ mode::M16, "FF 36 34 12", L"push word ptr [0x1234]" },
	{ mode::M16, "8F 06 34 12", L"pop word ptr [0x1234]" },
	{ mode::M16, "68 34 12", L"push 0x1234" },
	{ mode::M16, "68 FF FF", L"push 0xFFFF" },
	{ mode::M16, "6A FF", L"push -1" },
	{ mode::M16, "6A 10", L"push 0x10" },
	{ mode::M16, "06", L"push es" },
	{ mode::M16, "07", L"pop es" },
	{ mode::M16, "0E", L"push cs" },
	{ mode::M16, "16", L"push ss" },
	{ mode::M16, "17", L"pop ss" },
	{ mode::M16, "1E", L"push ds" },
	{ mode::M16, "1F", L"pop ds" },
	{ mode::M16, "0F A0", L"push fs" },
	{ mode::M16, "0F A1", L"pop fs" },
	{ mode::M16, "0F A8", L"push gs" },
	{ mode::M16, "0F A9", L"pop gs" },
	{ mode::M16, "60", L"pusha" },
	{ mode::M16, "61", L"popa" },
	{ mode::M16, "66 60", L"pushad" },
	{ mode::M16, "66 61", L"popad" },
	{ mode::M16, "9C", L"pushf" },
	{ mode::M16, "9D", L"popf" },
	{ mode::M16, "66 9C", L"pushfd" },
	{ mode::M16, "66 9D", L"popfd" },
	{ mode::M16, "B0 41", L"mov al, 0x41" },
	{ mode::M16, "B0 FF", L"mov al, -1" },
	{ mode::M16, "B4 09", L"mov ah, 9" },
	{ mode::M16, "B4 4C", L"mov ah, 0x4C" },
	{ mode::M16, "B8 34 12", L"mov ax, 0x1234" },
	{ mode::M16, "B8 00 4C", L"mov ax, 0x4C00" },
	{ mode::M16, "BB 00 7C", L"mov bx, 0x7C00" },
	{ mode::M16, "BC 00 7C", L"mov sp, 0x7C00" },
	{ mode::M16, "BE 00 01", L"mov si, 0x100" },
	{ mode::M16, "BF FF FF", L"mov di, 0xFFFF" },
	{ mode::M16, "BA 10 00", L"mov dx, 0x10" },
	{ mode::M16, "B9 08 00", L"mov cx, 8" },
	{ mode::M16, "C6 06 34 12 01", L"mov byte ptr [0x1234], 1" },
	{ mode::M16, "C7 06 34 12 78 56", L"mov word ptr [0x1234], 0x5678" },
	{ mode::M16, "C7 46 FE 00 00", L"mov word ptr [bp-2], 0" },
	{ mode::M16, "A0 34 12", L"mov al, byte ptr [0x1234]" },
	{ mode::M16, "A1 34 12", L"mov ax, word ptr [0x1234]" },
	{ mode::M16, "A2 34 12", L"mov byte ptr [0x1234], al" },
	{ mode::M16, "A3 34 12", L"mov word ptr [0x1234], ax" },
	{ mode::M16, "66 A1 34 12", L"mov eax, dword ptr [0x1234]" },
	{ mode::M16, "8C D8", L"mov ax, ds" },
	{ mode::M16, "8C C0", L"mov ax, es" },
	{ mode::M16, "8C C8", L"mov ax, cs" },
	{ mode::M16, "8C D0", L"mov ax, ss" },
	{ mode::M16, "8C E0", L"mov ax, fs" },
	{ mode::M16, "8C E8", L"mov ax, gs" },
	{ mode::M16, "66 8C D8", L"mov eax, ds" },
	{ mode::M16, "8E D8", L"mov ds, ax" },
	{ mode::M16, "8E C0", L"mov es, ax" },
	{ mode::M16, "8E D0", L"mov ss, ax" },
	{ mode::M16, "8E DB", L"mov ds, bx" },
	{ mode::M16, "8E 06 34 12", L"mov es, word ptr [0x1234]" },
	{ mode::M16, "8C 1E 34 12", L"mov word ptr [0x1234], ds" },
	{ mode::M16, "8D 46 FE", L"lea ax, [bp-2]" },
	{ mode::M16, "8D 36 34 12", L"lea si, [0x1234]" },
	{ mode::M16, "8D 00", L"lea ax, [bx+si]" },
	{ mode::M16, "8D 7B 02", L"lea di, [bp+di+2]" },
	{ mode::M16, "C4 1E 34 12", L"les bx, dword ptr [0x1234]" },
	{ mode::M16, "C5 36 34 12", L"lds si, dword ptr [0x1234]" },
	{ mode::M16, "C4 7E 04", L"les di, dword ptr [bp+4]" },
	{ mode::M16, "C5 F6", L"(bad)" },
	{ mode::M16, "C4 C0", L"(bad)" },
	{ mode::M16, "66 C4 1E 34 12", L"les ebx, fword ptr [0x1234]" },
	{ mode::M16, "0F B2 26 34 12", L"lss sp, dword ptr [0x1234]" },
	{ mode::M16, "0F B4 1E 34 12", L"lfs bx, dword ptr [0x1234]" },
	{ mode::M16, "0F B5 1E 34 12", L"lgs bx, dword ptr [0x1234]" },
	{ mode::M16, "86 C4", L"xchg al, ah" },
	{ mode::M16, "87 D9", L"xchg bx, cx" },
	{ mode::M16, "87 07", L"xchg word ptr [bx], ax" },
	{ mode::M16, "91", L"xchg ax, cx" },
	{ mode::M16, "97", L"xchg ax, di" },
	{ mode::M16, "90", L"nop" },
	{ mode::M16, "A4", L"movsb" },
	{ mode::M16, "A5", L"movsw" },
	{ mode::M16, "66 A5", L"movsd" },
	{ mode::M16, "AA", L"stosb" },
	{ mode::M16, "AB", L"stosw" },
	{ mode::M16, "66 AB", L"stosd" },
	{ mode::M16, "AC", L"lodsb" },
	{ mode::M16, "AD", L"lodsw" },
	{ mode::M16, "AE", L"scasb" },
	{ mode::M16, "AF", L"scasw" },
	{ mode::M16, "A6", L"cmpsb" },
	{ mode::M16, "A7", L"cmpsw" },
	{ mode::M16, "6C", L"insb" },
	{ mode::M16, "6D", L"insw" },
	{ mode::M16, "6E", L"outsb" },
	{ mode::M16, "6F", L"outsw" },
	{ mode::M16, "D7", L"xlatb" },
	{ mode::M16, "F3 A4", L"rep movsb" },
	{ mode::M16, "F3 AB", L"rep stosw" },
	{ mode::M16, "F3 66 A5", L"rep movsd" },
	{ mode::M16, "F3 A6", L"repe cmpsb" },
	{ mode::M16, "F2 AE", L"repne scasb" },
	{ mode::M16, "F3 6C", L"rep insb" },
	{ mode::M16, "F3 6F", L"rep outsw" },
	{ mode::M16, "2E AC", L"lods byte ptr cs:[si]" },
	{ mode::M16, "26 AD", L"lods word ptr es:[si]" },
	{ mode::M16, "2E A4", L"movs byte ptr es:[di], byte ptr cs:[si]" },
	{ mode::M16, "F3 2E A5", L"rep movs word ptr es:[di], word ptr cs:[si]" },
	{ mode::M16, "66 2E A5", L"movs dword ptr es:[di], dword ptr cs:[si]" },
	{ mode::M16, "36 A6", L"cmps byte ptr ss:[si], byte ptr es:[di]" },
	{ mode::M16, "F3 26 A7", L"repe cmps word ptr es:[si], word ptr es:[di]" },
	{ mode::M16, "26 6E", L"outs dx, byte ptr es:[si]" },
	{ mode::M16, "2E D7", L"xlat byte ptr cs:[bx]" },
	{ mode::M16, "67 2E AC", L"lods byte ptr cs:[esi]" },
	{ mode::M16, "26 AA", L"stosb" },
	{ mode::M16, "EB FE", L"jmp 0x100" },
	{ mode::M16, "EB 00", L"jmp 0x102" },
	{ mode::M16, "EB 80", L"jmp 0x82" },
	{ mode::M16, "E9 FD FF", L"jmp 0x100" },
	{ mode::M16, "E9 00 10", L"jmp 0x1103" },
	{ mode::M16, "E8 00 00", L"call 0x103" },
	{ mode::M16, "E8 FD FE", L"call 0" },
	{ mode::M16, "66 E9 00 00 00 00", L"jmp 0x106" },
	{ mode::M16, "66 E8 FA FF FF FF", L"call 0x100" },
	{ mode::M16, "74 05", L"je 0x107" },
	{ mode::M16, "75 FE", L"jne 0x100" },
	{ mode::M16, "72 02", L"jb 0x104" },
	{ mode::M16, "73 02", L"jae 0x104" },
	{ mode::M16, "76 02", L"jbe 0x104" },
	{ mode::M16, "77 02", L"ja 0x104" },
	{ mode::M16, "7C 02", L"jl 0x104" },
	{ mode::M16, "7D 02", L"jge 0x104" },
	{ mode::M16, "7E 02", L"jle 0x104" },
	{ mode::M16, "7F 02", L"jg 0x104" },
	{ mode::M16, "70 02", L"jo 0x104" },
	{ mode::M16, "71 02", L"jno 0x104" },
	{ mode::M16, "78 02", L"js 0x104" },
	{ mode::M16, "79 02", L"jns 0x104" },
	{ mode::M16, "7A 02", L"jp 0x104" },
	{ mode::M16, "7B 02", L"jnp 0x104" },
	{ mode::M16, "0F 84 00 01", L"je 0x204" },
	{ mode::M16, "0F 8C FC FF", L"jl 0x100" },
	{ mode::M16, "0F 85 00 00", L"jne 0x104" },
	{ mode::M16, "E2 FE", L"loop 0x100" },
	{ mode::M16, "E1 FE", L"loope 0x100" },
	{ mode::M16, "E0 FE", L"loopne 0x100" },
	{ mode::M16, "E3 FE", L"jcxz 0x100" },
	{ mode::M16, "67 E3 FD", L"jecxz 0x100" },
	{ mode::M16, "C3", L"ret" },
	{ mode::M16, "C2 04 00", L"ret 4" },
	{ mode::M16, "CB", L"retf" },
	{ mode::M16, "CA 02 00", L"retf 2" },
	{ mode::M16, "CF", L"iret" },
	{ mode::M16, "66 CF", L"iretd" },
	{ mode::M16, "FF E0", L"jmp ax" },
	{ mode::M16, "FF D3", L"call bx" },
	{ mode::M16, "FF 27", L"jmp word ptr [bx]" },
	{ mode::M16, "FF 16 34 12", L"call word ptr [0x1234]" },
	{ mode::M16, "FF 1E 34 12", L"call dword ptr [0x1234]" },
	{ mode::M16, "FF 2E 34 12", L"jmp dword ptr [0x1234]" },
	{ mode::M16, "FF 5E 04", L"call dword ptr [bp+4]" },
	{ mode::M16, "66 FF 1E 34 12", L"call fword ptr [0x1234]" },
	{ mode::M16, "FF 67 02", L"jmp word ptr [bx+2]" },
	{ mode::M16, "2E FF A7 34 12", L"jmp word ptr cs:[bx+0x1234]" },
	{ mode::M16, "9A 34 12 00 F0", L"call far 0xF000:0x1234" },
	{ mode::M16, "EA 5B E0 00 F0", L"jmp far 0xF000:0xE05B" },
	{ mode::M16, "EA 00 7C 00 00", L"jmp far 0:0x7C00" },
	{ mode::M16, "EA 05 00 C0 07", L"jmp far 0x7C0:5" },
	{ mode::M16, "66 EA 78 56 34 12 08 00", L"jmp far 8:0x12345678" },
	{ mode::M16, "D1 E0", L"shl ax, 1" },
	{ mode::M16, "D0 E8", L"shr al, 1" },
	{ mode::M16, "D3 E0", L"shl ax, cl" },
	{ mode::M16, "D3 EA", L"shr dx, cl" },
	{ mode::M16, "C1 E0 04", L"shl ax, 4" },
	{ mode::M16, "C0 E4 04", L"shl ah, 4" },
	{ mode::M16, "D1 F8", L"sar ax, 1" },
	{ mode::M16, "D1 C0", L"rol ax, 1" },
	{ mode::M16, "D1 C8", L"ror ax, 1" },
	{ mode::M16, "D1 D0", L"rcl ax, 1" },
	{ mode::M16, "D1 D8", L"rcr ax, 1" },
	{ mode::M16, "D1 26 34 12", L"shl word ptr [0x1234], 1" },
	{ mode::M16, "F7 E3", L"mul bx" },
	{ mode::M16, "F7 F1", L"div cx" },
	{ mode::M16, "F6 F3", L"div bl" },
	{ mode::M16, "F7 FB", L"idiv bx" },
	{ mode::M16, "F7 EB", L"imul bx" },
	{ mode::M16, "F7 D8", L"neg ax" },
	{ mode::M16, "F7 D0", L"not ax" },
	{ mode::M16, "F6 26 34 12", L"mul byte ptr [0x1234]" },
	{ mode::M16, "69 C3 34 12", L"imul ax, bx, 0x1234" },
	{ mode::M16, "6B C3 FE", L"imul ax, bx, -2" },
	{ mode::M16, "0F AF C3", L"imul ax, bx" },
	{ mode::M16, "98", L"cbw" },
	{ mode::M16, "99", L"cwd" },
	{ mode::M16, "66 98", L"cwde" },
	{ mode::M16, "66 99", L"cdq" },
	{ mode::M16, "9E", L"sahf" },
	{ mode::M16, "9F", L"lahf" },
	{ mode::M16, "F4", L"hlt" },
	{ mode::M16, "F5", L"cmc" },
	{ mode::M16, "F8", L"clc" },
	{ mode::M16, "F9", L"stc" },
	{ mode::M16, "FA", L"cli" },
	{ mode::M16, "FB", L"sti" },
	{ mode::M16, "FC", L"cld" },
	{ mode::M16, "FD", L"std" },
	{ mode::M16, "CC", L"int3" },
	{ mode::M16, "CD 21", L"int 0x21" },
	{ mode::M16, "CD 10", L"int 0x10" },
	{ mode::M16, "CD 13", L"int 0x13" },
	{ mode::M16, "CE", L"into" },
	{ mode::M16, "27", L"daa" },
	{ mode::M16, "2F", L"das" },
	{ mode::M16, "37", L"aaa" },
	{ mode::M16, "3F", L"aas" },
	{ mode::M16, "D4 0A", L"aam 0xA" },
	{ mode::M16, "D5 0A", L"aad 0xA" },
	{ mode::M16, "D6", L"salc" },
	{ mode::M16, "C8 04 00 00", L"enter 4, 0" },
	{ mode::M16, "C9", L"leave" },
	{ mode::M16, "63 C8", L"arpl ax, cx" },
	{ mode::M16, "E4 60", L"in al, 0x60" },
	{ mode::M16, "E5 60", L"in ax, 0x60" },
	{ mode::M16, "EC", L"in al, dx" },
	{ mode::M16, "ED", L"in ax, dx" },
	{ mode::M16, "66 ED", L"in eax, dx" },
	{ mode::M16, "E6 64", L"out 0x64, al" },
	{ mode::M16, "EE", L"out dx, al" },
	{ mode::M16, "EF", L"out dx, ax" },
	{ mode::M16, "0F 01 16 34 12", L"lgdt [0x1234]" },
	{ mode::M16, "0F 01 1E 34 12", L"lidt [0x1234]" },
	{ mode::M16, "0F 01 06 34 12", L"sgdt [0x1234]" },
	{ mode::M16, "0F 01 E0", L"smsw ax" },
	{ mode::M16, "0F 01 F0", L"lmsw ax" },
	{ mode::M16, "0F 01 3F", L"invlpg [bx]" },
	{ mode::M16, "0F 00 C0", L"sldt ax" },
	{ mode::M16, "0F 00 C8", L"str ax" },
	{ mode::M16, "0F 00 D0", L"lldt ax" },
	{ mode::M16, "0F 00 D8", L"ltr ax" },
	{ mode::M16, "0F 00 E0", L"verr ax" },
	{ mode::M16, "0F 00 E8", L"verw ax" },
	{ mode::M16, "0F 00 16 34 12", L"lldt word ptr [0x1234]" },
	{ mode::M16, "0F 02 C3", L"lar ax, bx" },
	{ mode::M16, "0F 03 C3", L"lsl ax, bx" },
	{ mode::M16, "0F 06", L"clts" },
	{ mode::M16, "0F 20 C0", L"mov eax, cr0" },
	{ mode::M16, "0F 22 D8", L"mov cr3, eax" },
	{ mode::M16, "0F 21 F8", L"mov eax, dr7" },
	{ mode::M16, "0F B6 C0", L"movzx ax, al" },
	{ mode::M16, "0F BE C0", L"movsx ax, al" },
	{ mode::M16, "66 0F B7 C0", L"movzx eax, ax" },
	{ mode::M16, "0F A3 C3", L"bt bx, ax" },
	{ mode::M16, "0F BA E0 05", L"bt ax, 5" },
	{ mode::M16, "0F BC C3", L"bsf ax, bx" },
	{ mode::M16, "0F BD C3", L"bsr ax, bx" },
	{ mode::M16, "0F A4 C3 04", L"shld bx, ax, 4" },
	{ mode::M16, "0F A5 C3", L"shld bx, ax, cl" },
	{ mode::M16, "0F 94 C0", L"sete al" },
	{ mode::M16, "0F 44 C3", L"cmove ax, bx" },
	{ mode::M16, "0F C1 C3", L"xadd bx, ax" },
	{ mode::M16, "0F B1 C3", L"cmpxchg bx, ax" },
	{ mode::M16, "66 0F C8", L"bswap eax" },
	{ mode::M16, "0F A2", L"cpuid" },
	{ mode::M16, "0F 31", L"rdtsc" },
	{ mode::M16, "0F 09", L"wbinvd" },
	{ mode::M16, "0F 0B", L"ud2" },
	{ mode::M16, "F0 FF 07", L"lock inc word ptr [bx]" },
	{ mode::M16, "D9 06 34 12", L"fld dword ptr [0x1234]" },
	{ mode::M16, "DD 06 34 12", L"fld qword ptr [0x1234]" },
	{ mode::M16, "DB 2E 34 12", L"fld tbyte ptr [0x1234]" },
	{ mode::M16, "DF E0", L"fnstsw ax" },
	{ mode::M16, "D9 7E FE", L"fnstcw word ptr [bp-2]" },
	{ mode::M32, "8B 00", L"mov eax, dword ptr [eax]" },
	{ mode::M32, "66 8B 00", L"mov ax, word ptr [eax]" },
	{ mode::M32, "67 8B 07", L"mov eax, dword ptr [bx]" },
	{ mode::M32, "E8 00 00 00 00", L"call 0x105" },
	{ mode::M32, "C4 1E", L"les ebx, fword ptr [esi]" },
	{ mode::M32, "2E AC", L"lodsb" },
	{ mode::M64, "8B 00", L"mov eax, dword ptr [rax]" },
	{ mode::M64, "48 8B 00", L"mov rax, qword ptr [rax]" },
};

const int32_t x86::sixteen_case_count = static_cast < int32_t > ( sizeof ( sixteen_cases ) / sizeof ( sixteen_cases [ 0 ] ) );

const x86::sixteen_flow x86::sixteen_flows [ ] = {
	{ "EB FE", flow::JUMP, true, 0x100 },
	{ "E9 00 10", flow::JUMP, true, 0x1103 },
	{ "E8 00 00", flow::CALL, true, 0x103 },
	{ "9A 34 12 00 F0", flow::CALL, true, 0xF1234 },
	{ "EA 5B E0 00 F0", flow::JUMP, true, 0xFE05B },
	{ "EA 00 7C 00 00", flow::JUMP, true, 0x7C00 },
	{ "EA 05 00 C0 07", flow::JUMP, true, 0x7C05 },
	{ "74 05", flow::BRANCH, true, 0x107 },
	{ "E2 FE", flow::BRANCH, true, 0x100 },
	{ "E3 FE", flow::BRANCH, true, 0x100 },
	{ "C3", flow::RETURN, false, 0 },
	{ "CB", flow::RETURN, false, 0 },
	{ "CA 02 00", flow::RETURN, false, 0 },
	{ "CF", flow::RETURN, false, 0 },
	{ "F4", flow::STOP, false, 0 },
	{ "CC", flow::STOP, false, 0 },
	{ "0F 0B", flow::STOP, false, 0 },
	{ "FF E0", flow::JUMP, false, 0 },
	{ "FF 1E 34 12", flow::CALL, false, 0 },
	{ "CD 21", flow::NONE, false, 0 },
	{ "90", flow::NONE, false, 0 },
};

const int32_t x86::sixteen_flow_count = static_cast < int32_t > ( sizeof ( sixteen_flows ) / sizeof ( sixteen_flows [ 0 ] ) );

const wchar_t* const x86::modrm_forms [ 8 ] = { L"bx+si", L"bx+di", L"bp+si", L"bp+di", L"si", L"di", L"bp", L"bx" };

const wchar_t* const x86::wide_names [ 8 ] = { L"ax", L"cx", L"dx", L"bx", L"sp", L"bp", L"si", L"di" };

const wchar_t* const x86::byte_names [ 8 ] = { L"al", L"cl", L"dl", L"bl", L"ah", L"ch", L"dh", L"bh" };

const x86::segment_prefix x86::segment_prefixes [ 7 ] = {
	{ 0, nullptr },
	{ 0x26, L"es" },
	{ 0x2E, L"cs" },
	{ 0x36, L"ss" },
	{ 0x3E, L"ds" },
	{ 0x64, L"fs" },
	{ 0x65, L"gs" },
};

int32_t x86::parse_bytes ( const char* text, uint8_t* out, int32_t room ) {

	int32_t count = 0;
	int32_t value = -1;

	auto digit = [ ] ( char c ) {

		if ( c >= '0' && c <= '9' )
			return c - '0';

		if ( c >= 'A' && c <= 'F' )
			return c - 'A' + 10;

		if ( c >= 'a' && c <= 'f' )
			return c - 'a' + 10;

		return -1;

	};

	for ( const char* at = text; ; at++ ) {

		int32_t d = *at ? digit ( *at ) : -1;

		if ( d >= 0 ) {

			value = value < 0 ? d : value * 16 + d;

			continue;

		}

		if ( value >= 0 && count < room )
			out [ count++ ] = static_cast < uint8_t > ( value );

		value = -1;

		if ( !*at )
			break;

	}

	return count;

}

void x86::report_text ( wchar_t* report, int32_t room, int32_t& used, const wchar_t* text ) {

	for ( ; text && *text && used < room - 1; text++ )
		report [ used++ ] = *text;

	if ( room > 0 )
		report [ used < room ? used : room - 1 ] = 0;

}

void x86::report_ascii ( wchar_t* report, int32_t room, int32_t& used, const char* text ) {

	for ( ; text && *text && used < room - 1; text++ )
		report [ used++ ] = static_cast < wchar_t > ( *text );

	if ( room > 0 )
		report [ used < room ? used : room - 1 ] = 0;

}

void x86::report_number ( wchar_t* report, int32_t room, int32_t& used, int32_t value ) {

	wchar_t digits [ 16 ];
	int32_t count = 0;

	do {

		digits [ count++ ] = static_cast < wchar_t > ( L'0' + value % 10 );
		value /= 10;

	} while ( value && count < 15 );

	wchar_t text [ 16 ];

	for ( int32_t i = 0; i < count; i++ )
		text [ i ] = digits [ count - 1 - i ];

	text [ count ] = 0;
	report_text ( report, room, used, text );

}

void x86::signed_text ( wchar_t* out, int32_t& length, int64_t value ) {

	wchar_t number [ 24 ];

	if ( !value )
		return;

	out [ length++ ] = value < 0 ? L'-' : L'+';
	hex_text ( static_cast < uint64_t > ( value < 0 ? -value : value ), number, false );

	for ( int32_t i = 0; number [ i ]; i++ )
		out [ length++ ] = number [ i ];

}

void x86::append_text ( wchar_t* out, int32_t& length, const wchar_t* text ) {

	for ( ; *text; text++ )
		out [ length++ ] = *text;

	out [ length ] = 0;

}

int32_t x86::modrm_case ( uint8_t opcode, int32_t prefix, int32_t mod, int32_t reg, int32_t rm, uint8_t* bytes, wchar_t* text ) {

	int32_t count = 0;
	int32_t length = 0;
	bool word = opcode == 0x8B || opcode == 0x89 || opcode == 0x8D;
	bool store = opcode == 0x89 || opcode == 0x88;
	const wchar_t* reg_name = word ? wide_names [ reg ] : byte_names [ reg ];
	const segment_prefix& seg = segment_prefixes [ prefix ];
	wchar_t memory [ 64 ];
	int32_t used = 0;

	if ( seg.code )
		bytes [ count++ ] = seg.code;

	bytes [ count++ ] = opcode;
	bytes [ count++ ] = static_cast < uint8_t > ( mod << 6 | reg << 3 | rm );
	memory [ 0 ] = 0;

	if ( mod == 3 ) {

		append_text ( memory, used, word ? wide_names [ rm ] : byte_names [ rm ] );

	} else {

		if ( opcode != 0x8D )
			append_text ( memory, used, word ? L"word ptr " : L"byte ptr " );

		if ( seg.name ) {

			append_text ( memory, used, seg.name );
			append_text ( memory, used, L":" );

		}

		append_text ( memory, used, L"[" );

		if ( mod == 0 && rm == 6 ) {

			uint32_t value = static_cast < uint32_t > ( 0x1000 + reg * 0x111 + prefix * 0x2000 );
			wchar_t number [ 24 ];

			bytes [ count++ ] = static_cast < uint8_t > ( value );
			bytes [ count++ ] = static_cast < uint8_t > ( value >> 8 );
			hex_text ( value, number, false );
			append_text ( memory, used, number );

		} else {

			append_text ( memory, used, modrm_forms [ rm ] );

			if ( mod == 1 ) {

				uint8_t value = static_cast < uint8_t > ( reg * 37 + rm * 11 + prefix * 5 );

				bytes [ count++ ] = value;
				signed_text ( memory, used, static_cast < int8_t > ( value ) );

			} else if ( mod == 2 ) {

				uint16_t value = static_cast < uint16_t > ( ( rm + 1 ) * 0x1234 + reg * 0x0F0F + prefix * 0x0101 );

				bytes [ count++ ] = static_cast < uint8_t > ( value );
				bytes [ count++ ] = static_cast < uint8_t > ( value >> 8 );
				signed_text ( memory, used, static_cast < int16_t > ( value ) );

			}

			memory [ used ] = 0;

		}

		append_text ( memory, used, L"]" );

	}

	append_text ( text, length, opcode == 0x8D ? L"lea " : L"mov " );

	if ( store ) {

		append_text ( text, length, memory );
		append_text ( text, length, L", " );
		append_text ( text, length, reg_name );

	} else {

		append_text ( text, length, reg_name );
		append_text ( text, length, L", " );
		append_text ( text, length, memory );

	}

	return count;

}

bool x86::check_case ( mode bits, const uint8_t* bytes, int32_t count, const wchar_t* expected, wchar_t* got ) {

	instruction ins;
	bool decoded = decode ( bytes, static_cast < size_t > ( count ), sixteen_base, bits, ins );

	got [ 0 ] = 0;

	if ( !decoded ) {

		int32_t length = 0;

		append_text ( got, length, L"(bad)" );

	} else
		format_text ( ins, got, 200, nullptr, ALWAYS_SIZE | PLAIN_RIP | SIGNED_IMM );

	int32_t i = 0;

	while ( got [ i ] && got [ i ] == expected [ i ] )
		i++;

	if ( got [ i ] != expected [ i ] )
		return false;

	return !decoded || ins.length == count;

}

int32_t x86::self_test ( wchar_t* report, int32_t room ) {

	int32_t used = 0;
	int32_t failures = 0;
	int32_t passed = 0;
	wchar_t got [ 200 ];

	prepare ( );

	if ( report && room > 0 )
		report [ 0 ] = 0;

	auto fail = [ & ] ( const char* bytes, const uint8_t* raw, int32_t count, const wchar_t* expected ) {

		failures++;
		report_ascii ( report, room, used, "FAIL x86-16 " );

		if ( bytes )
			report_ascii ( report, room, used, bytes );
		else {

			for ( int32_t i = 0; i < count; i++ ) {

				wchar_t pair [ 4 ] = { L"0123456789ABCDEF" [ raw [ i ] >> 4 ], L"0123456789ABCDEF" [ raw [ i ] & 15 ], L' ', 0 };

				report_text ( report, room, used, pair );

			}

		}

		report_ascii ( report, room, used, " got \"" );
		report_text ( report, room, used, got );
		report_ascii ( report, room, used, "\" want \"" );
		report_text ( report, room, used, expected );
		report_ascii ( report, room, used, "\"\n" );

	};

	for ( int32_t i = 0; i < sixteen_case_count; i++ ) {

		const sixteen_case& item = sixteen_cases [ i ];
		uint8_t bytes [ 16 ];
		int32_t count = parse_bytes ( item.bytes, bytes, 16 );

		if ( check_case ( item.bits, bytes, count, item.text, got ) )
			passed++;
		else
			fail ( item.bytes, bytes, count, item.text );

	}

	static const uint8_t opcodes [ 5 ] = { 0x8B, 0x8A, 0x89, 0x88, 0x8D };

	for ( int32_t o = 0; o < 5; o++ ) {

		for ( int32_t mod = 0; mod < 4; mod++ ) {

			if ( mod == 3 && opcodes [ o ] == 0x8D )
				continue;

			for ( int32_t reg = 0; reg < 8; reg++ ) {

				for ( int32_t rm = 0; rm < 8; rm++ ) {

					uint8_t bytes [ 16 ];
					wchar_t expected [ 120 ];

					expected [ 0 ] = 0;

					int32_t count = modrm_case ( opcodes [ o ], 0, mod, reg, rm, bytes, expected );

					if ( check_case ( mode::M16, bytes, count, expected, got ) )
						passed++;
					else
						fail ( nullptr, bytes, count, expected );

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

				int32_t count = modrm_case ( 0x8B, prefix, mod, ( rm + prefix ) & 7, rm, bytes, expected );

				if ( check_case ( mode::M16, bytes, count, expected, got ) )
					passed++;
				else
					fail ( nullptr, bytes, count, expected );

			}

		}

	}

	for ( int32_t i = 0; i < sixteen_flow_count; i++ ) {

		const sixteen_flow& item = sixteen_flows [ i ];
		uint8_t bytes [ 16 ];
		int32_t count = parse_bytes ( item.bytes, bytes, 16 );
		instruction ins;
		bool ok = decode ( bytes, static_cast < size_t > ( count ), sixteen_base, mode::M16, ins ) && ins.control == item.control && ins.direct ( ) == item.direct && ( !item.direct || ins.target ( ) == item.target );

		if ( ok ) {

			passed++;

			continue;

		}

		got [ 0 ] = 0;
		fail ( item.bytes, bytes, count, L"(flow)" );

	}

	report_ascii ( report, room, used, "x86-16: " );
	report_number ( report, room, used, passed );
	report_ascii ( report, room, used, " passed, " );
	report_number ( report, room, used, failures );
	report_ascii ( report, room, used, " failed" );

	return failures;

}
