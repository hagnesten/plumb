#include "typelib/targets/targets.h"

const char* const typelib::target_names [ static_cast < int32_t > ( target_kind::COUNT ) ] = {
	"windows-x86", "windows-x64", "linux-x64", "linux-arm64", "linux-armhf", "linux-riscv64", "android-arm64", "macos-arm64", "windows-ddk-x64", "macos-x64"
};

const char typelib::windows_common_defines [ ] =
	"#define _WIN32 1\n"
	"#define _MSC_VER 1944\n"
	"#define _MSC_FULL_VER 194435207\n"
	"#define _MSC_BUILD 0\n"
	"#define _MSC_EXTENSIONS 1\n"
	"#define _MSVC_TRADITIONAL 0\n"
	"#define _INTEGRAL_MAX_BITS 64\n"
	"#define _MT 1\n"
	"#define __STDC_HOSTED__ 1\n";

const char typelib::windows_x64_defines [ ] =
	"#define _WIN64 1\n"
	"#define _M_AMD64 100\n"
	"#define _M_X64 100\n";

const char typelib::windows_x86_defines [ ] =
	"#define _M_IX86 600\n"
	"#define _M_IX86_FP 2\n";

const char typelib::linux_common_defines [ ] =
	"#define __linux__ 1\n"
	"#define __linux 1\n"
	"#define __gnu_linux__ 1\n"
	"#define __unix__ 1\n"
	"#define __unix 1\n"
	"#define __ELF__ 1\n"
	"#define __GNUC__ 15\n"
	"#define __GNUC_MINOR__ 2\n"
	"#define __GNUC_PATCHLEVEL__ 0\n"
	"#define __GNUC_STDC_INLINE__ 1\n"
	"#define __NO_INLINE__ 1\n"
	"#define __VERSION__ \"15.2.0\"\n"
	"#define __STDC__ 1\n"
	"#define __STDC_VERSION__ 201710L\n"
	"#define __STDC_HOSTED__ 1\n"
	"#define __STDC_UTF_16__ 1\n"
	"#define __STDC_UTF_32__ 1\n"
	"#define __STDC_IEC_559__ 1\n"
	"#define __STDC_IEC_559_COMPLEX__ 1\n"
	"#define __STDC_ISO_10646__ 201706L\n"
	"#define _STDC_PREDEF_H 1\n"
	"#define __LP64__ 1\n"
	"#define _LP64 1\n"
	"#define __CHAR_BIT__ 8\n"
	"#define __BIGGEST_ALIGNMENT__ 16\n"
	"#define __ORDER_LITTLE_ENDIAN__ 1234\n"
	"#define __ORDER_BIG_ENDIAN__ 4321\n"
	"#define __ORDER_PDP_ENDIAN__ 3412\n"
	"#define __BYTE_ORDER__ __ORDER_LITTLE_ENDIAN__\n"
	"#define __FLOAT_WORD_ORDER__ __ORDER_LITTLE_ENDIAN__\n"
	"#define __SIZEOF_INT__ 4\n"
	"#define __SIZEOF_LONG__ 8\n"
	"#define __SIZEOF_LONG_LONG__ 8\n"
	"#define __SIZEOF_SHORT__ 2\n"
	"#define __SIZEOF_POINTER__ 8\n"
	"#define __SIZEOF_FLOAT__ 4\n"
	"#define __SIZEOF_DOUBLE__ 8\n"
	"#define __SIZEOF_LONG_DOUBLE__ 16\n"
	"#define __SIZEOF_SIZE_T__ 8\n"
	"#define __SIZEOF_WCHAR_T__ 4\n"
	"#define __SIZEOF_WINT_T__ 4\n"
	"#define __SIZEOF_PTRDIFF_T__ 8\n"
	"#define __SIZEOF_INT128__ 16\n"
	"#define __SIZE_TYPE__ long unsigned int\n"
	"#define __PTRDIFF_TYPE__ long int\n"
	"#define __WINT_TYPE__ unsigned int\n"
	"#define __INTMAX_TYPE__ long int\n"
	"#define __UINTMAX_TYPE__ long unsigned int\n"
	"#define __CHAR8_TYPE__ unsigned char\n"
	"#define __CHAR16_TYPE__ short unsigned int\n"
	"#define __CHAR32_TYPE__ unsigned int\n"
	"#define __INT8_TYPE__ signed char\n"
	"#define __INT16_TYPE__ short int\n"
	"#define __INT32_TYPE__ int\n"
	"#define __INT64_TYPE__ long int\n"
	"#define __UINT8_TYPE__ unsigned char\n"
	"#define __UINT16_TYPE__ short unsigned int\n"
	"#define __UINT32_TYPE__ unsigned int\n"
	"#define __UINT64_TYPE__ long unsigned int\n"
	"#define __INTPTR_TYPE__ long int\n"
	"#define __UINTPTR_TYPE__ long unsigned int\n"
	"#define __SCHAR_MAX__ 0x7f\n"
	"#define __SHRT_MAX__ 0x7fff\n"
	"#define __INT_MAX__ 0x7fffffff\n"
	"#define __LONG_MAX__ 0x7fffffffffffffffL\n"
	"#define __LONG_LONG_MAX__ 0x7fffffffffffffffLL\n"
	"#define __INTMAX_MAX__ 0x7fffffffffffffffL\n"
	"#define __UINTMAX_MAX__ 0xffffffffffffffffUL\n"
	"#define __SIZE_MAX__ 0xffffffffffffffffUL\n"
	"#define __PTRDIFF_MAX__ 0x7fffffffffffffffL\n"
	"#define __INTPTR_MAX__ 0x7fffffffffffffffL\n"
	"#define __UINTPTR_MAX__ 0xffffffffffffffffUL\n"
	"#define __WINT_MAX__ 0xffffffffU\n"
	"#define __WINT_MIN__ 0U\n"
	"#define __INT8_MAX__ 0x7f\n"
	"#define __INT16_MAX__ 0x7fff\n"
	"#define __INT32_MAX__ 0x7fffffff\n"
	"#define __INT64_MAX__ 0x7fffffffffffffffL\n"
	"#define __UINT8_MAX__ 0xff\n"
	"#define __UINT16_MAX__ 0xffff\n"
	"#define __UINT32_MAX__ 0xffffffffU\n"
	"#define __UINT64_MAX__ 0xffffffffffffffffUL\n"
	"#define __INT8_C(c) c\n"
	"#define __INT16_C(c) c\n"
	"#define __INT32_C(c) c\n"
	"#define __INT64_C(c) c ## L\n"
	"#define __UINT8_C(c) c\n"
	"#define __UINT16_C(c) c\n"
	"#define __UINT32_C(c) c ## U\n"
	"#define __UINT64_C(c) c ## UL\n"
	"#define __INTMAX_C(c) c ## L\n"
	"#define __UINTMAX_C(c) c ## UL\n"
	"#define __INT_WIDTH__ 32\n"
	"#define __LONG_WIDTH__ 64\n"
	"#define __SCHAR_WIDTH__ 8\n"
	"#define __SHRT_WIDTH__ 16\n"
	"#define __PTRDIFF_WIDTH__ 64\n"
	"#define __SIZE_WIDTH__ 64\n"
	"#define __WCHAR_WIDTH__ 32\n"
	"#define __WINT_WIDTH__ 32\n"
	"#define __INTMAX_WIDTH__ 64\n"
	"#define __INTPTR_WIDTH__ 64\n"
	"#define __REGISTER_PREFIX__\n"
	"#define __USER_LABEL_PREFIX__\n"
	"#define __GCC_IEC_559 2\n"
	"#define __GCC_IEC_559_COMPLEX 2\n"
	"#define __GCC_HAVE_DWARF2_CFI_ASM 1\n"
	"#define __PRAGMA_REDEFINE_EXTNAME 1\n"
	"#define __FINITE_MATH_ONLY__ 0\n"
	"#define __GXX_ABI_VERSION 1020\n"
	"#define __DECIMAL_DIG__ 21\n"
	"#define __FLT_EVAL_METHOD__ 0\n"
	"#define __FLT_RADIX__ 2\n";

