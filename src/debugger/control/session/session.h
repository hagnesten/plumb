#pragma once

#include "base/types/types.h"
#include "base/text/text.h"

namespace debugger {

	enum class status : int32_t {

		IDLE,
		RUNNING,
		PAUSED,
		EXITED,
		FAILED,

	};

	enum class order : int32_t {

		NONE,
		CONTINUE,
		STEP_INTO,
		STEP_OVER,
		PAUSE,
		STOP,
		STEP_OUT,
		RUN_TO,
		DETACH,
		TRACE,
		CALL,

	};

	enum class register_set : uint8_t {

		X86,
		ARM64,
		ARM,
		RISCV,
		MIPS,
		PPC,

	};

	constexpr int32_t register_room = 48;

	constexpr int32_t frame_room = 64;

	constexpr int32_t vector_room = 16;

	enum class point_kind : int32_t {

		CODE,
		WRITE,
		ACCESS,
		EXECUTE,

	};

	enum class fault_mode : int32_t {

		BREAK,
		SECOND_CHANCE,
		PASS,
		HANDLE,

	};

	struct point_spec {

		base::text module;
		uint64_t offset = 0;
		point_kind kind = point_kind::CODE;
		int32_t length = 1;
		base::text condition;
		base::text log;
		bool log_only = false;

	};

	struct exception_rule {

		uint32_t code = 0;
		fault_mode mode = fault_mode::BREAK;

	};

	struct frame_entry {

		uint64_t pc = 0;
		uint64_t sp = 0;
		bool from_tables = false;

	};

	struct snapshot {

		status state = status::IDLE;
		uint64_t image_base = 0;
		uint64_t pc = 0;
		uint64_t registers [ register_room ] = { };
		register_set set = register_set::X86;
		bool wide = true;
		bool attached = false;
		uint32_t exit_code = 0;
		uint32_t serial = 0;
		uint32_t process_id = 0;
		uint32_t thread_id = 0;
		wchar_t note [ 200 ] = { };
		uint64_t stack [ 64 ] = { };
		int32_t stack_count = 0;
		frame_entry frames [ frame_room ] = { };
		int32_t frame_count = 0;
		uint8_t vectors [ vector_room ] [ 32 ] = { };
		int32_t vector_count = 0;
		bool avx = false;
		uint32_t mxcsr = 0;
		int64_t trace_left = 0;

	};

	bool launch ( uint32_t id, const wchar_t* path, const wchar_t* arguments, const wchar_t* module, uint64_t entry_rva, bool wide );

	bool start ( const wchar_t* path, const wchar_t* arguments, const wchar_t* module, uint64_t entry_rva, bool wide );

	bool attach ( uint32_t process_id, const wchar_t* module, uint64_t entry_rva, bool wide );

	void send ( order value );

	void run_to ( uint64_t rva );

	snapshot read ( );

	bool active ( );

	bool write_register ( int32_t index, uint64_t value );

	bool write_vector ( int32_t index, const uint8_t* bytes, int32_t size );

	void set_point_specs ( const point_spec* specs, int32_t count );

	void set_exception_rules ( const exception_rule* rules, int32_t count );

	bool start_trace ( int64_t steps, const wchar_t* path );

	bool features_supported ( );

}