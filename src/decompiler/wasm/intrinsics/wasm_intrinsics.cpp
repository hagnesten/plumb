#include "decompiler/wasm/intrinsics/wasm_intrinsics.h"
#include "wasm/decoder/decoder.h"
#include "base/strings/strings.h"

wchar_t decompiler::wasm_intrinsic_texts [ wasm_intrinsic_limit ] [ wasm_intrinsic_width ] = { };

bool decompiler::wasm_intrinsic_ready = false;

int32_t decompiler::wasm_intrinsic_id ( uint32_t opcode ) {

	const wasm::opcode_info* info = wasm::find_opcode ( opcode );

	if ( !info )
		return wasm_result_id ( );

	return wasm_intrinsic_base + static_cast < int32_t > ( info - wasm::opcodes );

}

int32_t decompiler::wasm_result_id ( ) {

	return wasm_intrinsic_base + wasm::opcode_count;

}

const wchar_t* decompiler::wasm_intrinsic_name ( int32_t id ) {

	if ( !wasm_intrinsic_ready ) {

		for ( int32_t i = 0; i <= wasm::opcode_count && i < wasm_intrinsic_limit; i++ ) {

			const char* name = i < wasm::opcode_count ? wasm::opcodes [ i ].name : "result";
			const char* head = "__wasm_";
			const char* const renamed [ 6 ] [ 2 ] = { { "memory.fill", "memset" }, { "memory.copy", "memmove" }, { "memory.size", "__builtin_wasm_memory_size" }, { "memory.grow", "__builtin_wasm_memory_grow" }, { "f32.copysign", "copysignf" }, { "f64.copysign", "copysign" } };

			for ( const auto& pair : renamed ) {

				if ( base::same_text ( name, pair [ 0 ] ) ) {

					name = pair [ 1 ];
					head = "";

				}

			}
			wchar_t* out = wasm_intrinsic_texts [ i ];
			int32_t length = 0;

			for ( int32_t k = 0; head [ k ] && length < wasm_intrinsic_width - 1; k++ )
				out [ length++ ] = static_cast < wchar_t > ( head [ k ] );

			for ( int32_t k = 0; name [ k ] && length < wasm_intrinsic_width - 1; k++ )
				out [ length++ ] = name [ k ] == '.' ? L'_' : static_cast < wchar_t > ( name [ k ] );

			out [ length ] = 0;

		}

		wasm_intrinsic_ready = true;

	}

	int32_t index = id - wasm_intrinsic_base;

	if ( index < 0 || index > wasm::opcode_count || index >= wasm_intrinsic_limit )
		return L"__wasm";

	return wasm_intrinsic_texts [ index ];

}