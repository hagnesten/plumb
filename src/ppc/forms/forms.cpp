#include "ppc/forms/forms.h"
#include "ppc/decoder/decoder.h"
#include "ppc/integer/integer.h"
#include "ppc/system/system.h"
#include "ppc/lanes/lanes.h"
#include "ppc/decimal/decimal.h"
#include "ppc/vsx/vsx.h"
#include "ppc/floating/floating.h"
#include "ppc/matrix/matrix.h"

const ppc::field_spec ppc::form_fields [ ] = {
	{ kind::NONE, 0, { }, { }, { }, false, 0 },
	{ kind::REG, 1, { 21 }, { 5 }, { 0 }, false, 0 },
	{ kind::REG, 1, { 16 }, { 5 }, { 0 }, false, 0 },
	{ kind::REG, 1, { 11 }, { 5 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 9 }, { 2 }, { 0 }, false, 0 },
	{ kind::VREG, 1, { 21 }, { 5 }, { 0 }, false, 0 },
	{ kind::VREG, 1, { 16 }, { 5 }, { 0 }, false, 0 },
	{ kind::VREG, 1, { 11 }, { 5 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 9 }, { 1 }, { 0 }, false, 0 },
	{ kind::FREG, 1, { 21 }, { 5 }, { 0 }, false, 0 },
	{ kind::FREG, 1, { 16 }, { 5 }, { 0 }, false, 0 },
	{ kind::FREG, 1, { 11 }, { 5 }, { 0 }, false, 0 },
	{ kind::FREG, 1, { 22 }, { 4 }, { 1 }, false, 0 },
	{ kind::FREG, 1, { 17 }, { 4 }, { 1 }, false, 0 },
	{ kind::FREG, 1, { 12 }, { 4 }, { 1 }, false, 0 },
	{ kind::RA0, 1, { 16 }, { 5 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 21 }, { 5 }, { 0 }, false, 0 },
	{ kind::CRF, 1, { 23 }, { 3 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 19 }, { 2 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 20 }, { 1 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 16 }, { 5 }, { 0 }, true, 0 },
	{ kind::IMM, 1, { 16 }, { 1 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 10 }, { 6 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 21 }, { 2 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 16 }, { 6 }, { 0 }, false, 0 },
	{ kind::MEM, 2, { 21, 0 }, { 5, 1 }, { 3, 8 }, false, -512 },
	{ kind::IMM, 1, { 21 }, { 4 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 11 }, { 5 }, { 0 }, false, 0 },
	{ kind::VSREG, 2, { 21, 0 }, { 5, 1 }, { 0, 5 }, false, 0 },
	{ kind::VSPAIR, 2, { 22, 21 }, { 4, 1 }, { 1, 5 }, false, 0 },
	{ kind::MEM, 1, { 4 }, { 12 }, { 4 }, true, 0 },
	{ kind::IMM, 1, { 11 }, { 10 }, { 0 }, false, 0 },
	{ kind::IMM, 2, { 16, 11 }, { 5, 5 }, { 0, 5 }, false, 0 },
	{ kind::IMM, 1, { 16 }, { 4 }, { 0 }, false, 0 },
	{ kind::IMM, 3, { 0, 16, 6 }, { 1, 5, 10 }, { 0, 1, 6 }, false, 0 },
	{ kind::IMM, 1, { 21 }, { 1 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 11 }, { 1 }, { 0 }, false, 0 },
	{ kind::CRB, 1, { 16 }, { 5 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 10 }, { 1 }, { 0 }, false, 0 },
	{ kind::REG, 1, { 6 }, { 5 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 16 }, { 3 }, { 0 }, false, 0 },
	{ kind::VREG, 1, { 6 }, { 5 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 6 }, { 3 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 15 }, { 1 }, { 0 }, false, 0 },
	{ kind::VSREG, 2, { 16, 2 }, { 5, 1 }, { 0, 5 }, false, 0 },
	{ kind::VSREG, 2, { 11, 1 }, { 5, 1 }, { 0, 5 }, false, 0 },
	{ kind::IMM, 1, { 16 }, { 7 }, { 0 }, false, 0 },
	{ kind::ACC, 1, { 23 }, { 3 }, { 0 }, false, 0 },
	{ kind::VSPAIR, 2, { 17, 2 }, { 4, 1 }, { 1, 5 }, false, 0 },
	{ kind::IMM, 3, { 16, 2, 6 }, { 5, 1, 1 }, { 0, 5, 6 }, false, 0 },
	{ kind::IMM, 2, { 0, 32 }, { 16, 18 }, { 0, 16 }, true, 0 },
	{ kind::IMM, 1, { 52 }, { 1 }, { 0 }, false, 0 },
	{ kind::MEM, 2, { 0, 32 }, { 16, 18 }, { 0, 16 }, true, 0 },
	{ kind::VSREG, 1, { 21 }, { 6 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 36 }, { 4 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 32 }, { 4 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 46 }, { 2 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 34 }, { 2 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 40 }, { 8 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 44 }, { 4 }, { 0 }, false, 0 },
	{ kind::VSREG, 2, { 6, 3 }, { 5, 1 }, { 0, 5 }, false, 0 },
	{ kind::IMM, 1, { 32 }, { 8 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 32 }, { 3 }, { 0 }, false, 0 },
	{ kind::VSREG, 2, { 21, 16 }, { 5, 1 }, { 0, 5 }, false, 0 },
	{ kind::IMM, 1, { 17 }, { 1 }, { 0 }, false, 0 },
	{ kind::IMM, 2, { 0, 32 }, { 16, 16 }, { 0, 16 }, false, 0 },
	{ kind::IMM, 1, { 11 }, { 3 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 11 }, { 2 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 16 }, { 2 }, { 0 }, false, 0 },
	{ kind::IMM, 1, { 21 }, { 3 }, { 0 }, false, 0 },
};

