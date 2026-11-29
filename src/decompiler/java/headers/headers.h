#pragma once

#include "decompiler/java/model/model.h"
#include "decompiler/java/sink/sink.h"

namespace decompiler::java {

	struct signature_parts {

		uint32_t access = 0;
		bool interface_owner = false;
		bool body = false;
		const wchar_t* type_params = nullptr;
		base::list < java_type > throws;

	};

	void print_access ( text_sink& sink, uint32_t access, bool method, bool interface_owner );

	void param_label ( const method_state& state, int32_t index, base::writer& out );

	void print_signature ( const method_state& state, text_sink& sink, const signature_parts& parts );

	void print_failure ( text_sink& sink, const method_state& state, const wchar_t* what, int32_t size, uint64_t address );

}
