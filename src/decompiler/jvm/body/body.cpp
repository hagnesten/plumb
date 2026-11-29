#include "decompiler/jvm/body/body.h"
#include "decompiler/java/types/types.h"
#include "decompiler/java/pipeline/pipeline.h"
#include "jvm/decoder/decoder.h"
#include "loader/jvm/names/names.h"
#include "loader/binary/binary.h"

bool decompiler::jvm::source_of ( const loader::jvm::model& source, const loader::binary& file, int32_t method, jvm_source& out ) {

	if ( method < 0 || method >= source.methods.count ( ) )
		return false;

	out.source = &source;
	out.file = &file;
	out.method = method;
	out.owner = source.methods [ static_cast < size_t > ( method ) ].owner;
	out.base = file.base;

	return read_layout ( source, out.owner, out.layout );

}

void decompiler::jvm::prepare_header ( java::method_state& state, const jvm_source& from ) {

	const loader::jvm::model& source = *from.source;
	const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( from.method ) ];
	base::writer owner;

	loader::jvm::class_title ( source, item.owner, owner );
	state.owner = java::add_text ( state, owner.text ( ) );
	state.method_name = pool_text ( state, from, item.name, false );
	state.is_static = ( item.access & 0x0008 ) != 0;
	state.is_ctor = java::text_is ( state, state.method_name, L"<init>" );
	state.is_init = java::text_is ( state, state.method_name, L"<clinit>" );
	state.code = item.body ? from.base + item.code : 0;
	state.self_type.kind = java::type_kind::OBJECT;
	state.self_type.name = state.owner;

	base::writer package;

	if ( java::package_of ( owner.text ( ), package ) )
		state.package = java::add_text ( state, package.text ( ) );

	base::writer shape;

	utf8_text ( source, item.owner, item.descriptor, shape );

	java::method_shape parsed;

	java::parse_method ( state, shape.text ( ), parsed );
	state.result = parsed.result;
	state.params = parsed.params;

	int32_t index = method_index ( source, item.owner, from.method );

	if ( from.layout.ok && index >= 0 && index < from.layout.methods.count ( ) ) {

		uint64_t member = from.layout.methods [ static_cast < size_t > ( index ) ];
		uint64_t body = 0;
		uint32_t length = 0;

		if ( find_attribute ( source, item.owner, member + 6, from.layout.end, "Signature", body, length ) && length >= 2 ) {

			base::writer text;

			utf8_text ( source, item.owner, source.u16 ( body ), text );

			java::method_shape generic;

			if ( java::parse_signature ( state, text.text ( ), generic ) && generic.params.count ( ) == state.params.count ( ) ) {

				for ( int32_t i = 0; i < generic.params.count ( ); i++ )
					state.params [ static_cast < size_t > ( i ) ].generic = generic.params [ static_cast < size_t > ( i ) ].generic;

				state.result.generic = generic.result.generic;

			}

		}

	}

	int32_t slot = state.is_static ? 0 : 1;

	state.param_storage.clear ( );
	state.param_names.clear ( );
	state.self_storage = state.is_static ? -1 : 0;

	for ( const java::java_type& param : state.params ) {

		state.param_storage.push ( slot );
		state.param_names.push ( -1 );
		slot += java::is_wide ( param ) ? 2 : 1;

	}

	read_parameters ( state, from );

}

void decompiler::jvm::read_parameters ( java::method_state& state, const jvm_source& from ) {

	const loader::jvm::model& source = *from.source;
	const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( from.method ) ];
	int32_t index = method_index ( source, item.owner, from.method );

	if ( !from.layout.ok || index < 0 || index >= from.layout.methods.count ( ) )
		return;

	uint64_t body = 0;
	uint32_t length = 0;

	if ( !find_attribute ( source, item.owner, from.layout.methods [ static_cast < size_t > ( index ) ] + 6, from.layout.end, "MethodParameters", body, length ) || length < 1 )
		return;

	uint32_t count = source.data [ body ];

	for ( uint32_t i = 0; i < count && i < static_cast < uint32_t > ( state.param_names.count ( ) ) && 1 + i * 4ull + 4 <= length; i++ ) {

		uint32_t name = source.u16 ( body + 1 + i * 4ull );

		if ( name )
			state.param_names [ static_cast < size_t > ( i ) ] = pool_text ( state, from, name, false );

	}

}

