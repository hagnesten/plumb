#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "loader/binary/binary.h"
#include "x86/instruction/instruction.h"
#include "arm64/instruction/instruction.h"
#include "analysis/real/state/state.h"

namespace analysis {

	enum function_bits : uint32_t {

		FROM_ENTRY = 1,
		FROM_EXPORT = 2,
		FROM_TLS = 4,
		FROM_PDATA = 8,
		FROM_CALL = 16,
		FROM_POINTER = 32,
		FROM_PROLOGUE = 64,
		THUNK = 128,
		NORETURN = 256,
		LEAF = 512,
		NAMED = 1024,
		FROM_JUMP = 2048,
		FROM_SYMBOLS = 4096,

	};

	enum class ref : uint8_t {

		CALL,
		JUMP,
		BRANCH,
		READ,
		WRITE,
		ADDRESS,
		POINTER,
		TABLE,
		DIRECTORY,

	};

	enum class table_kind : uint8_t {

		IMAGE_BASED,
		TABLE_BASED,
		POINTERS,
		SCALED,
		SEGMENT_RELATIVE,
		STUBS,
		SPLIT,

	};

	enum class isa : uint8_t {

		X86,
		ARM64,
		ARM32,
		RISCV,
		MIPS,
		DALVIK,
		WASM,
		CIL,
		JVM,
		PPC,
		DESCRIBED,
		PYTHON,
		LUA,

	};

	struct bytecode_state;

	struct function_info {

		uint64_t start = 0;
		uint64_t end = 0;
		uint32_t flags = 0;
		uint32_t instructions = 0;
		uint32_t blocks = 0;
		uint32_t callers = 0;
		int32_t name = -1;
		int32_t import = -1;

	};

	struct chunk_info {

		uint64_t start = 0;
		uint64_t end = 0;
		uint64_t owner = 0;

	};

	struct xref {

		uint32_t target = 0;
		uint32_t source = 0;
		ref type = ref::CALL;
		uint8_t high [ 3 ] = { };

	};

	struct ref_span {

		uint64_t address = 0;
		uint64_t size = 0;
		uint64_t offset = 0;

	};

	constexpr uint64_t ref_offset_limit = 1ull << 44;

	constexpr uint64_t ref_empty_extent = 1ull << 32;

	struct jump_table {

		uint64_t jump = 0;
		uint64_t table = 0;
		uint64_t index_table = 0;
		uint32_t count = 0;
		uint32_t index_count = 0;
		uint64_t anchor = 0;
		uint8_t entry_size = 4;
		table_kind type = table_kind::IMAGE_BASED;
		uint8_t shift = 0;
		uint8_t value_bits = 0;
		bool signed_entries = false;
		bool big_endian = false;
		bool thumb_bit = false;

	};

	struct flow_step {

		uint64_t next = 0;
		uint64_t target = 0;
		uint64_t site = 0;
		x86::flow control = x86::flow::NONE;
		bool direct = false;

	};

	struct code_map {

		uint64_t start = 0;
		uint64_t size = 0;
		uint64_t decodable = 0;
		uint64_t offset = 0;
		int32_t section = 0;
		uint64_t* starts = nullptr;
		uint64_t* covered = nullptr;
		uint64_t* labels = nullptr;
		uint64_t* thumb = nullptr;
		uint64_t* data = nullptr;
		uint64_t* modes [ 2 ] = { };
		uint32_t* start_rank = nullptr;
		uint32_t* label_rank = nullptr;
		uint64_t words = 0;

	};

	enum class class_source : uint8_t {

		MSVC_RTTI,
		ITANIUM_RTTI,
		CONSTRUCTOR,

	};

	struct class_info {

		base::text name;
		uint64_t locator = 0;
		uint64_t vtable = 0;
		int32_t methods = 0;
		int32_t offset = 0;
		int32_t first_base = 0;
		int32_t base_count = 0;
		class_source source = class_source::MSVC_RTTI;

	};

	struct virtual_slot {

		uint64_t function = 0;
		int32_t owner = 0;
		int32_t slot = 0;

	};

	struct progress {

