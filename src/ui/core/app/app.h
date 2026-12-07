#pragma once

#include "render/gpu/gpu.h"
#include "render/canvas/canvas.h"
#include "loader/binary/binary.h"
#include "loader/firmware/options/options.h"
#include "loader/dwarf/model/model.h"
#include "loader/idb/model/model.h"
#include "analysis/database/database.h"
#include "analysis/signatures/signatures.h"
#include "decompiler/output/output.h"
#include "decompiler/prototypes/prototypes.h"
#include "decompiler/namer/namer.h"
#include "decompiler/cache/cache.h"
#include "decompiler/decompile/decompile.h"
#include "decompiler/apis/apis.h"
#include "decompiler/literals/literals.h"
#include "script/engine/engine.h"
#include "ui/style/metrics/metrics.h"
#include "ui/panels/manifold/manifold.h"
#include "debugger/control/session/session.h"
#include "debugger/target/modules/modules.h"
#include "debugger/target/regions/regions.h"
#include "debugger/traps/hardware/hardware.h"
#include "debugger/taps/writers/writers.h"
#include "debugger/taps/calls/calls.h"
#include "debugger/taps/invoke/invoke.h"
#include "debugger/patches/runtime/runtime.h"
#include "wire/protocol/protocol.h"
#include "wire/replay/replay.h"
#include "wire/crypt/automatic/automatic.h"
#include "assets/model/model.h"
#include "assets/decode/decode.h"
#include "assets/vmdl/vmdl.h"
#include "assets/source2/source2.h"
#include "assets/resource/resource.h"
#include "assets/texture/texture.h"
#include "assets/items/items.h"
#include "assets/anim/anim.h"
#include "assets/vmat/vmat.h"
#include "assets/audio/vsnd/vsnd.h"
#include "assets/panorama/panorama.h"
#include "assets/particle_sim/particle_sim.h"
#include "assets/particle_effect/particle_effect.h"
#include "assets/particle_schema/particle_schema.h"
#include "platform/audio/audio.h"
#include "render/camera/camera.h"
#include "wire/crypt/routines/routines.h"
#include "debugger/taps/arguments/arguments.h"
#include "gauge/scan/scan.h"
#include "gauge/pointers/pointers.h"
#include "gauge/watch/watch.h"
#include "gauge/process/process.h"
#include "fitting/model/model.h"
#include "fitting/snapshots/snapshots.h"
#include "procinfo/model/model.h"
#include "inspect/report/report.h"
#include "decompiler/interproc/store/store.h"
#include "decompiler/interproc/hints/hints.h"
#include "analysis/diff/lines/lines.h"
#include "ui/tools/analysis/sources/sources.h"
#include "ui/tools/editing/items/items.h"
#include "inspect/rules/rules.h"
#include "ui/core/status/status.h"
#include "analysis/drivers/report/report.h"
#include "wire/capture/model/model.h"
#include "wire/capture/diff/diff.h"
#include "wire/decode/tree/tree.h"
#include "wire/schema/model/model.h"
#include "loader/pe_resources/pe_resources.h"
#include "base/text/text.h"
#include "base/writer/writer.h"
#include "base/list/list.h"

namespace json {

	struct value;

	class writer;

}

namespace ui {

#if defined ( _WIN32 )
	inline constexpr const wchar_t* platform_debug_note = L"Only Windows executables and DLLs can be debugged.";
#else
	inline constexpr const wchar_t* platform_debug_note = L"Only Linux ELF programs can be debugged on this system.";
#endif

	enum class hit : int32_t {

		NONE,
		CLIENT,
		CAPTION,
		MAXIMIZE,

	};

	enum class request : int32_t {

		NONE,
		MINIMIZE,
		MAXIMIZE,
		CLOSE,
		OPEN,
		COMPARE,
		SCRIPT,
		FULLSCREEN,
		WINDOWED,
		OPEN_ARCHIVE,

	};

	enum class pointer : int32_t {

		ARROW,
		TEXT,
		HAND,
		SIZE_WE,
		SIZE_NS,

	};

	enum class view : int32_t {

		LISTING,
		GRAPH,
		PSEUDOCODE,
		HEX,
		HEADERS,
		CALLS,
		MEMORY,
		GAUGE,
		PROCESS,
		DEBUGGER,
		DIFF,
		WIRE,
		TAP,
		ASSETS,
		PARTICLE_EDITOR,
		COUNT,

	};

	enum class panel : int32_t {

		FUNCTIONS,
		IMPORTS,
		EXPORTS,
		STRINGS,
		SECTIONS,
		CLASSES,
		STRUCTS,
		REFERENCES,
		SEARCH,
		NOTES,
		COMPARE,
		INSPECTOR,
		COUNT,

	};

	enum class tone : int32_t {

		BASE,
		PANEL,
		RAISED,
		SUNKEN,
		TITLE,
		LINE,
		LINE_STRONG,
		INK,
		INK_SOFT,
		INK_FAINT,
		ACCENT,
		ACCENT_SOFT,
		ACCENT_INK,
		SELECT,
		SELECT_LINE,
		HOVER,
		PRESS,
		SHADOW,
		ADDRESS,
		BYTES,
		LABEL,
		MNEMONIC,
		NUMBER,
		STRING,
		NAME,
		COMMENT,
		CODE_BAND,
		DATA_BAND,
		CONST_BAND,
		EMPTY_BAND,
		HEADER_BAND,
		DANGER,
		SUCCESS,
		WARNING,
		KEYWORD,
		CONTROL,
		TYPE,
		FUNCTION,
		LOCAL,
		PARAMETER,
		GLOBAL,
		OPERATOR,
		REGISTER,
		IMPORT,
		GUIDE,
		COUNT,

	};

	enum class command : int32_t {

		OPEN,
		SAVE_PROJECT,
		UNDO,
		REDO,
		CLOSE,
		EXIT,
		COPY,
		GO_ADDRESS,
		GO_ENTRY,
		BACK,
		FORWARD,
		NEXT_SECTION,
		PREVIOUS_SECTION,
		FIND,
		PALETTE,
		VIEW_LISTING,
		VIEW_PSEUDOCODE,
		VIEW_HEX,
		VIEW_HEADERS,
		SWAP_VIEW,
		TOGGLE_GRAPH,
		SPLIT,
		CLOSE_TAB,
		NEXT_TAB,
		SHOW_FUNCTIONS,
		SHOW_IMPORTS,
		SHOW_EXPORTS,
		SHOW_STRINGS,
		SHOW_SECTIONS,
		SHOW_CLASSES,
		SHOW_STRUCTS,
		SHOW_REFERENCES,
		SHOW_SEARCH,
		TOGGLE_BROWSER,
		TOGGLE_INSPECTOR,
		TOGGLE_OUTPUT,
		RESET_LAYOUT,
		THEME,
		FOLLOW,
		RENAME,
		COMMENT,
		SET_TYPE,
		STRUCT_FROM_VAR,
		BOOKMARK,
		NUMBER_RADIX,
		NUMBER_CHAR,
		NUMBER_BINARY,
		NUMBER_FLOAT,
		NUMBER_RESET,
		MAKE_SIGNATURE,
		FIND_SIGNATURE,
		COPY_FUNCTION,
		SEARCH_ALL,
		ASSEMBLE,
		PATCH_BYTES,
		REVERT_PATCH,
		EXPORT_PATCHED,
		XOR_DECODE,
		VIEW_CALLS,
		EXPORT_CLASSES,
		TOGGLE_BYTES,
		TOGGLE_AUTOSAVE,
		TOGGLE_SPACING,
		TOGGLE_TERNARY,
		DEBUG_RUN,
		DEBUG_STEP_INTO,
		DEBUG_STEP_OVER,
		DEBUG_PAUSE,
		DEBUG_STOP,
		DEBUG_BREAKPOINT,
		SHORTCUTS,
		ABOUT,
		NOTE,
		SHOW_NOTES,
		EXPORT_REPORT,
		LEARN_LIBRARY,
		COMPARE_FILE,
		DEBUG_COVERAGE,
		DEBUG_WATCH,
		DEBUG_CONDITION,
		EMULATE,
		HIDE_CASTS,
		COLLAPSE_LOCALS,
		NAME_VIRTUALS,
		INDEX_POINTERS,
		SETTINGS,
		COLORS,
		RUN_SCRIPT,
		RERUN_SCRIPT,
		DEBUG_ATTACH,
		DEBUG_DETACH,
		DEBUG_STEP_OUT,
		DEBUG_RUN_TO,
		DEBUG_HARDWARE,
		DEBUG_COMMAND_LINE,
		UNDO_HISTORY,
		VIEW_MEMORY,
		EXPORT_IDC,
		EXPORT_GHIDRA,
		IMPORT_NAMES,
		EXPORT_STRUCTS,
		LOAD_RAW,
		LOAD_HEADER,
		VIEW_GAUGE,
		VIEW_PROCESS,
		VIEW_DEBUGGER,
		VIEW_DIFF,
		VIEW_WIRE,
		VIEW_TAP,
		TAP_ADDRESS,
		RUN_SCRIPT_INTERPRETED,
		VIEW_ASSETS,
		OPEN_ARCHIVE,
		VIEW_PARTICLE_EDITOR,
		COUNT,

	};

	enum class dock_side : int32_t {

		LEFT,
		RIGHT,
		BOTTOM,

	};

	enum class line_kind : int32_t {

		BANNER,
		BLANK,
		LABEL,
		CODE,
		DATA,
		STRING,
		POINTER,
		EMPTY,
		FUNCTION,
		END,
		ALIGN,
		TABLE,
		CHUNK,
		VTABLE,
		REMARK,
		ITEM,

	};

	enum class log_kind : int32_t {

		INFO,
		GOOD,
		WARN,
		FAIL,

	};

	struct widget {

		uint64_t id = 0;
		float hover = 0.0f;
		float press = 0.0f;
		float value = 0.0f;
		uint32_t seen = 0;

	};

	struct hit_rect {

		uint64_t id;
		math::rect area;
		hit kind;

	};

	struct script_context;

	struct header_row;

	struct sample_token {

		const wchar_t* text;
		tone kind;

	};

	struct field {

