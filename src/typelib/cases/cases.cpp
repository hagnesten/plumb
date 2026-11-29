#include "typelib/cases/cases.h"

const char typelib::windows_types_source [ ] =
	"#define DECLSPEC_ALIGN(x) __declspec(align(x))\n"
	"#define WINAPI __stdcall\n"
	"typedef unsigned char BYTE;\n"
	"typedef unsigned short WORD;\n"
	"typedef unsigned long DWORD;\n"
	"typedef int BOOL;\n"
	"typedef long LONG;\n"
	"typedef char CHAR;\n"
	"typedef unsigned long long ULONGLONG;\n"
	"typedef long long LONGLONG;\n"
	"typedef unsigned long long DWORD64;\n"
	"typedef void *HANDLE;\n"
	"typedef void *LPVOID;\n"
	"typedef wchar_t WCHAR;\n"
	"typedef WCHAR *LPWSTR;\n"
	"typedef BYTE *LPBYTE;\n"
	"typedef struct _PROCESS_INFORMATION {\n"
	"    HANDLE hProcess;\n"
	"    HANDLE hThread;\n"
	"    DWORD dwProcessId;\n"
	"    DWORD dwThreadId;\n"
	"} PROCESS_INFORMATION, *PPROCESS_INFORMATION, *LPPROCESS_INFORMATION;\n"
	"typedef struct _STARTUPINFOW {\n"
	"    DWORD cb;\n"
	"    LPWSTR lpReserved;\n"
	"    LPWSTR lpDesktop;\n"
	"    LPWSTR lpTitle;\n"
	"    DWORD dwX;\n"
	"    DWORD dwY;\n"
	"    DWORD dwXSize;\n"
	"    DWORD dwYSize;\n"
	"    DWORD dwXCountChars;\n"
	"    DWORD dwYCountChars;\n"
	"    DWORD dwFillAttribute;\n"
	"    DWORD dwFlags;\n"
	"    WORD wShowWindow;\n"
	"    WORD cbReserved2;\n"
	"    LPBYTE lpReserved2;\n"
	"    HANDLE hStdInput;\n"
	"    HANDLE hStdOutput;\n"
	"    HANDLE hStdError;\n"
	"} STARTUPINFOW, *LPSTARTUPINFOW;\n"
	"BOOL WINAPI CreateProcessW ( const WCHAR *lpApplicationName, LPWSTR lpCommandLine, LPVOID lpProcessAttributes, LPVOID lpThreadAttributes, BOOL bInheritHandles, DWORD dwCreationFlags, LPVOID lpEnvironment, const WCHAR *lpCurrentDirectory, LPSTARTUPINFOW lpStartupInfo, LPPROCESS_INFORMATION lpProcessInformation );\n";

const char typelib::context_source [ ] =
	"typedef struct DECLSPEC_ALIGN(16) _M128A {\n"
	"    ULONGLONG Low;\n"
	"    LONGLONG High;\n"
	"} M128A, *PM128A;\n"
	"typedef struct DECLSPEC_ALIGN(16) _XSAVE_FORMAT {\n"
	"    WORD ControlWord;\n"
	"    WORD StatusWord;\n"
	"    BYTE TagWord;\n"
	"    BYTE Reserved1;\n"
	"    WORD ErrorOpcode;\n"
	"    DWORD ErrorOffset;\n"
	"    WORD ErrorSelector;\n"
	"    WORD Reserved2;\n"
	"    DWORD DataOffset;\n"
	"    WORD DataSelector;\n"
	"    WORD Reserved3;\n"
	"    DWORD MxCsr;\n"
	"    DWORD MxCsr_Mask;\n"
	"    M128A FloatRegisters[8];\n"
	"    M128A XmmRegisters[16];\n"
	"    BYTE Reserved4[96];\n"
	"} XSAVE_FORMAT, *PXSAVE_FORMAT;\n"
	"typedef XSAVE_FORMAT XMM_SAVE_AREA32, *PXMM_SAVE_AREA32;\n"
	"typedef struct DECLSPEC_ALIGN(16) _CONTEXT {\n"
	"    DWORD64 P1Home; DWORD64 P2Home; DWORD64 P3Home; DWORD64 P4Home; DWORD64 P5Home; DWORD64 P6Home;\n"
	"    DWORD ContextFlags;\n"
	"    DWORD MxCsr;\n"
	"    WORD SegCs; WORD SegDs; WORD SegEs; WORD SegFs; WORD SegGs; WORD SegSs;\n"
	"    DWORD EFlags;\n"
	"    DWORD64 Dr0; DWORD64 Dr1; DWORD64 Dr2; DWORD64 Dr3; DWORD64 Dr6; DWORD64 Dr7;\n"
	"    DWORD64 Rax; DWORD64 Rcx; DWORD64 Rdx; DWORD64 Rbx; DWORD64 Rsp; DWORD64 Rbp; DWORD64 Rsi; DWORD64 Rdi;\n"
	"    DWORD64 R8; DWORD64 R9; DWORD64 R10; DWORD64 R11; DWORD64 R12; DWORD64 R13; DWORD64 R14; DWORD64 R15;\n"
	"    DWORD64 Rip;\n"
	"    union {\n"
	"        XMM_SAVE_AREA32 FltSave;\n"
	"        struct {\n"
	"            M128A Header[2];\n"
	"            M128A Legacy[8];\n"
	"            M128A Xmm0; M128A Xmm1; M128A Xmm2; M128A Xmm3; M128A Xmm4; M128A Xmm5; M128A Xmm6; M128A Xmm7;\n"
	"            M128A Xmm8; M128A Xmm9; M128A Xmm10; M128A Xmm11; M128A Xmm12; M128A Xmm13; M128A Xmm14; M128A Xmm15;\n"
	"        };\n"
	"    };\n"
	"    M128A VectorRegister[26];\n"
	"    DWORD64 VectorControl;\n"
	"    DWORD64 DebugControl;\n"
	"    DWORD64 LastBranchToRip;\n"
	"    DWORD64 LastBranchFromRip;\n"
	"    DWORD64 LastExceptionToRip;\n"
	"    DWORD64 LastExceptionFromRip;\n"
	"} CONTEXT, *PCONTEXT;\n";

const char typelib::linux_types_source [ ] =
	"typedef long __time_t;\n"
	"typedef long __syscall_slong_t;\n"
	"typedef unsigned short sa_family_t;\n"
	"typedef unsigned short uint16_t;\n"
	"typedef unsigned int uint32_t;\n"
	"typedef uint16_t in_port_t;\n"
	"typedef uint32_t in_addr_t;\n"
	"#define __SOCKADDR_COMMON(sa_prefix) sa_family_t sa_prefix##family\n"
	"#define __SOCKADDR_COMMON_SIZE (sizeof (unsigned short int))\n"
	"struct timespec { __time_t tv_sec; __syscall_slong_t tv_nsec; };\n"
	"struct sockaddr { __SOCKADDR_COMMON (sa_); char sa_data[14]; };\n"
	"struct in_addr { in_addr_t s_addr; };\n"
	"struct sockaddr_in {\n"
	"    __SOCKADDR_COMMON (sin_);\n"
	"    in_port_t sin_port;\n"
	"    struct in_addr sin_addr;\n"
	"    unsigned char sin_zero[sizeof (struct sockaddr) - __SOCKADDR_COMMON_SIZE - sizeof (in_port_t) - sizeof (struct in_addr)];\n"
	"};\n";

