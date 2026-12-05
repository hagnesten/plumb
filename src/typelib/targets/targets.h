#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace typelib {

	enum class target_kind : uint8_t {

		WINDOWS_X86,
		WINDOWS_X64,
		LINUX_X64,
		LINUX_ARM64,
		LINUX_ARMHF,
		LINUX_RISCV64,
		ANDROID_ARM64,
		MACOS_ARM64,
		WINDOWS_DRIVER_X64,
		MACOS_X64,
		COUNT,

	};

	struct target_info {

		target_kind kind = target_kind::WINDOWS_X64;
		bool msvc = true;
		int32_t pointer_size = 8;
		int32_t long_size = 4;
		int32_t long_double_size = 8;
		int32_t long_double_align = 8;
		int32_t wchar_size = 2;
		bool wchar_signed = false;
		bool char_signed = true;
		int32_t max_align = 16;
		int32_t va_list_size = 8;
		int32_t va_list_align = 8;

	};

	target_info target_details ( target_kind kind );

	extern const char* const target_names [ static_cast < int32_t > ( target_kind::COUNT ) ];

	extern const char windows_common_defines [ ];

	extern const char windows_x64_defines [ ];

	extern const char windows_x86_defines [ ];

	extern const char linux_common_defines [ ];

	extern const char linux_x64_defines [ ];

	extern const char linux_arm64_defines [ ];

	extern const char linux_armhf_defines [ ];

	extern const char linux_riscv64_defines [ ];

	extern const char android_defines [ ];

	extern const char macos_common_defines [ ];

	extern const char macos_arm64_defines [ ];

	extern const char macos_x64_defines [ ];

	extern const char windows_driver_defines [ ];

	const char* target_triplet ( target_kind kind );

	void predefined_text ( target_kind kind, base::list < char >& out );

	bool target_named ( const char* text, target_kind& out );

}