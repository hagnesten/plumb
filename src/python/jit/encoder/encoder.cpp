#include "python/jit/encoder/encoder.h"

void python::encoder::byte ( uint8_t item ) {

	code.push ( item );

}

void python::encoder::dword ( uint32_t item ) {

	for ( int32_t i = 0; i < 4; i++ )
		code.push ( static_cast < uint8_t > ( item >> ( i * 8 ) ) );

}

void python::encoder::qword ( uint64_t item ) {

	for ( int32_t i = 0; i < 8; i++ )
		code.push ( static_cast < uint8_t > ( item >> ( i * 8 ) ) );

}

int32_t python::encoder::label ( ) {

	labels.emplace ( );

	return labels.count ( ) - 1;

}

void python::encoder::bind ( int32_t id ) {

	labels [ static_cast < size_t > ( id ) ].position = code.count ( );

}

void python::encoder::jump ( int32_t id ) {

	byte ( 0xE9 );
	labels [ static_cast < size_t > ( id ) ].fixups.push ( code.count ( ) );
	dword ( 0 );

}

void python::encoder::branch ( int32_t condition, int32_t id ) {

	byte ( 0x0F );
	byte ( static_cast < uint8_t > ( 0x80 + condition ) );
	labels [ static_cast < size_t > ( id ) ].fixups.push ( code.count ( ) );
	dword ( 0 );

}

bool python::encoder::finish ( ) {

	for ( const jit_label& item : labels ) {

		if ( item.fixups.empty ( ) )
			continue;

		if ( item.position < 0 )
			return false;

		for ( int32_t at : item.fixups ) {

			uint32_t relative = static_cast < uint32_t > ( item.position - ( at + 4 ) );

			for ( int32_t i = 0; i < 4; i++ )
				code [ static_cast < size_t > ( at + i ) ] = static_cast < uint8_t > ( relative >> ( i * 8 ) );

		}

	}

	return true;

}

void python::encoder::rex ( bool wide, int32_t reg, int32_t base_reg, bool force ) {

	uint8_t prefix = static_cast < uint8_t > ( 0x40 | ( wide ? 8 : 0 ) | ( reg & 8 ? 4 : 0 ) | ( base_reg & 8 ? 1 : 0 ) );

	if ( prefix != 0x40 || force )
		byte ( prefix );

}

void python::encoder::memory_operand ( int32_t reg, int32_t base_reg, int32_t displacement ) {

	byte ( static_cast < uint8_t > ( 0x80 | ( ( reg & 7 ) << 3 ) | ( base_reg & 7 ) ) );

	if ( ( base_reg & 7 ) == 4 )
		byte ( 0x24 );

	dword ( static_cast < uint32_t > ( displacement ) );

}

void python::encoder::register_operand ( int32_t reg, int32_t rm ) {

	byte ( static_cast < uint8_t > ( 0xC0 | ( ( reg & 7 ) << 3 ) | ( rm & 7 ) ) );

}

void python::encoder::move_immediate ( int32_t reg, uint64_t item ) {

	if ( item <= 0xFFFFFFFFull ) {

		rex ( false, 0, reg, false );
		byte ( static_cast < uint8_t > ( 0xB8 + ( reg & 7 ) ) );
		dword ( static_cast < uint32_t > ( item ) );

		return;

	}

	rex ( true, 0, reg, false );
	byte ( static_cast < uint8_t > ( 0xB8 + ( reg & 7 ) ) );
	qword ( item );

}

void python::encoder::move ( int32_t target, int32_t source ) {

	rex ( true, source, target, false );
	byte ( 0x89 );
	register_operand ( source, target );

}

void python::encoder::load ( int32_t reg, int32_t base_reg, int32_t displacement ) {

	rex ( true, reg, base_reg, false );
	byte ( 0x8B );
	memory_operand ( reg, base_reg, displacement );

}

void python::encoder::store ( int32_t base_reg, int32_t displacement, int32_t reg ) {

	rex ( true, reg, base_reg, false );
	byte ( 0x89 );
	memory_operand ( reg, base_reg, displacement );

}

