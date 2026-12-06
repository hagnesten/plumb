#pragma once

#include "base/list/list.h"

namespace debugger::remote {

	struct maps_line {

		uint64_t start = 0;
		uint64_t end = 0;
		bool readable = false;
		bool writable = false;
		bool executable = false;
		char path [ 300 ] = { };

	};

	bool read_text_file ( const char* path, base::list < char >& out );

	uint64_t maps_hex ( const char*& at );

	bool parse_maps_line ( const char*& at, maps_line& line );

	bool same_leaf ( const char* path, const wchar_t* module );

	bool same_bytes ( const char* a, const char* b );

	bool contains_bytes ( const char* text, const char* needle );

	bool begins_bytes ( const char* text, const char* prefix );

	void refresh_maps ( );

	uint64_t base_from_auxv ( );

	void read_executable ( char* out, int32_t room );

	bool read_feature ( const char* annex, base::list < char >& out );

	bool feature_attribute ( const char* tag, const char* end, const char* name, char* out, int32_t room );

	void parse_features ( const char* text, int32_t depth, int32_t& next_number );

	void choose_set ( const char* architecture );

	void finish_layout ( );

	void detect_architecture ( );

	void guess_from_image ( );

	bool handshake ( );

}