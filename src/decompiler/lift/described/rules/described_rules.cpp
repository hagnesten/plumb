#include "decompiler/lift/described/rules/described_rules.h"
#include "cpus/ebpf/table/table.h"

const decompiler::drule decompiler::ebpf_rules [ ] = {
	{ "add", dop::ADD, dform::TWO, 8 }, { "add32", dop::ADD, dform::TWO, 4 },
	{ "sub", dop::SUB, dform::TWO, 8 }, { "sub32", dop::SUB, dform::TWO, 4 },
	{ "mul", dop::MUL, dform::TWO, 8 }, { "mul32", dop::MUL, dform::TWO, 4 },
	{ "div", dop::DIV, dform::TWO, 8 }, { "div32", dop::DIV, dform::TWO, 4 },
	{ "sdiv", dop::DIV, dform::TWO, 8, dcond::ALWAYS, true }, { "sdiv32", dop::DIV, dform::TWO, 4, dcond::ALWAYS, true },
	{ "mod", dop::MOD, dform::TWO, 8 }, { "mod32", dop::MOD, dform::TWO, 4 },
	{ "smod", dop::MOD, dform::TWO, 8, dcond::ALWAYS, true }, { "smod32", dop::MOD, dform::TWO, 4, dcond::ALWAYS, true },
	{ "or", dop::OR, dform::TWO, 8 }, { "or32", dop::OR, dform::TWO, 4 },
	{ "and", dop::AND, dform::TWO, 8 }, { "and32", dop::AND, dform::TWO, 4 },
	{ "xor", dop::XOR, dform::TWO, 8 }, { "xor32", dop::XOR, dform::TWO, 4 },
	{ "lsh", dop::SHL, dform::TWO, 8 }, { "lsh32", dop::SHL, dform::TWO, 4 },
	{ "rsh", dop::SHR, dform::TWO, 8 }, { "rsh32", dop::SHR, dform::TWO, 4 },
	{ "arsh", dop::SAR, dform::TWO, 8, dcond::ALWAYS, true }, { "arsh32", dop::SAR, dform::TWO, 4, dcond::ALWAYS, true },
	{ "mov", dop::MOVE, dform::TWO, 8 }, { "mov32", dop::MOVE, dform::TWO, 4 },
	{ "lddw", dop::MOVE, dform::TWO, 8 },
	{ "movsx8", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, true }, { "movsx16", dop::MOVE, dform::TWO, 2, dcond::ALWAYS, true },
	{ "movsx32", dop::MOVE, dform::TWO, 4, dcond::ALWAYS, true }, { "movsx8_32", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, true },
	{ "movsx16_32", dop::MOVE, dform::TWO, 2, dcond::ALWAYS, true },
	{ "neg", dop::NEG, dform::UNARY, 8 }, { "neg32", dop::NEG, dform::UNARY, 4 },
	{ "le16", dop::MOVE, dform::UNARY, 2 }, { "le32", dop::MOVE, dform::UNARY, 4 }, { "le64", dop::NOP, dform::UNARY, 8 },
	{ "be16", dop::SWAP, dform::UNARY, 2 }, { "be32", dop::SWAP, dform::UNARY, 4 }, { "be64", dop::SWAP, dform::UNARY, 8 },
	{ "bswap16", dop::SWAP, dform::UNARY, 2 }, { "bswap32", dop::SWAP, dform::UNARY, 4 }, { "bswap64", dop::SWAP, dform::UNARY, 8 },
	{ "ldxb", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "ldxh", dop::LOAD, dform::MEMORY_LOAD, 2 },
	{ "ldxw", dop::LOAD, dform::MEMORY_LOAD, 4 }, { "ldxdw", dop::LOAD, dform::MEMORY_LOAD, 8 },
	{ "ldxsb", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true }, { "ldxsh", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true },
	{ "ldxsw", dop::LOAD, dform::MEMORY_LOAD, 4, dcond::ALWAYS, true },
	{ "load_acquire8", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "load_acquire16", dop::LOAD, dform::MEMORY_LOAD, 2 },
	{ "load_acquire32", dop::LOAD, dform::MEMORY_LOAD, 4 }, { "load_acquire64", dop::LOAD, dform::MEMORY_LOAD, 8 },
	{ "stb", dop::STORE, dform::MEMORY_STORE, 1 }, { "sth", dop::STORE, dform::MEMORY_STORE, 2 },
	{ "stw", dop::STORE, dform::MEMORY_STORE, 4 }, { "stdw", dop::STORE, dform::MEMORY_STORE, 8 },
	{ "stxb", dop::STORE, dform::MEMORY_STORE, 1 }, { "stxh", dop::STORE, dform::MEMORY_STORE, 2 },
	{ "stxw", dop::STORE, dform::MEMORY_STORE, 4 }, { "stxdw", dop::STORE, dform::MEMORY_STORE, 8 },
	{ "store_release8", dop::STORE, dform::MEMORY_STORE, 1 }, { "store_release16", dop::STORE, dform::MEMORY_STORE, 2 },
	{ "store_release32", dop::STORE, dform::MEMORY_STORE, 4 }, { "store_release64", dop::STORE, dform::MEMORY_STORE, 8 },
	{ "atomic_add32", dop::XADD, dform::MEMORY_STORE, 4 }, { "atomic_add64", dop::XADD, dform::MEMORY_STORE, 8 },
	{ "atomic_fetch_add32", dop::XADD, dform::MEMORY_STORE, 4, dcond::ALWAYS, false, true }, { "atomic_fetch_add64", dop::XADD, dform::MEMORY_STORE, 8, dcond::ALWAYS, false, true },
	{ "atomic_or32", dop::OR, dform::MEMORY_STORE, 4 }, { "atomic_or64", dop::OR, dform::MEMORY_STORE, 8 },
	{ "atomic_and32", dop::AND, dform::MEMORY_STORE, 4 }, { "atomic_and64", dop::AND, dform::MEMORY_STORE, 8 },
	{ "atomic_xor32", dop::XOR, dform::MEMORY_STORE, 4 }, { "atomic_xor64", dop::XOR, dform::MEMORY_STORE, 8 },
	{ "atomic_fetch_or32", dop::OR, dform::MEMORY_STORE, 4, dcond::ALWAYS, false, true }, { "atomic_fetch_or64", dop::OR, dform::MEMORY_STORE, 8, dcond::ALWAYS, false, true },
	{ "atomic_fetch_and32", dop::AND, dform::MEMORY_STORE, 4, dcond::ALWAYS, false, true }, { "atomic_fetch_and64", dop::AND, dform::MEMORY_STORE, 8, dcond::ALWAYS, false, true },
	{ "atomic_fetch_xor32", dop::XOR, dform::MEMORY_STORE, 4, dcond::ALWAYS, false, true }, { "atomic_fetch_xor64", dop::XOR, dform::MEMORY_STORE, 8, dcond::ALWAYS, false, true },
	{ "atomic_xchg32", dop::XCHG, dform::MEMORY_STORE, 4, dcond::ALWAYS, false, true }, { "atomic_xchg64", dop::XCHG, dform::MEMORY_STORE, 8, dcond::ALWAYS, false, true },
	{ "atomic_cmpxchg32", dop::CMPXCHG, dform::MEMORY_STORE, 4, dcond::ALWAYS, false, true }, { "atomic_cmpxchg64", dop::CMPXCHG, dform::MEMORY_STORE, 8, dcond::ALWAYS, false, true },
	{ "ja", dop::JUMP, dform::TARGET, 8 }, { "ja32", dop::JUMP, dform::TARGET, 8 },
	{ "call", dop::CALL, dform::TARGET, 8 }, { "exit", dop::RETURN, dform::NONE, 8 },
	{ "jeq", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::EQ }, { "jeq32", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::EQ },
	{ "jne", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::NE }, { "jne32", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NE },
	{ "jgt", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::GT }, { "jgt32", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GT },
	{ "jge", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::GE }, { "jge32", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE },
	{ "jlt", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::LT }, { "jlt32", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT },
	{ "jle", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::LE }, { "jle32", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LE },
	{ "jsgt", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::GT, true }, { "jsgt32", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GT, true },
	{ "jsge", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::GE, true }, { "jsge32", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE, true },
	{ "jslt", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::LT, true }, { "jslt32", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT, true },
	{ "jsle", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::LE, true }, { "jsle32", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LE, true },
	{ "jset", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::TEST }, { "jset32", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::TEST },
};