		wchar_t text [ 256 ] = { };
		int32_t length = 0;
		int32_t caret = 0;
		int32_t anchor = 0;
		float scroll = 0.0f;
		uint32_t revision = 0;

	};

	struct wire_columns {

		float index = 0.0f;
		float compare = 0.0f;
		float time = 0.0f;
		float dir = 0.0f;
		float call = 0.0f;
		float socket = 0.0f;
		float size = 0.0f;
		float format = 0.0f;
		float total = 0.0f;

	};

	struct scroller {

		float offset = 0.0f;
		float target = 0.0f;
		float limit = 0.0f;
		float shown = 0.0f;

	};

	struct line_item {

		uint64_t first_row = 0;
		uint64_t address = 0;
		uint64_t size = 0;
		uint32_t rows = 1;
		int32_t ref = -1;
		line_kind kind = line_kind::BLANK;
		uint8_t stride = 8;
		uint16_t section = 0;
		bool function = false;

	};

	struct log_line {

		log_kind kind = log_kind::INFO;
		base::text text;
		double time = 0.0;
		int32_t rows = 1;
		int32_t columns = 0;

	};

	enum class jump_kind : int32_t {

		COMMAND,
		FUNCTION,
		IMPORT,
		EXPORT,
		NAME,
		STRUCT,
		BOOKMARK,
		NOTE,
		COMMENT,
		STRING,

	};

	struct palette_entry {

		command action = command::COUNT;
		int32_t score = 0;
		int32_t function = -1;
		jump_kind kind = jump_kind::COMMAND;
		uint64_t address = 0;
		int32_t index = -1;

	};

	struct view_state {

		scroller listing_scroll;
		uint64_t cursor_row = 0;
		float cursor_y = 0.0f;
		uint64_t cursor_address = 0;
		bool cursor_ready = false;
		uint64_t select_anchor = 0;
		int32_t caret_col = 0;
		int32_t anchor_col = 0;
		bool selecting = false;
		bool ranged = false;
		uint64_t row_for = ~0ull;
		uint32_t row_build = 0;
		int32_t code_anchor = 0;
		int32_t code_col = 0;
		int32_t code_anchor_col = 0;
		bool code_selecting = false;
		bool code_ranged = false;
		int32_t code_token = -1;
		uint64_t code_seen = 0;
		uint64_t code_pc_seen = 0;
		uint32_t code_seen_revision = 0;
		scroller code_side;
		scroller hex_scroll;
		uint64_t hex_cursor = 0;
		uint64_t hex_anchor = 0;
		int32_t hex_nibble = 0;
		bool hex_selecting = false;
		scroller headers_scroll;
		scroller code_scroll;
		int32_t code_line = 0;
		float code_y = 0.0f;
		bool code_ready = false;
		uint64_t function = 0;
		float graph_x = 0.0f;
		float graph_y = 0.0f;
		float graph_zoom = 1.0f;
		float graph_tx = 0.0f;
		float graph_ty = 0.0f;
		float graph_tzoom = 1.0f;
		uint64_t graph_function = 0;
		int32_t graph_block = 0;
		bool graph_ready = false;
		bool dragging = false;
		math::vec2 drag_from;
		math::vec2 drag_origin;
		base::list < uint64_t > back_stack;
		base::list < uint64_t > forward_stack;

	};

	struct document {

		bool used = false;
		view kind = view::LISTING;
		uint32_t serial = 0;
		view_state state;

	};

	struct pane {

		int32_t tabs [ 16 ] = { };
		int32_t count = 0;
		int32_t active = 0;
		math::rect area;
		math::rect strip;
		math::rect body;

	};

	struct user_name {

		uint64_t address = 0;
		base::text text;

	};

	struct local_entry {

		uint64_t function = 0;
		base::text key;
		base::text name;
		base::text type;

	};

	struct user_field {

		int32_t offset = 0;
		int32_t size = 0;
		base::text name;
		base::text type;

	};

	struct user_struct {

		base::text name;
		base::list < user_field > fields;

	};

	struct user_constant {

		uint64_t value = 0;
		uint64_t mask = 0;
		base::text name;

	};

	struct user_enum {

		base::text name;
		uint32_t width = 0;
		bool bitfield = false;
		base::list < user_constant > members;

	};

	struct user_type {

		uint32_t ordinal = 0;
		base::text name;
		base::text text;

	};

	constexpr int32_t enum_rows = 0x40000000;

	constexpr int32_t type_rows = 0x60000000;

	struct fit_row {

		int32_t owner = -1;
		int32_t node = -1;
		int32_t depth = 0;
		int32_t entry = -1;
		int32_t offset = 0;
		int32_t size = 0;
		uint64_t address = 0;

	};

	struct fit_block {

		uint64_t base = 0;
		base::list < uint8_t > data;
		bool ok = false;

	};

	struct change_mark {

		uint64_t address = 0;
		uint64_t hash = 0;
		double at = -10.0;

	};

	struct diff_row {

		int32_t here = -1;
		int32_t there = -1;
		uint8_t state = 0;
		uint8_t how = 0;
		float score = 0.0f;

	};

	struct search_hit {

		uint64_t address = 0;
		uint32_t length = 0;
		base::text note;

	};

	struct patched_byte {

		uint64_t offset = 0;
		uint8_t original = 0;
		uint8_t value = 0;

	};

	struct stack_text {

		uint64_t address = 0;
		base::text text;

	};

	struct call_node {

		uint64_t address = 0;
		int32_t column = 0;
		int32_t parent = -1;
		bool data = false;
		math::rect box;

	};

	struct token_run {

		int32_t start = 0;
		int32_t length = 0;
		tone color = tone::INK;
		uint64_t target = 0;

	};

	struct row_line {

		wchar_t text [ 400 ];
		int32_t length = 0;
		token_run runs [ 64 ];
		uint8_t strong [ 64 ];
		int32_t count = 0;
		uint64_t address = 0;
		line_kind kind = line_kind::BLANK;
		bool decor = false;
		bool instruction = false;

		void clear ( ) {

			length = 0;
			count = 0;
			text [ 0 ] = 0;
			address = 0;
			kind = line_kind::BLANK;
			decor = false;
			instruction = false;

		}

		void pad ( int32_t column ) {

			while ( length < column && length < 398 )
				text [ length++ ] = L' ';

			text [ length ] = 0;

		}

		void put ( const wchar_t* value, tone color, uint64_t target = 0, bool bold = false ) {

			int32_t start = length;

			for ( const wchar_t* at = value; *at && length < 398; at++ )
				text [ length++ ] = *at;

			text [ length ] = 0;

			if ( length > start && count < 64 ) {

				token_run& run = runs [ count ];

				run.start = start;
				run.length = length - start;
				run.color = color;
				run.target = target;
				strong [ count ] = bold ? 1 : 0;
				count++;

			}

		}

		void put_at ( int32_t column, const wchar_t* value, tone color, uint64_t target = 0, bool bold = false ) {

			pad ( column );
			put ( value, color, target, bold );

		}

		int32_t run_at ( int32_t column ) const {

			for ( int32_t i = 0; i < count; i++ ) {

				if ( column >= runs [ i ].start && column < runs [ i ].start + runs [ i ].length )
					return i;

			}

			return -1;

		}

	};

	struct row_columns {

		int32_t digits = 16;
		int32_t code = 18;
		int32_t mnemonic = 24;
		int32_t operands = 32;
		int32_t note = 76;
		bool bytes = false;

	};

	uint64_t make_id ( const char* name, int64_t index = 0 );

	bool word_bounds ( const wchar_t* text, int32_t length, int32_t column, int32_t& from, int32_t& to );

	int32_t step_caret ( const wchar_t* text, int32_t length, int32_t column, bool right, bool word );

	class app {

	public:

		struct library_entry {

			uint64_t key = 0;
			base::text name;

		};

		bool setup ( render::gpu* device, void* window_handle );

		void rebuild_gpu ( render::gpu* device );

		void shutdown ( );

		void resize ( int32_t width_px, int32_t height_px, float dpi_scale );

		void frame ( double seconds );

		bool busy ( ) const;

		double wake_after ( ) const;

		bool view_shown ( view kind ) const;

		bool gauge_frozen ( ) const;

		void mouse_move ( float x, float y );

		void mouse_button ( int32_t button, bool down );

		void mouse_leave ( );

		void mouse_wheel ( float steps, bool horizontal, bool control = false );

		void key ( uint32_t code, bool control, bool shift, bool alt );

	void key_release ( uint32_t code );

	void release_keys ( );

		void character ( wchar_t value );

		hit hit_test ( float x, float y ) const;

		request take_request ( );

		pointer cursor ( ) const;

		void set_maximized ( bool value );

		void set_focus ( bool value );

		bool open_file ( const wchar_t* path );

		void close_file ( );

		void run ( command action );

		void set_theme ( bool light );

		bool can_close ( );

		void load_settings ( );

		void save_settings ( );

		void log ( log_kind kind, const wchar_t* text );

		bool run_script_file ( const wchar_t* path, base::list < wchar_t >* capture );

		bool run_script_text ( const wchar_t* source, const wchar_t* label, base::list < wchar_t >* capture );

		bool run_python_text ( const wchar_t* source, const wchar_t* label, base::list < wchar_t >* capture );

		bool run_idc_text ( const wchar_t* source, const wchar_t* label, base::list < wchar_t >* capture );

		void open_path_prompt ( request kind );

		bool script_call ( script::engine& owner, const wchar_t* name, const script::value* args, int32_t count, script::value& result );

		bool script_control ( script_context& call );

		bool script_core ( script_context& call );

		bool script_data ( script_context& call );

		bool script_code ( script_context& call );

		bool script_structs ( script_context& call );

		bool script_tools ( script_context& call );

		void script_print ( const wchar_t* text );

		void script_touch ( );

		void script_changed ( panel which );

		base::text last_script;
		bool script_jit = true;
		bool script_skip_jit = false;
		bool script_no_jit = false;
		base::list < wchar_t >* script_capture = nullptr;
		bool script_touched = false;
		bool script_echo = false;
		decompiler::derived_store derived_types;
		decompiler::hint_store caller_types;
		uint32_t derived_revision = ~0u;
		double derive_deadline = 0.0;
		int32_t script_lines = 0;

