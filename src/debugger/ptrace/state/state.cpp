#include "debugger/ptrace/state/state.h"

#if defined ( __linux__ )

#include "debugger/ptrace/calls/calls.h"
#include "debugger/ptrace/frames/frames.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"

debugger::trace::bridge_state debugger::trace::bridge;

debugger::trace::inferior_state debugger::trace::inferior;

debugger::trace::thread_state* debugger::trace::find_thread ( int32_t id ) {

	for ( thread_state& item : inferior.threads ) {

		if ( item.id == id )
			return &item;

	}

	return nullptr;

}

debugger::trace::thread_state& debugger::trace::add_thread ( int32_t id, bool stopped ) {

	thread_state* known = find_thread ( id );

	if ( known )
		return *known;

	thread_state& item = inferior.threads.emplace ( );

	item.id = id;
	item.stopped = stopped;

	return item;

}

void debugger::trace::remove_thread ( int32_t id ) {

	for ( int32_t i = inferior.threads.count ( ) - 1; i >= 0; i-- ) {

		if ( inferior.threads [ static_cast < size_t > ( i ) ].id == id )
			inferior.threads.remove_at ( static_cast < size_t > ( i ) );

	}

}

debugger::trace::fork_child* debugger::trace::find_child ( int32_t id ) {

	for ( fork_child& item : inferior.children ) {

		if ( item.id == id )
			return &item;

	}

	return nullptr;

}

void debugger::trace::remove_child ( int32_t id ) {

	for ( int32_t i = inferior.children.count ( ) - 1; i >= 0; i-- ) {

		if ( inferior.children [ static_cast < size_t > ( i ) ].id == id )
			inferior.children.remove_at ( static_cast < size_t > ( i ) );

	}

}

void debugger::trace::log_line ( const wchar_t* text ) {

	bridge.guard.enter ( );

	if ( bridge.messages.count ( ) < 4096 )
		bridge.messages.push ( base::text ( text ) );

	bridge.guard.leave ( );

}

void debugger::trace::publish ( status state, int32_t thread, const wchar_t* note ) {

	snapshot value;

	value.state = state;
	value.image_base = inferior.image_base;
	value.wide = inferior.wide;
	value.attached = inferior.attach_id != 0;
	value.process_id = static_cast < uint32_t > ( inferior.process );
	value.thread_id = static_cast < uint32_t > ( thread );

	user_registers registers;

	if ( thread && read_registers ( thread, registers ) ) {

		to_snapshot ( registers, value.registers );
		value.pc = value.registers [ 16 ];

		if ( state == status::PAUSED ) {

			read_vectors ( thread, inferior.wide, value );
			value.frame_count = walk_live ( thread, value.frames, frame_room );

			int64_t memory = bridge.memory;

			if ( inferior.wide ) {

				if ( memory_read ( memory, value.registers [ 4 ], value.stack, sizeof ( value.stack ) ) )
					value.stack_count = 64;

			} else {

				uint32_t narrow [ 64 ] = { };

				if ( memory_read ( memory, value.registers [ 4 ] & 0xFFFFFFFFull, narrow, sizeof ( narrow ) ) ) {

					for ( int32_t i = 0; i < 64; i++ )
						value.stack [ i ] = narrow [ i ];

					value.stack_count = 64;

				}

			}

		}

	}

	base::copy_text ( note ? note : L"", value.note, 200 );

	bridge.guard.enter ( );
	value.serial = bridge.published.serial + 1;
	bridge.published = value;
	bridge.guard.leave ( );

}

void debugger::trace::finish ( const wchar_t* note ) {

	publish ( status::EXITED, 0, note );
	log_line ( note );

	bridge.guard.enter ( );

	int64_t memory = bridge.memory;

	bridge.memory = -1;
	bridge.loaded.clear ( );
	inferior.points.clear ( );
	inferior.cover.clear ( );
	bridge.guard.leave ( );

	close_memory ( memory );
	inferior.threads.clear ( );
	inferior.children.clear ( );
	inferior.alive = false;
	inferior.paused = false;
	inferior.process = 0;
	inferior.image_base = 0;

}