const int32_t decompiler::ebpf_rule_count = static_cast < int32_t > ( sizeof ( ebpf_rules ) / sizeof ( ebpf_rules [ 0 ] ) );

const decompiler::dhelper decompiler::ebpf_helpers [ ] = {
	{ 1, L"bpf_map_lookup_elem", 2 }, { 2, L"bpf_map_update_elem", 4 }, { 3, L"bpf_map_delete_elem", 2 }, { 4, L"bpf_probe_read", 3 },
	{ 5, L"bpf_ktime_get_ns", 0 }, { 6, L"bpf_trace_printk", -1 }, { 7, L"bpf_get_prandom_u32", 0 }, { 8, L"bpf_get_smp_processor_id", 0 },
	{ 9, L"bpf_skb_store_bytes", 5 }, { 10, L"bpf_l3_csum_replace", 5 }, { 11, L"bpf_l4_csum_replace", 5 }, { 12, L"bpf_tail_call", 3 },
	{ 13, L"bpf_clone_redirect", 3 }, { 14, L"bpf_get_current_pid_tgid", 0 }, { 15, L"bpf_get_current_uid_gid", 0 }, { 16, L"bpf_get_current_comm", 2 },
	{ 17, L"bpf_get_cgroup_classid", 1 }, { 18, L"bpf_skb_vlan_push", 3 }, { 19, L"bpf_skb_vlan_pop", 1 }, { 20, L"bpf_skb_get_tunnel_key", 4 },
	{ 21, L"bpf_skb_set_tunnel_key", 4 }, { 22, L"bpf_perf_event_read", 2 }, { 23, L"bpf_redirect", 2 }, { 24, L"bpf_get_route_realm", 1 },
	{ 25, L"bpf_perf_event_output", 5 }, { 26, L"bpf_skb_load_bytes", 4 }, { 27, L"bpf_get_stackid", 3 }, { 28, L"bpf_csum_diff", 5 },
	{ 29, L"bpf_skb_get_tunnel_opt", 3 }, { 30, L"bpf_skb_set_tunnel_opt", 3 }, { 31, L"bpf_skb_change_proto", 3 }, { 32, L"bpf_skb_change_type", 2 },
	{ 33, L"bpf_skb_under_cgroup", 3 }, { 34, L"bpf_get_hash_recalc", 1 }, { 35, L"bpf_get_current_task", 0 }, { 36, L"bpf_probe_write_user", 3 },
	{ 37, L"bpf_current_task_under_cgroup", 2 }, { 38, L"bpf_skb_change_tail", 3 }, { 39, L"bpf_skb_pull_data", 2 }, { 40, L"bpf_csum_update", 2 },
	{ 41, L"bpf_set_hash_invalid", 1 }, { 42, L"bpf_get_numa_node_id", 0 }, { 43, L"bpf_skb_change_head", 3 }, { 44, L"bpf_xdp_adjust_head", 2 },
	{ 45, L"bpf_probe_read_str", 3 }, { 46, L"bpf_get_socket_cookie", 1 }, { 47, L"bpf_get_socket_uid", 1 }, { 48, L"bpf_set_hash", 2 },
	{ 49, L"bpf_setsockopt", 5 }, { 50, L"bpf_skb_adjust_room", 4 }, { 51, L"bpf_redirect_map", 3 }, { 52, L"bpf_sk_redirect_map", 4 },
	{ 53, L"bpf_sock_map_update", 4 }, { 54, L"bpf_xdp_adjust_meta", 2 }, { 55, L"bpf_perf_event_read_value", 4 }, { 56, L"bpf_perf_prog_read_value", 3 },
	{ 57, L"bpf_getsockopt", 5 }, { 58, L"bpf_override_return", 2 }, { 59, L"bpf_sock_ops_cb_flags_set", 2 }, { 60, L"bpf_msg_redirect_map", 4 },
	{ 65, L"bpf_xdp_adjust_tail", 2 }, { 67, L"bpf_get_stack", 4 }, { 69, L"bpf_fib_lookup", 4 }, { 80, L"bpf_get_current_cgroup_id", 0 },
	{ 93, L"bpf_spin_lock", 1 }, { 94, L"bpf_spin_unlock", 1 }, { 109, L"bpf_send_signal", 1 }, { 112, L"bpf_probe_read_user", 3 },
	{ 113, L"bpf_probe_read_kernel", 3 }, { 114, L"bpf_probe_read_user_str", 3 }, { 115, L"bpf_probe_read_kernel_str", 3 }, { 125, L"bpf_ktime_get_boot_ns", 0 },
	{ 130, L"bpf_ringbuf_output", 4 }, { 131, L"bpf_ringbuf_reserve", 3 }, { 132, L"bpf_ringbuf_submit", 2 }, { 133, L"bpf_ringbuf_discard", 2 },
	{ 134, L"bpf_ringbuf_query", 2 }, { 158, L"bpf_get_current_task_btf", 0 }, { 164, L"bpf_for_each_map_elem", 4 }, { 165, L"bpf_snprintf", 5 },
	{ 177, L"bpf_trace_vprintk", 4 }, { 181, L"bpf_loop", 4 },
};