		void analysis_finished ( );

		bool symbol_name ( uint64_t address, bool code, wchar_t* out, int32_t room ) const;

		const wchar_t* data_prefix ( uint64_t address ) const;

		bool api_data_name ( uint64_t address, wchar_t* out, int32_t room ) const;

		uint64_t traced_address ( uint64_t call, int32_t family ) const;

		void build_api_names ( );

		void build_callback_names ( );

		void import_call_sites ( uint64_t slot, base::list < uint64_t >& out ) const;

		const wchar_t* callback_role ( uint64_t function ) const;

		static const user_name* named_at ( const base::list < user_name >& items, uint64_t address );

		bool number_text ( uint64_t at, uint64_t raw, uint8_t size, wchar_t* out, int32_t room ) const;

		const local_entry* local_for ( uint64_t function, const wchar_t* key ) const;

		const wchar_t* prototype_for ( uint64_t function ) const;

		void compose_row ( uint64_t row, const row_columns& cols, row_line& out ) const;

		row_columns listing_columns ( float width, float adv ) const;

		bool listing_selection ( base::list < wchar_t >& out ) const;

		bool code_selection ( base::list < wchar_t >& out ) const;

		uint64_t reference_subject ( ) const;

		bool is_breakpoint ( uint64_t address ) const;

		void sync_breakpoints ( );

		void toggle_breakpoint ( uint64_t address );

		void poll_debugger ( );

		void sync_panes ( uint64_t address );

		void serialize_project ( base::list < char >& out ) const;

		void project_beside ( base::writer& out ) const;

		bool project_ours ( const wchar_t* path ) const;

		void apply_project ( const char* data );

		void remember_undo ( );

		void undo ( bool forward );

		void changed ( );

		bool confirm_discard ( int32_t next, const wchar_t* path );

		void finish_discard ( bool save );

		void cancel_discard ( );

		int32_t struct_named ( const wchar_t* name ) const;

		int32_t struct_size ( int32_t index ) const;

		bool add_field ( int32_t index, int32_t offset, const wchar_t* name, const wchar_t* type );

		const wchar_t* comment_at ( uint64_t address ) const;

		wchar_t code_number_form ( uint64_t address, int64_t value, int32_t occurrence ) const;

		bool code_field ( int32_t& index, int32_t& offset ) const;

		bool known_type ( const decompiler::c_type& shape, base::writer& problem ) const;

		void open_struct_prompt ( int32_t mode, int32_t index, int32_t offset, const wchar_t* fill );

		bool apply_struct_prompt ( const wchar_t* text );

		void function_name ( int32_t index, wchar_t* out, int32_t room ) const;

		bool callback_name ( uint64_t start, wchar_t* out, int32_t room ) const;

		int32_t string_at ( uint64_t address ) const;

		bool indirect_note ( const x86::instruction& ins, base::writer& out ) const;

		bool parse_address ( const wchar_t* text, uint64_t& result ) const;

		int32_t patch_index ( uint64_t offset ) const;

		bool is_patched ( uint64_t address, int32_t length ) const;

		void set_byte ( uint64_t offset, uint8_t value );

		bool patch_bytes ( uint64_t address, const uint8_t* bytes, int32_t count );

		bool patch_text ( uint64_t address, const wchar_t* text );

		void revert_patch ( uint64_t address );

		void reanalyze ( );

		void export_patched ( );

		bool assemble_at ( uint64_t address, const wchar_t* text );

		uint64_t patch_target ( ) const;

		const wchar_t* stack_string ( uint64_t address ) const;

		void xor_decode ( uint64_t address, const wchar_t* spec );

		void load_raw ( const wchar_t* text );

		void raw_prompt_text ( wchar_t* out, int32_t room ) const;

		void search_everything ( const wchar_t* query );

		bool run_query ( const wchar_t* text );

		bool compare_with ( const wchar_t* path );

		void open_diff ( int32_t row );

		bool gauge_attach ( uint32_t id, const wchar_t* name );

	void tap_start ( uint64_t address, int32_t size );

	void snap_capture ( uint64_t address, int32_t length );
	void trace_capture ( uint64_t rva, const wchar_t* name );
	void call_capture ( uint64_t rva, uint64_t pointer, const wchar_t* rest );
	void protocol_capture ( const wchar_t* path, const wchar_t* target );
	void decrypt_capture ( const wchar_t* path, const wchar_t* keys );
	void assets_capture ( const wchar_t* path, int32_t index );
	void assets_capture_entry ( const wchar_t* path, const wchar_t* entry );
	void assets_capture_skin ( const wchar_t* name );
	void assets_open_picked ( const wchar_t* path );

	void assets_export_gltf ( );

	void show_particle_editor ( );

	bool editor_open_entry ( int32_t entry );

	bool editor_add_module ( const wchar_t* name );

		void close_compare ( );

		void other_name ( int32_t index, wchar_t* out, int32_t room ) const;

		bool is_covered ( uint64_t address ) const;

		void start_debugging ( bool record );

		bool debuggable ( ) const;

		bool attach_debugger ( const wchar_t* text );

		bool set_hardware_point ( uint64_t address, const wchar_t* text );

		void sync_hardware ( );

		void merge_coverage ( );

		bool evaluate_watch ( const wchar_t* text, uint64_t& value ) const;

		bool return_site ( uint64_t runtime, uint64_t& local ) const;

		bool emulate_function ( uint64_t address, const wchar_t* setup, base::list < wchar_t >* report );

		void learn_library ( );

		void apply_library ( );

		void apply_driver ( );
		int32_t apply_syscalls ( );

		void read_library ( base::list < library_entry >& out ) const;

		void library_file ( base::writer& out ) const;

		bool meaningful_name ( int32_t index, wchar_t* name, int32_t room ) const;

		const wchar_t* learned_name ( uint64_t address ) const;

		int32_t serve_mcp ( );

		void mcp_message ( const json::value& message, json::writer& reply );

		bool mcp_call ( const char* name, const json::value* args, base::list < wchar_t >& out );

		bool mcp_address ( const json::value* args, const char* key, uint64_t& address, base::writer& problem ) const;

		void mcp_disassemble ( uint64_t address, int32_t count, uint64_t limit, base::list < wchar_t >& out ) const;

		void export_classes ( );

		void export_report ( );

		void export_idc ( );

		void export_structs ( );

		void export_ghidra ( );

		int32_t import_names ( const wchar_t* path );

		bool load_header ( const wchar_t* path, const base::list < base::text >& folders, base::writer& summary );

		int32_t import_idc ( const wchar_t* text, const wchar_t* path );

		int32_t import_ghidra ( const wchar_t* text, const wchar_t* path );

		bool import_note ( base::list < user_name >& list, uint64_t address, const wchar_t* text );

		bool open_ida_database ( const wchar_t* path, loader::idb::database& data, base::writer& binary );

		int32_t apply_ida_database ( const loader::idb::database& data, const wchar_t* path );

		int32_t import_ida_database ( const wchar_t* path );

		void list_ida_database ( const loader::idb::database& data );

		int32_t apply_ida_enums ( const loader::idb::database& data );

		int32_t apply_ida_types ( const loader::idb::database& data );

		int32_t apply_ida_segments ( const loader::idb::database& data, uint64_t delta, int32_t& sections_added );

		int32_t apply_ida_tails ( const loader::idb::database& data, uint64_t delta );

		int32_t apply_ida_lines ( const loader::idb::database& data, uint64_t delta );

		bool ida_auto_comment ( const loader::idb::comment_entry& item, uint64_t delta ) const;

		int32_t enum_named ( const wchar_t* name ) const;

		bool enum_constant_text ( const wchar_t* type, int64_t value, wchar_t* out, int32_t room ) const;

		int32_t remark_rows ( uint64_t address, int32_t kind ) const;

		void remark_addresses ( uint64_t from, uint64_t to, base::list < uint64_t >& out ) const;

		bool block_note ( uint64_t address ) const;

		int32_t ida_checks ( base::writer& report );

		bool remark_line ( uint64_t address, int32_t kind, uint32_t line, base::writer& out, bool& aside ) const;

		void load_debug_info ( );

		void load_declared ( );

		const wchar_t* debug_prototype ( uint64_t function ) const;

		bool source_line ( uint64_t address, base::writer& out ) const;

		bool write_beside ( const wchar_t* suffix, const base::list < wchar_t >& text, base::writer& target );

		void build_calls ( uint64_t function );

		void open_history ( );

		void history_jump ( int32_t row );

		void describe_change ( const char* before, const char* after, base::writer& out ) const;

		void fill_palette ( const wchar_t* query );

		void palette_label ( const palette_entry& entry, wchar_t* out, int32_t room ) const;

		bool live_address ( uint64_t offset, uint64_t& runtime ) const;

		bool live_byte ( uint64_t offset, uint8_t& value ) const;

		void hex_type ( int32_t nibble );


		render::gpu* gpu = nullptr;
		void* window = nullptr;
		render::canvas canvas;
		loader::binary file;
		loader::raw_options raw_request;
		base::text raw_request_path;
		bool raw_requested = false;
		analysis::database* db = nullptr;
		analysis::progress analysis_state;
		void* analysis_thread = nullptr;
		volatile long analysis_done = 0;
		bool analysis_applied = false;
		bool analysis_sync = false;
		double analysis_clock = 0.0;
		int32_t width = 0;
		int32_t height = 0;
		float dpi = 1.0f;
		float w = 0.0f;
		float h = 0.0f;
		double clock = 0.0;
		double last = -1.0;
		float dt = 0.0f;
		bool fixed_step = false;
		bool persist = true;
		bool ask_discard = false;
		bool load_pdb = true;
		int32_t runtime_logged = -1;
		bool settings_frozen = false;
		bool maximized = false;
		bool focused = true;
		bool animating = false;
		mutable int32_t pending = 3;
		bool light = false;
		float theme_mix = 0.0f;
		render::color tones [ static_cast < int32_t > ( tone::COUNT ) ];
		int32_t placement [ 4 ] = { };
		bool placement_valid = false;
		bool placement_maximized = false;

