#include "decompiler/dalvik/body/body.h"
#include "decompiler/dalvik/debug/debug.h"
#include "decompiler/java/types/types.h"
#include "decompiler/java/pipeline/pipeline.h"
#include "dalvik/decoder/decoder.h"

void decompiler::dalvik::prepare_header ( java::method_state& state, const dex_source& from ) {

	const loader::dex_part& part = *from.part;
	const loader::dex_method& method = from.image->methods [ static_cast < size_t > ( from.method ) ];

	state.owner = dotted_class ( state, part, method_class ( part, from.method_id ) );
	state.method_name = string_of ( state, part, method_name ( part, from.method_id ) );
	state.is_static = ( method.access & 0x0008 ) != 0;
	state.is_ctor = java::text_is ( state, state.method_name, L"<init>" );
	state.is_init = java::text_is ( state, state.method_name, L"<clinit>" );
	state.code = method.item;
	state.self_type.kind = java::type_kind::OBJECT;
	state.self_type.name = state.owner;

	base::writer package;

	if ( java::package_of ( java::text_at ( state, state.owner ), package ) )
		state.package = java::add_text ( state, package.text ( ) );

	proto_of ( state, part, method_proto ( part, from.method_id ), state.result, state.params );

	int32_t first = method.registers - method.ins;
	int32_t reg = first;

	state.storage_count = method.registers;
	state.temporary.fill ( static_cast < size_t > ( method.registers ), 1 );
	state.self_storage = state.is_static ? -1 : first;
	state.param_storage.clear ( );
	state.param_names.clear ( );

	if ( !state.is_static )
		reg++;

	for ( const java::java_type& param : state.params ) {

		state.param_storage.push ( reg );
		state.param_names.push ( -1 );
		reg += java::is_wide ( param ) ? 2 : 1;

	}

	read_debug ( state, from );

}

bool decompiler::dalvik::decode_code ( java::method_state& state, dex_sim& sim ) {

	const loader::dex_method& method = sim.from.image->methods [ static_cast < size_t > ( sim.from.method ) ];
	const loader::binary& file = *sim.from.file;

	if ( method.end > file.size || method.code >= method.end ) {

		state.failed = true;
		state.problem = L"the method has no readable code";

		return false;

	}

	sim.code.clear ( );
	sim.code_address = method.code;
	sim.units = static_cast < uint32_t > ( ( method.end - method.code ) / 2 );

	for ( uint64_t at = method.code; at < method.end; ) {

		::dalvik::instruction ins;
		const uint8_t* bytes = file.data + at;
		size_t room = static_cast < size_t > ( method.end - at );

		if ( !::dalvik::decode ( bytes, room, at, ins ) || !ins.length ) {

			state.failed = true;
			state.problem = L"an instruction couldn't be decoded";

			return false;

		}

		if ( ins.part != ::dalvik::piece::NONE ) {

			uint64_t length = ::dalvik::payload_length ( bytes, room );

			if ( !length ) {

				state.failed = true;
				state.problem = L"a payload is broken";

				return false;

			}

			at += length;

			continue;

		}

		sim.code.push ( ins );
		at += ins.length;

	}

	state.instruction_count = sim.code.count ( );

	return true;

}

