#include "debugger/wire/hooks/hooks.h"
#include "debugger/wire/exports/exports.h"
#include "debugger/core/state/state.h"
#include "debugger/core/log/log.h"
#include "debugger/target/memory/memory.h"
#include "debugger/traps/specs/specs.h"
#include "debugger/events/writes/writes.h"
#include "base/strings/strings.h"
#include <windows.h>

long debugger::wire_synced = -1;

int32_t debugger::wire_modules_seen = -1;

bool debugger::wire_live = false;

base::list < debugger::wire_hook > debugger::wire_hooks;

base::list < debugger::wire_wait > debugger::wire_waits;

base::list < debugger::wire_trap > debugger::wire_traps;

base::list < debugger::wire_step > debugger::wire_steps;

base::list < debugger::wire_step > debugger::wire_skips;

base::list < void* > debugger::wire_frozen;

base::list < uint32_t > debugger::wire_frozen_ids;

void debugger::wire_desired ( base::list < wire_hook >& out ) {

	static const wire_name sockets [ 6 ] = { { "send", wire::api::SEND }, { "recv", wire::api::RECV }, { "sendto", wire::api::SENDTO }, { "recvfrom", wire::api::RECVFROM }, { "WSASend", wire::api::WSA_SEND }, { "WSARecv", wire::api::WSA_RECV } };
	static const wire_name security [ 2 ] = { { "EncryptMessage", wire::api::ENCRYPT }, { "DecryptMessage", wire::api::DECRYPT } };
	static const wire_name tls [ 2 ] = { { "SSL_write", wire::api::SSL_WRITE }, { "SSL_read", wire::api::SSL_READ } };
	base::list < module_info > copy;
	bool on = false;
	base::list < wire_extra > extras;

	out.clear ( );
	wire_settings ( on, extras );

	if ( !on )
		return;

	AcquireSRWLockShared ( &lock );

	for ( const module_info& item : loaded )
		copy.push ( item );

	ReleaseSRWLockShared ( &lock );

	auto add = [ & ] ( uint64_t address, wire::api call ) {

		if ( !address )
			return;

		for ( const wire_hook& item : out ) {

			if ( item.address == address )
				return;

		}

		wire_hook& made = out.emplace ( );

		made.address = address;
		made.call = call;
		made.wanted = true;

	};

	for ( const module_info& item : copy ) {

		const wchar_t* leaf = item.path;

		for ( const wchar_t* at = item.path; *at; at++ ) {

			if ( *at == L'\\' || *at == L'/' )
				leaf = at + 1;

		}

		const wire_name* names = nullptr;
		int32_t count = 0;

		if ( base::compare_folded ( leaf, L"ws2_32.dll" ) == 0 ) {

			names = sockets;
			count = 6;

		} else if ( base::compare_folded ( leaf, L"sspicli.dll" ) == 0 ) {

			names = security;
			count = 2;

		} else {

			bool ssl = false;

			for ( const wchar_t* at = leaf; at [ 0 ] && at [ 1 ] && at [ 2 ] && !ssl; at++ )
				ssl = ( at [ 0 ] | 32 ) == L's' && ( at [ 1 ] | 32 ) == L's' && ( at [ 2 ] | 32 ) == L'l';

			if ( ssl ) {

				names = tls;
				count = 2;

			}

		}

		for ( int32_t i = 0; i < count; i++ )
			add ( remote_export ( item.base, names [ i ].name ), names [ i ].call );

	}

	if ( image_base ) {

		for ( const wire_extra& item : extras )
			add ( image_base + item.rva, item.call );

	}

}

int32_t debugger::find_wire_hook ( uint64_t address ) {

	for ( int32_t i = 0; i < wire_hooks.count ( ); i++ ) {

		if ( wire_hooks [ static_cast < size_t > ( i ) ].address == address )
			return i;

	}

	return -1;

}

int32_t debugger::find_wire_trap ( uint64_t address ) {

	for ( int32_t i = 0; i < wire_traps.count ( ); i++ ) {

		if ( wire_traps [ static_cast < size_t > ( i ) ].address == address )
			return i;

	}

	return -1;

}

