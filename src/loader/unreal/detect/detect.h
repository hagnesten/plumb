#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct unreal_globals {

		wchar_t version [ 32 ] = { };
		uint64_t names = 0;
		uint64_t objects = 0;
		uint64_t constructor = 0;
		bool engine = false;

	};

	bool unreal_find_text ( const binary& file, const uint8_t* text, uint32_t length, uint64_t& address );

	bool unreal_version ( const binary& file, wchar_t* out, int32_t room );

	uint64_t unreal_function_start ( const binary& file, uint64_t address );

	int32_t unreal_rip_targets ( const binary& file, uint64_t target, base::list < uint64_t >& sites );

	int32_t unreal_callers ( const binary& file, uint64_t function, base::list < uint64_t >& sites );

	uint64_t unreal_lea_rcx_before ( const binary& file, uint64_t site );

	uint64_t unreal_object_array ( const binary& file );

	bool unreal_detect ( const binary& file, unreal_globals& out );

	bool unreal_apply ( binary& file );

}