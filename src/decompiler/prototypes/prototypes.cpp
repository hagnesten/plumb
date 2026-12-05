#include "decompiler/prototypes/prototypes.h"
#include "decompiler/builder/builder.h"
#include "decompiler/typebank/bank/bank.h"
#include "base/strings/strings.h"

const decompiler::named_type decompiler::known_types [ ] = {
	{ L"int8_t", 1, SIGNED }, { L"uint8_t", 1, UNSIGNED }, { L"int16_t", 2, SIGNED }, { L"uint16_t", 2, UNSIGNED },
	{ L"int32_t", 4, SIGNED }, { L"uint32_t", 4, UNSIGNED }, { L"int64_t", 8, SIGNED }, { L"uint64_t", 8, UNSIGNED },
	{ L"__int8", 1, SIGNED }, { L"__int16", 2, SIGNED }, { L"__int32", 4, SIGNED }, { L"__int64", 8, SIGNED },
	{ L"BYTE", 1, UNSIGNED }, { L"UCHAR", 1, UNSIGNED }, { L"CHAR", 1, SIGNED }, { L"BOOLEAN", 1, UNSIGNED },
	{ L"WORD", 2, UNSIGNED }, { L"USHORT", 2, UNSIGNED }, { L"SHORT", 2, SIGNED }, { L"WCHAR", 2, UNSIGNED },
	{ L"wchar_t", 2, UNSIGNED }, { L"char16_t", 2, UNSIGNED }, { L"DWORD", 4, UNSIGNED }, { L"ULONG", 4, UNSIGNED },
	{ L"UINT", 4, UNSIGNED }, { L"LONG", 4, SIGNED }, { L"INT", 4, SIGNED }, { L"BOOL", 4, SIGNED },
	{ L"NTSTATUS", 4, SIGNED }, { L"HRESULT", 4, SIGNED }, { L"char32_t", 4, UNSIGNED }, { L"QWORD", 8, UNSIGNED },
	{ L"ULONGLONG", 8, UNSIGNED }, { L"LONGLONG", 8, SIGNED }, { L"DWORD64", 8, UNSIGNED }, { L"ULONG64", 8, UNSIGNED },
	{ L"LONG64", 8, SIGNED }, { L"bool", 1, UNSIGNED }, { L"_Bool", 1, UNSIGNED }, { L"float", 4, FLOATING },
	{ L"FLOAT", 4, FLOATING }, { L"double", 8, FLOATING }, { L"_BYTE", 1, UNSIGNED }, { L"_WORD", 2, UNSIGNED },
	{ L"_DWORD", 4, UNSIGNED }, { L"_QWORD", 8, UNSIGNED }, { L"_BOOL1", 1, UNSIGNED }, { L"_BOOL4", 4, UNSIGNED },
	{ L"_BOOL8", 8, UNSIGNED }, { L"LSTATUS", 4, SIGNED }, { L"errno_t", 4, SIGNED }, { L"ATOM", 2, UNSIGNED },
	{ L"LANGID", 2, UNSIGNED }, { L"LCID", 4, UNSIGNED }, { L"LCTYPE", 4, UNSIGNED }, { L"COLORREF", 4, UNSIGNED },
	{ L"ACCESS_MASK", 4, UNSIGNED }, { L"REGSAM", 4, UNSIGNED }, { L"ALG_ID", 4, UNSIGNED }, { L"GROUP", 4, UNSIGNED },
	{ L"INTERNET_PORT", 2, UNSIGNED }, { L"u_short", 2, UNSIGNED }, { L"u_long", 4, UNSIGNED }, { L"wint_t", 2, UNSIGNED },
	{ L"OLECHAR", 2, UNSIGNED }, { L"INT8", 1, SIGNED }, { L"UINT8", 1, UNSIGNED }, { L"INT16", 2, SIGNED },
	{ L"UINT16", 2, UNSIGNED }, { L"INT32", 4, SIGNED }, { L"UINT32", 4, UNSIGNED }, { L"INT64", 8, SIGNED },
	{ L"UINT64", 8, UNSIGNED }, { L"ULONG32", 4, UNSIGNED }, { L"LONG32", 4, SIGNED }, { L"DWORD32", 4, UNSIGNED },
	{ L"DWORDLONG", 8, UNSIGNED }, { L"time_t", 8, SIGNED }, { L"__time64_t", 8, SIGNED }, { L"clock_t", 4, SIGNED },
	{ L"LARGE_INTEGER", 8, SIGNED }, { L"ULARGE_INTEGER", 8, UNSIGNED }, { L"FILETIME", 8, UNSIGNED }, { L"LUID", 8, UNSIGNED },
	{ L"REGHANDLE", 8, UNSIGNED }, { L"_crt_app_type", 4, SIGNED }, { L"_crt_argv_mode", 4, SIGNED },
	{ L"int8x8_t", 8, FLOATING }, { L"int8x16_t", 16, FLOATING }, { L"uint8x8_t", 8, FLOATING }, { L"uint8x16_t", 16, FLOATING },
	{ L"int16x4_t", 8, FLOATING }, { L"int16x8_t", 16, FLOATING }, { L"uint16x4_t", 8, FLOATING }, { L"uint16x8_t", 16, FLOATING },
	{ L"int32x2_t", 8, FLOATING }, { L"int32x4_t", 16, FLOATING }, { L"uint32x2_t", 8, FLOATING }, { L"uint32x4_t", 16, FLOATING },
	{ L"int64x1_t", 8, FLOATING }, { L"int64x2_t", 16, FLOATING }, { L"uint64x1_t", 8, FLOATING }, { L"uint64x2_t", 16, FLOATING },
	{ L"float16x4_t", 8, FLOATING }, { L"float16x8_t", 16, FLOATING }, { L"float32x2_t", 8, FLOATING }, { L"float32x4_t", 16, FLOATING },
	{ L"float64x1_t", 8, FLOATING }, { L"float64x2_t", 16, FLOATING }, { L"poly8x8_t", 8, FLOATING }, { L"poly8x16_t", 16, FLOATING },
	{ L"poly16x4_t", 8, FLOATING }, { L"poly16x8_t", 16, FLOATING }, { L"poly64x1_t", 8, FLOATING }, { L"poly64x2_t", 16, FLOATING }
};