const char typelib::linux_x64_defines [ ] =
	"#define __x86_64__ 1\n"
	"#define __x86_64 1\n"
	"#define __amd64__ 1\n"
	"#define __amd64 1\n"
	"#define __k8 1\n"
	"#define __k8__ 1\n"
	"#define __code_model_small__ 1\n"
	"#define __MMX__ 1\n"
	"#define __SSE__ 1\n"
	"#define __SSE2__ 1\n"
	"#define __FXSR__ 1\n"
	"#define __SSE_MATH__ 1\n"
	"#define __SSE2_MATH__ 1\n"
	"#define __SIZEOF_FLOAT80__ 16\n"
	"#define __SIZEOF_FLOAT128__ 16\n"
	"#define __WCHAR_TYPE__ int\n"
	"#define __WCHAR_MAX__ 0x7fffffff\n"
	"#define __WCHAR_MIN__ (-__WCHAR_MAX__ - 1)\n";

const char typelib::linux_arm64_defines [ ] =
	"#define __aarch64__ 1\n"
	"#define __AARCH64EL__ 1\n"
	"#define __ARM_64BIT_STATE 1\n"
	"#define __ARM_ARCH 8\n"
	"#define __ARM_ARCH_ISA_A64 1\n"
	"#define __ARM_PCS_AAPCS64 1\n"
	"#define __ARM_SIZEOF_WCHAR_T 4\n"
	"#define __ARM_SIZEOF_MINIMAL_ENUM 4\n"
	"#define __ARM_FP 14\n"
	"#define __CHAR_UNSIGNED__ 1\n"
	"#define __WCHAR_TYPE__ unsigned int\n"
	"#define __WCHAR_MAX__ 0xffffffffU\n"
	"#define __WCHAR_MIN__ 0U\n";

