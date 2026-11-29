#pragma once

#include "loader/minidump/reader/reader.h"
#include "loader/crash/image/image.h"

namespace loader {

	struct minidump_status {

		uint32_t code;
		const wchar_t* name;
		const wchar_t* meaning;

	};

	extern const minidump_status minidump_statuses [ ];

	extern const int32_t minidump_status_count;

	const minidump_status* minidump_status_of ( uint32_t code );

	bool minidump_read_exception ( const minidump_reader& r, machine arch, crash_image& image );

	void minidump_describe_exception ( const crash_image& image, base::writer& out );

}
