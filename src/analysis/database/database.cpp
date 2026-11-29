#include "analysis/database/database.h"
#include "analysis/machine/machine.h"
#include "analysis/bytecode/bytecode.h"
#include "analysis/managed/managed.h"
#include "base/strings/strings.h"
#include "x86/decoder/decoder.h"
#include "arm64/decoder/decoder.h"

int32_t analysis::ones ( uint64_t value ) {

	return __builtin_popcountll ( value );

}

int32_t analysis::lowest ( uint64_t value ) {

	return __builtin_ctzll ( value );

}

bool analysis::bit ( const uint64_t* words, uint64_t index ) {

	return ( words [ index >> 6 ] >> ( index & 63 ) ) & 1;

}

uint64_t analysis::rank ( const uint64_t* words, const uint32_t* directory, uint64_t index ) {

	uint64_t block = index >> 9;
	uint64_t word = index >> 6;
	uint64_t total = directory [ block ];

	for ( uint64_t w = block << 3; w < word; w++ )
		total += static_cast < uint64_t > ( ones ( words [ w ] ) );

	if ( index & 63 )
		total += static_cast < uint64_t > ( ones ( words [ word ] & ( ( 1ull << ( index & 63 ) ) - 1 ) ) );

	return total;

}

analysis::database::~database ( ) {

	clear ( );

}

void analysis::database::clear ( ) {

	for ( code_map& map : maps ) {

		runtime_release ( map.starts );
		runtime_release ( map.covered );
		runtime_release ( map.labels );
		runtime_release ( map.thumb );
		runtime_release ( map.data );
		runtime_release ( map.start_rank );
		runtime_release ( map.label_rank );

	}

	maps.clear ( );
	functions.clear ( );
	chunks.clear ( );
	refs.clear ( );
	tables.clear ( );
	names.clear ( );
	stops.clear ( );
	bytecode_release ( *this );
	file = nullptr;
	sixteen = false;
	arm = false;
	cpu = isa::X86;
	big = false;
	release6 = false;
	xlen = 32;
	gp = 0;
	got_low = 0;
	got_high = 0;
	ready = false;
	decoded = 0;
	code_bytes = 0;
	seconds = 0.0;

}

int32_t analysis::database::map_of ( uint64_t address ) const {

	if ( cpu == isa::JVM ) {

		int32_t low = 0;
		int32_t high = maps.count ( ) - 1;

		while ( low <= high ) {

			int32_t middle = ( low + high ) / 2;
			const code_map& map = maps [ static_cast < size_t > ( middle ) ];

			if ( address < map.start )
				high = middle - 1;
			else if ( address >= map.start + map.size )
				low = middle + 1;
			else
				return middle;

		}

		return -1;

	}

	for ( int32_t i = 0; i < maps.count ( ); i++ ) {

		const code_map& map = maps [ static_cast < size_t > ( i ) ];

		if ( address >= map.start && address < map.start + map.size )
			return i;

	}

	return -1;

}

bool analysis::database::is_start ( uint64_t address ) const {

	int32_t index = map_of ( address );

	if ( index < 0 )
		return false;

	const code_map& map = maps [ static_cast < size_t > ( index ) ];

	return bit ( map.starts, address - map.start );

}

bool analysis::database::is_label ( uint64_t address ) const {

	int32_t index = map_of ( address );

	if ( index < 0 )
		return false;

	const code_map& map = maps [ static_cast < size_t > ( index ) ];

	return bit ( map.labels, address - map.start );

}

bool analysis::database::is_covered ( uint64_t address ) const {

	int32_t index = map_of ( address );

	if ( index < 0 )
		return false;

	const code_map& map = maps [ static_cast < size_t > ( index ) ];

	return bit ( map.covered, address - map.start );

}

uint64_t analysis::database::start_rank_at ( uint64_t address ) const {

	int32_t index = map_of ( address );

	if ( index < 0 )
		return 0;

	const code_map& map = maps [ static_cast < size_t > ( index ) ];

	return rank ( map.starts, map.start_rank, address - map.start );

}

