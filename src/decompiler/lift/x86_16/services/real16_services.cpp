#include "decompiler/lift/x86_16/services/real16_services.h"
#include "analysis/interrupts/interrupts.h"

const wchar_t* const decompiler::real16_fixed [ ] = {
	L"MK_FP", L"__int", L"__inbyte", L"__inword", L"__outbyte", L"__outword", L"_disable", L"_enable",
	L"_fmemcpy", L"_fmemset", L"__movsw", L"__stosw", L"__scasb", L"__cmpsb", L"__scasw", L"__cmpsw",
	L"__CF__", L"__halt", L"__ROL2__", L"__ROR2__", L"__flags",
};

const int32_t decompiler::real16_fixed_count = static_cast < int32_t > ( sizeof ( real16_fixed ) / sizeof ( real16_fixed [ 0 ] ) );

const decompiler::real16_shape decompiler::real16_shapes [ ] = {
	{ 0x21, 0x01, { }, 0, 0, R16_AL },
	{ 0x21, 0x02, { x86::DL }, 0, 0, R16_NONE },
	{ 0x21, 0x05, { x86::DL }, 0, 0, R16_NONE },
	{ 0x21, 0x06, { x86::DL }, 0, 0, R16_AL },
	{ 0x21, 0x07, { }, 0, 0, R16_AL },
	{ 0x21, 0x08, { }, 0, 0, R16_AL },
	{ 0x21, 0x09, { }, x86::DS, x86::DX, R16_NONE },
	{ 0x21, 0x0A, { }, x86::DS, x86::DX, R16_NONE },
	{ 0x21, 0x0B, { }, 0, 0, R16_AL },
	{ 0x21, 0x0E, { x86::DL }, 0, 0, R16_AL },
	{ 0x21, 0x19, { }, 0, 0, R16_AL },
	{ 0x21, 0x1A, { }, x86::DS, x86::DX, R16_NONE },
	{ 0x21, 0x25, { x86::AL }, x86::DS, x86::DX, R16_NONE },
	{ 0x21, 0x2A, { }, 0, 0, R16_AL },
	{ 0x21, 0x2C, { }, 0, 0, R16_NONE },
	{ 0x21, 0x30, { }, 0, 0, R16_AX },
	{ 0x21, 0x31, { x86::AL, x86::DX }, 0, 0, R16_NONE },
	{ 0x21, 0x35, { x86::AL }, 0, 0, R16_NONE },
	{ 0x21, 0x39, { }, x86::DS, x86::DX, R16_AX },
	{ 0x21, 0x3A, { }, x86::DS, x86::DX, R16_AX },
	{ 0x21, 0x3B, { }, x86::DS, x86::DX, R16_AX },
	{ 0x21, 0x3C, { x86::CX }, x86::DS, x86::DX, R16_AX },
	{ 0x21, 0x3D, { x86::AL }, x86::DS, x86::DX, R16_AX },
	{ 0x21, 0x3E, { x86::BX }, 0, 0, R16_AX },
	{ 0x21, 0x3F, { x86::BX, x86::CX }, x86::DS, x86::DX, R16_AX },
	{ 0x21, 0x40, { x86::BX, x86::CX }, x86::DS, x86::DX, R16_AX },
	{ 0x21, 0x41, { }, x86::DS, x86::DX, R16_AX },
	{ 0x21, 0x42, { x86::BX, x86::AL, x86::CX, x86::DX }, 0, 0, R16_AX },
	{ 0x21, 0x43, { x86::AL, x86::CX }, x86::DS, x86::DX, R16_AX },
	{ 0x21, 0x44, { x86::AL, x86::BX }, 0, 0, R16_AX },
	{ 0x21, 0x47, { x86::DL }, x86::DS, x86::SI, R16_AX },
	{ 0x21, 0x48, { x86::BX }, 0, 0, R16_AX },
	{ 0x21, 0x49, { x86::ES }, 0, 0, R16_AX },
	{ 0x21, 0x4A, { x86::ES, x86::BX }, 0, 0, R16_AX },
	{ 0x21, 0x4B, { x86::AL }, x86::DS, x86::DX, R16_AX },
	{ 0x21, 0x4C, { x86::AL }, 0, 0, R16_NONE },
	{ 0x21, 0x4D, { }, 0, 0, R16_AX },
	{ 0x21, 0x4E, { x86::CX }, x86::DS, x86::DX, R16_AX },
	{ 0x21, 0x4F, { }, 0, 0, R16_AX },
	{ 0x21, 0x56, { }, x86::DS, x86::DX, R16_AX },
	{ 0x10, 0x00, { x86::AL }, 0, 0, R16_NONE },
	{ 0x10, 0x01, { x86::CX }, 0, 0, R16_NONE },
	{ 0x10, 0x02, { x86::BH, x86::DX }, 0, 0, R16_NONE },
	{ 0x10, 0x03, { x86::BH }, 0, 0, R16_NONE },
	{ 0x10, 0x05, { x86::AL }, 0, 0, R16_NONE },
	{ 0x10, 0x06, { x86::AL, x86::BH, x86::CX, x86::DX }, 0, 0, R16_NONE },
	{ 0x10, 0x07, { x86::AL, x86::BH, x86::CX, x86::DX }, 0, 0, R16_NONE },
	{ 0x10, 0x08, { x86::BH }, 0, 0, R16_AX },
	{ 0x10, 0x09, { x86::AL, x86::BH, x86::BL, x86::CX }, 0, 0, R16_NONE },
	{ 0x10, 0x0A, { x86::AL, x86::BH, x86::CX }, 0, 0, R16_NONE },
	{ 0x10, 0x0C, { x86::AL, x86::BH, x86::CX, x86::DX }, 0, 0, R16_NONE },
	{ 0x10, 0x0D, { x86::BH, x86::CX, x86::DX }, 0, 0, R16_AL },
	{ 0x10, 0x0E, { x86::AL, x86::BH }, 0, 0, R16_NONE },
	{ 0x10, 0x0F, { }, 0, 0, R16_AX },
	{ 0x10, 0x13, { x86::AL, x86::BX, x86::CX, x86::DX }, x86::ES, x86::BP, R16_NONE },
	{ 0x13, 0x00, { x86::DL }, 0, 0, R16_AX },
	{ 0x13, 0x01, { x86::DL }, 0, 0, R16_AX },
	{ 0x13, 0x02, { x86::AL, x86::CX, x86::DX }, x86::ES, x86::BX, R16_AX },
	{ 0x13, 0x03, { x86::AL, x86::CX, x86::DX }, x86::ES, x86::BX, R16_AX },
	{ 0x13, 0x04, { x86::AL, x86::CX, x86::DX }, x86::ES, x86::BX, R16_AX },
	{ 0x13, 0x08, { x86::DL }, 0, 0, R16_AX },
	{ 0x13, 0x41, { x86::BX, x86::DL }, 0, 0, R16_AX },
	{ 0x13, 0x42, { x86::DL }, x86::DS, x86::SI, R16_AX },
	{ 0x13, 0x43, { x86::AL, x86::DL }, x86::DS, x86::SI, R16_AX },
	{ 0x16, 0x00, { }, 0, 0, R16_AX },
	{ 0x16, 0x01, { }, 0, 0, R16_AX },
	{ 0x16, 0x02, { }, 0, 0, R16_AL },
	{ 0x16, 0x10, { }, 0, 0, R16_AX },
	{ 0x16, 0x11, { }, 0, 0, R16_AX },
	{ 0x1A, 0x00, { }, 0, 0, R16_AL },
	{ 0x1A, 0x02, { }, 0, 0, R16_NONE },
	{ 0x1A, 0x04, { }, 0, 0, R16_NONE },
	{ 0x33, 0x0000, { }, 0, 0, R16_AX },
	{ 0x33, 0x0003, { }, 0, 0, R16_NONE },
	{ 0x33, 0x0004, { x86::CX, x86::DX }, 0, 0, R16_NONE },
	{ 0x33, 0x0007, { x86::CX, x86::DX }, 0, 0, R16_NONE },
	{ 0x33, 0x0008, { x86::CX, x86::DX }, 0, 0, R16_NONE },
	{ 0x33, 0x000C, { x86::CX }, x86::ES, x86::DX, R16_NONE },
};

