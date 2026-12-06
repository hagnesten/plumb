#include "decompiler/lift/described/rules/described_rules.h"
#include "cpus/ebpf/table/table.h"
#include "cpus/loongarch/table/table.h"
#include "cpus/niosii/table/table.h"
#include "cpus/xtensa/table/table.h"
#include "cpus/msp430/table/table.h"
#include "cpus/superh/table/table.h"
#include "cpus/sparc/table/table.h"
#include "cpus/s390x/table/table.h"
#include "cpus/arc/table/table.h"
#include "cpus/v850/table/table.h"
#include "cpus/m32r/table/table.h"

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

const decompiler::drule decompiler::loongarch_rules [ ] = {
	{ "move", dop::MOVE, dform::TWO, 8 },
	{ "add.w", dop::ADD, dform::THREE, 4 }, { "add.d", dop::ADD, dform::THREE, 8 },
	{ "addi.w", dop::ADD, dform::THREE, 4 }, { "addi.d", dop::ADD, dform::THREE, 8 },
	{ "sub.w", dop::SUB, dform::THREE, 4 }, { "sub.d", dop::SUB, dform::THREE, 8 },
	{ "and", dop::AND, dform::THREE, 8 }, { "andi", dop::AND, dform::THREE, 8 },
	{ "or", dop::OR, dform::THREE, 8 }, { "ori", dop::OR, dform::THREE, 8 },
	{ "xor", dop::XOR, dform::THREE, 8 }, { "xori", dop::XOR, dform::THREE, 8 },
	{ "nor", dop::NOR, dform::THREE, 8 }, { "andn", dop::ANDN, dform::THREE, 8 }, { "orn", dop::ORN, dform::THREE, 8 },
	{ "sll.w", dop::SHL, dform::THREE, 4 }, { "sll.d", dop::SHL, dform::THREE, 8 },
	{ "slli.w", dop::SHL, dform::THREE, 4 }, { "slli.d", dop::SHL, dform::THREE, 8 },
	{ "srl.w", dop::SHR, dform::THREE, 4 }, { "srl.d", dop::SHR, dform::THREE, 8 },
	{ "srli.w", dop::SHR, dform::THREE, 4 }, { "srli.d", dop::SHR, dform::THREE, 8 },
	{ "sra.w", dop::SAR, dform::THREE, 4, dcond::ALWAYS, true }, { "sra.d", dop::SAR, dform::THREE, 8, dcond::ALWAYS, true },
	{ "srai.w", dop::SAR, dform::THREE, 4, dcond::ALWAYS, true }, { "srai.d", dop::SAR, dform::THREE, 8, dcond::ALWAYS, true },
	{ "mul.w", dop::MUL, dform::THREE, 4 }, { "mul.d", dop::MUL, dform::THREE, 8 },
	{ "div.w", dop::DIV, dform::THREE, 4, dcond::ALWAYS, true }, { "div.d", dop::DIV, dform::THREE, 8, dcond::ALWAYS, true },
	{ "div.wu", dop::DIV, dform::THREE, 4 }, { "div.du", dop::DIV, dform::THREE, 8 },
	{ "mod.w", dop::MOD, dform::THREE, 4, dcond::ALWAYS, true }, { "mod.d", dop::MOD, dform::THREE, 8, dcond::ALWAYS, true },
	{ "mod.wu", dop::MOD, dform::THREE, 4 }, { "mod.du", dop::MOD, dform::THREE, 8 },
	{ "slt", dop::SET, dform::THREE, 8, dcond::LT, true }, { "slti", dop::SET, dform::THREE, 8, dcond::LT, true },
	{ "sltu", dop::SET, dform::THREE, 8, dcond::LT }, { "sltui", dop::SET, dform::THREE, 8, dcond::LT },
	{ "ext.w.b", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, true }, { "ext.w.h", dop::MOVE, dform::TWO, 2, dcond::ALWAYS, true },
	{ "bstrpick.w", dop::EXTRACT, dform::THREE, 4 }, { "bstrpick.d", dop::EXTRACT, dform::THREE, 8 },
	{ "lu12i.w", dop::HIGH, dform::TWO, 12 },
	{ "revb.d", dop::SWAP, dform::TWO, 8 }, { "revb.2w", dop::SWAP, dform::TWO, 4 },
	{ "ld.b", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true }, { "ld.h", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true },
	{ "ld.w", dop::LOAD, dform::MEMORY_LOAD, 4, dcond::ALWAYS, true }, { "ld.d", dop::LOAD, dform::MEMORY_LOAD, 8 },
	{ "ld.bu", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "ld.hu", dop::LOAD, dform::MEMORY_LOAD, 2 }, { "ld.wu", dop::LOAD, dform::MEMORY_LOAD, 4 },
	{ "ldptr.w", dop::LOAD, dform::MEMORY_LOAD, 4, dcond::ALWAYS, true }, { "ldptr.d", dop::LOAD, dform::MEMORY_LOAD, 8 },
	{ "ldx.b", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true }, { "ldx.h", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true },
	{ "ldx.w", dop::LOAD, dform::MEMORY_LOAD, 4, dcond::ALWAYS, true }, { "ldx.d", dop::LOAD, dform::MEMORY_LOAD, 8 },
	{ "ldx.bu", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "ldx.hu", dop::LOAD, dform::MEMORY_LOAD, 2 }, { "ldx.wu", dop::LOAD, dform::MEMORY_LOAD, 4 },
	{ "st.b", dop::STORE, dform::MEMORY_STORE, 1 }, { "st.h", dop::STORE, dform::MEMORY_STORE, 2 },
	{ "st.w", dop::STORE, dform::MEMORY_STORE, 4 }, { "st.d", dop::STORE, dform::MEMORY_STORE, 8 },
	{ "stptr.w", dop::STORE, dform::MEMORY_STORE, 4 }, { "stptr.d", dop::STORE, dform::MEMORY_STORE, 8 },
	{ "stx.b", dop::STORE, dform::MEMORY_STORE, 1 }, { "stx.h", dop::STORE, dform::MEMORY_STORE, 2 },
	{ "stx.w", dop::STORE, dform::MEMORY_STORE, 4 }, { "stx.d", dop::STORE, dform::MEMORY_STORE, 8 },
	{ "beq", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::EQ }, { "bne", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::NE },
	{ "blt", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::LT, true }, { "bge", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::GE, true },
	{ "bltu", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::LT }, { "bgeu", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::GE },
	{ "beqz", dop::BRANCH, dform::ZERO_BRANCH, 8, dcond::EQ }, { "bnez", dop::BRANCH, dform::ZERO_BRANCH, 8, dcond::NE },
	{ "b", dop::JUMP, dform::TARGET, 8 }, { "jr", dop::JUMP, dform::TARGET, 8 },
	{ "bl", dop::CALL, dform::TARGET, 8 }, { "jirl", dop::CALL, dform::TARGET, 8 },
	{ "ret", dop::RETURN, dform::NONE, 8 }, { "nop", dop::NOP, dform::NONE, 8 },
	{ "dbar", dop::NOP, dform::NONE, 8 }, { "ibar", dop::NOP, dform::NONE, 8 },
};

const int32_t decompiler::loongarch_rule_count = static_cast < int32_t > ( sizeof ( loongarch_rules ) / sizeof ( loongarch_rules [ 0 ] ) );

const decompiler::drule decompiler::nios2_rules [ ] = {
	{ "mov", dop::MOVE, dform::TWO, 4 }, { "movi", dop::MOVE, dform::TWO, 4 }, { "movui", dop::MOVE, dform::TWO, 4 },
	{ "movhi", dop::HIGH, dform::TWO, 16 },
	{ "add", dop::ADD, dform::THREE, 4 }, { "addi", dop::ADD, dform::THREE, 4 },
	{ "sub", dop::SUB, dform::THREE, 4 },
	{ "mul", dop::MUL, dform::THREE, 4 }, { "muli", dop::MUL, dform::THREE, 4 },
	{ "div", dop::DIV, dform::THREE, 4, dcond::ALWAYS, true }, { "divu", dop::DIV, dform::THREE, 4 },
	{ "and", dop::AND, dform::THREE, 4 }, { "andi", dop::AND, dform::THREE, 4 },
	{ "or", dop::OR, dform::THREE, 4 }, { "ori", dop::OR, dform::THREE, 4 },
	{ "xor", dop::XOR, dform::THREE, 4 }, { "xori", dop::XOR, dform::THREE, 4 },
	{ "nor", dop::NOR, dform::THREE, 4 },
	{ "sll", dop::SHL, dform::THREE, 4 }, { "slli", dop::SHL, dform::THREE, 4 },
	{ "srl", dop::SHR, dform::THREE, 4 }, { "srli", dop::SHR, dform::THREE, 4 },
	{ "sra", dop::SAR, dform::THREE, 4, dcond::ALWAYS, true }, { "srai", dop::SAR, dform::THREE, 4, dcond::ALWAYS, true },
	{ "cmplt", dop::SET, dform::THREE, 4, dcond::LT, true }, { "cmplti", dop::SET, dform::THREE, 4, dcond::LT, true },
	{ "cmpltu", dop::SET, dform::THREE, 4, dcond::LT }, { "cmpltui", dop::SET, dform::THREE, 4, dcond::LT },
	{ "cmpge", dop::SET, dform::THREE, 4, dcond::GE, true }, { "cmpgei", dop::SET, dform::THREE, 4, dcond::GE, true },
	{ "cmpgeu", dop::SET, dform::THREE, 4, dcond::GE }, { "cmpgeui", dop::SET, dform::THREE, 4, dcond::GE },
	{ "cmpeq", dop::SET, dform::THREE, 4, dcond::EQ }, { "cmpeqi", dop::SET, dform::THREE, 4, dcond::EQ },
	{ "cmpne", dop::SET, dform::THREE, 4, dcond::NE }, { "cmpnei", dop::SET, dform::THREE, 4, dcond::NE },
	{ "ldb", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true }, { "ldbu", dop::LOAD, dform::MEMORY_LOAD, 1 },
	{ "ldh", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true }, { "ldhu", dop::LOAD, dform::MEMORY_LOAD, 2 },
	{ "ldw", dop::LOAD, dform::MEMORY_LOAD, 4 },
	{ "ldbio", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true }, { "ldbuio", dop::LOAD, dform::MEMORY_LOAD, 1 },
	{ "ldhio", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true }, { "ldhuio", dop::LOAD, dform::MEMORY_LOAD, 2 },
	{ "ldwio", dop::LOAD, dform::MEMORY_LOAD, 4 },
	{ "stb", dop::STORE, dform::MEMORY_STORE, 1 }, { "sth", dop::STORE, dform::MEMORY_STORE, 2 }, { "stw", dop::STORE, dform::MEMORY_STORE, 4 },
	{ "stbio", dop::STORE, dform::MEMORY_STORE, 1 }, { "sthio", dop::STORE, dform::MEMORY_STORE, 2 }, { "stwio", dop::STORE, dform::MEMORY_STORE, 4 },
	{ "beq", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::EQ }, { "bne", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NE },
	{ "blt", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT, true }, { "bge", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE, true },
	{ "bltu", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT }, { "bgeu", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE },
	{ "br", dop::JUMP, dform::TARGET, 4 }, { "jmp", dop::JUMP, dform::TARGET, 4 },
	{ "call", dop::CALL, dform::TARGET, 4 }, { "callr", dop::CALL, dform::TARGET, 4 },
	{ "ret", dop::RETURN, dform::NONE, 4 }, { "nop", dop::NOP, dform::NONE, 4 },
};

