#pragma once

#include "base/types/types.h"
#include "arm32/decoder/decoder.h"

namespace arm32 {

	bool decode_thumb ( draft& d, const uint8_t* bytes, size_t size, uint8_t it );

	uint8_t advance_it ( uint8_t it );

	bool thumb_narrow ( draft& d, uint32_t code );

	bool thumb_shift_add ( draft& d, uint32_t code );

	bool thumb_logic ( draft& d, uint32_t code );

	bool thumb_special ( draft& d, uint32_t code );

	bool thumb_single ( draft& d, uint32_t code );

	bool thumb_misc ( draft& d, uint32_t code );

	bool thumb_if_then ( draft& d, uint32_t code );

	bool thumb_wide ( draft& d, uint32_t code );

	bool thumb_multiple ( draft& d, uint32_t code );

	bool thumb_dual ( draft& d, uint32_t code );

	bool thumb_shifted ( draft& d, uint32_t code );

	bool thumb_modified ( draft& d, uint32_t code );

	bool thumb_plain ( draft& d, uint32_t code );

	bool thumb_branch ( draft& d, uint32_t code );

	bool thumb_control ( draft& d, uint32_t code );

	bool thumb_store ( draft& d, uint32_t code );

	bool thumb_load ( draft& d, uint32_t code );

	bool thumb_register ( draft& d, uint32_t code );

	bool thumb_multiply ( draft& d, uint32_t code );

	bool thumb_long_multiply ( draft& d, uint32_t code );

	bool thumb_coprocessor ( draft& d, uint32_t code );

}
