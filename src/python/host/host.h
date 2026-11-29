#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "python/values/values.h"

namespace python {

	class interpreter;

	struct host {

		virtual void print ( const wchar_t* text, int32_t length ) = 0;

		virtual bool disassemble ( uint64_t address, int32_t count, base::list < wchar_t >& out ) = 0;

		virtual bool decompile ( uint64_t address, base::list < wchar_t >& out ) = 0;

		virtual bool functions ( base::list < uint64_t >& out ) = 0;

		virtual bool name ( uint64_t address, base::list < wchar_t >& out ) = 0;

		virtual bool set_name ( uint64_t address, const wchar_t* name ) = 0;

		virtual bool read_bytes ( uint64_t address, int32_t size, base::list < uint8_t >& out ) = 0;

		virtual bool refs_to ( uint64_t address, base::list < uint64_t >& out ) = 0;

		virtual bool refs_from ( uint64_t address, base::list < uint64_t >& out ) = 0;

		virtual bool here ( uint64_t& out ) = 0;

		virtual bool call ( interpreter& owner, const wchar_t* name, const value* args, int32_t count, value& result, bool& known ) = 0;

		virtual const wchar_t* failure ( ) {

			return nullptr;

		}

	};

}