const int32_t decompiler::nios2_rule_count = static_cast < int32_t > ( sizeof ( nios2_rules ) / sizeof ( nios2_rules [ 0 ] ) );

const decompiler::drule decompiler::xtensa_rules [ ] = {
	{ "mov", dop::MOVE, dform::TWO, 4 }, { "mov.n", dop::MOVE, dform::TWO, 4 },
	{ "movi", dop::MOVE, dform::TWO, 4 }, { "movi.n", dop::MOVE, dform::TWO, 4 },
	{ "add", dop::ADD, dform::THREE, 4 }, { "add.n", dop::ADD, dform::THREE, 4 },
	{ "addi", dop::ADD, dform::THREE, 4 }, { "addi.n", dop::ADD, dform::THREE, 4 }, { "addmi", dop::ADD, dform::THREE, 4 },
	{ "addx2", dop::ADDX, dform::THREE, 1 }, { "addx4", dop::ADDX, dform::THREE, 2 }, { "addx8", dop::ADDX, dform::THREE, 3 },
	{ "subx2", dop::ADDX, dform::THREE, 1, dcond::ALWAYS, true }, { "subx4", dop::ADDX, dform::THREE, 2, dcond::ALWAYS, true },
	{ "subx8", dop::ADDX, dform::THREE, 3, dcond::ALWAYS, true },
	{ "sub", dop::SUB, dform::THREE, 4 },
	{ "and", dop::AND, dform::THREE, 4 }, { "or", dop::OR, dform::THREE, 4 }, { "xor", dop::XOR, dform::THREE, 4 },
	{ "neg", dop::NEG, dform::TWO, 4 }, { "abs", dop::ABS, dform::TWO, 4 },
	{ "slli", dop::SHL, dform::THREE, 4 }, { "srli", dop::SHR, dform::THREE, 4 },
	{ "srai", dop::SAR, dform::THREE, 4, dcond::ALWAYS, true },
	{ "extui", dop::FIELD, dform::THREE, 4 }, { "sext", dop::SEXT, dform::THREE, 4 },
	{ "mull", dop::MUL, dform::THREE, 4 },
	{ "quos", dop::DIV, dform::THREE, 4, dcond::ALWAYS, true }, { "quou", dop::DIV, dform::THREE, 4 },
	{ "rems", dop::MOD, dform::THREE, 4, dcond::ALWAYS, true }, { "remu", dop::MOD, dform::THREE, 4 },
	{ "l8ui", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "l16ui", dop::LOAD, dform::MEMORY_LOAD, 2 },
	{ "l16si", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true },
	{ "l32i", dop::LOAD, dform::MEMORY_LOAD, 4 }, { "l32i.n", dop::LOAD, dform::MEMORY_LOAD, 4 },
	{ "l32r", dop::LOAD, dform::MEMORY_LOAD, 4 },
	{ "s8i", dop::STORE, dform::MEMORY_STORE, 1 }, { "s16i", dop::STORE, dform::MEMORY_STORE, 2 },
	{ "s32i", dop::STORE, dform::MEMORY_STORE, 4 }, { "s32i.n", dop::STORE, dform::MEMORY_STORE, 4 },
	{ "beq", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::EQ }, { "bne", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NE },
	{ "blt", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT, true }, { "bge", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE, true },
	{ "bltu", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT }, { "bgeu", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE },
	{ "beqi", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::EQ }, { "bnei", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NE },
	{ "blti", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT, true }, { "bgei", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE, true },
	{ "bltui", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT }, { "bgeui", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE },
	{ "bany", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::TEST }, { "bnone", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NOTEST },
	{ "beqz", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::EQ }, { "bnez", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::NE },
	{ "beqz.n", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::EQ }, { "bnez.n", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::NE },
	{ "bltz", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::LT, true }, { "bgez", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::GE, true },
	{ "j", dop::JUMP, dform::TARGET, 4 }, { "jx", dop::JUMP, dform::TARGET, 4 },
	{ "call0", dop::CALL, dform::TARGET, 4 }, { "call4", dop::CALL, dform::TARGET, 4 },
	{ "call8", dop::CALL, dform::TARGET, 4 }, { "call12", dop::CALL, dform::TARGET, 4 },
	{ "callx0", dop::CALL, dform::TARGET, 4 }, { "callx4", dop::CALL, dform::TARGET, 4 },
	{ "callx8", dop::CALL, dform::TARGET, 4 }, { "callx12", dop::CALL, dform::TARGET, 4 },
	{ "entry", dop::SUB, dform::TWO, 4 },
	{ "ret", dop::RETURN, dform::NONE, 4 }, { "ret.n", dop::RETURN, dform::NONE, 4 },
	{ "retw", dop::RETURN, dform::NONE, 4 }, { "retw.n", dop::RETURN, dform::NONE, 4 },
	{ "nop", dop::NOP, dform::NONE, 4 }, { "nop.n", dop::NOP, dform::NONE, 4 }, { "memw", dop::NOP, dform::NONE, 4 },
};

const int32_t decompiler::xtensa_rule_count = static_cast < int32_t > ( sizeof ( xtensa_rules ) / sizeof ( xtensa_rules [ 0 ] ) );

const decompiler::drule decompiler::msp430_rules [ ] = {
	{ "mov", dop::MOVE, dform::TWO, 2 }, { "mov.b", dop::MOVE, dform::TWO, 1 }, { "mov.w", dop::MOVE, dform::TWO, 2 },
	{ "add", dop::ADD, dform::TWO, 2 }, { "add.b", dop::ADD, dform::TWO, 1 },
	{ "sub", dop::SUB, dform::TWO, 2 }, { "sub.b", dop::SUB, dform::TWO, 1 },
	{ "and", dop::AND, dform::TWO, 2 }, { "and.b", dop::AND, dform::TWO, 1 },
	{ "bis", dop::OR, dform::TWO, 2 }, { "bis.b", dop::OR, dform::TWO, 1 },
	{ "bic", dop::ANDN, dform::TWO, 2 }, { "bic.b", dop::ANDN, dform::TWO, 1 },
	{ "xor", dop::XOR, dform::TWO, 2 }, { "xor.b", dop::XOR, dform::TWO, 1 },
	{ "cmp", dop::CMP, dform::TWO, 2 }, { "cmp.b", dop::CMP, dform::TWO, 1 },
	{ "bit", dop::TEST, dform::TWO, 2 }, { "bit.b", dop::TEST, dform::TWO, 1 },
	{ "rra", dop::SAR, dform::UNARY, 2, dcond::ALWAYS, true }, { "rra.b", dop::SAR, dform::UNARY, 1, dcond::ALWAYS, true },
	{ "swpb", dop::SWAP, dform::UNARY, 2 }, { "sxt", dop::MOVE, dform::UNARY, 1, dcond::ALWAYS, true },
	{ "push", dop::PUSH, dform::UNARY, 2 }, { "push.b", dop::PUSH, dform::UNARY, 1 }, { "pop", dop::POP, dform::UNARY, 2 },
	{ "jeq", dop::BRANCH, dform::FLAG_BRANCH, 2, dcond::EQ }, { "jz", dop::BRANCH, dform::FLAG_BRANCH, 2, dcond::EQ },
	{ "jne", dop::BRANCH, dform::FLAG_BRANCH, 2, dcond::NE }, { "jnz", dop::BRANCH, dform::FLAG_BRANCH, 2, dcond::NE },
	{ "jc", dop::BRANCH, dform::FLAG_BRANCH, 2, dcond::GE }, { "jhs", dop::BRANCH, dform::FLAG_BRANCH, 2, dcond::GE },
	{ "jnc", dop::BRANCH, dform::FLAG_BRANCH, 2, dcond::LT }, { "jlo", dop::BRANCH, dform::FLAG_BRANCH, 2, dcond::LT },
	{ "jge", dop::BRANCH, dform::FLAG_BRANCH, 2, dcond::GE, true }, { "jl", dop::BRANCH, dform::FLAG_BRANCH, 2, dcond::LT, true },
	{ "jn", dop::BRANCH, dform::FLAG_BRANCH, 2, dcond::MINUS },
	{ "jmp", dop::JUMP, dform::TARGET, 2 }, { "br", dop::JUMP, dform::TARGET, 2 },
	{ "call", dop::CALL, dform::TARGET, 2 },
	{ "ret", dop::RETURN, dform::NONE, 2 }, { "reti", dop::RETURN, dform::NONE, 2 },
	{ "nop", dop::NOP, dform::NONE, 2 },
};

const int32_t decompiler::msp430_rule_count = static_cast < int32_t > ( sizeof ( msp430_rules ) / sizeof ( msp430_rules [ 0 ] ) );

const decompiler::drule decompiler::superh_rules [ ] = {
	{ "mov", dop::MOVE, dform::TWO, 4 }, { "mov.l", dop::MOVE, dform::TWO, 4 },
	{ "mov.w", dop::MOVE, dform::TWO, 2, dcond::ALWAYS, true }, { "mov.b", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, true },
	{ "add", dop::ADD, dform::TWO, 4 }, { "sub", dop::SUB, dform::TWO, 4 },
	{ "and", dop::AND, dform::TWO, 4 }, { "or", dop::OR, dform::TWO, 4 }, { "xor", dop::XOR, dform::TWO, 4 },
	{ "not", dop::NOT, dform::TWO, 4 }, { "neg", dop::NEG, dform::TWO, 4 },
	{ "extu.b", dop::MOVE, dform::TWO, 1 }, { "extu.w", dop::MOVE, dform::TWO, 2 },
	{ "exts.b", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, true }, { "exts.w", dop::MOVE, dform::TWO, 2, dcond::ALWAYS, true },
	{ "shll", dop::SHL, dform::UNARY, 4 }, { "shal", dop::SHL, dform::UNARY, 4 },
	{ "shll2", dop::SHL, dform::UNARY, 4, dcond::ALWAYS, false, false, 2 }, { "shll8", dop::SHL, dform::UNARY, 4, dcond::ALWAYS, false, false, 8 },
	{ "shll16", dop::SHL, dform::UNARY, 4, dcond::ALWAYS, false, false, 16 },
	{ "shlr", dop::SHR, dform::UNARY, 4 }, { "shar", dop::SAR, dform::UNARY, 4, dcond::ALWAYS, true },
	{ "shlr2", dop::SHR, dform::UNARY, 4, dcond::ALWAYS, false, false, 2 }, { "shlr8", dop::SHR, dform::UNARY, 4, dcond::ALWAYS, false, false, 8 },
	{ "shlr16", dop::SHR, dform::UNARY, 4, dcond::ALWAYS, false, false, 16 },
	{ "cmp/eq", dop::CMP, dform::TWO, 4, dcond::EQ }, { "cmp/hs", dop::CMP, dform::TWO, 4, dcond::GE },
	{ "cmp/ge", dop::CMP, dform::TWO, 4, dcond::GE, true }, { "cmp/hi", dop::CMP, dform::TWO, 4, dcond::GT },
	{ "cmp/gt", dop::CMP, dform::TWO, 4, dcond::GT, true },
	{ "cmp/pz", dop::CMP, dform::UNARY, 4, dcond::GE, true }, { "cmp/pl", dop::CMP, dform::UNARY, 4, dcond::GT, true },
	{ "tst", dop::TEST, dform::TWO, 4, dcond::EQ },
	{ "dt", dop::DT, dform::UNARY, 4 }, { "movt", dop::MOVT, dform::UNARY, 4 },
	{ "bt", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::FLAG }, { "bt/s", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::FLAG },
	{ "bf", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::NOFLAG }, { "bf/s", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::NOFLAG },
	{ "bra", dop::JUMP, dform::TARGET, 4 }, { "braf", dop::JUMP, dform::TARGET, 4 }, { "jmp", dop::JUMP, dform::TARGET, 4 },
	{ "bsr", dop::CALL, dform::TARGET, 4 }, { "bsrf", dop::CALL, dform::TARGET, 4 }, { "jsr", dop::CALL, dform::TARGET, 4 },
	{ "rts", dop::RETURN, dform::NONE, 4 }, { "nop", dop::NOP, dform::NONE, 4 },
	{ "sts.l", dop::NOP, dform::TWO, 4 }, { "lds.l", dop::NOP, dform::TWO, 4 },
};