		math::vec2 mouse = math::vec2 ( -1000.0f, -1000.0f );
		bool mouse_inside = false;
		bool mouse_down = false;
		bool press_event = false;
		bool release_event = false;
		bool right_event = false;
		bool double_event = false;
		bool middle_event = false;
		double last_press = -10.0;
		bool double_event_last = false;
		math::vec2 press_at;
		float wheel_steps = 0.0f;
		float wheel_side = 0.0f;
		bool wheel_control = false;
		base::text shown_title;

		void sync_window_title ( );
		float listing_zoom = 1.0f;
		float code_zoom = 1.0f;
		float view_scale = 1.0f;
		math::vec2 view_pivot;

		math::rect view_to_screen ( math::rect area ) const;

		void draw_zoomed ( math::rect body, float zoom, int32_t kind );
		uint64_t hot = 0;
		uint64_t active_id = 0;
		uint64_t clicked_id = 0;
		uint64_t double_id = 0;
		uint64_t right_id = 0;
		uint64_t middle_id = 0;
		uint64_t scroll_hot = 0;
		base::list < hit_rect > hits;
		base::list < hit_rect > next_hits;
		base::list < hit_rect > scrolls;
		base::list < hit_rect > next_scrolls;
		base::list < uint32_t > keys;
		base::list < wchar_t > typed;
		bool key_control = false;
		bool key_shift = false;
	bool keys_held [ 256 ] = { };
		bool key_alt = false;
		request pending_request = request::NONE;
		pointer wanted_cursor = pointer::ARROW;
		widget* widgets = nullptr;
		static constexpr int32_t widget_room = 4096;
		uint32_t frame_index = 1;
		uint64_t focus_id = 0;
		field* focused_field = nullptr;
		bool focus_drawn = false;
		bool field_submit = false;
		double caret_time = 0.0;
		const wchar_t* tip_text = nullptr;
		uint64_t tip_id = 0;
		float tip_time = 0.0f;
		float tip_show = 0.0f;
		math::rect tip_anchor;
		uint64_t tip_candidate = 0;
		const wchar_t* tip_candidate_text = nullptr;
		math::rect tip_candidate_anchor;

		math::rect title_area;
		math::rect status_area;
		math::rect rail_area;
		math::rect browser_area;
		math::rect output_area;
		math::rect center_area;
		math::rect view_area;

		dock_side docks [ 2 ] = { dock_side::LEFT, dock_side::BOTTOM };
		float dock_size [ 3 ] = { 288.0f, 300.0f, 190.0f };
		math::rect dock_areas [ 3 ];
		float dock_shows [ 3 ] = { };
		int32_t dock_drag = -1;
		int32_t dock_target = -1;
		bool dock_moving = false;
		math::vec2 dock_from;
		float browser_fit = 288.0f;
		bool browser_open = true;
		bool output_open = true;
		float browser_show = 1.0f;
		float output_show = 1.0f;
		int32_t dragging_split = 0;
		float split_grab = 0.0f;
		float pane_split = 0.5f;

		panel browsing = panel::FUNCTIONS;
		view showing = view::LISTING;

		document documents [ 16 ];
		pane panes [ 2 ];
		int32_t pane_count = 1;
		int32_t focused_pane = 0;
		uint32_t next_serial = 1;
		view_state spare_state;
		view_state* now = &spare_state;
		uint32_t drawing_serial = 0;

		static constexpr int32_t code_menu_index = 100;
		int32_t menu_open = -1;
		float menu_show = 0.0f;
		math::rect menu_rect;
		bool menu_keyboard = false;
		int32_t menu_focus = -1;

		bool palette_open = false;
		float palette_show = 0.0f;
		bool palette_address = false;
		field palette_field;
		uint32_t palette_seen = 0xFFFFFFFFu;
		base::list < palette_entry > palette_items;
		int32_t palette_pick = 0;
		float palette_pick_y = 0.0f;

		bool about_open = false;
		float about_show = 0.0f;
		bool keys_open = false;
		field keys_filter;
		scroller keys_scroll;
		bool settings_open = false;
		float settings_show = 0.0f;
		wchar_t font_names [ 3 ] [ 64 ] = { };
		float font_sizes [ 3 ] = { };
		bool fonts_dirty = false;
		field font_fields [ 3 ];
		uint32_t font_seen [ 3 ] = { };
		bool font_fields_ready = false;
		uint32_t custom_colors [ 2 ] [ static_cast < int32_t > ( tone::COUNT ) ] = { };
		bool custom_set [ 2 ] [ static_cast < int32_t > ( tone::COUNT ) ] = { };
		bool discard_open = false;
		float discard_show = 0.0f;
		int32_t discard_next = 0;
		base::text discard_path;
		bool colors_open = false;
		float colors_show = 0.0f;
		int32_t colors_tab = 0;
		int32_t colors_pick = static_cast < int32_t > ( tone::KEYWORD );
		int32_t colors_picker_for = -1;
		uint32_t colors_picker_hex = 0;
		float colors_hue = 0.0f;
		float colors_saturation = 0.0f;
		float colors_value = 0.0f;
		field colors_hex;
		uint32_t colors_hex_seen = 0;
		uint32_t colors_saved [ 2 ] [ static_cast < int32_t > ( tone::COUNT ) ] = { };
		bool colors_saved_set [ 2 ] [ static_cast < int32_t > ( tone::COUNT ) ] = { };
		float keys_show = 0.0f;

		bool prompt_open = false;
		float prompt_show = 0.0f;
		command prompt_action = command::COUNT;
		uint64_t prompt_address = 0;
		int32_t prompt_mode = 0;
		base::text prompt_key;
		uint64_t prompt_function = 0;
		field prompt_field;

		bool history_open = false;
		float history_show = 0.0f;
		int32_t history_pick = 0;
		base::list < base::text > history_rows;
		base::list < int32_t > history_steps;

		bool signature_open = false;
		float signature_show = 0.0f;
		analysis::signature signature_result;
		bool signature_ok = false;
		double signature_seconds = 0.0;
		int32_t signature_copied = -1;
		double signature_copied_at = -10.0;

		field filters [ static_cast < int32_t > ( panel::COUNT ) ];
		uint32_t filter_seen [ static_cast < int32_t > ( panel::COUNT ) ] = { };
		base::list < int32_t > shown [ static_cast < int32_t > ( panel::COUNT ) ];
		scroller browser_scroll [ static_cast < int32_t > ( panel::COUNT ) ];
		int32_t browser_pick [ static_cast < int32_t > ( panel::COUNT ) ] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
		uint64_t peek_candidate = 0;
		math::rect peek_candidate_anchor;
		uint64_t peek_target = 0;
		math::rect peek_anchor;
		math::rect peek_box;
		float peek_time = 0.0f;
		uint64_t peek_built = 0;
		base::list < row_line > peek_rows;
		uint64_t pinned_target = 0;
		uint64_t pinned_built = 0;
		base::list < row_line > pinned_rows;
		wchar_t highlight [ 64 ] = { };
		int32_t highlight_family = -1;
		int8_t sort_by [ static_cast < int32_t > ( panel::COUNT ) ] = { };
		bool sort_down [ static_cast < int32_t > ( panel::COUNT ) ] = { };
		int32_t expanded_struct = -1;
		int32_t prompt_struct = -1;
		int32_t prompt_offset = 0;
		bool prompt_from_var = false;
		base::text prompt_shown;
		base::text prompt_matches;
		int32_t expanded_class = -1;
		manifold_state manifold;
		bool manifold_focused = false;
		bool manifold_generated = false;
		float manifold_view_h = 0.0f;
		uint64_t references_for = ~0ull;
		uint32_t references_revision = 0;
		base::list < analysis::xref > reference_list;
		base::list < search_hit > search_hits;
		base::text search_query;
		double search_seconds = 0.0;
		bool search_truncated = false;

		base::list < line_item > items;
		base::list < base::text > names;
		uint64_t total_rows = 0;
		row_columns listing_cols;
		base::list < row_line > row_cache;
		bool show_bytes = false;
		bool debug_line_highlight = true;
		base::text project_file;
		bool autosave = false;
		bool dirty = false;
		base::list < uint64_t > breakpoints;
		debugger::snapshot debug_state;
		uint64_t debug_pc = 0;
		base::text debug_command;
		debugger::hardware_point hardware_points [ 4 ];
		base::list < debugger::module_info > debug_modules;
		base::list < debugger::memory_region > debug_regions;
		uint32_t debug_regions_serial = 0;
		uint32_t modules_seen = 0;
		int32_t dump_thread = -1;
		bool c_spaced = false;
		bool c_no_ternary = false;
		bool c_hide_casts = false;
		bool c_collapse_locals = false;
		bool c_guess_structs = false;
		bool c_index_pointers = true;
		bool name_virtuals = true;
		math::vec2 code_menu_at;
		int32_t code_hover_line = -1;
		int32_t code_hover_col = -1;
		uint64_t code_hover_function = 0;
		uint64_t reference_target = ~0ull;
		double blink_from = 0.0;
		bool caret_live = false;
		uint32_t listing_build = 1;
		base::list < uint64_t > string_addresses;
		base::list < int32_t > string_order;
		base::list < user_name > renamed;
		base::list < user_name > api_names;
		base::list < user_name > callback_roles;
		base::list < user_name > callback_names;
		base::list < user_name > comments;
		base::list < user_name > bookmarks;
		base::list < user_name > notes;
		uint32_t annotation_revision = 1;
		base::list < user_name > learned;
		analysis::driver_report driver_info;
		base::list < uint64_t > coverage;
		base::list < uint64_t > coverage_blocks;
		int32_t coverage_functions = 0;
		base::list < base::text > watches;
		base::list < user_name > conditions;
		loader::binary* other_file = nullptr;
		analysis::database* other_db = nullptr;
		base::list < diff_row > diff_rows;
		int32_t diff_counts [ 4 ] = { };
		int32_t diff_pick = -1;
		int32_t diff_built = -1;
		uint32_t diff_revision = 0;
		decompiler::result diff_left;
		decompiler::result diff_right;
		base::list < analysis::line_pair > diff_lines;
		analysis::line_counts diff_line_counts;
		scroller diff_scroll;
		base::text library_path;
		uint32_t notes_seen = 0;
		base::list < user_name > number_forms;
		base::list < user_name > code_numbers;
		base::list < user_name > prototypes;
		base::list < user_name > data_items;
		base::list < user_name > debug_prototypes;
		loader::dwarf::result debug_info;
		base::list < local_entry > locals;
		base::list < user_struct > structs;
		base::list < user_enum > enums;
		base::list < user_type > local_types;
		base::list < user_name > above;
		base::list < user_name > below;
		bool ida_all_comments = false;
		bool ida_reanalyze = false;
		bool remarks_dirty = false;
		int32_t expanded_enum = -1;
		base::list < base::list < char > > undo_stack;
		base::list < base::list < char > > redo_stack;
		uint32_t names_revision = 0;

