#include "decompiler/winstructs/winstructs.h"
#include "base/strings/strings.h"

const decompiler::builtin_field* decompiler::builtin_field_at ( const wchar_t* owner, int64_t offset, int32_t& index ) {

	static const builtin_field fields [ ] = {

		{ L"_EXCEPTION_POINTERS", 0, 8, 1, L"ExceptionRecord", L"PEXCEPTION_RECORD", L"_EXCEPTION_RECORD" },
		{ L"_EXCEPTION_POINTERS", 8, 8, 1, L"ContextRecord", L"PCONTEXT", L"_CONTEXT" },
		{ L"_EXCEPTION_RECORD", 0, 4, 1, L"ExceptionCode", L"DWORD", nullptr },
		{ L"_EXCEPTION_RECORD", 4, 4, 1, L"ExceptionFlags", L"DWORD", nullptr },
		{ L"_EXCEPTION_RECORD", 8, 8, 1, L"ExceptionRecord", L"struct _EXCEPTION_RECORD *", L"_EXCEPTION_RECORD" },
		{ L"_EXCEPTION_RECORD", 16, 8, 1, L"ExceptionAddress", L"PVOID", nullptr },
		{ L"_EXCEPTION_RECORD", 24, 4, 1, L"NumberParameters", L"DWORD", nullptr },
		{ L"_EXCEPTION_RECORD", 32, 8, 15, L"ExceptionInformation", L"ULONG_PTR", nullptr },
		{ L"_UNICODE_STRING", 0, 2, 1, L"Length", L"USHORT", nullptr },
		{ L"_UNICODE_STRING", 2, 2, 1, L"MaximumLength", L"USHORT", nullptr },
		{ L"_UNICODE_STRING", 8, 8, 1, L"Buffer", L"PWSTR", nullptr },
		{ L"_LIST_ENTRY", 0, 8, 1, L"Flink", L"struct _LIST_ENTRY *", L"_LIST_ENTRY" },
		{ L"_LIST_ENTRY", 8, 8, 1, L"Blink", L"struct _LIST_ENTRY *", L"_LIST_ENTRY" }

	};

	if ( !owner )
		return nullptr;

	for ( const builtin_field& item : fields ) {

		if ( !base::same_text ( item.owner, owner ) || offset < item.offset || offset >= item.offset + static_cast < int64_t > ( item.size ) * item.count )
			continue;

		int64_t delta = offset - item.offset;

		if ( delta % item.size )
			return nullptr;

		index = static_cast < int32_t > ( delta / item.size );

		return &item;

	}

	return nullptr;

}

namespace {

	const decompiler::slot_field version_fields [ ] = {
		{ 0, 4, 1, L"dwOSVersionInfoSize" }, { 4, 4, 1, L"dwMajorVersion" }, { 8, 4, 1, L"dwMinorVersion" }, { 12, 4, 1, L"dwBuildNumber" },
		{ 16, 4, 1, L"dwPlatformId" }, { 20, 2, 128, L"szCSDVersion" }, { 276, 2, 1, L"wServicePackMajor" }, { 278, 2, 1, L"wServicePackMinor" },
		{ 280, 2, 1, L"wSuiteMask" }, { 282, 1, 1, L"wProductType" }, { 283, 1, 1, L"wReserved" },
	};

	const decompiler::slot_field system_fields [ ] = {
		{ 0, 4, 1, L"dwOemId" }, { 0, 2, 1, L"wProcessorArchitecture" }, { 2, 2, 1, L"wReserved" }, { 4, 4, 1, L"dwPageSize" },
		{ 8, 8, 1, L"lpMinimumApplicationAddress" }, { 16, 8, 1, L"lpMaximumApplicationAddress" }, { 24, 8, 1, L"dwActiveProcessorMask" },
		{ 32, 4, 1, L"dwNumberOfProcessors" }, { 36, 4, 1, L"dwProcessorType" }, { 40, 4, 1, L"dwAllocationGranularity" },
		{ 44, 2, 1, L"wProcessorLevel" }, { 46, 2, 1, L"wProcessorRevision" },
	};

