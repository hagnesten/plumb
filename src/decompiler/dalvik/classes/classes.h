#pragma once

#include "decompiler/dalvik/context/context.h"
#include "decompiler/java/sink/sink.h"

namespace decompiler::dalvik {

	struct dex_counts {

		int32_t methods = 0;
		int32_t failed = 0;

	};

	void header_only ( java::method_state& state, const loader::dex_part& part, uint32_t method, uint32_t access );

	bool print_method ( const loader::dex_image& image, const loader::binary& file, uint32_t part, uint32_t method, uint32_t access, java::text_sink& sink );

	bool print_encoded ( java::method_state& state, java::text_sink& sink, const loader::dex_part& part, loader::dex_cursor& r, const java::java_type& type );

	void skip_encoded ( loader::dex_cursor& r );

	void print_class_line ( java::method_state& state, java::text_sink& sink, const loader::dex_part& part, uint32_t def );

	void print_class ( const loader::dex_image& image, const loader::binary& file, uint32_t part, uint32_t def, result& out, dex_counts& counts );

}
