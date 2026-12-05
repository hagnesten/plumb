#ifdef PLUMB_HARNESS

#include "host/typelibs/typelibs.h"
#include "host/headless/capture.h"
#include "typelib/build/build.h"
#include "typelib/sdk/sdk.h"
#include "typelib/serialize/serialize.h"
#include "decompiler/typebank/bank/bank.h"
#include "decompiler/apis/apis.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const char host::windows_library_source [ ] =
	"#define _CRT_RAND_S 1\n"
	"#define COBJMACROS 1\n"
	"#include <winsock2.h>\n"
	"#include <ws2tcpip.h>\n"
	"#include <windows.h>\n"
	"#include <winternl.h>\n"
	"#include <sddl.h>\n"
	"#include <userenv.h>\n"
	"#include <dwmapi.h>\n"
	"#include <evntprov.h>\n"
	"#include <shlwapi.h>\n"
	"#include <pathcch.h>\n"
	"#include <wtsapi32.h>\n"
	"#include <dxgi.h>\n"
	"#include <d3d11.h>\n"
	"#include <float.h>\n"
	"#include <sys/types.h>\n"
	"#include <sys/stat.h>\n"
	"#include <tlhelp32.h>\n"
	"#include <psapi.h>\n"
	"#include <shellapi.h>\n"
	"#include <shlobj.h>\n"
	"#include <wincrypt.h>\n"
	"#include <bcrypt.h>\n"
	"#include <wininet.h>\n"
	"#include <winsvc.h>\n"
	"#include <dbghelp.h>\n"
	"#include <stdio.h>\n"
	"#include <stdlib.h>\n"
	"#include <string.h>\n"
	"#include <wchar.h>\n"
	"#include <math.h>\n"
	"#include <time.h>\n"
	"#include <process.h>\n"
	"#include <io.h>\n"
	"#include <signal.h>\n"
	"#include <setjmp.h>\n"
	"#include <ctype.h>\n"
	"#include <locale.h>\n"
	"#include <fcntl.h>\n"
	"#include <errno.h>\n"
	"__declspec(noreturn) void __cdecl terminate(void);\n"
	"__declspec(noreturn) void __cdecl unexpected(void);\n"
	"FILE * __cdecl __iob_func(void);\n"
	"__declspec(noreturn) void __stdcall _CxxThrowException(void *pExceptionObject, void *pThrowInfo);\n"
	"__declspec(noreturn) void __cdecl __std_terminate(void);\n"
	"void ** __cdecl __current_exception(void);\n"
	"void ** __cdecl __current_exception_context(void);\n"
	"int __cdecl __uncaught_exceptions(void);\n"
	"void __cdecl __std_exception_copy(const void *From, void *To);\n"
	"void __cdecl __std_exception_destroy(void *Data);\n"
	"__declspec(noreturn) void __cdecl __report_rangecheckfailure(void);\n"
	"void __cdecl _RTC_CheckStackVars(void *Frame, void *Descriptor);\n"
	"int __cdecl _set_new_mode(int NewMode);\n"
	"__declspec(noreturn) void __cdecl _Xbad_alloc(void);\n"
	"__declspec(noreturn) void __cdecl _Xbad_function_call(void);\n"
	"__declspec(noreturn) void __cdecl _Xlength_error(const char *Message);\n"
	"__declspec(noreturn) void __cdecl _Xout_of_range(const char *Message);\n"
	"typedef enum DWRITE_FACTORY_TYPE { DWRITE_FACTORY_TYPE_SHARED, DWRITE_FACTORY_TYPE_ISOLATED } DWRITE_FACTORY_TYPE;\n"
	"HRESULT __stdcall DWriteCreateFactory(DWRITE_FACTORY_TYPE factoryType, REFIID iid, IUnknown **factory);\n"
	"HRESULT __stdcall DCompositionCreateDevice(IDXGIDevice *dxgiDevice, REFIID iid, void **dcompositionDevice);\n"
	"NTSTATUS __stdcall NtAllocateVirtualMemory(HANDLE ProcessHandle, PVOID *BaseAddress, ULONG_PTR ZeroBits, PSIZE_T RegionSize, ULONG AllocationType, ULONG Protect);\n"
	"NTSTATUS __stdcall NtFreeVirtualMemory(HANDLE ProcessHandle, PVOID *BaseAddress, PSIZE_T RegionSize, ULONG FreeType);\n"
	"NTSTATUS __stdcall NtProtectVirtualMemory(HANDLE ProcessHandle, PVOID *BaseAddress, PSIZE_T RegionSize, ULONG NewProtect, PULONG OldProtect);\n"
	"NTSTATUS __stdcall NtQueryVirtualMemory(HANDLE ProcessHandle, PVOID BaseAddress, ULONG MemoryInformationClass, PVOID MemoryInformation, SIZE_T MemoryInformationLength, PSIZE_T ReturnLength);\n"
	"NTSTATUS __stdcall NtReadVirtualMemory(HANDLE ProcessHandle, PVOID BaseAddress, PVOID Buffer, SIZE_T BufferSize, PSIZE_T NumberOfBytesRead);\n"
	"NTSTATUS __stdcall NtWriteVirtualMemory(HANDLE ProcessHandle, PVOID BaseAddress, PVOID Buffer, SIZE_T BufferSize, PSIZE_T NumberOfBytesWritten);\n"
	"NTSTATUS __stdcall NtOpenProcess(PHANDLE ProcessHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, CLIENT_ID *ClientId);\n"
	"NTSTATUS __stdcall NtTerminateProcess(HANDLE ProcessHandle, NTSTATUS ExitStatus);\n"
	"NTSTATUS __stdcall NtCreateSection(PHANDLE SectionHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, PLARGE_INTEGER MaximumSize, ULONG SectionPageProtection, ULONG AllocationAttributes, HANDLE FileHandle);\n"
	"NTSTATUS __stdcall NtMapViewOfSection(HANDLE SectionHandle, HANDLE ProcessHandle, PVOID *BaseAddress, ULONG_PTR ZeroBits, SIZE_T CommitSize, PLARGE_INTEGER SectionOffset, PSIZE_T ViewSize, ULONG InheritDisposition, ULONG AllocationType, ULONG Win32Protect);\n"
	"NTSTATUS __stdcall NtUnmapViewOfSection(HANDLE ProcessHandle, PVOID BaseAddress);\n"
	"NTSTATUS __stdcall NtCreateThreadEx(PHANDLE ThreadHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, HANDLE ProcessHandle, PVOID StartRoutine, PVOID Argument, ULONG CreateFlags, SIZE_T ZeroBits, SIZE_T StackSize, SIZE_T MaximumStackSize, PVOID AttributeList);\n"
	"NTSTATUS __stdcall NtDelayExecution(BOOLEAN Alertable, PLARGE_INTEGER DelayInterval);\n"
	"NTSTATUS __stdcall NtReadFile(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext, PIO_STATUS_BLOCK IoStatusBlock, PVOID Buffer, ULONG Length, PLARGE_INTEGER ByteOffset, PULONG Key);\n"
	"NTSTATUS __stdcall NtWriteFile(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext, PIO_STATUS_BLOCK IoStatusBlock, PVOID Buffer, ULONG Length, PLARGE_INTEGER ByteOffset, PULONG Key);\n"
	"NTSTATUS __stdcall LdrLoadDll(PWSTR SearchPath, PULONG DllCharacteristics, PUNICODE_STRING DllName, PVOID *BaseAddress);\n"
	"NTSTATUS __stdcall LdrGetProcedureAddress(PVOID BaseAddress, PANSI_STRING Name, ULONG Ordinal, PVOID *ProcedureAddress);\n"
	"PVOID __stdcall RtlAllocateHeap(PVOID HeapHandle, ULONG Flags, SIZE_T Size);\n"
	"BOOLEAN __stdcall RtlFreeHeap(PVOID HeapHandle, ULONG Flags, PVOID BaseAddress);\n"
	"NTSTATUS __stdcall RtlGetVersion(PRTL_OSVERSIONINFOW lpVersionInformation);\n"
	"NTSTATUS __stdcall RtlVerifyVersionInfo(PRTL_OSVERSIONINFOEXW VersionInfo, ULONG TypeMask, ULONGLONG ConditionMask);\n"
	"HINTERNET __stdcall WinHttpOpen(LPCWSTR pszAgentW, DWORD dwAccessType, LPCWSTR pszProxyW, LPCWSTR pszProxyBypassW, DWORD dwFlags);\n"
	"BOOL __stdcall WinHttpCloseHandle(HINTERNET hInternet);\n"
	"HINTERNET __stdcall WinHttpConnect(HINTERNET hSession, LPCWSTR pswzServerName, INTERNET_PORT nServerPort, DWORD dwReserved);\n"
	"HINTERNET __stdcall WinHttpOpenRequest(HINTERNET hConnect, LPCWSTR pwszVerb, LPCWSTR pwszObjectName, LPCWSTR pwszVersion, LPCWSTR pwszReferrer, LPCWSTR *ppwszAcceptTypes, DWORD dwFlags);\n"
	"BOOL __stdcall WinHttpSendRequest(HINTERNET hRequest, LPCWSTR lpszHeaders, DWORD dwHeadersLength, LPVOID lpOptional, DWORD dwOptionalLength, DWORD dwTotalLength, DWORD_PTR dwContext);\n"
	"BOOL __stdcall WinHttpReceiveResponse(HINTERNET hRequest, LPVOID lpReserved);\n"
	"BOOL __stdcall WinHttpQueryDataAvailable(HINTERNET hRequest, LPDWORD lpdwNumberOfBytesAvailable);\n"
	"BOOL __stdcall WinHttpReadData(HINTERNET hRequest, LPVOID lpBuffer, DWORD dwNumberOfBytesToRead, LPDWORD lpdwNumberOfBytesRead);\n"
	"BOOL __stdcall WinHttpQueryHeaders(HINTERNET hRequest, DWORD dwInfoLevel, LPCWSTR pwszName, LPVOID lpBuffer, LPDWORD lpdwBufferLength, LPDWORD lpdwIndex);\n"
	"BOOL __stdcall WinHttpSetOption(HINTERNET hInternet, DWORD dwOption, LPVOID lpBuffer, DWORD dwBufferLength);\n"
	"int __cdecl _wstat(const wchar_t *FileName, struct _stat *Stat);\n"
	"#undef RtlZeroMemory\n"
	"void __stdcall RtlZeroMemory(void *Destination, SIZE_T Length);\n";