const int32_t decompiler::real16_shape_count = static_cast < int32_t > ( sizeof ( real16_shapes ) / sizeof ( real16_shapes [ 0 ] ) );

wchar_t decompiler::real16_names [ real16_limit ] [ 64 ];

volatile long decompiler::real16_names_ready = 0;

void decompiler::real16_make_name ( int32_t index, wchar_t* out, int32_t room ) {

	const analysis::interrupt_name& item = analysis::interrupt_names [ index ];
	const analysis::interrupt_service* owner = analysis::interrupt_owner ( item.vector );
	const wchar_t* head = owner ? owner->text : L"int";
	int32_t at = 0;
	bool gap = false;

	for ( int32_t i = 0; head [ i ] && at < room - 1; i++ ) {

		wchar_t c = head [ i ];

		out [ at++ ] = c >= L'A' && c <= L'Z' ? static_cast < wchar_t > ( c - L'A' + L'a' ) : c;

	}

	if ( at < room - 1 )
		out [ at++ ] = L'_';

	for ( int32_t i = 0; item.text [ i ] && at < room - 1; i++ ) {

		wchar_t c = item.text [ i ];

		if ( c >= L'A' && c <= L'Z' )
			c = static_cast < wchar_t > ( c - L'A' + L'a' );

		bool word = ( c >= L'a' && c <= L'z' ) || ( c >= L'0' && c <= L'9' );

		if ( !word ) {

			gap = true;

			continue;

		}

		if ( gap && out [ at - 1 ] != L'_' && at < room - 1 )
			out [ at++ ] = L'_';

		gap = false;
		out [ at++ ] = c;

	}

	out [ at ] = 0;

}

