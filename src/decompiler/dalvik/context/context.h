#pragma once

#include "decompiler/java/model/model.h"
#include "loader/dex/dex.h"

namespace decompiler::dalvik {

	struct dex_source {

		const loader::dex_image* image = nullptr;
		const loader::binary* file = nullptr;
		const loader::dex_part* part = nullptr;
		int32_t method = -1;
		uint32_t method_id = 0;
		uint32_t def = 0;
		uint32_t access = 0;

	};

	struct class_member {

		uint32_t index = 0;
		uint32_t access = 0;
		uint32_t code = 0;
		bool method = false;
		bool direct = false;

	};

	bool source_for ( const loader::dex_image& image, const loader::binary& file, int32_t method, dex_source& out );

	void type_text ( const loader::dex_part& part, uint32_t index, base::writer& out );

	java::java_type type_of ( java::method_state& state, const loader::dex_part& part, uint32_t index );

	int32_t string_of ( java::method_state& state, const loader::dex_part& part, uint32_t index );

	int32_t dotted_class ( java::method_state& state, const loader::dex_part& part, uint32_t type );

	bool proto_of ( java::method_state& state, const loader::dex_part& part, uint32_t proto, java::java_type& result, base::list < java::java_type >& params );

	bool field_of ( java::method_state& state, const dex_source& from, uint32_t index, java::member_info& out );

	bool method_of ( java::method_state& state, const dex_source& from, uint32_t index, java::member_info& out );

	uint32_t method_class ( const loader::dex_part& part, uint32_t method );

	uint32_t method_proto ( const loader::dex_part& part, uint32_t method );

	uint32_t method_name ( const loader::dex_part& part, uint32_t method );

	uint64_t class_def ( const loader::dex_part& part, uint32_t def );

	bool class_members ( const loader::dex_part& part, uint32_t def, base::list < class_member >& out );

	int32_t find_method ( const loader::dex_image& image, uint32_t part, uint32_t method );

}