const wchar_t* decompiler::pointer_types [ ] = {
	L"size_t", L"ssize_t", L"uintptr_t", L"intptr_t", L"ptrdiff_t", L"SIZE_T", L"ULONG_PTR", L"LONG_PTR", L"UINT_PTR", L"DWORD_PTR", L"INT_PTR",
	L"rsize_t", L"WPARAM", L"LPARAM", L"LRESULT", L"SOCKET", L"HCRYPTPROV", L"HCRYPTKEY", L"HCRYPTHASH", L"SERVICE_STATUS_HANDLE", L"KAFFINITY"
};

const wchar_t* decompiler::handle_types [ ] = {
	L"HANDLE", L"HMODULE", L"HINSTANCE", L"HWND", L"HKEY", L"LPVOID", L"PVOID", L"LPCVOID", L"LPCSTR", L"LPSTR", L"LPCWSTR", L"LPWSTR", L"PCSTR", L"PSTR", L"PCWSTR", L"PWSTR", L"LPBYTE", L"PBYTE", L"FARPROC",
	L"LPDWORD", L"PDWORD", L"LPWORD", L"PWORD", L"LPLONG", L"PLONG", L"PULONG", L"PUCHAR", L"PUINT", L"LPBOOL", L"PBOOL", L"PSIZE_T", L"PULONG_PTR", L"PDWORD_PTR", L"PDWORD64", L"LPHANDLE", L"PHANDLE", L"PHKEY",
	L"HDC", L"HMENU", L"HICON", L"HCURSOR", L"HBRUSH", L"HGDIOBJ", L"HBITMAP", L"HFONT", L"HPEN", L"HRGN", L"HMONITOR", L"HHOOK", L"HGLOBAL", L"HLOCAL", L"HRSRC", L"SC_HANDLE", L"HINTERNET", L"HDESK", L"HWINSTA", L"HKL", L"HACCEL",
	L"LPCH", L"LPWCH", L"LPCCH", L"LPCWCH", L"PCNZWCH", L"PCSZ", L"LPOLESTR", L"LPCOLESTR", L"BSTR", L"PSID", L"PACL", L"PSECURITY_DESCRIPTOR",
	L"BCRYPT_HANDLE", L"BCRYPT_ALG_HANDLE", L"BCRYPT_KEY_HANDLE", L"BCRYPT_HASH_HANDLE", L"PTP_WORK", L"PSLIST_ENTRY", L"DPI_AWARENESS_CONTEXT", L"LPUNKNOWN"
};

const wchar_t* decompiler::ignored_words [ ] = {
	L"const", L"volatile", L"struct", L"class", L"enum", L"union", L"__ptr64", L"__unaligned", L"__restrict", L"restrict"
};

