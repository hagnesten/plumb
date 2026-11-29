#include "analysis/noreturn/noreturn.h"
#include "analysis/discovery/discovery.h"

bool analysis::owns_address ( const database& db, const function_info& item, uint64_t address ) {

	if ( address >= item.start && address < item.end )
		return true;

	int32_t chunk = db.chunk_at ( address );

	return chunk >= 0 && db.chunks [ static_cast < size_t > ( chunk ) ].owner == item.start;

}

bool analysis::range_returns ( const database& db, const function_info& item, uint64_t start, uint64_t end, bool& ended ) {

	for ( uint64_t at = start; at < end; ) {

		x86::instruction ins;

		if ( !db.is_start ( at ) || !db.decode ( at, ins ) || !ins.valid ( ) ) {

			at++;

			continue;

		}

		switch ( ins.control ) {

			case x86::flow::RETURN:
				return true;

			case x86::flow::JUMP:

				if ( ins.direct ( ) ? !owns_address ( db, item, ins.target ( ) ) : db.table_for_jump ( at ) < 0 )
					return true;

				break;

			case x86::flow::CALL:

				if ( !db.call_returns ( at ) )
					ended = true;
				else if ( ins.next ( ) >= end )
					return true;

				break;

			case x86::flow::STOP:
				break;

			default:

				if ( ins.next ( ) >= end )
					return true;

				break;

		}

		at = ins.next ( );

	}

	return false;

}

bool analysis::never_returns ( const database& db, const function_info& item ) {

	bool ended = false;

	if ( item.end <= item.start || range_returns ( db, item, item.start, item.end, ended ) )
		return false;

	for ( const chunk_info& piece : db.chunks ) {

		if ( piece.owner == item.start && range_returns ( db, item, piece.start, piece.end, ended ) )
			return false;

	}

	return ended;

}

void analysis::push_callers ( const database& db, uint64_t target, base::list < uint64_t >& sites ) {

	int32_t first = 0;
	int32_t count = 0;

	db.refs_to ( target, first, count );

	for ( int32_t k = 0; k < count; k++ ) {

		const xref& item = db.refs [ static_cast < size_t > ( first + k ) ];

		if ( item.type == ref::CALL )
			sites.push ( db.ref_source ( item ) );

	}

}

void analysis::find_noreturn ( database& db ) {

	if ( db.cpu != isa::X86 || db.sixteen || !db.file )
		return;

	base::list < uint64_t > sites;

	for ( const loader::import& item : db.file->imports ) {

		if ( is_noreturn_name ( item.name.get ( ) ) )
			push_callers ( db, item.slot, sites );

	}

	for ( function_info& item : db.functions ) {

		if ( ( item.flags & THUNK ) && item.import >= 0 && item.import < db.file->imports.count ( ) && is_noreturn_name ( db.file->imports [ static_cast < size_t > ( item.import ) ].name.get ( ) ) ) {

			item.flags |= NORETURN;
			push_callers ( db, item.start, sites );

		}

	}

	for ( int32_t round = 0; round < 64 && !sites.empty ( ); round++ ) {

		base::list < uint64_t > owners;

		for ( uint64_t site : sites ) {

			int32_t index = db.function_at ( site );

			if ( index < 0 ) {

				int32_t chunk = db.chunk_at ( site );

				if ( chunk >= 0 )
					index = db.function_starting ( db.chunks [ static_cast < size_t > ( chunk ) ].owner );

			}

			if ( index >= 0 )
				owners.push ( static_cast < uint64_t > ( index ) );

		}

		sites.clear ( );
		unique_addresses ( owners );

		for ( uint64_t index : owners ) {

			function_info& item = db.functions [ static_cast < size_t > ( index ) ];

			if ( ( item.flags & ( NORETURN | THUNK ) ) || !never_returns ( db, item ) )
				continue;

			item.flags |= NORETURN;
			push_callers ( db, item.start, sites );

		}

	}

}
