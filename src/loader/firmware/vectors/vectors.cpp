#include "loader/firmware/vectors/vectors.h"

const loader::raw_vector loader::raw_vector_table [ ] = {
	{ machine::I8051, 0x0000, vector_kind::CODE, L"reset", true },
	{ machine::I8051, 0x0003, vector_kind::CODE, L"external0_isr", false },
	{ machine::I8051, 0x000B, vector_kind::CODE, L"timer0_isr", false },
	{ machine::I8051, 0x0013, vector_kind::CODE, L"external1_isr", false },
	{ machine::I8051, 0x001B, vector_kind::CODE, L"timer1_isr", false },
	{ machine::I8051, 0x0023, vector_kind::CODE, L"serial_isr", false },
	{ machine::I8051, 0x002B, vector_kind::CODE, L"timer2_isr", false },
	{ machine::M6502, 0xFFFA, vector_kind::LITTLE16, L"nmi", false },
	{ machine::M6502, 0xFFFC, vector_kind::LITTLE16, L"reset", true },
	{ machine::M6502, 0xFFFE, vector_kind::LITTLE16, L"irq", false },
	{ machine::M65C02, 0xFFFA, vector_kind::LITTLE16, L"nmi", false },
	{ machine::M65C02, 0xFFFC, vector_kind::LITTLE16, L"reset", true },
	{ machine::M65C02, 0xFFFE, vector_kind::LITTLE16, L"irq", false },
	{ machine::M65816, 0xFFE4, vector_kind::LITTLE16, L"native_cop", false },
	{ machine::M65816, 0xFFE6, vector_kind::LITTLE16, L"native_brk", false },
	{ machine::M65816, 0xFFE8, vector_kind::LITTLE16, L"native_abort", false },
	{ machine::M65816, 0xFFEA, vector_kind::LITTLE16, L"native_nmi", false },
	{ machine::M65816, 0xFFEE, vector_kind::LITTLE16, L"native_irq", false },
	{ machine::M65816, 0xFFF4, vector_kind::LITTLE16, L"cop", false },
	{ machine::M65816, 0xFFF8, vector_kind::LITTLE16, L"abort", false },
	{ machine::M65816, 0xFFFA, vector_kind::LITTLE16, L"nmi", false },
	{ machine::M65816, 0xFFFC, vector_kind::LITTLE16, L"reset", true },
	{ machine::M65816, 0xFFFE, vector_kind::LITTLE16, L"irq", false },
	{ machine::Z80, 0x0000, vector_kind::CODE, L"reset", true },
	{ machine::Z80, 0x0008, vector_kind::CODE, L"rst_08", false },
	{ machine::Z80, 0x0010, vector_kind::CODE, L"rst_10", false },
	{ machine::Z80, 0x0018, vector_kind::CODE, L"rst_18", false },
	{ machine::Z80, 0x0020, vector_kind::CODE, L"rst_20", false },
	{ machine::Z80, 0x0028, vector_kind::CODE, L"rst_28", false },
	{ machine::Z80, 0x0030, vector_kind::CODE, L"rst_30", false },
	{ machine::Z80, 0x0038, vector_kind::CODE, L"rst_38", false },
	{ machine::Z80, 0x0066, vector_kind::CODE, L"nmi", false },
	{ machine::SM83, 0x0100, vector_kind::CODE, L"entry", true },
	{ machine::SM83, 0x0000, vector_kind::CODE, L"rst_00", false },
	{ machine::SM83, 0x0008, vector_kind::CODE, L"rst_08", false },
	{ machine::SM83, 0x0010, vector_kind::CODE, L"rst_10", false },
	{ machine::SM83, 0x0018, vector_kind::CODE, L"rst_18", false },
	{ machine::SM83, 0x0020, vector_kind::CODE, L"rst_20", false },
	{ machine::SM83, 0x0028, vector_kind::CODE, L"rst_28", false },
	{ machine::SM83, 0x0030, vector_kind::CODE, L"rst_30", false },
	{ machine::SM83, 0x0038, vector_kind::CODE, L"rst_38", false },
	{ machine::SM83, 0x0040, vector_kind::CODE, L"vblank_isr", false },
	{ machine::SM83, 0x0048, vector_kind::CODE, L"stat_isr", false },
	{ machine::SM83, 0x0050, vector_kind::CODE, L"timer_isr", false },
	{ machine::SM83, 0x0058, vector_kind::CODE, L"serial_isr", false },
	{ machine::SM83, 0x0060, vector_kind::CODE, L"joypad_isr", false },
	{ machine::MSP430, 0xFFE0, vector_kind::LITTLE16, L"vector_ffe0", false },
	{ machine::MSP430, 0xFFE2, vector_kind::LITTLE16, L"vector_ffe2", false },
	{ machine::MSP430, 0xFFE4, vector_kind::LITTLE16, L"vector_ffe4", false },
	{ machine::MSP430, 0xFFE6, vector_kind::LITTLE16, L"vector_ffe6", false },
	{ machine::MSP430, 0xFFE8, vector_kind::LITTLE16, L"vector_ffe8", false },
	{ machine::MSP430, 0xFFEA, vector_kind::LITTLE16, L"vector_ffea", false },
	{ machine::MSP430, 0xFFEC, vector_kind::LITTLE16, L"vector_ffec", false },
	{ machine::MSP430, 0xFFEE, vector_kind::LITTLE16, L"vector_ffee", false },
	{ machine::MSP430, 0xFFF0, vector_kind::LITTLE16, L"vector_fff0", false },
	{ machine::MSP430, 0xFFF2, vector_kind::LITTLE16, L"vector_fff2", false },
	{ machine::MSP430, 0xFFF4, vector_kind::LITTLE16, L"vector_fff4", false },
	{ machine::MSP430, 0xFFF6, vector_kind::LITTLE16, L"vector_fff6", false },
	{ machine::MSP430, 0xFFF8, vector_kind::LITTLE16, L"vector_fff8", false },
	{ machine::MSP430, 0xFFFA, vector_kind::LITTLE16, L"vector_fffa", false },
	{ machine::MSP430, 0xFFFC, vector_kind::LITTLE16, L"nmi", false },
	{ machine::MSP430, 0xFFFE, vector_kind::LITTLE16, L"reset", true },
};

