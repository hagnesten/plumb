#pragma once

#include "python/host/host.h"
#include "python/interpreter/interpreter.h"
#include "script/engine/engine.h"
#include "base/list/list.h"

namespace ui {

	class app;

	struct python_bridge : python::host {

		app* owner = nullptr;
		script::engine* values = nullptr;
		base::list < wchar_t > pending;
		wchar_t reason [ 300 ] = { };

		void print ( const wchar_t* text, int32_t length ) override;

		bool disassemble ( uint64_t address, int32_t count, base::list < wchar_t >& out ) override;

		bool decompile ( uint64_t address, base::list < wchar_t >& out ) override;

		bool functions ( base::list < uint64_t >& out ) override;

		bool name ( uint64_t address, base::list < wchar_t >& out ) override;

		bool set_name ( uint64_t address, const wchar_t* name ) override;

		bool read_bytes ( uint64_t address, int32_t size, base::list < uint8_t >& out ) override;

		bool refs_to ( uint64_t address, base::list < uint64_t >& out ) override;

		bool refs_from ( uint64_t address, base::list < uint64_t >& out ) override;

		bool here ( uint64_t& out ) override;

		bool call ( python::interpreter& owner_engine, const wchar_t* name, const python::value* args, int32_t count, python::value& result, bool& known ) override;

		const wchar_t* failure ( ) override;

		bool forward ( const wchar_t* name, const script::value* args, int32_t count, script::value& result, bool& known );

		bool forward_numbers ( const wchar_t* name, const int64_t* numbers, int32_t count, script::value& result );

		bool text_result ( script::value item, base::list < wchar_t >& out );

		bool number_list ( script::value item, base::list < uint64_t >& out );

		script::value to_script ( python::interpreter& engine, const python::value& item, int32_t depth );

		python::value from_script ( python::interpreter& engine, script::value item, int32_t depth );

		void flush ( );

	};

	python::mode python_mode_of ( const wchar_t* source, python::mode fallback );

}
