#pragma once

#include "debugger/control/session/session.h"
#include "base/list/list.h"

namespace debugger::remote {

	void terminate ( base::list < char >& text );

	bool exchange ( const base::list < char >& body, base::list < char >& reply, int32_t timeout_ms = 4000 );

	bool exchange ( const char* body, base::list < char >& reply, int32_t timeout_ms = 4000 );

	bool reply_ok ( const base::list < char >& reply );

	bool reply_error ( const base::list < char >& reply );

	bool read_raw ( uint64_t address, uint8_t* out, size_t size );

	bool write_raw ( uint64_t address, const uint8_t* data, size_t size );

	void forget_pages ( );

	int32_t gpr_slot ( int32_t gdb, bool wide );

	int32_t pc_slot ( );

	uint64_t read_value ( const uint8_t* bytes, int32_t size, bool big );

	bool read_layout ( const uint8_t* bytes, int32_t made, uint64_t* values );

	bool read_registers ( uint64_t* values );

	bool register_place ( int32_t slot, int32_t& number, int32_t& size, int32_t& offset );

	bool write_register ( int32_t slot, uint64_t value );

	void publish ( status value, const wchar_t* note );

	void finish ( const wchar_t* note, uint32_t code );

	void fail ( const wchar_t* note );

}