uint64_t analysis::database::row_rank_within ( const code_map& map, uint64_t address ) const {

	uint64_t offset = address <= map.start ? 0 : base::min ( address - map.start, map.size );

	return rank ( map.starts, map.start_rank, offset ) + rank ( map.labels, map.label_rank, offset );

}

uint64_t analysis::database::row_rank ( uint64_t address ) const {

	int32_t index = map_of ( address );

	if ( index < 0 ) {

		const code_map* before = nullptr;

		for ( const code_map& map : maps ) {

			if ( address >= map.start + map.size && ( !before || map.start > before->start ) )
				before = &map;

		}

		if ( before )
			return rank ( before->starts, before->start_rank, before->size ) + rank ( before->labels, before->label_rank, before->size );

		return 0;

	}

	const code_map& map = maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;

	return rank ( map.starts, map.start_rank, offset ) + rank ( map.labels, map.label_rank, offset );

}

uint64_t analysis::database::row_address ( uint64_t from, uint64_t to, uint64_t row, bool& label ) const {

	int32_t index = map_of ( from );

	label = false;

	if ( index < 0 )
		return from;

	const code_map& map = maps [ static_cast < size_t > ( index ) ];
	uint64_t low = from - map.start;
	uint64_t high = base::min ( to, map.start + map.size ) - map.start;
	uint64_t origin = rank ( map.starts, map.start_rank, low ) + rank ( map.labels, map.label_rank, low );
	uint64_t wanted = origin + row;
	uint64_t a = low;
	uint64_t b = high;

	while ( a + 1 < b ) {

		uint64_t middle = a + ( b - a ) / 2;
		uint64_t count = rank ( map.starts, map.start_rank, middle ) + rank ( map.labels, map.label_rank, middle );

		if ( count <= wanted )
			a = middle;
		else
			b = middle;

	}

	uint64_t before = rank ( map.starts, map.start_rank, a ) + rank ( map.labels, map.label_rank, a );

	label = bit ( map.labels, a ) && before == wanted;

	return map.start + a;

}

uint64_t analysis::database::instruction_at ( uint64_t address ) const {

	int32_t index = map_of ( address );

	if ( index < 0 )
		return address;

	const code_map& map = maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;

	if ( !bit ( map.covered, offset ) )
		return address;

	for ( uint64_t back = 0; back < 16 && back <= offset; back++ ) {

		if ( bit ( map.starts, offset - back ) )
			return address - back;

	}

	return address;

}

uint64_t analysis::database::covered_end ( uint64_t address, uint64_t limit ) const {

	int32_t index = map_of ( address );

	if ( index < 0 )
		return address;

	const code_map& map = maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;
	uint64_t stop = base::min ( limit, map.start + map.size ) - map.start;

	while ( offset < stop ) {

		uint64_t word = map.covered [ offset >> 6 ] >> ( offset & 63 );
		uint64_t inverse = ~word;

		if ( ( offset & 63 ) )
			inverse &= ( 1ull << ( 64 - ( offset & 63 ) ) ) - 1;

		if ( inverse ) {

			offset += static_cast < uint64_t > ( lowest ( inverse ) );

			break;

		}

		offset = ( offset | 63 ) + 1;

	}

	return map.start + base::min ( offset, stop );

}

uint64_t analysis::database::uncovered_end ( uint64_t address, uint64_t limit ) const {

	int32_t index = map_of ( address );

	if ( index < 0 )
		return limit;

	const code_map& map = maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;
	uint64_t stop = base::min ( limit, map.start + map.size ) - map.start;

	while ( offset < stop ) {

		uint64_t word = map.covered [ offset >> 6 ] >> ( offset & 63 );

		if ( word ) {

			offset += static_cast < uint64_t > ( lowest ( word ) );

			break;

		}

		offset = ( offset | 63 ) + 1;

	}

	return map.start + base::min ( offset, stop );

}

