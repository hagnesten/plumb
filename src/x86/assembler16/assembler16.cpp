#include "x86/assembler16/assembler16.h"
#include "x86/decoder/decoder.h"

const x86::asm16_register x86::asm16_registers [ ] = {
	{ "ax", 0, 2, false }, { "cx", 1, 2, false }, { "dx", 2, 2, false }, { "bx", 3, 2, false },
	{ "sp", 4, 2, false }, { "bp", 5, 2, false }, { "si", 6, 2, false }, { "di", 7, 2, false },
	{ "eax", 0, 4, false }, { "ecx", 1, 4, false }, { "edx", 2, 4, false }, { "ebx", 3, 4, false },
	{ "esp", 4, 4, false }, { "ebp", 5, 4, false }, { "esi", 6, 4, false }, { "edi", 7, 4, false },
	{ "al", 0, 1, false }, { "cl", 1, 1, false }, { "dl", 2, 1, false }, { "bl", 3, 1, false },
	{ "ah", 4, 1, false }, { "ch", 5, 1, false }, { "dh", 6, 1, false }, { "bh", 7, 1, false },
	{ "es", 0, 2, true }, { "cs", 1, 2, true }, { "ss", 2, 2, true }, { "ds", 3, 2, true },
	{ "fs", 4, 2, true }, { "gs", 5, 2, true },
};

const int32_t x86::asm16_register_count = static_cast < int32_t > ( sizeof ( asm16_registers ) / sizeof ( asm16_registers [ 0 ] ) );

const x86::asm16_simple x86::asm16_simples [ ] = {
	{ "nop", { 0x90 }, 1 }, { "pause", { 0xF3, 0x90 }, 2 }, { "hlt", { 0xF4 }, 1 }, { "cbw", { 0x98 }, 1 },
	{ "cwd", { 0x99 }, 1 }, { "cwde", { 0x66, 0x98 }, 2 }, { "cdq", { 0x66, 0x99 }, 2 }, { "pushf", { 0x9C }, 1 },
	{ "popf", { 0x9D }, 1 }, { "pushfd", { 0x66, 0x9C }, 2 }, { "popfd", { 0x66, 0x9D }, 2 }, { "pusha", { 0x60 }, 1 },
	{ "popa", { 0x61 }, 1 }, { "pushad", { 0x66, 0x60 }, 2 }, { "popad", { 0x66, 0x61 }, 2 }, { "lahf", { 0x9F }, 1 },
	{ "sahf", { 0x9E }, 1 }, { "clc", { 0xF8 }, 1 }, { "stc", { 0xF9 }, 1 }, { "cmc", { 0xF5 }, 1 },
	{ "cli", { 0xFA }, 1 }, { "sti", { 0xFB }, 1 }, { "cld", { 0xFC }, 1 }, { "std", { 0xFD }, 1 },
	{ "leave", { 0xC9 }, 1 }, { "int3", { 0xCC }, 1 }, { "int1", { 0xF1 }, 1 }, { "icebp", { 0xF1 }, 1 },
	{ "into", { 0xCE }, 1 }, { "iret", { 0xCF }, 1 }, { "iretd", { 0x66, 0xCF }, 2 }, { "retf", { 0xCB }, 1 },
	{ "ret", { 0xC3 }, 1 }, { "retn", { 0xC3 }, 1 }, { "daa", { 0x27 }, 1 }, { "das", { 0x2F }, 1 },
	{ "aaa", { 0x37 }, 1 }, { "aas", { 0x3F }, 1 }, { "aam", { 0xD4, 0x0A }, 2 }, { "aad", { 0xD5, 0x0A }, 2 },
	{ "salc", { 0xD6 }, 1 }, { "wait", { 0x9B }, 1 }, { "fwait", { 0x9B }, 1 }, { "fninit", { 0xDB, 0xE3 }, 2 },
	{ "finit", { 0x9B, 0xDB, 0xE3 }, 3 }, { "cpuid", { 0x0F, 0xA2 }, 2 }, { "rdtsc", { 0x0F, 0x31 }, 2 }, { "rdmsr", { 0x0F, 0x32 }, 2 },
	{ "wrmsr", { 0x0F, 0x30 }, 2 }, { "ud2", { 0x0F, 0x0B }, 2 }, { "wbinvd", { 0x0F, 0x09 }, 2 }, { "invd", { 0x0F, 0x08 }, 2 },
	{ "clts", { 0x0F, 0x06 }, 2 }, { "xlatb", { 0xD7 }, 1 }, { "xlat", { 0xD7 }, 1 }, { "movsb", { 0xA4 }, 1 },
	{ "movsw", { 0xA5 }, 1 }, { "movsd", { 0x66, 0xA5 }, 2 }, { "cmpsb", { 0xA6 }, 1 }, { "cmpsw", { 0xA7 }, 1 },
	{ "cmpsd", { 0x66, 0xA7 }, 2 }, { "stosb", { 0xAA }, 1 }, { "stosw", { 0xAB }, 1 }, { "stosd", { 0x66, 0xAB }, 2 },
	{ "lodsb", { 0xAC }, 1 }, { "lodsw", { 0xAD }, 1 }, { "lodsd", { 0x66, 0xAD }, 2 }, { "scasb", { 0xAE }, 1 },
	{ "scasw", { 0xAF }, 1 }, { "scasd", { 0x66, 0xAF }, 2 }, { "insb", { 0x6C }, 1 }, { "insw", { 0x6D }, 1 },
	{ "insd", { 0x66, 0x6D }, 2 }, { "outsb", { 0x6E }, 1 }, { "outsw", { 0x6F }, 1 }, { "outsd", { 0x66, 0x6F }, 2 },
};

const int32_t x86::asm16_simple_count = static_cast < int32_t > ( sizeof ( asm16_simples ) / sizeof ( asm16_simples [ 0 ] ) );

const x86::asm16_group x86::asm16_groups [ ] = {
	{ "sldt", { 0x0F, 0x00 }, 2, 0 }, { "str", { 0x0F, 0x00 }, 2, 1 }, { "lldt", { 0x0F, 0x00 }, 2, 2 }, { "ltr", { 0x0F, 0x00 }, 2, 3 },
	{ "verr", { 0x0F, 0x00 }, 2, 4 }, { "verw", { 0x0F, 0x00 }, 2, 5 }, { "sgdt", { 0x0F, 0x01 }, 2, 0 }, { "sidt", { 0x0F, 0x01 }, 2, 1 },
	{ "lgdt", { 0x0F, 0x01 }, 2, 2 }, { "lidt", { 0x0F, 0x01 }, 2, 3 }, { "smsw", { 0x0F, 0x01 }, 2, 4 }, { "lmsw", { 0x0F, 0x01 }, 2, 6 },
	{ "invlpg", { 0x0F, 0x01 }, 2, 7 },
};

const int32_t x86::asm16_group_count = static_cast < int32_t > ( sizeof ( asm16_groups ) / sizeof ( asm16_groups [ 0 ] ) );

const char* const x86::asm16_alu_names [ 8 ] = { "add", "or", "adc", "sbb", "and", "sub", "xor", "cmp" };

const char* const x86::asm16_unary_names [ 8 ] = { "inc", "dec", "not", "neg", "mul", "imul", "div", "idiv" };

const char* const x86::asm16_shift_names [ 8 ] = { "rol", "ror", "rcl", "rcr", "shl", "shr", "sal", "sar" };

const int32_t x86::asm16_shift_fields [ 8 ] = { 0, 1, 2, 3, 4, 5, 4, 7 };

const char* const x86::asm16_size_words [ 6 ] = { "byte", "word", "dword", "fword", "qword", "tbyte" };

const int32_t x86::asm16_size_values [ 6 ] = { 1, 2, 4, 6, 8, 10 };

const uint8_t x86::asm16_segment_prefixes [ 6 ] = { 0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65 };

const x86::asm16_register* x86::asm16_find ( const char* word ) {

	for ( int32_t i = 0; i < asm16_register_count; i++ ) {

		if ( same ( asm16_registers [ i ].name, word ) )
			return &asm16_registers [ i ];

	}

	return nullptr;

}

const x86::asm16_register* x86::asm16_find_span ( const asm16_text& line, int32_t from, int32_t to ) {

	while ( from < to && line.lower [ from ] == ' ' )
		from++;

	while ( to > from && line.lower [ to - 1 ] == ' ' )
		to--;

	if ( to - from <= 0 || to - from > 7 )
		return nullptr;

	char word [ 8 ];
	int32_t n = 0;

	for ( int32_t i = from; i < to; i++ )
		word [ n++ ] = line.lower [ i ];

	word [ n ] = 0;

	return asm16_find ( word );

}

bool x86::asm16_word_is ( const asm16_text& line, int32_t from, int32_t to, const char* word ) {

	int32_t n = 0;

	while ( word [ n ] && from + n < to && line.lower [ from + n ] == word [ n ] )
		n++;

	return !word [ n ] && from + n == to;

}

