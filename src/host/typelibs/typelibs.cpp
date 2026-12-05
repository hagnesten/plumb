#ifdef PLUMB_HARNESS

#include "host/typelibs/typelibs.h"
#include "host/headless/capture.h"
#include "typelib/build/build.h"
#include "typelib/sdk/sdk.h"
#include "typelib/serialize/serialize.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const char host::windows_library_source [ ] =
	"#include <winsock2.h>\n"
	"#include <ws2tcpip.h>\n"
	"#include <windows.h>\n"
	"#include <winternl.h>\n"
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
	"__declspec(noreturn) void __cdecl unexpected(void);\n";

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
	"#include <linux/sched.h>\n";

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

	} else
		typelib::linux_includes ( root, options.includes, target == typelib::target_kind::LINUX_ARM64 );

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

bool host::typelibs_mode ( ) {

	const wchar_t* folder = argument ( L"--build-typelibs" );

	if ( !folder )
		return false;

	const wchar_t* linux_root = argument ( L"--linux-root" );
	const wchar_t* arm_root = argument ( L"--arm64-root" );
	base::list < char > log;

	build_one_library ( typelib::target_kind::WINDOWS_X64, windows_library_source, nullptr, folder, log );
	build_one_library ( typelib::target_kind::WINDOWS_X86, windows_library_source, nullptr, folder, log );

	if ( linux_root )
		build_one_library ( typelib::target_kind::LINUX_X64, linux_library_source, linux_root, folder, log );

	if ( arm_root )
		build_one_library ( typelib::target_kind::LINUX_ARM64, linux_library_source, arm_root, folder, log );

	base::writer path;

	path.add ( folder ).add ( L"\\build.txt" );
	files::write ( path.text ( ), log.data ( ), log.count ( ) );

	return true;

}

#endif
