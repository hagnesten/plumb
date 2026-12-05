#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"

namespace analysis {

	constexpr int32_t irp_major_count = 28;

	const wchar_t* irp_major_name ( int32_t major );

	const wchar_t* irp_dispatch_name ( int32_t major );

	const wchar_t* device_type_name ( uint32_t type );

	bool plausible_ioctl ( uint64_t value );

	void describe_ioctl ( uint32_t code, base::writer& out );

}