#include "idc/jit/emit/emit.h"

void idc::emitter::byte ( uint8_t value ) {

	code.push ( value );

}

void idc::emitter::bytes ( const uint8_t* list, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		code.push ( list [ i ] );

}

void idc::emitter::dword ( uint32_t value ) {

	for ( int32_t i = 0; i < 4; i++ )
		code.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void idc::emitter::qword ( uint64_t value ) {

	for ( int32_t i = 0; i < 8; i++ )
		code.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

int32_t idc::emitter::mark ( ) {

	marks.emplace ( );

	return marks.count ( ) - 1;

}

void idc::emitter::bind ( int32_t id ) {

	marks [ static_cast < size_t > ( id ) ].position = code.count ( );

}

void idc::emitter::jump ( int32_t condition, int32_t id ) {

	if ( condition == CC_ALWAYS )
		byte ( 0xE9 );
	else {

		byte ( 0x0F );
		byte ( static_cast < uint8_t > ( 0x80 + condition ) );

	}

	marks [ static_cast < size_t > ( id ) ].fixups.push ( code.count ( ) );
	dword ( 0 );

}

void idc::emitter::move_immediate ( int32_t reg, uint64_t value ) {

	byte ( static_cast < uint8_t > ( 0x48 | ( reg & 8 ? 1 : 0 ) ) );
	byte ( static_cast < uint8_t > ( 0xB8 + ( reg & 7 ) ) );
	qword ( value );

}

void idc::memory_operand ( emitter& out, int32_t reg, int32_t base_reg, int32_t displacement ) {

	out.byte ( static_cast < uint8_t > ( 0x80 | ( ( reg & 7 ) << 3 ) | ( base_reg & 7 ) ) );

	if ( ( base_reg & 7 ) == 4 )
		out.byte ( 0x24 );

	out.dword ( static_cast < uint32_t > ( displacement ) );

}

void idc::emitter::load ( int32_t reg, int32_t base_reg, int32_t displacement ) {

	byte ( static_cast < uint8_t > ( 0x48 | ( reg & 8 ? 4 : 0 ) | ( base_reg & 8 ? 1 : 0 ) ) );
	byte ( 0x8B );
	memory_operand ( *this, reg, base_reg, displacement );

}

void idc::emitter::store ( int32_t reg, int32_t base_reg, int32_t displacement ) {

	byte ( static_cast < uint8_t > ( 0x48 | ( reg & 8 ? 4 : 0 ) | ( base_reg & 8 ? 1 : 0 ) ) );
	byte ( 0x89 );
	memory_operand ( *this, reg, base_reg, displacement );

}

void idc::emitter::load_byte ( int32_t reg, int32_t base_reg, int32_t displacement ) {

	uint8_t prefix = static_cast < uint8_t > ( 0x40 | ( reg & 8 ? 4 : 0 ) | ( base_reg & 8 ? 1 : 0 ) );

	if ( prefix != 0x40 )
		byte ( prefix );

	byte ( 0x0F );
	byte ( 0xB6 );
	memory_operand ( *this, reg, base_reg, displacement );

}

void idc::emitter::compare_byte ( int32_t base_reg, int32_t displacement, uint8_t value ) {

	if ( base_reg & 8 )
		byte ( 0x41 );

	byte ( 0x80 );
	memory_operand ( *this, 7, base_reg, displacement );
	byte ( value );

}

void idc::emitter::move ( int32_t target, int32_t source ) {

	byte ( static_cast < uint8_t > ( 0x48 | ( source & 8 ? 4 : 0 ) | ( target & 8 ? 1 : 0 ) ) );
	byte ( 0x89 );
	byte ( static_cast < uint8_t > ( 0xC0 | ( ( source & 7 ) << 3 ) | ( target & 7 ) ) );

}

void idc::emitter::push ( int32_t reg ) {

	if ( reg & 8 )
		byte ( 0x41 );

	byte ( static_cast < uint8_t > ( 0x50 + ( reg & 7 ) ) );

}

void idc::emitter::pop ( int32_t reg ) {

	if ( reg & 8 )
		byte ( 0x41 );

	byte ( static_cast < uint8_t > ( 0x58 + ( reg & 7 ) ) );

}

void idc::emitter::call ( const void* target ) {

	move_immediate ( REG_RAX, reinterpret_cast < uint64_t > ( target ) );
	byte ( 0xFF );
	byte ( 0xD0 );

}

void idc::emitter::set_condition ( int32_t condition ) {

	byte ( 0x0F );
	byte ( static_cast < uint8_t > ( 0x90 + condition ) );
	byte ( 0xC0 );
	byte ( 0x48 );
	byte ( 0x0F );
	byte ( 0xB6 );
	byte ( 0xC0 );

}

bool idc::emitter::finish ( ) {

	for ( const jit_mark& item : marks ) {

		if ( item.fixups.empty ( ) )
			continue;

		if ( item.position < 0 )
			return false;

		for ( int32_t at : item.fixups ) {

			int32_t relative = item.position - ( at + 4 );

			for ( int32_t i = 0; i < 4; i++ )
				code [ static_cast < size_t > ( at + i ) ] = static_cast < uint8_t > ( static_cast < uint32_t > ( relative ) >> ( i * 8 ) );

		}

	}

	return true;

}