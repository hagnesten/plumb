#include "analysis/managed/managed.h"
#include "analysis/cil/cil.h"
#include "analysis/jvm/jvm.h"
#include "cil/decoder/decoder.h"
#include "jvm/decoder/decoder.h"
#include "loader/clr/metadata/metadata.h"
#include "loader/clr/names/names.h"
#include "loader/jvm/classfile/classfile.h"
#include "loader/script/model/model.h"
#include "bytecode/python/python.h"
#include "bytecode/lua/lua.h"
#include "base/strings/strings.h"
#include "base/clock/clock.h"
#include "base/sort/sort.h"

x86::flow analysis::cil_control ( cil::flow value ) {

	switch ( value ) {

		case cil::flow::CALL:
			return x86::flow::CALL;

		case cil::flow::JUMP:
		case cil::flow::SWITCH:
			return x86::flow::JUMP;

		case cil::flow::BRANCH:
			return x86::flow::BRANCH;

		case cil::flow::RETURN:
			return x86::flow::RETURN;

		case cil::flow::STOP:
			return x86::flow::STOP;

		default:
			return x86::flow::NONE;

	}

}

x86::flow analysis::jvm_control ( jvm::flow value ) {

	switch ( value ) {

		case jvm::flow::CALL:
			return x86::flow::CALL;

		case jvm::flow::JUMP:
		case jvm::flow::SWITCH:
			return x86::flow::JUMP;

		case jvm::flow::BRANCH:
			return x86::flow::BRANCH;

		case jvm::flow::RETURN:
			return x86::flow::RETURN;

		case jvm::flow::STOP:
			return x86::flow::STOP;

		default:
			return x86::flow::NONE;

	}

}

x86::flow analysis::script_control ( bytecode::flow value ) {

	switch ( value ) {

		case bytecode::flow::CALL:
			return x86::flow::CALL;

		case bytecode::flow::JUMP:
			return x86::flow::JUMP;

		case bytecode::flow::BRANCH:
			return x86::flow::BRANCH;

		case bytecode::flow::RETURN:
			return x86::flow::RETURN;

		case bytecode::flow::STOP:
			return x86::flow::STOP;

		default:
			return x86::flow::NONE;

	}

}

bool analysis::script_read ( const loader::binary& file, isa cpu, uint64_t address, uint64_t origin, managed_ins& out ) {

	if ( !file.script )
		return false;

	int32_t index = file.script->function_at ( address );

	if ( index < 0 )
		return false;

	const loader::script_function& item = file.script->functions [ static_cast < size_t > ( index ) ];
	bool decoded = false;

	if ( cpu == isa::PYTHON ) {

		bytecode::python_code unit;

		unit.minor = file.script->minor;
		unit.code = file.data + item.address;
		unit.size = item.size;
		unit.constants = &item.constants;
		unit.names = &item.names;
		unit.locals = &item.locals;
		unit.cells = &item.cells;
		decoded = item.address + item.size <= file.size && bytecode::python_decode ( unit, address - item.address, item.address, out.script );

	} else if ( cpu == isa::LUA )
		decoded = bytecode::lua_decode ( *file.script, file.data, file.size, index, address, out.script );

	if ( !decoded || !out.script.length )
		return false;

	out.origin = origin ? origin : item.address;
	out.length = out.script.length;
	out.control = script_control ( out.script.control );
	out.direct = out.script.labeled || ( out.script.target && ( out.script.control == bytecode::flow::JUMP || out.script.control == bytecode::flow::BRANCH ) );
	out.target = out.script.target;

	return true;

}

void analysis::managed_set_bit ( uint64_t* words, uint64_t index ) {

	words [ index >> 6 ] |= 1ull << ( index & 63 );

}

const char* analysis::managed_ins::name ( ) const {

	const char* text = scripted ( ) ? script.name : ( cpu == isa::CIL ? il.name : java.name );

	return text ? text : "(bad)";

}