	const decompiler::slot_field find_fields [ ] = {
		{ 0, 4, 1, L"dwFileAttributes" }, { 4, 8, 1, L"ftCreationTime" }, { 4, 4, 1, L"ftCreationTime.dwLowDateTime" }, { 8, 4, 1, L"ftCreationTime.dwHighDateTime" },
		{ 12, 8, 1, L"ftLastAccessTime" }, { 12, 4, 1, L"ftLastAccessTime.dwLowDateTime" }, { 16, 4, 1, L"ftLastAccessTime.dwHighDateTime" },
		{ 20, 8, 1, L"ftLastWriteTime" }, { 20, 4, 1, L"ftLastWriteTime.dwLowDateTime" }, { 24, 4, 1, L"ftLastWriteTime.dwHighDateTime" },
		{ 28, 4, 1, L"nFileSizeHigh" }, { 32, 4, 1, L"nFileSizeLow" }, { 36, 4, 1, L"dwReserved0" }, { 40, 4, 1, L"dwReserved1" },
		{ 44, 2, 260, L"cFileName" }, { 564, 2, 14, L"cAlternateFileName" },
	};

	const decompiler::slot_field context_fields [ ] = {
		{ 0, 8, 1, L"P1Home" }, { 8, 8, 1, L"P2Home" }, { 16, 8, 1, L"P3Home" }, { 24, 8, 1, L"P4Home" }, { 32, 8, 1, L"P5Home" }, { 40, 8, 1, L"P6Home" },
		{ 48, 4, 1, L"ContextFlags" }, { 52, 4, 1, L"MxCsr" }, { 56, 2, 1, L"SegCs" }, { 58, 2, 1, L"SegDs" }, { 60, 2, 1, L"SegEs" }, { 62, 2, 1, L"SegFs" },
		{ 64, 2, 1, L"SegGs" }, { 66, 2, 1, L"SegSs" }, { 68, 4, 1, L"EFlags" }, { 72, 8, 1, L"Dr0" }, { 80, 8, 1, L"Dr1" }, { 88, 8, 1, L"Dr2" },
		{ 96, 8, 1, L"Dr3" }, { 104, 8, 1, L"Dr6" }, { 112, 8, 1, L"Dr7" }, { 120, 8, 1, L"Rax" }, { 128, 8, 1, L"Rcx" }, { 136, 8, 1, L"Rdx" },
		{ 144, 8, 1, L"Rbx" }, { 152, 8, 1, L"Rsp" }, { 160, 8, 1, L"Rbp" }, { 168, 8, 1, L"Rsi" }, { 176, 8, 1, L"Rdi" }, { 184, 8, 1, L"R8" },
		{ 192, 8, 1, L"R9" }, { 200, 8, 1, L"R10" }, { 208, 8, 1, L"R11" }, { 216, 8, 1, L"R12" }, { 224, 8, 1, L"R13" }, { 232, 8, 1, L"R14" },
		{ 240, 8, 1, L"R15" }, { 248, 8, 1, L"Rip" }, { 1184, 8, 1, L"VectorControl" }, { 1192, 8, 1, L"DebugControl" }, { 1200, 8, 1, L"LastBranchToRip" },
		{ 1208, 8, 1, L"LastBranchFromRip" }, { 1216, 8, 1, L"LastExceptionToRip" }, { 1224, 8, 1, L"LastExceptionFromRip" },
	};

	const decompiler::slot_field rect_fields [ ] = {
		{ 0, 4, 1, L"left" }, { 4, 4, 1, L"top" }, { 8, 4, 1, L"right" }, { 12, 4, 1, L"bottom" },
	};

	const decompiler::slot_field startup_fields [ ] = {
		{ 0, 4, 1, L"cb" }, { 8, 8, 1, L"lpReserved" }, { 16, 8, 1, L"lpDesktop" }, { 24, 8, 1, L"lpTitle" }, { 32, 4, 1, L"dwX" }, { 36, 4, 1, L"dwY" },
		{ 40, 4, 1, L"dwXSize" }, { 44, 4, 1, L"dwYSize" }, { 48, 4, 1, L"dwXCountChars" }, { 52, 4, 1, L"dwYCountChars" }, { 56, 4, 1, L"dwFillAttribute" },
		{ 60, 4, 1, L"dwFlags" }, { 64, 2, 1, L"wShowWindow" }, { 66, 2, 1, L"cbReserved2" }, { 72, 8, 1, L"lpReserved2" }, { 80, 8, 1, L"hStdInput" },
		{ 88, 8, 1, L"hStdOutput" }, { 96, 8, 1, L"hStdError" },
	};