void decompiler::dalvik::read_tries ( java::method_state& state, dex_sim& sim ) {

	const loader::dex_method& method = sim.from.image->methods [ static_cast < size_t > ( sim.from.method ) ];
	const loader::dex_part& part = *sim.from.part;

	state.handlers.clear ( );

	if ( !method.tries || method.end < part.offset )
		return;

	uint64_t at = method.end - part.offset;

	if ( sim.units & 1 )
		at += 2;

	uint64_t lists = at + method.tries * 8ull;

	for ( uint32_t t = 0; t < method.tries; t++ ) {

		uint64_t item = at + t * 8ull;
		uint32_t start = loader::dex_u32 ( part, item );
		uint32_t count = loader::dex_u16 ( part, item + 4 );
		uint32_t handler = loader::dex_u16 ( part, item + 6 );

		if ( start >= sim.units )
			continue;

		loader::dex_cursor r;

		r.data = part.data + part.offset;
		r.size = part.size;
		r.at = lists + handler;

		int32_t size = r.sleb ( );
		int32_t typed = size < 0 ? -size : size;

		for ( int32_t k = 0; k < typed && k < 1024 && !r.failed; k++ ) {

			uint32_t type = r.uleb ( );
			uint32_t address = r.uleb ( );

			if ( r.failed || address >= sim.units )
				break;

			java::catch_entry& made = state.handlers.emplace ( );

			made.start = start;
			made.end = start + count;
			made.target = address;
			made.type = type_of ( state, part, type );

		}

		if ( size <= 0 && !r.failed ) {

			uint32_t address = r.uleb ( );

			if ( !r.failed && address < sim.units ) {

				java::catch_entry& made = state.handlers.emplace ( );

				made.start = start;
				made.end = start + count;
				made.target = address;
				made.any = true;
				made.type = java::object_type ( state, L"java.lang.Throwable" );

			}

		}

	}

}

void decompiler::dalvik::build_blocks ( java::method_state& state, dex_sim& sim ) {

	uint32_t units = sim.units;
	base::list < uint8_t > leaders;

	leaders.fill ( static_cast < size_t > ( units + 1 ), 0 );
	leaders [ 0 ] = 1;

	auto unit_of = [ & ] ( uint64_t address ) -> int64_t {

		if ( address < sim.code_address )
			return -1;

		uint64_t value = ( address - sim.code_address ) / 2;

		return value <= units ? static_cast < int64_t > ( value ) : -1;

	};

	auto mark = [ & ] ( int64_t unit ) {

		if ( unit >= 0 && unit <= units )
			leaders [ static_cast < size_t > ( unit ) ] = 1;

	};

	const loader::binary& file = *sim.from.file;

	for ( int32_t i = 0; i < sim.code.count ( ); i++ ) {

		const ::dalvik::instruction& ins = sim.code [ static_cast < size_t > ( i ) ];

		if ( ins.opcode == 0x2B || ins.opcode == 0x2C ) {

			uint64_t payload = ins.payload ( );

			if ( payload && payload + 4 <= file.size ) {

				const uint8_t* bytes = file.data + payload;
				uint32_t total = static_cast < uint32_t > ( bytes [ 2 ] | ( bytes [ 3 ] << 8 ) );
				uint64_t targets = ins.opcode == 0x2B ? 8 : 4 + total * 4ull;

				for ( uint32_t k = 0; k < total && payload + targets + k * 4ull + 4 <= file.size; k++ )
					mark ( unit_of ( ins.address + static_cast < int64_t > ( ::dalvik::read_int ( bytes, targets + k * 4ull ) ) * 2 ) );

			}

			mark ( unit_of ( ins.next ( ) ) );

			continue;

		}

		switch ( ins.control ) {

			case ::dalvik::flow::JUMP:
			case ::dalvik::flow::BRANCH:
				mark ( unit_of ( ins.target ( ) ) );
				mark ( unit_of ( ins.next ( ) ) );
				break;

			case ::dalvik::flow::RETURN:
			case ::dalvik::flow::STOP:
				mark ( unit_of ( ins.next ( ) ) );
				break;

			default:
				break;

		}

	}

	for ( const java::catch_entry& entry : state.handlers ) {

		mark ( entry.start );
		mark ( entry.end );
		mark ( entry.target );

	}

	for ( int32_t i = 1; i < sim.code.count ( ); i++ ) {

		const ::dalvik::instruction& ins = sim.code [ static_cast < size_t > ( i ) ];
		uint16_t before = sim.code [ static_cast < size_t > ( i - 1 ) ].opcode;
		bool call = ( before >= 0x6E && before <= 0x78 ) || before == 0x24 || before == 0x25 || before >= 0xFA;

		if ( ins.opcode >= 0x0A && ins.opcode <= 0x0C && call )
			leaders [ static_cast < size_t > ( unit_of ( ins.address ) ) ] = 0;

	}

	sim.block_of.fill ( static_cast < size_t > ( units + 1 ), -1 );
	sim.first.clear ( );
	sim.count.clear ( );
	state.blocks.clear ( );

	for ( int32_t i = 0; i < sim.code.count ( ); i++ ) {

		const ::dalvik::instruction& ins = sim.code [ static_cast < size_t > ( i ) ];
		int64_t unit = unit_of ( ins.address );

		if ( leaders [ static_cast < size_t > ( unit ) ] || state.blocks.empty ( ) ) {

			java::block& made = state.blocks.emplace ( );

			made.start = static_cast < uint32_t > ( unit );
			made.address = ins.address;
			made.simulated = true;
			sim.block_of [ static_cast < size_t > ( unit ) ] = state.blocks.count ( ) - 1;
			sim.first.push ( i );
			sim.count.push ( 0 );

		}

		sim.count.back ( )++;
		state.blocks.back ( ).end = static_cast < uint32_t > ( unit + ins.length / 2 );
		state.blocks.back ( ).last_address = ins.address;

	}

	auto block_for = [ & ] ( uint64_t address ) {

		int64_t unit = unit_of ( address );

		return unit >= 0 ? sim.block_of [ static_cast < size_t > ( unit ) ] : -1;

	};

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		java::block& block = java::block_at ( state, b );
		const ::dalvik::instruction& last = sim.code [ static_cast < size_t > ( sim.first [ static_cast < size_t > ( b ) ] + sim.count [ static_cast < size_t > ( b ) ] - 1 ) ];
		int32_t next = b + 1 < state.blocks.count ( ) ? b + 1 : -1;

		if ( last.opcode == 0x2B || last.opcode == 0x2C ) {

			block.exit = java::exit_kind::SWITCH;
			block.fall = next;

			continue;

		}

		switch ( last.control ) {

			case ::dalvik::flow::JUMP:
				block.exit = java::exit_kind::JUMP;
				block.taken = block_for ( last.target ( ) );
				break;

			case ::dalvik::flow::BRANCH:
				block.exit = java::exit_kind::BRANCH;
				block.taken = block_for ( last.target ( ) );
				block.fall = next;
				break;

			case ::dalvik::flow::RETURN:
				block.exit = java::exit_kind::RETURN;
				break;

			case ::dalvik::flow::STOP:
				block.exit = java::exit_kind::THROW;
				break;

			default:
				block.exit = next >= 0 ? java::exit_kind::FALL : java::exit_kind::NONE;
				block.taken = next;
				break;

		}

	}

	for ( java::catch_entry& entry : state.handlers ) {

		entry.block = entry.target <= units ? sim.block_of [ entry.target ] : -1;

		if ( entry.block >= 0 )
			java::block_at ( state, entry.block ).handler = true;

	}

}

