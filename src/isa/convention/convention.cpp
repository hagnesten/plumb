#include "isa/convention/convention.h"
#include "isa/matcher/matcher.h"
#include "isa/operands/operands.h"
#include "isa/printer/printer.h"
#include "isa/tracking/tracking.h"

int32_t isa::register_slot ( const calling_convention& cc, const char* token, int32_t length ) {

	for ( int32_t i = 0; i < cc.count; i++ ) {

		const char* name = cc.registers [ i ].name;
		int32_t k = 0;

		while ( k < length && name [ k ] && name [ k ] == token [ k ] )
			k++;

		if ( k == length && !name [ k ] )
			return cc.registers [ i ].slot;

	}

	return -1;

}

bool isa::move_class ( const char* name ) {

	static const char* const moves [ ] = { "mov", "ld", "li", "lui", "la", "lpm", "in", "pop", "clr", "ser", "lea", "sethi", "l32", "l16", "l8", "const", "lddw", "pcaddu", "pcalau", "lu12i", "lu32i", "lu52i", "exts", "extu" };

	for ( const char* move : moves ) {

		if ( starts ( name, move ) )
			return true;

	}

	return false;

}

bool isa::reads_only ( const char* name ) {

	static const char* const reads [ ] = { "cmp", "cp", "tst", "test", "bit", "st", "push", "out", "sw", "sh", "sb", "sd" };

	for ( const char* read : reads ) {

		if ( starts ( name, read ) )
			return true;

	}

	return false;

}

bool isa::saves_registers ( const char* name ) {

	static const char* const saves [ ] = { "stm", "save", "movem", "pushm", "enter" };

	for ( const char* save : saves ) {

		if ( starts ( name, save ) )
			return true;

	}

	return false;

}

void isa::note_operand ( const calling_convention& cc, const char* text, bool write, argument_scan& scan ) {

	bool memory = false;

	for ( int32_t i = 0; text [ i ]; i++ )
		memory = memory || text [ i ] == '[' || text [ i ] == '(' || text [ i ] == '@' || text [ i ] == '&';

	for ( int32_t i = 0; text [ i ]; ) {

		char c = text [ i ];
		bool start = ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '%' || c == '$' || c == '_';

		if ( !start ) {

			i++;

			continue;

		}

		int32_t end = i + 1;

		while ( ( text [ end ] >= 'a' && text [ end ] <= 'z' ) || ( text [ end ] >= 'A' && text [ end ] <= 'Z' ) || ( text [ end ] >= '0' && text [ end ] <= '9' ) || text [ end ] == '_' )
			end++;

		int32_t slot = register_slot ( cc, text + i, end - i );

		if ( slot >= 0 && slot < 32 ) {

			uint32_t bit = 1u << slot;

			if ( write && !memory )
				scan.written |= bit;
			else if ( !( scan.written & bit ) )
				scan.used |= bit;

		}

		i = end;

	}

}

void isa::scan_algebraic ( const calling_convention& cc, const instruction& ins, argument_scan& scan ) {

	wchar_t wide [ 128 ];
	char text [ 128 ] = { };

	format_text ( ins, wide, 128 );

	int32_t equals = -1;

	for ( int32_t i = 0; i < 127 && wide [ i ]; i++ ) {

		text [ i ] = static_cast < char > ( wide [ i ] );

		if ( equals < 0 && i > 0 && wide [ i - 1 ] == L' ' && wide [ i ] == L'=' && wide [ i + 1 ] == L' ' )
			equals = i;

	}

	if ( equals < 0 ) {

		note_operand ( cc, text, false, scan );

		return;

	}

	note_operand ( cc, text + equals + 1, false, scan );
	text [ equals ] = 0;

	bool guarded = text [ 0 ] == 'i' && text [ 1 ] == 'f';

	note_operand ( cc, text, !guarded && ins.control == flow::NONE, scan );

}

void isa::scan_instruction ( const calling_convention& cc, const instruction& ins, argument_scan& scan ) {

	if ( ins.cpu && ins.cpu->algebraic ) {

		scan_algebraic ( cc, ins, scan );

		return;

	}

	if ( saves_registers ( ins.name ) )
		return;

	int32_t count = operand_count ( ins );
	bool control = ins.control != flow::NONE;
	bool read_only = control || ins.writes || reads_only ( ins.name );
	int32_t destination = cc.destination_first ? 0 : count - 1;
	char operands [ 8 ] [ 48 ] = { };

	for ( int32_t k = 0; k < count && k < 8; k++ )
		operand_narrow ( ins, k, operands [ k ], 48 );

	bool destination_read = count <= 2 && !move_class ( ins.name );

	for ( int32_t k = 0; k < count && k < 8; k++ ) {

		if ( k != destination || read_only || destination_read )
			note_operand ( cc, operands [ k ], false, scan );

	}

	if ( !read_only && count > 0 && destination < 8 )
		note_operand ( cc, operands [ destination ], true, scan );

}

void isa::infer_arguments ( const description& cpu, const calling_convention& cc, const uint8_t* bytes, size_t size, uint64_t address, argument_scan& out ) {

	out = argument_scan ( );

	size_t at = 0;

	while ( at < size && out.scanned < 64 ) {

		instruction ins;

		if ( !decode ( cpu, bytes + at, size - at, address + at, ins ) || !ins.length )
			break;

		scan_instruction ( cc, ins, out );
		out.scanned++;
		at += ins.length;

		if ( ins.control == flow::CALL || ins.control == flow::RETURN || ins.control == flow::STOP || ( ins.control == flow::JUMP && !ins.conditional ) ) {

			out.stopped = true;

			break;

		}

	}

}

int32_t isa::argument_count ( const argument_scan& scan ) {

	int32_t highest = -1;

	for ( int32_t k = 0; k < 32; k++ ) {

		if ( ( scan.used >> k ) & 1 )
			highest = k;

	}

	return highest + 1;

}