void debugger::sync_wire ( ) {

	long serial = __atomic_load_n ( &wire_serial, __ATOMIC_ACQUIRE );

	AcquireSRWLockShared ( &lock );

	int32_t modules_now = loaded.count ( );

	ReleaseSRWLockShared ( &lock );

	if ( serial == wire_synced && modules_now == wire_modules_seen )
		return;

	if ( !process )
		return;

	wire_synced = serial;
	wire_modules_seen = modules_now;

	base::list < wire_hook > desired;

	wire_desired ( desired );
	wire_live = !desired.empty ( ) || wire_capturing ( );

	for ( int32_t i = wire_hooks.count ( ) - 1; i >= 0; i-- ) {

		wire_hook& item = wire_hooks [ static_cast < size_t > ( i ) ];
		bool keep = false;

		for ( const wire_hook& want : desired )
			keep = keep || want.address == item.address;

		if ( keep )
			continue;

		if ( item.armed )
			write_byte ( item.address, item.original );

		wire_hooks.remove_at ( static_cast < size_t > ( i ) );

	}

	for ( const wire_hook& want : desired ) {

		if ( find_wire_hook ( want.address ) >= 0 )
			continue;

		int32_t user = find_point ( want.address );

		if ( user >= 0 && points [ static_cast < size_t > ( user ) ].armed )
			continue;

		wire_hook made = want;

		if ( read_memory ( made.address, &made.original, 1 ) && made.original != 0xCC && write_byte ( made.address, 0xCC ) )
			made.armed = true;

		if ( made.armed )
			wire_hooks.push ( made );

	}

	for ( int32_t c = 0; c < static_cast < int32_t > ( wire::api::COUNT ); c++ ) {

		uint64_t address = 0;

		for ( const wire_hook& item : wire_hooks ) {

			if ( static_cast < int32_t > ( item.call ) == c && !address )
				address = item.address;

		}

		set_wire_target ( static_cast < wire::api > ( c ), address );

	}

	if ( desired.empty ( ) ) {

		for ( wire_trap& trap : wire_traps ) {

			if ( trap.armed )
				write_byte ( trap.address, trap.original );

		}

		wire_traps.clear ( );
		wire_waits.clear ( );

	}

}

void debugger::release_wire ( ) {

	for ( wire_hook& item : wire_hooks ) {

		if ( item.armed )
			write_byte ( item.address, item.original );

	}

	for ( wire_trap& trap : wire_traps ) {

		if ( trap.armed )
			write_byte ( trap.address, trap.original );

	}

	wire_hooks.clear ( );
	wire_traps.clear ( );
	wire_waits.clear ( );
	wire_steps.clear ( );
	wire_skips.clear ( );
	thaw_others ( );
	wire_synced = -1;
	wire_modules_seen = -1;
	reset_wire_queue ( );

}

bool debugger::wire_original ( uint64_t address, uint8_t& value ) {

	for ( const wire_hook& item : wire_hooks ) {

		if ( item.armed && item.address == address ) {

			value = item.original;

			return true;

		}

	}

	for ( const wire_trap& item : wire_traps ) {

		if ( item.armed && item.address == address ) {

			value = item.original;

			return true;

		}

	}

	return false;

}

bool debugger::peek_code ( uint64_t address, void* out, size_t size ) {

	if ( !read_memory ( address, out, size ) )
		return false;

	uint8_t* bytes = static_cast < uint8_t* > ( out );

	for ( size_t i = 0; i < size; i++ ) {

		uint8_t original = 0;

		if ( wire_original ( address + i, original ) )
			bytes [ i ] = original;

	}

	for ( const breakpoint& item : points ) {

		if ( item.armed && item.address >= address && item.address < address + size )
			bytes [ item.address - address ] = item.original;

	}

	return true;

}

uint64_t debugger::narrow_value ( uint64_t value ) {

	return wide_target ? value : ( value & 0xFFFFFFFFull );

}

void debugger::wire_arguments ( const uint64_t* registers, uint64_t* args ) {

	for ( int32_t i = 0; i < 7; i++ )
		args [ i ] = 0;

	uint64_t sp = registers [ 4 ];

	if ( wide_target ) {

		args [ 0 ] = registers [ 1 ];
		args [ 1 ] = registers [ 2 ];
		args [ 2 ] = registers [ 8 ];
		args [ 3 ] = registers [ 9 ];

		for ( int32_t i = 4; i < 7; i++ )
			read_memory ( sp + 8 + static_cast < uint64_t > ( i ) * 8, &args [ i ], 8 );

		return;

	}

	for ( int32_t i = 0; i < 7; i++ ) {

		uint32_t value = 0;

		read_memory ( sp + 4 + static_cast < uint64_t > ( i ) * 4, &value, 4 );
		args [ i ] = value;

	}

}

