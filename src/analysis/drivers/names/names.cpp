#include "analysis/drivers/names/names.h"

const wchar_t* analysis::irp_major_name ( int32_t major ) {

	static const wchar_t* const names [ irp_major_count ] = {
		L"IRP_MJ_CREATE", L"IRP_MJ_CREATE_NAMED_PIPE", L"IRP_MJ_CLOSE", L"IRP_MJ_READ", L"IRP_MJ_WRITE", L"IRP_MJ_QUERY_INFORMATION", L"IRP_MJ_SET_INFORMATION",
		L"IRP_MJ_QUERY_EA", L"IRP_MJ_SET_EA", L"IRP_MJ_FLUSH_BUFFERS", L"IRP_MJ_QUERY_VOLUME_INFORMATION", L"IRP_MJ_SET_VOLUME_INFORMATION", L"IRP_MJ_DIRECTORY_CONTROL",
		L"IRP_MJ_FILE_SYSTEM_CONTROL", L"IRP_MJ_DEVICE_CONTROL", L"IRP_MJ_INTERNAL_DEVICE_CONTROL", L"IRP_MJ_SHUTDOWN", L"IRP_MJ_LOCK_CONTROL", L"IRP_MJ_CLEANUP",
		L"IRP_MJ_CREATE_MAILSLOT", L"IRP_MJ_QUERY_SECURITY", L"IRP_MJ_SET_SECURITY", L"IRP_MJ_POWER", L"IRP_MJ_SYSTEM_CONTROL", L"IRP_MJ_DEVICE_CHANGE",
		L"IRP_MJ_QUERY_QUOTA", L"IRP_MJ_SET_QUOTA", L"IRP_MJ_PNP" };

	return major >= 0 && major < irp_major_count ? names [ major ] : L"IRP_MJ_?";

}

const wchar_t* analysis::irp_dispatch_name ( int32_t major ) {

	static const wchar_t* const names [ irp_major_count ] = {
		L"DispatchCreate", L"DispatchCreateNamedPipe", L"DispatchClose", L"DispatchRead", L"DispatchWrite", L"DispatchQueryInformation", L"DispatchSetInformation",
		L"DispatchQueryEa", L"DispatchSetEa", L"DispatchFlushBuffers", L"DispatchQueryVolumeInformation", L"DispatchSetVolumeInformation", L"DispatchDirectoryControl",
		L"DispatchFileSystemControl", L"DispatchDeviceControl", L"DispatchInternalDeviceControl", L"DispatchShutdown", L"DispatchLockControl", L"DispatchCleanup",
		L"DispatchCreateMailslot", L"DispatchQuerySecurity", L"DispatchSetSecurity", L"DispatchPower", L"DispatchSystemControl", L"DispatchDeviceChange",
		L"DispatchQueryQuota", L"DispatchSetQuota", L"DispatchPnp" };

	return major >= 0 && major < irp_major_count ? names [ major ] : L"Dispatch";

}