const char host::linux_library_source [ ] =
	"#define _GNU_SOURCE 1\n"
	"#include <stdio.h>\n"
	"#include <stdlib.h>\n"
	"#include <string.h>\n"
	"#include <strings.h>\n"
	"#include <unistd.h>\n"
	"#include <fcntl.h>\n"
	"#include <errno.h>\n"
	"#include <ctype.h>\n"
	"#include <wchar.h>\n"
	"#include <locale.h>\n"
	"#include <time.h>\n"
	"#include <math.h>\n"
	"#include <setjmp.h>\n"
	"#include <signal.h>\n"
	"#include <dlfcn.h>\n"
	"#include <dirent.h>\n"
	"#include <getopt.h>\n"
	"#include <sched.h>\n"
	"#include <pthread.h>\n"
	"#include <semaphore.h>\n"
	"#include <termios.h>\n"
	"#include <poll.h>\n"
	"#include <netdb.h>\n"
	"#include <sys/types.h>\n"
	"#include <sys/stat.h>\n"
	"#include <sys/mman.h>\n"
	"#include <sys/socket.h>\n"
	"#include <sys/select.h>\n"
	"#include <sys/epoll.h>\n"
	"#include <sys/time.h>\n"
	"#include <sys/wait.h>\n"
	"#include <sys/ioctl.h>\n"
	"#include <sys/uio.h>\n"
	"#include <sys/resource.h>\n"
	"#include <sys/utsname.h>\n"
	"#include <sys/ptrace.h>\n"
	"#include <sys/syscall.h>\n"
	"#include <netinet/in.h>\n"
	"#include <netinet/tcp.h>\n"
	"#include <arpa/inet.h>\n"
	"#include <elf.h>\n"
	"#include <link.h>\n"
	"#include <linux/types.h>\n"
	"#include <linux/limits.h>\n"
	"#include <linux/futex.h>\n"
	"#include <linux/sched.h>\n"
	"#include <assert.h>\n"
	"#include <sys/prctl.h>\n"
	"#include <stdarg.h>\n"
	"int __libc_start_main(int (*main)(int, char **, char **), int argc, char **argv, void (*init)(void), void (*fini)(void), void (*rtld_fini)(void), void *stack_end);\n"
	"void __stack_chk_fail(void);\n"
	"int __cxa_atexit(void (*func)(void *), void *arg, void *dso_handle);\n"
	"void __cxa_finalize(void *dso_handle);\n"
	"void *__memcpy_chk(void *dest, const void *src, size_t len, size_t destlen);\n"
	"void *__memmove_chk(void *dest, const void *src, size_t len, size_t destlen);\n"
	"void *__memset_chk(void *dest, int c, size_t len, size_t destlen);\n"
	"char *__strcpy_chk(char *dest, const char *src, size_t destlen);\n"
	"char *__strncpy_chk(char *dest, const char *src, size_t len, size_t destlen);\n"
	"char *__strcat_chk(char *dest, const char *src, size_t destlen);\n"
	"int __printf_chk(int flag, const char *format, ...);\n"
	"int __fprintf_chk(FILE *stream, int flag, const char *format, ...);\n"
	"int __sprintf_chk(char *str, int flag, size_t slen, const char *format, ...);\n"
	"int __snprintf_chk(char *str, size_t maxlen, int flag, size_t slen, const char *format, ...);\n"
	"int __vfprintf_chk(FILE *stream, int flag, const char *format, va_list ap);\n";