int32_t debugger::wire_stack ( const uint64_t* registers, uint64_t* out, int32_t room ) {

	unwind_reader reader;
	stack_frame frames [ wire::packet_stack + 1 ];
	int32_t count = 0;

	reader.read = memory_reader;

	if ( wide_target ) {

		AcquireSRWLockShared ( &lock );

		if ( unwind_cache.count ( ) != loaded.count ( ) ) {

			unwind_cache.clear ( );

			for ( const module_info& item : loaded ) {

				unwind_module& made = unwind_cache.emplace ( );

				made.base = item.base;
				made.size = item.size;

			}

		}

		ReleaseSRWLockShared ( &lock );

		uint64_t copy [ 18 ] = { };

		for ( int32_t i = 0; i < 18; i++ )
			copy [ i ] = registers [ i ];

		count = walk_stack ( reader, unwind_cache, registers [ 16 ], copy, frames, wire::packet_stack + 1 );

	} else {

		uint32_t back = 0;

		read_memory ( registers [ 4 ], &back, 4 );
		frames [ 0 ].pc = registers [ 16 ];
		frames [ 1 ].pc = back;
		count = 2 + walk_frames32 ( reader, back, registers [ 4 ] + 4, registers [ 5 ], frames + 2, wire::packet_stack - 1 );

		if ( count > 2 && frames [ 2 ].pc == back ) {

			for ( int32_t i = 2; i < count - 1; i++ )
				frames [ i ] = frames [ i + 1 ];

			count--;

		}

	}

	int32_t made = 0;

	for ( int32_t i = 1; i < count && made < room; i++ )
		out [ made++ ] = frames [ i ].pc;

	return made;

}

bool debugger::read_pieces ( wire::api call, const uint64_t* args, int64_t result, base::list < wire_piece >& pieces ) {

	pieces.clear ( );

	bool outgoing = wire::api_outgoing ( call );
	uint64_t pointer = wide_target ? 8 : 4;

	auto pointer_at = [ & ] ( uint64_t address, uint64_t& value ) {

		value = 0;

		return read_memory ( address, &value, static_cast < size_t > ( pointer ) );

	};

	switch ( call ) {

		case wire::api::SEND:
		case wire::api::SENDTO:
		case wire::api::SSL_WRITE:
		case wire::api::RECV:
		case wire::api::RECVFROM:
		case wire::api::SSL_READ: {

			int64_t length = outgoing ? static_cast < int32_t > ( args [ 2 ] ) : result;

			if ( length <= 0 )
				return false;

			wire_piece& piece = pieces.emplace ( );

			piece.address = narrow_value ( args [ 1 ] );
			piece.length = static_cast < uint32_t > ( length );

			return true;

		}

		case wire::api::WSA_SEND:
		case wire::api::WSA_RECV: {

			uint64_t buffers = narrow_value ( args [ 1 ] );
			uint32_t count = static_cast < uint32_t > ( args [ 2 ] );
			uint64_t left = ~0ull;

			if ( !outgoing ) {

				uint32_t received = 0;

				if ( result != 0 || !args [ 3 ] || !read_memory ( narrow_value ( args [ 3 ] ), &received, 4 ) || !received )
					return false;

				left = received;

			}

			for ( uint32_t i = 0; i < count && i < 64 && left; i++ ) {

				uint64_t entry = buffers + static_cast < uint64_t > ( i ) * ( pointer * 2 );
				uint32_t length = 0;
				uint64_t address = 0;

				if ( !read_memory ( entry, &length, 4 ) || !pointer_at ( entry + pointer, address ) )
					break;

				if ( length > left )
					length = static_cast < uint32_t > ( left );

				wire_piece& piece = pieces.emplace ( );

				piece.address = address;
				piece.length = length;
				left -= length;

			}

			return !pieces.empty ( );

		}

		case wire::api::ENCRYPT:
		case wire::api::DECRYPT: {

			if ( !outgoing && result != 0 && result != 0x00090317 && result != 0x00090321 )
				return false;

			uint64_t description = narrow_value ( args [ outgoing ? 2 : 1 ] );
			uint32_t head [ 2 ] = { };
			uint64_t buffers = 0;

			if ( !read_memory ( description, head, 8 ) || !pointer_at ( description + 8, buffers ) )
				return false;

			uint64_t stride = wide_target ? 16 : 12;

			for ( uint32_t i = 0; i < head [ 1 ] && i < 16; i++ ) {

				uint32_t info [ 2 ] = { };
				uint64_t address = 0;
				uint64_t entry = buffers + static_cast < uint64_t > ( i ) * stride;

				if ( !read_memory ( entry, info, 8 ) || !pointer_at ( entry + 8, address ) )
					break;

				if ( ( info [ 1 ] & 0x0FFFFFFF ) != 1 || !info [ 0 ] || !address )
					continue;

				wire_piece& piece = pieces.emplace ( );

				piece.address = address;
				piece.length = info [ 0 ];

			}

			return !pieces.empty ( );

		}

		default:
			return false;

	}

}

