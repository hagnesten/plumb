#include "debugger/target/context/context.h"
#include "debugger/core/state/state.h"
#include "debugger/remote/session/session.h"
#include "debugger/remote/target/target.h"
#include <windows.h>

bool debugger::read_vectors ( void* thread, snapshot& out ) {

	out.vector_count = 0;
	out.avx = false;

	if ( !wide_target ) {

		WOW64_CONTEXT context = { };

		context.ContextFlags = WOW64_CONTEXT_EXTENDED_REGISTERS;

		if ( !Wow64GetThreadContext ( static_cast < HANDLE > ( thread ), &context ) )
			return false;

		__builtin_memcpy ( &out.mxcsr, context.ExtendedRegisters + 24, 4 );

		for ( int32_t i = 0; i < 8; i++ )
			__builtin_memcpy ( out.vectors [ i ], context.ExtendedRegisters + 160 + i * 16, 16 );

		out.vector_count = 8;

		return true;

	}

	DWORD length = 0;
	DWORD flags = CONTEXT_ALL | CONTEXT_XSTATE;
	bool xstate = ( GetEnabledXStateFeatures ( ) & XSTATE_MASK_AVX ) != 0;

	if ( !xstate )
		flags = CONTEXT_ALL;

	InitializeContext ( nullptr, flags, nullptr, &length );

	if ( !length )
		return false;

	base::list < uint8_t > buffer;
	CONTEXT* context = nullptr;

	buffer.resize ( length );

	if ( !InitializeContext ( buffer.data ( ), flags, &context, &length ) )
		return false;

	if ( xstate )
		SetXStateFeaturesMask ( context, XSTATE_MASK_AVX );

	if ( !GetThreadContext ( static_cast < HANDLE > ( thread ), context ) )
		return false;

	out.mxcsr = context->MxCsr;

	for ( int32_t i = 0; i < 16; i++ )
		__builtin_memcpy ( out.vectors [ i ], &context->FltSave.XmmRegisters [ i ], 16 );

	out.vector_count = 16;

	if ( xstate ) {

		DWORD feature = 0;
		M128A* upper = static_cast < M128A* > ( LocateXStateFeature ( context, XSTATE_AVX, &feature ) );
		DWORD64 mask = 0;

		GetXStateFeaturesMask ( context, &mask );

		if ( upper && feature >= 16 * sizeof ( M128A ) ) {

			for ( int32_t i = 0; i < 16; i++ ) {

				if ( mask & XSTATE_MASK_AVX )
					__builtin_memcpy ( out.vectors [ i ] + 16, &upper [ i ], 16 );

			}

			out.avx = true;

		}

	}

	return true;

}

bool debugger::write_general ( void* thread, int32_t index, uint64_t value ) {

	if ( index < 0 || index >= 18 )
		return false;

	if ( wide_target ) {

		CONTEXT context = { };

		context.ContextFlags = CONTEXT_FULL;

		if ( !GetThreadContext ( static_cast < HANDLE > ( thread ), &context ) )
			return false;

		DWORD64* slots [ 17 ] = { &context.Rax, &context.Rcx, &context.Rdx, &context.Rbx, &context.Rsp, &context.Rbp, &context.Rsi, &context.Rdi, &context.R8, &context.R9, &context.R10, &context.R11, &context.R12, &context.R13, &context.R14, &context.R15, &context.Rip };

		if ( index == 17 )
			context.EFlags = static_cast < DWORD > ( value );
		else
			*slots [ index ] = value;

		return SetThreadContext ( static_cast < HANDLE > ( thread ), &context ) != FALSE;

	}

	if ( index >= 8 && index < 16 )
		return false;

	WOW64_CONTEXT context = { };

	context.ContextFlags = WOW64_CONTEXT_FULL;

	if ( !Wow64GetThreadContext ( static_cast < HANDLE > ( thread ), &context ) )
		return false;

	DWORD* slots [ 8 ] = { &context.Eax, &context.Ecx, &context.Edx, &context.Ebx, &context.Esp, &context.Ebp, &context.Esi, &context.Edi };

	if ( index == 16 )
		context.Eip = static_cast < DWORD > ( value );
	else if ( index == 17 )
		context.EFlags = static_cast < DWORD > ( value );
	else
		*slots [ index ] = static_cast < DWORD > ( value );

	return Wow64SetThreadContext ( static_cast < HANDLE > ( thread ), &context ) != FALSE;

}