const wchar_t* decompiler::calling_words [ ] = {
	L"__fastcall", L"__stdcall", L"__cdecl", L"__thiscall", L"__vectorcall", L"__usercall", L"WINAPI", L"CALLBACK", L"APIENTRY", L"NTAPI", L"__userpurge"
};

const wchar_t* const decompiler::location_names [ 4 ] [ 8 ] = {
	{ L"rax", L"rcx", L"rdx", L"rbx", L"rsp", L"rbp", L"rsi", L"rdi" },
	{ L"eax", L"ecx", L"edx", L"ebx", L"esp", L"ebp", L"esi", L"edi" },
	{ L"ax", L"cx", L"dx", L"bx", L"sp", L"bp", L"si", L"di" },
	{ L"al", L"cl", L"dl", L"bl", L"spl", L"bpl", L"sil", L"dil" }
};

bool decompiler::same ( const wchar_t* a, const wchar_t* b ) {

	while ( *a && *a == *b ) {

		a++;
		b++;

	}

	return *a == *b;

}

bool decompiler::identifier_char ( wchar_t c ) {

	return ( c >= L'a' && c <= L'z' ) || ( c >= L'A' && c <= L'Z' ) || ( c >= L'0' && c <= L'9' ) || c == L'_' || c == L':' || c == L'$' || c == L'@';

}

void decompiler::split ( const wchar_t* text, int32_t length, token_list& out ) {

	out.count = 0;

	for ( int32_t i = 0; i < length && out.count < 24; ) {

		wchar_t c = text [ i ];

		if ( c == L' ' || c == L'\t' ) {

			i++;

			continue;

		}

		int32_t size = 0;

		if ( identifier_char ( c ) ) {

			while ( i < length && identifier_char ( text [ i ] ) && size < 63 )
				out.text [ out.count ] [ size++ ] = text [ i++ ];

		} else if ( c == L'.' && i + 2 < length && text [ i + 1 ] == L'.' && text [ i + 2 ] == L'.' ) {

			for ( int32_t k = 0; k < 3; k++ )
				out.text [ out.count ] [ size++ ] = text [ i++ ];

		} else
			out.text [ out.count ] [ size++ ] = text [ i++ ];

		out.text [ out.count ] [ size ] = 0;
		out.count++;

	}

}

bool decompiler::is_type_word ( const wchar_t* word ) {

	static const wchar_t* words [ ] = { L"void", L"char", L"short", L"int", L"long", L"unsigned", L"signed", L"float", L"double" };

	if ( in_list ( word, words ) || in_list ( word, pointer_types ) || in_list ( word, handle_types ) || in_list ( word, ignored_words ) )
		return true;

	for ( const named_type& item : known_types ) {

		if ( same ( word, item.name ) )
			return true;

	}

	return false;

}

