#pragma once

#include "decompiler/java/model/model.h"
#include "decompiler/java/sink/sink.h"

namespace decompiler::java {

	bool run_method ( method_state& state );

	void print_method_body ( const method_state& state, text_sink& sink );

	void method_counts ( const method_state& state, result& out );

}