const int32_t decompiler::superh_rule_count = static_cast < int32_t > ( sizeof ( superh_rules ) / sizeof ( superh_rules [ 0 ] ) );

const decompiler::drule decompiler::sparc_rules [ ] = {
	{ "mov", dop::MOVE, dform::TWO, 4 }, { "clr", dop::CLEAR, dform::UNARY, 4 }, { "sethi", dop::MOVE, dform::TWO, 4 },
	{ "add", dop::ADD, dform::THREE, 4 }, { "sub", dop::SUB, dform::THREE, 4 },
	{ "and", dop::AND, dform::THREE, 4 }, { "or", dop::OR, dform::THREE, 4 }, { "xor", dop::XOR, dform::THREE, 4 },
	{ "andn", dop::ANDN, dform::THREE, 4 }, { "orn", dop::ORN, dform::THREE, 4 },
	{ "umul", dop::MUL, dform::THREE, 4 }, { "smul", dop::MUL, dform::THREE, 4 },
	{ "udiv", dop::DIV, dform::THREE, 4 }, { "sdiv", dop::DIV, dform::THREE, 4, dcond::ALWAYS, true },
	{ "addcc", dop::ADD, dform::THREE, 4, dcond::ALWAYS, false, false, 0, true }, { "subcc", dop::SUB, dform::THREE, 4, dcond::ALWAYS, false, false, 0, true },
	{ "andcc", dop::AND, dform::THREE, 4, dcond::ALWAYS, false, false, 0, true }, { "orcc", dop::OR, dform::THREE, 4, dcond::ALWAYS, false, false, 0, true },
	{ "xorcc", dop::XOR, dform::THREE, 4, dcond::ALWAYS, false, false, 0, true },
	{ "sll", dop::SHL, dform::THREE, 4 }, { "srl", dop::SHR, dform::THREE, 4 }, { "sra", dop::SAR, dform::THREE, 4, dcond::ALWAYS, true },
	{ "cmp", dop::CMP, dform::PAIR, 4 }, { "tst", dop::CMP, dform::UNARY, 4 },
	{ "ld", dop::LOAD, dform::MEMORY_LOAD, 4 }, { "ldsw", dop::LOAD, dform::MEMORY_LOAD, 4 },
	{ "ldub", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "ldsb", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true },
	{ "lduh", dop::LOAD, dform::MEMORY_LOAD, 2 }, { "ldsh", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true },
	{ "st", dop::STORE, dform::MEMORY_STORE, 4 }, { "stb", dop::STORE, dform::MEMORY_STORE, 1 }, { "sth", dop::STORE, dform::MEMORY_STORE, 2 },
	{ "be", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::EQ }, { "bne", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::NE },
	{ "bg", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GT, true }, { "ble", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LE, true },
	{ "bge", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GE, true }, { "bl", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LT, true },
	{ "bgu", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GT }, { "bleu", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LE },
	{ "bcc", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GE }, { "bcs", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LT },
	{ "bneg", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::MINUS }, { "bpos", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::PLUS },
	{ "ba", dop::JUMP, dform::TARGET, 4 }, { "jmp", dop::JUMP, dform::TARGET, 4 },
	{ "call", dop::CALL, dform::TARGET, 4 },
	{ "ret", dop::RETURN, dform::NONE, 4 }, { "retl", dop::RETURN, dform::NONE, 4 },
	{ "save", dop::SAVE, dform::THREE, 4 }, { "restore", dop::RESTORE, dform::THREE, 4 },
	{ "nop", dop::NOP, dform::NONE, 4 },
};

const int32_t decompiler::sparc_rule_count = static_cast < int32_t > ( sizeof ( sparc_rules ) / sizeof ( sparc_rules [ 0 ] ) );

const decompiler::drule decompiler::sparcv9_rules [ ] = {
	{ "mov", dop::MOVE, dform::TWO, 8 }, { "clr", dop::CLEAR, dform::UNARY, 8 }, { "sethi", dop::MOVE, dform::TWO, 8 },
	{ "add", dop::ADD, dform::THREE, 8 }, { "sub", dop::SUB, dform::THREE, 8 },
	{ "and", dop::AND, dform::THREE, 8 }, { "or", dop::OR, dform::THREE, 8 }, { "xor", dop::XOR, dform::THREE, 8 },
	{ "andn", dop::ANDN, dform::THREE, 8 }, { "orn", dop::ORN, dform::THREE, 8 },
	{ "mulx", dop::MUL, dform::THREE, 8 }, { "umul", dop::MUL, dform::THREE, 4 }, { "smul", dop::MUL, dform::THREE, 4 },
	{ "sdivx", dop::DIV, dform::THREE, 8, dcond::ALWAYS, true }, { "udivx", dop::DIV, dform::THREE, 8 },
	{ "udiv", dop::DIV, dform::THREE, 4 }, { "sdiv", dop::DIV, dform::THREE, 4, dcond::ALWAYS, true },
	{ "addcc", dop::ADD, dform::THREE, 8, dcond::ALWAYS, false, false, 0, true }, { "subcc", dop::SUB, dform::THREE, 8, dcond::ALWAYS, false, false, 0, true },
	{ "andcc", dop::AND, dform::THREE, 8, dcond::ALWAYS, false, false, 0, true }, { "orcc", dop::OR, dform::THREE, 8, dcond::ALWAYS, false, false, 0, true },
	{ "xorcc", dop::XOR, dform::THREE, 8, dcond::ALWAYS, false, false, 0, true },
	{ "sll", dop::SHL, dform::THREE, 4 }, { "srl", dop::SHR, dform::THREE, 4 }, { "sra", dop::SAR, dform::THREE, 4, dcond::ALWAYS, true },
	{ "sllx", dop::SHL, dform::THREE, 8 }, { "srlx", dop::SHR, dform::THREE, 8 }, { "srax", dop::SAR, dform::THREE, 8, dcond::ALWAYS, true },
	{ "cmp", dop::CMP, dform::PAIR, 8 }, { "tst", dop::CMP, dform::UNARY, 8 },
	{ "ldx", dop::LOAD, dform::MEMORY_LOAD, 8 }, { "ld", dop::LOAD, dform::MEMORY_LOAD, 4 }, { "lduw", dop::LOAD, dform::MEMORY_LOAD, 4 },
	{ "ldsw", dop::LOAD, dform::MEMORY_LOAD, 4, dcond::ALWAYS, true },
	{ "ldub", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "ldsb", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true },
	{ "lduh", dop::LOAD, dform::MEMORY_LOAD, 2 }, { "ldsh", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true },
	{ "stx", dop::STORE, dform::MEMORY_STORE, 8 }, { "st", dop::STORE, dform::MEMORY_STORE, 4 }, { "stw", dop::STORE, dform::MEMORY_STORE, 4 },
	{ "stb", dop::STORE, dform::MEMORY_STORE, 1 }, { "sth", dop::STORE, dform::MEMORY_STORE, 2 },
	{ "be", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::EQ }, { "bne", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::NE },
	{ "bg", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::GT, true }, { "ble", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::LE, true },
	{ "bge", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::GE, true }, { "bl", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::LT, true },
	{ "bgu", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::GT }, { "bleu", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::LE },
	{ "bcc", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::GE }, { "bcs", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::LT },
	{ "bneg", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::MINUS }, { "bpos", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::PLUS },
	{ "brz", dop::BRANCH, dform::ZERO_BRANCH, 8, dcond::EQ }, { "brnz", dop::BRANCH, dform::ZERO_BRANCH, 8, dcond::NE },
	{ "brlz", dop::BRANCH, dform::ZERO_BRANCH, 8, dcond::LT, true }, { "brlez", dop::BRANCH, dform::ZERO_BRANCH, 8, dcond::LE, true },
	{ "brgz", dop::BRANCH, dform::ZERO_BRANCH, 8, dcond::GT, true }, { "brgez", dop::BRANCH, dform::ZERO_BRANCH, 8, dcond::GE, true },
	{ "ba", dop::JUMP, dform::TARGET, 8 }, { "jmp", dop::JUMP, dform::TARGET, 8 },
	{ "call", dop::CALL, dform::TARGET, 8 },
	{ "ret", dop::RETURN, dform::NONE, 8 }, { "retl", dop::RETURN, dform::NONE, 8 }, { "return", dop::RETURN, dform::NONE, 8 },
	{ "save", dop::SAVE, dform::THREE, 8 }, { "restore", dop::RESTORE, dform::THREE, 8 },
	{ "nop", dop::NOP, dform::NONE, 8 },
};

const int32_t decompiler::sparcv9_rule_count = static_cast < int32_t > ( sizeof ( sparcv9_rules ) / sizeof ( sparcv9_rules [ 0 ] ) );