bool decompiler::parse_tokens ( const token_list& tokens, int32_t from, int32_t to, bool long_mode, c_type& out, wchar_t* text, int32_t room ) {

	out = c_type ( );

	uint8_t pointer_size = long_mode ? 8 : 4;
	int32_t stars = 0;
	int32_t longs = 0;
	bool is_unsigned = false;
	bool is_signed = false;
	bool is_short = false;
	bool is_char = false;
	bool is_int = false;
	bool is_void = false;
	bool is_float = false;
	bool is_double = false;
	const named_type* named = nullptr;
	bool sized_pointer = false;
	bool handle = false;
	bool custom = false;
	const wchar_t* custom_word = nullptr;
	int32_t length = 0;

	for ( int32_t i = from; i < to; i++ ) {

		const wchar_t* word = tokens.text [ i ];

		if ( word [ 0 ] == L'*' || word [ 0 ] == L'&' ) {

			stars++;

			if ( length && text [ length - 1 ] != L'*' && length < room - 3 )
				text [ length++ ] = L' ';

			if ( length < room - 2 )
				text [ length++ ] = L'*';

			continue;

		}

		if ( !identifier_char ( word [ 0 ] ) )
			return false;

		if ( in_list ( word, calling_words ) )
			continue;

		if ( length && length < room - 2 )
			text [ length++ ] = L' ';

		for ( const wchar_t* at = word; *at && length < room - 2; at++ )
			text [ length++ ] = *at;

		if ( in_list ( word, ignored_words ) )
			continue;

		if ( same ( word, L"unsigned" ) )
			is_unsigned = true;
		else if ( same ( word, L"signed" ) )
			is_signed = true;
		else if ( same ( word, L"long" ) )
			longs++;
		else if ( same ( word, L"short" ) )
			is_short = true;
		else if ( same ( word, L"char" ) )
			is_char = true;
		else if ( same ( word, L"int" ) )
			is_int = true;
		else if ( same ( word, L"void" ) )
			is_void = true;
		else if ( same ( word, L"float" ) )
			is_float = true;
		else if ( same ( word, L"double" ) )
			is_double = true;
		else if ( in_list ( word, pointer_types ) )
			sized_pointer = true;
		else if ( in_list ( word, handle_types ) )
			handle = true;
		else {

			for ( const named_type& item : known_types ) {

				if ( same ( word, item.name ) )
					named = &item;

			}

			if ( !named ) {

				custom = true;
				custom_word = word;

			}

		}

	}

	while ( length && text [ length - 1 ] == L' ' )
		length--;

	text [ length ] = 0;

	if ( !length )
		return false;

	out.stars = stars;

	if ( custom_word ) {

		int32_t k = 0;

		for ( ; custom_word [ k ] && k < 47; k++ )
			out.custom_name [ k ] = custom_word [ k ];

		out.custom_name [ k ] = 0;

	}

	if ( stars || handle ) {

		out.size = pointer_size;
		out.bits = POINTER | UNSIGNED;
		out.pointer = true;

		if ( custom_word && stars == 1 ) {

			int32_t k = 0;

			for ( ; custom_word [ k ] && k < 47; k++ )
				out.pointee [ k ] = custom_word [ k ];

			out.pointee [ k ] = 0;

		}

		return true;

	}

	if ( custom ) {

		out.size = pointer_size;
		out.bits = 0;
		out.custom = true;

		if ( custom_word && bank_pointer_alias ( custom_word, out.pointee, 48 ) ) {

			out.bits = POINTER | UNSIGNED;
			out.pointer = true;
			out.custom = false;

		}

		return true;

	}

	if ( is_void ) {

		out.empty = true;

		return true;

	}

	if ( named ) {

		out.size = named->size;
		out.bits = is_unsigned && ( named->bits & SIGNED ) ? UNSIGNED : named->bits;

	} else if ( sized_pointer ) {

		out.size = pointer_size;
		out.bits = UNSIGNED;

	} else if ( is_float ) {

		out.size = 4;
		out.bits = FLOATING;

	} else if ( is_double ) {

		out.size = 8;
		out.bits = FLOATING;

	} else if ( is_char ) {

		out.size = 1;
		out.bits = is_unsigned ? UNSIGNED : SIGNED;

	} else if ( is_short ) {

		out.size = 2;
		out.bits = is_unsigned ? UNSIGNED : SIGNED;

	} else if ( longs >= 2 ) {

		out.size = 8;
		out.bits = is_unsigned ? UNSIGNED : SIGNED;

	} else if ( longs == 1 || is_int || is_unsigned || is_signed ) {

		out.size = 4;
		out.bits = is_unsigned ? UNSIGNED : SIGNED;

	} else
		return false;

	return true;

}

bool decompiler::parse_type ( const wchar_t* text, bool long_mode, c_type& out, wchar_t* clean, int32_t room ) {

	token_list tokens;
	int32_t length = 0;

	while ( text [ length ] )
		length++;

	split ( text, length, tokens );

	return tokens.count && parse_tokens ( tokens, 0, tokens.count, long_mode, out, clean, room );

}

bool decompiler::has_locations ( const wchar_t* text ) {

	for ( int32_t i = 0; text [ i ]; i++ ) {

		if ( text [ i ] == L'@' && text [ i + 1 ] == L'<' )
			return true;

	}

	return false;

}