const int32_t ppc::form_field_count = sizeof ( form_fields ) / sizeof ( form_fields [ 0 ] );

const ppc::form_table ppc::word_tables [ ] = {
	{ integer_forms, integer_form_count },
	{ lanes_forms, lanes_form_count },
	{ vsx_forms, vsx_form_count },
	{ floating_forms, floating_form_count },
	{ decimal_forms, decimal_form_count },
	{ matrix_forms, matrix_form_count },
	{ system_forms, system_form_count },
};

const int32_t ppc::word_table_count = sizeof ( word_tables ) / sizeof ( word_tables [ 0 ] );

uint64_t ppc::gather ( uint64_t code, const field_spec& spec ) {

	uint64_t value = 0;

	for ( int32_t i = 0; i < spec.runs; i++ )
		value |= ( ( code >> spec.from [ i ] ) & ( ( 1ull << spec.width [ i ] ) - 1 ) ) << spec.to [ i ];

	return value;

}

uint32_t ppc::form_opcode ( const form& item ) {

	return static_cast < uint32_t > ( ( item.match >> 26 ) & 63 );

}

bool ppc::apply_form ( instruction& out, uint64_t code, const form& item ) {

	if ( ( code & item.mask ) != item.match )
		return false;

	set_name ( out, item.name );

	for ( int32_t i = 0; i < 6 && item.fields [ i ]; i++ ) {

		const field_spec& spec = form_fields [ item.fields [ i ] ];
		uint64_t raw = gather ( code, spec );
		int32_t top = 0;

		for ( int32_t r = 0; r < spec.runs; r++ ) {

			int32_t end = spec.to [ r ] + spec.width [ r ];

			top = end > top ? end : top;

		}

		int64_t value = spec.sign ? sign_extend ( raw, top ) : static_cast < int64_t > ( raw );

		value += spec.bias;

		switch ( spec.type ) {

			case kind::REG:
				add_reg ( out, static_cast < uint32_t > ( value ) );
				break;

			case kind::RA0:
				add_ra0 ( out, static_cast < uint32_t > ( value ) );
				break;

			case kind::FREG:
				add_freg ( out, static_cast < uint32_t > ( value ) );
				break;

			case kind::VREG:
				add_vreg ( out, static_cast < uint32_t > ( value ) );
				break;

			case kind::VSREG:
				add_vsreg ( out, static_cast < uint32_t > ( value ) );
				break;

			case kind::CRF:
				add_crf ( out, static_cast < uint32_t > ( value ) );
				break;

			case kind::CRB:
				add_crb ( out, static_cast < uint32_t > ( value ) );
				break;

			case kind::ACC:
			case kind::VSPAIR:
				add ( out, spec.type ).reg = static_cast < uint8_t > ( value & 63 );
				break;

			case kind::MEM: {

				uint32_t base_reg = 0;

				if ( i + 1 < 6 && item.fields [ i + 1 ] ) {

					base_reg = static_cast < uint32_t > ( gather ( code, form_fields [ item.fields [ i + 1 ] ] ) );
					i++;

				}

				add_memory ( out, base_reg, value );

				break;

			}

			default:
				add_imm ( out, value );
				break;

		}

	}

	return true;

}

bool ppc::match_table ( const form* table, int32_t count, uint64_t code, instruction& out ) {

	uint32_t opcode = static_cast < uint32_t > ( ( code >> 26 ) & 63 );
	int32_t low = 0;
	int32_t high = count;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( form_opcode ( table [ middle ] ) < opcode )
			low = middle + 1;
		else
			high = middle;

	}

	for ( int32_t i = low; i < count && form_opcode ( table [ i ] ) == opcode; i++ ) {

		if ( ( code & table [ i ].mask ) == table [ i ].match )
			return apply_form ( out, code, table [ i ] );

	}

	return false;

}

bool ppc::match_forms ( uint32_t code, instruction& out ) {

	for ( int32_t t = 0; t < word_table_count; t++ ) {

		if ( match_table ( word_tables [ t ].items, word_tables [ t ].count, code, out ) )
			return true;

	}

	return false;

}
