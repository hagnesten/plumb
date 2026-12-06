#include "analysis/real/walk/walk.h"
#include "analysis/real/tables/tables.h"
#include "analysis/interrupts/interrupts.h"
#include "base/sort/sort.h"

void analysis::real_prepare ( engine& e ) {

	real_program ( *e.file, e.real_base );

}

void analysis::real_queue ( worker& w, uint64_t address, const real_regs& regs, uint64_t taken ) {

	real_pending& item = w.pending.emplace ( );
	int32_t keep = w.ring_count < 8 ? w.ring_count : 8;

	item.address = address;
	item.regs = regs;
	item.ring_count = keep;
	item.taken = taken;

	for ( int32_t i = 0; i < keep; i++ )
		item.ring [ i ] = w.ring [ w.ring_count - keep + i ];

}

bool analysis::real_code_at ( const database& db, uint64_t target ) {

	int32_t index = db.map_of ( target );

	return index >= 0 && target - db.maps [ static_cast < size_t > ( index ) ].start < db.maps [ static_cast < size_t > ( index ) ].decodable;

}

void analysis::real_refs ( worker& w, const x86::instruction& ins, const real_regs& regs ) {

	engine& e = *w.owner;

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const x86::operand& item = ins.operands [ i ];
		uint64_t linear = 0;

		if ( item.type != x86::kind::MEM || !real_address ( regs, ins, item, linear ) || !in_image ( e, linear ) )
			continue;

		ref type = ins.name == x86::mnemonic::lea ? ref::ADDRESS : ( ( item.access & x86::WRITE ) ? ref::WRITE : ref::READ );

		if ( ( ins.control == x86::flow::CALL || ins.control == x86::flow::JUMP ) && slot_import ( e, linear ) >= 0 )
			type = ins.control == x86::flow::CALL ? ref::CALL : ref::JUMP;

		note_ref ( w, linear, ins.address, type );

	}

	bool source = false;
	bool target = false;

	if ( !real_string_ops ( ins, source, target ) )
		return;

	uint64_t linear = 0;

	if ( source && real_string_address ( regs, ins, false, linear ) && in_image ( e, linear ) )
		note_ref ( w, linear, ins.address, ref::READ );

	bool compare = ins.name == x86::mnemonic::cmpsb || ins.name == x86::mnemonic::cmpsw || ins.name == x86::mnemonic::cmpsd || ins.name == x86::mnemonic::scasb || ins.name == x86::mnemonic::scasw || ins.name == x86::mnemonic::scasd;

	if ( target && real_string_address ( regs, ins, true, linear ) && in_image ( e, linear ) )
		note_ref ( w, linear, ins.address, compare ? ref::READ : ref::WRITE );

}

int32_t analysis::real_function ( const worker& w, const real_regs& regs, uint8_t vector ) {

	const interrupt_service* owner = interrupt_owner ( vector );
	uint32_t value = 0;

	if ( owner && owner->by_ax && real_get ( regs, x86::AX, value ) )
		return static_cast < int32_t > ( value );

	if ( owner && !owner->by_ax && real_get ( regs, x86::AH, value ) )
		return static_cast < int32_t > ( value );

	return interrupt_function ( w.ring, w.ring_count - 1, vector );

}

void analysis::real_arguments ( worker& w, const x86::instruction& ins, const real_regs& regs, uint8_t vector, int32_t function ) {

	engine& e = *w.owner;

	for ( int32_t i = 0; i < real_pointer_arg_count; i++ ) {

		const real_pointer_arg& item = real_pointer_args [ i ];

		if ( item.vector != vector || item.function != function )
			continue;

		uint16_t segment = 0;
		uint32_t offset = 0;

		if ( !real_segment_value ( regs, item.segment, segment ) || !real_get ( regs, item.offset, offset ) )
			continue;

		uint64_t linear = static_cast < uint64_t > ( segment ) * 16 + offset;

		if ( item.use == REAL_CODE ) {

			if ( real_code_at ( *e.db, linear ) ) {

				note_ref ( w, linear, ins.address, ref::ADDRESS );
				w.taken.push ( linear );
				w.guesses.push ( linear );

			}

			continue;

		}

		if ( in_image ( e, linear ) )
			note_ref ( w, linear, ins.address, item.use == REAL_WRITE ? ref::WRITE : ref::ADDRESS );

	}

}