const char host::android_library_source [ ] =
	"#include <stdio.h>\n"
	"#include <stdlib.h>\n"
	"#include <string.h>\n"
	"#include <strings.h>\n"
	"#include <unistd.h>\n"
	"#include <fcntl.h>\n"
	"#include <errno.h>\n"
	"#include <ctype.h>\n"
	"#include <wchar.h>\n"
	"#include <locale.h>\n"
	"#include <time.h>\n"
	"#include <math.h>\n"
	"#include <setjmp.h>\n"
	"#include <signal.h>\n"
	"#include <dlfcn.h>\n"
	"#include <dirent.h>\n"
	"#include <getopt.h>\n"
	"#include <sched.h>\n"
	"#include <pthread.h>\n"
	"#include <semaphore.h>\n"
	"#include <termios.h>\n"
	"#include <poll.h>\n"
	"#include <netdb.h>\n"
	"#include <sys/types.h>\n"
	"#include <sys/stat.h>\n"
	"#include <sys/mman.h>\n"
	"#include <sys/socket.h>\n"
	"#include <sys/select.h>\n"
	"#include <sys/epoll.h>\n"
	"#include <sys/time.h>\n"
	"#include <sys/wait.h>\n"
	"#include <sys/ioctl.h>\n"
	"#include <sys/uio.h>\n"
	"#include <sys/resource.h>\n"
	"#include <sys/utsname.h>\n"
	"#include <sys/ptrace.h>\n"
	"#include <sys/syscall.h>\n"
	"#include <sys/prctl.h>\n"
	"#include <sys/system_properties.h>\n"
	"#include <netinet/in.h>\n"
	"#include <netinet/tcp.h>\n"
	"#include <arpa/inet.h>\n"
	"#include <elf.h>\n"
	"#include <link.h>\n"
	"#include <assert.h>\n"
	"#include <stdarg.h>\n"
	"#include <android/api-level.h>\n"
	"#include <android/dlext.h>\n"
	"void __libc_init(void *raw_args, void (*onexit)(void), int (*slingshot)(int, char **, char **), void *structors);\n"
	"void __stack_chk_fail(void);\n"
	"int __cxa_atexit(void (*func)(void *), void *arg, void *dso_handle);\n"
	"void __cxa_finalize(void *dso_handle);\n";

