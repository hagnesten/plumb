#include "platform/embedded/embedded.h"

void* platform::resource_module = nullptr;

#if defined ( _WIN32 )

#include <windows.h>

bool platform::embedded_library ( int32_t index, const uint8_t*& data, uint64_t& size ) {

	data = nullptr;
	size = 0;

	if ( index < 0 || index >= embedded_library_count )
		return false;

	HRSRC found = FindResourceW ( nullptr, MAKEINTRESOURCEW ( embedded_library_base + index ), MAKEINTRESOURCEW ( 10 ) );

	if ( !found )
		return false;

	HGLOBAL loaded = LoadResource ( nullptr, found );
	DWORD length = SizeofResource ( nullptr, found );

	if ( !loaded || !length )
		return false;

	data = static_cast < const uint8_t* > ( LockResource ( loaded ) );
	size = length;

	return data != nullptr;

}

bool platform::embedded_data ( int32_t index, const uint8_t*& data, uint64_t& size ) {

	data = nullptr;
	size = 0;

	if ( index < 0 || index >= embedded_data_count )
		return false;

	HMODULE owner = static_cast < HMODULE > ( resource_module );
	HRSRC found = FindResourceW ( owner, MAKEINTRESOURCEW ( embedded_data_base + index ), MAKEINTRESOURCEW ( 10 ) );
	HGLOBAL loaded = found ? LoadResource ( owner, found ) : nullptr;
	DWORD length = found ? SizeofResource ( owner, found ) : 0;

	if ( !loaded || !length )
		return false;

	data = static_cast < const uint8_t* > ( LockResource ( loaded ) );
	size = length;

	return data != nullptr;

}

#elif defined ( __linux__ )

__asm__ (
	".section .rodata.plumb_typelibs,\"a\"\n"
	".balign 16\n"
	"plumb_typelib_0:\n.incbin \"../assets/typelibs/windows-x86.ptl\"\nplumb_typelib_0_end:\n.balign 16\n"
	"plumb_typelib_1:\n.incbin \"../assets/typelibs/windows-x64.ptl\"\nplumb_typelib_1_end:\n.balign 16\n"
	"plumb_typelib_2:\n.incbin \"../assets/typelibs/linux-x64.ptl\"\nplumb_typelib_2_end:\n.balign 16\n"
	"plumb_typelib_3:\n.incbin \"../assets/typelibs/linux-arm64.ptl\"\nplumb_typelib_3_end:\n.balign 16\n"
	"plumb_typelib_4:\n.incbin \"../assets/typelibs/linux-armhf.ptl\"\nplumb_typelib_4_end:\n.balign 16\n"
	"plumb_typelib_5:\n.incbin \"../assets/typelibs/linux-riscv64.ptl\"\nplumb_typelib_5_end:\n.balign 16\n"
	"plumb_typelib_6:\n.incbin \"../assets/typelibs/android-arm64.ptl\"\nplumb_typelib_6_end:\n.balign 16\n"
	"plumb_typelib_7:\n.incbin \"../assets/typelibs/macos-arm64.ptl\"\nplumb_typelib_7_end:\n.balign 16\n"
	"plumb_typelib_8:\n.incbin \"../assets/typelibs/windows-ddk-x64.ptl\"\nplumb_typelib_8_end:\n.balign 16\n"
	"plumb_typelib_9:\n.incbin \"../assets/typelibs/macos-x64.ptl\"\nplumb_typelib_9_end:\n"
	".globl plumb_typelib_table\n"
	".balign 8\n"
	"plumb_typelib_table:\n"
	".quad plumb_typelib_0, plumb_typelib_0_end, plumb_typelib_1, plumb_typelib_1_end\n"
	".quad plumb_typelib_2, plumb_typelib_2_end, plumb_typelib_3, plumb_typelib_3_end\n"
	".quad plumb_typelib_4, plumb_typelib_4_end, plumb_typelib_5, plumb_typelib_5_end\n"
	".quad plumb_typelib_6, plumb_typelib_6_end, plumb_typelib_7, plumb_typelib_7_end\n"
	".quad plumb_typelib_8, plumb_typelib_8_end, plumb_typelib_9, plumb_typelib_9_end\n"
	".section .rodata.plumb_data,\"a\"\n"
	"plumb_data_0:\n.incbin \"../assets/particles/schema.txt\"\nplumb_data_0_end:\n"
	"plumb_data_1:\n.incbin \"../assets/particles/help.txt\"\nplumb_data_1_end:\n"
	"plumb_data_2:\n.incbin \"../assets/plumb.ico\"\nplumb_data_2_end:\n"
	".globl plumb_data_table\n"
	".balign 8\n"
	"plumb_data_table:\n"
	".quad plumb_data_0, plumb_data_0_end, plumb_data_1, plumb_data_1_end, plumb_data_2, plumb_data_2_end\n"
	".text\n"
);

extern "C" const uint8_t* const plumb_data_table [ ];

bool platform::embedded_data ( int32_t index, const uint8_t*& data, uint64_t& size ) {

	data = nullptr;
	size = 0;

	if ( index < 0 || index >= embedded_data_count )
		return false;

	const uint8_t* start = plumb_data_table [ index * 2 ];
	const uint8_t* end = plumb_data_table [ index * 2 + 1 ];

	if ( !start || end <= start )
		return false;

	data = start;
	size = static_cast < uint64_t > ( end - start );

	return true;

}

extern "C" const uint8_t* const plumb_typelib_table [ ];

bool platform::embedded_library ( int32_t index, const uint8_t*& data, uint64_t& size ) {

	data = nullptr;
	size = 0;

	if ( index < 0 || index >= embedded_library_count )
		return false;

	const uint8_t* start = plumb_typelib_table [ index * 2 ];
	const uint8_t* end = plumb_typelib_table [ index * 2 + 1 ];

	if ( !start || end <= start )
		return false;

	data = start;
	size = static_cast < uint64_t > ( end - start );

	return true;

}

#endif