bool decompiler::jvm::decode_code ( java::method_state& state, jvm_sim& sim ) {

	const loader::jvm::model& source = *sim.from.source;
	const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( sim.from.method ) ];

	if ( !item.body || item.code + item.code_size > source.size ) {

		state.failed = true;
		state.problem = L"the method has no readable code";

		return false;

	}

	const uint8_t* bytes = source.data + item.code;
	uint64_t origin = sim.from.base + item.code;

	sim.code.clear ( );
	sim.code_address = origin;
	sim.code_size = item.code_size;
	sim.max_locals = item.max_locals;
	sim.max_stack = item.max_stack;

	for ( uint32_t pc = 0; pc < item.code_size; ) {

		::jvm::instruction ins;

		if ( !::jvm::decode ( bytes + pc, item.code_size - pc, origin + pc, origin, ins ) || !ins.length ) {

			state.failed = true;
			state.problem = L"an instruction couldn't be decoded";

			return false;

		}

		sim.code.push ( ins );
		pc += ins.length;

	}

	state.instruction_count = sim.code.count ( );

	return true;

}

void decompiler::jvm::build_blocks ( java::method_state& state, jvm_sim& sim ) {

	uint32_t size = sim.code_size;
	base::list < uint8_t > leaders;
	base::list < uint8_t > starts;

	leaders.fill ( static_cast < size_t > ( size + 1 ), 0 );
	starts.fill ( static_cast < size_t > ( size + 1 ), 0 );
	leaders [ 0 ] = 1;

	auto mark = [ & ] ( uint64_t address ) {

		if ( address >= sim.code_address && address - sim.code_address <= size )
			leaders [ static_cast < size_t > ( address - sim.code_address ) ] = 1;

	};

	for ( const ::jvm::instruction& ins : sim.code ) {

		starts [ ins.offset ( ) ] = 1;

		switch ( ins.control ) {

			case ::jvm::flow::JUMP:
			case ::jvm::flow::BRANCH:
				mark ( ins.target ( ) );
				mark ( ins.next ( ) );
				break;

			case ::jvm::flow::SWITCH:

				for ( uint32_t k = 0; k < ins.cases; k++ )
					mark ( ins.case_target ( k ) );

				mark ( ins.fallback_target ( ) );
				mark ( ins.next ( ) );

				break;

			case ::jvm::flow::RETURN:
			case ::jvm::flow::STOP:
				mark ( ins.next ( ) );
				break;

			default:
				break;

		}

	}

	const loader::jvm::model& source = *sim.from.source;
	const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( sim.from.method ) ];

	for ( uint32_t h = 0; h < item.handler_count; h++ ) {

		loader::jvm::handler part = source.handler_at ( sim.from.method, h );

		mark ( sim.code_address + part.start );
		mark ( sim.code_address + part.end );
		mark ( sim.code_address + part.target );

	}

	sim.block_of.fill ( static_cast < size_t > ( size + 1 ), -1 );
	sim.first.clear ( );
	sim.count.clear ( );
	state.blocks.clear ( );

	for ( int32_t i = 0; i < sim.code.count ( ); i++ ) {

		const ::jvm::instruction& ins = sim.code [ static_cast < size_t > ( i ) ];
		uint32_t pc = ins.offset ( );

		if ( leaders [ pc ] || state.blocks.empty ( ) ) {

			java::block& made = state.blocks.emplace ( );

			made.start = pc;
			made.address = ins.address;
			sim.block_of [ pc ] = state.blocks.count ( ) - 1;
			sim.first.push ( i );
			sim.count.push ( 0 );

		}

		sim.count.back ( )++;
		state.blocks.back ( ).end = pc + ins.length;
		state.blocks.back ( ).last_address = ins.address;

	}

	auto block_for = [ & ] ( uint64_t address ) {

		if ( address < sim.code_address || address - sim.code_address > size )
			return -1;

		return sim.block_of [ static_cast < size_t > ( address - sim.code_address ) ];

	};

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		java::block& block = java::block_at ( state, b );
		const ::jvm::instruction& last = sim.code [ static_cast < size_t > ( sim.first [ static_cast < size_t > ( b ) ] + sim.count [ static_cast < size_t > ( b ) ] - 1 ) ];
		int32_t next = b + 1 < state.blocks.count ( ) ? b + 1 : -1;

		switch ( last.control ) {

			case ::jvm::flow::JUMP:
				block.exit = java::exit_kind::JUMP;
				block.taken = block_for ( last.target ( ) );
				break;

			case ::jvm::flow::BRANCH:
				block.exit = java::exit_kind::BRANCH;
				block.taken = block_for ( last.target ( ) );
				block.fall = next;
				break;

			case ::jvm::flow::SWITCH:
				block.exit = java::exit_kind::SWITCH;
				block.fall = block_for ( last.fallback_target ( ) );

				for ( uint32_t k = 0; k < last.cases; k++ ) {

					block.cases.push ( block_for ( last.case_target ( k ) ) );
					block.keys.push ( last.kind == ::jvm::operand::TABLE ? static_cast < int64_t > ( last.low ) + k : last.case_key ( k ) );

				}

				break;

			case ::jvm::flow::RETURN:
				block.exit = java::exit_kind::RETURN;
				break;

			case ::jvm::flow::STOP:
				block.exit = java::exit_kind::THROW;
				break;

			default:
				block.exit = next >= 0 ? java::exit_kind::FALL : java::exit_kind::NONE;
				block.taken = next;
				break;

		}

	}

}