const char host::macos_library_source [ ] =
	"#include <Availability.h>\n"
	"#undef __API_AVAILABLE\n"
	"#define __API_AVAILABLE(...)\n"
	"#undef __API_UNAVAILABLE\n"
	"#define __API_UNAVAILABLE(...)\n"
	"#undef __API_DEPRECATED\n"
	"#define __API_DEPRECATED(...)\n"
	"#undef __API_DEPRECATED_WITH_REPLACEMENT\n"
	"#define __API_DEPRECATED_WITH_REPLACEMENT(...)\n"
	"#undef __SPI_AVAILABLE\n"
	"#define __SPI_AVAILABLE(...)\n"
	"#undef __SPI_DEPRECATED\n"
	"#define __SPI_DEPRECATED(...)\n"
	"#undef __API_AVAILABLE_BEGIN\n"
	"#define __API_AVAILABLE_BEGIN(...)\n"
	"#undef __API_AVAILABLE_END\n"
	"#define __API_AVAILABLE_END\n"
	"#undef __API_UNAVAILABLE_BEGIN\n"
	"#define __API_UNAVAILABLE_BEGIN(...)\n"
	"#undef __API_UNAVAILABLE_END\n"
	"#define __API_UNAVAILABLE_END\n"
	"#define DYLD_EXCLAVEKIT_UNAVAILABLE\n"
	"#include <stdio.h>\n"
	"#include <stdlib.h>\n"
	"#include <string.h>\n"
	"#include <strings.h>\n"
	"#include <unistd.h>\n"
	"#include <fcntl.h>\n"
	"#include <errno.h>\n"
	"#include <ctype.h>\n"
	"#include <wchar.h>\n"
	"#include <locale.h>\n"
	"#include <time.h>\n"
	"#include <math.h>\n"
	"#include <setjmp.h>\n"
	"#include <signal.h>\n"
	"#include <dlfcn.h>\n"
	"#include <dirent.h>\n"
	"#include <getopt.h>\n"
	"#include <sched.h>\n"
	"#include <pthread.h>\n"
	"#include <termios.h>\n"
	"#include <poll.h>\n"
	"#include <netdb.h>\n"
	"#include <sys/types.h>\n"
	"#include <sys/stat.h>\n"
	"#include <sys/mman.h>\n"
	"#include <sys/socket.h>\n"
	"#include <sys/select.h>\n"
	"#include <sys/time.h>\n"
	"#include <sys/wait.h>\n"
	"#include <sys/ioctl.h>\n"
	"#include <sys/uio.h>\n"
	"#include <sys/resource.h>\n"
	"#include <sys/utsname.h>\n"
	"#include <sys/sysctl.h>\n"
	"#include <sys/event.h>\n"
	"#include <sys/mount.h>\n"
	"#include <sys/xattr.h>\n"
	"#include <sys/file.h>\n"
	"#include <sys/un.h>\n"
	"#include <sys/param.h>\n"
	"#include <sys/times.h>\n"
	"#include <sys/statvfs.h>\n"
	"#include <netinet/in.h>\n"
	"#include <netinet/tcp.h>\n"
	"#include <net/if.h>\n"
	"#include <arpa/inet.h>\n"
	"#include <ifaddrs.h>\n"
	"#include <pwd.h>\n"
	"#include <grp.h>\n"
	"#include <spawn.h>\n"
	"#include <semaphore.h>\n"
	"#include <glob.h>\n"
	"#include <fnmatch.h>\n"
	"#include <regex.h>\n"
	"#include <libgen.h>\n"
	"#include <err.h>\n"
	"#include <syslog.h>\n"
	"#include <inttypes.h>\n"
	"#include <wctype.h>\n"
	"#include <fts.h>\n"
	"#include <execinfo.h>\n"
	"#include <malloc/malloc.h>\n"
	"#include <mach-o/dyld.h>\n"
	"#include <libkern/OSAtomic.h>\n"
	"#include <os/lock.h>\n"
	"#include <dispatch/dispatch.h>\n"
	"#include <assert.h>\n"
	"#include <stdarg.h>\n"
	"void __stack_chk_fail(void);\n"
	"int __cxa_atexit(void (*func)(void *), void *arg, void *dso_handle);\n";

