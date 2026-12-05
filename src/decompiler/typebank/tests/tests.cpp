#ifdef PLUMB_HARNESS

#include "decompiler/typebank/tests/tests.h"
#include "decompiler/typebank/bank/bank.h"
#include "decompiler/apis/apis.h"
#include "decompiler/winstructs/winstructs.h"
#include "base/strings/strings.h"
#include "base/clock/clock.h"

void decompiler::bank_verify ( gauge::test_tally& tally, bool ok, const wchar_t* what ) {

	if ( ok ) {

		tally.passed++;

		return;

	}

	tally.failed++;
	tally.notes.add ( L"typebank fail " ).add ( what ).add ( L"\n" );

}

void decompiler::test_bank_windows ( gauge::test_tally& tally ) {

	double started = base::seconds ( );
	bool loaded = use_library ( typelib::target_kind::WINDOWS_X64 );
	double took = ( base::seconds ( ) - started ) * 1000.0;

	bank_verify ( tally, loaded, L"windows-x64 library loads" );

	if ( !loaded )
		return;

	const type_bank* bank = active_bank ( );

	tally.notes.add ( L"typebank windows-x64: loaded in " ).fixed ( took, 1 ).add ( L" ms, " ).number ( bank->chars.count ( ) ).add ( L" chars, " ).number ( bank->prototypes.count ( ) ).add ( L" prototypes, " ).number ( bank->shape_fields.count ( ) ).add ( L" shape fields, " ).number ( bank->members.count ( ) ).add ( L" members, " ).number ( bank->db.types.count ( ) ).add ( L" types\n" );

	const wchar_t* create = api_prototype ( L"CreateFileW" );

	bank_verify ( tally, create && base::same_text ( create, L"HANDLE __stdcall CreateFileW(LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile)" ), L"CreateFileW prototype" );
	bank_verify ( tally, api_prototype ( L"__imp_VirtualAlloc" ) && api_prototype ( L"kernel32!CloseHandle" ) && api_prototype ( L"_MessageBoxW@16" ) == nullptr, L"name prefixes and decorations" );
	bank_verify ( tally, api_prototype ( L"MessageBoxW@16" ) != nullptr, L"stdcall suffix" );
	bank_verify ( tally, import_arguments ( L"CreateFileW" ) == 7 && import_arguments ( L"GetLastError" ) == 0, L"argument counts" );
	bank_verify ( tally, api_prototype ( L"NtQueryInformationProcess" ) && api_prototype ( L"CryptAcquireContextW" ) && api_prototype ( L"InternetOpenW" ) && api_prototype ( L"MiniDumpWriteDump" ), L"beyond windows.h" );
	bank_verify ( tally, api_prototype ( L"printf" ) && api_prototype ( L"memcpy" ) && api_prototype ( L"_beginthreadex" ), L"CRT functions" );

	const wchar_t* printf_text = api_prototype ( L"printf" );

	bank_verify ( tally, printf_text && base::text_length ( printf_text ) > 5 && printf_text [ base::text_length ( printf_text ) - 4 ] == L'.' , L"variadic prototypes" );

	int32_t kind = slot_struct_for ( L"LPSTARTUPINFOW" );
	const slot_struct* startup = slot_struct_at ( kind );
	int32_t index = -1;
	const slot_field* error = slot_field_at ( kind, 96, 8, index );

	bank_verify ( tally, startup && startup->size == 104 && base::same_text ( startup->type, L"struct _STARTUPINFOW" ), L"STARTUPINFOW shape" );
	bank_verify ( tally, error && base::same_text ( error->name, L"hStdError" ), L"STARTUPINFOW field by offset" );

	int32_t find = slot_struct_for ( L"LPWIN32_FIND_DATAW" );
	const slot_field* low = slot_field_at ( find, 8, 4, index );
	const slot_field* name = slot_field_at ( find, 44 + 10, 2, index );

	bank_verify ( tally, low && base::same_text ( low->name, L"ftCreationTime.dwHighDateTime" ), L"nested FILETIME member" );
	bank_verify ( tally, name && base::same_text ( name->name, L"cFileName" ) && index == 5, L"array element index" );

	int32_t context = slot_struct_for ( L"PCONTEXT" );
	const slot_field* rip = slot_field_at ( context, 248, 8, index );

	bank_verify ( tally, slot_struct_at ( context ) && slot_struct_at ( context )->size == 1232 && rip && base::same_text ( rip->name, L"Rip" ), L"CONTEXT shape" );

	int32_t system = slot_struct_for ( L"LPSYSTEM_INFO" );
	const slot_field* architecture = slot_field_at ( system, 0, 2, index );

	bank_verify ( tally, architecture && base::same_text ( architecture->name, L"wProcessorArchitecture" ), L"anonymous union members" );

	const builtin_field* record = builtin_field_at ( L"_EXCEPTION_POINTERS", 8, index );

	bank_verify ( tally, record && base::same_text ( record->name, L"ContextRecord" ) && base::same_text ( record->type, L"PCONTEXT" ) && record->pointee && base::same_text ( record->pointee, L"_CONTEXT" ), L"pointer member with pointee" );

	const builtin_field* information = builtin_field_at ( L"_EXCEPTION_RECORD", 32 + 16, index );

	bank_verify ( tally, information && base::same_text ( information->name, L"ExceptionInformation" ) && index == 2, L"array member" );
	bank_verify ( tally, builtin_field_at ( L"_UNICODE_STRING", 8, index ) && builtin_field_at ( L"_LIST_ENTRY", 8, index ), L"UNICODE_STRING and LIST_ENTRY" );
	bank_verify ( tally, slot_struct_for ( L"LPNOT_A_TYPE" ) < 0 && builtin_field_at ( L"_NOPE", 0, index ) == nullptr, L"unknown types" );

}

