#pragma once

#include "decompiler/jvm/members/members.h"
#include "decompiler/java/sink/sink.h"

namespace decompiler::jvm {

	struct class_counts {

		int32_t methods = 0;
		int32_t failed = 0;

	};

	void print_method_header ( java::method_state& state, java::text_sink& sink, const jvm_source& from );

	bool print_method ( const loader::jvm::model& source, const loader::binary& file, int32_t method, java::text_sink& sink );

	void print_constant ( const java::method_state& state, java::text_sink& sink, const jvm_source& from, uint32_t index, const java::java_type& type );

	void print_field ( java::method_state& state, java::text_sink& sink, const jvm_source& from, int32_t field );

	void print_class_line ( java::method_state& state, java::text_sink& sink, const jvm_source& from );

	bool hidden_method ( const loader::jvm::model& source, int32_t method );

	void print_class ( const loader::jvm::model& source, const loader::binary& file, int32_t owner, result& out, class_counts& counts );

}