bool analysis::real_memory_target ( const engine& e, const x86::instruction& ins, const real_regs& regs, uint64_t cs_base, uint64_t& target, uint16_t& segment ) {

	const x86::operand& item = ins.operands [ 0 ];
	uint64_t linear = 0;

	if ( !ins.count || item.type != x86::kind::MEM || !real_address ( regs, ins, item, linear ) )
		return false;

	int32_t index = e.file->section_at ( linear );

	if ( index <= 0 || e.file->sections [ static_cast < size_t > ( index ) ].type == loader::kind::EMPTY || e.file->sections [ static_cast < size_t > ( index ) ].type == loader::kind::HEADER )
		return false;

	uint32_t offset = 0;

	if ( !real_read ( *e.file, linear, 2, offset ) )
		return false;

	if ( ins.name == x86::mnemonic::callf || ins.name == x86::mnemonic::jmpf || item.size >= 4 ) {

		uint32_t selector = 0;

		if ( !real_read ( *e.file, linear + 2, 2, selector ) )
			return false;

		segment = static_cast < uint16_t > ( selector );
		target = static_cast < uint64_t > ( selector ) * 16 + offset;

		return true;

	}

	segment = static_cast < uint16_t > ( cs_base >> 4 );
	target = cs_base + offset;

	return true;

}

