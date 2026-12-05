#ifdef PLUMB_HARNESS

#include "analysis/drivers/tests/tests.h"
#include "analysis/drivers/names/names.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t analysis::drivers_self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"drivers fail " ).add ( what ).add ( L"\n" );

	};

	base::writer text;

	verify ( base::same_text ( irp_major_name ( 0x0E ), L"IRP_MJ_DEVICE_CONTROL" ) && base::same_text ( irp_major_name ( 0x1B ), L"IRP_MJ_PNP" ) && base::same_text ( irp_dispatch_name ( 0 ), L"DispatchCreate" ), L"major function names" );
	verify ( base::same_text ( device_type_name ( 0x22 ), L"FILE_DEVICE_UNKNOWN" ) && base::same_text ( device_type_name ( 0x2D ), L"FILE_DEVICE_MASS_STORAGE" ) && base::same_text ( device_type_name ( 0x50 ), L"FILE_DEVICE_CONSOLE" ) && base::same_text ( device_type_name ( 0x5B ), L"FILE_DEVICE_HOLOGRAPHIC" ) && !device_type_name ( 0x3C ) && base::same_text ( device_type_name ( 0x6D ), L"MOUNTMGRCONTROLTYPE" ) && !device_type_name ( 0x70 ), L"device types" );
	verify ( plausible_ioctl ( 0x222003 ) && plausible_ioctl ( 0x2D1400 ) && plausible_ioctl ( 0x80002000 ) && !plausible_ioctl ( 0x1000 ) && !plausible_ioctl ( 0x3C0000 ) && !plausible_ioctl ( 0x100000000ull ) && !plausible_ioctl ( 0xFFFFFFA0 ), L"plausible codes" );

	describe_ioctl ( 0x222003, text );
	verify ( base::same_text ( text.text ( ), L"IOCTL 0x222003: CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_NEITHER, FILE_ANY_ACCESS)" ), L"describe unknown device code" );

	text.clear ( );
	describe_ioctl ( 0x2D1400, text );
	verify ( base::same_text ( text.text ( ), L"IOCTL 0x2D1400: CTL_CODE(FILE_DEVICE_MASS_STORAGE, 0x500, METHOD_BUFFERED, FILE_ANY_ACCESS)" ), L"describe storage query" );

	text.clear ( );
	describe_ioctl ( 0x8000E00A, text );
	verify ( base::same_text ( text.text ( ), L"IOCTL 0x8000E00A: CTL_CODE(0x8000, 0x802, METHOD_OUT_DIRECT, FILE_READ_ACCESS | FILE_WRITE_ACCESS)" ), L"describe vendor code" );

	base::writer line;

	line.add ( notes.text ( ) ).add ( L"drivers: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return failed;

}

#endif