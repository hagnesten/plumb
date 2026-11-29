#include "loader/dwarf/expressions/expressions.h"
#include "loader/dwarf/forms/forms.h"
#include "loader/dwarf/constants/constants.h"

bool loader::dwarf::constant_operation ( cursor& c, uint8_t op, uint64_t& value ) {

	if ( op >= op_lit0 && op <= op_lit31 ) {

		value = op - op_lit0;

		return true;

	}

	switch ( op ) {

		case op_const1u: value = c.u8 ( ); return true;
		case op_const1s: value = static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int8_t > ( c.u8 ( ) ) ) ); return true;
		case op_const2u: value = c.u16 ( ); return true;
		case op_const2s: value = static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int16_t > ( c.u16 ( ) ) ) ); return true;
		case op_const4u: value = c.u32 ( ); return true;
		case op_const4s: value = static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( c.u32 ( ) ) ) ); return true;
		case op_const8u:
		case op_const8s: value = c.u64 ( ); return true;
		case op_constu: value = c.uleb ( ); return true;
		case op_consts: value = static_cast < uint64_t > ( c.sleb ( ) ); return true;
		default: return false;

	}

}

loader::dwarf::location loader::dwarf::decode_location ( const context& state, const unit& owner, const uint8_t* at, uint64_t length ) {

	location out;

	if ( !at || !length )
		return out;

	cursor c ( at, length, 0, state.big );
	uint8_t op = c.u8 ( );
	uint64_t value = 0;
	bool plain = true;

	out.type = place::UNKNOWN;

	if ( op >= op_reg0 && op <= op_reg31 ) {

		out.type = place::REGISTER;
		out.reg = op - op_reg0;

	} else if ( op >= op_breg0 && op <= op_breg31 ) {

		out.type = place::REGISTER_OFFSET;
		out.reg = op - op_breg0;
		out.offset = c.sleb ( );

	} else if ( op == op_regx ) {

		out.type = place::REGISTER;
		out.reg = static_cast < int32_t > ( c.uleb ( ) );

	} else if ( op == op_bregx ) {

		out.type = place::REGISTER_OFFSET;
		out.reg = static_cast < int32_t > ( c.uleb ( ) );
		out.offset = c.sleb ( );

	} else if ( op == op_fbreg ) {

		out.type = place::FRAME_OFFSET;
		out.offset = c.sleb ( );

	} else if ( op == op_call_frame_cfa )
		out.type = place::CFA;
	else if ( op == op_addr || op == op_addrx || op == op_gnu_addr_index || op == op_constx || op == op_gnu_const_index ) {

		bool indexed = op != op_addr;

		if ( indexed ) {

			uint64_t index = c.uleb ( );

			if ( c.failed || !address_index ( state, owner, index, value ) )
				return out;

		} else
			value = c.sized ( owner.shape.address_size );

		bool constant = op == op_constx || op == op_gnu_const_index;

		out.type = constant ? place::CONSTANT : place::ADDRESS;
		out.address = value;
		out.offset = static_cast < int64_t > ( value );
		plain = false;

	} else if ( constant_operation ( c, op, value ) ) {

		out.type = place::CONSTANT;
		out.address = value;
		out.offset = static_cast < int64_t > ( value );
		plain = false;

	} else if ( op == op_implicit_value ) {

		uint64_t size = c.uleb ( );
		const uint8_t* bytes = size <= 8 ? c.take ( size ) : nullptr;

		if ( !bytes )
			return out;

		cursor inner ( bytes, size, 0, state.big );

		value = size ? inner.sized ( static_cast < uint32_t > ( size ) ) : 0;
		out.type = place::CONSTANT;
		out.address = value;
		out.offset = static_cast < int64_t > ( value );

	} else
		return out;

	if ( c.failed ) {

		out = location ( );
		out.type = place::UNKNOWN;

		return out;

	}

	if ( c.done ( ) ) {

		if ( !plain )
			out.type = place::ADDRESS;

		return out;

	}

	uint8_t next = c.u8 ( );

	if ( !plain && ( next == op_form_tls_address || next == op_gnu_push_tls_address ) && c.done ( ) ) {

		out.type = place::TLS;

		return out;

	}

	if ( !plain && next == op_stack_value && c.done ( ) ) {

		out.type = place::CONSTANT;

		return out;

	}

	if ( plain && next == op_deref && c.done ( ) && ( out.type == place::FRAME_OFFSET || out.type == place::REGISTER_OFFSET ) ) {

		out.indirect = true;

		return out;

	}

	if ( plain && next == op_piece ) {

		c.uleb ( );

		if ( c.done ( ) && !c.failed )
			return out;

	}

	if ( op == op_addr || op == op_addrx || op == op_gnu_addr_index ) {

		out.type = place::ADDRESS;
		out.partial = true;

		return out;

	}

	out = location ( );
	out.type = place::UNKNOWN;

	return out;

}