void debugger::emit_packet ( wire::api call, const uint64_t* args, const uint64_t* stack, int32_t depth, uint32_t thread, int64_t result ) {

	base::list < wire_piece > pieces;

	if ( !read_pieces ( call, args, result, pieces ) )
		return;

	wire::packet item;
	uint32_t budget = wire::packet_limit;
	bool traced = write_count > 0 && wire::api_outgoing ( call );
	bool any_writer = false;

	item.call = call;
	item.outgoing = wire::api_outgoing ( call );
	item.thread = thread;
	item.socket = narrow_value ( args [ 0 ] );
	item.buffer = pieces [ 0 ].address;
	item.depth = depth < wire::packet_stack ? depth : wire::packet_stack;

	if ( call == wire::api::ENCRYPT || call == wire::api::DECRYPT ) {

		uint64_t lower = 0;

		if ( read_memory ( narrow_value ( args [ 0 ] ), &lower, wide_target ? 8 : 4 ) )
			item.socket = lower;

	}

	bool any_name = false;

	for ( int32_t i = 0; i < item.depth; i++ ) {

		base::writer place;

		item.stack [ i ] = stack [ i ];
		any_name = name_frame ( stack [ i ], place ) || any_name;
		item.places.emplace ( ).set ( place.text ( ) );
		item.sources.emplace ( );

	}

	if ( !any_name ) {

		item.places.clear ( );
		item.sources.clear ( );

	}

	for ( const wire_piece& piece : pieces ) {

		uint32_t take = piece.length < budget ? piece.length : budget;
		int32_t start = item.bytes.count ( );

		if ( !take )
			break;

		item.bytes.resize ( static_cast < size_t > ( start ) + take );

		if ( !read_memory ( piece.address, item.bytes.data ( ) + start, take ) ) {

			item.bytes.resize ( static_cast < size_t > ( start ) );

			continue;

		}

		if ( traced ) {

			for ( uint32_t k = 0; k < take; k++ ) {

				uint64_t writer = writer_of ( piece.address + k );

				item.writers.push ( writer );
				any_writer = any_writer || writer;

			}

		}

		budget -= take;
		item.truncated = item.truncated || take < piece.length;

	}

	if ( !any_writer )
		item.writers.clear ( );

	if ( item.bytes.empty ( ) )
		return;

	push_packet ( item );

}

bool debugger::stepping_at ( uint64_t address ) {

	for ( const wire_step& item : wire_steps ) {

		if ( item.address == address )
			return true;

	}

	return false;

}

bool debugger::frozen_thread ( uint32_t thread_id ) {

	for ( uint32_t item : wire_frozen_ids ) {

		if ( item == thread_id )
			return true;

	}

	return false;

}

bool debugger::take_skip ( uint32_t thread_id, uint64_t address ) {

	for ( int32_t i = 0; i < wire_skips.count ( ); i++ ) {

		if ( wire_skips [ static_cast < size_t > ( i ) ].thread == thread_id && wire_skips [ static_cast < size_t > ( i ) ].address == address ) {

			wire_skips.remove_at ( static_cast < size_t > ( i ) );

			return true;

		}

	}

	return false;

}

void debugger::rearm_wire ( uint64_t address ) {

	if ( stepping_at ( address ) )
		return;

	int32_t hook = find_wire_hook ( address );
	int32_t trap = find_wire_trap ( address );

	if ( hook >= 0 && !wire_hooks [ static_cast < size_t > ( hook ) ].armed && write_byte ( address, 0xCC ) )
		wire_hooks [ static_cast < size_t > ( hook ) ].armed = true;

	if ( trap >= 0 ) {

		wire_trap& item = wire_traps [ static_cast < size_t > ( trap ) ];

		if ( item.users > 0 && !item.armed && write_byte ( address, 0xCC ) )
			item.armed = true;
		else if ( item.users <= 0 && !item.armed )
			wire_traps.remove_at ( static_cast < size_t > ( trap ) );

	}

}

