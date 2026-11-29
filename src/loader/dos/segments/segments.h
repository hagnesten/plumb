#pragma once

#include "loader/binary/binary.h"

namespace loader {

	void real_paragraph ( binary& file, uint32_t paragraph );

	bool real_split ( const binary& file, uint64_t linear, uint32_t& segment, uint32_t& offset );

	int32_t real_text ( const binary& file, uint64_t linear, wchar_t* out, int32_t room );

	section& real_section ( binary& file, const wchar_t* name, int32_t number, uint64_t address, uint64_t size, uint64_t offset, uint64_t raw, kind type );

	bool real_extension ( const binary& file, const wchar_t* extension );

	int32_t real_pascal ( const binary& file, uint64_t offset, base::text& out );

	void real_note ( binary& file, const base::writer& text );

	void real_own ( binary& file );

	void real_start ( binary& file, format type, uint8_t bits );

	int32_t real_object_bits ( const binary& file, uint64_t linear );

	bool real_wide ( const binary& file, uint64_t linear );

	bool real_narrow ( const binary& file, uint64_t linear );

}
