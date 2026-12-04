#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"
#include "gauge/value/value.h"
#include "gauge/source/source.h"
#include "gauge/pointers/pointers.h"

namespace gauge {

	constexpr int32_t watch_room = 64;

	struct watch_entry {

		base::text description;
		base::text module;
		uint64_t address = 0;
		bool pointer = false;
		pointer_path path;
		value_type type = value_type::DWORD;
		int32_t length = 0;
		bool hex = false;
		bool frozen = false;
		uint8_t frozen_bytes [ watch_room ] = { };
		int32_t frozen_length = 0;

	};

	int32_t watch_size ( const watch_entry& entry );

	bool watch_address ( const watch_entry& entry, const source& from, const base::list < module_span >& modules, uint64_t& address );

	bool watch_read ( const watch_entry& entry, const source& from, const base::list < module_span >& modules, uint8_t* out, int32_t room, int32_t& length );

	bool watch_write ( watch_entry& entry, const source& from, const base::list < module_span >& modules, const wchar_t* text, base::writer& problem );

	bool watch_freeze ( watch_entry& entry, const source& from, const base::list < module_span >& modules, bool on );

	int32_t freeze_tick ( const base::list < watch_entry >& entries, const source& from, const base::list < module_span >& modules );

	void watch_text ( const watch_entry& entry, const source& from, const base::list < module_span >& modules, base::writer& out );

	void watch_where ( const watch_entry& entry, const base::list < module_span >& modules, base::writer& out );

	void watch_line ( const watch_entry& entry, base::writer& out );

	bool watch_parse ( uint64_t address, const wchar_t* rest, watch_entry& entry );

	void escape_word ( const wchar_t* text, base::writer& out );

	void unescape_word ( const wchar_t* text, int32_t length, base::writer& out );

}
