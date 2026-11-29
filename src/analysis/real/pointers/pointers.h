#pragma once

#include "analysis/discovery/discovery.h"

namespace analysis {

	bool real_prologue ( const loader::binary& file, uint64_t linear );

	bool real_boundary ( const engine& e, const code_map& map, uint64_t offset );

	bool real_single_code_segment ( const engine& e, uint64_t& base_out );

	bool real_known_paragraph ( const loader::binary& file, uint32_t paragraph );

	bool real_near_target ( const engine& e, uint64_t place, uint64_t code_base, bool single, uint64_t& target );

	bool real_far_target ( const engine& e, uint64_t place, uint64_t& target );

	bool real_pointer_place ( const engine& e, const loader::section& item, uint64_t place );

	void real_pointers ( engine& e, base::list < uint64_t >& seeds, bool record, base::list < xref >& found );

}
