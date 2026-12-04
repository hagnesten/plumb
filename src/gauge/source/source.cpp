#include "gauge/source/source.h"
#include "base/strings/strings.h"

bool gauge::source_ready ( const source& from ) {

	return from.regions && from.read;

}

bool gauge::read_pointer ( const source& from, uint64_t address, uint64_t& value ) {

	value = 0;

	return from.read && from.read ( from.context, address, &value, static_cast < size_t > ( from.pointer_size ) );

}

int32_t gauge::module_index ( const base::list < module_span >& modules, uint64_t address ) {

	for ( int32_t i = 0; i < modules.count ( ); i++ ) {

		const module_span& item = modules [ static_cast < size_t > ( i ) ];

		if ( address >= item.base && address - item.base < item.size )
			return i;

	}

	return -1;

}

int32_t gauge::module_named ( const base::list < module_span >& modules, const wchar_t* name ) {

	for ( int32_t i = 0; i < modules.count ( ); i++ ) {

		if ( base::compare_folded ( modules [ static_cast < size_t > ( i ) ].name.get ( ), name ) == 0 )
			return i;

	}

	return -1;

}