const typelib::layout_case typelib::layout_cases [ ] = {
	{ "process information x64", target_kind::WINDOWS_X64, check_kind::SIZE, windows_types_source, "", "PROCESS_INFORMATION", nullptr, 24 },
	{ "process information x86", target_kind::WINDOWS_X86, check_kind::SIZE, windows_types_source, "", "PROCESS_INFORMATION", nullptr, 16 },
	{ "process information thread id", target_kind::WINDOWS_X64, check_kind::OFFSET, windows_types_source, "", "PROCESS_INFORMATION", "dwThreadId", 20 },
	{ "startupinfow x64", target_kind::WINDOWS_X64, check_kind::SIZE, windows_types_source, "", "STARTUPINFOW", nullptr, 104 },
	{ "startupinfow x86", target_kind::WINDOWS_X86, check_kind::SIZE, windows_types_source, "", "STARTUPINFOW", nullptr, 68 },
	{ "startupinfow show window", target_kind::WINDOWS_X64, check_kind::OFFSET, windows_types_source, "", "STARTUPINFOW", "wShowWindow", 64 },
	{ "startupinfow reserved2", target_kind::WINDOWS_X64, check_kind::OFFSET, windows_types_source, "", "STARTUPINFOW", "lpReserved2", 72 },
	{ "startupinfow std error", target_kind::WINDOWS_X64, check_kind::OFFSET, windows_types_source, "", "STARTUPINFOW", "hStdError", 96 },
	{ "create process params", target_kind::WINDOWS_X64, check_kind::PARAMS, windows_types_source, "", "CreateProcessW", nullptr, 10 },
	{ "create process stdcall", target_kind::WINDOWS_X86, check_kind::CONVENTION, windows_types_source, "", "CreateProcessW", nullptr, 2 },
	{ "context x64", target_kind::WINDOWS_X64, check_kind::SIZE, windows_types_source, context_source, "CONTEXT", nullptr, 1232 },
	{ "context x64 align", target_kind::WINDOWS_X64, check_kind::ALIGN, windows_types_source, context_source, "CONTEXT", nullptr, 16 },
	{ "context rip", target_kind::WINDOWS_X64, check_kind::OFFSET, windows_types_source, context_source, "CONTEXT", "Rip", 248 },
	{ "context flt save", target_kind::WINDOWS_X64, check_kind::OFFSET, windows_types_source, context_source, "CONTEXT", "FltSave", 256 },
	{ "context xmm15", target_kind::WINDOWS_X64, check_kind::OFFSET, windows_types_source, context_source, "CONTEXT", "Xmm15", 656 },
	{ "context vector control", target_kind::WINDOWS_X64, check_kind::OFFSET, windows_types_source, context_source, "CONTEXT", "VectorControl", 1184 },
	{ "context last exception", target_kind::WINDOWS_X64, check_kind::OFFSET, windows_types_source, context_source, "CONTEXT", "LastExceptionFromRip", 1224 },
	{ "xsave format", target_kind::WINDOWS_X64, check_kind::SIZE, windows_types_source, context_source, "XSAVE_FORMAT", nullptr, 512 },
	{ "m128a align", target_kind::WINDOWS_X64, check_kind::ALIGN, windows_types_source, context_source, "M128A", nullptr, 16 },
	{ "context parses cleanly", target_kind::WINDOWS_X64, check_kind::ERRORS, windows_types_source, context_source, "", nullptr, 0 },
	{ "timespec lp64", target_kind::LINUX_X64, check_kind::SIZE, linux_types_source, "", "struct timespec", nullptr, 16 },
	{ "timespec arm64", target_kind::LINUX_ARM64, check_kind::SIZE, linux_types_source, "", "struct timespec", nullptr, 16 },
	{ "timespec nsec", target_kind::LINUX_X64, check_kind::OFFSET, linux_types_source, "", "struct timespec", "tv_nsec", 8 },
	{ "sockaddr_in", target_kind::LINUX_X64, check_kind::SIZE, linux_types_source, "", "struct sockaddr_in", nullptr, 16 },
	{ "sockaddr_in port", target_kind::LINUX_X64, check_kind::OFFSET, linux_types_source, "", "struct sockaddr_in", "sin_port", 2 },
	{ "sockaddr_in addr", target_kind::LINUX_X64, check_kind::OFFSET, linux_types_source, "", "struct sockaddr_in", "sin_addr", 4 },
	{ "sockaddr_in zero", target_kind::LINUX_X64, check_kind::OFFSET, linux_types_source, "", "struct sockaddr_in", "sin_zero", 8 },
	{ "sockaddr", target_kind::LINUX_X64, check_kind::SIZE, linux_types_source, "", "struct sockaddr", nullptr, 16 },
	{ "bitfields fill sysv", target_kind::LINUX_X64, check_kind::SIZE, "", "struct b1 { unsigned a : 3; unsigned b : 5; unsigned c : 24; };", "struct b1", nullptr, 4 },
	{ "bitfields fill msvc", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct b1 { unsigned a : 3; unsigned b : 5; unsigned c : 24; };", "struct b1", nullptr, 4 },
	{ "bitfield bit sysv", target_kind::LINUX_X64, check_kind::BIT, "", "struct b1 { unsigned a : 3; unsigned b : 5; unsigned c : 24; };", "struct b1", "c", 8 },
	{ "bitfield after char sysv", target_kind::LINUX_X64, check_kind::SIZE, "", "struct b2 { char a; int b : 4; };", "struct b2", nullptr, 4 },
	{ "bitfield after char msvc", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct b2 { char a; int b : 4; };", "struct b2", nullptr, 8 },
	{ "bitfield after char bit", target_kind::LINUX_X64, check_kind::BIT, "", "struct b2 { char a; int b : 4; };", "struct b2", "b", 8 },
	{ "bitfield after char unit", target_kind::WINDOWS_X64, check_kind::OFFSET, "", "struct b2 { char a; int b : 4; };", "struct b2", "b", 4 },
	{ "bitfield mixed sysv", target_kind::LINUX_X64, check_kind::SIZE, "", "struct b3 { char a : 4; short b : 8; };", "struct b3", nullptr, 2 },
	{ "bitfield mixed msvc", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct b3 { char a : 4; short b : 8; };", "struct b3", nullptr, 4 },
	{ "bitfield overflow sysv", target_kind::LINUX_X64, check_kind::OFFSET, "", "struct b4 { int a : 30; int b : 4; };", "struct b4", "b", 4 },
	{ "bitfield overflow msvc", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct b4 { int a : 30; int b : 4; };", "struct b4", nullptr, 8 },
	{ "bitfield zero width sysv", target_kind::LINUX_X64, check_kind::SIZE, "", "struct b5 { char a; int : 0; char b; };", "struct b5", nullptr, 5 },
	{ "bitfield zero width msvc", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct b5 { char a; int : 0; char b; };", "struct b5", nullptr, 2 },
	{ "bitfield wide sysv", target_kind::LINUX_X64, check_kind::OFFSET, "", "struct b6 { unsigned long long a : 40; unsigned b : 30; };", "struct b6", "b", 8 },
	{ "bitfield wide msvc", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct b6 { unsigned long long a : 40; unsigned b : 30; };", "struct b6", nullptr, 16 },
	{ "bitfield bytes sysv", target_kind::LINUX_X64, check_kind::SIZE, "", "struct b7 { unsigned char a : 7; unsigned char b : 7; unsigned char c : 2; };", "struct b7", nullptr, 3 },
	{ "bitfield bytes msvc", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct b7 { unsigned char a : 7; unsigned char b : 7; unsigned char c : 2; };", "struct b7", nullptr, 3 },
	{ "bitfield then char", target_kind::LINUX_X64, check_kind::OFFSET, "", "struct b8 { short a : 9; char b; };", "struct b8", "b", 2 },
	{ "bitfield enum msvc", target_kind::WINDOWS_X64, check_kind::SIZE, "", "enum col { R, G };\nstruct eb { enum col c : 2; int d : 3; };", "struct eb", nullptr, 4 },
	{ "bitfield in union", target_kind::LINUX_X64, check_kind::SIZE, "", "union ub { int a : 3; char b; };", "union ub", nullptr, 4 },
	{ "pack 1", target_kind::WINDOWS_X64, check_kind::SIZE, "", "#pragma pack(1)\nstruct p1 { char a; int b; short c; };\n#pragma pack()\n", "struct p1", nullptr, 7 },
	{ "pack 1 offset", target_kind::LINUX_X64, check_kind::OFFSET, "", "#pragma pack(1)\nstruct p1 { char a; int b; short c; };\n#pragma pack()\n", "struct p1", "c", 5 },
	{ "pack push 2", target_kind::WINDOWS_X64, check_kind::OFFSET, "", "#pragma pack(push, 2)\nstruct p2 { char a; int b; double c; };\n#pragma pack(pop)\nstruct p2n { char a; double c; };", "struct p2", "c", 6 },
	{ "pack push 2 size", target_kind::LINUX_X64, check_kind::SIZE, "", "#pragma pack(push, 2)\nstruct p2 { char a; int b; double c; };\n#pragma pack(pop)\nstruct p2n { char a; double c; };", "struct p2", nullptr, 14 },
	{ "pack pop restores", target_kind::LINUX_X64, check_kind::SIZE, "", "#pragma pack(push, 2)\nstruct p2 { char a; int b; double c; };\n#pragma pack(pop)\nstruct p2n { char a; double c; };", "struct p2n", nullptr, 16 },
	{ "pack nested push", target_kind::WINDOWS_X64, check_kind::SIZE, "", "#pragma pack(push, 4)\n#pragma pack(push, 1)\n#pragma pack(pop)\nstruct p3 { char a; double d; };\n#pragma pack(pop)\n", "struct p3", nullptr, 12 },
	{ "pack named pop", target_kind::WINDOWS_X64, check_kind::SIZE, "", "#pragma pack(push, outer, 2)\n#pragma pack(push, 1)\n#pragma pack(push, 8)\n#pragma pack(pop, outer)\nstruct p4 { char a; double d; };", "struct p4", nullptr, 16 },
	{ "ms pragma operator", target_kind::WINDOWS_X64, check_kind::SIZE, "", "__pragma(pack(push, 1)) struct mp { char a; int b; }; __pragma(pack(pop))", "struct mp", nullptr, 5 },
	{ "pragma operator", target_kind::LINUX_X64, check_kind::SIZE, "", "_Pragma(\"pack(push, 1)\") struct gp3 { char a; long b; }; _Pragma(\"pack(pop)\") struct gp4 { char a; long b; };", "struct gp3", nullptr, 9 },
	{ "pragma operator pop", target_kind::LINUX_X64, check_kind::SIZE, "", "_Pragma(\"pack(push, 1)\") struct gp3 { char a; long b; }; _Pragma(\"pack(pop)\") struct gp4 { char a; long b; };", "struct gp4", nullptr, 16 },
	{ "packed attribute", target_kind::LINUX_X64, check_kind::SIZE, "", "struct __attribute__((packed)) gp { char a; int b; short c; };", "struct gp", nullptr, 7 },
	{ "packed after brace", target_kind::LINUX_X64, check_kind::SIZE, "", "struct gp2 { char a; long b; } __attribute__((packed));", "struct gp2", nullptr, 9 },
	{ "packed with aligned member", target_kind::LINUX_X64, check_kind::OFFSET, "", "struct __attribute__((packed)) pa2 { char a; int b __attribute__((aligned(4))); };", "struct pa2", "b", 4 },
	{ "aligned member", target_kind::LINUX_X64, check_kind::SIZE, "", "struct al { char a; int b __attribute__((aligned(16))); };", "struct al", nullptr, 32 },
	{ "aligned member offset", target_kind::LINUX_X64, check_kind::OFFSET, "", "struct al { char a; int b __attribute__((aligned(16))); };", "struct al", "b", 16 },
	{ "aligned typedef", target_kind::LINUX_X64, check_kind::OFFSET, "", "typedef int aligned8 __attribute__((aligned(8)));\nstruct al2 { char a; aligned8 b; };", "struct al2", "b", 8 },
	{ "declspec align", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct __declspec(align(32)) a32 { int x; };\nstruct holds { char c; struct a32 v; };", "struct a32", nullptr, 32 },
	{ "declspec align member", target_kind::WINDOWS_X64, check_kind::OFFSET, "", "struct __declspec(align(32)) a32 { int x; };\nstruct holds { char c; struct a32 v; };", "struct holds", "v", 32 },
	{ "declspec align under pack", target_kind::WINDOWS_X64, check_kind::OFFSET, "", "#pragma pack(push, 1)\ntypedef struct __declspec(align(16)) _A16 { int x; } A16;\nstruct pk { char c; A16 a; };\n#pragma pack(pop)\n", "struct pk", "a", 16 },
	{ "alignas member", target_kind::LINUX_X64, check_kind::OFFSET, "", "struct as { char a; _Alignas(16) int b; };", "struct as", "b", 16 },
	{ "alignas member msvc", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct as { char a; _Alignas(16) int b; };", "struct as", nullptr, 32 },
	{ "enum values", target_kind::LINUX_X64, check_kind::CONSTANT, "", "enum e1 { A, B = 5, C, D = B * 3, E = sizeof(int) << 2 };", "C", nullptr, 6 },
	{ "enum expression", target_kind::LINUX_X64, check_kind::CONSTANT, "", "enum e1 { A, B = 5, C, D = B * 3, E = sizeof(int) << 2 };", "D", nullptr, 15 },
	{ "enum sizeof", target_kind::WINDOWS_X64, check_kind::CONSTANT, "", "enum e1 { A, B = 5, C, D = B * 3, E = sizeof(int) << 2 };", "E", nullptr, 16 },
	{ "enum size", target_kind::WINDOWS_X64, check_kind::SIZE, "", "enum e1 { A, B = 5, C, D = B * 3, E = sizeof(int) << 2 };", "enum e1", nullptr, 4 },
	{ "enum wide gnu", target_kind::LINUX_X64, check_kind::SIZE, "", "enum e3 { Z = 0x100000000 };", "enum e3", nullptr, 8 },
	{ "enum packed", target_kind::LINUX_X64, check_kind::SIZE, "", "enum __attribute__((packed)) e4 { P1 = 1, P2 = 200 };", "enum e4", nullptr, 1 },
	{ "enum packed signed", target_kind::LINUX_X64, check_kind::SIZE, "", "enum __attribute__((packed)) e5 { N1 = -1, N2 = 1000 };", "enum e5", nullptr, 2 },
	{ "enum member", target_kind::WINDOWS_X64, check_kind::OFFSET, "", "enum e6 { NEG = -5, POS = 3 };\nstruct es { char c; enum e6 v; };", "struct es", "v", 4 },
	{ "enum fixed type", target_kind::WINDOWS_X64, check_kind::SIZE, "", "enum e7 : unsigned char { U1, U2 };\nstruct e7s { enum e7 a; char b; };", "struct e7s", nullptr, 2 },
	{ "enum in struct", target_kind::LINUX_X64, check_kind::SIZE, "", "struct ae { enum { K1 = 3, K2 } kind; char data[K2]; };", "struct ae", nullptr, 8 },
	{ "enum big shift", target_kind::LINUX_X64, check_kind::CONSTANT, "", "enum big { BIG = 1ull << 40 };", "BIG", nullptr, 1099511627776ll },
	{ "cast unsigned char", target_kind::LINUX_X64, check_kind::CONSTANT, "", "enum ec2 { E1 = (unsigned char)300, E2 = (short)0x18000, E3 = (char)200, E4 = 'A' + '\\n', E5 = 0x1F + 017 + 0b101, E6 = -1 >> 1, E7 = (int)(0xFFFFFFFFu + 2u) };", "E1", nullptr, 44 },
	{ "cast short", target_kind::LINUX_X64, check_kind::CONSTANT, "", "enum ec2 { E1 = (unsigned char)300, E2 = (short)0x18000, E3 = (char)200, E4 = 'A' + '\\n', E5 = 0x1F + 017 + 0b101, E6 = -1 >> 1, E7 = (int)(0xFFFFFFFFu + 2u) };", "E2", nullptr, -32768 },
	{ "cast char x86", target_kind::WINDOWS_X64, check_kind::CONSTANT, "", "enum ec2 { E1 = (unsigned char)300, E2 = (short)0x18000, E3 = (char)200, E4 = 'A' + '\\n', E5 = 0x1F + 017 + 0b101, E6 = -1 >> 1, E7 = (int)(0xFFFFFFFFu + 2u) };", "E3", nullptr, -56 },
	{ "cast char arm64", target_kind::LINUX_ARM64, check_kind::CONSTANT, "", "enum ec2 { E1 = (unsigned char)300, E2 = (short)0x18000, E3 = (char)200, E4 = 'A' + '\\n', E5 = 0x1F + 017 + 0b101, E6 = -1 >> 1, E7 = (int)(0xFFFFFFFFu + 2u) };", "E3", nullptr, 200 },
	{ "char literal", target_kind::LINUX_X64, check_kind::CONSTANT, "", "enum ec2 { E1 = (unsigned char)300, E2 = (short)0x18000, E3 = (char)200, E4 = 'A' + '\\n', E5 = 0x1F + 017 + 0b101, E6 = -1 >> 1, E7 = (int)(0xFFFFFFFFu + 2u) };", "E4", nullptr, 75 },
	{ "number bases", target_kind::LINUX_X64, check_kind::CONSTANT, "", "enum ec2 { E1 = (unsigned char)300, E2 = (short)0x18000, E3 = (char)200, E4 = 'A' + '\\n', E5 = 0x1F + 017 + 0b101, E6 = -1 >> 1, E7 = (int)(0xFFFFFFFFu + 2u) };", "E5", nullptr, 51 },
	{ "arithmetic shift", target_kind::LINUX_X64, check_kind::CONSTANT, "", "enum ec2 { E1 = (unsigned char)300, E2 = (short)0x18000, E3 = (char)200, E4 = 'A' + '\\n', E5 = 0x1F + 017 + 0b101, E6 = -1 >> 1, E7 = (int)(0xFFFFFFFFu + 2u) };", "E6", nullptr, -1 },
	{ "unsigned wrap", target_kind::LINUX_X64, check_kind::CONSTANT, "", "enum ec2 { E1 = (unsigned char)300, E2 = (short)0x18000, E3 = (char)200, E4 = 'A' + '\\n', E5 = 0x1F + 017 + 0b101, E6 = -1 >> 1, E7 = (int)(0xFFFFFFFFu + 2u) };", "E7", nullptr, 1 },
	{ "union size", target_kind::WINDOWS_X64, check_kind::SIZE, "", "union u1 { char c[5]; int i; };", "union u1", nullptr, 8 },
	{ "union align", target_kind::LINUX_X64, check_kind::ALIGN, "", "union u1 { char c[5]; int i; };", "union u1", nullptr, 4 },
	{ "anonymous union member", target_kind::LINUX_X64, check_kind::OFFSET, "", "struct n1 { int a; union { int b; float c; }; struct { short d, e; }; };", "struct n1", "c", 4 },
	{ "anonymous struct member", target_kind::WINDOWS_X64, check_kind::OFFSET, "", "struct n1 { int a; union { int b; float c; }; struct { short d, e; }; };", "struct n1", "e", 10 },
	{ "anonymous size", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct n1 { int a; union { int b; float c; }; struct { short d, e; }; };", "struct n1", nullptr, 12 },
	{ "flexible array", target_kind::LINUX_X64, check_kind::SIZE, "", "struct f1 { int n; char data[]; };\nstruct f2 { short n; long long data[]; };", "struct f1", nullptr, 4 },
	{ "flexible array align", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct f1 { int n; char data[]; };\nstruct f2 { short n; long long data[]; };", "struct f2", nullptr, 8 },
	{ "flexible array offset", target_kind::LINUX_X64, check_kind::OFFSET, "", "struct f1 { int n; char data[]; };\nstruct f2 { short n; long long data[]; };", "struct f2", "data", 8 },
	{ "long double sysv", target_kind::LINUX_X64, check_kind::SIZE, "", "struct ld { char c; long double d; };", "struct ld", nullptr, 32 },
	{ "long double arm64", target_kind::LINUX_ARM64, check_kind::OFFSET, "", "struct ld { char c; long double d; };", "struct ld", "d", 16 },
	{ "long double msvc", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct ld { char c; long double d; };", "struct ld", nullptr, 16 },
	{ "wchar windows", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct wc { wchar_t w[3]; };", "struct wc", nullptr, 6 },
	{ "wchar linux", target_kind::LINUX_X64, check_kind::SIZE, "", "struct wc { wchar_t w[3]; };", "struct wc", nullptr, 12 },
	{ "long llp64", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct lg { long a; long b; };", "struct lg", nullptr, 8 },
	{ "long lp64", target_kind::LINUX_X64, check_kind::SIZE, "", "struct lg { long a; long b; };", "struct lg", nullptr, 16 },
	{ "long arm64", target_kind::LINUX_ARM64, check_kind::SIZE, "", "struct lg { long a; long b; };", "struct lg", nullptr, 16 },
	{ "function pointer x64", target_kind::WINDOWS_X64, check_kind::OFFSET, "", "struct fp { void (*cb)(int); int x; };", "struct fp", "x", 8 },
	{ "function pointer x86", target_kind::WINDOWS_X86, check_kind::SIZE, "", "struct fp { void (*cb)(int); int x; };", "struct fp", nullptr, 8 },
	{ "multi dimension", target_kind::LINUX_X64, check_kind::OFFSET, "", "struct md { int m[3][4]; char c; };", "struct md", "c", 48 },
	{ "multi dimension size", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct md { int m[3][4]; char c; };", "struct md", nullptr, 52 },
	{ "sizeof array", target_kind::LINUX_X64, check_kind::SIZE, "", "struct sz { char buf[sizeof(int) * 3 + sizeof(short)]; };", "struct sz", nullptr, 14 },
	{ "offsetof macro", target_kind::LINUX_X64, check_kind::SIZE, "", "#define OFF(t, m) ((unsigned long)&(((t *)0)->m))\nstruct base_s { int a; double b; char c[3]; };\nstruct oo { char x[OFF(struct base_s, b)]; char y[OFF(struct base_s, c[2])]; };", "struct oo", nullptr, 26 },
	{ "builtin offsetof", target_kind::LINUX_X64, check_kind::SIZE, "", "struct base_s { int a; double b; };\nstruct oo2 { char x[__builtin_offsetof(struct base_s, b)]; };", "struct oo2", nullptr, 8 },
	{ "layout assertions", target_kind::LINUX_X64, check_kind::ERRORS, "", "struct base_s { int a; double b; };\ntypedef char check[(sizeof(struct base_s) == 16) ? 1 : -1];\ntypedef char check2[(__alignof__(struct base_s) == 8) ? 1 : -1];\n_Static_assert(sizeof(int) == 4, \"int\");", "", nullptr, 0 },
	{ "failed assertion", target_kind::WINDOWS_X64, check_kind::ERRORS, "", "_Static_assert(sizeof(long) == 8, \"long\");\ntypedef char check[(sizeof(long) == 8) ? 1 : -1];", "", nullptr, 2 },
	{ "field size", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct fs { int a; char b[7]; };\nstruct fs2 { char x[sizeof(((struct fs *)0)->b)]; };", "struct fs2", nullptr, 7 },
	{ "type alignment trick", target_kind::WINDOWS_X64, check_kind::SIZE, "", "#define FIELD_OFFSET(type, field) ((long)(long long)&(((type *)0)->field))\n#define TYPE_ALIGNMENT(t) FIELD_OFFSET(struct { char x; t test; }, test)\nstruct ta2 { char v[TYPE_ALIGNMENT(double)]; };", "struct ta2", nullptr, 8 },
	{ "paste and stringify", target_kind::LINUX_X64, check_kind::SIZE, "", "#define CAT(a, b) a##b\n#define STR(x) #x\n#define MK(n) int CAT(field_, n);\nstruct mac { MK(1) MK(2) char s[sizeof(STR(hello world))]; };", "struct mac", nullptr, 20 },
	{ "pasted field", target_kind::LINUX_X64, check_kind::OFFSET, "", "#define CAT(a, b) a##b\n#define STR(x) #x\n#define MK(n) int CAT(field_, n);\nstruct mac { MK(1) MK(2) char s[sizeof(STR(hello world))]; };", "struct mac", "field_2", 4 },
	{ "variadic macro", target_kind::WINDOWS_X64, check_kind::OFFSET, "", "#define DECL(t, ...) t __VA_ARGS__;\nstruct va { DECL(int, a, b, c) DECL(char, d) };", "struct va", "d", 12 },
	{ "conditional expression", target_kind::LINUX_X64, check_kind::SIZE, "", "#define FOO 0\n#if (1 << 4) == 16 && defined(FOO) && !defined BAR && FOO == 0 && (2 ? 3 : 4) == 3 && -1 < 0 && 0xFFFFFFFFu > 0 && 'A' == 65 && (0 || 1)\nstruct ok1 { int x; };\n#elif 1\nstruct ok1 { char x; };\n#else\nstruct ok1 { short x; };\n#endif", "struct ok1", nullptr, 4 },
	{ "nested conditionals", target_kind::LINUX_X64, check_kind::SIZE, "", "#if 0\n#if 1\nstruct nest { int x; };\n#else\n#error never\n#endif\n#elif defined(__STDC_HOSTED__)\nstruct nest { short s; };\n#endif", "struct nest", nullptr, 2 },
	{ "nested conditionals clean", target_kind::LINUX_X64, check_kind::ERRORS, "", "#if 0\n#if 1\nstruct nest { int x; };\n#else\n#error never\n#endif\n#elif defined(__STDC_HOSTED__)\nstruct nest { short s; };\n#endif", "", nullptr, 0 },
	{ "predefined win64", target_kind::WINDOWS_X64, check_kind::SIZE, "", "#ifdef _WIN64\nstruct w { int a; };\n#else\nstruct w { char a; };\n#endif", "struct w", nullptr, 4 },
	{ "predefined win32", target_kind::WINDOWS_X86, check_kind::SIZE, "", "#ifdef _WIN64\nstruct w { int a; };\n#else\nstruct w { char a; };\n#endif", "struct w", nullptr, 1 },
	{ "predefined x86_64", target_kind::LINUX_X64, check_kind::SIZE, "", "#if defined(__x86_64__) && defined(__linux__) && __LP64__\nstruct arch { int a; };\n#elif defined(__aarch64__)\nstruct arch { long long a; };\n#else\nstruct arch { char a; };\n#endif", "struct arch", nullptr, 4 },
	{ "predefined aarch64", target_kind::LINUX_ARM64, check_kind::SIZE, "", "#if defined(__x86_64__) && defined(__linux__) && __LP64__\nstruct arch { int a; };\n#elif defined(__aarch64__)\nstruct arch { long long a; };\n#else\nstruct arch { char a; };\n#endif", "struct arch", nullptr, 8 },
	{ "comma in arguments", target_kind::LINUX_X64, check_kind::SIZE, "", "#define FIRST(a, b) a\nstruct fa { int FIRST(x, (y, z)); };", "struct fa", nullptr, 4 },
	{ "self reference", target_kind::LINUX_X64, check_kind::SIZE, "", "#define foo foo\n#define self(x) self(x)\nstruct rec { int foo; };\nself(1)", "struct rec", nullptr, 4 },
	{ "va opt", target_kind::LINUX_X64, check_kind::SIZE, "", "#define OPT(x, ...) int x __VA_OPT__(, __VA_ARGS__);\nstruct vo { OPT(a) OPT(b, c) };", "struct vo", nullptr, 12 },
	{ "gnu comma", target_kind::LINUX_X64, check_kind::SIZE, "", "#define G(first, rest...) int first , ## rest ;\nstruct gc { G(a) G(b, c) };", "struct gc", nullptr, 12 },
	{ "line continuation", target_kind::LINUX_X64, check_kind::SIZE, "", "#define LONGDEF \\\n  int\nstruct lc { LONGDEF x; LONGDEF \\\ny; };", "struct lc", nullptr, 8 },
	{ "digraphs", target_kind::LINUX_X64, check_kind::SIZE, "", "struct dg <% int a; char b<:3:>; %>;", "struct dg", nullptr, 8 },
	{ "macro chain", target_kind::WINDOWS_X64, check_kind::SIZE, "", "#define A1 B1\n#define B1 int\n#define WRAP(x) x\nstruct chain { WRAP(A1) v; WRAP(WRAP(A1)) w; };", "struct chain", nullptr, 8 },
	{ "stringify spacing", target_kind::LINUX_X64, check_kind::SIZE, "", "#define S(x) #x\nstruct sp { char v[sizeof(S(  a   +   b  ))]; };", "struct sp", nullptr, 6 },
	{ "paste numbers", target_kind::LINUX_X64, check_kind::SIZE, "", "#define N(a, b) a ## b\nstruct pn { char v[N(1, 2)]; };", "struct pn", nullptr, 12 },
	{ "undef", target_kind::LINUX_X64, check_kind::SIZE, "", "#define T1 int\n#undef T1\n#ifdef T1\nstruct ud { char c; };\n#else\nstruct ud { long long c; };\n#endif", "struct ud", nullptr, 8 },
	{ "push macro", target_kind::WINDOWS_X64, check_kind::SIZE, "", "#define PM 4\n#pragma push_macro(\"PM\")\n#undef PM\n#define PM 8\n#pragma pop_macro(\"PM\")\nstruct pmac { char c[PM]; };", "struct pmac", nullptr, 4 },
	{ "line macro", target_kind::LINUX_X64, check_kind::SIZE, "", "\n\nstruct cl { char a[__LINE__]; };", "struct cl", nullptr, 3 },
	{ "deep macro nesting", target_kind::LINUX_X64, check_kind::SIZE, "", "#define D1(x) x\n#define D2(x) D1(D1(x))\n#define D4(x) D2(D2(x))\n#define D8(x) D4(D4(x))\n#define D16(x) D8(D8(x))\nstruct dd { D16(int) v; };", "struct dd", nullptr, 4 },
	{ "stdcall pointer", target_kind::WINDOWS_X86, check_kind::CONVENTION, "", "typedef int (__stdcall *PFN)(int, int);\nint __stdcall Foo(int a, char *b, ...);\nvoid __fastcall Bar(void);", "PFN", nullptr, 2 },
	{ "fastcall function", target_kind::WINDOWS_X86, check_kind::CONVENTION, "", "typedef int (__stdcall *PFN)(int, int);\nint __stdcall Foo(int a, char *b, ...);\nvoid __fastcall Bar(void);", "Bar", nullptr, 3 },
	{ "variadic params", target_kind::WINDOWS_X86, check_kind::PARAMS, "", "typedef int (__stdcall *PFN)(int, int);\nint __stdcall Foo(int a, char *b, ...);\nvoid __fastcall Bar(void);", "Foo", nullptr, 2 },
	{ "variadic flag", target_kind::WINDOWS_X86, check_kind::VARIADIC, "", "typedef int (__stdcall *PFN)(int, int);\nint __stdcall Foo(int a, char *b, ...);\nvoid __fastcall Bar(void);", "Foo", nullptr, 1 },
	{ "winapi macro", target_kind::WINDOWS_X86, check_kind::CONVENTION, "", "#define WINAPI __stdcall\ntypedef void (WINAPI *LPTHREAD_START)(void *);\nunsigned long WINAPI Sleeper(void *arg);", "Sleeper", nullptr, 2 },
	{ "winapi pointer", target_kind::WINDOWS_X86, check_kind::CONVENTION, "", "#define WINAPI __stdcall\ntypedef void (WINAPI *LPTHREAD_START)(void *);\nunsigned long WINAPI Sleeper(void *arg);", "LPTHREAD_START", nullptr, 2 },
	{ "sal params", target_kind::WINDOWS_X64, check_kind::PARAMS, "", "int Sal(_In_ int a, _Out_writes_(n) char *b, _In_ int n, _Inout_opt_ void *c);\n_Success_(return != 0) _Check_return_ int Sal2(_In_reads_bytes_(4) const void *p);\nstruct salt { _Field_size_(4) int *p; int q; };", "Sal", nullptr, 4 },
	{ "sal return", target_kind::WINDOWS_X64, check_kind::PARAMS, "", "int Sal(_In_ int a, _Out_writes_(n) char *b, _In_ int n, _Inout_opt_ void *c);\n_Success_(return != 0) _Check_return_ int Sal2(_In_reads_bytes_(4) const void *p);\nstruct salt { _Field_size_(4) int *p; int q; };", "Sal2", nullptr, 1 },
	{ "sal field", target_kind::WINDOWS_X64, check_kind::OFFSET, "", "int Sal(_In_ int a, _Out_writes_(n) char *b, _In_ int n, _Inout_opt_ void *c);\n_Success_(return != 0) _Check_return_ int Sal2(_In_reads_bytes_(4) const void *p);\nstruct salt { _Field_size_(4) int *p; int q; };", "struct salt", "q", 8 },
	{ "sal clean", target_kind::WINDOWS_X64, check_kind::ERRORS, "", "int Sal(_In_ int a, _Out_writes_(n) char *b, _In_ int n, _Inout_opt_ void *c);\n_Success_(return != 0) _Check_return_ int Sal2(_In_reads_bytes_(4) const void *p);\nstruct salt { _Field_size_(4) int *p; int q; };", "", nullptr, 0 },
	{ "extern c block", target_kind::WINDOWS_X64, check_kind::SIZE, "", "extern \"C\" {\nstruct ec { int a; long long b; };\nint ecfn(int);\n}\nextern \"C\" int ecfn2(void);", "struct ec", nullptr, 16 },
	{ "extern c function", target_kind::WINDOWS_X64, check_kind::PARAMS, "", "extern \"C\" {\nstruct ec { int a; long long b; };\nint ecfn(int);\n}\nextern \"C\" int ecfn2(void);", "ecfn", nullptr, 1 },
	{ "extern c single", target_kind::WINDOWS_X64, check_kind::PARAMS, "", "extern \"C\" {\nstruct ec { int a; long long b; };\nint ecfn(int);\n}\nextern \"C\" int ecfn2(void);", "ecfn2", nullptr, 0 },
	{ "inline bodies", target_kind::WINDOWS_X64, check_kind::SIZE, "", "static __inline int add(int a, int b) { if (a) { return a + b; } return b; }\n__forceinline void nothing(void) { }\nstruct after_inline { int z; };", "struct after_inline", nullptr, 4 },
	{ "inline bodies clean", target_kind::WINDOWS_X64, check_kind::ERRORS, "", "static __inline int add(int a, int b) { if (a) { return a + b; } return b; }\n__forceinline void nothing(void) { }\nstruct after_inline { int z; };", "", nullptr, 0 },
	{ "inline params", target_kind::WINDOWS_X64, check_kind::PARAMS, "", "static __inline int add(int a, int b) { if (a) { return a + b; } return b; }\n__forceinline void nothing(void) { }\nstruct after_inline { int z; };", "add", nullptr, 2 },
	{ "c++ skipped", target_kind::WINDOWS_X64, check_kind::SIZE, "", "class K { public: int x; void f(); K(); ~K(); private: int y; static int s; };\ntemplate <typename T> struct tmpl { T x; };\ntemplate <> struct tmpl<int> { int y; };\nnamespace ns { struct inns { int q; }; }\nusing namespace ns;\nstruct after_cpp { short s; };", "struct after_cpp", nullptr, 2 },
	{ "c++ class fields", target_kind::WINDOWS_X64, check_kind::SIZE, "", "class K { public: int x; void f(); K(); ~K(); private: int y; static int s; };\ntemplate <typename T> struct tmpl { T x; };\ntemplate <> struct tmpl<int> { int y; };\nnamespace ns { struct inns { int q; }; }\nusing namespace ns;\nstruct after_cpp { short s; };", "struct K", nullptr, 8 },
	{ "c++ namespace", target_kind::WINDOWS_X64, check_kind::SIZE, "", "class K { public: int x; void f(); K(); ~K(); private: int y; static int s; };\ntemplate <typename T> struct tmpl { T x; };\ntemplate <> struct tmpl<int> { int y; };\nnamespace ns { struct inns { int q; }; }\nusing namespace ns;\nstruct after_cpp { short s; };", "struct inns", nullptr, 4 },
	{ "garbage recovery", target_kind::LINUX_X64, check_kind::SIZE, "", "int ) ; struct { ; } ; typedef ; enum { , } ; int x[ ] ] ; int y ( ; ) ; struct tail { int t; };", "struct tail", nullptr, 4 },
	{ "garbage reported", target_kind::LINUX_X64, check_kind::ERRORS, "", "struct { int a : ; } ; ( ( ( ; #if\n#endif\n#define\n#include\n#include <nonexistent_header_xyz.h>\n# 33 \"x\"\n#pragma pack(push, 99999)\n#pragma pack(pop)\n#pragma pack(pop)\n#elif\n#endif\n", "", nullptr, -1 },
	{ "typedef shadowing", target_kind::LINUX_X64, check_kind::OFFSET, "", "typedef int T;\nstruct sh { T T; long long y; };", "struct sh", "y", 8 },
	{ "pointer to array", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct pa { int (*p)[10]; char c; };", "struct pa", nullptr, 16 },
	{ "mode attribute", target_kind::LINUX_X64, check_kind::SIZE, "", "typedef int i64m __attribute__((__mode__(__DI__)));\ntypedef unsigned int u8m __attribute__((mode(QI)));", "i64m", nullptr, 8 },
	{ "mode byte", target_kind::LINUX_X64, check_kind::SIZE, "", "typedef int i64m __attribute__((__mode__(__DI__)));\ntypedef unsigned int u8m __attribute__((mode(QI)));", "u8m", nullptr, 1 },
	{ "bool fields", target_kind::LINUX_X64, check_kind::OFFSET, "", "struct bb { _Bool a; bool b; int c; };", "struct bb", "c", 4 },
	{ "x86 double alignment", target_kind::WINDOWS_X86, check_kind::OFFSET, "", "struct dx { char c; double d; };", "struct dx", "d", 8 },
	{ "x86 long long alignment", target_kind::WINDOWS_X86, check_kind::OFFSET, "", "struct llx { int a; long long b; };", "struct llx", "b", 8 },
	{ "ms integer types", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct i6 { char c; __int64 v; unsigned __int8 w; };", "struct i6", nullptr, 24 },
	{ "pointer ternary x64", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct tp { char x[sizeof(void *) == 8 ? 3 : 5]; };", "struct tp", nullptr, 3 },
	{ "pointer ternary x86", target_kind::WINDOWS_X86, check_kind::SIZE, "", "struct tp { char x[sizeof(void *) == 8 ? 3 : 5]; };", "struct tp", nullptr, 5 },
	{ "function returning pointer", target_kind::LINUX_X64, check_kind::PARAMS, "", "void (*signal(int sig, void (*func)(int)))(int);\nint old();\nint (*getfp(void))[3];", "signal", nullptr, 2 },
	{ "old style declaration", target_kind::LINUX_X64, check_kind::PARAMS, "", "void (*signal(int sig, void (*func)(int)))(int);\nint old();\nint (*getfp(void))[3];", "old", nullptr, 0 },
	{ "pointer to array return", target_kind::LINUX_X64, check_kind::PARAMS, "", "void (*signal(int sig, void (*func)(int)))(int);\nint old();\nint (*getfp(void))[3];", "getfp", nullptr, 0 },
	{ "glibc style array", target_kind::LINUX_X64, check_kind::SIZE, "", "typedef struct { int __val[2]; } __fsid_t;", "__fsid_t", nullptr, 8 },
	{ "glibc style union", target_kind::LINUX_X64, check_kind::ALIGN, "", "typedef union { char __size[40]; long int __align; } pthread_mutex_like;", "pthread_mutex_like", nullptr, 8 },
	{ "nested tag", target_kind::LINUX_X64, check_kind::SIZE, "", "struct outer { struct inner { int v; } i; struct inner j; };", "struct inner", nullptr, 4 },
	{ "nested tag outer", target_kind::LINUX_X64, check_kind::SIZE, "", "struct outer { struct inner { int v; } i; struct inner j; };", "struct outer", nullptr, 8 },
	{ "ms embedded typedef", target_kind::WINDOWS_X64, check_kind::OFFSET, "", "typedef struct base_t { int a; void *p; } BASE;\nstruct derived { BASE; int extra; };", "struct derived", "extra", 16 },
	{ "ms embedded field reach", target_kind::WINDOWS_X64, check_kind::OFFSET, "", "typedef struct base_t { int a; void *p; } BASE;\nstruct derived { BASE; int extra; };", "struct derived", "p", 8 },
	{ "gnu ignores embedding", target_kind::LINUX_X64, check_kind::OFFSET, "", "typedef struct base_t { int a; void *p; } BASE;\nstruct derived { BASE; int extra; };", "struct derived", "extra", 0 },
	{ "ms embedded tag", target_kind::WINDOWS_X86, check_kind::OFFSET, "", "struct outer2 { struct inner2 { int v; char c; }; int after; };", "struct outer2", "after", 8 },
	{ "ms flexible union", target_kind::WINDOWS_X64, check_kind::SIZE, "", "typedef struct { int a; double b; char c[52]; } E2;\nstruct s2 { int n; union { E2 a[]; int x[]; } u; };", "struct s2", nullptr, 80 },
	{ "ms flexible union small", target_kind::WINDOWS_X64, check_kind::SIZE, "", "union u5 { int a[]; char b[3]; };", "union u5", nullptr, 4 },
	{ "typedef array", target_kind::LINUX_X64, check_kind::SIZE, "", "typedef int arr5[5];\nstruct ta { arr5 a; char b; };", "struct ta", nullptr, 24 },
	{ "declarator list", target_kind::WINDOWS_X64, check_kind::OFFSET, "", "struct md2 { int *a, b, **c; };", "struct md2", "c", 16 },
	{ "string sizes windows", target_kind::WINDOWS_X64, check_kind::SIZE, "", "struct sl { char s[sizeof(\"abc\" \"de\")]; char w[sizeof(L\"ab\")]; };", "struct sl", nullptr, 12 },
	{ "string sizes linux", target_kind::LINUX_X64, check_kind::SIZE, "", "struct sl { char s[sizeof(\"abc\" \"de\")]; char w[sizeof(L\"ab\")]; };", "struct sl", nullptr, 18 },
	{ "typeof", target_kind::LINUX_X64, check_kind::OFFSET, "", "struct tyo { __typeof__(int) a; typeof(char *) b; };", "struct tyo", "b", 8 },
	{ "atomic", target_kind::LINUX_X64, check_kind::SIZE, "", "struct at { _Atomic(int) a; _Atomic long b; };", "struct at", nullptr, 16 },
	{ "callback typedef", target_kind::LINUX_X64, check_kind::PARAMS, "", "typedef long (*cmp_fn)(const void *, const void *);\nvoid sorter(void *base, unsigned long n, cmp_fn cmp);", "sorter", nullptr, 3 },
	{ "array parameters", target_kind::LINUX_X64, check_kind::PARAMS, "", "int takes(int a[10], char b[][4], int (*c)(void));", "takes", nullptr, 3 },
	{ "deep declarator", target_kind::LINUX_X64, check_kind::SIZE, "", "typedef int ((((((((((((((((((((((((((((((((((((((((deep))))))))))))))))))))))))))))))))))))))));", "deep", nullptr, 4 }
};

const int32_t typelib::layout_case_count = static_cast < int32_t > ( sizeof ( layout_cases ) / sizeof ( layout_cases [ 0 ] ) );

const typelib::header_check typelib::windows_header_checks [ ] = {
	{ "CONTEXT", nullptr, 1232 },
	{ "CONTEXT", "Rip", 248 },
	{ "CONTEXT", "FltSave", 256 },
	{ "CONTEXT", "VectorControl", 1184 },
	{ "PROCESS_INFORMATION", nullptr, 24 },
	{ "STARTUPINFOW", nullptr, 104 },
	{ "STARTUPINFOW", "hStdError", 96 },
	{ "SYSTEM_INFO", nullptr, 48 },
	{ "SYSTEM_INFO", "dwNumberOfProcessors", 32 },
	{ "OSVERSIONINFOEXW", nullptr, 284 },
	{ "WIN32_FIND_DATAW", nullptr, 592 },
	{ "WIN32_FIND_DATAW", "cFileName", 44 },
	{ "BY_HANDLE_FILE_INFORMATION", nullptr, 52 },
	{ "RECT", nullptr, 16 },
	{ "EXCEPTION_RECORD", nullptr, 152 },
	{ "EXCEPTION_RECORD", "ExceptionInformation", 32 },
	{ "LIST_ENTRY", nullptr, 16 },
	{ "OVERLAPPED", nullptr, 32 },
	{ "SECURITY_ATTRIBUTES", nullptr, 24 },
	{ "CRITICAL_SECTION", nullptr, 40 },
	{ "MEMORY_BASIC_INFORMATION", nullptr, 48 },
	{ "IMAGE_DOS_HEADER", nullptr, 64 },
	{ "IMAGE_DOS_HEADER", "e_lfanew", 60 },
	{ "IMAGE_NT_HEADERS64", nullptr, 264 },
	{ "IMAGE_OPTIONAL_HEADER64", nullptr, 240 },
	{ "IMAGE_SECTION_HEADER", nullptr, 40 },
	{ "GUID", nullptr, 16 },
	{ "SYSTEMTIME", nullptr, 16 },
	{ "FILETIME", nullptr, 8 },
	{ "LARGE_INTEGER", nullptr, 8 },
	{ "MSG", nullptr, 48 },
	{ "WNDCLASSEXW", nullptr, 80 },
	{ "TOKEN_PRIVILEGES", nullptr, 16 },
	{ "M128A", nullptr, 16 },
	{ "XSAVE_FORMAT", nullptr, 512 }
};

const int32_t typelib::windows_header_check_count = static_cast < int32_t > ( sizeof ( windows_header_checks ) / sizeof ( windows_header_checks [ 0 ] ) );

const typelib::header_check typelib::windows_x86_header_checks [ ] = {
	{ "CONTEXT", nullptr, 716 },
	{ "PROCESS_INFORMATION", nullptr, 16 },
	{ "STARTUPINFOW", nullptr, 68 },
	{ "SYSTEM_INFO", nullptr, 36 },
	{ "WIN32_FIND_DATAW", nullptr, 592 },
	{ "EXCEPTION_RECORD", nullptr, 80 },
	{ "CRITICAL_SECTION", nullptr, 24 },
	{ "MSG", nullptr, 28 },
	{ "IMAGE_NT_HEADERS32", nullptr, 248 }
};

const int32_t typelib::windows_x86_header_check_count = static_cast < int32_t > ( sizeof ( windows_x86_header_checks ) / sizeof ( windows_x86_header_checks [ 0 ] ) );

const typelib::header_check typelib::linux_header_checks [ ] = {
	{ "struct timespec", nullptr, 16 },
	{ "struct timeval", nullptr, 16 },
	{ "struct sockaddr_in", nullptr, 16 },
	{ "struct sockaddr_in", "sin_addr", 4 },
	{ "struct sockaddr", nullptr, 16 },
	{ "struct sockaddr_in6", nullptr, 28 },
	{ "struct sockaddr_in6", "sin6_scope_id", 24 },
	{ "struct sockaddr_storage", nullptr, 128 },
	{ "struct stat", nullptr, 144 },
	{ "struct stat", "st_size", 48 },
	{ "struct stat", "st_mtim", 88 },
	{ "pthread_mutex_t", nullptr, 40 },
	{ "pthread_attr_t", nullptr, 56 },
	{ "pthread_cond_t", nullptr, 48 },
	{ "sigset_t", nullptr, 128 },
	{ "struct sigaction", nullptr, 152 },
	{ "struct sigaction", "sa_flags", 136 },
	{ "FILE", nullptr, 216 },
	{ "struct iovec", nullptr, 16 },
	{ "struct msghdr", nullptr, 56 },
	{ "struct tm", nullptr, 56 },
	{ "struct in6_addr", nullptr, 16 },
	{ "stack_t", nullptr, 24 },
	{ "siginfo_t", nullptr, 128 },
	{ "div_t", nullptr, 8 },
	{ "ldiv_t", nullptr, 16 },
	{ "fpos_t", nullptr, 16 },
	{ "struct linger", nullptr, 8 },
	{ "struct cmsghdr", nullptr, 16 },
	{ "struct ip_mreq", nullptr, 8 }
};

const int32_t typelib::linux_header_check_count = static_cast < int32_t > ( sizeof ( linux_header_checks ) / sizeof ( linux_header_checks [ 0 ] ) );

const char* const typelib::linux_stress_headers [ ] = {
	"stdio.h", "stdlib.h", "string.h", "sys/socket.h", "netinet/in.h", "pthread.h", "signal.h", "sys/stat.h"
};

const int32_t typelib::linux_stress_header_count = static_cast < int32_t > ( sizeof ( linux_stress_headers ) / sizeof ( linux_stress_headers [ 0 ] ) );