void decompiler::real16_prepare_names ( ) {

	if ( real16_names_ready )
		return;

	int32_t count = analysis::interrupt_name_count;

	for ( int32_t i = 0; i < count && i < real16_limit - real16_named; i++ )
		real16_make_name ( i, real16_names [ i ], 64 );

	real16_names_ready = 1;

}

const wchar_t* decompiler::real16_intrinsic_name ( int32_t id ) {

	int32_t index = id - real16_base;

	if ( index >= 0 && index < real16_fixed_count )
		return real16_fixed [ index ];

	index -= real16_named;

	if ( index < 0 || index >= analysis::interrupt_name_count || index >= real16_limit - real16_named )
		return L"__int";

	real16_prepare_names ( );

	return real16_names [ index ];

}

int32_t decompiler::real16_service_id ( uint8_t vector, int32_t function ) {

	for ( int32_t i = 0; i < analysis::interrupt_name_count && i < real16_limit - real16_named; i++ ) {

		const analysis::interrupt_name& item = analysis::interrupt_names [ i ];

		if ( item.vector != vector )
			continue;

		if ( item.function == analysis::interrupt_whole || ( function >= 0 && item.function == static_cast < uint16_t > ( function ) ) )
			return real16_base + real16_named + i;

	}

	return -1;

}

bool decompiler::real16_effects ( int32_t id ) {

	return id >= real16_base && id < real16_base + real16_limit && id != R16_MK_FP && id != R16_ROTL && id != R16_ROTR && id != R16_CARRY && id != R16_FLAGS;

}

const decompiler::real16_shape* decompiler::real16_find_shape ( uint8_t vector, int32_t function ) {

	for ( int32_t i = 0; i < real16_shape_count; i++ ) {

		if ( real16_shapes [ i ].vector == vector && real16_shapes [ i ].function == function )
			return &real16_shapes [ i ];

	}

	return nullptr;

}