const int32_t loader::raw_vector_count = static_cast < int32_t > ( sizeof ( raw_vector_table ) / sizeof ( raw_vector_table [ 0 ] ) );

bool loader::raw_inside ( const binary& file, uint64_t address, uint64_t length ) {

	uint64_t offset = 0;
	uint64_t last = 0;

	return file.offset_of ( address, offset ) && file.offset_of ( address + length - 1, last ) && last == offset + length - 1;

}

bool loader::raw_add_function ( binary& file, const wchar_t* name, uint64_t address, bool entry ) {

	for ( const symbol& existing : file.functions ) {

		if ( existing.address == address )
			return false;

	}

	symbol& item = file.functions.emplace ( );

	item.name.set ( name );
	item.address = address;
	item.type = entry ? symbol_kind::ENTRY : symbol_kind::EXPORT;

	return true;

}

bool loader::raw_pointer ( const binary& file, uint64_t address, vector_kind kind, uint64_t& value ) {

	uint64_t offset = 0;
	uint64_t length = kind == vector_kind::LITTLE16 ? 2 : 4;

	if ( !raw_inside ( file, address, length ) || !file.offset_of ( address, offset ) )
		return false;

	if ( kind == vector_kind::LITTLE16 )
		value = file.byte ( offset ) | ( static_cast < uint64_t > ( file.byte ( offset + 1 ) ) << 8 );
	else
		value = ( static_cast < uint64_t > ( file.byte ( offset ) ) << 24 ) | ( static_cast < uint64_t > ( file.byte ( offset + 1 ) ) << 16 ) | ( static_cast < uint64_t > ( file.byte ( offset + 2 ) ) << 8 ) | file.byte ( offset + 3 );

	return true;

}

int32_t loader::raw_avr_vectors ( binary& file ) {

	int32_t found = 0;
	uint64_t at = file.base;
	uint64_t stride = 0;

	for ( int32_t slot = 0; slot < 128; slot++ ) {

		uint64_t offset = 0;

		if ( !raw_inside ( file, at, 2 ) || !file.offset_of ( at, offset ) )
			break;

		uint32_t word = file.read16 ( offset );
		bool far = ( word & 0xFE0E ) == 0x940C;
		bool near = ( word & 0xF000 ) == 0xC000;

		if ( !stride )
			stride = far ? 4 : 2;

		if ( !( stride == 4 ? far : near ) && word != 0x9518 )
			break;

		base::writer name;

		if ( slot )
			name.add ( L"vector_" ).number ( slot );
		else
			name.add ( L"reset" );

		if ( raw_add_function ( file, name.text ( ), at, !slot ) )
			found++;

		if ( !slot )
			file.entry = at;

		at += stride;

	}

	return found;

}

int32_t loader::raw_big_vectors ( binary& file, int32_t count, int32_t reset_slot ) {

	int32_t found = 0;

	if ( file.base != 0 )
		return 0;

	for ( int32_t slot = 0; slot < count; slot++ ) {

		uint64_t value = 0;

		if ( file.arch == machine::M68K && slot == 0 )
			continue;

		if ( file.arch == machine::SH && ( slot == 1 || slot == 3 ) )
			continue;

		if ( !raw_pointer ( file, static_cast < uint64_t > ( slot ) * 4, vector_kind::BIG32, value ) )
			break;

		if ( !value || ( value & 1 ) || value < static_cast < uint64_t > ( count ) * 4 || !raw_inside ( file, value, 2 ) )
			continue;

		base::writer name;

		if ( slot == reset_slot )
			name.add ( L"reset" );
		else
			name.add ( L"vector_" ).number ( slot );

		if ( raw_add_function ( file, name.text ( ), value, slot == reset_slot ) )
			found++;

		if ( slot == reset_slot )
			file.entry = value;

	}

	return found;

}

int32_t loader::raw_vectors ( binary& file ) {

	if ( file.arch == machine::AVR )
		return raw_avr_vectors ( file );

	if ( file.arch == machine::M68K )
		return raw_big_vectors ( file, 256, 1 );

	if ( file.arch == machine::SH && file.big_endian ( ) )
		return raw_big_vectors ( file, 128, 0 );

	int32_t found = 0;

	for ( int32_t i = 0; i < raw_vector_count; i++ ) {

		const raw_vector& item = raw_vector_table [ i ];
		uint64_t target = item.address;

		if ( item.arch != file.arch )
			continue;

		if ( item.kind == vector_kind::CODE ) {

			uint64_t offset = 0;

			if ( !raw_inside ( file, target, 1 ) || !file.offset_of ( target, offset ) )
				continue;

			uint8_t first = file.byte ( offset );

			if ( !item.reset && ( first == 0xFF || first == 0x00 ) )
				continue;

		} else {

			if ( !raw_pointer ( file, item.address, item.kind, target ) || !target || target == 0xFFFF || !raw_inside ( file, target, 1 ) )
				continue;

		}

		if ( raw_add_function ( file, item.name, target, item.reset ) )
			found++;

		if ( item.reset )
			file.entry = target;

	}

	return found;

}