int32_t analysis::database::function_at ( uint64_t address ) const {

	int32_t low = 0;
	int32_t high = functions.count ( ) - 1;

	if ( high < 0 || functions [ 0 ].start > address )
		return -1;

	while ( low < high ) {

		int32_t middle = ( low + high + 1 ) / 2;

		if ( functions [ static_cast < size_t > ( middle ) ].start <= address )
			low = middle;
		else
			high = middle - 1;

	}

	const function_info& item = functions [ static_cast < size_t > ( low ) ];

	return address < item.end || address == item.start ? low : -1;

}

int32_t analysis::database::function_starting ( uint64_t address ) const {

	int32_t found = function_at ( address );

	return found >= 0 && functions [ static_cast < size_t > ( found ) ].start == address ? found : -1;

}

int32_t analysis::database::chunk_at ( uint64_t address ) const {

	int32_t low = 0;
	int32_t high = chunks.count ( ) - 1;

	if ( high < 0 || chunks [ 0 ].start > address )
		return -1;

	while ( low < high ) {

		int32_t middle = ( low + high + 1 ) / 2;

		if ( chunks [ static_cast < size_t > ( middle ) ].start <= address )
			low = middle;
		else
			high = middle - 1;

	}

	return address < chunks [ static_cast < size_t > ( low ) ].end ? low : -1;

}

int32_t analysis::database::table_at ( uint64_t address ) const {

	for ( int32_t i = 0; i < tables.count ( ); i++ ) {

		const jump_table& item = tables [ static_cast < size_t > ( i ) ];

		if ( address >= item.table && address < item.table + static_cast < uint64_t > ( item.count ) * item.entry_size )
			return i;

		if ( item.index_table && address >= item.index_table && address < item.index_table + item.index_count )
			return i;

	}

	return -1;

}

int32_t analysis::database::table_for_jump ( uint64_t address ) const {

	for ( int32_t i = 0; i < tables.count ( ); i++ ) {

		if ( tables [ static_cast < size_t > ( i ) ].jump == address )
			return i;

	}

	return -1;

}

void analysis::database::refs_to ( uint64_t target, int32_t& first, int32_t& count ) const {

	first = 0;
	count = 0;

	if ( !file || target < file->base || target - file->base > 0xFFFFFFFFull )
		return;

	uint32_t key = static_cast < uint32_t > ( target - file->base );
	int32_t low = 0;
	int32_t high = refs.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( refs [ static_cast < size_t > ( middle ) ].target < key )
			low = middle + 1;
		else
			high = middle;

	}

	first = low;

	while ( low + count < refs.count ( ) && refs [ static_cast < size_t > ( low + count ) ].target == key )
		count++;

}

bool analysis::database::decode ( uint64_t address, x86::instruction& out ) const {

	if ( arm || cpu != isa::X86 )
		return false;

	int32_t index = map_of ( address );

	if ( index < 0 || !file )
		return false;

	const code_map& map = maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;

	if ( offset >= map.decodable )
		return false;

	if ( sixteen )
		return x86::decode ( file->data + map.offset + offset, static_cast < size_t > ( map.decodable - offset ), address, x86::mode::M16, out );

	return x86::decode ( file->data + map.offset + offset, static_cast < size_t > ( map.decodable - offset ), address, long_mode, out );

}

bool analysis::database::decode_arm ( uint64_t address, arm64::instruction& out ) const {

	int32_t index = map_of ( address );

	if ( !arm || index < 0 || !file || ( address & 3 ) )
		return false;

	const code_map& map = maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = address - map.start;

	if ( offset + 4 > map.decodable )
		return false;

	return arm64::decode ( file->data + map.offset + offset, 4, address, out );

}

bool analysis::database::risc ( ) const {

	return cpu == isa::ARM32 || cpu == isa::RISCV || cpu == isa::MIPS || cpu == isa::PPC || cpu == isa::DESCRIBED || bytecode ( );

}

bool analysis::database::bytecode ( ) const {

	return cpu == isa::DALVIK || cpu == isa::WASM;

}

bool analysis::database::managed ( ) const {

	return cpu == isa::CIL || cpu == isa::JVM;

}

