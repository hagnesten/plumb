#include "analysis/real/lookup/lookup.h"

const analysis::real_regs* analysis::real_regs_at ( const database& db, uint64_t address ) {

	const real_assume* item = real_find ( db.real, address );

	return item ? &item->regs : nullptr;

}

uint64_t analysis::real_cs_base ( const database& db, uint64_t address ) {

	const real_regs* regs = real_regs_at ( db, address );
	uint16_t segment = 0;

	if ( regs && real_segment_value ( *regs, x86::CS, segment ) ) {

		uint64_t start = static_cast < uint64_t > ( segment ) * 16;

		if ( address >= start && address - start <= 0xFFFF )
			return start;

	}

	return db.file ? real_code_base ( *db.file, address ) : address & ~0xFFFFull;

}

bool analysis::real_operand ( const database& db, const x86::instruction& ins, const x86::operand& item, bool whole, uint64_t& linear ) {

	if ( !db.file || item.type != x86::kind::MEM )
		return false;

	const real_regs* found = real_regs_at ( db, ins.address );
	real_regs fallback;

	if ( !found ) {

		real_initial ( *db.file, ins.address, ins.address == db.file->entry, nullptr, fallback );
		found = &fallback;

	}

	if ( whole )
		return real_address ( *found, ins, item, linear );

	uint16_t segment = 0;

	if ( !real_segment_value ( *found, real_segment_of ( ins, item ), segment ) )
		return false;

	linear = static_cast < uint64_t > ( segment ) * 16 + ( static_cast < uint64_t > ( item.value ) & 0xFFFF );

	return true;

}

bool analysis::real_far ( const x86::operand& item, uint64_t& linear ) {

	if ( item.type != x86::kind::PTR )
		return false;

	uint64_t raw = static_cast < uint64_t > ( item.value );

	linear = ( ( raw >> 32 ) & 0xFFFF ) * 16 + ( raw & 0xFFFFFFFFull );

	return true;

}