const char typelib::linux_armhf_defines [ ] =
	"#undef __LP64__\n"
	"#undef _LP64\n"
	"#undef __SIZEOF_INT128__\n"
	"#undef __SIZEOF_LONG__\n"
	"#define __SIZEOF_LONG__ 4\n"
	"#undef __SIZEOF_POINTER__\n"
	"#define __SIZEOF_POINTER__ 4\n"
	"#undef __SIZEOF_LONG_DOUBLE__\n"
	"#define __SIZEOF_LONG_DOUBLE__ 8\n"
	"#undef __SIZEOF_SIZE_T__\n"
	"#define __SIZEOF_SIZE_T__ 4\n"
	"#undef __SIZEOF_PTRDIFF_T__\n"
	"#define __SIZEOF_PTRDIFF_T__ 4\n"
	"#undef __SIZE_TYPE__\n"
	"#define __SIZE_TYPE__ unsigned int\n"
	"#undef __PTRDIFF_TYPE__\n"
	"#define __PTRDIFF_TYPE__ int\n"
	"#undef __INTMAX_TYPE__\n"
	"#define __INTMAX_TYPE__ long long int\n"
	"#undef __UINTMAX_TYPE__\n"
	"#define __UINTMAX_TYPE__ long long unsigned int\n"
	"#undef __INT64_TYPE__\n"
	"#define __INT64_TYPE__ long long int\n"
	"#undef __UINT64_TYPE__\n"
	"#define __UINT64_TYPE__ long long unsigned int\n"
	"#undef __INTPTR_TYPE__\n"
	"#define __INTPTR_TYPE__ int\n"
	"#undef __UINTPTR_TYPE__\n"
	"#define __UINTPTR_TYPE__ unsigned int\n"
	"#undef __LONG_MAX__\n"
	"#define __LONG_MAX__ 0x7fffffffL\n"
	"#undef __INTMAX_MAX__\n"
	"#define __INTMAX_MAX__ 0x7fffffffffffffffLL\n"
	"#undef __UINTMAX_MAX__\n"
	"#define __UINTMAX_MAX__ 0xffffffffffffffffULL\n"
	"#undef __SIZE_MAX__\n"
	"#define __SIZE_MAX__ 0xffffffffU\n"
	"#undef __PTRDIFF_MAX__\n"
	"#define __PTRDIFF_MAX__ 0x7fffffff\n"
	"#undef __INTPTR_MAX__\n"
	"#define __INTPTR_MAX__ 0x7fffffff\n"
	"#undef __UINTPTR_MAX__\n"
	"#define __UINTPTR_MAX__ 0xffffffffU\n"
	"#undef __INT64_MAX__\n"
	"#define __INT64_MAX__ 0x7fffffffffffffffLL\n"
	"#undef __UINT64_MAX__\n"
	"#define __UINT64_MAX__ 0xffffffffffffffffULL\n"
	"#undef __INT64_C\n"
	"#define __INT64_C(c) c ## LL\n"
	"#undef __UINT64_C\n"
	"#define __UINT64_C(c) c ## ULL\n"
	"#undef __INTMAX_C\n"
	"#define __INTMAX_C(c) c ## LL\n"
	"#undef __UINTMAX_C\n"
	"#define __UINTMAX_C(c) c ## ULL\n"
	"#undef __LONG_WIDTH__\n"
	"#define __LONG_WIDTH__ 32\n"
	"#undef __PTRDIFF_WIDTH__\n"
	"#define __PTRDIFF_WIDTH__ 32\n"
	"#undef __SIZE_WIDTH__\n"
	"#define __SIZE_WIDTH__ 32\n"
	"#undef __INTPTR_WIDTH__\n"
	"#define __INTPTR_WIDTH__ 32\n"
	"#undef __BIGGEST_ALIGNMENT__\n"
	"#define __BIGGEST_ALIGNMENT__ 8\n"
	"#define __arm__ 1\n"
	"#define __ARM_ARCH 7\n"
	"#define __ARM_ARCH_7A__ 1\n"
	"#define __ARM_ARCH_PROFILE 65\n"
	"#define __ARM_EABI__ 1\n"
	"#define __ARM_PCS_VFP 1\n"
	"#define __VFP_FP__ 1\n"
	"#define __ARM_FP 12\n"
	"#define __ARMEL__ 1\n"
	"#define __ARM_SIZEOF_WCHAR_T 4\n"
	"#define __ARM_SIZEOF_MINIMAL_ENUM 4\n"
	"#define __CHAR_UNSIGNED__ 1\n"
	"#define __WCHAR_TYPE__ unsigned int\n"
	"#define __WCHAR_MAX__ 0xffffffffU\n"
	"#define __WCHAR_MIN__ 0U\n";