		decompiler::cache code_cache;
		base::list < patched_byte > patches;
		mutable base::list < uint64_t > stack_seen;
		mutable base::list < stack_text > stack_texts;
		analysis::database* building = nullptr;
		bool rebuild_pending = false;
		base::list < call_node > call_nodes;
		uint64_t calls_for = ~0ull;
		uint32_t calls_revision = 0;
		const analysis::database* calls_db = nullptr;
		int32_t call_totals [ 2 ] = { };

		scroller inspector_scroll;
		scroller output_scroll;
		uint64_t memory_base = 0;
		base::list < uint64_t > memory_history;
		int32_t memory_cursor = 0;
		scroller memory_scroll;
		int32_t dbg_tab = 0;
		int32_t dbg_frame = 0;
		base::list < module_lines > debug_lines;
		source_text debug_source;
		source_spot debug_spot;
		uint64_t debug_spot_pc = 0;
		uint32_t debug_spot_serial = 0;
		scroller dbg_source_scroll;
		base::list < debugger::point_spec > dbg_specs;
		base::list < debugger::exception_rule > dbg_rules;
		field dbg_location;
		field dbg_condition;
		field dbg_log;
		field dbg_value;
		field dbg_code;
		field dbg_steps;
		int32_t dbg_kind = 0;
		bool dbg_log_only = false;
		int32_t dbg_pick = -1;
		int32_t dbg_edit_row = -1;
		scroller dbg_scroll;
		base::text dbg_status;
		int32_t proc_tab = 0;
		uint32_t proc_target = 0;
		base::list < procinfo::process_row > proc_processes;
		base::list < procinfo::thread_row > proc_threads;
		base::list < procinfo::module_row > proc_modules;
		base::list < procinfo::region_row > proc_regions;
		base::list < procinfo::handle_row > proc_handles;
		base::list < procinfo::heap_row > proc_heaps;
		procinfo::environment_info proc_environment;
		base::list < int32_t > proc_order;
		double proc_refreshed = -10.0;
		int32_t proc_loaded_tab = -1;
		uint32_t proc_loaded_target = 0;
		uint32_t proc_filter_revision = ~0u;
		int32_t proc_pick = -1;
		scroller proc_scroll;
		field proc_filter;
		base::list < base::text > proc_icon_paths;
		base::list < int32_t > proc_icon_slots;
		bool proc_thumbs = false;
		bool brand_missing = false;
		status_line proc_status;
		int32_t bin_tab = 0;
		int32_t bin_loaded_tab = -1;
		const uint8_t* bin_loaded_data = nullptr;
		uint64_t bin_loaded_size = 0;
		uint32_t bin_loaded_filter = ~0u;
		inspect::info_report bin_report;
		base::list < int32_t > bin_order;
		float bin_name_width = 0.0f;
		float bin_value_width = 0.0f;
		base::list < float > bin_entropy;
		const uint8_t* bin_entropy_data = nullptr;
		inspect::rule_set bin_rules;
		bool bin_rules_run = false;
		double bin_rules_ms = 0.0;
		field bin_filter;
		field bin_rules_path;
		scroller bin_scroll;
		int32_t bin_pick = -1;
		int32_t bin_icon = -2;
		loader::version_data bin_version;
		bool bin_have_version = false;
		base::list < base::text > bin_manifest;
		fitting::model fit;
		int32_t fit_class = -1;
		int32_t fit_anchor = -1;
		int32_t fit_drag = -1;
		int32_t fit_edit_row = -1;
		int32_t fit_edit_column = 0;
		int32_t fit_rename = -1;
		base::list < fit_row > fit_rows;
		base::list < change_mark > fit_marks;
		base::list < fit_block > fit_blocks;
		bool fit_moved = false;
		field fit_edit;
		field fit_address;
		scroller fit_class_scroll;
		status_line fit_status;
		gauge::process_handle gauge_process;
		base::list < gauge::process_entry > gauge_processes;
		field gauge_process_filter;
		bool gauge_picking = false;
		int32_t gauge_process_pick = -1;
		scroller gauge_process_scroll;
		gauge::session gauge_session;
		gauge::pointer_scan gauge_paths;
		base::list < gauge::watch_entry > gauge_entries;
		base::list < gauge::module_span > gauge_modules;
		field gauge_value;
		field gauge_second;
		field gauge_edit;
		int32_t gauge_type = 2;
		int32_t gauge_rule = 0;
		int32_t gauge_path_type = 2;
		int32_t gauge_path_length = 0;
		int32_t gauge_result_pick = -1;
		int32_t gauge_path_pick = -1;
		int32_t watch_pick = -1;
		int32_t watch_editing = -1;
		int32_t watch_edit_column = 0;
		bool gauge_hex = false;
		bool gauge_aligned = true;
		bool gauge_case = false;
		bool gauge_writable = true;
		bool gauge_paths_shown = false;
		scroller gauge_scroll;
		scroller watch_scroll;
		status_line gauge_status;
		wire::capture wire_session;
		wire::capture wire_other;
		base::list < wire::packet_pair > wire_pairs;
		base::list < uint8_t > wire_kinds;
		base::list < int32_t > wire_shown;
		int32_t wire_shown_packets = -1;
		uint32_t wire_shown_filter = 0;
		int32_t wire_shown_other = -1;
		int32_t wire_pick = -1;
		int32_t wire_node = -1;
		int32_t wire_frame = -1;
		bool wire_on = false;
		bool wire_comparing = false;
		wire::format wire_forced = wire::format::COUNT;
		wire::proto_schema wire_schema;
		bool wire_schema_scanned = false;
		wire::decoded wire_tree;
		int32_t wire_tree_packet = -1;
		int32_t wire_tree_forced = -1;
		base::list < uint8_t > wire_edit;
		int32_t wire_edit_packet = -1;
		int32_t wire_cursor = -1;
		bool wire_low_nibble = false;
		field wire_filter;
		scroller wire_scroll;
		scroller wire_tree_scroll;
		scroller wire_hex_scroll;
		scroller wire_stack_scroll;
		status_line wire_status;
	base::list < debugger::tap_writer > tap_rows;
	debugger::tap_info tap_state;
	uint64_t tap_pick_pc = 0;
	scroller tap_scroll;
	status_line tap_note;
	status_line assets_note;
	bool assets_alone = false;
	bool tap_reads = true;
	double tap_polled = 0.0;
	int32_t tap_mode = 0;
	base::list < debugger::trace_function > trace_items;
	base::list < debugger::trace_event > trace_log;
	base::list < int64_t > trace_counts;
	struct asset_row {

		int32_t entry = -1;
		int32_t depth = 0;
		base::text label;
		base::text folder;
		bool open = false;

	};

	struct archive_tab {

		assets::asset_archive archive;
		base::text path;
		base::list < int32_t > order;
		base::list < base::text > open_folders;
		base::list < uint8_t > status;
		int32_t pick = -1;
		scroller scroll;

	};

	struct model_map {

		base::list < uint8_t > pixels;
		int32_t width = 0;
		int32_t height = 0;
		int32_t format = 0;
		bool hemi = false;

	};

	struct model_texture {

		base::text material;
		base::list < uint8_t > pixels;
		int32_t width = 0;
		int32_t height = 0;
		int32_t format = 0;
		model_map maps [ 3 ];
		int32_t flags = 0;

	};

