#include "debugger/ptrace/vectors/vectors.h"

#if defined ( __linux__ )

#include "debugger/ptrace/calls/calls.h"
#include "debugger/ptrace/state/state.h"
#include "platform/syscalls/syscalls.h"
#include "base/strings/strings.h"

namespace {

	uint64_t load64 ( const uint8_t* at ) {

		uint64_t value = 0;

		__builtin_memcpy ( &value, at, 8 );

		return value;

	}

	void store64 ( uint8_t* at, uint64_t value ) {

		__builtin_memcpy ( at, &value, 8 );

	}

}

bool debugger::trace::read_xstate ( int32_t thread, xstate_area& out ) {

	io_span span;

	span.base = out.bytes;
	span.length = xstate_room;

	if ( !platform::kernel::failed ( request ( GET_REGISTER_SET, thread, NOTE_EXTENDED_STATE, reinterpret_cast < uint64_t > ( &span ) ) ) && span.length >= 512 ) {

		out.size = static_cast < int32_t > ( span.length );
		out.extended = span.length > 512;

		return true;

	}

	if ( platform::kernel::failed ( request ( GET_FLOATS, thread, 0, reinterpret_cast < uint64_t > ( out.bytes ) ) ) )
		return false;

	out.size = 512;
	out.extended = false;

	return true;

}

bool debugger::trace::write_xstate ( int32_t thread, xstate_area& in ) {

	if ( in.extended ) {

		io_span span;

		span.base = in.bytes;
		span.length = static_cast < uint64_t > ( in.size );

		return !platform::kernel::failed ( request ( SET_REGISTER_SET, thread, NOTE_EXTENDED_STATE, reinterpret_cast < uint64_t > ( &span ) ) );

	}

	return !platform::kernel::failed ( request ( SET_FLOATS, thread, 0, reinterpret_cast < uint64_t > ( in.bytes ) ) );

}

bool debugger::trace::avx_present ( const xstate_area& area ) {

	return area.extended && area.size >= xstate_ymm + 256 && ( load64 ( area.bytes + xstate_features ) & 4 );

}

bool debugger::trace::read_vectors ( int32_t thread, bool wide, snapshot& out ) {

	xstate_area area;

	out.vector_count = 0;
	out.avx = false;

	if ( !read_xstate ( thread, area ) )
		return false;

	int32_t count = wide ? 16 : 8;
	bool avx = avx_present ( area );
	bool upper = avx && ( load64 ( area.bytes + xstate_header ) & 4 );

	__builtin_memcpy ( &out.mxcsr, area.bytes + xstate_mxcsr, 4 );

	for ( int32_t i = 0; i < count; i++ ) {

		__builtin_memcpy ( out.vectors [ i ], area.bytes + xstate_xmm + i * 16, 16 );

		if ( upper )
			__builtin_memcpy ( out.vectors [ i ] + 16, area.bytes + xstate_ymm + i * 16, 16 );
		else
			__builtin_memset ( out.vectors [ i ] + 16, 0, 16 );

	}

	out.vector_count = count;
	out.avx = avx;

	return true;

}

bool debugger::trace::write_vector_bytes ( int32_t thread, bool wide, int32_t index, const uint8_t* bytes, int32_t size ) {

	if ( index < 0 || index >= ( wide ? 16 : 8 ) || size <= 0 || size > 32 )
		return false;

	xstate_area area;

	if ( !read_xstate ( thread, area ) )
		return false;

	if ( size > 16 && !avx_present ( area ) )
		return false;

	__builtin_memcpy ( area.bytes + xstate_xmm + index * 16, bytes, static_cast < size_t > ( size < 16 ? size : 16 ) );

	if ( area.extended ) {

		uint64_t present = load64 ( area.bytes + xstate_header ) | 2;

		if ( size > 16 ) {

			if ( !( present & 4 ) )
				__builtin_memset ( area.bytes + xstate_ymm, 0, 256 );

			__builtin_memcpy ( area.bytes + xstate_ymm + index * 16, bytes + 16, static_cast < size_t > ( size - 16 ) );
			present |= 4;

		}

		store64 ( area.bytes + xstate_header, present );

	}

	return write_xstate ( thread, area );

}

bool debugger::trace::write_general ( int32_t thread, int32_t index, uint64_t value ) {

	int32_t slot = user_slot ( index );
	user_registers registers;

	if ( slot < 0 || ( !inferior.wide && index >= 8 && index < 16 ) || !read_registers ( thread, registers ) )
		return false;

	if ( !inferior.wide && index != 17 )
		value &= 0xFFFFFFFFull;

	registers.value [ slot ] = value;

	return write_registers ( thread, registers );

}

bool debugger::trace::queue_change ( const register_change& change ) {

	bridge.guard.enter ( );

	bool ok = bridge.changes.count ( ) < 256;

	if ( ok )
		bridge.changes.push ( change );

	bridge.guard.leave ( );

	return ok;

}

bool debugger::trace::apply_changes ( int32_t thread ) {

	base::list < register_change > batch;

	bridge.guard.enter ( );

	for ( const register_change& item : bridge.changes )
		batch.push ( item );

	bridge.changes.clear ( );
	bridge.guard.leave ( );

	if ( batch.empty ( ) || !thread )
		return false;

	int32_t failed = 0;

	for ( const register_change& item : batch ) {

		bool ok = item.vector ? write_vector_bytes ( thread, inferior.wide, item.index, item.bytes, item.size ) : write_general ( thread, item.index, item.value );

		if ( !ok )
			failed++;

	}

	if ( failed )
		log_line ( failed == 1 ? L"A register could not be written" : L"Some registers could not be written" );

	wchar_t note [ 200 ] = { };

	bridge.guard.enter_shared ( );
	base::copy_text ( bridge.published.note, note, 200 );
	bridge.guard.leave_shared ( );
	publish ( status::PAUSED, thread, note );

	return true;

}

#endif