bool x86::asm16_value ( const asm16_text& line, int32_t from, int32_t to, resolver* names, int64_t& value, bool& symbol ) {

	int64_t total = 0;
	int64_t sign = 1;
	bool any = false;
	int32_t at = from;

	while ( at < to ) {

		char c = line.lower [ at ];

		if ( c == ' ' ) {

			at++;

			continue;

		}

		if ( c == '+' || c == '-' ) {

			if ( c == '-' )
				sign = -sign;

			at++;

			continue;

		}

		int32_t start = at;

		while ( at < to && line.lower [ at ] != '+' && line.lower [ at ] != '-' && line.lower [ at ] != ' ' )
			at++;

		if ( at - start > 63 )
			return false;

		char term [ 64 ];
		wchar_t wide [ 64 ];
		int32_t n = 0;

		for ( int32_t i = start; i < at; i++ ) {

			term [ n ] = line.lower [ i ];
			wide [ n ] = static_cast < wchar_t > ( static_cast < uint8_t > ( line.original [ i ] ) );
			n++;

		}

		term [ n ] = 0;
		wide [ n ] = 0;

		int64_t number = 0;
		uint64_t resolved = 0;

		if ( parse_number ( term, number ) )
			total += sign * number;
		else if ( names && names->lookup ( wide, resolved ) ) {

			total += sign * static_cast < int64_t > ( resolved );
			symbol = true;

		} else
			return false;

		sign = 1;
		any = true;

	}

	value = total;

	return any;

}

bool x86::asm16_memory ( const asm16_text& line, int32_t from, int32_t to, resolver* names, asm16_operand& item, const wchar_t*& problem ) {

	item.kind = asm16_kind::MEM;

	int32_t at = from;
	int64_t sign = 1;
	bool narrow = false;
	bool wide = false;

	while ( at < to && line.lower [ at ] == ' ' )
		at++;

	if ( to - at >= 3 && line.lower [ at + 2 ] == ':' ) {

		const asm16_register* segment = asm16_find_span ( line, at, at + 2 );

		if ( segment && segment->segment ) {

			if ( item.segment >= 0 ) {

				problem = L"Give the segment override only once.";

				return false;

			}

			item.segment = segment->number;
			at += 3;

		}

	}

	while ( at < to ) {

		char c = line.lower [ at ];

		if ( c == ' ' ) {

			at++;

			continue;

		}

		if ( c == '+' || c == '-' ) {

			if ( c == '-' )
				sign = -sign;

			at++;

			continue;

		}

		int32_t start = at;
		int32_t star = -1;

		while ( at < to && line.lower [ at ] != '+' && line.lower [ at ] != '-' && line.lower [ at ] != ' ' ) {

			if ( line.lower [ at ] == '*' )
				star = at;

			at++;

		}

		if ( star >= 0 ) {

			const asm16_register* reg = asm16_find_span ( line, start, star );
			bool symbol = false;
			int64_t factor = 0;
			bool counted = false;

			if ( reg )
				counted = asm16_value ( line, star + 1, at, nullptr, factor, symbol );
			else {

				reg = asm16_find_span ( line, star + 1, at );
				counted = reg && asm16_value ( line, start, star, nullptr, factor, symbol );

			}

			if ( !reg || reg->segment || reg->size == 1 || !counted || sign < 0 || item.index >= 0 || ( factor != 1 && factor != 2 && factor != 4 && factor != 8 ) ) {

				problem = L"Couldn't read the scaled index. Use [base + index*scale + offset].";

				return false;

			}

			item.index = reg->number;
			item.scale = static_cast < int32_t > ( factor );

			if ( reg->size == 4 )
				wide = true;
			else
				narrow = true;

			sign = 1;

			continue;

		}

		const asm16_register* reg = asm16_find_span ( line, start, at );

		if ( reg ) {

			if ( reg->segment || reg->size == 1 || sign < 0 ) {

				problem = L"Only bx, bp, si, di (or 32-bit registers) can address memory.";

				return false;

			}

			if ( item.base < 0 )
				item.base = reg->number;
			else if ( item.index < 0 )
				item.index = reg->number;
			else {

				problem = L"Too many registers in the memory operand.";

				return false;

			}

			if ( reg->size == 4 )
				wide = true;
			else
				narrow = true;

			sign = 1;

			continue;

		}

		int64_t number = 0;
		bool symbol = false;

		if ( !asm16_value ( line, start, at, names, number, symbol ) ) {

			problem = L"Unknown name or number inside the brackets.";

			return false;

		}

		item.value += sign * number;
		item.symbol = item.symbol || symbol;
		sign = 1;

	}

	if ( narrow && wide ) {

		problem = L"Don't mix 16-bit and 32-bit registers in one address.";

		return false;

	}

	if ( narrow && ( item.scale != 1 || asm16_rm16 ( item.base, item.index ) < 0 ) ) {

		problem = L"16-bit addresses use [bx], [bp], [si], [di] or [bx/bp + si/di].";

		return false;

	}

	if ( wide && item.base < 0 && item.index == 4 && item.scale == 1 ) {

		item.base = 4;
		item.index = -1;

	}

	if ( wide && item.index == 4 ) {

		if ( item.scale != 1 || item.base == 4 ) {

			problem = L"esp can't be an index register.";

			return false;

		}

		item.index = item.base;
		item.base = 4;

	}

	item.wide = wide;

	return true;

}

bool x86::asm16_operand_read ( const asm16_text& line, int32_t from, int32_t to, resolver* names, asm16_operand& item, const wchar_t*& problem ) {

	while ( from < to && line.lower [ from ] == ' ' )
		from++;

	while ( to > from && line.lower [ to - 1 ] == ' ' )
		to--;

	int32_t hint = 0;

	for ( ;; ) {

		int32_t end = from;

		while ( end < to && line.lower [ end ] >= 'a' && line.lower [ end ] <= 'z' )
			end++;

		if ( end == from || ( end < to && line.lower [ end ] != ' ' && line.lower [ end ] != '[' ) )
			break;

		bool known = false;

		for ( int32_t s = 0; s < 6; s++ ) {

			if ( asm16_word_is ( line, from, end, asm16_size_words [ s ] ) ) {

				hint = asm16_size_values [ s ];
				known = true;

			}

		}

		if ( asm16_word_is ( line, from, end, "ptr" ) )
			known = true;
		else if ( asm16_word_is ( line, from, end, "far" ) ) {

			item.far_form = true;
			known = true;

		} else if ( asm16_word_is ( line, from, end, "near" ) ) {

			item.near_form = true;
			known = true;

		} else if ( asm16_word_is ( line, from, end, "short" ) ) {

			item.short_form = true;
			known = true;

		}

		if ( !known || end == to )
			break;

		from = end;

		while ( from < to && line.lower [ from ] == ' ' )
			from++;

	}

	if ( to - from >= 3 && line.lower [ from + 2 ] == ':' ) {

		const asm16_register* segment = asm16_find_span ( line, from, from + 2 );

		if ( segment && segment->segment ) {

			item.segment = segment->number;
			from += 3;

			while ( from < to && line.lower [ from ] == ' ' )
				from++;

		}

	}

	if ( from < to && line.lower [ from ] == '[' ) {

		if ( line.lower [ to - 1 ] != ']' ) {

			problem = L"Close the memory operand with ].";

			return false;

		}

		item.size = hint;

		return asm16_memory ( line, from + 1, to - 1, names, item, problem );

	}

	if ( item.segment >= 0 ) {

		problem = L"A segment override needs a memory operand, like  es:[di].";

		return false;

	}

	const asm16_register* reg = asm16_find_span ( line, from, to );

	if ( reg ) {

		item.kind = reg->segment ? asm16_kind::SREG : asm16_kind::REG;
		item.reg = reg->number;
		item.size = reg->size;

		return true;

	}

	if ( to - from == 3 && ( line.lower [ from ] == 'c' || line.lower [ from ] == 'd' ) && line.lower [ from + 1 ] == 'r' && line.lower [ from + 2 ] >= '0' && line.lower [ from + 2 ] <= '7' ) {

		item.kind = line.lower [ from ] == 'c' ? asm16_kind::CR : asm16_kind::DR;
		item.reg = line.lower [ from + 2 ] - '0';
		item.size = 4;

		return true;

	}

	for ( int32_t i = from; i < to; i++ ) {

		if ( line.lower [ i ] != ':' )
			continue;

		bool symbol = false;

		item.kind = asm16_kind::POINTER;
		item.size = hint;

		if ( !asm16_value ( line, from, i, names, item.selector, symbol ) || !asm16_value ( line, i + 1, to, names, item.value, symbol ) ) {

			problem = L"Couldn't read the far address. Write it as  segment:offset.";

			return false;

		}

		return true;

	}

	item.kind = asm16_kind::IMM;
	item.size = hint;

	if ( !asm16_value ( line, from, to, names, item.value, item.symbol ) ) {

		problem = L"Unknown register, number or name.";

		return false;

	}

	return true;

}

