#include "debugger/ptrace/symbols/symbols.h"

#if defined ( __linux__ )

#include "debugger/ptrace/frames/frames.h"
#include "debugger/ptrace/state/state.h"
#include "debugger/wire/exports/exports.h"
#include "loader/binary/binary.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

base::list < debugger::trace::module_names > debugger::trace::name_cache;

const debugger::trace::module_names& debugger::trace::names_for ( const module_info& owner ) {

	for ( const module_names& item : name_cache ) {

		if ( item.base == owner.base && base::same_text ( item.path.get ( ), owner.path ) )
			return item;

	}

	module_names& made = name_cache.emplace ( );

	made.path.set ( owner.path );
	made.base = owner.base;

	loader::binary image;
	base::writer problem;

	if ( !image.open ( owner.path, problem ) )
		return made;

	uint64_t low = image.low ( );

	auto add = [ & ] ( uint64_t address, const base::text& name ) {

		if ( !address || name.empty ( ) || address < low )
			return;

		named_spot& spot = made.spots.emplace ( );

		spot.rva = address - ( low & ~0xFFFull );
		spot.name.set ( name.get ( ) );

	};

	for ( const loader::symbol& item : image.functions )
		add ( item.address, item.name );

	for ( const loader::exported& item : image.exports ) {

		if ( item.forward.empty ( ) )
			add ( item.address, item.name );

	}

	image.close ( );

	base::sort ( made.spots.data ( ), made.spots.count ( ), [ ] ( const named_spot& a, const named_spot& b ) {

		return a.rva < b.rva;

	} );

	return made;

}

const debugger::trace::named_spot* debugger::trace::spot_at ( const module_names& names, uint64_t rva ) {

	int32_t low = 0;
	int32_t high = names.spots.count ( ) - 1;
	const named_spot* best = nullptr;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;

		if ( names.spots [ static_cast < size_t > ( middle ) ].rva <= rva ) {

			best = &names.spots [ static_cast < size_t > ( middle ) ];
			low = middle + 1;

		} else
			high = middle - 1;

	}

	return best;

}

bool debugger::name_frame ( uint64_t address, base::writer& out ) {

	module_info owner;
	bool found = false;

	trace::bridge.guard.enter_shared ( );

	for ( const module_info& item : trace::bridge.loaded ) {

		if ( address >= item.base && address - item.base < item.size ) {

			owner = item;
			found = true;

		}

	}

	trace::bridge.guard.leave_shared ( );

	if ( !found )
		return false;

	const wchar_t* leaf = owner.path;

	for ( const wchar_t* at = owner.path; *at; at++ ) {

		if ( *at == L'/' )
			leaf = at + 1;

	}

	out.add ( leaf );

	const trace::module_names& names = trace::names_for ( owner );
	uint64_t rva = address - owner.base;
	uint64_t begin = 0;
	const trace::named_spot* best = trace::spot_at ( names, rva );
	bool bounded = trace::function_begin ( address, begin );

	if ( best && ( bounded ? owner.base + best->rva == begin : rva - best->rva < 0x1000 ) ) {

		out.add ( L"!" ).add ( best->name.get ( ) );

		if ( rva != best->rva )
			out.add ( L"+" ).hex ( rva - best->rva );

	} else
		out.add ( L"+" ).hex ( rva );

	return true;

}

#endif