const int32_t decompiler::ebpf_helper_count = static_cast < int32_t > ( sizeof ( ebpf_helpers ) / sizeof ( ebpf_helpers [ 0 ] ) );

const decompiler::dcpu decompiler::described_cpus [ ] = {
	{ "ebpf", ebpf_rules, ebpf_rule_count, cpus::ebpf::registers, 11, 10, 0, 1, 5, -1, 8, 0x3C0, 0x3F, ebpf_helpers, ebpf_helper_count },
};

const int32_t decompiler::described_cpu_count = static_cast < int32_t > ( sizeof ( described_cpus ) / sizeof ( described_cpus [ 0 ] ) );

const decompiler::dcpu* decompiler::described_rules_for ( const char* name ) {

	for ( int32_t i = 0; name && i < described_cpu_count; i++ ) {

		const char* a = described_cpus [ i ].cpu;
		const char* b = name;

		while ( *a && *a == *b ) {

			a++;
			b++;

		}

		if ( !*a && !*b )
			return &described_cpus [ i ];

	}

	return nullptr;

}

const decompiler::drule* decompiler::described_rule ( const dcpu& cpu, const char* mnemonic ) {

	for ( int32_t i = 0; i < cpu.count; i++ ) {

		const char* a = cpu.rules [ i ].name;
		const char* b = mnemonic;

		while ( *a && *a == *b ) {

			a++;
			b++;

		}

		if ( !*a && !*b )
			return &cpu.rules [ i ];

	}

	return nullptr;

}

int32_t decompiler::described_register ( const dcpu& cpu, const char* text, int32_t length ) {

	for ( int32_t i = 0; i < cpu.register_count; i++ ) {

		const char* name = cpu.registers [ i ];
		int32_t k = 0;

		while ( k < length && name [ k ] && name [ k ] == text [ k ] )
			k++;

		if ( k == length && !name [ k ] )
			return i;

	}

	return -1;

}

const decompiler::dhelper* decompiler::described_helper ( const dcpu& cpu, int64_t number, int32_t& id ) {

	id = -1;

	for ( int32_t i = 0; i < cpu.helper_count; i++ ) {

		if ( cpu.helpers [ i ].number == number ) {

			id = described_helper_base + static_cast < int32_t > ( number );

			return &cpu.helpers [ i ];

		}

	}

	return nullptr;

}

const wchar_t* decompiler::described_helper_name ( int32_t id ) {

	for ( int32_t c = 0; c < described_cpu_count; c++ ) {

		for ( int32_t i = 0; i < described_cpus [ c ].helper_count; i++ ) {

			if ( described_cpus [ c ].helpers [ i ].number == id - described_helper_base )
				return described_cpus [ c ].helpers [ i ].name;

		}

	}

	return L"helper";

}