bool analysis::managed_read ( const loader::binary& file, isa cpu, const uint8_t* bytes, size_t room, uint64_t address, uint64_t origin, managed_ins& out ) {

	out = managed_ins ( );
	out.cpu = cpu;
	out.address = address;
	out.origin = origin;

	if ( cpu == isa::PYTHON || cpu == isa::LUA )
		return script_read ( file, cpu, address, origin, out );

	if ( cpu == isa::CIL ) {

		if ( !cil::decode ( bytes, room, address, out.il ) )
			return false;

		out.length = out.il.length;
		out.control = cil_control ( out.il.control );

		if ( out.il.labeled ( ) ) {

			out.direct = true;
			out.target = out.il.target ( );

		} else if ( out.il.kind == cil::operand::METHOD && out.control != x86::flow::NONE ) {

			out.target = cil_call_target ( file, out.il.token );
			out.direct = out.target != 0;

		}

		return true;

	}

	if ( cpu == isa::JVM ) {

		if ( !jvm::decode ( bytes, room, address, origin, out.java ) )
			return false;

		out.length = out.java.length;
		out.control = jvm_control ( out.java.control );

		if ( out.java.labeled ( ) ) {

			out.direct = true;
			out.target = out.java.target ( );

		} else if ( out.control == x86::flow::CALL && out.java.kind != jvm::operand::DYNAMIC ) {

			out.target = jvm_call_target ( file, address, out.java.index );
			out.direct = out.target != 0;

		}

		return true;

	}

	return false;

}

bool analysis::managed_decode ( const database& db, uint64_t address, managed_ins& out ) {

	int32_t index = db.map_of ( address );

	if ( index < 0 || !db.file )
		return false;

	const code_map& map = db.maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;

	if ( offset >= map.decodable )
		return false;

	uint64_t origin = address;
	uint64_t limit = map.start + map.decodable;
	int32_t owner = db.function_at ( address );

	if ( owner >= 0 ) {

		origin = db.functions [ static_cast < size_t > ( owner ) ].start;
		limit = base::min ( limit, db.functions [ static_cast < size_t > ( owner ) ].end );

	}

	if ( address >= limit )
		return false;

	return managed_read ( *db.file, db.cpu, db.file->data + map.offset + offset, static_cast < size_t > ( limit - address ), address, origin, out );

}

bool analysis::managed_flow ( const database& db, uint64_t address, flow_step& out ) {

	managed_ins ins;

	if ( !managed_decode ( db, address, ins ) )
		return false;

	out.next = ins.next ( );
	out.control = ins.control;
	out.direct = ins.direct && ins.control != x86::flow::CALL;
	out.target = out.direct ? ins.target : 0;

	return true;

}

bool analysis::managed_nop ( const managed_ins& ins ) {

	if ( ins.scripted ( ) )
		return ins.script.name && ( base::same_text ( ins.script.name, "NOP" ) || base::same_text ( ins.script.name, "CACHE" ) );

	return ins.cpu == isa::CIL ? ins.il.code == 0x00 : ins.java.code == 0x00;

}

void analysis::managed_cases ( const managed_ins& ins, base::list < uint64_t >& out ) {

	out.clear ( );

	if ( ins.cpu == isa::CIL && ins.il.kind == cil::operand::SWITCH ) {

		for ( uint32_t i = 0; i < ins.il.cases; i++ )
			out.push ( ins.il.case_target ( i ) );

		out.push ( ins.il.next ( ) );

	} else if ( ins.cpu == isa::JVM && ( ins.java.kind == jvm::operand::TABLE || ins.java.kind == jvm::operand::LOOKUP ) ) {

		for ( uint32_t i = 0; i < ins.java.cases; i++ )
			out.push ( ins.java.case_target ( i ) );

		out.push ( ins.java.fallback_target ( ) );

	}

}

bool analysis::managed_switch ( const database& db, uint64_t address, base::list < uint64_t >& out ) {

	managed_ins ins;

	out.clear ( );

	if ( !managed_decode ( db, address, ins ) )
		return false;

	managed_cases ( ins, out );

	return !out.empty ( );

}

void analysis::managed_refs ( const loader::binary& file, const managed_ins& ins, base::list < managed_ref >& out ) {

	out.clear ( );

	if ( ins.control == x86::flow::BRANCH || ins.control == x86::flow::JUMP ) {

		if ( ins.direct && ins.control == x86::flow::BRANCH ) {

			managed_ref& item = out.emplace ( );

			item.target = ins.target;
			item.type = ref::BRANCH;

		} else if ( ins.direct ) {

			managed_ref& item = out.emplace ( );

			item.target = ins.target;
			item.type = ref::JUMP;

		}

		base::list < uint64_t > cases;

		managed_cases ( ins, cases );

		for ( uint64_t target : cases ) {

			managed_ref& item = out.emplace ( );

			item.target = target;
			item.type = ref::TABLE;

		}

	}

	if ( ins.cpu == isa::CIL )
		cil_refs ( file, ins, out );
	else if ( ins.cpu == isa::JVM )
		jvm_refs ( file, ins, out );

}

