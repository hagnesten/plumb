#include "loader/minidump/vectors/vectors.h"

bool loader::minidump_context_xstate ( const minidump_reader& r, uint32_t size, uint32_t at, uint32_t legacy_size, crash_xstate& out ) {

	out = crash_xstate ( );

	if ( size < legacy_size + 24 )
		return false;

	uint64_t extended = static_cast < uint64_t > ( at ) + legacy_size;
	int32_t offset = static_cast < int32_t > ( r.u32 ( extended + 16 ) );
	uint32_t length = r.u32 ( extended + 20 );
	int64_t header = static_cast < int64_t > ( extended ) + offset;

	if ( length < 64 || header < static_cast < int64_t > ( at ) || static_cast < uint64_t > ( header ) + length > static_cast < uint64_t > ( at ) + size || !r.fits ( static_cast < uint64_t > ( header ), length ) )
		return false;

	out.header = r.data + header;
	out.room = length;

	return true;

}

void loader::minidump_read_vectors ( const minidump_reader& r, machine arch, uint32_t size, uint32_t at, crash_image& image, crash_thread& thread ) {

	crash_begin_vectors ( image, thread );

	if ( !size || !r.fits ( at, size ) )
		return;

	const uint8_t* context = r.data + at;
	crash_xstate state;

	if ( arch == machine::X64 && size >= 0x4D0 ) {

		uint32_t flags = r.u32 ( static_cast < uint64_t > ( at ) + 0x30 );

		if ( ( flags & 0x00100008u ) != 0x00100008u )
			return;

		bool extended = ( flags & 0x40 ) && minidump_context_xstate ( r, size, at, 0x4D0, state );

		crash_x87_vectors ( image, thread, context + 0x100, 16, extended ? &state : nullptr );

	} else if ( arch == machine::X86 && size >= 716 ) {

		uint32_t flags = r.u32 ( at );
		bool extended = ( flags & 0x40 ) && minidump_context_xstate ( r, size, at, 716, state );

		if ( ( flags & 0x00010020u ) == 0x00010020u )
			crash_x87_vectors ( image, thread, context + 0xCC, 8, extended ? &state : nullptr );
		else if ( ( flags & 0x00010008u ) == 0x00010008u )
			crash_fsave_vectors ( image, thread, context + 0x1C );

	} else if ( arch == machine::ARM64 && size >= 0x390 ) {

		if ( ( r.u32 ( at ) & 0x00400004u ) != 0x00400004u )
			return;

		crash_add_vector ( image, thread, L"fpcr", -1, context + 0x310, 4, 2 );
		crash_add_vector ( image, thread, L"fpsr", -1, context + 0x314, 4, 2 );
		crash_simd_vectors ( image, thread, context + 0x110, 32, 16, L"v" );

	} else if ( arch == machine::ARM && size >= 0x1A0 ) {

		if ( ( r.u32 ( at ) & 0x00200004u ) != 0x00200004u )
			return;

		crash_add_vector ( image, thread, L"fpscr", -1, context + 0x48, 4, 2 );
		crash_simd_vectors ( image, thread, context + 0x50, 32, 8, L"d" );

	}

}