bool x86::asm16_parse ( const wchar_t* text, resolver* names, asm16_line& out, const wchar_t*& problem ) {

	asm16_text line;

	for ( ; text [ line.length ] && line.length < 255; line.length++ ) {

		wchar_t c = text [ line.length ];
		char narrow = c < 128 ? static_cast < char > ( c ) : '?';

		if ( narrow == '\t' )
			narrow = ' ';

		line.original [ line.length ] = narrow;
		line.lower [ line.length ] = narrow >= 'A' && narrow <= 'Z' ? static_cast < char > ( narrow + 32 ) : narrow;

	}

	line.lower [ line.length ] = 0;
	line.original [ line.length ] = 0;

	int32_t at = 0;

	for ( ;; ) {

		while ( at < line.length && line.lower [ at ] == ' ' )
			at++;

		int32_t m = 0;

		while ( at < line.length && line.lower [ at ] != ' ' && m < 31 )
			out.mnemonic [ m++ ] = line.lower [ at++ ];

		out.mnemonic [ m ] = 0;

		if ( !m ) {

			problem = L"Type an instruction, like  mov ax, 1  or  int 21h.";

			return false;

		}

		if ( same ( out.mnemonic, "lock" ) )
			out.lock = true;
		else if ( same ( out.mnemonic, "rep" ) || same ( out.mnemonic, "repe" ) || same ( out.mnemonic, "repz" ) )
			out.repeat = 0xF3;
		else if ( same ( out.mnemonic, "repne" ) || same ( out.mnemonic, "repnz" ) )
			out.repeat = 0xF2;
		else
			break;

	}

	while ( at < line.length ) {

		while ( at < line.length && line.lower [ at ] == ' ' )
			at++;

		if ( at >= line.length )
			break;

		if ( out.count == 3 ) {

			problem = L"Too many operands.";

			return false;

		}

		int32_t start = at;
		int32_t depth = 0;

		while ( at < line.length && ( line.lower [ at ] != ',' || depth > 0 ) ) {

			if ( line.lower [ at ] == '[' )
				depth++;
			else if ( line.lower [ at ] == ']' )
				depth--;

			at++;

		}

		if ( !asm16_operand_read ( line, start, at, names, out.operands [ out.count++ ], problem ) )
			return false;

		if ( at < line.length )
			at++;

	}

	return true;

}

void x86::asm16_adjust ( asm16_line& line, const asm16_context& context ) {

	const char* name = line.mnemonic;
	bool branch = same ( name, "jmp" ) || same ( name, "call" ) || ( name [ 0 ] == 'j' && find_condition ( name + 1 ) >= 0 ) || same ( name, "jcxz" ) || same ( name, "jecxz" ) || same ( name, "loop" ) || same ( name, "loope" ) || same ( name, "loopz" ) || same ( name, "loopne" ) || same ( name, "loopnz" );

	for ( int32_t i = 0; i < line.count; i++ ) {

		asm16_operand& item = line.operands [ i ];

		if ( item.kind == asm16_kind::MEM ) {

			if ( item.symbol )
				item.value -= static_cast < int64_t > ( item.segment == 1 ? context.code_base : context.data_base );

			if ( item.base < 0 && item.index < 0 && !item.wide && ( item.value > 0xFFFF || item.value < -0x8000 ) )
				item.wide = true;

			continue;

		}

		if ( item.kind != asm16_kind::IMM || !item.symbol )
			continue;

		if ( !branch ) {

			item.value -= static_cast < int64_t > ( context.data_base );

			continue;

		}

		if ( !item.far_form )
			continue;

		int64_t linear = item.value;

		item.kind = asm16_kind::POINTER;

		if ( linear >= static_cast < int64_t > ( context.code_base ) && linear - static_cast < int64_t > ( context.code_base ) <= 0xFFFF ) {

			item.selector = static_cast < int64_t > ( context.code_base >> 4 );
			item.value = linear - static_cast < int64_t > ( context.code_base );

		} else {

			item.selector = linear >> 4;
			item.value = linear & 15;

		}

	}

}

int32_t x86::asm16_rm16 ( int32_t base, int32_t index ) {

	if ( base < 0 && index < 0 )
		return -1;

	if ( base < 0 || index < 0 ) {

		int32_t only = base < 0 ? index : base;

		switch ( only ) {

			case 6:
				return 4;

			case 7:
				return 5;

			case 5:
				return 6;

			case 3:
				return 7;

			default:
				return -1;

		}

	}

	int32_t low = base < index ? base : index;
	int32_t high = base < index ? index : base;

	if ( low == 3 && high == 6 )
		return 0;

	if ( low == 3 && high == 7 )
		return 1;

	if ( low == 5 && high == 6 )
		return 2;

	if ( low == 5 && high == 7 )
		return 3;

	return -1;

}

bool x86::asm16_fits ( int64_t value, int32_t size ) {

	if ( size == 1 )
		return value >= -128 && value <= 255;

	if ( size == 2 )
		return value >= -32768 && value <= 65535;

	return value >= -2147483648ll && value <= 4294967295ll;

}

void x86::asm16_prefixes ( writer& w, const asm16_line& line, int32_t size, const asm16_operand* memory ) {

	if ( line.lock )
		w.put ( 0xF0 );

	if ( line.repeat )
		w.put ( line.repeat );

	bool addressed = memory && memory->kind == asm16_kind::MEM;

	if ( addressed && memory->segment >= 0 )
		w.put ( asm16_segment_prefixes [ memory->segment ] );

	if ( size == 4 )
		w.put ( 0x66 );

	if ( addressed && memory->wide )
		w.put ( 0x67 );

}

bool x86::asm16_modrm ( writer& w, int32_t field, const asm16_operand& rm, int32_t immediate_bytes, int64_t immediate ) {

	field &= 7;

	if ( rm.kind == asm16_kind::REG || rm.kind == asm16_kind::SREG ) {

		w.put ( static_cast < uint8_t > ( 0xC0 | ( field << 3 ) | ( rm.reg & 7 ) ) );
		w.put_value ( immediate, immediate_bytes );

		return true;

	}

	if ( rm.kind != asm16_kind::MEM )
		return false;

	if ( !rm.wide ) {

		if ( rm.value > 0xFFFF || rm.value < -0x8000 )
			return false;

		if ( rm.base < 0 && rm.index < 0 ) {

			w.put ( static_cast < uint8_t > ( ( field << 3 ) | 6 ) );
			w.put_value ( rm.value, 2 );
			w.put_value ( immediate, immediate_bytes );

			return true;

		}

		int32_t code = asm16_rm16 ( rm.base, rm.index );

		if ( code < 0 || rm.scale != 1 )
			return false;

		int64_t displacement = static_cast < int64_t > ( static_cast < int16_t > ( static_cast < uint16_t > ( rm.value ) ) );
		int32_t mod = displacement == 0 && code != 6 ? 0 : ( fits8 ( displacement ) ? 1 : 2 );

		w.put ( static_cast < uint8_t > ( ( mod << 6 ) | ( field << 3 ) | code ) );

		if ( mod == 1 )
			w.put_value ( displacement, 1 );
		else if ( mod == 2 )
			w.put_value ( displacement, 2 );

		w.put_value ( immediate, immediate_bytes );

		return true;

	}

	if ( rm.value > 0xFFFFFFFFll || rm.value < -2147483648ll )
		return false;

	int32_t scale_bits = rm.scale == 8 ? 3 : ( rm.scale == 4 ? 2 : ( rm.scale == 2 ? 1 : 0 ) );

	if ( rm.base < 0 && rm.index < 0 ) {

		w.put ( static_cast < uint8_t > ( ( field << 3 ) | 5 ) );
		w.put_value ( rm.value, 4 );

	} else if ( rm.base < 0 ) {

		w.put ( static_cast < uint8_t > ( ( field << 3 ) | 4 ) );
		w.put ( static_cast < uint8_t > ( ( scale_bits << 6 ) | ( ( rm.index & 7 ) << 3 ) | 5 ) );
		w.put_value ( rm.value, 4 );

	} else {

		int64_t displacement = static_cast < int64_t > ( static_cast < int32_t > ( static_cast < uint32_t > ( rm.value ) ) );
		int32_t mod = displacement == 0 && rm.base != 5 ? 0 : ( fits8 ( displacement ) ? 1 : 2 );

		if ( rm.index >= 0 || rm.base == 4 ) {

			w.put ( static_cast < uint8_t > ( ( mod << 6 ) | ( field << 3 ) | 4 ) );
			w.put ( static_cast < uint8_t > ( ( scale_bits << 6 ) | ( ( rm.index >= 0 ? rm.index : 4 ) << 3 ) | rm.base ) );

		} else
			w.put ( static_cast < uint8_t > ( ( mod << 6 ) | ( field << 3 ) | rm.base ) );

		if ( mod == 1 )
			w.put_value ( displacement, 1 );
		else if ( mod == 2 )
			w.put_value ( displacement, 4 );

	}

	w.put_value ( immediate, immediate_bytes );

	return true;

}