void decompiler::test_bank_linux ( gauge::test_tally& tally ) {

	bool loaded = use_library ( typelib::target_kind::LINUX_X64 );

	bank_verify ( tally, loaded, L"linux-x64 library loads" );

	if ( !loaded )
		return;

	bank_verify ( tally, api_prototype ( L"open" ) && api_prototype ( L"mmap" ) && api_prototype ( L"pthread_create" ) && api_prototype ( L"epoll_wait" ) && api_prototype ( L"dlsym" ), L"glibc functions" );
	bank_verify ( tally, api_prototype ( L"CreateFileW" ) == nullptr, L"no Windows names on Linux" );

	const wchar_t* read_text = api_prototype ( L"read" );

	bank_verify ( tally, read_text && base::text_length ( read_text ) > 10 && import_arguments ( L"read" ) == 3, L"read prototype" );
	bank_verify ( tally, slot_struct_at ( slot_struct_for ( L"struct stat *" ) ) != nullptr, L"struct stat shape" );

	int32_t index = -1;

	bank_verify ( tally, builtin_field_at ( L"sockaddr_in", 4, index ) != nullptr, L"sockaddr_in members" );

}

void decompiler::test_bank_cross ( gauge::test_tally& tally ) {

	const bank_cross_case cases [ 3 ] = {
		{ typelib::target_kind::LINUX_ARM64, L"linux-arm64", 48 },
		{ typelib::target_kind::LINUX_ARMHF, L"linux-armhf", 44 },
		{ typelib::target_kind::LINUX_RISCV64, L"linux-riscv64", 48 },
	};

	for ( const bank_cross_case& item : cases ) {

		bool loaded = use_library ( item.kind );
		int32_t index = -1;

		bank_verify ( tally, loaded, item.label );

		if ( !loaded )
			continue;

		const builtin_field* mode = builtin_field_at ( L"stat", 16, index );
		const builtin_field* size = builtin_field_at ( L"stat", item.size_offset, index );

		bank_verify ( tally, mode && base::same_text ( mode->name, L"st_mode" ), item.label );
		bank_verify ( tally, size && base::same_text ( size->name, L"st_size" ), item.label );
		bank_verify ( tally, api_prototype ( L"pthread_create" ) && api_prototype ( L"getaddrinfo" ) && import_arguments ( L"read" ) == 3, item.label );

	}

	bool android = use_library ( typelib::target_kind::ANDROID_ARM64 );

	bank_verify ( tally, android && api_prototype ( L"__system_property_get" ) && api_prototype ( L"pthread_create" ), L"android-arm64 bionic functions" );

	use_library ( typelib::target_kind::LINUX_X64 );

	bank_verify ( tally, api_prototype ( L"__system_property_get" ) == nullptr, L"no bionic names on glibc" );

	int32_t index = -1;
	const builtin_field* nlink = builtin_field_at ( L"stat", 16, index );

	bank_verify ( tally, nlink && base::same_text ( nlink->name, L"st_nlink" ), L"x64 stat keeps st_nlink at 16" );

}

void decompiler::test_bank_coverage ( gauge::test_tally& tally ) {

	const wchar_t* const names [ ] = {
		L"CreateFileA", L"ReadFile", L"WriteFile", L"DeviceIoControl", L"VirtualAllocEx", L"VirtualProtect", L"WriteProcessMemory", L"CreateRemoteThread",
		L"OpenProcess", L"CreateToolhelp32Snapshot", L"Process32NextW", L"LoadLibraryW", L"GetProcAddress", L"GetModuleHandleW", L"RegOpenKeyExW", L"RegSetValueExW",
		L"CreateServiceW", L"StartServiceCtrlDispatcherW", L"WSAStartup", L"connect", L"getaddrinfo", L"HttpSendRequestW", L"CryptEncrypt", L"BCryptOpenAlgorithmProvider",
		L"ShellExecuteW", L"SHGetFolderPathW", L"CreateProcessW", L"WaitForSingleObject", L"Sleep", L"GetTickCount64", L"QueryPerformanceCounter", L"IsDebuggerPresent",
		L"CheckRemoteDebuggerPresent", L"OutputDebugStringW", L"SetUnhandledExceptionFilter", L"RtlCaptureContext", L"HeapAlloc", L"MultiByteToWideChar", L"lstrcmpiW", L"wsprintfW",
	};

	if ( !use_library ( typelib::target_kind::WINDOWS_X64 ) )
		return;

	int32_t missing = 0;

	for ( const wchar_t* name : names ) {

		if ( api_prototype ( name ) )
			continue;

		missing++;
		tally.notes.add ( L"typebank missing " ).add ( name ).add ( L"\n" );

	}

	bank_verify ( tally, missing == 0, L"common Windows APIs all known" );

	use_library ( typelib::target_kind::WINDOWS_X86 );
	bank_verify ( tally, api_prototype ( L"CreateFileW" ) != nullptr && slot_struct_at ( slot_struct_for ( L"PCONTEXT" ) ) && slot_struct_at ( slot_struct_for ( L"PCONTEXT" ) )->size == 716, L"windows-x86 layouts" );

}

int32_t decompiler::bank_self_test ( wchar_t* report, int32_t room ) {

	gauge::test_tally tally;

	test_bank_windows ( tally );
	test_bank_linux ( tally );
	test_bank_cross ( tally );
	test_bank_coverage ( tally );
	drop_library ( );

	base::writer line;

	line.add ( tally.notes.text ( ) ).add ( L"typebank: " ).number ( tally.passed ).add ( L" passed, " ).number ( tally.failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return tally.failed;

}

#endif