const char typelib::linux_riscv64_defines [ ] =
	"#define __riscv 1\n"
	"#define __riscv_xlen 64\n"
	"#define __riscv_flen 64\n"
	"#define __riscv_float_abi_double 1\n"
	"#define __riscv_atomic 1\n"
	"#define __riscv_mul 1\n"
	"#define __riscv_div 1\n"
	"#define __riscv_muldiv 1\n"
	"#define __riscv_fdiv 1\n"
	"#define __riscv_fsqrt 1\n"
	"#define __riscv_compressed 1\n"
	"#define __riscv_cmodel_medany 1\n"
	"#define __CHAR_UNSIGNED__ 1\n"
	"#define __WCHAR_TYPE__ int\n"
	"#define __WCHAR_MAX__ 0x7fffffff\n"
	"#define __WCHAR_MIN__ (-__WCHAR_MAX__ - 1)\n";

const char typelib::android_defines [ ] =
	"#define __ANDROID__ 1\n"
	"#define __ANDROID_API__ 35\n"
	"#define __ANDROID_MIN_SDK_VERSION__ 35\n"
	"#define __clang__ 1\n"
	"#define __clang_major__ 19\n"
	"#define __clang_minor__ 0\n"
	"#define __clang_patchlevel__ 0\n"
	"#define _Nonnull\n"
	"#define _Nullable\n"
	"#define _Null_unspecified\n"
	"#define _Nullable_result\n";