void decompiler::jvm::read_handlers ( java::method_state& state, jvm_sim& sim ) {

	const loader::jvm::model& source = *sim.from.source;
	const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( sim.from.method ) ];

	state.handlers.clear ( );

	for ( uint32_t h = 0; h < item.handler_count; h++ ) {

		loader::jvm::handler part = source.handler_at ( sim.from.method, h );

		if ( part.target >= sim.code_size || part.start >= part.end )
			continue;

		java::catch_entry& made = state.handlers.emplace ( );

		made.start = part.start;
		made.end = part.end;
		made.target = part.target;
		made.block = sim.block_of [ part.target ];
		made.any = part.type == 0;

		if ( part.type )
			made.type = class_type ( state, sim.from, part.type );
		else
			made.type = java::object_type ( state, L"java.lang.Throwable" );

		if ( made.block >= 0 )
			java::block_at ( state, made.block ).handler = true;

	}

}

void decompiler::jvm::read_locals ( java::method_state& state, jvm_sim& sim ) {

	const loader::jvm::model& source = *sim.from.source;
	const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( sim.from.method ) ];
	uint64_t attributes = code_attributes ( source, sim.from.method );
	uint64_t end = sim.from.layout.end;
	uint64_t body = 0;
	uint32_t length = 0;

	state.debug.clear ( );

	if ( find_attribute ( source, item.owner, attributes, end, "LocalVariableTable", body, length ) && length >= 2 ) {

		uint32_t count = source.u16 ( body );

		for ( uint32_t i = 0; i < count && 2 + i * 10ull + 10 <= length; i++ ) {

			uint64_t at = body + 2 + i * 10ull;
			uint32_t start = source.u16 ( at );
			uint32_t span = source.u16 ( at + 2 );
			base::writer shape;

			utf8_text ( source, item.owner, source.u16 ( at + 6 ), shape );

			java::debug_local& made = state.debug.emplace ( );

			made.storage = source.u16 ( at + 8 );
			made.start = sim.code_address + start;
			made.end = sim.code_address + start + span;
			made.name = pool_text ( state, sim.from, source.u16 ( at + 4 ), false );
			made.type = descriptor_type ( state, shape.text ( ) );

		}

	}

	if ( find_attribute ( source, item.owner, attributes, end, "LocalVariableTypeTable", body, length ) && length >= 2 ) {

		uint32_t count = source.u16 ( body );

		for ( uint32_t i = 0; i < count && 2 + i * 10ull + 10 <= length; i++ ) {

			uint64_t at = body + 2 + i * 10ull;
			uint64_t start = sim.code_address + source.u16 ( at );
			int32_t storage = source.u16 ( at + 8 );
			base::writer signature;

			utf8_text ( source, item.owner, source.u16 ( at + 6 ), signature );

			for ( java::debug_local& local : state.debug ) {

				if ( local.storage != storage || local.start != start )
					continue;

				base::writer shown;
				const wchar_t* cursor = signature.text ( );
				const wchar_t* stop = cursor + signature.size ( );

				java::signature_type ( state, cursor, stop, shown );
				local.type.generic = java::add_text ( state, shown.text ( ) );

			}

		}

	}

}

bool decompiler::jvm::prepare_method ( java::method_state& state, const loader::jvm::model& source, const loader::binary& file, int32_t method ) {

	jvm_sim* sim = new jvm_sim ( );
	bool ok = false;

	if ( source_of ( source, file, method, sim->from ) ) {

		prepare_header ( state, sim->from );

		if ( decode_code ( state, *sim ) ) {

			sim->slot_base = sim->max_locals;
			state.storage_count = sim->max_locals + sim->max_stack;
			state.temporary.fill ( static_cast < size_t > ( state.storage_count ), 0 );

			for ( int32_t s = sim->max_locals; s < state.storage_count; s++ )
				state.temporary [ static_cast < size_t > ( s ) ] = 1;

			build_blocks ( state, *sim );
			read_handlers ( state, *sim );
			read_locals ( state, *sim );

			if ( !state.debug.empty ( ) ) {

				for ( int32_t s = 0; s < sim->max_locals; s++ )
					state.temporary [ static_cast < size_t > ( s ) ] = 1;

			}

			ok = simulate ( state, *sim );

		}

	} else {

		state.failed = true;
		state.problem = L"the class layout couldn't be read";

	}

	delete sim;

	return ok && !state.failed;

}

bool decompiler::jvm::build_method ( java::method_state& state, const loader::jvm::model& source, const loader::binary& file, int32_t method ) {

	if ( !prepare_method ( state, source, file, method ) )
		return false;

	return java::run_method ( state );

}
