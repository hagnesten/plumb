#include "decompiler/lift/ppc/vectors/ppc_vectors.h"

wchar_t decompiler::ppc_intrinsic_names [ ppc_intrinsic_slots ] [ 24 ];

int32_t decompiler::ppc_intrinsic ( const char* mnemonic ) {

	wchar_t wanted [ 24 ];
	int32_t length = 0;

	wanted [ length++ ] = L'_';
	wanted [ length++ ] = L'_';

	for ( const char* at = mnemonic; *at && length < 23; at++ ) {

		if ( *at != '.' && *at != '+' && *at != '-' )
			wanted [ length++ ] = static_cast < wchar_t > ( *at );

	}

	wanted [ length ] = 0;

	for ( int32_t slot = 0; slot < ppc_intrinsic_slots; slot++ ) {

		wchar_t* item = ppc_intrinsic_names [ slot ];

		if ( !item [ 0 ] ) {

			for ( int32_t i = 0; i <= length; i++ )
				item [ i ] = wanted [ i ];

			return ppc_intrinsic_base + slot;

		}

		int32_t i = 0;

		while ( item [ i ] && item [ i ] == wanted [ i ] )
			i++;

		if ( !item [ i ] && !wanted [ i ] )
			return ppc_intrinsic_base + slot;

	}

	return ppc_intrinsic_base;

}

const wchar_t* decompiler::ppc_intrinsic_name ( int32_t id ) {

	if ( !ppc_intrinsic_id ( id ) )
		return L"__unknown";

	return ppc_intrinsic_names [ id - ppc_intrinsic_base ];

}

bool decompiler::ppc_intrinsic_id ( int32_t id ) {

	return id >= ppc_intrinsic_base && id < ppc_intrinsic_base + ppc_intrinsic_slots;

}