bool debugger::write_wide_vector ( void* thread, int32_t index, const uint8_t* bytes, int32_t size ) {

	if ( !wide_target ) {

		if ( index < 0 || index >= 8 || size > 16 )
			return false;

		WOW64_CONTEXT context = { };

		context.ContextFlags = WOW64_CONTEXT_EXTENDED_REGISTERS;

		if ( !Wow64GetThreadContext ( static_cast < HANDLE > ( thread ), &context ) )
			return false;

		__builtin_memcpy ( context.ExtendedRegisters + 160 + index * 16, bytes, static_cast < size_t > ( size ) );

		return Wow64SetThreadContext ( static_cast < HANDLE > ( thread ), &context ) != FALSE;

	}

	if ( index < 0 || index >= 16 || size <= 0 || size > 32 )
		return false;

	bool xstate = size > 16 && ( GetEnabledXStateFeatures ( ) & XSTATE_MASK_AVX ) != 0;
	DWORD flags = xstate ? CONTEXT_ALL | CONTEXT_XSTATE : CONTEXT_ALL;
	DWORD length = 0;

	InitializeContext ( nullptr, flags, nullptr, &length );

	base::list < uint8_t > buffer;
	CONTEXT* context = nullptr;

	buffer.resize ( length ? length : 1 );

	if ( !length || !InitializeContext ( buffer.data ( ), flags, &context, &length ) )
		return false;

	if ( xstate )
		SetXStateFeaturesMask ( context, XSTATE_MASK_AVX );

	if ( !GetThreadContext ( static_cast < HANDLE > ( thread ), context ) )
		return false;

	__builtin_memcpy ( &context->FltSave.XmmRegisters [ index ], bytes, static_cast < size_t > ( size < 16 ? size : 16 ) );

	if ( xstate ) {

		DWORD feature = 0;
		M128A* upper = static_cast < M128A* > ( LocateXStateFeature ( context, XSTATE_AVX, &feature ) );

		if ( upper && feature >= 16 * sizeof ( M128A ) )
			__builtin_memcpy ( &upper [ index ], bytes + 16, static_cast < size_t > ( size - 16 ) );

	}

	return SetThreadContext ( static_cast < HANDLE > ( thread ), context ) != FALSE;

}

bool debugger::apply_writes ( void* thread ) {

	base::list < register_write > batch;

	AcquireSRWLockExclusive ( &lock );
	batch = base::move ( writes );
	writes.clear ( );
	ReleaseSRWLockExclusive ( &lock );

	for ( const register_write& item : batch ) {

		if ( item.vector )
			write_wide_vector ( thread, item.index, item.bytes, item.size );
		else
			write_general ( thread, item.index, item.value );

	}

	return !batch.empty ( );

}

bool debugger::write_register ( int32_t index, uint64_t value ) {

	if ( remote::engaged ( ) )
		return remote::write_register ( index, value );

	if ( !active ( ) )
		return false;

	AcquireSRWLockExclusive ( &lock );

	register_write& item = writes.emplace ( );

	item.index = index;
	item.value = value;
	ReleaseSRWLockExclusive ( &lock );

	if ( wake )
		SetEvent ( wake );

	return true;

}

bool debugger::write_vector ( int32_t index, const uint8_t* bytes, int32_t size ) {

	if ( remote::engaged ( ) || !active ( ) || size <= 0 || size > 32 )
		return false;

	AcquireSRWLockExclusive ( &lock );

	register_write& item = writes.emplace ( );

	item.index = index;
	item.vector = true;
	item.size = size;
	__builtin_memcpy ( item.bytes, bytes, static_cast < size_t > ( size ) );
	ReleaseSRWLockExclusive ( &lock );

	if ( wake )
		SetEvent ( wake );

	return true;

}