	base::list < model_texture > assets_model_textures;
	int32_t assets_textures_revision = 0;
	int32_t assets_textures_uploaded = -1;
	int32_t assets_model_lod = 0;
	uint64_t assets_model_groups = ~0ull;
	int32_t assets_material_group = 0;
	base::text assets_paint_folder;
	assets::material_info assets_material;
	bool assets_is_material = false;
	base::list < int32_t > assets_material_rows;
	scroller assets_material_scroll;
	assets::item_catalog assets_catalog;
	bool assets_catalog_tried = false;
	base::list < base::text > assets_skin_names;
	base::list < base::text > assets_skin_rarity;
	assets::anim_set assets_anims;
	int32_t assets_anim = -1;
	double assets_anim_time = 0.0;
	double assets_anim_clock = 0.0;
	bool assets_anim_playing = true;
	float assets_anim_speed = 1.0f;
	int32_t assets_anim_frame = -1;
	base::list < float > assets_pose_world;
	bool assets_model_panel = false;
	bool assets_show_bones = false;
	base::list < base::text > assets_body_names;
	base::list < int32_t > assets_group_body;
	base::list < base::text > assets_group_choice;
	int32_t assets_overlay_revision = 0;
	int32_t assets_overlay_uploaded = -1;
	scroller assets_panel_scroll;
	base::list < archive_tab > assets_tabs;
	int32_t assets_tab = -1;
	base::text assets_open_path;
	assets::asset_archive assets_archive;
	base::list < asset_row > assets_rows;
	base::list < int32_t > assets_order;
	base::text assets_toggle_request;
	base::text assets_problem;
	base::list < base::text > assets_open_folders;
	base::list < int32_t > assets_shown;
	field assets_path;
	field assets_filter;
	field assets_folder;
	int32_t assets_kind = -1;
	int32_t assets_pick = -1;
	int32_t assets_previewed = -2;
	uint32_t assets_filter_revision = 0;
	base::list < uint8_t > assets_bytes;
	loader::picture assets_image;
	assets::sound_info assets_sound;
	bool assets_has_sound = false;
	base::list < assets::line_segment > assets_lines;
	int32_t assets_vertices = 0;
	int32_t assets_faces = 0;
	float assets_yaw = 0.6f;
	float assets_pitch = 0.45f;
	float assets_zoom = 1.0f;
	math::vec2 assets_grab;
	assets::model_mesh assets_model;
	bool assets_has_model = false;
	int32_t assets_model_revision = 0;
	int32_t assets_model_uploaded = -1;
	base::list < uint8_t > assets_skin_pixels;
	assets::vtex_info assets_skin_info;
	int32_t assets_skin_revision = 0;
	int32_t assets_skin_uploaded = -1;
	base::list < int32_t > assets_skins;
	int32_t assets_skin = -1;
	int32_t assets_default_texture = -1;
	field assets_skin_field;
	uint32_t assets_skin_field_revision = 0;
	render::orbit_camera assets_camera;
	render::scene_view assets_render_mode = render::scene_view::LIT;
	bool assets_fly = false;
	bool assets_shadows = true;
	base::list < render::orbit_camera > assets_views;
	float assets_fly_speed = 1.0f;
	double assets_fly_clock = 0.0;
	bool assets_fullscreen = false;
	float assets_view_aspect = 1.6f;
	assets::sort_options assets_sort;
	assets::vtex_layout assets_vtex;
	bool assets_is_texture = false;
	bool assets_tex_vtex = false;
	int32_t assets_tex_mip = 0;
	int32_t assets_tex_surface = 0;
	uint32_t assets_tex_channels = 7;
	float assets_tex_exposure = 0.0f;
	assets::texture_image assets_tex_image;
	base::list < uint8_t > assets_tex_bgra;
	base::text assets_tex_problem;
	bool assets_is_vsnd = false;
	bool assets_has_pcm = false;
	assets::vsnd_info assets_vsnd;
	assets::sound_pcm assets_pcm;
	base::list < int16_t > assets_wave;
	platform::audio_out assets_audio;
	int64_t assets_play_at = 0;
	bool assets_play_loop = false;
	bool assets_seek_resume = false;
	bool assets_has_particles = false;
	assets::particle_scene assets_particles;
	base::list < base::text > assets_particle_textures;
	base::list < model_map > assets_particle_maps;
	base::list < assets::texture_sheet > assets_particle_sheets;
	int32_t assets_particle_revision = 0;
	int32_t assets_particle_uploaded = -1;
	struct particle_player {

		bool playing = true;
		bool loop = true;
		float speed = 1.0f;
		double clock = 0.0;
		float carry = 0.0f;

	};

	particle_player assets_player;
	bool editor_alone = false;
	bool editor_open = false;
	bool editor_scene_wanted = false;
	bool editor_history = false;
	assets::particle_effect editor_effect;
	assets::particle_scene editor_scene;
	particle_player editor_player;
	render::orbit_camera editor_camera;
	int32_t editor_system = 0;
	uint32_t editor_item = 0;
	uint32_t editor_built = 0xFFFFFFFFu;
	scroller editor_tree_scroll;
	scroller editor_inspector_scroll;
	math::vec2 editor_grab;
	double editor_drag_start = 0.0;
	base::text editor_note;
	bool editor_edited = false;
	bool editor_dark_backdrop = false;
	assets::particle_schema editor_schema;
	bool editor_schema_loaded = false;
	uint32_t editor_enum_open = 0;
	bool editor_unset_open = false;
	int32_t editor_tree_mode = 0;
	field editor_library_query;
	int32_t editor_library_pick = 0;
	base::list < int32_t > editor_library_rows;
	base::text editor_drag_class;
	math::rect editor_tree_area;
	scroller editor_library_scroll;
	math::vec2 editor_library_press;
	double editor_library_click_time = 0.0;
	int32_t editor_library_click_row = -1;
	bool editor_library_keyed = false;
	bool assets_particle_panel = true;
	scroller assets_particle_scroll;
	bool assets_has_source = false;
	assets::source_kind assets_source_kind = assets::source_kind::NONE;
	base::list < wchar_t > assets_source;
	base::list < int32_t > assets_source_lines;
	scroller assets_source_scroll;
	bool assets_source_wrap = true;
	int32_t assets_source_columns = 0;
	base::list < int32_t > assets_source_rows;
	int32_t assets_tex_revision = 0;
	int32_t assets_tex_uploaded = -1;
	float assets_tex_zoom = 0.0f;
	math::vec2 assets_tex_center = math::vec2 ( 0.5f, 0.5f );
	math::vec2 assets_tex_grab;
	base::list < uint8_t > assets_status;
	int32_t assets_verify_at = -1;
	int32_t assets_verify_chunk = -1;
	int32_t assets_verify_counts [ 6 ] = { };
	assets::resource_info assets_resource;
	bool assets_is_resource = false;
	int32_t assets_inspect = 0;
	int32_t assets_block = -1;
	assets::kv3_document assets_kv3;
	bool assets_kv3_ready = false;
	bool assets_kv3_text = false;
	base::list < int32_t > assets_kv3_rows;
	base::list < int32_t > assets_kv3_depths;
	base::list < int32_t > assets_kv3_slots;
	base::list < uint8_t > assets_kv3_closed;
	base::list < wchar_t > assets_kv3_flat;
	base::list < int32_t > assets_kv3_lines;
	scroller assets_inspect_scroll;
	base::list < int32_t > assets_users;
	int32_t assets_users_at = -1;
	int32_t assets_users_for = -1;
	bool assets_frame_pending = false;
	bool scene_wanted = false;
	float scene_matrix [ 16 ] = { };
	float scene_eye [ 3 ] = { };
	float scene_light [ 3 ] = { };
	int32_t scene_width = 0;
	int32_t scene_height = 0;
	scroller assets_scroll;
	scroller assets_text_scroll;
	wire::decryptor decrypt_state [ 2 ];
	base::list < wire::message_ref > decrypt_frames [ 2 ];
	base::list < base::list < uint8_t > > decrypt_plain [ 2 ];
	base::list < int32_t > decrypt_covered [ 2 ];
	base::list < uint64_t > decrypt_routine_at;
	base::list < base::text > decrypt_routine_note;
	bool decrypt_auto = false;
	int32_t decrypt_phase = 0;
	int32_t decrypt_side = 0;
	int32_t decrypt_pick = -1;
	double decrypt_polled = 0.0;
	scroller decrypt_scroll;
	scroller decrypt_routine_scroll;
	wire::protocol_report protocol_found;
	base::list < wire::message_ref > protocol_messages;
	bool protocol_ready = false;
	bool protocol_outgoing = true;
	int32_t protocol_pick = -1;
	scroller protocol_scroll;
	field protocol_target;
	wire::replay_job protocol_job;
	bool protocol_waiting = false;
	uint64_t protocol_sequence = 0;
	int32_t protocol_fuzz = 0;
	base::list < base::text > protocol_log;
	base::list < debugger::patch_spec > patch_items;
	field patch_input;
	int32_t patch_pick = -1;
	bool patch_replace = false;
	uint64_t patch_image = 0;
	scroller patch_scroll;
	field call_input;
	uint64_t call_target = 0;
	base::text call_name;
	base::text call_signature;
	debugger::prototype_parts call_parts;
	bool call_typed = false;
	bool call_waiting = false;
	debugger::call_request call_sent;
	base::list < base::text > call_lines;
	base::list < int32_t > call_marks;
	scroller call_scroll;
	uint64_t trace_after = 0;
	int32_t trace_pick = -1;
	double trace_polled = 0.0;
	scroller trace_list_scroll;
	scroller trace_log_scroll;
	fitting::snapshot_timeline snap_timeline;
	base::list < fitting::field_change > snap_changes;
	int32_t snap_first = -1;
	int32_t snap_last = -1;
	int32_t snap_pick = -1;
	int32_t snap_shown_first = -2;
	int32_t snap_shown_last = -2;
	int32_t snap_shown_count = -1;
	scroller snap_list_scroll;
	scroller snap_change_scroll;
		double gauge_freeze_at = 0.0;
		double gauge_modules_at = -10.0;

		base::list < log_line > output;
		bool output_focused = false;
		bool output_selecting = false;
		int32_t output_anchor_line = -1;
		int32_t output_anchor_char = 0;
		int32_t output_caret_line = -1;
		int32_t output_caret_char = 0;
		field command_field;
		base::list < base::text > recent;
		base::text load_problem;
		double load_time = -10.0;
		float welcome_show = 1.0f;
		float band_hover = -1.0f;

	private:

		widget& state ( uint64_t id );

		bool over ( math::rect area ) const;

		bool interact ( uint64_t id, math::rect area, widget& item, hit kind = hit::CLIENT );

		void scroll_region ( uint64_t id, math::rect area );

		float take_wheel ( uint64_t id, int32_t zoom_group = 0 );

		void zoom_text ( float steps, int32_t group );

		void tip ( uint64_t id, const wchar_t* text, math::rect anchor );

		void settle ( float& value, float target );

		void glide ( scroller& item, float limit, float unit = 1.0f );

		bool begin_frame ( double seconds );

		void begin_input ( );

		void end_input ( );

		void handle_keys ( );

		bool edit_keys ( field& value, uint32_t code );

		void update_theme ( );

		render::color ink ( tone value ) const;

		void layout ( );

		bool enabled ( command action ) const;

		bool checked ( command action ) const;

		void choose_library ( );

		void start_analysis ( );

		void wait_analysis ( );

		void build_listing ( );

		void build_code_items ( int32_t section, uint64_t& rows );

		void push_item ( line_kind kind, int32_t section, uint64_t address, uint64_t size, uint32_t rows, uint8_t stride, int32_t ref, uint64_t& total );

		uint64_t row_of ( uint64_t address ) const;

		int32_t item_at ( uint64_t row ) const;

		uint64_t address_at_row ( uint64_t row ) const;

		void go ( uint64_t address, bool remember );

		void go_offset ( uint64_t offset );

		void set_cursor_row ( uint64_t row, bool center );

		void refresh_filter ( panel which );

		void sort_rows ( panel which );

		void refresh_references ( );

		void run_command_line ( );

		void copy_text ( const wchar_t* text );

		void remember_recent ( const wchar_t* path );

		void forget_recent ( int32_t index );

