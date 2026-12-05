#include "debugger/wire/replay/replay.h"
#include "debugger/wire/queue/queue.h"
#include "debugger/core/state/state.h"
#include "debugger/remote/session/session.h"
#include "debugger/wire/stub/stub.h"
#include <windows.h>

bool debugger::wire_replay ( uint64_t socket, wire::api call, const uint8_t* bytes, int32_t size, base::writer& problem ) {

	problem.clear ( );

	if ( remote::engaged ( ) || !process || !active ( ) ) {

		problem.add ( L"Start or attach the debugger to resend." );

		return false;

	}

	wire::api sender = replay_api ( call );

	if ( sender == wire::api::COUNT ) {

		problem.add ( L"EncryptMessage and DecryptMessage packets cannot be resent on their own. Resend the send or SSL_write packet instead." );

		return false;

	}

	uint64_t function = wire_target ( sender );

	if ( !function ) {

		problem.add ( sender == wire::api::SEND ? L"ws2_32.dll send is not hooked yet. Turn capture on and let the program load it." : L"No SSL_write was found in the process." );

		return false;

	}

	if ( size <= 0 ) {

		problem.add ( L"Nothing to send." );

		return false;

	}

	SIZE_T room = static_cast < SIZE_T > ( 0x100 + size );
	void* block = VirtualAllocEx ( static_cast < HANDLE > ( process ), nullptr, room, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE );

	if ( !block ) {

		problem.add ( L"Could not allocate memory in the process." );

		return false;

	}

	uint64_t base = reinterpret_cast < uint64_t > ( block );
	base::list < uint8_t > stub;
	SIZE_T done = 0;

	build_send_stub ( wide_target, sender == wire::api::SEND, sender == wire::api::SEND ? 4 : 3, function, socket, base + 0x100, static_cast < uint64_t > ( size ), stub );

	if ( !WriteProcessMemory ( static_cast < HANDLE > ( process ), block, stub.data ( ), stub.count ( ), &done ) || !WriteProcessMemory ( static_cast < HANDLE > ( process ), reinterpret_cast < void* > ( base + 0x100 ), bytes, static_cast < SIZE_T > ( size ), &done ) ) {

		VirtualFreeEx ( static_cast < HANDLE > ( process ), block, 0, MEM_RELEASE );
		problem.add ( L"Could not write the packet into the process." );

		return false;

	}

	FlushInstructionCache ( static_cast < HANDLE > ( process ), block, room );

	DWORD thread_id = 0;
	HANDLE thread = CreateRemoteThread ( static_cast < HANDLE > ( process ), nullptr, 0, reinterpret_cast < LPTHREAD_START_ROUTINE > ( block ), nullptr, CREATE_SUSPENDED, &thread_id );

	if ( !thread ) {

		VirtualFreeEx ( static_cast < HANDLE > ( process ), block, 0, MEM_RELEASE );
		problem.add ( L"Could not start a thread in the process." );

		return false;

	}

	note_replay_thread ( thread_id );
	ResumeThread ( thread );
	CloseHandle ( thread );

	if ( read ( ).state == status::PAUSED )
		problem.add ( L"Queued. It goes out when the program runs again." );

	return true;

}