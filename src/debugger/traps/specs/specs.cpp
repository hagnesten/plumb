#include "debugger/traps/specs/specs.h"
#include "debugger/core/state/state.h"
#include "debugger/core/log/log.h"
#include "debugger/target/memory/memory.h"
#include "debugger/remote/session/session.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include <windows.h>

bool debugger::memory_reader ( void* context, uint64_t address, void* out, size_t size ) {

	return read_memory ( address, out, size );

}

void debugger::resolve_specs ( base::list < spec_address >& out ) {

	out.clear ( );
	AcquireSRWLockShared ( &lock );

	for ( int32_t i = 0; i < specs.count ( ); i++ ) {

		const point_spec& item = specs [ static_cast < size_t > ( i ) ];

		if ( item.kind != point_kind::CODE )
			continue;

		uint64_t base_at = 0;

		if ( item.module.empty ( ) )
			base_at = image_base;
		else {

			for ( const module_info& loaded_module : loaded ) {

				if ( base::compare_folded ( leaf_of ( loaded_module.path ), item.module.get ( ) ) == 0 ) {

					base_at = loaded_module.base;

					break;

				}

			}

		}

		if ( !base_at && !item.module.empty ( ) )
			continue;

		spec_address& made = out.emplace ( );

		made.address = base_at + item.offset;
		made.spec = i;

	}

	ReleaseSRWLockShared ( &lock );

}

bool debugger::spec_reached ( int32_t spec, uint64_t at, void* thread, wchar_t* note ) {

	point_spec item;

	AcquireSRWLockShared ( &lock );

	bool known = spec >= 0 && spec < specs.count ( );

	if ( known )
		item = specs [ static_cast < size_t > ( spec ) ];

	ReleaseSRWLockShared ( &lock );

	if ( !known )
		return true;

	uint64_t registers [ 18 ] = { };

	get_registers ( thread, registers );

	if ( !item.condition.empty ( ) ) {

		bool valid = false;
		bool holds = test_condition ( item.condition.get ( ), registers, register_set::X86, wide_target, valid );

		if ( valid && !holds )
			return false;

	}

	if ( !item.log.empty ( ) ) {

		base::writer line;

		format_log ( item.log.get ( ), registers, register_set::X86, wide_target, memory_reader, nullptr, line );
		log_text ( line.text ( ) );

	}

	if ( item.log_only )
		return false;

	int32_t write_at = 0;

	append_text ( note, write_at, L"Breakpoint hit at " );

	if ( !item.module.empty ( ) ) {

		append_text ( note, write_at, item.module.get ( ) );
		append_text ( note, write_at, L"+" );
		append_number ( note, write_at, item.offset, true );

	} else
		append_number ( note, write_at, at, true );

	return true;

}

void debugger::set_point_specs ( const point_spec* items, int32_t count ) {

	AcquireSRWLockExclusive ( &lock );
	specs.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		specs.push ( items [ i ] );

	ReleaseSRWLockExclusive ( &lock );
	InterlockedIncrement ( &wanted_serial );

	if ( wake )
		SetEvent ( wake );

}