		void string_label ( int32_t index, wchar_t* out, int32_t room ) const;

		const wchar_t* user_text ( const base::list < user_name >& list, uint64_t address ) const;

		void set_user_text ( base::list < user_name >& list, uint64_t address, const wchar_t* text );

		void load_project ( );

		void save_project ( );

		int32_t open_document ( view kind, int32_t target_pane, uint64_t address );

		void show_view ( view kind, uint64_t address );

		bool define_item ( uint64_t address, const wchar_t* text );

		bool add_function ( uint64_t address );

		bool item_span ( uint64_t address, uint64_t& head, uint64_t& size, item_shape& shape ) const;

		void seed_user_functions ( );

		void close_document ( int32_t target_pane, int32_t tab );

		void focus_document ( int32_t target_pane, int32_t tab );

		int32_t current_document ( ) const;

		int32_t pane_document ( int32_t index ) const;

		void select_state ( int32_t document_index );

		void open_pseudocode ( uint64_t address, bool other_pane );

		const decompiler::result* pseudocode_for ( uint64_t function );

		void derive_callees ( uint64_t function, int32_t depth );

		void make_signature ( uint64_t address );

		void find_signature ( const wchar_t* text );

		void open_prompt ( command action, uint64_t address );

		bool path_prompt ( ) const;

		void complete_prompt_path ( );

		void set_prompt_text ( const wchar_t* text );

		void open_code_prompt ( command action, int32_t mode, const wchar_t* key, const wchar_t* fill );

		bool code_variable ( wchar_t* key, wchar_t* shown ) const;

		bool code_number ( uint64_t& key, int64_t& value, bool& hex_now ) const;

		bool number_in_line ( const decompiler::result& code, const decompiler::line& item, int32_t column, uint64_t& key, int64_t& value, bool& hex_now ) const;

		uint64_t code_number_key ( uint64_t address, int64_t value, int32_t occurrence ) const;

		void set_local ( uint64_t function, const wchar_t* key, const wchar_t* name, const wchar_t* type );

		void apply_prompt ( );

		void draw_brand ( math::vec2 center, float height );

		void draw_title ( );

		void draw_menu_bar ( math::rect area );

		void draw_menu ( );


		void draw_status ( );

		void draw_rail ( );

		void draw_browser ( );

		void draw_browser_rows ( panel which, math::rect area );

		void draw_panes ( );

		void draw_tabs ( int32_t index );

		void draw_document ( int32_t index );

		void draw_listing ( math::rect area );

		void draw_listing_map ( math::rect area );

		void peek ( uint64_t target, math::rect anchor );

		void build_peek ( uint64_t target, base::list < row_line >& out ) const;

		bool draw_peek_box ( uint64_t target, math::rect box, const base::list < row_line >& rows, bool pinned );

		void draw_peeks ( );

		void set_highlight ( const wchar_t* text, int32_t length, int32_t column );

		bool highlighted ( const wchar_t* piece, int32_t length ) const;

		void draw_graph ( math::rect area );

		void draw_pseudocode ( math::rect area );

		void draw_hex ( math::rect area );

		void draw_memory ( math::rect area );

		bool memory_key ( uint32_t code );

		void memory_go ( uint64_t address, bool remember );

		bool memory_back ( );

		void draw_debugger ( math::rect area );

		void draw_debug_registers ( math::rect area );

		void draw_debug_stack ( math::rect area );

		void draw_debug_points ( math::rect area );

		void draw_debug_faults ( math::rect area );

		void draw_debug_trace ( math::rect area );

		void debug_add_point ( );

		void debug_apply ( );

		bool debug_location ( const wchar_t* text, base::text& module, uint64_t& offset, uint64_t& absolute );

		void debug_begin_edit ( int32_t row );

		void debug_finish_edit ( );

		void debug_start_trace ( );

		int32_t debug_register_count ( ) const;

		const wchar_t* register_label ( int32_t slot ) const;

		void draw_process ( math::rect area );

		void draw_diff ( math::rect area );

		bool locate_source ( uint64_t pc, source_spot& out );

		const source_text& source_file ( const wchar_t* path );

		void draw_debug_source ( math::rect area );

		void build_diff ( );

		void draw_diff_side ( math::rect area, const decompiler::result& code, int32_t line, render::color tint );

		void process_refresh ( bool force );

		void process_filter_rows ( );

		void process_row_cells ( int32_t row, base::writer* cells );

		int32_t process_row_count ( ) const;

		int32_t process_icon ( const wchar_t* path, int32_t& budget );

		uint32_t process_default_target ( );

		void process_location ( uint64_t address, base::writer& out ) const;

		friend bool fit_vtable_name ( void* context, int32_t owner, int32_t node, int32_t entry, wchar_t* out, int32_t room );

		int32_t fit_pointer_size ( ) const;

		uint64_t fit_base ( int32_t index );

		void fit_flatten ( );

		void fit_walk ( int32_t index, uint64_t base, int32_t depth, int32_t chain );

		void fit_retype ( fitting::kind type );

		void fit_follow ( int32_t row );

		void fit_select_class ( int32_t index );

		void fit_new_class ( uint64_t address );

		void fit_guess ( );

		void fit_export_header ( bool save );

		void fit_to_structs ( );

		void fit_begin_edit ( int32_t row, int32_t column );

		void fit_finish_edit ( );

		void fit_selection ( int32_t& owner, int32_t& first, int32_t& last ) const;

		double fit_changed ( uint64_t address, const uint8_t* bytes, int32_t size );

		bool fit_read ( uint64_t address, void* out, int32_t size );

		void draw_fit_classes ( math::rect area );

		int32_t draw_fit_types ( math::rect area, bool draw );

		void describe_pointer ( uint64_t value, base::writer& out ) const;

		void frame_symbol ( uint64_t pc, int32_t row, base::writer& out ) const;

		bool object_name ( uint64_t object, base::writer& out );

		gauge::source gauge_source ( );

		bool gauge_chip ( uint64_t id, math::rect chip, const wchar_t* label, bool picked, bool enabled );

		void gauge_toggle ( uint64_t id, float& x, float y, float row, const wchar_t* label, bool& value, bool enabled );

		int32_t gauge_list ( const char* name, math::rect list, scroller& scroll, int32_t total, int32_t& first, float& shift, bool& doubled );

		void gauge_scan ( bool first );

		void gauge_add_result ( int64_t index );

		void gauge_add_path ( int32_t index );

		void gauge_pointer_scan ( );

		void gauge_rescan ( );

		void gauge_tick ( );

		bool gauge_key ( uint32_t code );

		void draw_wire ( math::rect area );

		void draw_wire_bar ( math::rect area );

		void draw_wire_list ( math::rect area );

		void measure_wire_columns ( wire_columns& out );

		void draw_wire_tree ( math::rect area );

		void draw_wire_hex ( math::rect area );

		void draw_wire_stack ( math::rect area );

		void wire_tick ( );

		void wire_toggle ( );

		void wire_clear ( );

		void wire_add ( wire::packet& item );

		void wire_path ( const wchar_t* suffix, base::writer& out );

		void wire_save ( );

		void wire_compare ( );

		void wire_export ( bool json );

		void wire_resend ( bool edited );

		bool wire_key ( uint32_t code );

	void draw_tap ( math::rect area );

	void draw_tap_writers ( math::rect area );
	void draw_trace ( math::rect area );
	void draw_call ( math::rect area );
	void draw_patches ( math::rect area );
	void draw_protocol ( math::rect area );
	void draw_decrypt ( math::rect area );
	void draw_assets ( math::rect area );
	void assets_open ( const wchar_t* path );
	void assets_refilter ( );
	void assets_toggle_folder ( const wchar_t* folder );
	void assets_select ( int32_t index );
	void assets_export ( bool everything );
	void assets_command ( const wchar_t* rest );
	void draw_assets_preview ( math::rect area );

	void draw_assets_model ( math::rect body );

	void draw_assets_tool ( math::rect area );

	void draw_texture_view ( math::rect body );

	void draw_material_view ( math::rect body );

	void assets_load_material_view ( );

	void assets_load_texture_view ( );

	void assets_picture_texture ( const loader::picture& picture );

	void assets_decode_texture ( );

	void assets_texture_display ( );

	void assets_export_texture ( );

	void assets_load_sound_view ( );

	void assets_sound_wave ( );

	void assets_sound_play ( int64_t from );

	void assets_sound_stop ( );

	int64_t assets_sound_position ( );

	void assets_export_sound ( );

	void draw_sound_view ( math::rect body );

	bool assets_load_source_view ( int32_t index );

	bool assets_load_particles ( int32_t index );

	int32_t assets_particle_texture ( const wchar_t* texture, assets::texture_sheet& sheet );

	void particle_restart ( assets::particle_scene& scene, particle_player& player );

	void particle_step ( assets::particle_scene& scene, particle_player& player );

	void particle_slots ( assets::particle_scene& scene );

	bool editor_showing ( ) const;

	void editor_new_effect ( );

	int32_t editor_load_system ( const wchar_t* path, bool linked );

	void editor_load_children ( );

	void editor_rebuild ( bool reset );

	void editor_changed ( const wchar_t* label, uint64_t merge );

	void editor_go ( int32_t state );

	void editor_frame_camera ( );

	bool editor_number ( uint64_t id, math::rect area, double& value, double step );

	void draw_particle_editor ( math::rect area );

	void draw_editor_toolbar ( math::rect area );

	void draw_editor_tree ( math::rect area );

	void draw_editor_inspector ( math::rect area );

	void draw_editor_value ( assets::kv3_tree& tree, int32_t item, const assets::schema_class* owner, int32_t depth, float left, float right, float& y );

	bool draw_editor_field ( assets::kv3_tree& tree, int32_t item, const assets::schema_class* owner, int32_t depth, float left, float right, float& y, const assets::schema_class*& inner, bool& skip_type );

	void draw_editor_unset (assets::kv3_tree& tree, int32_t item, const assets::schema_class* owner, float left, float right, float& y );

	void draw_editor_library ( math::rect area );

	void editor_finish_drag ( );

	void editor_load_schema ( );

	void editor_library_filter ( );