void python::encoder::address ( int32_t reg, int32_t base_reg, int32_t displacement ) {

	rex ( true, reg, base_reg, false );
	byte ( 0x8D );
	memory_operand ( reg, base_reg, displacement );

}

void python::encoder::compare_byte ( int32_t base_reg, int32_t displacement, uint8_t item ) {

	rex ( false, 0, base_reg, false );
	byte ( 0x80 );
	memory_operand ( 7, base_reg, displacement );
	byte ( item );

}

void python::encoder::store_byte ( int32_t base_reg, int32_t displacement, uint8_t item ) {

	rex ( false, 0, base_reg, false );
	byte ( 0xC6 );
	memory_operand ( 0, base_reg, displacement );
	byte ( item );

}

void python::encoder::load_byte ( int32_t reg, int32_t base_reg, int32_t displacement ) {

	rex ( false, reg, base_reg, false );
	byte ( 0x0F );
	byte ( 0xB6 );
	memory_operand ( reg, base_reg, displacement );

}

void python::encoder::store_dword ( int32_t base_reg, int32_t displacement, uint32_t item ) {

	rex ( false, 0, base_reg, false );
	byte ( 0xC7 );
	memory_operand ( 0, base_reg, displacement );
	dword ( item );

}

void python::encoder::compare_dword ( int32_t reg, int32_t item ) {

	rex ( false, 0, reg, false );
	byte ( 0x81 );
	register_operand ( 7, reg );
	dword ( static_cast < uint32_t > ( item ) );

}

void python::encoder::alu ( uint8_t opcode, int32_t target, int32_t source ) {

	rex ( true, source, target, false );
	byte ( opcode );
	register_operand ( source, target );

}

void python::encoder::compare_memory ( int32_t reg, int32_t base_reg, int32_t displacement ) {

	rex ( true, reg, base_reg, false );
	byte ( 0x3B );
	memory_operand ( reg, base_reg, displacement );

}

void python::encoder::multiply ( int32_t target, int32_t source ) {

	rex ( true, target, source, false );
	byte ( 0x0F );
	byte ( 0xAF );
	register_operand ( target, source );

}

void python::encoder::negate ( int32_t reg ) {

	rex ( true, 0, reg, false );
	byte ( 0xF7 );
	register_operand ( 3, reg );

}

void python::encoder::sign_extend ( ) {

	byte ( 0x48 );
	byte ( 0x99 );

}

void python::encoder::divide ( int32_t reg ) {

	rex ( true, 0, reg, false );
	byte ( 0xF7 );
	register_operand ( 7, reg );

}

void python::encoder::decrement ( int32_t reg ) {

	rex ( true, 0, reg, false );
	byte ( 0xFF );
	register_operand ( 1, reg );

}

void python::encoder::increment_memory ( int32_t base_reg, int32_t displacement ) {

	rex ( true, 0, base_reg, false );
	byte ( 0xFF );
	memory_operand ( 0, base_reg, displacement );

}

void python::encoder::add_immediate ( int32_t reg, int32_t item ) {

	rex ( true, 0, reg, false );
	byte ( 0x81 );
	register_operand ( 0, reg );
	dword ( static_cast < uint32_t > ( item ) );

}

void python::encoder::call_absolute ( const void* target ) {

	move_immediate ( RAX, reinterpret_cast < uint64_t > ( target ) );
	byte ( 0xFF );
	byte ( 0xD0 );

}

void python::encoder::push ( int32_t reg ) {

	rex ( false, 0, reg, false );
	byte ( static_cast < uint8_t > ( 0x50 + ( reg & 7 ) ) );

}

void python::encoder::pop ( int32_t reg ) {

	rex ( false, 0, reg, false );
	byte ( static_cast < uint8_t > ( 0x58 + ( reg & 7 ) ) );

}

void python::encoder::ret ( ) {

	byte ( 0xC3 );

}