void debugger::freeze_others ( uint32_t thread_id ) {

	for ( const thread_entry& item : threads ) {

		if ( item.id == thread_id || !item.handle || frozen_thread ( item.id ) )
			continue;

		bool stepping_thread = false;

		for ( const wire_step& step : wire_steps )
			stepping_thread = stepping_thread || step.thread == item.id;

		if ( stepping_thread )
			continue;

		if ( SuspendThread ( static_cast < HANDLE > ( item.handle ) ) != static_cast < DWORD > ( -1 ) ) {

			wire_frozen.push ( item.handle );
			wire_frozen_ids.push ( item.id );

		}

	}

}

void debugger::thaw_others ( ) {

	for ( void* handle : wire_frozen )
		ResumeThread ( static_cast < HANDLE > ( handle ) );

	wire_frozen.clear ( );
	wire_frozen_ids.clear ( );

	for ( int32_t i = wire_skips.count ( ) - 1; i >= 0; i-- ) {

		if ( find_wire_hook ( wire_skips [ static_cast < size_t > ( i ) ].address ) < 0 )
			wire_skips.remove_at ( static_cast < size_t > ( i ) );

	}

}

void debugger::step_past ( void* thread, uint32_t thread_id, uint64_t at ) {

	wire_step& made = wire_steps.emplace ( );

	made.thread = thread_id;
	made.address = at;
	adjust ( thread, true, at, true );
	freeze_others ( thread_id );

}

bool debugger::wire_hit ( uint64_t at, void* thread, uint32_t thread_id ) {

	int32_t trap = find_wire_trap ( at );
	int32_t hook = trap < 0 ? find_wire_hook ( at ) : -1;

	if ( trap < 0 && hook < 0 )
		return false;

	bool frozen = frozen_thread ( thread_id );
	uint64_t registers [ 18 ] = { };

	get_registers ( thread, registers );

	if ( trap >= 0 ) {

		int32_t found = -1;

		for ( int32_t i = wire_waits.count ( ) - 1; i >= 0 && found < 0; i-- ) {

			const wire_wait& wait = wire_waits [ static_cast < size_t > ( i ) ];

			if ( wait.thread == thread_id && wait.back == at && registers [ 4 ] > wait.sp )
				found = i;

		}

		if ( found >= 0 ) {

			wire_wait wait = wire_waits [ static_cast < size_t > ( found ) ];
			int64_t result = static_cast < int64_t > ( static_cast < int32_t > ( registers [ 0 ] & 0xFFFFFFFFull ) );

			wire_waits.remove_at ( static_cast < size_t > ( found ) );
			wire_traps [ static_cast < size_t > ( trap ) ].users--;
			emit_packet ( wait.call, wait.args, wait.stack, wait.depth, thread_id, result );

		}

		wire_trap& item = wire_traps [ static_cast < size_t > ( trap ) ];

		if ( frozen ) {

			adjust ( thread, true, at, false );

			if ( item.users <= 0 && item.armed && !stepping_at ( at ) ) {

				write_byte ( at, item.original );
				wire_traps.remove_at ( static_cast < size_t > ( trap ) );

			}

			return true;

		}

		if ( item.armed ) {

			write_byte ( at, item.original );
			item.armed = false;

		}

		if ( item.users > 0 )
			step_past ( thread, thread_id, at );
		else {

			adjust ( thread, true, at, false );

			if ( !stepping_at ( at ) )
				wire_traps.remove_at ( static_cast < size_t > ( trap ) );

		}

		return true;

	}

	wire_hook& entry = wire_hooks [ static_cast < size_t > ( hook ) ];

	if ( !take_skip ( thread_id, at ) ) {

		uint64_t args [ 7 ] = { };
		uint64_t stack [ wire::packet_stack ] = { };

		registers [ 16 ] = at;
		wire_arguments ( registers, args );

		int32_t depth = wire_stack ( registers, stack, wire::packet_stack );

		if ( wire::api_outgoing ( entry.call ) )
			emit_packet ( entry.call, args, stack, depth, thread_id, 0 );
		else {

			uint64_t back = 0;

			if ( read_memory ( registers [ 4 ], &back, wide_target ? 8 : 4 ) && back && find_wire_hook ( back ) < 0 && find_point ( back ) < 0 && wire_waits.count ( ) < 4096 ) {

				int32_t slot = find_wire_trap ( back );

				if ( slot < 0 ) {

					wire_trap made;

					made.address = back;

					if ( read_memory ( back, &made.original, 1 ) && write_byte ( back, 0xCC ) ) {

						made.armed = true;
						wire_traps.push ( made );
						slot = wire_traps.count ( ) - 1;

					}

				} else if ( !wire_traps [ static_cast < size_t > ( slot ) ].armed && !stepping_at ( back ) && write_byte ( back, 0xCC ) )
					wire_traps [ static_cast < size_t > ( slot ) ].armed = true;

				if ( slot >= 0 ) {

					wire_wait& wait = wire_waits.emplace ( );

					wait.thread = thread_id;
					wait.back = back;
					wait.sp = registers [ 4 ];
					wait.call = entry.call;
					wait.depth = depth;

					for ( int32_t i = 0; i < 7; i++ )
						wait.args [ i ] = args [ i ];

					for ( int32_t i = 0; i < depth; i++ )
						wait.stack [ i ] = stack [ i ];

					wire_traps [ static_cast < size_t > ( slot ) ].users++;

				}

			}

		}

	}

	wire_hook& again = wire_hooks [ static_cast < size_t > ( hook ) ];

	if ( frozen ) {

		adjust ( thread, true, at, false );

		wire_step& skip = wire_skips.emplace ( );

		skip.thread = thread_id;
		skip.address = at;

		return true;

	}

	if ( again.armed ) {

		write_byte ( at, again.original );
		again.armed = false;

	}

	step_past ( thread, thread_id, at );

	return true;

}