bool x86::asm16_encode ( writer& w, const asm16_line& line, int32_t size, const uint8_t* opcode, int32_t opcode_length, int32_t field, const asm16_operand& rm, int32_t immediate_bytes, int64_t immediate ) {

	asm16_prefixes ( w, line, size, &rm );

	for ( int32_t i = 0; i < opcode_length; i++ )
		w.put ( opcode [ i ] );

	return asm16_modrm ( w, field, rm, immediate_bytes, immediate );

}

int32_t x86::asm16_size_of ( const asm16_operand& a, const asm16_operand& b ) {

	if ( a.kind == asm16_kind::REG || a.kind == asm16_kind::SREG )
		return a.size;

	if ( b.kind == asm16_kind::REG || b.kind == asm16_kind::SREG )
		return b.size;

	return a.size ? a.size : b.size;

}

int32_t x86::asm16_imm_bytes ( int32_t size ) {

	return size == 1 ? 1 : ( size == 2 ? 2 : 4 );

}

bool x86::asm16_offset_in_code ( const asm16_context& context, int64_t target, uint32_t& offset ) {

	int64_t base = static_cast < int64_t > ( context.code_base );

	if ( target >= base && target - base <= 0xFFFF ) {

		offset = static_cast < uint32_t > ( target - base );

		return true;

	}

	if ( target >= 0 && target <= 0xFFFF ) {

		offset = static_cast < uint32_t > ( target );

		return true;

	}

	return false;

}

bool x86::asm16_relative ( const asm16_context& context, int64_t target, int32_t length, int64_t& relative ) {

	uint32_t offset = 0;

	if ( context.address < context.code_base || context.address - context.code_base > 0xFFFF || !asm16_offset_in_code ( context, target, offset ) )
		return false;

	uint32_t next = static_cast < uint32_t > ( ( context.address - context.code_base + static_cast < uint64_t > ( length ) ) & 0xFFFF );

	relative = static_cast < int64_t > ( static_cast < int16_t > ( static_cast < uint16_t > ( offset - next ) ) );

	return true;

}

bool x86::asm16_accumulator ( const asm16_operand& item ) {

	return item.kind == asm16_kind::REG && item.reg == 0;

}

bool x86::asm16_absolute ( const asm16_operand& item ) {

	return item.kind == asm16_kind::MEM && item.base < 0 && item.index < 0;

}

int32_t x86::asm16_alu ( writer& w, const asm16_line& line, const wchar_t*& problem ) {

	const asm16_operand& a = line.operands [ 0 ];
	const asm16_operand& b = line.operands [ 1 ];

	for ( int32_t n = 0; n < 8; n++ ) {

		if ( !same ( line.mnemonic, asm16_alu_names [ n ] ) )
			continue;

		int32_t size = asm16_size_of ( a, b );

		if ( line.count != 2 ) {

			problem = L"This instruction takes two operands.";

			return -1;

		}

		if ( !size ) {

			problem = L"Say the operand size, like  word ptr [bx].";

			return -1;

		}

		if ( a.kind == asm16_kind::SREG || b.kind == asm16_kind::SREG || a.kind == asm16_kind::IMM ) {

			problem = L"That operand can't be used here.";

			return -1;

		}

		if ( b.kind == asm16_kind::IMM ) {

			if ( !asm16_fits ( b.value, size ) ) {

				problem = L"The immediate doesn't fit the operand size.";

				return -1;

			}

			if ( asm16_accumulator ( a ) && ( size == 1 || !fits8 ( b.value ) ) ) {

				asm16_prefixes ( w, line, size, nullptr );
				w.put ( static_cast < uint8_t > ( n * 8 + ( size == 1 ? 4 : 5 ) ) );
				w.put_value ( b.value, asm16_imm_bytes ( size ) );

				return 1;

			}

			uint8_t op = size == 1 ? 0x80 : ( fits8 ( b.value ) ? 0x83 : 0x81 );

			return asm16_encode ( w, line, size, &op, 1, n, a, op == 0x81 ? asm16_imm_bytes ( size ) : 1, b.value ) ? 1 : -1;

		}

		if ( b.kind == asm16_kind::REG ) {

			uint8_t op = static_cast < uint8_t > ( n * 8 + ( size == 1 ? 0 : 1 ) );

			return asm16_encode ( w, line, size, &op, 1, b.reg, a, 0, 0 ) ? 1 : -1;

		}

		if ( a.kind == asm16_kind::REG && b.kind == asm16_kind::MEM ) {

			uint8_t op = static_cast < uint8_t > ( n * 8 + ( size == 1 ? 2 : 3 ) );

			return asm16_encode ( w, line, size, &op, 1, a.reg, b, 0, 0 ) ? 1 : -1;

		}

		problem = L"Two memory operands aren't allowed.";

		return -1;

	}

	return 0;

}

int32_t x86::asm16_move ( writer& w, const asm16_line& line, const wchar_t*& problem ) {

	const asm16_operand& a = line.operands [ 0 ];
	const asm16_operand& b = line.operands [ 1 ];
	const char* name = line.mnemonic;

	if ( same ( name, "lea" ) || same ( name, "les" ) || same ( name, "lds" ) || same ( name, "lss" ) || same ( name, "lfs" ) || same ( name, "lgs" ) ) {

		if ( line.count != 2 || a.kind != asm16_kind::REG || a.size == 1 || b.kind != asm16_kind::MEM ) {

			problem = L"This takes a 16-bit or 32-bit register and a memory operand.";

			return -1;

		}

		uint8_t op [ 2 ] = { 0x8D, 0 };
		int32_t length = 1;

		if ( name [ 1 ] == 'e' && name [ 2 ] == 's' )
			op [ 0 ] = 0xC4;
		else if ( name [ 1 ] == 'd' )
			op [ 0 ] = 0xC5;
		else if ( name [ 1 ] != 'e' ) {

			op [ 0 ] = 0x0F;
			op [ 1 ] = static_cast < uint8_t > ( name [ 1 ] == 's' ? 0xB2 : ( name [ 1 ] == 'f' ? 0xB4 : 0xB5 ) );
			length = 2;

		}

		return asm16_encode ( w, line, a.size, op, length, a.reg, b, 0, 0 ) ? 1 : -1;

	}

	if ( !same ( name, "mov" ) )
		return 0;

	if ( line.count != 2 ) {

		problem = L"mov takes two operands.";

		return -1;

	}

	bool special_a = a.kind == asm16_kind::CR || a.kind == asm16_kind::DR;
	bool special_b = b.kind == asm16_kind::CR || b.kind == asm16_kind::DR;

	if ( special_a || special_b ) {

		const asm16_operand& special = special_a ? a : b;
		const asm16_operand& other = special_a ? b : a;

		if ( ( special_a && special_b ) || other.kind != asm16_kind::REG || other.size != 4 ) {

			problem = L"Control and debug registers move to and from 32-bit registers.";

			return -1;

		}

		w.put ( 0x0F );
		w.put ( static_cast < uint8_t > ( ( special.kind == asm16_kind::CR ? 0x20 : 0x21 ) + ( special_a ? 2 : 0 ) ) );
		w.put ( static_cast < uint8_t > ( 0xC0 | ( special.reg << 3 ) | other.reg ) );

		return 1;

	}

	if ( a.kind == asm16_kind::SREG ) {

		if ( a.reg == 1 || ( b.kind != asm16_kind::REG && b.kind != asm16_kind::MEM ) || ( b.kind == asm16_kind::REG && b.size == 1 ) ) {

			problem = L"Load a segment register (not cs) from a 16-bit register or memory.";

			return -1;

		}

		uint8_t op = 0x8E;

		return asm16_encode ( w, line, b.kind == asm16_kind::REG && b.size == 4 ? 4 : 2, &op, 1, a.reg, b, 0, 0 ) ? 1 : -1;

	}

	if ( b.kind == asm16_kind::SREG ) {

		if ( ( a.kind != asm16_kind::REG && a.kind != asm16_kind::MEM ) || ( a.kind == asm16_kind::REG && a.size == 1 ) ) {

			problem = L"Store a segment register into a 16-bit register or memory.";

			return -1;

		}

		uint8_t op = 0x8C;

		return asm16_encode ( w, line, a.kind == asm16_kind::REG ? a.size : 2, &op, 1, b.reg, a, 0, 0 ) ? 1 : -1;

	}

	int32_t size = asm16_size_of ( a, b );

	if ( !size ) {

		problem = L"Say the operand size, like  word ptr [bx].";

		return -1;

	}

	if ( a.kind == asm16_kind::IMM || a.kind == asm16_kind::POINTER || b.kind == asm16_kind::POINTER ) {

		problem = L"That operand can't be used here.";

		return -1;

	}

	if ( b.kind == asm16_kind::IMM ) {

		if ( !asm16_fits ( b.value, size ) ) {

			problem = L"The immediate doesn't fit the operand size.";

			return -1;

		}

		if ( a.kind == asm16_kind::REG ) {

			asm16_prefixes ( w, line, size, nullptr );
			w.put ( static_cast < uint8_t > ( ( size == 1 ? 0xB0 : 0xB8 ) + a.reg ) );
			w.put_value ( b.value, asm16_imm_bytes ( size ) );

			return 1;

		}

		uint8_t op = size == 1 ? 0xC6 : 0xC7;

		return asm16_encode ( w, line, size, &op, 1, 0, a, asm16_imm_bytes ( size ), b.value ) ? 1 : -1;

	}

	if ( b.kind == asm16_kind::REG ) {

		if ( asm16_accumulator ( b ) && asm16_absolute ( a ) ) {

			asm16_prefixes ( w, line, size, &a );
			w.put ( static_cast < uint8_t > ( size == 1 ? 0xA2 : 0xA3 ) );
			w.put_value ( a.value, a.wide ? 4 : 2 );

			return 1;

		}

		uint8_t op = size == 1 ? 0x88 : 0x89;

		return asm16_encode ( w, line, size, &op, 1, b.reg, a, 0, 0 ) ? 1 : -1;

	}

	if ( a.kind == asm16_kind::REG && b.kind == asm16_kind::MEM ) {

		if ( asm16_accumulator ( a ) && asm16_absolute ( b ) ) {

			asm16_prefixes ( w, line, size, &b );
			w.put ( static_cast < uint8_t > ( size == 1 ? 0xA0 : 0xA1 ) );
			w.put_value ( b.value, b.wide ? 4 : 2 );

			return 1;

		}

		uint8_t op = size == 1 ? 0x8A : 0x8B;

		return asm16_encode ( w, line, size, &op, 1, a.reg, b, 0, 0 ) ? 1 : -1;

	}

	problem = L"Two memory operands aren't allowed.";

	return -1;

}