void analysis::managed_roots ( const database& db, uint64_t function, base::list < uint64_t >& out ) {

	out.clear ( );

	if ( !db.file )
		return;

	if ( db.cpu == isa::CIL )
		cil_roots ( *db.file, function, out );
	else if ( db.cpu == isa::JVM )
		jvm_roots ( *db.file, function, out );

}

bool analysis::managed_build ( database& db, const loader::binary& source, double started ) {

	bool java = source.arch == loader::machine::JVM;

	db.cpu = java ? isa::JVM : ( source.arch == loader::machine::PYTHON ? isa::PYTHON : ( source.arch == loader::machine::LUA ? isa::LUA : isa::CIL ) );
	db.arm = false;
	db.long_mode = source.wide ( );
	db.threads = 1;

	for ( int32_t i = 0; i < source.sections.count ( ); i++ ) {

		const loader::section& item = source.sections [ static_cast < size_t > ( i ) ];

		if ( item.type != loader::kind::CODE || !item.raw )
			continue;

		code_map& map = db.maps.emplace ( );

		map.start = item.address;
		map.size = base::max ( item.size, item.raw );
		map.decodable = base::min ( item.size ? item.size : item.raw, item.raw );
		map.offset = item.offset;
		map.section = i;
		map.words = ( map.size + 63 ) / 64 + 1;
		map.starts = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );
		map.covered = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );
		map.labels = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );
		db.code_bytes += map.decodable;

	}

	for ( const loader::symbol& item : source.functions ) {

		if ( !db.functions.empty ( ) && db.functions.back ( ).start == item.address )
			continue;

		uint32_t size = 0;

		if ( java && source.java ) {

			int32_t method = source.java->method_at ( item.address - source.base );

			size = method >= 0 ? source.java->methods [ static_cast < size_t > ( method ) ].code_size : 0;

		} else if ( source.script ) {

			int32_t index = source.script->function_at ( item.address );

			size = index >= 0 ? static_cast < uint32_t > ( source.script->functions [ static_cast < size_t > ( index ) ].size ) : 0;

		} else if ( source.dotnet ) {

			int32_t method = source.dotnet->method_at ( item.address );

			size = method >= 0 ? source.dotnet->methods [ static_cast < size_t > ( method ) ].code_size : 0;

		}

		if ( !size || db.map_of ( item.address ) < 0 )
			continue;

		function_info& made = db.functions.emplace ( );

		made.start = item.address;
		made.end = item.address + size;
		made.flags = NAMED | FROM_SYMBOLS | ( item.type == loader::symbol_kind::ENTRY ? FROM_ENTRY : 0 );
		made.name = db.names.count ( );
		db.names.push ( item.name );

	}

	return managed_scan ( db, source, started );

}

void analysis::managed_maps ( database& db, const loader::binary& source ) {

	for ( int32_t i = 0; i < source.sections.count ( ); i++ ) {

		const loader::section& item = source.sections [ static_cast < size_t > ( i ) ];

		if ( item.type != loader::kind::CODE || !item.raw )
			continue;

		code_map& map = db.maps.emplace ( );

		map.start = item.address;
		map.size = base::max ( item.size, item.raw );
		map.decodable = base::min ( item.size ? item.size : item.raw, item.raw );
		map.offset = item.offset;
		map.section = i;
		map.words = ( map.size + 63 ) / 64 + 1;
		map.starts = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );
		map.covered = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );
		map.labels = static_cast < uint64_t* > ( runtime_allocate_zero ( sizeof ( uint64_t ) * map.words ) );
		db.code_bytes += map.decodable;

	}

}

bool analysis::managed_mixed ( database& db, const loader::binary& source, double started ) {

	if ( !source.dotnet )
		return false;

	const loader::clr::model& model = *source.dotnet;

	db.file = &source;
	db.cpu = isa::CIL;
	db.arm = false;
	db.long_mode = source.wide ( );
	db.threads = 1;
	managed_maps ( db, source );

	for ( int32_t index : model.by_code ) {

		const loader::clr::method_info& item = model.methods [ static_cast < size_t > ( index ) ];

		if ( !item.code_size || db.map_of ( item.code ) < 0 || ( !db.functions.empty ( ) && db.functions.back ( ).start == item.code ) )
			continue;

		base::writer name;
		function_info& made = db.functions.emplace ( );

		loader::clr::method_title ( model, index, name );
		made.start = item.code;
		made.end = item.code + item.code_size;
		made.flags = NAMED | FROM_SYMBOLS;
		made.name = db.names.count ( );
		db.names.push ( base::text ( name.text ( ) ) );

	}

	return managed_scan ( db, source, started );

}