const char typelib::macos_common_defines [ ] =
	"#define __APPLE__ 1\n"
	"#define __APPLE_CC__ 6000\n"
	"#define __MACH__ 1\n"
	"#define __clang__ 1\n"
	"#define __clang_major__ 17\n"
	"#define __clang_minor__ 0\n"
	"#define __clang_patchlevel__ 0\n"
	"#define __GNUC__ 4\n"
	"#define __GNUC_MINOR__ 2\n"
	"#define __GNUC_PATCHLEVEL__ 1\n"
	"#define __STDC__ 1\n"
	"#define __STDC_VERSION__ 201710L\n"
	"#define __STDC_HOSTED__ 1\n"
	"#define __LP64__ 1\n"
	"#define _LP64 1\n"
	"#define __CHAR_BIT__ 8\n"
	"#define __ORDER_LITTLE_ENDIAN__ 1234\n"
	"#define __ORDER_BIG_ENDIAN__ 4321\n"
	"#define __BYTE_ORDER__ __ORDER_LITTLE_ENDIAN__\n"
	"#define __LITTLE_ENDIAN__ 1\n"
	"#define __SIZEOF_INT__ 4\n"
	"#define __SIZEOF_LONG__ 8\n"
	"#define __SIZEOF_LONG_LONG__ 8\n"
	"#define __SIZEOF_SHORT__ 2\n"
	"#define __SIZEOF_POINTER__ 8\n"
	"#define __SIZEOF_FLOAT__ 4\n"
	"#define __SIZEOF_DOUBLE__ 8\n"
	"#define __SIZEOF_SIZE_T__ 8\n"
	"#define __SIZEOF_WCHAR_T__ 4\n"
	"#define __SIZEOF_WINT_T__ 4\n"
	"#define __SIZEOF_PTRDIFF_T__ 8\n"
	"#define __SIZEOF_INT128__ 16\n"
	"#define __SIZE_TYPE__ long unsigned int\n"
	"#define __PTRDIFF_TYPE__ long int\n"
	"#define __WCHAR_TYPE__ int\n"
	"#define __WINT_TYPE__ int\n"
	"#define __INTMAX_TYPE__ long int\n"
	"#define __UINTMAX_TYPE__ long unsigned int\n"
	"#define __INT8_TYPE__ signed char\n"
	"#define __INT16_TYPE__ short\n"
	"#define __INT32_TYPE__ int\n"
	"#define __INT64_TYPE__ long long int\n"
	"#define __UINT8_TYPE__ unsigned char\n"
	"#define __UINT16_TYPE__ unsigned short\n"
	"#define __UINT32_TYPE__ unsigned int\n"
	"#define __UINT64_TYPE__ long long unsigned int\n"
	"#define __INTPTR_TYPE__ long int\n"
	"#define __UINTPTR_TYPE__ long unsigned int\n"
	"#define __WCHAR_MAX__ 2147483647\n"
	"#define __WCHAR_MIN__ (-2147483647-1)\n"
	"#define __SCHAR_MAX__ 127\n"
	"#define __SHRT_MAX__ 32767\n"
	"#define __INT_MAX__ 2147483647\n"
	"#define __LONG_MAX__ 9223372036854775807L\n"
	"#define __LONG_LONG_MAX__ 9223372036854775807LL\n"
	"#define __USER_LABEL_PREFIX__ _\n"
	"#define __FLT_EVAL_METHOD__ 0\n"
	"#define __FLT_RADIX__ 2\n"
	"#define __FINITE_MATH_ONLY__ 0\n"
	"#define __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ 140000\n"
	"#define __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ 140000\n"
	"#define __DYNAMIC__ 1\n"
	"#define __PIC__ 2\n"
	"#define _Nonnull\n"
	"#define _Nullable\n"
	"#define _Null_unspecified\n"
	"#define _Nullable_result\n";