	const decompiler::slot_field process_fields [ ] = {
		{ 0, 8, 1, L"hProcess" }, { 8, 8, 1, L"hThread" }, { 16, 4, 1, L"dwProcessId" }, { 20, 4, 1, L"dwThreadId" },
	};

	const decompiler::slot_field handle_fields [ ] = {
		{ 0, 4, 1, L"dwFileAttributes" }, { 4, 8, 1, L"ftCreationTime" }, { 12, 8, 1, L"ftLastAccessTime" }, { 20, 8, 1, L"ftLastWriteTime" },
		{ 28, 4, 1, L"dwVolumeSerialNumber" }, { 32, 4, 1, L"nFileSizeHigh" }, { 36, 4, 1, L"nFileSizeLow" }, { 40, 4, 1, L"nNumberOfLinks" },
		{ 44, 4, 1, L"nFileIndexHigh" }, { 48, 4, 1, L"nFileIndexLow" },
	};

	template < size_t n >
	constexpr int32_t field_count ( const decompiler::slot_field ( & ) [ n ] ) {

		return static_cast < int32_t > ( n );

	}

	const decompiler::slot_struct slot_structs [ ] = {
		{ L"struct _OSVERSIONINFOEXW", 284, version_fields, field_count ( version_fields ) },
		{ L"struct _SYSTEM_INFO", 48, system_fields, field_count ( system_fields ) },
		{ L"struct _WIN32_FIND_DATAW", 592, find_fields, field_count ( find_fields ) },
		{ L"struct _CONTEXT", 1232, context_fields, field_count ( context_fields ) },
		{ L"struct tagRECT", 16, rect_fields, field_count ( rect_fields ) },
		{ L"struct _STARTUPINFOW", 104, startup_fields, field_count ( startup_fields ) },
		{ L"struct _PROCESS_INFORMATION", 24, process_fields, field_count ( process_fields ) },
		{ L"struct _BY_HANDLE_FILE_INFORMATION", 52, handle_fields, field_count ( handle_fields ) },
	};

}

int32_t decompiler::slot_struct_for ( const wchar_t* pointer_type ) {

	static const wchar_t* const names [ ] = {
		L"LPOSVERSIONINFOEXW", L"POSVERSIONINFOEXW", L"PRTL_OSVERSIONINFOEXW", L"LPSYSTEM_INFO", L"LPWIN32_FIND_DATAW", L"PWIN32_FIND_DATAW",
		L"PCONTEXT", L"LPCONTEXT", L"LPRECT", L"LPSTARTUPINFOW", L"LPPROCESS_INFORMATION", L"LPBY_HANDLE_FILE_INFORMATION",
	};

	static const int32_t kinds [ ] = { 0, 0, 0, 1, 2, 2, 3, 3, 4, 5, 6, 7 };

	if ( !pointer_type )
		return -1;

	for ( size_t i = 0; i < sizeof ( kinds ) / sizeof ( kinds [ 0 ] ); i++ ) {

		if ( base::same_text ( names [ i ], pointer_type ) )
			return kinds [ i ];

	}

	return -1;

}

const decompiler::slot_struct* decompiler::slot_struct_at ( int32_t kind ) {

	if ( kind < 0 || kind >= static_cast < int32_t > ( sizeof ( slot_structs ) / sizeof ( slot_structs [ 0 ] ) ) )
		return nullptr;

	return &slot_structs [ kind ];

}

const decompiler::slot_field* decompiler::slot_field_at ( int32_t kind, int64_t offset, int32_t size, int32_t& index ) {

	const slot_struct* shape = slot_struct_at ( kind );

	if ( !shape )
		return nullptr;

	for ( int32_t i = 0; i < shape->field_count; i++ ) {

		const slot_field& item = shape->fields [ i ];

		if ( offset < item.offset || offset >= item.offset + static_cast < int64_t > ( item.size ) * item.count || ( size && item.size != size ) )
			continue;

		int64_t delta = offset - item.offset;

		if ( delta % item.size )
			continue;

		index = static_cast < int32_t > ( delta / item.size );

		return &item;

	}

	return nullptr;

}