int32_t x86::asm16_stack ( writer& w, const asm16_line& line, const wchar_t*& problem ) {

	const asm16_operand& a = line.operands [ 0 ];
	bool push = same ( line.mnemonic, "push" );

	if ( !push && !same ( line.mnemonic, "pop" ) )
		return 0;

	if ( line.count != 1 ) {

		problem = L"push and pop take one operand.";

		return -1;

	}

	if ( a.kind == asm16_kind::SREG ) {

		if ( !push && a.reg == 1 ) {

			problem = L"pop cs doesn't exist.";

			return -1;

		}

		if ( a.reg >= 4 ) {

			w.put ( 0x0F );
			w.put ( static_cast < uint8_t > ( ( a.reg == 4 ? 0xA0 : 0xA8 ) + ( push ? 0 : 1 ) ) );

		} else
			w.put ( static_cast < uint8_t > ( a.reg * 8 + ( push ? 6 : 7 ) ) );

		return 1;

	}

	if ( a.kind == asm16_kind::REG ) {

		if ( a.size == 1 ) {

			problem = L"push and pop work on 16-bit or 32-bit registers.";

			return -1;

		}

		asm16_prefixes ( w, line, a.size, nullptr );
		w.put ( static_cast < uint8_t > ( ( push ? 0x50 : 0x58 ) + a.reg ) );

		return 1;

	}

	if ( a.kind == asm16_kind::IMM && push ) {

		int32_t size = a.size == 4 ? 4 : 2;

		if ( !asm16_fits ( a.value, size ) ) {

			problem = L"The immediate doesn't fit the operand size.";

			return -1;

		}

		asm16_prefixes ( w, line, size, nullptr );

		if ( fits8 ( a.value ) ) {

			w.put ( 0x6A );
			w.put_value ( a.value, 1 );

		} else {

			w.put ( 0x68 );
			w.put_value ( a.value, size );

		}

		return 1;

	}

	if ( a.kind != asm16_kind::MEM || ( a.size && a.size != 2 && a.size != 4 ) ) {

		problem = L"push and pop take a register, a word or dword in memory, or (push) an immediate.";

		return -1;

	}

	uint8_t op = push ? 0xFF : 0x8F;

	return asm16_encode ( w, line, a.size == 4 ? 4 : 2, &op, 1, push ? 6 : 0, a, 0, 0 ) ? 1 : -1;

}

int32_t x86::asm16_unary ( writer& w, const asm16_line& line, const wchar_t*& problem ) {

	const asm16_operand& a = line.operands [ 0 ];

	for ( int32_t n = 0; n < 8; n++ ) {

		if ( !same ( line.mnemonic, asm16_unary_names [ n ] ) )
			continue;

		if ( line.count != 1 || ( a.kind != asm16_kind::REG && a.kind != asm16_kind::MEM ) ) {

			problem = L"This instruction takes one register or memory operand.";

			return -1;

		}

		if ( !a.size ) {

			problem = L"Say the operand size, like  word ptr [bx].";

			return -1;

		}

		if ( n < 2 && a.kind == asm16_kind::REG && a.size != 1 ) {

			asm16_prefixes ( w, line, a.size, nullptr );
			w.put ( static_cast < uint8_t > ( ( n ? 0x48 : 0x40 ) + a.reg ) );

			return 1;

		}

		uint8_t op = n < 2 ? ( a.size == 1 ? 0xFE : 0xFF ) : ( a.size == 1 ? 0xF6 : 0xF7 );

		return asm16_encode ( w, line, a.size, &op, 1, n, a, 0, 0 ) ? 1 : -1;

	}

	return 0;

}

int32_t x86::asm16_shift ( writer& w, const asm16_line& line, const wchar_t*& problem ) {

	const asm16_operand& a = line.operands [ 0 ];
	const asm16_operand& b = line.operands [ 1 ];

	for ( int32_t n = 0; n < 8; n++ ) {

		if ( !same ( line.mnemonic, asm16_shift_names [ n ] ) )
			continue;

		if ( ( line.count != 1 && line.count != 2 ) || ( a.kind != asm16_kind::REG && a.kind != asm16_kind::MEM ) ) {

			problem = L"Shift a register or memory operand.";

			return -1;

		}

		if ( !a.size ) {

			problem = L"Say the operand size, like  word ptr [bx].";

			return -1;

		}

		int32_t field = asm16_shift_fields [ n ];

		if ( line.count == 1 || ( b.kind == asm16_kind::IMM && b.value == 1 ) ) {

			uint8_t op = a.size == 1 ? 0xD0 : 0xD1;

			return asm16_encode ( w, line, a.size, &op, 1, field, a, 0, 0 ) ? 1 : -1;

		}

		if ( b.kind == asm16_kind::IMM && b.value >= 0 && b.value <= 255 ) {

			uint8_t op = a.size == 1 ? 0xC0 : 0xC1;

			return asm16_encode ( w, line, a.size, &op, 1, field, a, 1, b.value ) ? 1 : -1;

		}

		if ( b.kind == asm16_kind::REG && b.reg == 1 && b.size == 1 ) {

			uint8_t op = a.size == 1 ? 0xD2 : 0xD3;

			return asm16_encode ( w, line, a.size, &op, 1, field, a, 0, 0 ) ? 1 : -1;

		}

		problem = L"Shift by 1, an immediate or cl.";

		return -1;

	}

	return 0;

}

