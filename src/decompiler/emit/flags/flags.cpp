#include "decompiler/emit/flags/flags.h"

bool decompiler::logic_wrap = true;

bool decompiler::flow_casts = true;

bool decompiler::ghost_numbers = true;

bool decompiler::exits_inline = true;

bool decompiler::frame_deepest = true;

bool decompiler::implicit_narrow = true;

bool decompiler::split_selects = true;

bool decompiler::char_split = true;

bool decompiler::char_address = true;

bool decompiler::char_calls = true;

bool decompiler::vector_copies = true;

bool decompiler::byte_elements = true;

bool decompiler::void_needs_char = true;

bool decompiler::void_needs_char_params = false;

bool decompiler::return_exits = true;

bool decompiler::trim_crt = true;
bool decompiler::bare_callees = true;
bool decompiler::part_macros = true;
bool decompiler::simd_converts = true;
bool decompiler::ending_fall_first = true;
bool decompiler::call_pointers = true;
bool decompiler::case_styles = true;
bool decompiler::void_skips = true;
bool decompiler::signed_loads = true;
bool decompiler::skip_increments = true;
bool decompiler::cast_bounds = true;
bool decompiler::plain_stores = true;
bool decompiler::thread_names = true;
bool decompiler::offset_folds = true;
bool decompiler::round_trips = true;
bool decompiler::exact_reals = true;
bool decompiler::int_sources = true;
bool decompiler::unequal_falls = true;
bool decompiler::equal_falls = true;
bool decompiler::ordered_scales = true;
bool decompiler::tail_returns = true;
bool decompiler::args_names = true;
bool decompiler::plain_sources = true;
bool decompiler::known_names = true;
bool decompiler::win_structs = true;
bool decompiler::byte_indexes = true;
bool decompiler::void_params = true;
bool decompiler::signed_elements = true;
bool decompiler::local_suffixes = false;
bool decompiler::result_suffixes = false;
bool decompiler::keep_p_prefix = true;
bool decompiler::cast_hex = true;
bool decompiler::joined_returns = true;
bool decompiler::and_zero = true;
bool decompiler::arithmetic_elements = false;
bool decompiler::void_compares = true;
bool decompiler::pre_index_folds = true;
bool decompiler::big_fall_then = true;
bool decompiler::callee_param_types = true;
bool decompiler::cut_returns = true;
bool decompiler::cut_stops = true;
bool decompiler::plain_register_params = true;
bool decompiler::latch_conditions = true;
bool decompiler::pointer_arg_casts = true;
bool decompiler::unsigned_sum_compares = true;
bool decompiler::default_returns = true;
bool decompiler::guard_returns = true;
int32_t decompiler::guard_return_blocks = 40;
bool decompiler::narrow_store_untruncate = true;
bool decompiler::single_wide_strings = true;
bool decompiler::short_fall_returns = true;
bool decompiler::forwarded_params = true;
bool decompiler::narrow_cast_suffix = true;
bool decompiler::pointer_tables = true;
bool decompiler::plain_pre_loads = true;
bool decompiler::bitwise_parens = true;
bool decompiler::ida_labels = true;
bool decompiler::part_macro_slots = true;
bool decompiler::signed_divisions = true;
bool decompiler::scalar_vector_returns = true;
bool decompiler::loop_follows = true;
bool decompiler::derived_int_args = true;
bool decompiler::strict_rotation = true;
bool decompiler::self_ands = true;
bool decompiler::call_sum_returns = true;
bool decompiler::exiting_falls_first = true;
bool decompiler::cast_index_access = true;
bool decompiler::indexed_typing = true;
bool decompiler::bare_do_bodies = true;
bool decompiler::param_increments = true;
bool decompiler::buffer_arrays = true;
bool decompiler::ida_typedefs = true;
bool decompiler::value_falls = true;
bool decompiler::signed_rights = true;

bool decompiler::unnamed_results = true;

bool decompiler::intrinsic_types = true;

bool decompiler::global_arrays = true;

bool decompiler::empty_then = true;

bool decompiler::api_types = true;

bool decompiler::double_pointees = true;

bool decompiler::low_writes = true;

bool decompiler::unsigned_bounds = true;

bool decompiler::anchored_globals = true;

bool decompiler::brace_before_else = true;

bool decompiler::power_hex = true;

bool decompiler::wide_negatives = true;

bool decompiler::void_equals = true;

bool decompiler::void_stores = true;

bool decompiler::derived_types = true;
bool decompiler::caller_hints = false;

bool decompiler::integer_stores = true;

bool decompiler::float_views = true;

bool decompiler::latch_continues = true;

bool decompiler::born_numbers = true;