uint64_t debugger::trace::hex_field ( const char*& at ) {

	uint64_t value = 0;

	while ( true ) {

		char c = *at;

		if ( c >= '0' && c <= '9' )
			value = value * 16 + static_cast < uint64_t > ( c - '0' );
		else if ( c >= 'a' && c <= 'f' )
			value = value * 16 + static_cast < uint64_t > ( c - 'a' + 10 );
		else
			break;

		at++;

	}

	return value;

}

void debugger::trace::skip_field ( const char*& at ) {

	while ( *at && *at != ' ' && *at != '\n' )
		at++;

	while ( *at == ' ' )
		at++;

}

void debugger::trace::refresh_modules ( ) {

	if ( !inferior.process )
		return;

	base::list < char > text;

	text.resize ( 1 << 20 );

	int32_t length = read_proc ( inferior.process, "maps", text.data ( ), text.count ( ) );

	if ( length < 0 )
		return;

	base::list < module_info > found;
	const char* at = text.data ( );

	while ( *at ) {

		uint64_t start = hex_field ( at );

		if ( *at == '-' )
			at++;

		uint64_t end = hex_field ( at );

		while ( *at == ' ' )
			at++;

		skip_field ( at );

		uint64_t offset = hex_field ( at );

		while ( *at == ' ' )
			at++;

		skip_field ( at );
		skip_field ( at );

		const char* path = at;

		while ( *at && *at != '\n' )
			at++;

		int32_t path_length = static_cast < int32_t > ( at - path );

		if ( *at == '\n' )
			at++;

		if ( path_length <= 0 || path [ 0 ] != '/' || path_length >= 299 )
			continue;

		char narrow [ 300 ];

		for ( int32_t i = 0; i < path_length; i++ )
			narrow [ i ] = path [ i ];

		narrow [ path_length ] = 0;

		wchar_t wide [ 300 ] = { };

		base::wide_from_utf8 ( narrow, -1, wide, 300 );

		module_info* existing = nullptr;

		for ( module_info& item : found ) {

			if ( base::same_text ( item.path, wide ) )
				existing = &item;

		}

		if ( existing ) {

			if ( end > existing->base + existing->size )
				existing->size = end - existing->base;

			continue;

		}

		if ( offset != 0 )
			continue;

		module_info& item = found.emplace ( );

		item.base = start;
		item.size = end - start;
		base::copy_text ( wide, item.path, 300 );

	}

	bridge.guard.enter ( );
	bridge.loaded.clear ( );

	for ( const module_info& item : found )
		bridge.loaded.push ( item );

	bridge.guard.leave ( );

}

uint64_t debugger::trace::runtime_base ( ) {

	char narrow [ 600 ] = { };
	wchar_t exe [ 600 ] = { };

	if ( !inferior.module [ 0 ] ) {

		link_target ( inferior.process, "exe", narrow, 600 );
		base::wide_from_utf8 ( narrow, -1, exe, 600 );

	}

	uint64_t result = 0;

	bridge.guard.enter_shared ( );

	for ( const module_info& item : bridge.loaded ) {

		if ( result )
			break;

		if ( inferior.module [ 0 ] ) {

			const wchar_t* leaf = item.path;

			for ( const wchar_t* p = item.path; *p; p++ ) {

				if ( *p == L'/' )
					leaf = p + 1;

			}

			if ( base::same_text ( leaf, inferior.module ) )
				result = item.base;

		} else if ( base::same_text ( item.path, exe ) )
			result = item.base;

	}

	if ( !result && !inferior.module [ 0 ] && !bridge.loaded.empty ( ) )
		result = bridge.loaded [ 0 ].base;

	bridge.guard.leave_shared ( );

	return result;

}

#endif