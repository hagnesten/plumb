#pragma once

#include "loader/dwarf/context/context.h"

namespace loader::dwarf {

	bool read_form ( cursor& c, const unit& owner, uint32_t form, int64_t implicit, form_value& out );

	bool skip_die ( const context& state, cursor& c, const unit& owner, const abbrev& item );

	bool read_die ( const context& state, int32_t index, die_view& out );

	void assign_attribute ( die_view& out, uint32_t name, const form_value& value );

	bool text_of ( const context& state, const unit& owner, const form_value& value, const uint8_t*& text, uint64_t& length );

	bool address_index ( const context& state, const unit& owner, uint64_t index, uint64_t& out );

	bool address_of ( const context& state, const unit& owner, const form_value& value, uint64_t& out );

	bool unsigned_of ( const form_value& value, uint64_t& out );

	int64_t signed_of ( const form_value& value, bool extend );

	int32_t target_of ( const context& state, const form_value& value );

	bool section_offset ( const form_value& value, uint64_t& out );

}