	void draw_editor_history ( math::rect area );

	void draw_editor_preview ( math::rect area );

	void particle_render ( assets::particle_scene& scene, particle_player& player, const render::orbit_camera& camera, bool dark );

	void draw_particle_view ( math::rect body );

	void draw_particle_panel ( math::rect area );

	void assets_export_source ( );

	void draw_source_view ( math::rect body );

	void draw_assets_inspector ( math::rect body, bool viewer );

	void draw_inspect_blocks ( math::rect body );

	void draw_inspect_data ( math::rect body );

	void draw_inspect_references ( math::rect body );

	void draw_inspect_hex ( math::rect body );

	void assets_load_resource ( );

	void assets_pick_block ( int32_t block );

	void assets_kv3_collect ( int32_t node, int32_t depth, int32_t slot );

	void assets_kv3_refresh ( );

	void assets_reveal ( int32_t index );

	void assets_open_reference ( const wchar_t* name );

	void assets_users_step ( );

	void show_assets ( );

	void assets_resort ( );

	void assets_stash_tab ( );

	void assets_open_nested ( int32_t index );

	void assets_adopt ( assets::asset_archive& made, const wchar_t* path, bool remember );

	void assets_restore_tab ( int32_t index );

	void assets_switch_tab ( int32_t index );

	void assets_close_tab ( int32_t index );

	void draw_assets_tabs ( math::rect area );

	bool assets_filter_match ( const wchar_t* path ) const;

	void assets_verify_start ( );

	void assets_verify_step ( );

	void assets_sort_by ( assets::sort_key key );

	void assets_sort_head ( math::rect area, const wchar_t* label, assets::sort_key key, bool right_aligned );

	void render_scene ( );

	void assets_load_model ( int32_t index );

	bool assets_load_texture ( const wchar_t* material );

	void assets_pick_skin ( int32_t skin );

	int32_t assets_find_entry ( const wchar_t* path );

	void assets_frame_model ( );

	bool assets_read_material ( const wchar_t* material, model_texture& out );

	bool assets_read_map ( const wchar_t* texture, model_map& out );

	bool assets_texture_png ( const wchar_t* texture, int32_t kind, base::list < uint8_t >& png );

	int32_t assets_material_slot ( const wchar_t* material );

	const wchar_t* assets_part_material ( const assets::model_part& part ) const;

	void assets_model_parts ( base::list < int32_t >& triples );

	void assets_parse_body_groups ( );

	void assets_load_catalog ( );

	void assets_step_animation ( );

	void assets_collect_skins ( int32_t index );

	void assets_build_overlay ( base::list < float >& lines );

	void draw_model_panel ( math::rect area );
	void decrypt_refresh ( );
	void decrypt_recover ( );
	void decrypt_begin ( );
	void decrypt_tick ( );
	void decrypt_routines ( );
	void decrypt_jump ( );
	void protocol_tick ( );
	void protocol_analyze ( bool outgoing );
	void protocol_send ( int32_t mode );
	void protocol_jump ( );
	void patch_tick ( );
	void patch_add ( debugger::patch_kind kind );
	void patch_toggle ( int32_t index );
	void patch_remove ( );
	void patch_apply_all ( );
	void patch_command ( const wchar_t* rest );
	bool patch_save ( const wchar_t* path );
	bool patch_load ( const wchar_t* path );
	void patch_default_path ( wchar_t* out, int32_t room ) const;
	void call_tick ( );
	void call_select ( uint64_t file_address );
	void call_use_cursor ( );
	void call_run ( );
	void call_command ( const wchar_t* rest );
	bool call_issue ( const debugger::call_line& line );
	void call_abort ( );
	void call_clear ( );
	void trace_tick ( );
	bool trace_add ( uint64_t start );
	void trace_add_cursor ( );
	void trace_add_rva ( uint64_t rva, const wchar_t* name );
	void trace_remove ( );
	void trace_clear ( );
	void trace_command ( const wchar_t* rest );
	void trace_apply ( );

	void draw_snapshots ( math::rect area );

	void pointers_command ( const wchar_t* rest );

	bool pointers_anchor ( );

	void pointers_update ( );

	bool pointers_export ( const wchar_t* path );

	bool pointers_import ( const wchar_t* path );

	void snap_take ( );

	void snap_take_at ( uint64_t address, int32_t length, int32_t owner );

	void snap_clear ( );

	void snap_apply ( );

	void snap_refresh ( );

	void tap_tick ( );

	bool tap_key ( uint32_t code );

	void tap_stop ( );

	void tap_jump ( );

	void tap_from_cursor ( );

		bool wire_matches ( int32_t index, const wchar_t* filter );

		void wire_refilter ( );

		void wire_decode_pick ( );

		const wire::packet* wire_picked ( );

		int32_t wire_pair_of ( int32_t index );

		void wire_jump ( uint64_t address );

		void begin_watch_edit ( int32_t row, int32_t column );

		void finish_watch_edit ( );

		void draw_gauge ( math::rect area );

		void draw_gauge_controls ( math::rect area );

		void draw_gauge_processes ( math::rect area );

		void gauge_open_process ( int32_t index );

		void show_memory_tools ( );

		void gauge_use_debugger ( );

		bool gauge_ready ( );

		void draw_gauge_results ( math::rect area );

		void draw_gauge_watches ( math::rect area );

		void set_field_text ( field& value, const wchar_t* text );

		void draw_headers ( math::rect area );

		int32_t bin_format_of ( ) const;

		void bin_refresh ( bool force );

		void bin_filter_rows ( );

		void bin_load_preview ( );

		void bin_run_rules ( );

		void draw_binary ( math::rect area );

		void draw_bin_table ( math::rect area );

		void draw_bin_entropy ( math::rect area );

		float draw_bin_preview ( math::rect area );

		void draw_header_table ( math::rect area, const base::list < header_row >& rows );

		void draw_calls ( math::rect area );

		void draw_inspector ( math::rect area, float inner );

		void draw_dump_inspector ( float x, float value_x, float inner, float& y );

		int32_t dump_current_thread ( ) const;

		bool manifold_active ( ) const;

		bool manifold_hidden_type ( int32_t type ) const;

		bool manifold_hidden_member ( int32_t member ) const;

		bool manifold_expandable ( const manifold_row& row ) const;

		bool manifold_open ( const manifold_row& row ) const;

		void manifold_set_open ( const manifold_row& row, bool open );

		void manifold_reveal ( int32_t pick );

		bool manifold_key ( uint32_t code );

		void index_manifold ( );

		void refresh_manifold ( const wchar_t* needle );

		bool manifold_type_matches ( int32_t type, const wchar_t* needle, int32_t depth );

		bool manifold_member_matches ( int32_t member, const wchar_t* needle );

		void push_manifold_type ( int32_t type, int32_t depth, const wchar_t* needle );

		void manifold_label ( const manifold_row& row, base::writer& text, base::writer& side );

		void draw_manifold ( math::rect area, float inner );

		void click_manifold ( const manifold_row& row );

		void open_type_code ( int32_t type );

		void open_managed_code ( uint64_t key );

		bool classtree_active ( ) const;

		const void* classtree_source ( ) const;

		void index_classtree ( );

		void refresh_classtree ( const wchar_t* needle );

		bool classtree_type_matches ( int32_t type, const wchar_t* needle, int32_t depth );

		bool classtree_member_matches ( int32_t member, const wchar_t* needle );

		void push_classtree_type ( int32_t type, int32_t depth, const wchar_t* needle );

		void classtree_label ( const manifold_row& row, base::writer& text, base::writer& side );

		void click_classtree ( const manifold_row& row );

		void draw_output ( );
		void draw_log_line ( const log_line& line, int32_t index, math::rect list, int32_t row, int32_t columns, float advance );

		bool output_spot ( math::rect list, int32_t columns, float advance, int32_t& line, int32_t& offset ) const;

		bool output_has_selection ( ) const;

		void copy_output ( bool everything );

		void add_log_line ( log_kind kind, const wchar_t* text, int32_t length );

		void draw_welcome ( math::rect area );

		void draw_palette ( );

		void draw_dialogs ( );

		void draw_settings ( );

		void draw_colors ( );

		void draw_discard ( );

		void open_colors ( );

		void close_colors ( bool keep );

		void set_custom_color ( int32_t slot, uint32_t value );

		void apply_fonts ( );

		uint32_t tone_hex ( tone value, bool bright ) const;

		bool settings_check ( uint64_t id, math::rect area, const wchar_t* label, bool value );

		void draw_sample ( math::rect area, const sample_token* tokens, int32_t count, render::font role, float advance );

		void draw_prompt ( );

		void draw_signature ( );

		void draw_history ( );

		void draw_tip ( );

		void draw_scrollbar ( uint64_t id, math::rect track, scroller& item, float content, float page );

		void dock_handles ( );

		void draw_docks ( );

		void reset_layout ( );

		void draw_side_scrollbar ( uint64_t id, math::rect track, scroller& item, float content, float page );

		bool splitter ( uint64_t id, math::rect area, bool vertical );

		bool button ( uint64_t id, math::rect area, const wchar_t* label, uint32_t glyph, bool primary );

		bool icon_button ( uint64_t id, math::vec2 center, float size, uint32_t glyph, float glyph_size, const wchar_t* text, hit kind = hit::CLIENT );

		bool text_field ( uint64_t id, field& value, math::rect area, const wchar_t* placeholder, uint32_t glyph, render::font role );

		void focus_field ( uint64_t id, field& value, bool select );

		void section_heading ( math::rect area, const wchar_t* text, const wchar_t* detail );

		void key_cap ( math::vec2 at, const wchar_t* keys, render::color tint, bool right );

		void draw_shortcuts ( math::rect box );

	};

	int32_t tone_choice_count ( );

	tone tone_choice ( int32_t index );

	const char* tone_choice_key ( int32_t index );

	const wchar_t* tone_choice_label ( int32_t index );

	const wchar_t* command_label ( command action );

	const wchar_t* command_keys ( command action );

	extern const uint32_t dark_tones [ ];

	extern const uint32_t light_tones [ ];

	extern const float tone_alpha [ static_cast < int32_t > ( tone::COUNT ) ] [ 2 ];

}