bool analysis::database::flow_at ( uint64_t address, flow_step& out ) const {

	out = flow_step ( );
	out.site = address;

	if ( managed ( ) )
		return managed_flow ( *this, address, out );

	if ( risc ( ) )
		return machine_flow ( *this, address, out );

	if ( arm ) {

		arm64::instruction ins;

		if ( !decode_arm ( address, ins ) )
			return false;

		out.next = ins.next ( );
		out.direct = ins.direct ( );
		out.target = out.direct ? ins.target ( ) : 0;

		switch ( ins.control ) {

			case arm64::flow::JUMP:
				out.control = x86::flow::JUMP;
				break;

			case arm64::flow::BRANCH:
				out.control = x86::flow::BRANCH;
				break;

			case arm64::flow::CALL:
				out.control = x86::flow::CALL;
				break;

			case arm64::flow::RETURN:
				out.control = x86::flow::RETURN;
				break;

			case arm64::flow::STOP:
				out.control = x86::flow::STOP;
				break;

			default:
				break;

		}

		return true;

	}

	x86::instruction ins;

	if ( !decode ( address, ins ) )
		return false;

	out.next = ins.next ( );
	out.direct = ins.direct ( );
	out.target = out.direct ? ins.target ( ) : 0;
	out.control = ins.control;

	return true;

}

bool analysis::table_entry ( const loader::binary& file, const jump_table& table, uint32_t index, uint64_t& target ) {

	uint64_t offset = 0;
	uint64_t size = table.entry_size;

	if ( !size || !file.offset_of ( table.table + static_cast < uint64_t > ( index ) * size, offset ) || offset + size > file.size )
		return false;

	uint64_t raw = size == 8 ? file.read64 ( offset ) : ( size == 4 ? file.read32 ( offset ) : ( size == 2 ? file.read16 ( offset ) : file.byte ( offset ) ) );

	if ( table.big_endian )
		raw = __builtin_bswap64 ( raw ) >> ( 64 - size * 8 );

	switch ( table.type ) {

		case table_kind::IMAGE_BASED:
			target = file.base + static_cast < uint32_t > ( raw );
			break;

		case table_kind::TABLE_BASED:
			target = table.anchor + static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( raw ) ) );
			break;

		case table_kind::SCALED: {

			uint32_t width = table.value_bits ? table.value_bits : static_cast < uint32_t > ( size * 8 );
			uint64_t mask = width >= 64 ? ~0ull : ( 1ull << width ) - 1;
			uint64_t value = raw & mask;

			if ( table.signed_entries && width < 64 && ( ( value >> ( width - 1 ) ) & 1 ) )
				value |= ~mask;

			target = table.anchor + ( value << table.shift );

			break;

		}

		default:
			target = raw;
			break;

	}

	if ( table.thumb_bit )
		target &= ~1ull;

	return true;

}

bool analysis::is_noreturn_name ( const wchar_t* name ) {

	static const wchar_t* const list [ ] = {
		L"ExitProcess", L"ExitThread", L"FreeLibraryAndExitThread", L"RtlExitUserThread", L"RtlExitUserProcess", L"NtTerminateProcess",
		L"exit", L"_exit", L"_Exit", L"abort", L"quick_exit", L"_invalid_parameter_noinfo_noreturn", L"__std_terminate", L"terminate",
		L"_CxxThrowException", L"__CxxFrameHandler_noreturn", L"RtlRaiseStatus", L"__fastfail", L"_amsg_exit", L"__report_gsfailure",
		L"__report_rangecheckfailure", L"__security_check_cookie_failure", L"longjmp", L"RaiseFailFastException"
	};

	if ( !name || !name [ 0 ] )
		return false;

	for ( const wchar_t* item : list ) {

		if ( base::same_text ( item, name ) )
			return true;

	}

	return false;

}

const wchar_t* analysis::ref_name ( ref type ) {

	switch ( type ) {

		case ref::CALL:
			return L"call";

		case ref::JUMP:
			return L"jump";

		case ref::BRANCH:
			return L"branch";

		case ref::READ:
			return L"read";

		case ref::WRITE:
			return L"write";

		case ref::ADDRESS:
			return L"address";

		case ref::POINTER:
			return L"pointer";

		default:
			return L"case";

	}

}