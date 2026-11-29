#pragma once

#include "analysis/discovery/discovery.h"
#include "arm64/instruction/instruction.h"

namespace analysis {

	struct arm_regs {

		uint64_t value [ 32 ] = { };
		uint64_t loaded [ 32 ] = { };
		uint32_t known = 0;
		uint32_t exact = 0;
		uint32_t holds = 0;
		uint64_t compare = 0;
		bool compared = false;
		uint32_t bound = 0;

	};

	struct arm_seen {

		arm64::instruction ins;
		uint64_t source = 0;
		bool known = false;

	};

	struct arm_pending {

		uint64_t address = 0;
		arm_regs regs;

	};

	uint32_t arm_written ( const arm64::instruction& ins );

	bool arm_store ( const arm64::instruction& ins );

	bool arm_source ( const arm_regs& regs, const arm64::instruction& ins, uint64_t& value );

	bool arm_reference ( const arm_regs& regs, const arm64::instruction& ins, uint64_t& target, ref& type );

	void arm_step ( arm_regs& regs, const arm64::instruction& ins );

	bool arm_slot ( const arm_regs& regs, const arm64::instruction& ins, uint64_t& slot );

	bool arm_flags ( const arm64::instruction& ins );

	void arm_limit ( arm_regs& regs, uint32_t code, bool taken );

	int32_t arm_def ( const arm_seen* ring, int32_t before, uint32_t reg );

	bool arm_bound ( const arm_seen* ring, int32_t before, uint32_t& bound );

	void arm_table ( worker& w, base::list < arm_pending >& pending, const arm_regs& regs, const arm_seen* ring, int32_t count );

	void arm_pointer ( worker& w, const arm_regs& regs, uint32_t reg );

	void arm_walk ( worker& w, uint64_t seed );

	void arm_pdata ( engine& e, base::list < seed_entry >& seeds );

	bool arm_padding ( uint32_t word );

	bool arm_entry ( uint32_t word );

	bool arm_boundary ( const engine& e, const code_map& map, uint64_t offset );

	void arm_prologues ( engine& e, base::list < uint64_t >& out );

	int32_t arm_thunk ( const engine& e, uint64_t start );

	bool arm_replay ( const database& db, uint64_t address, arm_regs& regs, arm64::instruction& ins );

	bool arm_target ( const database& db, uint64_t address, uint64_t& target, ref& type );

	bool arm_branch_slot ( const database& db, uint64_t address, uint64_t& slot );

}