int32_t decompiler::location_family ( const wchar_t* text, int32_t length, uint8_t& size ) {

	size = 0;

	for ( int32_t form = 0; form < 4; form++ ) {

		for ( int32_t i = 0; i < 8; i++ ) {

			const wchar_t* name = location_names [ form ] [ i ];
			int32_t k = 0;

			while ( k < length && name [ k ] && name [ k ] == text [ k ] )
				k++;

			if ( k == length && !name [ k ] ) {

				size = static_cast < uint8_t > ( 8 >> form );

				return i;

			}

		}

	}

	if ( length >= 2 && text [ 0 ] == L'r' && text [ 1 ] >= L'0' && text [ 1 ] <= L'9' ) {

		int32_t at = 1;
		int32_t number = 0;

		while ( at < length && text [ at ] >= L'0' && text [ at ] <= L'9' )
			number = number * 10 + ( text [ at++ ] - L'0' );

		if ( number < 8 || number > 15 )
			return -1;

		if ( at == length )
			size = 8;
		else if ( at + 1 == length && text [ at ] == L'd' )
			size = 4;
		else if ( at + 1 == length && text [ at ] == L'w' )
			size = 2;
		else if ( at + 1 == length && text [ at ] == L'b' )
			size = 1;
		else
			return -1;

		return number;

	}

	if ( length >= 4 && text [ 0 ] == L'x' && text [ 1 ] == L'm' && text [ 2 ] == L'm' ) {

		int32_t number = 0;

		for ( int32_t at = 3; at < length; at++ ) {

			if ( text [ at ] < L'0' || text [ at ] > L'9' )
				return -1;

			number = number * 10 + ( text [ at ] - L'0' );

		}

		if ( number > 15 )
			return -1;

		size = 16;

		return 16 + number;

	}

	return -1;

}

bool decompiler::read_location ( const wchar_t* text, int32_t length, c_location& out ) {

	out = c_location ( );

	if ( length <= 0 || length > 23 )
		return false;

	for ( int32_t i = 0; i < length; i++ )
		out.text [ i ] = text [ i ];

	out.text [ length ] = 0;
	out.given = true;

	if ( text [ 0 ] == L'^' ) {

		int32_t at = 1;
		int64_t value = 0;
		bool hex = at + 1 < length && text [ at ] == L'0' && ( text [ at + 1 ] == L'x' || text [ at + 1 ] == L'X' );

		if ( hex )
			at += 2;

		int32_t digits = 0;

		while ( at < length && text [ at ] != L'.' ) {

			wchar_t c = text [ at++ ];
			int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( hex && c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( hex && c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1 ) );

			if ( digit < 0 )
				return false;

			value = value * ( hex ? 16 : 10 ) + digit;
			digits++;

		}

		if ( !digits || value > 0x100000 )
			return false;

		out.stack = static_cast < int32_t > ( value );

		if ( at < length && text [ at ] == L'.' ) {

			int32_t size = 0;

			for ( at++; at < length; at++ ) {

				if ( text [ at ] < L'0' || text [ at ] > L'9' )
					return false;

				size = size * 10 + ( text [ at ] - L'0' );

			}

			out.size = static_cast < uint8_t > ( size > 255 ? 255 : size );

		}

		return true;

	}

	int32_t split = -1;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( text [ i ] == L':' )
			split = i;

	}

	if ( split > 0 ) {

		uint8_t high_size = 0;
		uint8_t low_size = 0;

		out.high = location_family ( text, split, high_size );
		out.family = location_family ( text + split + 1, length - split - 1, low_size );
		out.size = static_cast < uint8_t > ( high_size + low_size );

		return true;

	}

	out.family = location_family ( text, length, out.size );

	return true;

}

int32_t decompiler::stack_place ( const c_prototype& shape, int32_t index, bool long_mode ) {

	int32_t unit = long_mode ? 8 : 4;

	if ( index < 0 || index >= shape.count )
		return -1;

	const c_location& place = shape.places [ index ];

	if ( place.stack >= 0 )
		return place.stack;

	if ( place.given )
		return -1;

	int32_t offset = long_mode ? 0x20 : 0;

	for ( int32_t i = 0; i < index; i++ ) {

		const c_location& before = shape.places [ i ];

		if ( before.given && before.stack < 0 )
			continue;

		int32_t size = before.size ? before.size : ( shape.params [ i ].size ? shape.params [ i ].size : unit );
		int32_t span = ( size + unit - 1 ) / unit * unit;

		offset = before.stack >= 0 ? before.stack + span : offset + span;

	}

	return offset;

}