const char host::driver_library_source [ ] =
	"#include <ntifs.h>\n"
	"#include <ntstrsafe.h>\n"
	"#include <fltKernel.h>\n"
	"#include <wdmsec.h>\n"
	"#include <aux_klib.h>\n"
	"#include <wsk.h>\n"
	"#include <ntimage.h>\n";

bool host::build_one_library ( typelib::target_kind target, const char* source, const wchar_t* root, const wchar_t* folder, base::list < char >& log ) {

	typelib::build_options options;
	typelib::store db;
	typelib::report problems;
	typelib::build_result result;
	base::writer line;

	options.target = target;

	if ( target == typelib::target_kind::WINDOWS_X64 || target == typelib::target_kind::WINDOWS_X86 ) {

		if ( !typelib::windows_sdk_includes ( options.includes ) ) {

			line.add ( L"no Windows SDK found\n" );

			for ( int32_t i = 0; i < line.size ( ); i++ )
				log.push ( static_cast < char > ( line.text ( ) [ i ] ) );

			return false;

		}

	} else if ( target == typelib::target_kind::WINDOWS_DRIVER_X64 ) {

		base::writer km;

		km.add ( root ).add ( L"\\km" );
		options.includes.emplace ( ).set ( km.text ( ) );
		km.clear ( );
		km.add ( root ).add ( L"\\km\\crt" );
		options.includes.emplace ( ).set ( km.text ( ) );
		km.clear ( );
		km.add ( root ).add ( L"\\shared" );
		options.includes.emplace ( ).set ( km.text ( ) );

	} else if ( target == typelib::target_kind::MACOS_ARM64 || target == typelib::target_kind::MACOS_X64 ) {

		base::writer include;

		include.add ( root ).add ( L"\\usr\\include" );
		options.includes.emplace ( ).set ( include.text ( ) );

	} else
		typelib::linux_includes ( root, options.includes, typelib::target_triplet ( target ) );

	if ( target != typelib::target_kind::WINDOWS_X64 && target != typelib::target_kind::WINDOWS_X86 && target != typelib::target_kind::WINDOWS_DRIVER_X64 ) {

		base::writer compiler;

		compiler.add ( folder ).add ( L"\\compiler" );
		options.includes.emplace ( ).set ( compiler.text ( ) );

	}

	typelib::build_text ( source, base::text_length ( source ), options, db, problems, result );

	typelib::store_counts counts = db.counts ( );
	base::writer path;

	path.add ( folder ).add ( L"\\" );

	for ( const char* at = typelib::target_names [ static_cast < int32_t > ( target ) ]; *at; at++ )
		path.add ( static_cast < wchar_t > ( *at ) );

	path.add ( L".ptl" );

	bool saved = typelib::save_library_file ( db, path.text ( ) );

	for ( const char* at = typelib::target_names [ static_cast < int32_t > ( target ) ]; *at; at++ )
		line.add ( static_cast < wchar_t > ( *at ) );

	line.add ( L": " ).number ( result.files ).add ( L" files, " ).number ( counts.structs ).add ( L" structs, " ).number ( counts.unions ).add ( L" unions, " ).number ( counts.enums ).add ( L" enums, " ).number ( counts.typedefs ).add ( L" typedefs, " ).number ( counts.functions ).add ( L" functions, " ).number ( problems.total ).add ( L" problems" ).add ( saved ? L", saved\n" : L", could not save\n" );

	for ( int32_t i = 0; i < problems.problems.count ( ) && i < 12; i++ ) {

		line.add ( L"    " );
		problems.format ( i, line );
		line.add ( L"\n" );

	}

	for ( int32_t i = 0; i < line.size ( ); i++ )
		log.push ( static_cast < char > ( line.text ( ) [ i ] < 128 ? line.text ( ) [ i ] : '?' ) );

	return saved && result.ok;

}

