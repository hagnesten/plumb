#include "analysis/described/described.h"
#include "cpus/registry/registry.h"
#include "isa/matcher/matcher.h"
#include "isa/flow/flow.h"

bool analysis::described_machine ( loader::machine arch ) {

	return cpus::described ( arch ) != nullptr;

}

const ::isa::description* analysis::described_cpu ( const database& db ) {

	return db.file ? cpus::described ( db.file->arch ) : nullptr;

}

bool analysis::described_read ( const database& db, const uint8_t* bytes, size_t size, uint64_t address, machine_ins& out ) {

	const ::isa::description* cpu = described_cpu ( db );
	::isa::instruction& item = out.body.as_table;

	if ( !cpu || !::isa::decode ( *cpu, bytes, size, address, item ) )
		return false;

	out.length = item.length;
	out.control = machine_converted ( item.control );
	out.direct = item.direct;
	out.target = item.direct ? machine_mask ( db, item.target ) : 0;
	out.conditional = item.conditional;

	return out.length != 0;

}

void analysis::described_apply ( const database& db, machine_regs& regs, const machine_ins& ins, machine_effect& out ) {

	const ::isa::instruction& item = ins.body.as_table;
	uint64_t address = 0;
	uint64_t value = 0;

	if ( ::isa::data_reference ( item, address ) ) {

		out.target = machine_mask ( db, address );
		out.type = item.writes ? ref::WRITE : ref::READ;
		out.referenced = true;

	}

	if ( ::isa::wide_value ( item, value ) && value ) {

		out.valued = true;
		out.value = machine_mask ( db, value );

	}

}

analysis::word_kind analysis::described_classify ( const database& db, const uint8_t* bytes, size_t room ) {

	const ::isa::description* cpu = described_cpu ( db );
	::isa::instruction item;

	if ( !cpu || !::isa::decode ( *cpu, bytes, room, 0, item ) || item.length > room )
		return word_kind::OTHER;

	return ::isa::ends_flow ( item ) && item.length == room ? word_kind::END : word_kind::OTHER;

}

uint64_t analysis::described_unit ( const database& db ) {

	const ::isa::description* cpu = described_cpu ( db );

	return cpu && cpu->align ? cpu->align : 1;

}

bool analysis::described_message ( const database& db, wchar_t* out, int32_t room ) {

	const ::isa::description* cpu = described_cpu ( db );
	const char* title = cpu && cpu->title ? cpu->title : "this processor";
	const wchar_t* head = L"// The decompiler doesn't handle ";
	const wchar_t* tail = L" yet.";
	int32_t at = 0;

	if ( room <= 0 )
		return false;

	for ( int32_t i = 0; head [ i ] && at < room - 1; i++ )
		out [ at++ ] = head [ i ];

	for ( int32_t i = 0; title [ i ] && at < room - 1; i++ )
		out [ at++ ] = static_cast < wchar_t > ( title [ i ] );

	for ( int32_t i = 0; tail [ i ] && at < room - 1; i++ )
		out [ at++ ] = tail [ i ];

	out [ at ] = 0;

	return cpu != nullptr;

}