bool decompiler::parse_prototype ( const wchar_t* text, bool long_mode, c_prototype& out, base::writer& problem ) {

	if ( !has_locations ( text ) )
		return parse_plain ( text, long_mode, out, problem );

	base::list < wchar_t > clean;
	c_location head;
	c_location pieces [ 16 ];
	int32_t piece = -1;
	int32_t depth = 0;
	bool purges = false;

	for ( int32_t i = 0; text [ i ]; i++ ) {

		wchar_t c = text [ i ];

		if ( c == L'@' && text [ i + 1 ] == L'<' ) {

			int32_t end = i + 2;

			while ( text [ end ] && text [ end ] != L'>' )
				end++;

			if ( !text [ end ] ) {

				problem.add ( L"An argument location @<...> isn't closed." );

				return false;

			}

			c_location place;

			if ( !read_location ( text + i + 2, end - i - 2, place ) ) {

				problem.add ( L"Couldn't read the argument location @<...>." );

				return false;

			}

			if ( depth == 0 )
				head = place;
			else if ( depth == 1 && piece >= 0 && piece < 16 )
				pieces [ piece ] = place;

			i = end;

			continue;

		}

		if ( c == L'(' && ++depth == 1 && piece < 0 )
			piece = 0;
		else if ( c == L')' )
			depth--;
		else if ( c == L',' && depth == 1 )
			piece++;

		if ( c == L'_' && text [ i + 1 ] == L'_' && base::starts_with ( text + i, 11, L"__userpurge" ) )
			purges = true;

		clean.push ( c );

	}

	clean.push ( 0 );

	if ( !parse_plain ( clean.data ( ), long_mode, out, problem ) )
		return false;

	out.located = true;
	out.purges = purges;
	out.result_place = head;

	for ( int32_t k = 0; k < 16; k++ )
		out.places [ k ] = pieces [ k ];

	return true;

}

bool decompiler::parse_plain ( const wchar_t* text, bool long_mode, c_prototype& out, base::writer& problem ) {

	out = c_prototype ( );

	int32_t length = 0;
	int32_t open = -1;
	int32_t close = -1;

	while ( text [ length ] ) {

		if ( text [ length ] == L'(' && open < 0 )
			open = length;

		if ( text [ length ] == L')' )
			close = length;

		length++;

	}

	if ( open < 0 || close < open ) {

		problem.add ( L"A prototype needs a parameter list, like  int64_t name(int32_t count, char* text)" );

		return false;

	}

	token_list head;

	split ( text, open, head );

	while ( head.count && in_list ( head.text [ head.count - 1 ], calling_words ) )
		head.count--;

	int32_t type_end = head.count;

	if ( head.count >= 2 && identifier_char ( head.text [ head.count - 1 ] [ 0 ] ) && !is_type_word ( head.text [ head.count - 1 ] ) ) {

		type_end = head.count - 1;

		int32_t k = 0;

		for ( const wchar_t* at = head.text [ head.count - 1 ]; *at && k < 63; at++ )
			out.name [ k++ ] = *at;

		out.name [ k ] = 0;

	}

	if ( !parse_tokens ( head, 0, type_end, long_mode, out.result_type, out.result, 64 ) ) {

		problem.add ( L"Couldn't read the return type. Try int64_t, void, char* or a typedef like DWORD." );

		return false;

	}

	int32_t at = open + 1;

	while ( at < close ) {

		int32_t end = at;
		int32_t depth = 0;

		while ( end < close && ( text [ end ] != L',' || depth > 0 ) ) {

			if ( text [ end ] == L'(' )
				depth++;
			else if ( text [ end ] == L')' )
				depth--;

			end++;

		}

		token_list piece;

		split ( text + at, end - at, piece );

		if ( piece.count == 1 && same ( piece.text [ 0 ], L"..." ) )
			out.variadic = true;
		else if ( piece.count == 1 && same ( piece.text [ 0 ], L"void" ) && out.count == 0 && end >= close ) {

		} else if ( piece.count ) {

			if ( out.count >= 16 ) {

				problem.add ( L"Plumb handles up to 16 parameters." );

				return false;

			}

			int32_t type_stop = piece.count;
			int32_t slot = out.count;

			if ( piece.count >= 2 && identifier_char ( piece.text [ piece.count - 1 ] [ 0 ] ) && !is_type_word ( piece.text [ piece.count - 1 ] ) ) {

				type_stop = piece.count - 1;

				int32_t k = 0;

				for ( const wchar_t* word = piece.text [ piece.count - 1 ]; *word && k < 63; word++ )
					out.names [ slot ] [ k++ ] = *word;

				out.names [ slot ] [ k ] = 0;

			}

			if ( !parse_tokens ( piece, 0, type_stop, long_mode, out.params [ slot ], out.types [ slot ], 64 ) || out.params [ slot ].empty ) {

				problem.add ( L"Couldn't read parameter " ).number ( slot + 1 ).add ( L"." );

				return false;

			}

			out.count++;

		}

		at = end + 1;

	}

	return true;

}