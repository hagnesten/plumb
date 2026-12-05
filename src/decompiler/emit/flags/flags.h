#pragma once

#include "base/types/types.h"

namespace decompiler {

	extern bool logic_wrap;

	extern bool flow_casts;

	extern bool ghost_numbers;

	extern bool exits_inline;

	extern bool frame_deepest;

	extern bool implicit_narrow;

	extern bool split_selects;

	extern bool char_split;

	extern bool char_address;

	extern bool char_calls;

	extern bool vector_copies;

	extern bool byte_elements;

	extern bool void_needs_char;

	extern bool void_needs_char_params;

	extern bool return_exits;

	extern bool trim_crt;

	extern bool bare_callees;

	extern bool part_macros;

	extern bool simd_converts;

	extern bool ending_fall_first;

	extern bool call_pointers;

	extern bool case_styles;

	extern bool void_skips;

	extern bool signed_loads;

	extern bool skip_increments;

	extern bool cast_bounds;

	extern bool plain_stores;

	extern bool thread_names;

	extern bool offset_folds;

	extern bool round_trips;

	extern bool exact_reals;

	extern bool int_sources;

	extern bool unequal_falls;

	extern bool equal_falls;

	extern bool ordered_scales;

	extern bool tail_returns;

	extern bool args_names;

	extern bool plain_sources;

	extern bool known_names;

	extern bool win_structs;

	extern bool byte_indexes;

	extern bool void_params;

	extern bool signed_elements;

	extern bool local_suffixes;

	extern bool result_suffixes;

	extern bool keep_p_prefix;

	extern bool cast_hex;

	extern bool joined_returns;

	extern bool and_zero;

	extern bool arithmetic_elements;

	extern bool void_compares;

	extern bool pre_index_folds;

	extern bool big_fall_then;

	extern bool callee_param_types;

	extern bool cut_returns;

	extern bool cut_stops;

	extern bool plain_register_params;

	extern bool latch_conditions;

	extern bool pointer_arg_casts;

	extern bool unsigned_sum_compares;

	extern bool default_returns;

	extern bool guard_returns;

	extern int32_t guard_return_blocks;

	extern bool narrow_store_untruncate;

	extern bool single_wide_strings;

	extern bool short_fall_returns;

	extern bool forwarded_params;

	extern bool narrow_cast_suffix;

	extern bool pointer_tables;

	extern bool plain_pre_loads;

	extern bool bitwise_parens;

	extern bool ida_labels;

	extern bool part_macro_slots;

	extern bool signed_divisions;

	extern bool scalar_vector_returns;

	extern bool loop_follows;

	extern bool derived_int_args;

	extern bool strict_rotation;

	extern bool self_ands;

	extern bool call_sum_returns;

	extern bool exiting_falls_first;

	extern bool cast_index_access;

	extern bool indexed_typing;

	extern bool bare_do_bodies;

	extern bool param_increments;

	extern bool buffer_arrays;

	extern bool ida_typedefs;

	extern bool value_falls;

	extern bool signed_rights;

	extern bool unnamed_results;

	extern bool intrinsic_types;

	extern bool global_arrays;

	extern bool empty_then;

	extern bool api_types;

	extern bool double_pointees;

	extern bool low_writes;

	extern bool unsigned_bounds;

	extern bool anchored_globals;

	extern bool brace_before_else;

	extern bool power_hex;

	extern bool wide_negatives;

	extern bool void_equals;

	extern bool void_stores;

	extern bool derived_types;

	extern bool caller_hints;

	extern bool integer_stores;

	extern bool float_views;

	extern bool latch_continues;

	extern bool born_numbers;

	extern bool result_ghosts;

	extern bool expression_returns;

	extern bool plain_negatives;

	extern bool unsigned_results;

	extern bool step_carriers;

	extern bool default_cases;

	extern bool expand_strings;

	extern bool raw_float_copies;

	extern bool scalar_lanes;

	extern bool float_zero;

	extern bool chain_rest;

	extern bool defer_later;

	extern bool return_casts;

	extern bool return_var_casts;

	extern bool unsigned_narrow;

	extern bool bit_tests;

	extern bool base_first;

	extern bool inner_bases;

	extern bool folded_returns;

	extern bool widened_param_types;

	extern bool derived_unsigned;

	extern bool derived_widths;

	extern bool array_vars;

	extern bool array_memsets;

	extern bool shared_returns;

	extern bool fold_increments;

	extern bool wrapped_unsigned;

	extern bool mask_forms;

	extern bool latch_folds;

	extern bool inferred_unsigned;

	extern bool widen_assign;

	extern bool sext_products;

	extern bool collapse_casts;

	extern bool call_untruncate;

	extern bool store_untruncate;

	extern bool nested_loops;

	extern bool simd_types;

	extern bool plain_copies;

	extern bool shift_products;

	extern bool fall_then;

	extern bool zero_ranges;

	extern bool array_min_step;

	extern bool hex_divisors;

	extern bool indexed_arrays;

	extern bool bare_tests;

	extern bool fall_then_simple;

	extern bool fall_then_signs;

	extern bool fall_returns_first;

	extern bool else_returns;

	extern bool keep_step_order;

	extern bool literal_floats;

	extern bool ida_reals;

	extern bool abs_masks;

	extern bool wide_internal_args;

	extern bool early_returns;

	extern bool widened_halves;

	extern bool void_arithmetic;

	extern bool diamond_ternary;

	extern bool guarded_loops;

	extern bool pass_typed;

	extern bool callee_shapes;

	extern bool element_flavors;

	extern bool typed_locals;

	extern bool pointer_compares;

	extern bool pointer_steps;

	extern bool char_locals;

	extern bool untype_passed;

	extern bool detect_bools;

	extern bool flow_typing;

	extern bool flow_seeded_only;

	extern bool flow_calls;

	extern bool flow_loads;

	extern bool flow_index;

	extern bool last_call_names;

	extern bool zero_widened_vars;

	extern bool stored_truncations;

	extern bool wide_copies;

	extern bool ordered_truncations;

	extern bool wide_masks;

	extern bool typed_call_loads;

	extern bool nested_structs;

	extern bool callee_pointers;

	extern bool register_fastcalls;

	extern bool typed_slot_calls;

	extern bool typed_slot_args;

	extern bool raw_selectors;

	extern bool returned_tests;

	extern bool role_params;

	extern bool call_elements;

	extern bool derived_named_results;

	extern bool derived_named_params;

	extern bool derived_named_locals;

	extern bool element_returns;

	extern bool loaded_params;

	extern bool unsigned_call_truncations;

	extern bool unsigned_expr_truncations;

	extern bool widened_truncations;

	extern bool typed_wide_literals;

	extern bool round_trip_casts;
	extern bool split_fall_first;
	extern bool plain_register_args;
	extern bool ex_suffixes;
	extern bool tail_falls_first;
	extern bool kept_pointee_const;
	extern bool raw_byte_selectors;
	extern bool unsigned_minus_one;
	extern bool unsigned_masks;
	extern bool global_arg_casts;
	extern bool entered_guards;
	extern bool interlocked_constants;
	extern bool teb_types;

}