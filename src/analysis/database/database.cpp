#include "analysis/database/database.h"
#include "analysis/machine/machine.h"
#include "analysis/bytecode/bytecode.h"
#include "analysis/managed/managed.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"
#include "loader/crash/image/image.h"
#include "x86/decoder/decoder.h"
#include "arm64/decoder/decoder.h"
#include "analysis/real/lookup/lookup.h"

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
		runtime_release ( map.modes [ 0 ] );
		runtime_release ( map.modes [ 1 ] );
		runtime_release ( map.start_rank );
		runtime_release ( map.label_rank );

	}

	maps.clear ( );
	functions.clear ( );
	chunks.clear ( );
	refs.clear ( );
	spans.clear ( );
	tables.clear ( );
	names.clear ( );
	stops.clear ( );
	real.clear ( );
	bytecode_release ( *this );
	delete il_part;
	il_part = nullptr;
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

	if ( cpu == isa::JVM || cpu == isa::PYTHON || cpu == isa::LUA ) {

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

uint64_t analysis::ref_target_offset ( const xref& item ) {

	return static_cast < uint64_t > ( item.target ) | ( static_cast < uint64_t > ( item.high [ 0 ] ) << 32 ) | ( static_cast < uint64_t > ( item.high [ 1 ] & 15 ) << 40 );

}

uint64_t analysis::ref_source_offset ( const xref& item ) {

	return static_cast < uint64_t > ( item.source ) | ( static_cast < uint64_t > ( item.high [ 2 ] ) << 32 ) | ( static_cast < uint64_t > ( item.high [ 1 ] >> 4 ) << 40 );

}

void analysis::ref_pack ( xref& item, uint64_t target, uint64_t source ) {

	item.target = static_cast < uint32_t > ( target );
	item.source = static_cast < uint32_t > ( source );
	item.high [ 0 ] = static_cast < uint8_t > ( target >> 32 );
	item.high [ 1 ] = static_cast < uint8_t > ( ( ( target >> 40 ) & 15 ) | ( ( ( source >> 40 ) & 15 ) << 4 ) );
	item.high [ 2 ] = static_cast < uint8_t > ( source >> 32 );

}

void analysis::database::plan_spans ( const loader::binary& source ) {

	spans.clear ( );

	bool narrow = true;

	for ( int32_t i = 1; i < source.sections.count ( ) && narrow; i++ ) {

		const loader::section& item = source.sections [ static_cast < size_t > ( i ) ];
		uint64_t extent = base::max ( item.size, item.raw );

		if ( !extent )
			continue;

		if ( item.address < source.base || extent > ref_empty_extent || item.address - source.base > ref_empty_extent - extent )
			narrow = false;

	}

	if ( narrow )
		return;

	base::list < ref_span > pieces;

	for ( int32_t i = 1; i < source.sections.count ( ); i++ ) {

		const loader::section& item = source.sections [ static_cast < size_t > ( i ) ];
		uint64_t extent = base::max ( item.size, item.raw );
		uint64_t room = item.address ? 0 - item.address : ~0ull;

		if ( !item.raw )
			extent = base::min ( extent, ref_empty_extent );

		extent = base::min ( extent, room );

		if ( !extent )
			continue;

		ref_span& piece = pieces.emplace ( );

		piece.address = item.address;
		piece.size = extent;

	}

	base::sort ( pieces.data ( ), pieces.count ( ), [ ] ( const ref_span& a, const ref_span& b ) { return a.address < b.address; } );

	uint64_t offset = 0;
	uint64_t covered_last = 0;
	bool any = false;

	for ( const ref_span& piece : pieces ) {

		uint64_t start = piece.address;
		uint64_t length = piece.size;

		if ( any && start <= covered_last ) {

			uint64_t skip = covered_last - start + 1;

			if ( !skip || skip >= length )
				continue;

			start += skip;
			length -= skip;

		}

		if ( offset >= ref_offset_limit )
			break;

		length = base::min ( length, ref_offset_limit - offset );

		if ( !spans.empty ( ) && start - spans.back ( ).address == spans.back ( ).size )
			spans.back ( ).size += length;
		else {

			ref_span& made = spans.emplace ( );

			made.address = start;
			made.size = length;
			made.offset = offset;

		}

		offset += length;
		covered_last = start + length - 1;
		any = true;

	}

}

bool analysis::database::wide_refs ( ) const {

	return !spans.empty ( );

}

bool analysis::database::ref_offset ( uint64_t address, uint64_t& offset ) const {

	if ( spans.empty ( ) ) {

		offset = file ? static_cast < uint32_t > ( address - file->base ) : static_cast < uint32_t > ( address );

		return true;

	}

	int32_t low = 0;
	int32_t high = spans.count ( ) - 1;

	while ( low < high ) {

		int32_t middle = ( low + high + 1 ) / 2;

		if ( spans [ static_cast < size_t > ( middle ) ].address <= address )
			low = middle;
		else
			high = middle - 1;

	}

	const ref_span& item = spans [ static_cast < size_t > ( low ) ];

	if ( address < item.address || address - item.address >= item.size )
		return false;

	offset = item.offset + ( address - item.address );

	return true;

}

uint64_t analysis::database::ref_address ( uint64_t offset ) const {

	if ( spans.empty ( ) )
		return ( file ? file->base : 0 ) + offset;

	int32_t low = 0;
	int32_t high = spans.count ( ) - 1;

	while ( low < high ) {

		int32_t middle = ( low + high + 1 ) / 2;

		if ( spans [ static_cast < size_t > ( middle ) ].offset <= offset )
			low = middle;
		else
			high = middle - 1;

	}

	const ref_span& item = spans [ static_cast < size_t > ( low ) ];

	return item.address + ( offset - item.offset );

}

uint64_t analysis::database::ref_target ( const xref& item ) const {

	if ( spans.empty ( ) )
		return ( file ? file->base : 0 ) + item.target;

	return ref_address ( ref_target_offset ( item ) );

}

uint64_t analysis::database::ref_source ( const xref& item ) const {

	if ( spans.empty ( ) )
		return ( file ? file->base : 0 ) + item.source;

	return ref_address ( ref_source_offset ( item ) );

}

bool analysis::database::make_ref ( uint64_t target, uint64_t source, ref type, xref& out ) const {

	uint64_t target_at = 0;
	uint64_t source_at = 0;

	if ( !ref_offset ( target, target_at ) || !ref_offset ( source, source_at ) )
		return false;

	out = xref ( );
	ref_pack ( out, target_at, source_at );
	out.type = type;

	return true;

}

uint64_t analysis::database::image_base_at ( uint64_t address ) const {

	if ( !file )
		return 0;

	if ( file->crash ) {

		int32_t owner = loader::crash_module_at ( *file->crash, address );

		if ( owner >= 0 )
			return file->crash->modules [ static_cast < size_t > ( owner ) ].base;

	}

	return file->base;

}

void analysis::database::refs_to ( uint64_t target, int32_t& first, int32_t& count ) const {

	first = 0;
	count = 0;

	if ( !file )
		return;

	if ( !spans.empty ( ) ) {

		uint64_t wanted = 0;

		if ( !ref_offset ( target, wanted ) )
			return;

		int32_t bottom = 0;
		int32_t top = refs.count ( );

		while ( bottom < top ) {

			int32_t middle = ( bottom + top ) / 2;

			if ( ref_target_offset ( refs [ static_cast < size_t > ( middle ) ] ) < wanted )
				bottom = middle + 1;
			else
				top = middle;

		}

		first = bottom;

		while ( bottom + count < refs.count ( ) && ref_target_offset ( refs [ static_cast < size_t > ( bottom + count ) ] ) == wanted )
			count++;

		return;

	}

	if ( target < file->base || target - file->base > 0xFFFFFFFFull )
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
		return real_decode ( *file, file->data + map.offset + offset, static_cast < size_t > ( map.decodable - offset ), address, real_cs_base ( *this, address ), out );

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

	return cpu == isa::CIL || cpu == isa::JVM || cpu == isa::PYTHON || cpu == isa::LUA;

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

bool analysis::database::call_returns ( uint64_t address ) const {

	if ( !file || cpu != isa::X86 || sixteen || !is_start ( address ) )
		return true;

	x86::instruction ins;

	if ( !decode ( address, ins ) || ins.control != x86::flow::CALL )
		return true;

	if ( ins.direct ( ) ) {

		int32_t index = function_starting ( ins.target ( ) );

		return index < 0 || !( functions [ static_cast < size_t > ( index ) ].flags & NORETURN );

	}

	uint64_t slot = 0;

	if ( !ins.memory_target ( slot ) )
		return true;

	for ( const loader::import& item : file->imports ) {

		if ( item.slot == slot )
			return !is_noreturn_name ( item.name.get ( ) );

	}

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
			target = table.anchor + static_cast < uint32_t > ( raw );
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

		case table_kind::SEGMENT_RELATIVE:
			target = ( ( raw >> 16 ) & 0xFFFF ) * 16 + ( raw & 0xFFFF );
			break;

		case table_kind::STUBS:
			target = table.table + static_cast < uint64_t > ( index ) * size;
			break;

		case table_kind::SPLIT: {

			uint64_t high = 0;

			if ( !file.offset_of ( table.index_table + index, high ) || high >= file.size )
				return false;

			target = table.anchor + ( ( raw & 0xFF ) | ( static_cast < uint64_t > ( file.byte ( high ) ) << 8 ) );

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

	wchar_t plain [ 64 ];

	if ( name [ 0 ] == L'?' ) {

		int32_t length = 0;

		while ( name [ length + 1 ] && name [ length + 1 ] != L'@' && length < 63 ) {

			plain [ length ] = name [ length + 1 ];
			length++;

		}

		if ( !length || name [ length + 1 ] != L'@' || name [ length + 2 ] != L'@' )
			return false;

		plain [ length ] = 0;
		name = plain;

	}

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

		case ref::DIRECTORY:
			return L"directory";

		default:
			return L"case";

	}

}