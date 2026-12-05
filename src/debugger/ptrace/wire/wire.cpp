#include "debugger/ptrace/wire/wire.h"

#if defined ( __linux__ )

bool debugger::wire_replay ( uint64_t socket, wire::api call, const uint8_t* bytes, int32_t size, base::writer& problem ) {

	problem.clear ( );
	problem.add ( L"Resending is not available in the Linux build yet." );

	return socket && bytes && size < 0 && call == wire::api::COUNT;

}

#endif