bool debugger::wire_stepped ( void* thread ) {

	uint32_t thread_id = GetThreadId ( static_cast < HANDLE > ( thread ) );
	int32_t found = -1;

	for ( int32_t i = 0; i < wire_steps.count ( ) && found < 0; i++ ) {

		if ( wire_steps [ static_cast < size_t > ( i ) ].thread == thread_id )
			found = i;

	}

	if ( found < 0 )
		return false;

	uint64_t at = wire_steps [ static_cast < size_t > ( found ) ].address;

	wire_steps.remove_at ( static_cast < size_t > ( found ) );
	rearm_wire ( at );

	if ( wire_steps.empty ( ) )
		thaw_others ( );

	return true;

}

void debugger::wire_thread_gone ( uint32_t thread_id ) {

	for ( int32_t i = wire_waits.count ( ) - 1; i >= 0; i-- ) {

		if ( wire_waits [ static_cast < size_t > ( i ) ].thread != thread_id )
			continue;

		int32_t trap = find_wire_trap ( wire_waits [ static_cast < size_t > ( i ) ].back );

		if ( trap >= 0 )
			wire_traps [ static_cast < size_t > ( trap ) ].users--;

		wire_waits.remove_at ( static_cast < size_t > ( i ) );

	}

	for ( int32_t i = wire_steps.count ( ) - 1; i >= 0; i-- ) {

		if ( wire_steps [ static_cast < size_t > ( i ) ].thread != thread_id )
			continue;

		uint64_t at = wire_steps [ static_cast < size_t > ( i ) ].address;

		wire_steps.remove_at ( static_cast < size_t > ( i ) );
		rearm_wire ( at );

	}

	for ( int32_t i = wire_skips.count ( ) - 1; i >= 0; i-- ) {

		if ( wire_skips [ static_cast < size_t > ( i ) ].thread == thread_id )
			wire_skips.remove_at ( static_cast < size_t > ( i ) );

	}

	if ( wire_steps.empty ( ) && !wire_frozen.empty ( ) )
		thaw_others ( );

}

void debugger::clear_wire_state ( ) {

	wire_hooks.clear ( );
	wire_traps.clear ( );
	wire_waits.clear ( );
	wire_steps.clear ( );
	wire_skips.clear ( );
	wire_frozen.clear ( );
	wire_frozen_ids.clear ( );
	wire_synced = -1;
	wire_modules_seen = -1;
	export_cache.clear ( );
	reset_wire_queue ( );

}