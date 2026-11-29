#pragma once

#include "loader/dex/dex.h"

namespace loader {

	enum class dex_local_kind : uint8_t {

		SELF,
		PARAMETER,
		LOCAL,
		RESTART,

	};

	enum class dex_event_kind : uint8_t {

		LINE,
		START,
		END,
		RESTART,
		PROLOGUE,
		EPILOGUE,
		SOURCE,

	};

	struct dex_local {

		uint32_t reg = 0;
		uint32_t name = 0xFFFFFFFFu;
		uint32_t type = 0xFFFFFFFFu;
		uint32_t signature = 0xFFFFFFFFu;
		uint32_t start = 0;
		uint32_t end = 0;
		dex_local_kind kind = dex_local_kind::LOCAL;

	};

	struct dex_position {

		uint32_t address = 0;
		uint32_t line = 0;

	};

	struct dex_debug_event {

		uint32_t address = 0;
		uint32_t reg = 0;
		uint32_t value = 0xFFFFFFFFu;
		uint32_t type = 0xFFFFFFFFu;
		uint32_t signature = 0xFFFFFFFFu;
		dex_event_kind kind = dex_event_kind::LINE;

	};

	struct dex_live {

		uint32_t name = 0xFFFFFFFFu;
		uint32_t type = 0xFFFFFFFFu;
		uint32_t signature = 0xFFFFFFFFu;
		uint32_t start = 0;
		dex_local_kind kind = dex_local_kind::LOCAL;
		bool live = false;
		bool known = false;

	};

	struct dex_debug {

		uint64_t offset = 0;
		uint32_t line_start = 0;
		uint32_t units = 0;
		base::list < uint32_t > parameters;
		base::list < uint32_t > parameter_registers;
		base::list < uint32_t > parameter_types;
		base::list < dex_position > positions;
		base::list < dex_local > locals;
		base::list < dex_debug_event > events;
		bool valid = false;

	};

	uint32_t dex_compact_debug ( const dex_part& part, uint32_t method );

	void dex_method_parameters ( const dex_part& part, uint32_t method, base::list < uint32_t >& types );

	bool dex_debug_read ( const dex_part& part, uint32_t method, uint32_t debug, uint16_t registers, uint16_t ins, bool is_static, uint32_t units, dex_debug& out );

	bool dex_debug_info ( const dex_image& image, const dex_method& method, dex_debug& out );

	const dex_method* dex_method_at ( const dex_image& image, uint64_t address );

	int32_t dex_debug_line ( const dex_debug& info, uint32_t address );

	const dex_local* dex_debug_local ( const dex_debug& info, uint32_t reg, uint32_t address );

	void dex_local_text ( const dex_part& part, const dex_local& item, base::writer& out );

	void dex_debug_end ( dex_debug& out, base::list < dex_live >& table, uint32_t reg, uint32_t address );

	void dex_event_add ( dex_debug& out, dex_event_kind kind, uint32_t address, uint32_t reg, const dex_live* slot, uint32_t value );

	void dex_event_text ( const dex_part& part, const dex_debug_event& item, base::writer& text, base::writer& note );

}
