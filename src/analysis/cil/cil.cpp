#include "analysis/cil/cil.h"
#include "loader/clr/metadata/metadata.h"
#include "loader/clr/references/references.h"

uint64_t analysis::cil_call_target ( const loader::binary& file, uint32_t token ) {

	if ( !file.dotnet )
		return 0;

	int32_t index = file.dotnet->method_token ( token );

	if ( index < 0 )
		index = loader::clr::local_method ( *file.dotnet, token );

	if ( index < 0 || !file.dotnet->methods [ static_cast < size_t > ( index ) ].body )
		return 0;

	return file.dotnet->methods [ static_cast < size_t > ( index ) ].code;

}

void analysis::cil_refs ( const loader::binary& file, const managed_ins& ins, base::list < managed_ref >& out ) {

	const loader::clr::model* source = file.dotnet;

	if ( !source )
		return;

	const cil::instruction& il = ins.il;
	uint64_t target = 0;
	ref type = ref::READ;

	switch ( il.kind ) {

		case cil::operand::METHOD:
			target = cil_call_target ( file, il.token );
			type = ins.control == x86::flow::NONE ? ref::ADDRESS : ref::CALL;
			break;

		case cil::operand::STRING:
			target = source->user_string_address ( il.token & 0xFFFFFF );
			type = ref::ADDRESS;
			break;

		case cil::operand::FIELD:
		case cil::operand::TOKEN:

			if ( ( il.token >> 24 ) == static_cast < uint32_t > ( loader::clr::table::FIELD ) )
				target = source->field_address ( il.token & 0xFFFFFF );

			if ( il.code == 0x7D || il.code == 0x80 )
				type = ref::WRITE;
			else if ( il.code == 0x7C || il.code == 0x7F || il.code == 0xD0 )
				type = ref::ADDRESS;

			if ( il.kind == cil::operand::TOKEN && !target )
				target = cil_call_target ( file, il.token );

			break;

		default:
			break;

	}

	if ( !target )
		return;

	managed_ref& item = out.emplace ( );

	item.target = target;
	item.type = type;

}

void analysis::cil_roots ( const loader::binary& file, uint64_t code, base::list < uint64_t >& out ) {

	if ( !file.dotnet )
		return;

	int32_t index = file.dotnet->method_at ( code );

	if ( index < 0 )
		return;

	const loader::clr::method_info& item = file.dotnet->methods [ static_cast < size_t > ( index ) ];

	for ( int32_t i = 0; i < item.clause_count; i++ ) {

		const loader::clr::clause& part = file.dotnet->clauses [ static_cast < size_t > ( item.first_clause + i ) ];

		out.push ( item.code + part.try_offset );
		out.push ( item.code + part.handler_offset );

		if ( ( part.flags & 7 ) == loader::clr::CLAUSE_FILTER )
			out.push ( item.code + part.extra );

	}

}