void analysis::real_walk ( worker& w, uint64_t seed ) {

	engine& e = *w.owner;
	database& db = *e.db;
	const loader::binary& file = *e.file;
	real_regs start;

	real_initial ( file, seed, seed == file.entry, &e.real_base, start );
	w.stack.clear ( );
	w.pending.clear ( );
	w.ring_count = 0;
	real_queue ( w, seed, start, ~0ull );

	while ( !w.pending.empty ( ) ) {

		real_pending current = w.pending.back ( );

		w.pending.pop ( );

		uint64_t at = current.address;
		real_regs regs = current.regs;

		w.ring_count = current.ring_count;
		w.real_taken = current.taken;

		for ( int32_t i = 0; i < current.ring_count; i++ )
			w.ring [ i ] = current.ring [ i ];

		for ( ;; ) {

			int32_t index = db.map_of ( at );

			if ( index < 0 )
				break;

			code_map& map = db.maps [ static_cast < size_t > ( index ) ];
			uint64_t offset = at - map.start;

			if ( offset >= map.decodable || atomic_test ( map.covered, offset ) )
				break;

			uint64_t cs_base = real_code_base ( file, at );
			uint16_t cs_value = 0;

			if ( real_segment_value ( regs, x86::CS, cs_value ) && at >= static_cast < uint64_t > ( cs_value ) * 16 && at - static_cast < uint64_t > ( cs_value ) * 16 <= 0xFFFF )
				cs_base = static_cast < uint64_t > ( cs_value ) * 16;
			else
				real_put ( regs, x86::CS, true, static_cast < uint32_t > ( cs_base >> 4 ) );

			x86::instruction ins;

			if ( !real_decode ( file, file.data + map.offset + offset, static_cast < size_t > ( map.decodable - offset ), at, cs_base, ins ) )
				break;

			uint64_t span = base::min < uint64_t > ( ins.length, map.decodable - offset );

			if ( span > 1 && any_covered ( map.covered, offset + 1, span - 1 ) )
				break;

			atomic_set ( map.starts, offset );
			atomic_cover ( map.covered, offset, span );
			w.decoded++;

			real_assume& note = w.assumes.emplace ( );

			note.address = at;
			note.regs = regs;

			if ( w.ring_count == 24 ) {

				for ( int32_t i = 1; i < 24; i++ )
					w.ring [ i - 1 ] = w.ring [ i ];

				w.ring_count = 23;

			}

			w.ring [ w.ring_count++ ] = ins;
			real_refs ( w, ins, regs );

			bool stop = false;
			uint8_t vector = 0;

			if ( interrupt_vector ( ins, vector ) ) {

				int32_t function = real_function ( w, regs, vector );

				real_arguments ( w, ins, regs, vector, function );
				real_clobber_interrupt ( regs, vector, function );

				if ( !interrupt_returns ( vector, function ) )
					stop = true;

				if ( stop )
					break;

				at = real_next ( ins, cs_base );

				continue;

			}

			switch ( ins.control ) {

				case x86::flow::CALL: {

					uint64_t target = 0;
					uint16_t segment = 0;
					bool known = false;

					if ( ins.direct ( ) ) {

						target = ins.target ( );
						known = true;

					} else
						known = real_memory_target ( e, ins, regs, cs_base, target, segment );

					if ( known && target != real_next ( ins, cs_base ) && real_code_at ( db, target ) ) {

						note_ref ( w, target, at, ref::CALL );
						w.calls.push ( target );

					} else if ( known && slot_import ( e, target ) >= 0 ) {

						note_ref ( w, target, at, ref::CALL );

						if ( is_noreturn_name ( file.imports [ static_cast < size_t > ( slot_import ( e, target ) ) ].name.get ( ) ) )
							stop = true;

					}

					break;

				}

				case x86::flow::JUMP: {

					uint64_t target = 0;
					uint16_t segment = 0;
					bool far = ins.name == x86::mnemonic::jmpf;
					bool known = false;

					if ( ins.direct ( ) ) {

						target = ins.target ( );
						known = true;

						if ( ins.operands [ 0 ].type == x86::kind::PTR )
							segment = static_cast < uint16_t > ( static_cast < uint64_t > ( ins.operands [ 0 ].value ) >> 32 );

					} else if ( !real_table ( w, ins, regs, cs_base ) ) {

						bool single = ins.count && ins.operands [ 0 ].type == x86::kind::MEM && ins.operands [ 0 ].base == x86::NONE && ins.operands [ 0 ].index == x86::NONE;

						known = single && real_memory_target ( e, ins, regs, cs_base, target, segment );
						far = far || ( ins.count && ins.operands [ 0 ].size >= 4 );

					}

					if ( known && real_code_at ( db, target ) ) {

						real_regs next = regs;

						if ( far )
							real_put ( next, x86::CS, true, segment );

						note_ref ( w, target, at, ref::JUMP );
						mark_label ( e, target );
						real_queue ( w, target, next, ~0ull );

					} else if ( known && slot_import ( e, target ) >= 0 )
						note_ref ( w, target, at, ref::JUMP );

					stop = true;

					break;

				}

				case x86::flow::BRANCH:

					if ( ins.direct ( ) ) {

						uint64_t target = ins.target ( );

						if ( real_code_at ( db, target ) ) {

							real_regs next = regs;

							real_step ( next, ins );
							note_ref ( w, target, at, ref::BRANCH );
							mark_label ( e, target );
							real_queue ( w, target, next, at );

						}

					}

					break;

				case x86::flow::RETURN:
				case x86::flow::STOP:
					stop = true;
					break;

				default:
					break;

			}

			if ( stop )
				break;

			real_step ( regs, ins );
			at = real_next ( ins, cs_base );

		}

	}

}

void analysis::real_finish ( database& db, base::list < worker >& workers ) {

	size_t total = 0;

	for ( worker& w : workers )
		total += w.assumes.size ( );

	db.real.clear ( );
	db.real.reserve ( total );

	for ( worker& w : workers ) {

		for ( const real_assume& item : w.assumes )
			db.real.push ( item );

		w.assumes.clear ( );

	}

	base::sort ( db.real.data ( ), db.real.count ( ), [ ] ( const real_assume& a, const real_assume& b ) { return a.address < b.address; } );

	int32_t kept = 0;

	for ( int32_t i = 0; i < db.real.count ( ); i++ ) {

		if ( kept && db.real [ static_cast < size_t > ( kept - 1 ) ].address == db.real [ static_cast < size_t > ( i ) ].address )
			continue;

		db.real [ static_cast < size_t > ( kept++ ) ] = db.real [ static_cast < size_t > ( i ) ];

	}

	db.real.resize ( static_cast < size_t > ( kept ) );

}