const wchar_t* analysis::device_type_name ( uint32_t type ) {

	static const wchar_t* const names [ 0x5C ] = {
		nullptr, L"FILE_DEVICE_BEEP", L"FILE_DEVICE_CD_ROM", L"FILE_DEVICE_CD_ROM_FILE_SYSTEM", L"FILE_DEVICE_CONTROLLER", L"FILE_DEVICE_DATALINK", L"FILE_DEVICE_DFS", L"FILE_DEVICE_DISK",
		L"FILE_DEVICE_DISK_FILE_SYSTEM", L"FILE_DEVICE_FILE_SYSTEM", L"FILE_DEVICE_INPORT_PORT", L"FILE_DEVICE_KEYBOARD", L"FILE_DEVICE_MAILSLOT", L"FILE_DEVICE_MIDI_IN", L"FILE_DEVICE_MIDI_OUT", L"FILE_DEVICE_MOUSE",
		L"FILE_DEVICE_MULTI_UNC_PROVIDER", L"FILE_DEVICE_NAMED_PIPE", L"FILE_DEVICE_NETWORK", L"FILE_DEVICE_NETWORK_BROWSER", L"FILE_DEVICE_NETWORK_FILE_SYSTEM", L"FILE_DEVICE_NULL", L"FILE_DEVICE_PARALLEL_PORT", L"FILE_DEVICE_PHYSICAL_NETCARD",
		L"FILE_DEVICE_PRINTER", L"FILE_DEVICE_SCANNER", L"FILE_DEVICE_SERIAL_MOUSE_PORT", L"FILE_DEVICE_SERIAL_PORT", L"FILE_DEVICE_SCREEN", L"FILE_DEVICE_SOUND", L"FILE_DEVICE_STREAMS", L"FILE_DEVICE_TAPE",
		L"FILE_DEVICE_TAPE_FILE_SYSTEM", L"FILE_DEVICE_TRANSPORT", L"FILE_DEVICE_UNKNOWN", L"FILE_DEVICE_VIDEO", L"FILE_DEVICE_VIRTUAL_DISK", L"FILE_DEVICE_WAVE_IN", L"FILE_DEVICE_WAVE_OUT", L"FILE_DEVICE_8042_PORT",
		L"FILE_DEVICE_NETWORK_REDIRECTOR", L"FILE_DEVICE_BATTERY", L"FILE_DEVICE_BUS_EXTENDER", L"FILE_DEVICE_MODEM", L"FILE_DEVICE_VDM", L"FILE_DEVICE_MASS_STORAGE", L"FILE_DEVICE_SMB", L"FILE_DEVICE_KS",
		L"FILE_DEVICE_CHANGER", L"FILE_DEVICE_SMARTCARD", L"FILE_DEVICE_ACPI", L"FILE_DEVICE_DVD", L"FILE_DEVICE_FULLSCREEN_VIDEO", L"FILE_DEVICE_DFS_FILE_SYSTEM", L"FILE_DEVICE_DFS_VOLUME", L"FILE_DEVICE_SERENUM",
		L"FILE_DEVICE_TERMSRV", L"FILE_DEVICE_KSEC", L"FILE_DEVICE_FIPS", L"FILE_DEVICE_INFINIBAND", nullptr, nullptr, L"FILE_DEVICE_VMBUS", L"FILE_DEVICE_CRYPT_PROVIDER",
		L"FILE_DEVICE_WPD", L"FILE_DEVICE_BLUETOOTH", L"FILE_DEVICE_MT_COMPOSITE", L"FILE_DEVICE_MT_TRANSPORT", L"FILE_DEVICE_BIOMETRIC", L"FILE_DEVICE_PMI", L"FILE_DEVICE_EHSTOR", L"FILE_DEVICE_DEVAPI",
		L"FILE_DEVICE_GPIO", L"FILE_DEVICE_USBEX", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
		L"FILE_DEVICE_CONSOLE", L"FILE_DEVICE_NFP", L"FILE_DEVICE_SYSENV", L"FILE_DEVICE_VIRTUAL_BLOCK", L"FILE_DEVICE_POINT_OF_SERVICE", L"FILE_DEVICE_STORAGE_REPLICATION", L"FILE_DEVICE_TRUST_ENV", L"FILE_DEVICE_UCM",
		L"FILE_DEVICE_UCMTCPCI", L"FILE_DEVICE_PERSISTENT_MEMORY", L"FILE_DEVICE_NVDIMM", L"FILE_DEVICE_HOLOGRAPHIC" };

	if ( type == 0x6D )
		return L"MOUNTMGRCONTROLTYPE";

	if ( type == 0x4D )
		return L"MOUNTDEVCONTROLTYPE";

	return type < 0x5C ? names [ type ] : nullptr;

}

bool analysis::plausible_ioctl ( uint64_t value ) {

	if ( value < 0x10000 || value > 0xFFFFFFFFull )
		return false;

	uint32_t type = static_cast < uint32_t > ( value >> 16 );
	uint32_t function = static_cast < uint32_t > ( ( value >> 2 ) & 0xFFF );

	if ( type >= 0x8000 )
		return type < 0xFF00 && function != 0xFFF;

	return device_type_name ( type ) != nullptr;

}

void analysis::describe_ioctl ( uint32_t code, base::writer& out ) {

	static const wchar_t* const methods [ 4 ] = { L"METHOD_BUFFERED", L"METHOD_IN_DIRECT", L"METHOD_OUT_DIRECT", L"METHOD_NEITHER" };
	static const wchar_t* const access [ 4 ] = { L"FILE_ANY_ACCESS", L"FILE_READ_ACCESS", L"FILE_WRITE_ACCESS", L"FILE_READ_ACCESS | FILE_WRITE_ACCESS" };
	uint32_t type = code >> 16;
	const wchar_t* type_name = device_type_name ( type );

	out.add ( L"IOCTL 0x" ).hex ( code ).add ( L": CTL_CODE(" );

	if ( type_name )
		out.add ( type_name );
	else
		out.add ( L"0x" ).hex ( type );

	out.add ( L", 0x" ).hex ( ( code >> 2 ) & 0xFFF ).add ( L", " ).add ( methods [ code & 3 ] ).add ( L", " ).add ( access [ ( code >> 14 ) & 3 ] ).add ( L")" );

}