int32_t x86::asm16_extended ( writer& w, const asm16_line& line, const wchar_t*& problem ) {

	const asm16_operand& a = line.operands [ 0 ];
	const asm16_operand& b = line.operands [ 1 ];
	const asm16_operand& c = line.operands [ 2 ];
	const char* name = line.mnemonic;
	bool rm_b = b.kind == asm16_kind::REG || b.kind == asm16_kind::MEM;
	bool rm_a = a.kind == asm16_kind::REG || a.kind == asm16_kind::MEM;

	if ( same ( name, "movzx" ) || same ( name, "movsx" ) ) {

		int32_t from = b.size ? b.size : 1;

		if ( line.count != 2 || a.kind != asm16_kind::REG || a.size == 1 || !rm_b || from > 2 || from >= a.size ) {

			problem = L"movzx and movsx widen a byte or word into a larger register.";

			return -1;

		}

		uint8_t op [ 2 ] = { 0x0F, static_cast < uint8_t > ( ( name [ 3 ] == 'z' ? 0xB6 : 0xBE ) + ( from == 2 ? 1 : 0 ) ) };

		return asm16_encode ( w, line, a.size, op, 2, a.reg, b, 0, 0 ) ? 1 : -1;

	}

	if ( same ( name, "imul" ) && line.count >= 2 ) {

		if ( a.kind != asm16_kind::REG || a.size == 1 || !rm_b ) {

			problem = L"imul with more operands needs a 16-bit or 32-bit register destination.";

			return -1;

		}

		if ( line.count == 3 ) {

			if ( c.kind != asm16_kind::IMM || !asm16_fits ( c.value, a.size ) ) {

				problem = L"The third operand has to be an immediate that fits.";

				return -1;

			}

			uint8_t op = fits8 ( c.value ) ? 0x6B : 0x69;

			return asm16_encode ( w, line, a.size, &op, 1, a.reg, b, op == 0x6B ? 1 : asm16_imm_bytes ( a.size ), c.value ) ? 1 : -1;

		}

		uint8_t op [ 2 ] = { 0x0F, 0xAF };

		return asm16_encode ( w, line, a.size, op, 2, a.reg, b, 0, 0 ) ? 1 : -1;

	}

	if ( same ( name, "xadd" ) || same ( name, "cmpxchg" ) ) {

		int32_t size = asm16_size_of ( a, b );

		if ( line.count != 2 || b.kind != asm16_kind::REG || !rm_a ) {

			problem = L"The second operand has to be a register.";

			return -1;

		}

		uint8_t op [ 2 ] = { 0x0F, static_cast < uint8_t > ( ( name [ 0 ] == 'x' ? 0xC0 : 0xB0 ) + ( size == 1 ? 0 : 1 ) ) };

		return asm16_encode ( w, line, size, op, 2, b.reg, a, 0, 0 ) ? 1 : -1;

	}

	if ( name [ 0 ] == 'c' && name [ 1 ] == 'm' && name [ 2 ] == 'o' && name [ 3 ] == 'v' && find_condition ( name + 4 ) >= 0 ) {

		if ( line.count != 2 || a.kind != asm16_kind::REG || a.size == 1 || !rm_b ) {

			problem = L"cmov needs a 16-bit or 32-bit register destination.";

			return -1;

		}

		uint8_t op [ 2 ] = { 0x0F, static_cast < uint8_t > ( 0x40 + find_condition ( name + 4 ) ) };

		return asm16_encode ( w, line, a.size, op, 2, a.reg, b, 0, 0 ) ? 1 : -1;

	}

	if ( name [ 0 ] == 's' && name [ 1 ] == 'e' && name [ 2 ] == 't' && find_condition ( name + 3 ) >= 0 ) {

		if ( line.count != 1 || !rm_a || ( a.size && a.size != 1 ) ) {

			problem = L"set takes a byte register or byte in memory.";

			return -1;

		}

		uint8_t op [ 2 ] = { 0x0F, static_cast < uint8_t > ( 0x90 + find_condition ( name + 3 ) ) };

		return asm16_encode ( w, line, 1, op, 2, 0, a, 0, 0 ) ? 1 : -1;

	}

	int32_t bit = same ( name, "bt" ) ? 0 : ( same ( name, "bts" ) ? 1 : ( same ( name, "btr" ) ? 2 : ( same ( name, "btc" ) ? 3 : -1 ) ) );

	if ( bit >= 0 ) {

		int32_t size = asm16_size_of ( a, b );

		if ( line.count != 2 || !rm_a || size < 2 ) {

			problem = L"Bit tests take a 16-bit or 32-bit operand and a register or immediate.";

			return -1;

		}

		if ( b.kind == asm16_kind::IMM ) {

			uint8_t op [ 2 ] = { 0x0F, 0xBA };

			return asm16_encode ( w, line, size, op, 2, 4 + bit, a, 1, b.value ) ? 1 : -1;

		}

		if ( b.kind != asm16_kind::REG ) {

			problem = L"The bit number has to be a register or an immediate.";

			return -1;

		}

		uint8_t op [ 2 ] = { 0x0F, static_cast < uint8_t > ( 0xA3 + bit * 8 ) };

		return asm16_encode ( w, line, size, op, 2, b.reg, a, 0, 0 ) ? 1 : -1;

	}

	if ( same ( name, "bsf" ) || same ( name, "bsr" ) || same ( name, "lar" ) || same ( name, "lsl" ) ) {

		if ( line.count != 2 || a.kind != asm16_kind::REG || a.size == 1 || !rm_b ) {

			problem = L"This needs a 16-bit or 32-bit register destination.";

			return -1;

		}

		uint8_t second = name [ 0 ] == 'b' ? static_cast < uint8_t > ( name [ 2 ] == 'f' ? 0xBC : 0xBD ) : static_cast < uint8_t > ( name [ 1 ] == 'a' ? 0x02 : 0x03 );
		uint8_t op [ 2 ] = { 0x0F, second };

		return asm16_encode ( w, line, a.size, op, 2, a.reg, b, 0, 0 ) ? 1 : -1;

	}

	if ( same ( name, "shld" ) || same ( name, "shrd" ) ) {

		if ( line.count != 3 || !rm_a || b.kind != asm16_kind::REG || b.size == 1 ) {

			problem = L"Double shifts take a destination, a register and an immediate or cl.";

			return -1;

		}

		uint8_t base = name [ 2 ] == 'l' ? 0xA4 : 0xAC;

		if ( c.kind == asm16_kind::IMM ) {

			uint8_t op [ 2 ] = { 0x0F, base };

			return asm16_encode ( w, line, b.size, op, 2, b.reg, a, 1, c.value ) ? 1 : -1;

		}

		if ( c.kind == asm16_kind::REG && c.reg == 1 && c.size == 1 ) {

			uint8_t op [ 2 ] = { 0x0F, static_cast < uint8_t > ( base + 1 ) };

			return asm16_encode ( w, line, b.size, op, 2, b.reg, a, 0, 0 ) ? 1 : -1;

		}

		problem = L"Shift by an immediate or cl.";

		return -1;

	}

	if ( same ( name, "bswap" ) ) {

		if ( line.count != 1 || a.kind != asm16_kind::REG || a.size != 4 ) {

			problem = L"bswap takes a 32-bit register.";

			return -1;

		}

		asm16_prefixes ( w, line, 4, nullptr );
		w.put ( 0x0F );
		w.put ( static_cast < uint8_t > ( 0xC8 + a.reg ) );

		return 1;

	}

	if ( same ( name, "arpl" ) ) {

		if ( line.count != 2 || !rm_a || b.kind != asm16_kind::REG || b.size != 2 ) {

			problem = L"arpl takes a word and a 16-bit register.";

			return -1;

		}

		uint8_t op = 0x63;

		return asm16_encode ( w, line, 2, &op, 1, b.reg, a, 0, 0 ) ? 1 : -1;

	}

	return 0;

}

int32_t x86::asm16_branch ( writer& w, const asm16_line& line, const asm16_context& context, const wchar_t*& problem ) {

	const asm16_operand& a = line.operands [ 0 ];
	const char* name = line.mnemonic;
	int32_t loop = -1;

	if ( same ( name, "loop" ) )
		loop = 0xE2;
	else if ( same ( name, "loope" ) || same ( name, "loopz" ) )
		loop = 0xE1;
	else if ( same ( name, "loopne" ) || same ( name, "loopnz" ) )
		loop = 0xE0;
	else if ( same ( name, "jcxz" ) || same ( name, "jecxz" ) )
		loop = 0xE3;

	bool call = same ( name, "call" );
	bool jump = same ( name, "jmp" );
	int32_t condition = name [ 0 ] == 'j' && !jump && loop < 0 ? find_condition ( name + 1 ) : -1;

	if ( loop < 0 && !call && !jump && condition < 0 )
		return 0;

	if ( line.count != 1 ) {

		problem = L"Jumps and calls take one target.";

		return -1;

	}

	if ( a.kind == asm16_kind::POINTER ) {

		if ( !call && !jump ) {

			problem = L"Only jmp and call can go far.";

			return -1;

		}

		bool wide = a.value > 0xFFFF || a.size == 6;

		if ( a.value < 0 || a.value > 0xFFFFFFFFll || a.selector < 0 || a.selector > 0xFFFF ) {

			problem = L"The far address doesn't fit segment:offset.";

			return -1;

		}

		asm16_prefixes ( w, line, wide ? 4 : 2, nullptr );
		w.put ( static_cast < uint8_t > ( call ? 0x9A : 0xEA ) );
		w.put_value ( a.value, wide ? 4 : 2 );
		w.put_value ( a.selector, 2 );

		return 1;

	}

	if ( a.kind == asm16_kind::REG || a.kind == asm16_kind::MEM ) {

		if ( !call && !jump ) {

			problem = L"Conditional jumps need an address or label.";

			return -1;

		}

		bool distant = a.kind == asm16_kind::MEM && ( a.far_form || a.size == 4 || a.size == 6 );

		if ( a.kind == asm16_kind::REG && ( a.size == 1 || a.far_form ) ) {

			problem = L"Jump through a 16-bit register, or far through memory.";

			return -1;

		}

		int32_t size = distant ? ( a.size == 6 ? 4 : 2 ) : ( a.kind == asm16_kind::REG ? a.size : 2 );
		int32_t field = call ? ( distant ? 3 : 2 ) : ( distant ? 5 : 4 );
		uint8_t op = 0xFF;

		return asm16_encode ( w, line, size, &op, 1, field, a, 0, 0 ) ? 1 : -1;

	}

	if ( a.kind != asm16_kind::IMM ) {

		problem = L"Give a target address or label.";

		return -1;

	}

	int64_t relative = 0;

	if ( a.far_form ) {

		problem = L"Write a far target as  segment:offset.";

		return -1;

	}

	if ( loop >= 0 ) {

		bool wide = same ( name, "jecxz" );

		if ( !asm16_relative ( context, a.value, wide ? 3 : 2, relative ) ) {

			problem = L"The target is outside the code segment.";

			return -1;

		}

		if ( !fits8 ( relative ) ) {

			problem = L"The target is too far for a short jump.";

			return -1;

		}

		asm16_prefixes ( w, line, 0, nullptr );

		if ( wide )
			w.put ( 0x67 );

		w.put ( static_cast < uint8_t > ( loop ) );
		w.put_value ( relative, 1 );

		return 1;

	}

	if ( call ) {

		if ( !asm16_relative ( context, a.value, 3, relative ) ) {

			problem = L"The target is outside the code segment.";

			return -1;

		}

		asm16_prefixes ( w, line, 0, nullptr );
		w.put ( 0xE8 );
		w.put_value ( relative, 2 );

		return 1;

	}

	if ( !asm16_relative ( context, a.value, 2, relative ) ) {

		problem = L"The target is outside the code segment.";

		return -1;

	}

	if ( !a.near_form && fits8 ( relative ) ) {

		asm16_prefixes ( w, line, 0, nullptr );
		w.put ( static_cast < uint8_t > ( jump ? 0xEB : 0x70 + condition ) );
		w.put_value ( relative, 1 );

		return 1;

	}

	if ( a.short_form ) {

		problem = L"The target is too far for a short jump.";

		return -1;

	}

	asm16_relative ( context, a.value, jump ? 3 : 4, relative );
	asm16_prefixes ( w, line, 0, nullptr );

	if ( jump )
		w.put ( 0xE9 );
	else {

		w.put ( 0x0F );
		w.put ( static_cast < uint8_t > ( 0x80 + condition ) );

	}

	w.put_value ( relative, 2 );

	return 1;

}