bool analysis::managed_scan ( database& db, const loader::binary& source, double started ) {

	base::sort ( db.functions.data ( ), db.functions.count ( ), [ ] ( const function_info& a, const function_info& b ) { return a.start < b.start; } );

	base::list < keyed_ref > keyed;
	base::list < managed_ref > found;
	base::list < uint64_t > roots;

	auto label = [ & ] ( uint64_t target ) {

		int32_t index = db.map_of ( target );

		if ( index >= 0 )
			managed_set_bit ( db.maps [ static_cast < size_t > ( index ) ].labels, target - db.maps [ static_cast < size_t > ( index ) ].start );

	};

	for ( function_info& item : db.functions ) {

		int32_t index = db.map_of ( item.start );
		code_map& map = db.maps [ static_cast < size_t > ( index ) ];
		uint64_t limit = base::min ( item.end, map.start + map.decodable );
		uint64_t at = item.start;

		while ( at < limit ) {

			managed_ins ins;
			uint64_t offset = at - map.start;

			if ( !managed_read ( source, db.cpu, source.data + map.offset + offset, static_cast < size_t > ( limit - at ), at, item.start, ins ) ) {

				managed_set_bit ( map.starts, offset );
				managed_set_bit ( map.covered, offset );
				at++;

				continue;

			}

			managed_set_bit ( map.starts, offset );
			atomic_cover ( map.covered, offset, base::min ( static_cast < uint64_t > ( ins.length ), limit - at ) );
			db.decoded++;
			managed_refs ( source, ins, found );

			for ( const managed_ref& entry : found ) {

				if ( entry.target < source.base || entry.target - source.base > 0xFFFFFFFFull )
					continue;

				if ( entry.type == ref::BRANCH || entry.type == ref::JUMP || entry.type == ref::TABLE ) {

					if ( entry.target < item.start || entry.target >= item.end )
						continue;

					label ( entry.target );

				}

				keyed_ref made;

				made.key = ( ( entry.target - source.base ) << 32 ) | ( at - source.base );
				made.type = static_cast < uint8_t > ( entry.type );
				keyed.push ( made );

			}

			at = ins.next ( );

		}

		managed_roots ( db, item.start, roots );

		for ( uint64_t target : roots ) {

			if ( target > item.start && target < item.end )
				label ( target );

		}

	}

	radix_sort ( keyed, [ ] ( const keyed_ref& value ) { return value.key; } );
	db.refs.reserve ( keyed.size ( ) );

	for ( size_t i = 0; i < keyed.size ( ); i++ ) {

		if ( i && keyed [ i ].key == keyed [ i - 1 ].key && keyed [ i ].type == keyed [ i - 1 ].type )
			continue;

		xref item;

		item.target = static_cast < uint32_t > ( keyed [ i ].key >> 32 );
		item.source = static_cast < uint32_t > ( keyed [ i ].key );
		item.type = static_cast < ref > ( keyed [ i ].type );
		db.refs.push ( item );

	}

	for ( code_map& map : db.maps ) {

		for ( uint64_t w = 0; w < map.words; w++ )
			map.labels [ w ] &= map.starts [ w ];

	}

	for ( const function_info& item : db.functions ) {

		code_map& map = db.maps [ static_cast < size_t > ( db.map_of ( item.start ) ) ];
		uint64_t offset = item.start - map.start;

		map.labels [ offset >> 6 ] &= ~( 1ull << ( offset & 63 ) );

	}

	for ( code_map& map : db.maps )
		build_ranks ( map );

	for ( function_info& item : db.functions ) {

		const code_map& map = db.maps [ static_cast < size_t > ( db.map_of ( item.start ) ) ];
		uint64_t low = item.start - map.start;
		uint64_t high = base::min ( item.end, map.start + map.size ) - map.start;
		int32_t first = 0;
		int32_t count = 0;

		item.instructions = static_cast < uint32_t > ( rank ( map.starts, map.start_rank, high ) - rank ( map.starts, map.start_rank, low ) );
		item.blocks = static_cast < uint32_t > ( rank ( map.labels, map.label_rank, high ) - rank ( map.labels, map.label_rank, low ) ) + 1;
		db.refs_to ( item.start, first, count );

		for ( int32_t k = 0; k < count; k++ ) {

			if ( db.refs [ static_cast < size_t > ( first + k ) ].type == ref::CALL )
				item.callers++;

		}

	}

	db.seconds = base::seconds ( ) - started;
	db.ready = true;

	return true;

}