bool decompiler::dalvik::lift_blocks ( java::method_state& state, dex_sim& sim ) {

	for ( int32_t b = 0; b < state.blocks.count ( ) && !state.failed; b++ ) {

		int32_t first = sim.first [ static_cast < size_t > ( b ) ];
		int32_t last = first + sim.count [ static_cast < size_t > ( b ) ];

		sim.block = b;
		sim.pending.fill ( static_cast < size_t > ( state.storage_count ), -1 );

		for ( int32_t i = first; i < last && !state.failed; )
			i += lift_instruction ( state, sim, i );

	}

	return !state.failed;

}

bool decompiler::dalvik::prepare_method ( java::method_state& state, const loader::dex_image& image, const loader::binary& file, int32_t method ) {

	dex_sim* sim = new dex_sim ( );
	bool ok = false;

	if ( source_for ( image, file, method, sim->from ) ) {

		prepare_header ( state, sim->from );

		if ( decode_code ( state, *sim ) ) {

			read_tries ( state, *sim );
			build_blocks ( state, *sim );
			ok = lift_blocks ( state, *sim );

		}

	} else {

		state.failed = true;
		state.problem = L"the method isn't in the dex method table";

	}

	delete sim;

	return ok && !state.failed;

}

bool decompiler::dalvik::build_method ( java::method_state& state, const loader::dex_image& image, const loader::binary& file, int32_t method ) {

	if ( !prepare_method ( state, image, file, method ) )
		return false;

	return java::run_method ( state );

}