const char typelib::macos_arm64_defines [ ] =
	"#define __aarch64__ 1\n"
	"#define __arm64__ 1\n"
	"#define __arm64 1\n"
	"#define __AARCH64EL__ 1\n"
	"#define __ARM_64BIT_STATE 1\n"
	"#define __ARM_ARCH 8\n"
	"#define __ARM_ARCH_ISA_A64 1\n"
	"#define __ARM_PCS_AAPCS64 1\n"
	"#define __SIZEOF_LONG_DOUBLE__ 8\n";

const char typelib::macos_x64_defines [ ] =
	"#define __x86_64__ 1\n"
	"#define __x86_64 1\n"
	"#define __amd64__ 1\n"
	"#define __amd64 1\n"
	"#define __MMX__ 1\n"
	"#define __SSE__ 1\n"
	"#define __SSE2__ 1\n"
	"#define __SSE3__ 1\n"
	"#define __SSSE3__ 1\n"
	"#define __SSE4_1__ 1\n"
	"#define __SSE_MATH__ 1\n"
	"#define __SSE2_MATH__ 1\n"
	"#define __SIZEOF_LONG_DOUBLE__ 16\n";

const char typelib::windows_driver_defines [ ] =
	"#define _AMD64_ 1\n"
	"#define _KERNEL_MODE 1\n"
	"#define NTDDI_VERSION 0x0A000010\n"
	"#define _WIN32_WINNT 0x0A00\n"
	"#define WINVER 0x0A00\n"
	"#define POOL_NX_OPTIN 1\n";

const char* typelib::target_triplet ( target_kind kind ) {

	switch ( kind ) {

		case target_kind::LINUX_X64: return "x86_64-linux-gnu";
		case target_kind::LINUX_ARM64: return "aarch64-linux-gnu";
		case target_kind::LINUX_ARMHF: return "arm-linux-gnueabihf";
		case target_kind::LINUX_RISCV64: return "riscv64-linux-gnu";
		case target_kind::ANDROID_ARM64: return "aarch64-linux-android";
		default: return "";

	}

}