const char* const decompiler::m68k_registers [ 16 ] = { "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "a0", "a1", "a2", "a3", "a4", "a5", "a6", "sp" };

const decompiler::drule decompiler::m68k_rules [ ] = {
	{ "move.l", dop::MOVE, dform::TWO, 4, dcond::ALWAYS, false, false, 0, true }, { "move.w", dop::MOVE, dform::TWO, 2, dcond::ALWAYS, false, false, 0, true },
	{ "move.b", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, true }, { "moveq.l", dop::MOVE, dform::TWO, 4, dcond::ALWAYS, false, false, 0, true },
	{ "movea.l", dop::MOVE, dform::TWO, 4 }, { "movea.w", dop::MOVE, dform::TWO, 2, dcond::ALWAYS, true },
	{ "add.l", dop::ADD, dform::TWO, 4 }, { "add.w", dop::ADD, dform::TWO, 2 }, { "add.b", dop::ADD, dform::TWO, 1 },
	{ "adda.l", dop::ADD, dform::TWO, 4 }, { "addq.l", dop::ADD, dform::TWO, 4 }, { "addq.w", dop::ADD, dform::TWO, 2 }, { "addi.l", dop::ADD, dform::TWO, 4 },
	{ "sub.l", dop::SUB, dform::TWO, 4 }, { "sub.w", dop::SUB, dform::TWO, 2 }, { "sub.b", dop::SUB, dform::TWO, 1 },
	{ "suba.l", dop::SUB, dform::TWO, 4 }, { "subq.l", dop::SUB, dform::TWO, 4 }, { "subq.w", dop::SUB, dform::TWO, 2 }, { "subi.l", dop::SUB, dform::TWO, 4 },
	{ "and.l", dop::AND, dform::TWO, 4 }, { "andi.l", dop::AND, dform::TWO, 4 }, { "and.b", dop::AND, dform::TWO, 1 },
	{ "or.l", dop::OR, dform::TWO, 4 }, { "ori.l", dop::OR, dform::TWO, 4 }, { "or.b", dop::OR, dform::TWO, 1 },
	{ "eor.l", dop::XOR, dform::TWO, 4 }, { "eori.l", dop::XOR, dform::TWO, 4 },
	{ "lsl.l", dop::SHL, dform::TWO, 4 }, { "asl.l", dop::SHL, dform::TWO, 4 },
	{ "lsr.l", dop::SHR, dform::TWO, 4 }, { "asr.l", dop::SAR, dform::TWO, 4, dcond::ALWAYS, true },
	{ "muls.l", dop::MUL, dform::TWO, 4 }, { "mulu.l", dop::MUL, dform::TWO, 4 },
	{ "divs.l", dop::DIV, dform::TWO, 4, dcond::ALWAYS, true }, { "divu.l", dop::DIV, dform::TWO, 4 },
	{ "neg.l", dop::NEG, dform::UNARY, 4 }, { "not.l", dop::NOT, dform::UNARY, 4 },
	{ "clr.l", dop::CLEAR, dform::UNARY, 4 }, { "clr.w", dop::CLEAR, dform::UNARY, 2 }, { "clr.b", dop::CLEAR, dform::UNARY, 1 },
	{ "ext.w", dop::MOVE, dform::UNARY, 1, dcond::ALWAYS, true }, { "ext.l", dop::MOVE, dform::UNARY, 2, dcond::ALWAYS, true },
	{ "extb.l", dop::MOVE, dform::UNARY, 1, dcond::ALWAYS, true },
	{ "cmp.l", dop::CMP, dform::TWO, 4 }, { "cmp.w", dop::CMP, dform::TWO, 2 }, { "cmp.b", dop::CMP, dform::TWO, 1 },
	{ "cmpa.l", dop::CMP, dform::TWO, 4 }, { "cmpi.l", dop::CMP, dform::TWO, 4 }, { "cmpi.w", dop::CMP, dform::TWO, 2 }, { "cmpi.b", dop::CMP, dform::TWO, 1 },
	{ "tst.l", dop::CMP, dform::UNARY, 4 }, { "tst.w", dop::CMP, dform::UNARY, 2 }, { "tst.b", dop::CMP, dform::UNARY, 1 },
	{ "lea.l", dop::LEA, dform::TWO, 4 }, { "pea.l", dop::PEA, dform::UNARY, 4 },
	{ "link.w", dop::LINK, dform::PAIR, 4 }, { "link.l", dop::LINK, dform::PAIR, 4 }, { "unlk", dop::UNLK, dform::UNARY, 4 },
	{ "movem.l", dop::MOVEM, dform::PAIR, 4 },
	{ "beq", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::EQ }, { "bne", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::NE },
	{ "bgt", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GT, true }, { "bge", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GE, true },
	{ "blt", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LT, true }, { "ble", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LE, true },
	{ "bhi", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GT }, { "bls", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LE },
	{ "bcc", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GE }, { "bcs", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LT },
	{ "bmi", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::MINUS }, { "bpl", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::PLUS },
	{ "bra", dop::JUMP, dform::TARGET, 4 }, { "jmp", dop::JUMP, dform::TARGET, 4 },
	{ "bsr", dop::CALL, dform::TARGET, 4 }, { "jsr", dop::CALL, dform::TARGET, 4 },
	{ "rts", dop::RETURN, dform::NONE, 4 }, { "nop", dop::NOP, dform::NONE, 4 },
};

const int32_t decompiler::m68k_rule_count = static_cast < int32_t > ( sizeof ( m68k_rules ) / sizeof ( m68k_rules [ 0 ] ) );

const decompiler::drule decompiler::s390x_rules [ ] = {
	{ "lgr", dop::MOVE, dform::TWO, 8 }, { "lr", dop::MOVE, dform::TWO, 4, dcond::ALWAYS, true },
	{ "lghi", dop::MOVE, dform::TWO, 8 }, { "lhi", dop::MOVE, dform::TWO, 4, dcond::ALWAYS, true }, { "lgfi", dop::MOVE, dform::TWO, 8 },
	{ "llilf", dop::MOVE, dform::TWO, 8 }, { "larl", dop::MOVE, dform::TWO, 8 },
	{ "lgfr", dop::MOVE, dform::TWO, 4, dcond::ALWAYS, true }, { "llgfr", dop::MOVE, dform::TWO, 4 },
	{ "lgbr", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, true }, { "llgcr", dop::MOVE, dform::TWO, 1 },
	{ "lghr", dop::MOVE, dform::TWO, 2, dcond::ALWAYS, true }, { "llghr", dop::MOVE, dform::TWO, 2 },
	{ "lbr", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, true }, { "llcr", dop::MOVE, dform::TWO, 1 },
	{ "lhr", dop::MOVE, dform::TWO, 2, dcond::ALWAYS, true }, { "llhr", dop::MOVE, dform::TWO, 2 },
	{ "ltgr", dop::MOVE, dform::TWO, 8, dcond::ALWAYS, false, false, 0, true }, { "ltr", dop::MOVE, dform::TWO, 4, dcond::ALWAYS, true, false, 0, true },
	{ "la", dop::LEA, dform::TWO, 8 }, { "lay", dop::LEA, dform::TWO, 8 },
	{ "agr", dop::ADD, dform::TWO, 8 }, { "ar", dop::ADD, dform::TWO, 4 },
	{ "aghi", dop::ADD, dform::TWO, 8 }, { "ahi", dop::ADD, dform::TWO, 4 }, { "agfi", dop::ADD, dform::TWO, 8 }, { "afi", dop::ADD, dform::TWO, 4 },
	{ "agrk", dop::ADD, dform::THREE, 8 }, { "ark", dop::ADD, dform::THREE, 4 }, { "aghik", dop::ADD, dform::THREE, 8 }, { "ahik", dop::ADD, dform::THREE, 4 },
	{ "sgr", dop::SUB, dform::TWO, 8 }, { "sr", dop::SUB, dform::TWO, 4 }, { "sgrk", dop::SUB, dform::THREE, 8 }, { "srk", dop::SUB, dform::THREE, 4 },
	{ "ngr", dop::AND, dform::TWO, 8 }, { "nr", dop::AND, dform::TWO, 4 }, { "ngrk", dop::AND, dform::THREE, 8 }, { "nrk", dop::AND, dform::THREE, 4 },
	{ "ogr", dop::OR, dform::TWO, 8 }, { "or", dop::OR, dform::TWO, 4 }, { "ogrk", dop::OR, dform::THREE, 8 }, { "ork", dop::OR, dform::THREE, 4 },
	{ "xgr", dop::XOR, dform::TWO, 8 }, { "xr", dop::XOR, dform::TWO, 4 }, { "xgrk", dop::XOR, dform::THREE, 8 }, { "xrk", dop::XOR, dform::THREE, 4 },
	{ "msgr", dop::MUL, dform::TWO, 8 }, { "msr", dop::MUL, dform::TWO, 4 }, { "msgfi", dop::MUL, dform::TWO, 8 },
	{ "lcgr", dop::NEG, dform::TWO, 8 }, { "lcr", dop::NEG, dform::TWO, 4 }, { "lpgr", dop::ABS, dform::TWO, 8 },
	{ "sllg", dop::SHL, dform::THREE, 8 }, { "srlg", dop::SHR, dform::THREE, 8 }, { "srag", dop::SAR, dform::THREE, 8, dcond::ALWAYS, true },
	{ "sll", dop::SHL, dform::TWO, 4 }, { "srl", dop::SHR, dform::TWO, 4 }, { "sra", dop::SAR, dform::TWO, 4, dcond::ALWAYS, true },
	{ "lg", dop::LOAD, dform::MEMORY_LOAD, 8 }, { "l", dop::LOAD, dform::MEMORY_LOAD, 4, dcond::ALWAYS, true }, { "ly", dop::LOAD, dform::MEMORY_LOAD, 4, dcond::ALWAYS, true },
	{ "lgf", dop::LOAD, dform::MEMORY_LOAD, 4, dcond::ALWAYS, true }, { "llgf", dop::LOAD, dform::MEMORY_LOAD, 4 },
	{ "lgb", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true }, { "llgc", dop::LOAD, dform::MEMORY_LOAD, 1 },
	{ "lb", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true }, { "llc", dop::LOAD, dform::MEMORY_LOAD, 1 },
	{ "lgh", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true }, { "llgh", dop::LOAD, dform::MEMORY_LOAD, 2 },
	{ "lh", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true }, { "llh", dop::LOAD, dform::MEMORY_LOAD, 2 },
	{ "stg", dop::STORE, dform::MEMORY_STORE, 8 }, { "st", dop::STORE, dform::MEMORY_STORE, 4 }, { "sty", dop::STORE, dform::MEMORY_STORE, 4 },
	{ "sth", dop::STORE, dform::MEMORY_STORE, 2 }, { "stc", dop::STORE, dform::MEMORY_STORE, 1 },
	{ "stmg", dop::STM, dform::THREE, 8 }, { "lmg", dop::LM, dform::THREE, 8 },
	{ "cgr", dop::CMP, dform::PAIR, 8, dcond::ALWAYS, true }, { "cr", dop::CMP, dform::PAIR, 4, dcond::ALWAYS, true },
	{ "cghi", dop::CMP, dform::PAIR, 8, dcond::ALWAYS, true }, { "chi", dop::CMP, dform::PAIR, 4, dcond::ALWAYS, true },
	{ "cgfi", dop::CMP, dform::PAIR, 8, dcond::ALWAYS, true }, { "cfi", dop::CMP, dform::PAIR, 4, dcond::ALWAYS, true },
	{ "clgr", dop::CMP, dform::PAIR, 8 }, { "clr", dop::CMP, dform::PAIR, 4 }, { "clgfi", dop::CMP, dform::PAIR, 8 }, { "clfi", dop::CMP, dform::PAIR, 4 },
	{ "je", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::EQ }, { "jne", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::NE },
	{ "jlh", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::NE },
	{ "jh", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::GT }, { "jnle", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::GT },
	{ "jl", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::LT }, { "jnhe", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::LT },
	{ "jhe", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::GE }, { "jnl", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::GE },
	{ "jle", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::LE }, { "jnh", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::LE },
	{ "jge", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::EQ }, { "jgne", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::NE },
	{ "jgh", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::GT }, { "jgl", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::LT },
	{ "jghe", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::GE }, { "jgle", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::LE },
	{ "jgnh", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::LE }, { "jgnl", dop::BRANCH, dform::FLAG_BRANCH, 8, dcond::GE },
	{ "cgrjh", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::GT, true }, { "cgrjl", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::LT, true },
	{ "cgrjlh", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::NE, true }, { "cgrje", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::EQ, true },
	{ "cgrjhe", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::GE, true }, { "cgrjle", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::LE, true },
	{ "clgrjh", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::GT }, { "clgrjl", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::LT },
	{ "clgrjlh", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::NE }, { "clgrje", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::EQ },
	{ "clgrjhe", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::GE }, { "clgrjle", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::LE },
	{ "crjh", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GT, true }, { "crjl", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT, true },
	{ "crjlh", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NE, true }, { "crje", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::EQ, true },
	{ "crjhe", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE, true }, { "crjle", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LE, true },
	{ "clrjh", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GT }, { "clrjl", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT },
	{ "clrjlh", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NE }, { "clrje", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::EQ },
	{ "clrjhe", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE }, { "clrjle", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LE },
	{ "cgij", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::MASKED, true }, { "cij", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::MASKED, true },
	{ "clgij", dop::BRANCH, dform::COMPARE_BRANCH, 8, dcond::MASKED }, { "clij", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::MASKED },
	{ "j", dop::JUMP, dform::TARGET, 8 }, { "jg", dop::JUMP, dform::TARGET, 8 },
	{ "brasl", dop::CALL, dform::TARGET, 8 }, { "basr", dop::CALL, dform::TARGET, 8 },
	{ "br", dop::JUMP, dform::TARGET, 8 }, { "nopr", dop::NOP, dform::NONE, 8 },
};

const int32_t decompiler::s390x_rule_count = static_cast < int32_t > ( sizeof ( s390x_rules ) / sizeof ( s390x_rules [ 0 ] ) );

const decompiler::drule decompiler::arc_rules [ ] = {
	{ "mov", dop::MOVE, dform::TWO, 4 }, { "mov_s", dop::MOVE, dform::TWO, 4 },
	{ "add", dop::ADD, dform::THREE, 4 }, { "add_s", dop::ADD, dform::THREE, 4 },
	{ "sub", dop::SUB, dform::THREE, 4 }, { "sub_s", dop::SUB, dform::THREE, 4 },
	{ "and", dop::AND, dform::THREE, 4 }, { "and_s", dop::AND, dform::THREE, 4 },
	{ "or", dop::OR, dform::THREE, 4 }, { "or_s", dop::OR, dform::THREE, 4 },
	{ "xor", dop::XOR, dform::THREE, 4 }, { "xor_s", dop::XOR, dform::THREE, 4 },
	{ "bic", dop::ANDN, dform::THREE, 4 }, { "bic_s", dop::ANDN, dform::THREE, 4 },
	{ "asl", dop::SHL, dform::THREE, 4 }, { "asl_s", dop::SHL, dform::THREE, 4 },
	{ "lsr", dop::SHR, dform::THREE, 4 }, { "lsr_s", dop::SHR, dform::THREE, 4 },
	{ "asr", dop::SAR, dform::THREE, 4, dcond::ALWAYS, true }, { "asr_s", dop::SAR, dform::THREE, 4, dcond::ALWAYS, true },
	{ "mpy", dop::MUL, dform::THREE, 4 }, { "mpy_s", dop::MUL, dform::THREE, 4 },
	{ "div", dop::DIV, dform::THREE, 4, dcond::ALWAYS, true }, { "divu", dop::DIV, dform::THREE, 4 },
	{ "rem", dop::MOD, dform::THREE, 4, dcond::ALWAYS, true }, { "remu", dop::MOD, dform::THREE, 4 },
	{ "neg_s", dop::NEG, dform::TWO, 4 }, { "not_s", dop::NOT, dform::TWO, 4 }, { "abs_s", dop::ABS, dform::TWO, 4 },
	{ "sexb_s", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, true }, { "sexh_s", dop::MOVE, dform::TWO, 2, dcond::ALWAYS, true },
	{ "extb_s", dop::MOVE, dform::TWO, 1 }, { "exth_s", dop::MOVE, dform::TWO, 2 },
	{ "ld", dop::LOAD, dform::MEMORY_LOAD, 4 }, { "ld_s", dop::LOAD, dform::MEMORY_LOAD, 4 },
	{ "ldb", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "ldb_s", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "ldb.x", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true },
	{ "ldh", dop::LOAD, dform::MEMORY_LOAD, 2 }, { "ldh_s", dop::LOAD, dform::MEMORY_LOAD, 2 }, { "ldh.x", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true },
	{ "ldh_s.x", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true },
	{ "st", dop::STORE, dform::MEMORY_STORE, 4 }, { "st_s", dop::STORE, dform::MEMORY_STORE, 4 },
	{ "stb", dop::STORE, dform::MEMORY_STORE, 1 }, { "stb_s", dop::STORE, dform::MEMORY_STORE, 1 },
	{ "sth", dop::STORE, dform::MEMORY_STORE, 2 }, { "sth_s", dop::STORE, dform::MEMORY_STORE, 2 },
	{ "push_s", dop::PUSH, dform::UNARY, 4 }, { "pop_s", dop::POP, dform::UNARY, 4 },
	{ "cmp", dop::CMP, dform::PAIR, 4 }, { "cmp_s", dop::CMP, dform::PAIR, 4 }, { "tst", dop::TEST, dform::PAIR, 4 },
	{ "beq", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::EQ }, { "bne", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::NE },
	{ "beq_s", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::EQ }, { "bne_s", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::NE },
	{ "bgt", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GT, true }, { "bge", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GE, true },
	{ "blt", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LT, true }, { "ble", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LE, true },
	{ "bgt_s", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GT, true }, { "bge_s", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GE, true },
	{ "blt_s", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LT, true }, { "ble_s", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LE, true },
	{ "bhi", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GT }, { "bls", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LE },
	{ "bhi_s", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GT }, { "bls_s", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LE },
	{ "bcc", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GE }, { "bcs", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LT },
	{ "bhs_s", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GE }, { "blo_s", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LT },
	{ "bn", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::MINUS }, { "bp", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::PLUS },
	{ "breq", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::EQ }, { "brne", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NE },
	{ "brlt", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT, true }, { "brge", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE, true },
	{ "brlo", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT }, { "brhs", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE },
	{ "breq_s", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::EQ }, { "brne_s", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NE },
	{ "b", dop::JUMP, dform::TARGET, 4 }, { "b_s", dop::JUMP, dform::TARGET, 4 },
	{ "bl", dop::CALL, dform::TARGET, 4 }, { "bl_s", dop::CALL, dform::TARGET, 4 },
	{ "jl", dop::CALL, dform::TARGET, 4 }, { "jl_s", dop::CALL, dform::TARGET, 4 },
	{ "j", dop::JUMP, dform::TARGET, 4 }, { "j_s", dop::JUMP, dform::TARGET, 4 },
	{ "nop_s", dop::NOP, dform::NONE, 4 }, { "nop", dop::NOP, dform::NONE, 4 },
};

const int32_t decompiler::arc_rule_count = static_cast < int32_t > ( sizeof ( arc_rules ) / sizeof ( arc_rules [ 0 ] ) );

const decompiler::drule decompiler::v850_rules [ ] = {
	{ "mov", dop::MOVE, dform::TWO, 4 }, { "movea", dop::ADD, dform::THREE, 4 },
	{ "movhi", dop::HIGH, dform::THREE, 4, dcond::ALWAYS, false, false, 16 },
	{ "add", dop::ADD, dform::TWO, 4 }, { "addi", dop::ADD, dform::THREE, 4 },
	{ "sub", dop::SUB, dform::TWO, 4 },
	{ "and", dop::AND, dform::TWO, 4 }, { "andi", dop::AND, dform::THREE, 4 },
	{ "or", dop::OR, dform::TWO, 4 }, { "ori", dop::OR, dform::THREE, 4 },
	{ "xor", dop::XOR, dform::TWO, 4 }, { "xori", dop::XOR, dform::THREE, 4 },
	{ "not", dop::NOT, dform::TWO, 4 },
	{ "shl", dop::SHL, dform::TWO, 4 }, { "shr", dop::SHR, dform::TWO, 4 }, { "sar", dop::SAR, dform::TWO, 4, dcond::ALWAYS, true },
	{ "mulh", dop::MUL, dform::TWO, 4 }, { "mulhi", dop::MUL, dform::THREE, 4 }, { "divh", dop::DIV, dform::TWO, 4, dcond::ALWAYS, true },
	{ "cmp", dop::CMP, dform::TWO, 4 }, { "tst", dop::TEST, dform::TWO, 4 },
	{ "ld.b", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true }, { "ld.h", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true },
	{ "ld.w", dop::LOAD, dform::MEMORY_LOAD, 4 }, { "ld.bu", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "ld.hu", dop::LOAD, dform::MEMORY_LOAD, 2 },
	{ "sld.b", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true }, { "sld.h", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true },
	{ "sld.w", dop::LOAD, dform::MEMORY_LOAD, 4 },
	{ "st.b", dop::STORE, dform::MEMORY_STORE, 1 }, { "st.h", dop::STORE, dform::MEMORY_STORE, 2 }, { "st.w", dop::STORE, dform::MEMORY_STORE, 4 },
	{ "sst.b", dop::STORE, dform::MEMORY_STORE, 1 }, { "sst.h", dop::STORE, dform::MEMORY_STORE, 2 }, { "sst.w", dop::STORE, dform::MEMORY_STORE, 4 },
	{ "be", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::EQ }, { "bne", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::NE },
	{ "bz", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::EQ }, { "bnz", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::NE },
	{ "bgt", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GT, true }, { "bge", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GE, true },
	{ "blt", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LT, true }, { "ble", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LE, true },
	{ "bh", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GT }, { "bnh", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LE },
	{ "bl", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::LT }, { "bnl", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::GE },
	{ "bn", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::MINUS }, { "bp", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::PLUS },
	{ "br", dop::JUMP, dform::TARGET, 4 }, { "jr", dop::JUMP, dform::TARGET, 4 }, { "jmp", dop::JUMP, dform::TARGET, 4 },
	{ "jarl", dop::CALL, dform::TARGET, 4 },
	{ "nop", dop::NOP, dform::NONE, 4 },
};

const int32_t decompiler::v850_rule_count = static_cast < int32_t > ( sizeof ( v850_rules ) / sizeof ( v850_rules [ 0 ] ) );

const decompiler::drule decompiler::m32r_rules [ ] = {
	{ "mv", dop::MOVE, dform::TWO, 4 }, { "ldi", dop::MOVE, dform::TWO, 4 }, { "ld24", dop::MOVE, dform::TWO, 4 },
	{ "seth", dop::HIGH, dform::TWO, 16 },
	{ "add", dop::ADD, dform::TWO, 4 }, { "addi", dop::ADD, dform::TWO, 4 }, { "add3", dop::ADD, dform::THREE, 4 },
	{ "sub", dop::SUB, dform::TWO, 4 },
	{ "and", dop::AND, dform::TWO, 4 }, { "and3", dop::AND, dform::THREE, 4 },
	{ "or", dop::OR, dform::TWO, 4 }, { "or3", dop::OR, dform::THREE, 4 },
	{ "xor", dop::XOR, dform::TWO, 4 }, { "xor3", dop::XOR, dform::THREE, 4 },
	{ "not", dop::NOT, dform::TWO, 4 }, { "neg", dop::NEG, dform::TWO, 4 },
	{ "sll", dop::SHL, dform::TWO, 4 }, { "slli", dop::SHL, dform::TWO, 4 },
	{ "srl", dop::SHR, dform::TWO, 4 }, { "srli", dop::SHR, dform::TWO, 4 },
	{ "sra", dop::SAR, dform::TWO, 4, dcond::ALWAYS, true }, { "srai", dop::SAR, dform::TWO, 4, dcond::ALWAYS, true },
	{ "mul", dop::MUL, dform::TWO, 4 },
	{ "div", dop::DIV, dform::TWO, 4, dcond::ALWAYS, true }, { "divu", dop::DIV, dform::TWO, 4 },
	{ "rem", dop::MOD, dform::TWO, 4, dcond::ALWAYS, true }, { "remu", dop::MOD, dform::TWO, 4 },
	{ "cmp", dop::CMP, dform::PAIR, 4, dcond::LT, true }, { "cmpi", dop::CMP, dform::PAIR, 4, dcond::LT, true },
	{ "cmpu", dop::CMP, dform::PAIR, 4, dcond::LT }, { "cmpui", dop::CMP, dform::PAIR, 4, dcond::LT },
	{ "ld", dop::LOAD, dform::MEMORY_LOAD, 4 }, { "ldb", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true },
	{ "ldh", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true },
	{ "ldub", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "lduh", dop::LOAD, dform::MEMORY_LOAD, 2 },
	{ "st", dop::STORE, dform::MEMORY_STORE, 4 }, { "stb", dop::STORE, dform::MEMORY_STORE, 1 }, { "sth", dop::STORE, dform::MEMORY_STORE, 2 },
	{ "beq", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::EQ }, { "bne", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NE },
	{ "beqz", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::EQ }, { "bnez", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::NE },
	{ "bltz", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::LT, true }, { "bgez", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::GE, true },
	{ "bgtz", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::GT, true }, { "blez", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::LE, true },
	{ "bc", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::FLAG }, { "bnc", dop::BRANCH, dform::FLAG_BRANCH, 4, dcond::NOFLAG },
	{ "bra", dop::JUMP, dform::TARGET, 4 }, { "jmp", dop::JUMP, dform::TARGET, 4 },
	{ "bl", dop::CALL, dform::TARGET, 4 }, { "jl", dop::CALL, dform::TARGET, 4 },
	{ "nop", dop::NOP, dform::NONE, 4 },
};

const int32_t decompiler::m32r_rule_count = static_cast < int32_t > ( sizeof ( m32r_rules ) / sizeof ( m32r_rules [ 0 ] ) );

const char* const decompiler::tricore_registers [ 32 ] = {
	"%d0", "%d1", "%d2", "%d3", "%d4", "%d5", "%d6", "%d7", "%d8", "%d9", "%d10", "%d11", "%d12", "%d13", "%d14", "%d15",
	"%a0", "%a1", "%a2", "%a3", "%a4", "%a5", "%a6", "%a7", "%a8", "%a9", "%sp", "%a11", "%a12", "%a13", "%a14", "%a15",
};

const decompiler::drule decompiler::tricore_rules [ ] = {
	{ "mov", dop::MOVE, dform::TWO, 4 }, { "mov.u", dop::MOVE, dform::TWO, 4 }, { "mov.a", dop::MOVE, dform::TWO, 4 },
	{ "mov.aa", dop::MOVE, dform::TWO, 4 }, { "mov.d", dop::MOVE, dform::TWO, 4 },
	{ "movh", dop::HIGH, dform::TWO, 16 }, { "movh.a", dop::HIGH, dform::TWO, 16 },
	{ "add", dop::ADD, dform::THREE, 4 }, { "addi", dop::ADD, dform::THREE, 4 }, { "add.a", dop::ADD, dform::THREE, 4 },
	{ "sub", dop::SUB, dform::THREE, 4 }, { "sub.a", dop::SUB, dform::THREE, 4 },
	{ "and", dop::AND, dform::THREE, 4 }, { "andn", dop::ANDN, dform::THREE, 4 },
	{ "or", dop::OR, dform::THREE, 4 }, { "xor", dop::XOR, dform::THREE, 4 }, { "not", dop::NOT, dform::UNARY, 4 },
	{ "mul", dop::MUL, dform::THREE, 4 },
	{ "ld.w", dop::LOAD, dform::MEMORY_LOAD, 4 }, { "ld.a", dop::LOAD, dform::MEMORY_LOAD, 4 },
	{ "ld.b", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true }, { "ld.bu", dop::LOAD, dform::MEMORY_LOAD, 1 },
	{ "ld.h", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true }, { "ld.hu", dop::LOAD, dform::MEMORY_LOAD, 2 },
	{ "st.w", dop::STORE, dform::MEMORY_STORE, 4 }, { "st.a", dop::STORE, dform::MEMORY_STORE, 4 },
	{ "st.b", dop::STORE, dform::MEMORY_STORE, 1 }, { "st.h", dop::STORE, dform::MEMORY_STORE, 2 },
	{ "lea", dop::LEA, dform::TWO, 4 },
	{ "jeq", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::EQ }, { "jne", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NE },
	{ "jlt", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT, true }, { "jge", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE, true },
	{ "jlt.u", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LT }, { "jge.u", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GE },
	{ "jeq.a", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::EQ }, { "jne.a", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NE },
	{ "jz", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::EQ }, { "jnz", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::NE },
	{ "jz.a", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::EQ }, { "jnz.a", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::NE },
	{ "jgez", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::GE, true }, { "jltz", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::LT, true },
	{ "jgtz", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::GT, true }, { "jlez", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::LE, true },
	{ "j", dop::JUMP, dform::TARGET, 4 }, { "call", dop::CALL, dform::TARGET, 4 }, { "calli", dop::CALL, dform::TARGET, 4 },
	{ "fcall", dop::CALL, dform::TARGET, 4 }, { "jl", dop::CALL, dform::TARGET, 4 },
	{ "ret", dop::RETURN, dform::NONE, 4 }, { "fret", dop::RETURN, dform::NONE, 4 },
	{ "nop", dop::NOP, dform::NONE, 4 },
};

const int32_t decompiler::tricore_rule_count = static_cast < int32_t > ( sizeof ( tricore_rules ) / sizeof ( tricore_rules [ 0 ] ) );

const char* const decompiler::i8051_registers [ 13 ] = { "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "a", "b", "dptr", "c", "sp" };

const decompiler::drule decompiler::i8051_rules [ ] = {
	{ "mov", dop::MOVE, dform::TWO, 1 }, { "mov dptr", dop::MOVE, dform::TWO, 2 }, { "movx", dop::MOVE, dform::TWO, 1 }, { "movc", dop::MOVE, dform::TWO, 1 },
	{ "add", dop::ADD, dform::TWO, 1 }, { "subb", dop::SUB, dform::THREE, 1, dcond::ALWAYS, false, false, 0, true },
	{ "anl", dop::AND, dform::TWO, 1 }, { "orl", dop::OR, dform::TWO, 1 }, { "xrl", dop::XOR, dform::TWO, 1 },
	{ "inc", dop::ADD, dform::UNARY, 1 }, { "inc dptr", dop::ADD, dform::UNARY, 2 }, { "dec", dop::SUB, dform::UNARY, 1 },
	{ "clr", dop::CLEAR, dform::UNARY, 1 }, { "cpl", dop::NOT, dform::UNARY, 1 },
	{ "cjne", dop::BRANCH, dform::COMPARE_BRANCH, 1, dcond::NE }, { "djnz", dop::SUB, dform::ZERO_BRANCH, 1, dcond::NE, false, false, 1 },
	{ "jz", dop::BRANCH, dform::ZERO_BRANCH, 1, dcond::EQ, false, false, 0, false, "a" }, { "jnz", dop::BRANCH, dform::ZERO_BRANCH, 1, dcond::NE, false, false, 0, false, "a" },
	{ "jc", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::LT }, { "jnc", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::GE },
	{ "lcall", dop::CALL, dform::TARGET, 2 }, { "acall", dop::CALL, dform::TARGET, 2 },
	{ "ljmp", dop::JUMP, dform::TARGET, 2 }, { "sjmp", dop::JUMP, dform::TARGET, 2 }, { "ajmp", dop::JUMP, dform::TARGET, 2 },
	{ "ret", dop::RETURN, dform::NONE, 2 }, { "reti", dop::RETURN, dform::NONE, 2 }, { "nop", dop::NOP, dform::NONE, 1 },
};

const int32_t decompiler::i8051_rule_count = static_cast < int32_t > ( sizeof ( i8051_rules ) / sizeof ( i8051_rules [ 0 ] ) );

const char* const decompiler::pic_registers [ 3 ] = { "w", "sp", "f" };

const decompiler::drule decompiler::pic_rules [ ] = {
	{ "movlw", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, false, "w" },
	{ "addlw", dop::ADD, dform::THREE, 1, dcond::ALWAYS, false, false, 0, false, "w" },
	{ "andlw", dop::AND, dform::THREE, 1, dcond::ALWAYS, false, false, 0, false, "w" },
	{ "iorlw", dop::OR, dform::THREE, 1, dcond::ALWAYS, false, false, 0, false, "w" },
	{ "xorlw", dop::XOR, dform::THREE, 1, dcond::ALWAYS, false, false, 0, false, "w" },
	{ "movwf", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, false, "+w" }, { "movf", dop::MOVE, dform::TWO, 1 },
	{ "clrf", dop::CLEAR, dform::UNARY, 1 }, { "clrw", dop::CLEAR, dform::UNARY, 1, dcond::ALWAYS, false, false, 0, false, "w" },
	{ "addwf", dop::ADD, dform::THREE, 1 }, { "subwf", dop::SUB, dform::THREE, 1 },
	{ "andwf", dop::AND, dform::THREE, 1 }, { "iorwf", dop::OR, dform::THREE, 1 }, { "xorwf", dop::XOR, dform::THREE, 1 },
	{ "comf", dop::NOT, dform::UNARY, 1 }, { "incf", dop::ADD, dform::UNARY, 1 }, { "decf", dop::SUB, dform::UNARY, 1 },
	{ "decfsz", dop::SUB, dform::ZERO_BRANCH, 1, dcond::EQ, false, false, 1 }, { "incfsz", dop::ADD, dform::ZERO_BRANCH, 1, dcond::EQ, false, false, 1 },
	{ "btfsc", dop::BRANCH, dform::COMPARE_BRANCH, 1, dcond::NOTEST, false, false, 1 }, { "btfss", dop::BRANCH, dform::COMPARE_BRANCH, 1, dcond::TEST, false, false, 1 },
	{ "bsf", dop::OR, dform::TWO, 1, dcond::TEST, false, false, 1 }, { "bcf", dop::ANDN, dform::TWO, 1, dcond::TEST, false, false, 1 },
	{ "call", dop::CALL, dform::TARGET, 2 }, { "goto", dop::JUMP, dform::TARGET, 2 }, { "bra", dop::JUMP, dform::TARGET, 2 },
	{ "return", dop::RETURN, dform::NONE, 2 }, { "retfie", dop::RETURN, dform::NONE, 2 }, { "nop", dop::NOP, dform::NONE, 1 },
};

const int32_t decompiler::pic_rule_count = static_cast < int32_t > ( sizeof ( pic_rules ) / sizeof ( pic_rules [ 0 ] ) );

const char* const decompiler::hexagon_registers [ 36 ] = {
	"r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15",
	"r16", "r17", "r18", "r19", "r20", "r21", "r22", "r23", "r24", "r25", "r26", "r27", "r28", "r29", "r30", "r31",
	"p0", "p1", "p2", "p3",
};

const decompiler::drule decompiler::hexagon_rules [ ] = {
	{ "=", dop::MOVE, dform::TWO, 4 },
	{ "add", dop::ADD, dform::THREE, 4 }, { "sub", dop::SUB, dform::THREE, 4 },
	{ "and", dop::AND, dform::THREE, 4 }, { "or", dop::OR, dform::THREE, 4 }, { "xor", dop::XOR, dform::THREE, 4 },
	{ "mpyi", dop::MUL, dform::THREE, 4 }, { "asl", dop::SHL, dform::THREE, 4 }, { "lsr", dop::SHR, dform::THREE, 4 },
	{ "asr", dop::SAR, dform::THREE, 4, dcond::ALWAYS, true },
	{ "sxtb", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, true }, { "sxth", dop::MOVE, dform::TWO, 2, dcond::ALWAYS, true },
	{ "zxtb", dop::MOVE, dform::TWO, 1 }, { "zxth", dop::MOVE, dform::TWO, 2 },
	{ "memw", dop::LOAD, dform::MEMORY_LOAD, 4 }, { "memb", dop::LOAD, dform::MEMORY_LOAD, 1, dcond::ALWAYS, true },
	{ "memub", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "memh", dop::LOAD, dform::MEMORY_LOAD, 2, dcond::ALWAYS, true },
	{ "memuh", dop::LOAD, dform::MEMORY_LOAD, 2 },
	{ "memw=", dop::STORE, dform::MEMORY_STORE, 4 }, { "memb=", dop::STORE, dform::MEMORY_STORE, 1 }, { "memh=", dop::STORE, dform::MEMORY_STORE, 2 },
	{ "cmp.eq", dop::SET, dform::THREE, 4, dcond::EQ }, { "cmp.gt", dop::SET, dform::THREE, 4, dcond::GT, true }, { "cmp.gtu", dop::SET, dform::THREE, 4, dcond::GT },
	{ "if.jump", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::NE }, { "ifnot.jump", dop::BRANCH, dform::ZERO_BRANCH, 4, dcond::EQ },
	{ "if.cmp.eq", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::EQ }, { "ifnot.cmp.eq", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::NE },
	{ "if.cmp.gt", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GT, true }, { "ifnot.cmp.gt", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LE, true },
	{ "if.cmp.gtu", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::GT }, { "ifnot.cmp.gtu", dop::BRANCH, dform::COMPARE_BRANCH, 4, dcond::LE },
	{ "jump", dop::JUMP, dform::TARGET, 4 }, { "call", dop::CALL, dform::TARGET, 4 },
	{ "jumpr", dop::RETURN, dform::NONE, 4 }, { "dealloc_return", dop::RETURN, dform::NONE, 4 },
	{ "allocframe", dop::NOP, dform::NONE, 4 }, { "nop", dop::NOP, dform::NONE, 4 },
};

const int32_t decompiler::hexagon_rule_count = static_cast < int32_t > ( sizeof ( hexagon_rules ) / sizeof ( hexagon_rules [ 0 ] ) );

const char* const decompiler::z80_registers [ 13 ] = { "a", "b", "c", "d", "e", "h", "l", "bc", "de", "hl", "ix", "iy", "sp" };

const decompiler::drule decompiler::z80_rules [ ] = {
	{ "ld", dop::MOVE, dform::TWO, 1 }, { "ld bc", dop::MOVE, dform::TWO, 2 }, { "ld de", dop::MOVE, dform::TWO, 2 }, { "ld hl", dop::MOVE, dform::TWO, 2 },
	{ "ld ix", dop::MOVE, dform::TWO, 2 }, { "ld iy", dop::MOVE, dform::TWO, 2 }, { "ld sp", dop::MOVE, dform::TWO, 2 },
	{ "add", dop::ADD, dform::TWO, 1 }, { "add hl", dop::ADD, dform::TWO, 2 }, { "add ix", dop::ADD, dform::TWO, 2 }, { "add iy", dop::ADD, dform::TWO, 2 },
	{ "sub", dop::SUB, dform::THREE, 1, dcond::ALWAYS, false, false, 0, true, "a" },
	{ "and", dop::AND, dform::THREE, 1, dcond::ALWAYS, false, false, 0, false, "a" },
	{ "or", dop::OR, dform::THREE, 1, dcond::ALWAYS, false, false, 0, false, "a" },
	{ "xor", dop::XOR, dform::THREE, 1, dcond::ALWAYS, false, false, 0, false, "a" },
	{ "cp", dop::CMP, dform::TWO, 1, dcond::ALWAYS, false, false, 0, false, "a" },
	{ "cpl", dop::NOT, dform::UNARY, 1, dcond::ALWAYS, false, false, 0, false, "a" }, { "neg", dop::NEG, dform::UNARY, 1, dcond::ALWAYS, false, false, 0, false, "a" },
	{ "inc", dop::ADD, dform::UNARY, 1 }, { "dec", dop::SUB, dform::UNARY, 1 },
	{ "inc bc", dop::ADD, dform::UNARY, 2 }, { "inc de", dop::ADD, dform::UNARY, 2 }, { "inc hl", dop::ADD, dform::UNARY, 2 },
	{ "inc ix", dop::ADD, dform::UNARY, 2 }, { "inc iy", dop::ADD, dform::UNARY, 2 },
	{ "dec bc", dop::SUB, dform::UNARY, 2 }, { "dec de", dop::SUB, dform::UNARY, 2 }, { "dec hl", dop::SUB, dform::UNARY, 2 },
	{ "dec ix", dop::SUB, dform::UNARY, 2 }, { "dec iy", dop::SUB, dform::UNARY, 2 },
	{ "djnz", dop::SUB, dform::ZERO_BRANCH, 1, dcond::NE, false, false, 1, false, "b" },
	{ "jr", dop::JUMP, dform::TARGET, 2 }, { "jp", dop::JUMP, dform::TARGET, 2 },
	{ "jr nz", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::NE }, { "jr z", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::EQ },
	{ "jr nc", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::GE }, { "jr c", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::LT },
	{ "jp nz", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::NE }, { "jp z", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::EQ },
	{ "jp nc", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::GE }, { "jp c", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::LT },
	{ "jp m", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::MINUS }, { "jp p", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::PLUS },
	{ "call", dop::CALL, dform::TARGET, 2 }, { "ret", dop::RETURN, dform::NONE, 2 }, { "nop", dop::NOP, dform::NONE, 1 },
};

const int32_t decompiler::z80_rule_count = static_cast < int32_t > ( sizeof ( z80_rules ) / sizeof ( z80_rules [ 0 ] ) );

const char* const decompiler::sm83_registers [ 11 ] = { "a", "b", "c", "d", "e", "h", "l", "bc", "de", "hl", "sp" };

const decompiler::drule decompiler::sm83_rules [ ] = {
	{ "ld", dop::MOVE, dform::TWO, 1 }, { "ldh", dop::MOVE, dform::TWO, 1 },
	{ "ld bc", dop::MOVE, dform::TWO, 2 }, { "ld de", dop::MOVE, dform::TWO, 2 }, { "ld hl", dop::MOVE, dform::TWO, 2 }, { "ld sp", dop::MOVE, dform::TWO, 2 },
	{ "add", dop::ADD, dform::TWO, 1 }, { "add hl", dop::ADD, dform::TWO, 2 },
	{ "sub", dop::SUB, dform::THREE, 1, dcond::ALWAYS, false, false, 0, true },
	{ "and", dop::AND, dform::THREE, 1 }, { "or", dop::OR, dform::THREE, 1 }, { "xor", dop::XOR, dform::THREE, 1 },
	{ "cp", dop::CMP, dform::TWO, 1 }, { "cpl", dop::NOT, dform::UNARY, 1 },
	{ "inc", dop::ADD, dform::UNARY, 1 }, { "dec", dop::SUB, dform::UNARY, 1 },
	{ "inc bc", dop::ADD, dform::UNARY, 2 }, { "inc de", dop::ADD, dform::UNARY, 2 }, { "inc hl", dop::ADD, dform::UNARY, 2 },
	{ "dec bc", dop::SUB, dform::UNARY, 2 }, { "dec de", dop::SUB, dform::UNARY, 2 }, { "dec hl", dop::SUB, dform::UNARY, 2 },
	{ "jr", dop::JUMP, dform::TARGET, 2 }, { "jp", dop::JUMP, dform::TARGET, 2 },
	{ "jr nz", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::NE }, { "jr z", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::EQ },
	{ "jr nc", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::GE }, { "jr c", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::LT },
	{ "jp nz", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::NE }, { "jp z", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::EQ },
	{ "jp nc", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::GE }, { "jp c", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::LT },
	{ "call", dop::CALL, dform::TARGET, 2 }, { "ret", dop::RETURN, dform::NONE, 2 }, { "reti", dop::RETURN, dform::NONE, 2 }, { "nop", dop::NOP, dform::NONE, 1 },
};

const int32_t decompiler::sm83_rule_count = static_cast < int32_t > ( sizeof ( sm83_rules ) / sizeof ( sm83_rules [ 0 ] ) );

const char* const decompiler::m6502_registers [ 4 ] = { "a", "x", "y", "sp" };

const decompiler::drule decompiler::m6502_rules [ ] = {
	{ "lda", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, true, "a" },
	{ "ldx", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, true, "x" },
	{ "ldy", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, true, "y" },
	{ "sta", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, false, "+a" },
	{ "stx", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, false, "+x" },
	{ "sty", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, false, "+y" },
	{ "tax", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, true, "x,a" },
	{ "txa", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, true, "a,x" },
	{ "tay", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, true, "y,a" },
	{ "tya", dop::MOVE, dform::TWO, 1, dcond::ALWAYS, false, false, 0, true, "a,y" },
	{ "adc", dop::ADD, dform::THREE, 1, dcond::ALWAYS, false, false, 0, false, "a" },
	{ "sbc", dop::SUB, dform::THREE, 1, dcond::ALWAYS, false, false, 0, true, "a" },
	{ "and", dop::AND, dform::THREE, 1, dcond::ALWAYS, false, false, 0, false, "a" },
	{ "ora", dop::OR, dform::THREE, 1, dcond::ALWAYS, false, false, 0, false, "a" },
	{ "eor", dop::XOR, dform::THREE, 1, dcond::ALWAYS, false, false, 0, false, "a" },
	{ "cmp", dop::CMP, dform::TWO, 1, dcond::ALWAYS, false, false, 0, false, "a" },
	{ "cpx", dop::CMP, dform::TWO, 1, dcond::ALWAYS, false, false, 0, false, "x" },
	{ "cpy", dop::CMP, dform::TWO, 1, dcond::ALWAYS, false, false, 0, false, "y" },
	{ "inx", dop::ADD, dform::UNARY, 1, dcond::ALWAYS, false, false, 0, false, "x" }, { "dex", dop::SUB, dform::UNARY, 1, dcond::ALWAYS, false, false, 0, false, "x" },
	{ "iny", dop::ADD, dform::UNARY, 1, dcond::ALWAYS, false, false, 0, false, "y" }, { "dey", dop::SUB, dform::UNARY, 1, dcond::ALWAYS, false, false, 0, false, "y" },
	{ "inc", dop::ADD, dform::UNARY, 1 }, { "dec", dop::SUB, dform::UNARY, 1 },
	{ "clc", dop::NOP, dform::NONE, 1 }, { "sec", dop::NOP, dform::NONE, 1 }, { "cld", dop::NOP, dform::NONE, 1 },
	{ "beq", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::EQ }, { "bne", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::NE },
	{ "bcs", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::GE }, { "bcc", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::LT },
	{ "bmi", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::MINUS }, { "bpl", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::PLUS },
	{ "jsr", dop::CALL, dform::TARGET, 2 }, { "jmp", dop::JUMP, dform::TARGET, 2 }, { "bra", dop::JUMP, dform::TARGET, 2 },
	{ "rts", dop::RETURN, dform::NONE, 2 }, { "rti", dop::RETURN, dform::NONE, 2 }, { "nop", dop::NOP, dform::NONE, 1 },
};

const int32_t decompiler::m6502_rule_count = static_cast < int32_t > ( sizeof ( m6502_rules ) / sizeof ( m6502_rules [ 0 ] ) );

const char* const decompiler::avr_registers [ 33 ] = {
	"r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15",
	"r16", "r17", "r18", "r19", "r20", "r21", "r22", "r23", "r24", "r25", "r26", "r27", "r28", "r29", "r30", "r31", "sp",
};

const char* const decompiler::avr_pointers [ 3 ] = { "X", "Y", "Z" };

const decompiler::drule decompiler::avr_rules [ ] = {
	{ "mov", dop::MOVE, dform::TWO, 1 }, { "movw", dop::MOVE, dform::TWO, 2 }, { "ldi", dop::MOVE, dform::TWO, 1 },
	{ "add", dop::ADD, dform::TWO, 1 }, { "sub", dop::SUB, dform::TWO, 1 }, { "subi", dop::SUB, dform::TWO, 1 },
	{ "and", dop::AND, dform::TWO, 1 }, { "andi", dop::AND, dform::TWO, 1 },
	{ "or", dop::OR, dform::TWO, 1 }, { "ori", dop::OR, dform::TWO, 1 }, { "eor", dop::XOR, dform::TWO, 1 },
	{ "com", dop::NOT, dform::UNARY, 1 }, { "neg", dop::NEG, dform::UNARY, 1 },
	{ "inc", dop::ADD, dform::UNARY, 1 }, { "dec", dop::SUB, dform::UNARY, 1 },
	{ "lsr", dop::SHR, dform::UNARY, 1 }, { "asr", dop::SAR, dform::UNARY, 1, dcond::ALWAYS, true },
	{ "adiw", dop::ADD, dform::TWO, 2 }, { "sbiw", dop::SUB, dform::TWO, 2 },
	{ "cp", dop::CMP, dform::TWO, 1 }, { "cpi", dop::CMP, dform::TWO, 1 },
	{ "breq", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::EQ }, { "brne", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::NE },
	{ "brcs", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::LT }, { "brcc", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::GE },
	{ "brlt", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::LT, true }, { "brge", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::GE, true },
	{ "brmi", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::MINUS }, { "brpl", dop::BRANCH, dform::FLAG_BRANCH, 1, dcond::PLUS },
	{ "cpse", dop::BRANCH, dform::COMPARE_BRANCH, 1, dcond::EQ },
	{ "sbrc", dop::BRANCH, dform::COMPARE_BRANCH, 1, dcond::NOTEST, false, false, 1 }, { "sbrs", dop::BRANCH, dform::COMPARE_BRANCH, 1, dcond::TEST, false, false, 1 },
	{ "rjmp", dop::JUMP, dform::TARGET, 2 }, { "jmp", dop::JUMP, dform::TARGET, 2 },
	{ "rcall", dop::CALL, dform::TARGET, 2 }, { "call", dop::CALL, dform::TARGET, 2 },
	{ "ret", dop::RETURN, dform::NONE, 2 }, { "reti", dop::RETURN, dform::NONE, 2 },
	{ "ld", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "ldd", dop::LOAD, dform::MEMORY_LOAD, 1 }, { "lds", dop::LOAD, dform::MEMORY_LOAD, 1 },
	{ "st", dop::STORE, dform::MEMORY_STORE, 1 }, { "std", dop::STORE, dform::MEMORY_STORE, 1 }, { "sts", dop::STORE, dform::MEMORY_STORE, 1 },
	{ "push", dop::PUSH, dform::UNARY, 1 }, { "pop", dop::POP, dform::UNARY, 1 },
	{ "nop", dop::NOP, dform::NONE, 2 },
};

const int32_t decompiler::avr_rule_count = static_cast < int32_t > ( sizeof ( avr_rules ) / sizeof ( avr_rules [ 0 ] ) );

const decompiler::dcpu decompiler::described_cpus [ ] = {
	{ "avr", avr_rules, avr_rule_count, avr_registers, 33, 32, 24, 24, 4, 1, 2, 0x3003FFFCull, 0xCFFC0001ull, nullptr, 0, false, false, false, false, true, false, 0, false, -2, avr_pointers, 26 },
	{ "tricore", tricore_rules, tricore_rule_count, tricore_registers, 32, 26, 2, 4, 8, -1, 4, 0xFC00FF00ull, 0x00FC00FFull, nullptr, 0, false, false, false, false, false, false, 0, false, 0, nullptr, 0, 4, 20 },
	{ "8051", i8051_rules, i8051_rule_count, i8051_registers, 13, 12, 7, 7, 3, -1, 2, 0, 0x0FFFull, nullptr, 0, false, false, false, true, false, false, 0, false, -2, nullptr, 0, 0, 0, false, true },
	{ "pic16", pic_rules, pic_rule_count, pic_registers, 3, 1, 0, 0, 1, -1, 2, 0, 0x5ull, nullptr, 0, false, false, false, false, false, false, 0, false, 0, nullptr, 0, 0, 0, true, false },
	{ "hexagon", hexagon_rules, hexagon_rule_count, hexagon_registers, 36, 29, 0, 0, 6, -1, 4, 0x0FFF0000ull, 0xF1000FFFFull, nullptr, 0, false, false, false, false, false, false, 0, false, 0, nullptr, 0, 0, 0, false, false, false, true },
	{ "z80", z80_rules, z80_rule_count, z80_registers, 13, 12, 0, 0, 2, -1, 2, 0x400ull, 0x0BFFull, nullptr, 0, false, false, false, false, true, false, 0, false, 0, nullptr, 0, 1, 6, false, true },
	{ "sm83", sm83_rules, sm83_rule_count, sm83_registers, 11, 10, 0, 0, 2, -1, 2, 0, 0x03FFull, nullptr, 0, false, false, false, false, true, false, 0, false, 0, nullptr, 0, 1, 4, false, true },
	{ "6502", m6502_rules, m6502_rule_count, m6502_registers, 4, 3, 0, 0, 2, -1, 2, 0, 0x7ull, nullptr, 0, false, false, false, true, true, false, 0, false, 0, nullptr, 0, 0, 0, false, false, true },
	{ "65c02", m6502_rules, m6502_rule_count, m6502_registers, 4, 3, 0, 0, 2, -1, 2, 0, 0x7ull, nullptr, 0, false, false, false, true, true, false, 0, false, 0, nullptr, 0, 0, 0, false, false, true },
	{ "65816", m6502_rules, m6502_rule_count, m6502_registers, 4, 3, 0, 0, 2, -1, 2, 0, 0x7ull, nullptr, 0, false, false, false, true, true, false, 0, false, 0, nullptr, 0, 0, 0, false, false, true },
	{ "ebpf", ebpf_rules, ebpf_rule_count, cpus::ebpf::registers, 11, 10, 0, 1, 5, -1, 8, 0x3C0, 0x3F, ebpf_helpers, ebpf_helper_count, false, false },
	{ "loongarch64", loongarch_rules, loongarch_rule_count, cpus::loongarch::registers, 32, 3, 4, 4, 8, 0, 8, 0xFFC00002ull, 0x1FFFF2ull, nullptr, 0, true, false },
	{ "nios2", nios2_rules, nios2_rule_count, cpus::niosii::registers, 32, 27, 2, 4, 4, 0, 4, 0x90FF0000ull, 0x8000FFFEull, nullptr, 0, false, false },
	{ "xtensa", xtensa_rules, xtensa_rule_count, cpus::xtensa::registers, 16, 1, 2, 2, 6, -1, 4, 0xF001ull, 0x0FFDull, nullptr, 0, false, true },
	{ "msp430", msp430_rules, msp430_rule_count, cpus::msp430::registers, 16, 1, 12, 12, 4, 3, 2, 0x7F0ull, 0xF800ull, nullptr, 0, false, false, true, true, true },
	{ "sparc", sparc_rules, sparc_rule_count, cpus::sparc::registers, 32, 14, 8, 8, 6, 0, 4, 0xFFFF0000ull, 0xFFFEull, nullptr, 0, false, false, true, false, false, true },
	{ "sparcv9", sparcv9_rules, sparcv9_rule_count, cpus::sparc::registers, 32, 14, 8, 8, 6, 0, 8, 0xFFFF0000ull, 0xFFFEull, nullptr, 0, false, false, true, false, false, true },
	{ "68000", m68k_rules, m68k_rule_count, m68k_registers, 16, 15, 0, 0, 0, -1, 4, 0x7CFCull, 0x303ull, nullptr, 0, false, false, true, true, true, false, 4 },
	{ "68010", m68k_rules, m68k_rule_count, m68k_registers, 16, 15, 0, 0, 0, -1, 4, 0x7CFCull, 0x303ull, nullptr, 0, false, false, true, true, true, false, 4 },
	{ "68020", m68k_rules, m68k_rule_count, m68k_registers, 16, 15, 0, 0, 0, -1, 4, 0x7CFCull, 0x303ull, nullptr, 0, false, false, true, true, true, false, 4 },
	{ "68030", m68k_rules, m68k_rule_count, m68k_registers, 16, 15, 0, 0, 0, -1, 4, 0x7CFCull, 0x303ull, nullptr, 0, false, false, true, true, true, false, 4 },
	{ "68040", m68k_rules, m68k_rule_count, m68k_registers, 16, 15, 0, 0, 0, -1, 4, 0x7CFCull, 0x303ull, nullptr, 0, false, false, true, true, true, false, 4 },
	{ "cf-isaa", m68k_rules, m68k_rule_count, m68k_registers, 16, 15, 0, 0, 0, -1, 4, 0x7CFCull, 0x303ull, nullptr, 0, false, false, true, true, true, false, 4 },
	{ "cf-isab", m68k_rules, m68k_rule_count, m68k_registers, 16, 15, 0, 0, 0, -1, 4, 0x7CFCull, 0x303ull, nullptr, 0, false, false, true, true, true, false, 4 },
	{ "cf-isac", m68k_rules, m68k_rule_count, m68k_registers, 16, 15, 0, 0, 0, -1, 4, 0x7CFCull, 0x303ull, nullptr, 0, false, false, true, true, true, false, 4 },
	{ "s390x", s390x_rules, s390x_rule_count, cpus::s390x::registers, 16, 15, 2, 2, 5, -1, 8, 0xFFC0ull, 0x403Full, nullptr, 0, true, false, false, false, true, false, 0, true },
	{ "arc", arc_rules, arc_rule_count, cpus::arc::registers, 64, 28, 0, 0, 8, -1, 4, 0x8BFFE000ull, 0x80001FFFull, nullptr, 0, false, false, false, false, false, false, 0, false },
	{ "v850", v850_rules, v850_rule_count, cpus::v850::registers, 32, 3, 10, 6, 4, 0, 4, 0xBFF00000ull, 0x8000FFFEull, nullptr, 0, false, false, true, false, true, false, 0, false },
	{ "m32r", m32r_rules, m32r_rule_count, cpus::m32r::registers, 16, 15, 0, 0, 4, -1, 4, 0x7F00ull, 0x40FFull, nullptr, 0, false, false, false, false, false, false, 0, false },
	{ "sh4", superh_rules, superh_rule_count, cpus::superh::registers, 16, 15, 0, 4, 4, -1, 4, 0x7F00ull, 0xFFull, nullptr, 0, false, false, true, true, false },
	{ "sh4eb", superh_rules, superh_rule_count, cpus::superh::registers, 16, 15, 0, 4, 4, -1, 4, 0x7F00ull, 0xFFull, nullptr, 0, false, false, true, true, false },
	{ "sh2", superh_rules, superh_rule_count, cpus::superh::registers, 16, 15, 0, 4, 4, -1, 4, 0x7F00ull, 0xFFull, nullptr, 0, false, false, true, true, false },
	{ "sh2le", superh_rules, superh_rule_count, cpus::superh::registers, 16, 15, 0, 4, 4, -1, 4, 0x7F00ull, 0xFFull, nullptr, 0, false, false, true, true, false },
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

int32_t decompiler::described_argument ( const dcpu& cpu, int32_t index ) {

	if ( cpu.split && index >= cpu.split )
		return cpu.second_bank + index - cpu.split;

	return cpu.first_argument + index * ( cpu.argument_step ? cpu.argument_step : 1 );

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