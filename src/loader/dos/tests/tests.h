#pragma once

#include "loader/binary/binary.h"

namespace loader {

	extern const uint8_t dos_mz_sample [ ];

	extern const int32_t dos_mz_sample_size;

	extern const uint8_t dos_com_sample [ ];

	extern const int32_t dos_com_sample_size;

	void dos_view ( binary& file, const uint8_t* bytes, uint64_t size, const wchar_t* name );

	bool dos_split_is ( const binary& file, uint64_t linear, const wchar_t* text );

	void dos_boot_sample ( base::list < uint8_t >& out, bool volume );

	bool dos_check_mz ( );

	extern const uint8_t dos_mz_data_sample [ ];

	extern const int32_t dos_mz_data_sample_size;

	bool dos_check_mz_data ( );

	bool dos_check_com ( );

	bool dos_check_boot ( bool volume );

	int32_t dos_self_test ( wchar_t* report, int32_t room );

}