typelib::target_info typelib::target_details ( target_kind kind ) {

	target_info out;

	out.kind = kind;

	switch ( kind ) {

		case target_kind::WINDOWS_X86:

			out.msvc = true;
			out.pointer_size = 4;
			out.long_size = 4;
			out.long_double_size = 8;
			out.long_double_align = 8;
			out.wchar_size = 2;
			out.wchar_signed = false;
			out.char_signed = true;
			out.va_list_size = 4;
			out.va_list_align = 4;
			break;

		case target_kind::LINUX_X64:

			out.msvc = false;
			out.pointer_size = 8;
			out.long_size = 8;
			out.long_double_size = 16;
			out.long_double_align = 16;
			out.wchar_size = 4;
			out.wchar_signed = true;
			out.char_signed = true;
			out.va_list_size = 24;
			out.va_list_align = 8;
			break;

		case target_kind::LINUX_ARM64:
		case target_kind::ANDROID_ARM64:

			out.msvc = false;
			out.pointer_size = 8;
			out.long_size = 8;
			out.long_double_size = 16;
			out.long_double_align = 16;
			out.wchar_size = 4;
			out.wchar_signed = false;
			out.char_signed = false;
			out.va_list_size = 32;
			out.va_list_align = 8;
			break;

		case target_kind::LINUX_ARMHF:

			out.msvc = false;
			out.pointer_size = 4;
			out.long_size = 4;
			out.long_double_size = 8;
			out.long_double_align = 8;
			out.wchar_size = 4;
			out.wchar_signed = false;
			out.char_signed = false;
			out.max_align = 8;
			out.va_list_size = 4;
			out.va_list_align = 4;
			break;

		case target_kind::LINUX_RISCV64:

			out.msvc = false;
			out.pointer_size = 8;
			out.long_size = 8;
			out.long_double_size = 16;
			out.long_double_align = 16;
			out.wchar_size = 4;
			out.wchar_signed = true;
			out.char_signed = false;
			out.va_list_size = 8;
			out.va_list_align = 8;
			break;

		case target_kind::MACOS_ARM64:

			out.msvc = false;
			out.pointer_size = 8;
			out.long_size = 8;
			out.long_double_size = 8;
			out.long_double_align = 8;
			out.wchar_size = 4;
			out.wchar_signed = true;
			out.char_signed = true;
			out.va_list_size = 8;
			out.va_list_align = 8;
			break;

		case target_kind::MACOS_X64:

			out.msvc = false;
			out.pointer_size = 8;
			out.long_size = 8;
			out.long_double_size = 16;
			out.long_double_align = 16;
			out.wchar_size = 4;
			out.wchar_signed = true;
			out.char_signed = true;
			out.va_list_size = 24;
			out.va_list_align = 8;
			break;

		default:

			out.msvc = true;
			out.pointer_size = 8;
			out.long_size = 4;
			out.long_double_size = 8;
			out.long_double_align = 8;
			out.wchar_size = 2;
			out.wchar_signed = false;
			out.char_signed = true;
			out.va_list_size = 8;
			out.va_list_align = 8;
			break;

	}

	return out;

}

void typelib::predefined_text ( target_kind kind, base::list < char >& out ) {

	auto put = [ & ] ( const char* text ) {

		for ( ; *text; text++ )
			out.push ( *text );

	};

	switch ( kind ) {

		case target_kind::WINDOWS_X86:

			put ( windows_common_defines );
			put ( windows_x86_defines );
			break;

		case target_kind::LINUX_X64:

			put ( linux_common_defines );
			put ( linux_x64_defines );
			break;

		case target_kind::LINUX_ARM64:

			put ( linux_common_defines );
			put ( linux_arm64_defines );
			break;

		case target_kind::LINUX_ARMHF:

			put ( linux_common_defines );
			put ( linux_armhf_defines );
			break;

		case target_kind::LINUX_RISCV64:

			put ( linux_common_defines );
			put ( linux_riscv64_defines );
			break;

		case target_kind::ANDROID_ARM64:

			put ( linux_common_defines );
			put ( linux_arm64_defines );
			put ( android_defines );
			break;

		case target_kind::MACOS_ARM64:

			put ( macos_common_defines );
			put ( macos_arm64_defines );
			break;

		case target_kind::MACOS_X64:

			put ( macos_common_defines );
			put ( macos_x64_defines );
			break;

		case target_kind::WINDOWS_DRIVER_X64:

			put ( windows_common_defines );
			put ( windows_x64_defines );
			put ( windows_driver_defines );
			break;

		default:

			put ( windows_common_defines );
			put ( windows_x64_defines );
			break;

	}

}

bool typelib::target_named ( const char* text, target_kind& out ) {

	for ( int32_t i = 0; i < static_cast < int32_t > ( target_kind::COUNT ); i++ ) {

		const char* name = target_names [ i ];
		int32_t k = 0;

		while ( name [ k ] && name [ k ] == text [ k ] )
			k++;

		if ( !name [ k ] && !text [ k ] ) {

			out = static_cast < target_kind > ( i );

			return true;

		}

	}

	return false;

}