bool decompiler::result_ghosts = true;

bool decompiler::expression_returns = true;

bool decompiler::plain_negatives = true;

bool decompiler::unsigned_results = true;

bool decompiler::step_carriers = true;

bool decompiler::default_cases = true;

bool decompiler::expand_strings = true;

bool decompiler::raw_float_copies = true;

bool decompiler::scalar_lanes = true;

bool decompiler::float_zero = true;

bool decompiler::chain_rest = true;

bool decompiler::defer_later = true;

bool decompiler::return_casts = true;

bool decompiler::return_var_casts = false;

bool decompiler::unsigned_narrow = true;

bool decompiler::bit_tests = true;

bool decompiler::base_first = true;

bool decompiler::inner_bases = true;

bool decompiler::folded_returns = true;

bool decompiler::widened_param_types = true;

bool decompiler::derived_unsigned = true;

bool decompiler::derived_widths = true;

bool decompiler::array_vars = true;

bool decompiler::array_memsets = true;

bool decompiler::shared_returns = true;

bool decompiler::fold_increments = true;

bool decompiler::wrapped_unsigned = true;

bool decompiler::mask_forms = true;

bool decompiler::latch_folds = true;

bool decompiler::inferred_unsigned = true;

bool decompiler::widen_assign = true;

bool decompiler::sext_products = true;

bool decompiler::collapse_casts = true;

bool decompiler::call_untruncate = true;

bool decompiler::store_untruncate = true;

bool decompiler::nested_loops = true;

bool decompiler::simd_types = true;

bool decompiler::plain_copies = true;

bool decompiler::shift_products = true;

bool decompiler::fall_then = true;

bool decompiler::zero_ranges = true;

bool decompiler::array_min_step = true;

bool decompiler::hex_divisors = true;

bool decompiler::indexed_arrays = true;

bool decompiler::bare_tests = true;

bool decompiler::fall_then_simple = true;

bool decompiler::fall_then_signs = true;

bool decompiler::fall_returns_first = true;

bool decompiler::else_returns = true;

bool decompiler::keep_step_order = true;

bool decompiler::literal_floats = true;

bool decompiler::ida_reals = true;

bool decompiler::abs_masks = true;

bool decompiler::wide_internal_args = true;

bool decompiler::early_returns = true;

bool decompiler::widened_halves = true;

bool decompiler::void_arithmetic = true;

bool decompiler::diamond_ternary = false;

bool decompiler::guarded_loops = true;

bool decompiler::pass_typed = true;

bool decompiler::callee_shapes = true;

bool decompiler::element_flavors = true;

bool decompiler::typed_locals = true;

bool decompiler::pointer_compares = true;

bool decompiler::pointer_steps = true;

bool decompiler::char_locals = true;

bool decompiler::untype_passed = true;

bool decompiler::detect_bools = true;

bool decompiler::flow_typing = true;

bool decompiler::flow_seeded_only = true;

bool decompiler::flow_calls = true;

bool decompiler::flow_loads = true;

bool decompiler::flow_index = true;

bool decompiler::last_call_names = true;

bool decompiler::zero_widened_vars = true;

bool decompiler::stored_truncations = true;

bool decompiler::wide_copies = true;

bool decompiler::ordered_truncations = true;

bool decompiler::wide_masks = true;

bool decompiler::typed_call_loads = true;

bool decompiler::nested_structs = true;

bool decompiler::callee_pointers = true;

bool decompiler::register_fastcalls = true;

bool decompiler::typed_slot_calls = true;

bool decompiler::typed_slot_args = true;

bool decompiler::raw_selectors = true;

bool decompiler::returned_tests = true;

bool decompiler::role_params = true;

bool decompiler::call_elements = true;

bool decompiler::derived_named_results = true;

bool decompiler::derived_named_params = true;

bool decompiler::derived_named_locals = true;

bool decompiler::element_returns = true;

bool decompiler::loaded_params = true;

bool decompiler::unsigned_call_truncations = true;

bool decompiler::unsigned_expr_truncations = true;

bool decompiler::widened_truncations = true;

bool decompiler::typed_wide_literals = true;

bool decompiler::round_trip_casts = true;

bool decompiler::split_fall_first = true;

bool decompiler::plain_register_args = true;

bool decompiler::ex_suffixes = true;

bool decompiler::tail_falls_first = true;

bool decompiler::kept_pointee_const = true;

bool decompiler::raw_byte_selectors = true;

bool decompiler::unsigned_minus_one = true;

bool decompiler::unsigned_masks = true;

bool decompiler::global_arg_casts = true;

bool decompiler::entered_guards = true;

bool decompiler::interlocked_constants = true;

bool decompiler::teb_types = true;