#include "decompiler/apis/apis.h"
#include "decompiler/prototypes/prototypes.h"
#include "decompiler/typebank/bank/bank.h"
#include "base/strings/strings.h"

const wchar_t* decompiler::api_prototype ( const wchar_t* name ) {

	if ( !name || !name [ 0 ] )
		return nullptr;

	for ( const wchar_t* at = name; *at; at++ ) {

		if ( *at == L'!' )
			name = at + 1;

	}

	static const wchar_t* const prefixes [ ] = { L"__imp_", L"_imp_", L"imp_", L"j_" };

	for ( const wchar_t* prefix : prefixes ) {

		int32_t k = 0;

		while ( prefix [ k ] && prefix [ k ] == name [ k ] )
			k++;

		if ( !prefix [ k ] ) {

			name += k;

			break;

		}

	}

	int32_t length = 0;

	while ( name [ length ] && name [ length ] != L'@' && !( name [ length ] == L'$' && name [ length + 1 ] >= L'A' && name [ length + 1 ] <= L'Z' ) )
		length++;

	if ( !length )
		return nullptr;

	return bank_prototype_of ( name, length );

}

const wchar_t* decompiler::buffer_element ( const wchar_t* type, int32_t& step ) {

	step = 0;

	if ( !type || !type [ 0 ] )
		return nullptr;

	static const wchar_t* const wide [ ] = { L"LPWSTR", L"PWSTR", L"LPWCH", L"PWCH", L"LPOLESTR" };
	static const wchar_t* const narrow [ ] = { L"LPSTR", L"PSTR", L"LPCH", L"PCH" };

	for ( const wchar_t* name : wide ) {

		if ( base::same_text ( type, name ) ) {

			step = 2;

			return L"WCHAR";

		}

	}

	for ( const wchar_t* name : narrow ) {

		if ( base::same_text ( type, name ) ) {

			step = 1;

			return L"CHAR";

		}

	}

	if ( base::same_text ( type, L"wchar_t *" ) ) {

		step = 2;

		return L"wchar_t";

	}

	if ( base::same_text ( type, L"char *" ) ) {

		step = 1;

		return L"char";

	}

	return nullptr;

}

const decompiler::known_entry* decompiler::known_function ( const wchar_t* function ) {

	if ( !function )
		return nullptr;

	static const known_entry table [ ] = {

		{ L"StartAddress", { L"lpThreadParameter", nullptr, nullptr, nullptr }, { nullptr, nullptr, nullptr, nullptr } },
		{ L"ThreadProc", { L"lpParameter", nullptr, nullptr, nullptr }, { L"LPVOID", nullptr, nullptr, nullptr } },
		{ L"WndProc", { L"hWnd", L"Msg", L"wParam", L"lParam" }, { L"HWND", L"UINT", L"WPARAM", L"LPARAM" } },
		{ L"DialogFunc", { L"hWnd", L"Msg", L"wParam", L"lParam" }, { L"HWND", L"UINT", L"WPARAM", L"LPARAM" } },
		{ L"TopLevelExceptionFilter", { L"ExceptionInfo", nullptr, nullptr, nullptr }, { L"struct _EXCEPTION_POINTERS *", nullptr, nullptr, nullptr } },
		{ L"Handler", { L"ExceptionInfo", nullptr, nullptr, nullptr }, { L"struct _EXCEPTION_POINTERS *", nullptr, nullptr, nullptr } },
		{ L"HandlerRoutine", { L"CtrlType", nullptr, nullptr, nullptr }, { L"DWORD", nullptr, nullptr, nullptr } },
		{ L"UserMathErrorFunction", { nullptr, nullptr, nullptr, nullptr }, { L"struct _exception *", nullptr, nullptr, nullptr } },
		{ L"DllEntryPoint", { L"hinstDLL", L"fdwReason", L"lpReserved", nullptr }, { L"HINSTANCE", L"DWORD", L"LPVOID", nullptr } },
		{ L"DllMain", { L"hinstDLL", L"fdwReason", L"lpReserved", nullptr }, { L"HINSTANCE", L"DWORD", L"LPVOID", nullptr } },
		{ L"WinMain", { L"hInstance", L"hPrevInstance", L"lpCmdLine", L"nShowCmd" }, { L"HINSTANCE", L"HINSTANCE", L"LPSTR", L"int" } },
		{ L"wWinMain", { L"hInstance", L"hPrevInstance", L"lpCmdLine", L"nShowCmd" }, { L"HINSTANCE", L"HINSTANCE", L"LPWSTR", L"int" } },
		{ L"main", { L"argc", L"argv", L"envp", nullptr }, { L"int", L"const char **", L"const char **", nullptr } },
		{ L"wmain", { L"argc", L"argv", L"envp", nullptr }, { L"int", L"const wchar_t **", L"const wchar_t **", nullptr } },
		{ L"TlsCallback_0", { L"DllHandle", L"Reason", L"Reserved", nullptr }, { L"PVOID", L"DWORD", L"PVOID", nullptr } },
		{ L"TlsCallback_1", { L"DllHandle", L"Reason", L"Reserved", nullptr }, { L"PVOID", L"DWORD", L"PVOID", nullptr } },
		{ L"TlsCallback_2", { L"DllHandle", L"Reason", L"Reserved", nullptr }, { L"PVOID", L"DWORD", L"PVOID", nullptr } }

	};

	for ( const known_entry& item : table ) {

		if ( base::same_text ( item.name, function ) )
			return &item;

	}

	return nullptr;

}

const wchar_t* decompiler::known_parameter ( const wchar_t* function, int32_t position ) {

	const known_entry* item = known_function ( function );

	return item && position >= 0 && position < 4 ? item->params [ position ] : nullptr;

}

const wchar_t* decompiler::known_parameter_type ( const wchar_t* function, int32_t position ) {

	const known_entry* item = known_function ( function );

	return item && position >= 0 && position < 4 ? item->types [ position ] : nullptr;

}

int32_t decompiler::import_arguments ( const wchar_t* name ) {

	const wchar_t* prototype = api_prototype ( name );

	if ( !prototype )
		return -1;

	const wchar_t* at = prototype;

	while ( *at && *at != L'(' )
		at++;

	if ( !*at )
		return -1;

	at++;

	int32_t count = 0;
	int32_t depth = 0;
	const wchar_t* piece = at;

	for ( ; *at; at++ ) {

		wchar_t c = *at;

		if ( c == L'(' )
			depth++;
		else if ( c == L')' && depth > 0 )
			depth--;
		else if ( ( c == L',' || c == L')' ) && depth == 0 ) {

			int32_t from = 0;
			int32_t to = static_cast < int32_t > ( at - piece );

			while ( from < to && piece [ from ] == L' ' )
				from++;

			while ( to > from && piece [ to - 1 ] == L' ' )
				to--;

			bool dots = to - from == 3 && piece [ from ] == L'.';
			bool lone_void = to - from == 4 && piece [ from ] == L'v' && piece [ from + 1 ] == L'o' && piece [ from + 2 ] == L'i' && piece [ from + 3 ] == L'd';

			if ( to > from && !dots && !lone_void )
				count++;

			piece = at + 1;

			if ( c == L')' )
				break;

		}

	}

	return count;

}