int32_t x86::asm16_string ( writer& w, const asm16_line& line, const wchar_t*& problem ) {

	const char* name = line.mnemonic;
	uint8_t op = 0;
	int32_t source = -1;
	int32_t target = -1;
	int32_t port = -1;
	int32_t wanted = 1;

	if ( same ( name, "movs" ) ) {

		op = 0xA4;
		target = 0;
		source = 1;
		wanted = 2;

	} else if ( same ( name, "cmps" ) ) {

		op = 0xA6;
		source = 0;
		target = 1;
		wanted = 2;

	} else if ( same ( name, "lods" ) ) {

		op = 0xAC;
		source = 0;

	} else if ( same ( name, "stos" ) ) {

		op = 0xAA;
		target = 0;

	} else if ( same ( name, "scas" ) ) {

		op = 0xAE;
		target = 0;

	} else if ( same ( name, "ins" ) ) {

		op = 0x6C;
		target = 0;
		port = 1;
		wanted = 2;

	} else if ( same ( name, "outs" ) ) {

		op = 0x6E;
		port = 0;
		source = 1;
		wanted = 2;

	} else if ( same ( name, "xlat" ) && line.count == 1 ) {

		op = 0xD7;
		source = 0;

	} else
		return 0;

	if ( line.count != wanted ) {

		problem = L"Give the string operands, like  movs byte ptr es:[di], byte ptr [si].";

		return -1;

	}

	int32_t size = 0;
	bool wide = false;

	for ( int32_t i = 0; i < line.count; i++ ) {

		const asm16_operand& item = line.operands [ i ];

		if ( i == port ) {

			if ( item.kind != asm16_kind::REG || item.size != 2 || item.reg != 2 ) {

				problem = L"The port has to be dx.";

				return -1;

			}

			continue;

		}

		int32_t reg = op == 0xD7 ? 3 : ( i == source ? 6 : 7 );

		if ( item.kind != asm16_kind::MEM || item.base != reg || item.index >= 0 || item.value || ( i == target && item.segment >= 0 && item.segment != 0 ) ) {

			problem = op == 0xD7 ? L"xlat reads [bx]." : L"String operands are [si] for the source and es:[di] for the destination.";

			return -1;

		}

		if ( item.size )
			size = item.size;

		wide = wide || item.wide;

	}

	if ( op == 0xD7 )
		size = 1;

	if ( size != 1 && size != 2 && size != 4 ) {

		problem = L"Say the size, like  byte ptr es:[di].";

		return -1;

	}

	asm16_operand prefix = source >= 0 ? line.operands [ source ] : line.operands [ target ];

	if ( source < 0 )
		prefix.segment = -1;

	prefix.wide = wide;
	asm16_prefixes ( w, line, size, &prefix );
	w.put ( static_cast < uint8_t > ( op + ( size == 1 || op == 0xD7 ? 0 : 1 ) ) );

	return 1;

}

int32_t x86::asm16_misc ( writer& w, const asm16_line& line, const wchar_t*& problem ) {

	const asm16_operand& a = line.operands [ 0 ];
	const asm16_operand& b = line.operands [ 1 ];
	const char* name = line.mnemonic;

	if ( ( same ( name, "ret" ) || same ( name, "retn" ) || same ( name, "retf" ) ) && line.count == 1 ) {

		if ( a.kind != asm16_kind::IMM || !asm16_fits ( a.value, 2 ) ) {

			problem = L"ret pops a 16-bit immediate count of bytes.";

			return -1;

		}

		w.put ( static_cast < uint8_t > ( name [ 3 ] == 'f' ? 0xCA : 0xC2 ) );
		w.put_value ( a.value, 2 );

		return 1;

	}

	if ( ( same ( name, "aam" ) || same ( name, "aad" ) ) && line.count == 1 ) {

		if ( a.kind != asm16_kind::IMM || !asm16_fits ( a.value, 1 ) ) {

			problem = L"The base has to be a byte immediate.";

			return -1;

		}

		w.put ( static_cast < uint8_t > ( name [ 2 ] == 'm' ? 0xD4 : 0xD5 ) );
		w.put_value ( a.value, 1 );

		return 1;

	}

	if ( same ( name, "int" ) ) {

		if ( line.count != 1 || a.kind != asm16_kind::IMM || a.value < 0 || a.value > 255 ) {

			problem = L"int takes a vector number from 0 to 0FFh.";

			return -1;

		}

		w.put ( 0xCD );
		w.put_value ( a.value, 1 );

		return 1;

	}

	if ( same ( name, "enter" ) ) {

		if ( line.count != 2 || a.kind != asm16_kind::IMM || b.kind != asm16_kind::IMM || !asm16_fits ( a.value, 2 ) || b.value < 0 || b.value > 255 ) {

			problem = L"enter takes a frame size and a nesting level.";

			return -1;

		}

		w.put ( 0xC8 );
		w.put_value ( a.value, 2 );
		w.put_value ( b.value, 1 );

		return 1;

	}

	if ( same ( name, "in" ) || same ( name, "out" ) ) {

		bool input = name [ 0 ] == 'i';
		const asm16_operand& data = input ? a : b;
		const asm16_operand& place = input ? b : a;

		if ( line.count != 2 || !asm16_accumulator ( data ) ) {

			problem = L"in and out move al, ax or eax through a port.";

			return -1;

		}

		asm16_prefixes ( w, line, data.size, nullptr );

		if ( place.kind == asm16_kind::IMM && place.value >= 0 && place.value <= 255 ) {

			w.put ( static_cast < uint8_t > ( ( input ? 0xE4 : 0xE6 ) + ( data.size == 1 ? 0 : 1 ) ) );
			w.put_value ( place.value, 1 );

			return 1;

		}

		if ( place.kind == asm16_kind::REG && place.size == 2 && place.reg == 2 ) {

			w.put ( static_cast < uint8_t > ( ( input ? 0xEC : 0xEE ) + ( data.size == 1 ? 0 : 1 ) ) );

			return 1;

		}

		problem = L"The port has to be a byte immediate or dx.";

		return -1;

	}

	for ( int32_t i = 0; i < asm16_simple_count; i++ ) {

		const asm16_simple& item = asm16_simples [ i ];

		if ( !same ( name, item.name ) )
			continue;

		if ( line.count ) {

			problem = L"This instruction takes no operands.";

			return -1;

		}

		asm16_prefixes ( w, line, 0, nullptr );

		for ( int32_t k = 0; k < item.length; k++ )
			w.put ( item.bytes [ k ] );

		return 1;

	}

	return 0;

}

int32_t x86::asm16_system ( writer& w, const asm16_line& line, const wchar_t*& problem ) {

	const asm16_operand& a = line.operands [ 0 ];

	for ( int32_t i = 0; i < asm16_group_count; i++ ) {

		const asm16_group& item = asm16_groups [ i ];

		if ( !same ( line.mnemonic, item.name ) )
			continue;

		bool memory_only = item.opcode [ 1 ] == 0x01 && item.field != 4 && item.field != 6;

		if ( line.count != 1 || ( a.kind != asm16_kind::MEM && ( a.kind != asm16_kind::REG || memory_only || a.size == 1 ) ) ) {

			problem = memory_only ? L"This takes a memory operand." : L"This takes a 16-bit register or memory operand.";

			return -1;

		}

		return asm16_encode ( w, line, a.kind == asm16_kind::REG && a.size == 4 ? 4 : 2, item.opcode, item.length, item.field, a, 0, 0 ) ? 1 : -1;

	}

	return 0;

}