bool host::check_names_mode ( ) {

	const wchar_t* list_path = argument ( L"--check-names" );
	const wchar_t* out_path = argument ( L"--out" );

	if ( !list_path || !out_path )
		return false;

	base::list < char > source;
	base::list < char > missing;

	files::read ( list_path, source );
	source.push ( '\n' );

	bool windows = decompiler::use_library ( typelib::target_kind::WINDOWS_X64 );
	base::list < base::text > names;
	base::writer current;

	for ( char c : source ) {

		if ( c == '\r' )
			continue;

		if ( c != '\n' ) {

			current.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( c ) ) );

			continue;

		}

		if ( current.size ( ) )
			names.emplace ( ).set ( current.text ( ) );

		current.clear ( );

	}

	base::list < bool > found;

	found.fill ( static_cast < size_t > ( names.count ( ) ), false );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		if ( pass == 1 && !decompiler::use_library ( typelib::target_kind::LINUX_X64 ) )
			break;

		if ( pass == 0 && !windows )
			continue;

		for ( int32_t i = 0; i < names.count ( ); i++ ) {

			if ( decompiler::api_prototype ( names [ static_cast < size_t > ( i ) ].get ( ) ) )
				found [ static_cast < size_t > ( i ) ] = true;

		}

	}

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		if ( found [ static_cast < size_t > ( i ) ] )
			continue;

		for ( const wchar_t* at = names [ static_cast < size_t > ( i ) ].get ( ); *at; at++ )
			missing.push ( static_cast < char > ( *at < 128 ? *at : '?' ) );

		missing.push ( '\n' );

	}

	files::write ( out_path, missing.data ( ), missing.count ( ) );
	decompiler::drop_library ( );

	return true;

}

