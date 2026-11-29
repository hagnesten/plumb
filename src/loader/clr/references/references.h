#pragma once

#include "loader/clr/metadata/metadata.h"
#include "platform/threads/threads.h"

namespace loader::clr {

	struct linked_file {

		char name [ 256 ] = { };
		binary* file = nullptr;

	};

	struct reference_cache {

		base::list < linked_file > files;

	};

	struct type_handle {

		const model* owner = nullptr;
		int32_t type = -1;

	};

	struct type_names {

		const char* space = "";
		const char* name = "";
		uint32_t outer = 0;

	};

	extern platform::lock reference_guard;

	bool same_utf8 ( const char* a, const char* b );

	void release_references ( const model& source );

	bool try_link ( const wchar_t* folder, int32_t length, const char* name, const wchar_t* extension, binary*& out );

	const model* linked_model ( const model& source, uint32_t assembly_row );

	bool names_of ( const model& source, uint32_t token, type_names& out );

	bool same_type_name ( const model& a, uint32_t first, const model& b, uint32_t second, int32_t depth );

	int32_t find_type_def ( const model& source, const char* space, const char* name, int32_t enclosing );

	type_handle forwarded_type ( const model& source, const char* space, const char* name, int32_t depth );

	type_handle resolve_type ( const model& source, uint32_t token, int32_t depth );

	bool same_type ( const model& a, const uint8_t*& first, const uint8_t* first_end, const model& b, const uint8_t*& second, const uint8_t* second_end, int32_t depth );

	bool same_signature ( const model& a, uint32_t first, const model& b, uint32_t second );

	int32_t method_in_type ( const model& owner, int32_t type, const char* name, const model& source, uint32_t signature, int32_t depth );

	int32_t resolve_method ( const model& source, uint32_t token, const model*& owner );

	int32_t typed_method ( const model& owner, int32_t type, const char* name, const model& source, uint32_t signature );

	bool local_parent ( const model& source, uint32_t token );

	int32_t local_method ( const model& source, uint32_t token );

	uint32_t parameter_flags ( const model& source, int32_t method, int32_t sequence );

	bool extends_named ( const model& source, uint32_t token, const char* space, const char* name, int32_t depth );

	bool is_delegate ( const model& source, uint32_t token );

	bool enum_underlying ( const model& source, uint32_t token, uint8_t& element );

}