int32_t x86::asm16_float ( writer& w, const asm16_line& line, const wchar_t*& problem ) {

	const asm16_operand& a = line.operands [ 0 ];
	const char* name = line.mnemonic;

	if ( name [ 0 ] != 'f' )
		return 0;

	bool waits = same ( name, "fstsw" ) || same ( name, "fstcw" );

	if ( same ( name, "fnstsw" ) || same ( name, "fstsw" ) ) {

		if ( line.count == 1 && asm16_accumulator ( a ) && a.size == 2 ) {

			if ( waits )
				w.put ( 0x9B );

			w.put ( 0xDF );
			w.put ( 0xE0 );

			return 1;

		}

		if ( line.count != 1 || a.kind != asm16_kind::MEM || ( a.size && a.size != 2 ) ) {

			problem = L"fnstsw stores into ax or a word in memory.";

			return -1;

		}

		if ( waits )
			w.put ( 0x9B );

		uint8_t op = 0xDD;

		return asm16_encode ( w, line, 2, &op, 1, 7, a, 0, 0 ) ? 1 : -1;

	}

	int32_t control = same ( name, "fnstcw" ) || same ( name, "fstcw" ) ? 7 : ( same ( name, "fldcw" ) ? 5 : -1 );

	if ( control >= 0 ) {

		if ( line.count != 1 || a.kind != asm16_kind::MEM || ( a.size && a.size != 2 ) ) {

			problem = L"The control word is a word in memory.";

			return -1;

		}

		if ( waits )
			w.put ( 0x9B );

		uint8_t op = 0xD9;

		return asm16_encode ( w, line, 2, &op, 1, control, a, 0, 0 ) ? 1 : -1;

	}

	int32_t arith = same ( name, "fadd" ) ? 0 : ( same ( name, "fmul" ) ? 1 : ( same ( name, "fcom" ) ? 2 : ( same ( name, "fcomp" ) ? 3 : ( same ( name, "fsub" ) ? 4 : ( same ( name, "fsubr" ) ? 5 : ( same ( name, "fdiv" ) ? 6 : ( same ( name, "fdivr" ) ? 7 : -1 ) ) ) ) ) ) );
	uint8_t op = 0;
	int32_t field = -1;

	if ( line.count == 1 && a.kind == asm16_kind::MEM ) {

		if ( arith >= 0 && ( a.size == 4 || a.size == 8 ) ) {

			op = a.size == 4 ? 0xD8 : 0xDC;
			field = arith;

		} else if ( same ( name, "fld" ) || same ( name, "fst" ) || same ( name, "fstp" ) ) {

			int32_t kind = name [ 1 ] == 'l' ? 0 : ( name [ 3 ] == 'p' ? 3 : 2 );

			if ( a.size == 4 || a.size == 8 ) {

				op = a.size == 4 ? 0xD9 : 0xDD;
				field = kind;

			} else if ( a.size == 10 && kind != 2 ) {

				op = 0xDB;
				field = kind == 0 ? 5 : 7;

			}

		} else if ( same ( name, "fild" ) || same ( name, "fist" ) || same ( name, "fistp" ) ) {

			int32_t kind = name [ 2 ] == 'l' ? 0 : ( name [ 4 ] == 'p' ? 3 : 2 );

			if ( a.size == 2 || a.size == 4 ) {

				op = a.size == 2 ? 0xDF : 0xDB;
				field = kind;

			} else if ( a.size == 8 && kind != 2 ) {

				op = 0xDF;
				field = kind == 0 ? 5 : 7;

			}

		}

	}

	if ( field < 0 ) {

		if ( arith < 0 && !same ( name, "fld" ) && !same ( name, "fst" ) && !same ( name, "fstp" ) && !same ( name, "fild" ) && !same ( name, "fist" ) && !same ( name, "fistp" ) )
			return 0;

		problem = L"Give a memory operand with its size, like  qword ptr [bx].";

		return -1;

	}

	return asm16_encode ( w, line, 2, &op, 1, field, a, 0, 0 ) ? 1 : -1;

}

int32_t x86::asm16_dispatch ( writer& w, const asm16_line& line, const asm16_context& context, const wchar_t*& problem ) {

	int32_t result = asm16_alu ( w, line, problem );

	if ( !result )
		result = asm16_move ( w, line, problem );

	if ( !result )
		result = asm16_stack ( w, line, problem );

	if ( !result )
		result = asm16_extended ( w, line, problem );

	if ( !result )
		result = asm16_unary ( w, line, problem );

	if ( !result )
		result = asm16_shift ( w, line, problem );

	if ( !result ) {

		if ( same ( line.mnemonic, "test" ) || same ( line.mnemonic, "xchg" ) ) {

			const asm16_operand& a = line.operands [ 0 ];
			const asm16_operand& b = line.operands [ 1 ];
			bool test = line.mnemonic [ 0 ] == 't';
			int32_t size = asm16_size_of ( a, b );

			if ( line.count != 2 || !size ) {

				problem = L"Give two operands with a known size.";

				return -1;

			}

			if ( test && b.kind == asm16_kind::IMM ) {

				if ( !asm16_fits ( b.value, size ) ) {

					problem = L"The immediate doesn't fit the operand size.";

					return -1;

				}

				if ( asm16_accumulator ( a ) ) {

					asm16_prefixes ( w, line, size, nullptr );
					w.put ( static_cast < uint8_t > ( size == 1 ? 0xA8 : 0xA9 ) );
					w.put_value ( b.value, asm16_imm_bytes ( size ) );

					return 1;

				}

				uint8_t op = size == 1 ? 0xF6 : 0xF7;

				return asm16_encode ( w, line, size, &op, 1, 0, a, asm16_imm_bytes ( size ), b.value ) ? 1 : -1;

			}

			if ( !test && size != 1 && a.kind == asm16_kind::REG && b.kind == asm16_kind::REG && a.size == b.size && ( asm16_accumulator ( a ) || asm16_accumulator ( b ) ) ) {

				asm16_prefixes ( w, line, size, nullptr );
				w.put ( static_cast < uint8_t > ( 0x90 + ( asm16_accumulator ( a ) ? b.reg : a.reg ) ) );

				return 1;

			}

			bool both = a.kind == asm16_kind::REG && b.kind == asm16_kind::REG;
			const asm16_operand& reg = both && !test ? a : ( b.kind == asm16_kind::REG ? b : a );
			const asm16_operand& rm = &reg == &a ? b : a;

			if ( reg.kind != asm16_kind::REG || ( rm.kind != asm16_kind::REG && rm.kind != asm16_kind::MEM ) ) {

				problem = L"One operand has to be a register.";

				return -1;

			}

			uint8_t op = static_cast < uint8_t > ( ( test ? 0x84 : 0x86 ) + ( size == 1 ? 0 : 1 ) );

			return asm16_encode ( w, line, size, &op, 1, reg.reg, rm, 0, 0 ) ? 1 : -1;

		}

	}

	if ( !result )
		result = asm16_branch ( w, line, context, problem );

	if ( !result )
		result = asm16_string ( w, line, problem );

	if ( !result )
		result = asm16_misc ( w, line, problem );

	if ( !result )
		result = asm16_system ( w, line, problem );

	if ( !result )
		result = asm16_float ( w, line, problem );

	return result;

}

int32_t x86::assemble16 ( const wchar_t* text, uint64_t address, uint64_t code_base, uint64_t data_base, resolver* names, uint8_t* out, int32_t room, wchar_t* problem, int32_t problem_room ) {

	const wchar_t* message = nullptr;
	asm16_line line;
	asm16_context context;

	context.address = address;
	context.code_base = code_base;
	context.data_base = data_base;
	context.names = names;

	auto fail = [ & ] ( const wchar_t* text_out ) {

		int32_t i = 0;

		for ( ; text_out [ i ] && i < problem_room - 1; i++ )
			problem [ i ] = text_out [ i ];

		if ( problem_room > 0 )
			problem [ i ] = 0;

		return -1;

	};

	if ( !asm16_parse ( text, names, line, message ) )
		return fail ( message ? message : L"Couldn't read that instruction." );

	asm16_adjust ( line, context );

	writer w = { out, room };
	int32_t result = asm16_dispatch ( w, line, context, message );

	if ( !result )
		return fail ( L"Plumb's 16-bit assembler doesn't know that instruction yet. Patch the bytes directly with Ctrl+Alt+B." );

	if ( result < 0 )
		return fail ( message ? message : L"That memory operand can't be encoded. 16-bit addresses use bx or bp with si or di." );

	if ( w.failed )
		return fail ( L"The encoding is too long." );

	if ( ( line.lock && ( !w.length || out [ 0 ] != 0xF0 ) ) || ( line.repeat && ( !w.length || ( out [ 0 ] != line.repeat && ( w.length < 2 || out [ 1 ] != line.repeat ) ) ) ) )
		return fail ( L"That prefix can't go on this instruction." );

	instruction check;

	if ( !decode ( out, static_cast < size_t > ( w.length ), address, mode::M16, code_base, check ) || check.length != w.length )
		return fail ( L"That combination of operands can't be encoded." );

	return w.length;

}