bool host::typelibs_mode ( ) {

	if ( check_names_mode ( ) )
		return true;

	const wchar_t* folder = argument ( L"--build-typelibs" );

	if ( !folder )
		return false;

	const wchar_t* linux_root = argument ( L"--linux-root" );
	const wchar_t* cross_root = argument ( L"--cross-root" );
	const wchar_t* android_root = argument ( L"--android-root" );
	const wchar_t* macos_root = argument ( L"--macos-root" );
	const wchar_t* driver_root = argument ( L"--ddk-root" );
	const wchar_t* only = argument ( L"--only" );
	base::list < char > log;

	auto wanted = [ & ] ( typelib::target_kind kind ) {

		if ( !only )
			return true;

		const char* name = typelib::target_names [ static_cast < int32_t > ( kind ) ];
		int32_t k = 0;

		while ( name [ k ] && only [ k ] && static_cast < wchar_t > ( name [ k ] ) == only [ k ] )
			k++;

		return !name [ k ] && !only [ k ];

	};

	if ( wanted ( typelib::target_kind::WINDOWS_X64 ) )
		build_one_library ( typelib::target_kind::WINDOWS_X64, windows_library_source, nullptr, folder, log );

	if ( wanted ( typelib::target_kind::WINDOWS_X86 ) )
		build_one_library ( typelib::target_kind::WINDOWS_X86, windows_library_source, nullptr, folder, log );

	if ( linux_root && wanted ( typelib::target_kind::LINUX_X64 ) )
		build_one_library ( typelib::target_kind::LINUX_X64, linux_library_source, linux_root, folder, log );

	if ( cross_root ) {

		const typelib::target_kind crosses [ 3 ] = { typelib::target_kind::LINUX_ARM64, typelib::target_kind::LINUX_ARMHF, typelib::target_kind::LINUX_RISCV64 };

		for ( typelib::target_kind kind : crosses ) {

			if ( wanted ( kind ) )
				build_one_library ( kind, linux_library_source, cross_root, folder, log );

		}

	}

	if ( android_root && wanted ( typelib::target_kind::ANDROID_ARM64 ) )
		build_one_library ( typelib::target_kind::ANDROID_ARM64, android_library_source, android_root, folder, log );

	if ( macos_root && wanted ( typelib::target_kind::MACOS_ARM64 ) )
		build_one_library ( typelib::target_kind::MACOS_ARM64, macos_library_source, macos_root, folder, log );

	if ( macos_root && wanted ( typelib::target_kind::MACOS_X64 ) )
		build_one_library ( typelib::target_kind::MACOS_X64, macos_library_source, macos_root, folder, log );

	if ( driver_root && wanted ( typelib::target_kind::WINDOWS_DRIVER_X64 ) )
		build_one_library ( typelib::target_kind::WINDOWS_DRIVER_X64, driver_library_source, driver_root, folder, log );

	base::writer path;

	path.add ( folder ).add ( L"\\build.txt" );

	if ( only ) {

		base::list < char > previous;
		base::list < char > merged;

		files::read ( path.text ( ), previous );

		while ( previous.count ( ) && ( !previous [ static_cast < size_t > ( previous.count ( ) - 1 ) ] || previous [ static_cast < size_t > ( previous.count ( ) - 1 ) ] == '\n' ) )
			previous.pop ( );

		previous.push ( '\n' );

		int32_t start = 0;

		for ( int32_t i = 0; i < previous.count ( ); i++ ) {

			if ( previous [ static_cast < size_t > ( i ) ] != '\n' )
				continue;

			bool same = true;
			int32_t k = 0;

			for ( ; only [ k ]; k++ ) {

				if ( start + k >= i || previous [ static_cast < size_t > ( start + k ) ] != static_cast < char > ( only [ k ] ) ) {

					same = false;

					break;

				}

			}

			same = same && start + k < i && previous [ static_cast < size_t > ( start + k ) ] == ':';

			if ( !same && i > start ) {

				for ( int32_t j = start; j <= i; j++ )
					merged.push ( previous [ static_cast < size_t > ( j ) ] );

			}

			start = i + 1;

		}

		for ( char c : log )
			merged.push ( c );

		files::write ( path.text ( ), merged.data ( ), merged.count ( ) );

	} else
		files::write ( path.text ( ), log.data ( ), log.count ( ) );

	return true;

}

#endif