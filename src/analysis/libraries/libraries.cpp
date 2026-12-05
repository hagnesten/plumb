#include "analysis/libraries/libraries.h"
#include "base/strings/strings.h"

bool analysis::android_binary ( const loader::binary& file ) {

	for ( const loader::section& item : file.sections ) {

		if ( base::same_text ( item.name, L".note.android.ident" ) )
			return true;

	}

	const wchar_t* markers [ 4 ] = { L"libc.so", L"liblog.so", L"libandroid.so", L"libdl.so" };

	for ( const loader::module& item : file.modules ) {

		for ( const wchar_t* marker : markers ) {

			if ( base::compare_folded ( item.name.get ( ), marker ) == 0 )
				return true;

		}

	}

	return false;

}

bool analysis::driver_binary ( const loader::binary& file ) {

	if ( file.subsystem == 1 )
		return true;

	for ( const loader::module& item : file.modules ) {

		if ( base::compare_folded ( item.name.get ( ), L"ntoskrnl.exe" ) == 0 || base::compare_folded ( item.name.get ( ), L"hal.dll" ) == 0 || base::compare_folded ( item.name.get ( ), L"fltmgr.sys" ) == 0 )
			return true;

	}

	return false;

}

int32_t analysis::library_order ( const loader::binary& file, typelib::target_kind* out, int32_t room ) {

	int32_t count = 0;

	auto put = [ & ] ( typelib::target_kind kind ) {

		if ( count < room )
			out [ count++ ] = kind;

	};

	bool elf = file.type == loader::format::ELF32 || file.type == loader::format::ELF64;
	bool macho = file.type == loader::format::MACHO32 || file.type == loader::format::MACHO64;

	if ( elf ) {

		if ( file.arch == loader::machine::ARM64 ) {

			if ( android_binary ( file ) )
				put ( typelib::target_kind::ANDROID_ARM64 );

			put ( typelib::target_kind::LINUX_ARM64 );

		} else if ( file.arch == loader::machine::ARM )
			put ( typelib::target_kind::LINUX_ARMHF );
		else if ( file.arch == loader::machine::RISCV && file.wide ( ) )
			put ( typelib::target_kind::LINUX_RISCV64 );

		put ( typelib::target_kind::LINUX_X64 );

		return count;

	}

	if ( macho ) {

		if ( file.arch == loader::machine::ARM64 ) {

			put ( typelib::target_kind::MACOS_ARM64 );
			put ( typelib::target_kind::LINUX_ARM64 );

		} else if ( file.arch == loader::machine::X64 )
			put ( typelib::target_kind::MACOS_X64 );

		put ( typelib::target_kind::LINUX_X64 );

		return count;

	}

	if ( file.arch == loader::machine::X86 ) {

		put ( typelib::target_kind::WINDOWS_X86 );

		return count;

	}

	if ( driver_binary ( file ) )
		put ( typelib::target_kind::WINDOWS_DRIVER_X64 );

	put ( typelib::target_kind::WINDOWS_X64 );

	return count;

}