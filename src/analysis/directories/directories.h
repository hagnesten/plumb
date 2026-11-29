#pragma once

#include "analysis/discovery/discovery.h"

namespace analysis {

	extern const uint32_t guard_wide_fields [ 4 ];

	extern const uint32_t guard_narrow_fields [ 4 ];

	bool read_rva ( const loader::binary& file, uint64_t address, uint32_t& value );

	bool read_wide ( const loader::binary& file, uint64_t address, bool wide, uint64_t& value );

	void directory_ref ( engine& e, uint64_t target, uint64_t source, base::list < xref >& found );

	void runtime_refs ( engine& e, uint64_t entry, base::list < xref >& found, base::list < uint64_t >& infos );

	bool c_specific_handler ( engine& e, uint64_t handler );

	void scope_refs ( engine& e, uint64_t table, base::list < xref >& found, base::list < uint64_t >& code );

	void unwind_refs ( engine& e, uint64_t info, base::list < xref >& found, base::list < uint64_t >& code, base::list < uint64_t >& handlers, base::list < uint64_t >& chained );

	void exception_refs ( engine& e, base::list < xref >& found, base::list < uint64_t >& code, base::list < uint64_t >& handlers );

	void guard_table ( engine& e, uint64_t table, uint64_t count, uint32_t stride, base::list < xref >& found );

	void guard_refs ( engine& e, base::list < xref >& found );

}