		volatile long stage = 0;
		volatile long done = 0;
		volatile long total = 0;

	};

	class database {

	public:

		database ( ) = default;

		database ( const database& ) = delete;

		database& operator= ( const database& ) = delete;

		~database ( );

		void clear ( );

		bool build ( const loader::binary& file, progress* report );

		int32_t map_of ( uint64_t address ) const;

		bool is_start ( uint64_t address ) const;

		bool is_label ( uint64_t address ) const;

		bool is_covered ( uint64_t address ) const;

		uint64_t row_rank ( uint64_t address ) const;

		uint64_t row_rank_within ( const code_map& map, uint64_t address ) const;

		uint64_t start_rank_at ( uint64_t address ) const;

		uint64_t row_address ( uint64_t from, uint64_t to, uint64_t row, bool& label ) const;

		uint64_t instruction_at ( uint64_t address ) const;

		uint64_t covered_end ( uint64_t address, uint64_t limit ) const;

		uint64_t uncovered_end ( uint64_t address, uint64_t limit ) const;

		int32_t function_at ( uint64_t address ) const;

		int32_t function_starting ( uint64_t address ) const;

		int32_t chunk_at ( uint64_t address ) const;

		int32_t table_at ( uint64_t address ) const;

		int32_t table_for_jump ( uint64_t address ) const;

		int32_t class_at_vtable ( uint64_t address ) const;

		int32_t virtual_of ( uint64_t function ) const;

		void find_classes ( );

		void refs_to ( uint64_t target, int32_t& first, int32_t& count ) const;

		void plan_spans ( const loader::binary& source );

		bool wide_refs ( ) const;

		bool ref_offset ( uint64_t address, uint64_t& offset ) const;

		uint64_t ref_address ( uint64_t offset ) const;

		uint64_t ref_target ( const xref& item ) const;

		uint64_t ref_source ( const xref& item ) const;

		bool make_ref ( uint64_t target, uint64_t source, ref type, xref& out ) const;

		uint64_t image_base_at ( uint64_t address ) const;

		bool decode ( uint64_t address, x86::instruction& out ) const;

		bool decode_arm ( uint64_t address, arm64::instruction& out ) const;

		bool flow_at ( uint64_t address, flow_step& out ) const;

		bool call_returns ( uint64_t address ) const;

		bool risc ( ) const;

		bool bytecode ( ) const;

		bool managed ( ) const;

		const loader::binary* file = nullptr;
		database* il_part = nullptr;
		bool long_mode = true;
		bool sixteen = false;
		bool arm = false;
		isa cpu = isa::X86;
		bool big = false;
		bool release6 = false;
		uint8_t xlen = 32;
		uint64_t gp = 0;
		uint64_t gp2 = 0;
		uint64_t got_low = 0;
		uint64_t got_high = 0;
		bool ready = false;
		double seconds = 0.0;
		int32_t threads = 1;
		int32_t thread_limit = 0;
		uint64_t decoded = 0;
		uint64_t code_bytes = 0;
		base::list < code_map > maps;
		base::list < function_info > functions;
		base::list < chunk_info > chunks;
		base::list < xref > refs;
		base::list < ref_span > spans;
		base::list < jump_table > tables;
		base::list < base::text > names;
		base::list < class_info > classes;
		base::list < base::text > class_bases;
		base::list < virtual_slot > virtuals;
		base::list < uint64_t > stops;
		base::list < real_assume > real;
		bytecode_state* code_state = nullptr;

	};

	bool is_noreturn_name ( const wchar_t* name );

	const wchar_t* ref_name ( ref type );

	uint64_t ref_target_offset ( const xref& item );

	uint64_t ref_source_offset ( const xref& item );

	void ref_pack ( xref& item, uint64_t target, uint64_t source );

	bool table_entry ( const loader::binary& file, const jump_table& table, uint32_t index, uint64_t& target );

	uint64_t rank ( const uint64_t* words, const uint32_t* directory, uint64_t index );

	int32_t ones ( uint64_t value );

	int32_t lowest ( uint64_t value );

	bool bit ( const uint64_t* words, uint64_t index );

}