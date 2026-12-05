#include "loader/macho/macho.h"
#include "loader/objc/runtime/runtime.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

uint8_t loader::macho_reader::u8 ( uint64_t at ) const {

	return at < size ? data [ at ] : 0;

}

uint16_t loader::macho_reader::u16 ( uint64_t at ) const {

	if ( at + 2 > size )
		return 0;

	return big ? static_cast < uint16_t > ( ( data [ at ] << 8 ) | data [ at + 1 ] ) : static_cast < uint16_t > ( data [ at ] | ( data [ at + 1 ] << 8 ) );

}

uint32_t loader::macho_reader::u32 ( uint64_t at ) const {

	if ( at + 4 > size )
		return 0;

	uint32_t value = 0;

	for ( int32_t i = 0; i < 4; i++ )
		value |= static_cast < uint32_t > ( data [ at + static_cast < uint64_t > ( i ) ] ) << ( big ? ( 3 - i ) * 8 : i * 8 );

	return value;

}

uint64_t loader::macho_reader::u64 ( uint64_t at ) const {

	uint64_t low = u32 ( at );
	uint64_t high = u32 ( at + 4 );

	return big ? ( low << 32 ) | high : ( high << 32 ) | low;

}

uint64_t loader::macho_reader::word ( uint64_t at ) const {

	return wide ? u64 ( at ) : u32 ( at );

}

uint64_t loader::macho_reader::uleb ( uint64_t& at, uint64_t end ) const {

	uint64_t value = 0;
	uint32_t shift = 0;

	while ( at < end && at < size ) {

		uint8_t c = data [ at++ ];

		if ( shift < 64 )
			value |= static_cast < uint64_t > ( c & 0x7F ) << shift;

		shift += 7;

		if ( !( c & 0x80 ) )
			break;

	}

	return value;

}

int64_t loader::macho_reader::sleb ( uint64_t& at, uint64_t end ) const {

	uint64_t value = 0;
	uint32_t shift = 0;
	uint8_t c = 0;

	while ( at < end && at < size ) {

		c = data [ at++ ];

		if ( shift < 64 )
			value |= static_cast < uint64_t > ( c & 0x7F ) << shift;

		shift += 7;

		if ( !( c & 0x80 ) )
			break;

	}

	if ( shift < 64 && ( c & 0x40 ) )
		value |= ~0ull << shift;

	return static_cast < int64_t > ( value );

}

int32_t loader::macho_reader::cstring ( uint64_t at, uint64_t end, wchar_t* out, int32_t room ) const {

	int32_t scanned = 0;
	int32_t kept = 0;

	while ( at < end && at < size && data [ at ] ) {

		if ( kept < room - 1 )
			out [ kept++ ] = static_cast < wchar_t > ( data [ at ] );

		at++;
		scanned++;

	}

	if ( room > 0 )
		out [ kept ] = 0;

	return scanned;

}

loader::machine loader::macho_machine ( uint32_t cpu ) {

	switch ( cpu ) {

		case 7:
			return machine::X86;

		case 0x01000007u:
			return machine::X64;

		case 12:
			return machine::ARM;

		case 0x0100000Cu:
		case 0x0200000Cu:
			return machine::ARM64;

		default:
			return machine::UNKNOWN;

	}

}

const wchar_t* loader::macho_cpu_name ( uint32_t cpu, uint32_t subtype ) {

	uint32_t variant = subtype & 0x00FFFFFFu;

	switch ( cpu ) {

		case 7:
			return L"i386";

		case 0x01000007u:
			return variant == 8 ? L"x86_64h" : L"x86_64";

		case 12:

			switch ( variant ) {

				case 6: return L"armv6";
				case 9: return L"armv7";
				case 10: return L"armv7f";
				case 11: return L"armv7s";
				case 12: return L"armv7k";
				case 14: return L"armv6m";
				case 15: return L"armv7m";
				case 16: return L"armv7em";
				default: return L"arm";

			}

		case 0x0100000Cu:
			return variant == 2 ? L"arm64e" : L"arm64";

		case 0x0200000Cu:
			return L"arm64_32";

		case 18:
			return L"ppc";

		case 0x01000012u:
			return L"ppc64";

		case 6:
			return L"m68k";

		case 10:
			return L"m88k";

		case 14:
			return L"sparc";

		case 11:
			return L"hppa";

		default:
			return L"Unknown";

	}

}

const wchar_t* loader::macho_file_type ( uint32_t type ) {

	switch ( type ) {

		case 1: return L"object";
		case 2: return L"executable";
		case 3: return L"fixed VM library";
		case 4: return L"core dump";
		case 5: return L"preloaded executable";
		case 6: return L"dynamic library";
		case 7: return L"dynamic linker";
		case 8: return L"bundle";
		case 9: return L"dynamic library stub";
		case 10: return L"debug symbols";
		case 11: return L"kernel extension";
		case 12: return L"file set";
		default: return L"image";

	}

}

bool loader::macho_strip ( wchar_t* text ) {

	if ( text [ 0 ] != L'_' || !text [ 1 ] )
		return false;

	for ( int32_t i = 0; text [ i ]; i++ )
		text [ i ] = text [ i + 1 ];

	return true;

}

void loader::macho_walk_trie ( const macho_reader& r, uint64_t start, uint64_t end, uint64_t node, wchar_t* prefix, int32_t length, int32_t depth, int32_t& budget, uint64_t text, base::list < exported >& out, bool& stripped ) {

	if ( depth > 128 || budget <= 0 || node >= end - start )
		return;

	budget--;

	uint64_t at = start + node;
	uint64_t terminal = r.uleb ( at, end );
	uint64_t children = at + terminal;

	if ( terminal ) {

		uint64_t p = at;
		uint64_t flags = r.uleb ( p, end );
		wchar_t name [ 1024 ];

		for ( int32_t i = 0; i < length; i++ )
			name [ i ] = prefix [ i ];

		name [ length ] = 0;
		stripped = macho_strip ( name ) || stripped;

		exported& item = out.emplace ( );

		item.name.set ( name );

		if ( flags & 0x08 ) {

			r.uleb ( p, end );

			wchar_t target [ 512 ];

			r.cstring ( p, end, target, 512 );

			if ( target [ 0 ] )
				stripped = macho_strip ( target ) || stripped;

			item.forward.set ( target [ 0 ] ? target : name );

		} else {

			uint64_t value = r.uleb ( p, end );

			item.address = ( flags & 0x03 ) == 2 ? value : text + value;

		}

	}

	at = children;

	if ( at >= end )
		return;

	uint8_t count = r.u8 ( at++ );

	for ( uint8_t c = 0; c < count && at < end; c++ ) {

		int32_t scanned = r.cstring ( at, end, prefix + length, 1024 - length );

		at += static_cast < uint64_t > ( scanned ) + 1;

		uint64_t child = r.uleb ( at, end );

		if ( length + scanned >= 1023 )
			continue;

		macho_walk_trie ( r, start, end, child, prefix, length + scanned, depth + 1, budget, text, out, stripped );

	}

}

bool loader::macho_parse ( binary& file ) {

	if ( file.size < 28 || !file.data )
		return false;

	macho_reader r;

	r.data = file.data;
	r.size = file.size;
	r.big = true;

	uint32_t outer = r.u32 ( 0 );
	base::writer slices;
	int32_t slice_count = 0;
	uint64_t origin = 0;
	uint64_t span = file.size;

	if ( outer == 0xCAFEBABEu || outer == 0xCAFEBABFu ) {

		bool fat64 = outer == 0xCAFEBABFu;
		uint32_t count = r.u32 ( 4 );
		uint64_t step = fat64 ? 32 : 20;

		if ( !count || count > 64 || 8 + step * count > file.size )
			return false;

		int32_t chosen = -1;
		int32_t fallback = -1;
		int32_t first = -1;

		for ( uint32_t i = 0; i < count; i++ ) {

			uint64_t at = 8 + step * i;
			uint32_t cpu = r.u32 ( at );
			uint64_t offset = fat64 ? r.u64 ( at + 8 ) : r.u32 ( at + 8 );
			uint64_t length = fat64 ? r.u64 ( at + 16 ) : r.u32 ( at + 12 );

			if ( slice_count )
				slices.add ( L", " );

			slices.add ( macho_cpu_name ( cpu, r.u32 ( at + 4 ) ) );
			slice_count++;

			if ( offset >= file.size || length > file.size - offset || length < 28 )
				continue;

			if ( first < 0 )
				first = static_cast < int32_t > ( i );

			if ( cpu == 0x01000007u && chosen < 0 )
				chosen = static_cast < int32_t > ( i );
			else if ( cpu == 0x0100000Cu && fallback < 0 )
				fallback = static_cast < int32_t > ( i );

		}

		if ( chosen < 0 )
			chosen = fallback >= 0 ? fallback : first;

		if ( chosen < 0 )
			return false;

		uint64_t at = 8 + step * static_cast < uint64_t > ( chosen );

		origin = fat64 ? r.u64 ( at + 8 ) : r.u32 ( at + 8 );
		span = fat64 ? r.u64 ( at + 16 ) : r.u32 ( at + 12 );

	}

	r.data = file.data + origin;
	r.size = span;
	r.origin = origin;
	r.big = false;

	uint32_t magic = r.u32 ( 0 );

	if ( magic == 0xFEEDFACEu || magic == 0xFEEDFACFu )
		r.big = false;
	else if ( magic == 0xCEFAEDFEu || magic == 0xCFFAEDFEu )
		r.big = true;
	else
		return false;

	r.wide = magic == 0xFEEDFACFu || magic == 0xCFFAEDFEu;

	uint64_t header_bytes = r.wide ? 32 : 28;
	uint32_t cpu = r.u32 ( 4 );
	uint32_t subtype = r.u32 ( 8 );
	uint32_t file_type = r.u32 ( 12 );
	uint32_t command_count = r.u32 ( 16 );
	uint32_t command_bytes = r.u32 ( 20 );

	if ( header_bytes + command_bytes > r.size )
		return false;

	uint64_t pointer = r.wide ? 8 : 4;
	base::list < macho_segment > segments;
	base::list < macho_section > pieces;
	base::list < base::text > dylibs;
	base::text install_name;
	uint64_t main_offset = 0;
	uint64_t thread_entry = 0;
	bool has_main = false;
	bool has_thread = false;
	bool encrypted = false;
	uint32_t symbol_offset = 0;
	uint32_t symbol_count = 0;
	uint32_t string_offset = 0;
	uint32_t string_size = 0;
	uint32_t indirect_offset = 0;
	uint32_t indirect_count = 0;
	uint32_t bind_offset = 0;
	uint32_t bind_size = 0;
	uint32_t weak_offset = 0;
	uint32_t weak_size = 0;
	uint32_t lazy_offset = 0;
	uint32_t lazy_size = 0;
	uint32_t export_offset = 0;
	uint32_t export_size = 0;
	uint32_t chained_offset = 0;
	uint32_t chained_size = 0;
	uint32_t starts_offset = 0;
	uint32_t starts_size = 0;

	auto fixed_name = [ & ] ( uint64_t at, wchar_t* out ) {

		int32_t n = 0;

		for ( ; n < 16; n++ ) {

			uint8_t c = r.u8 ( at + static_cast < uint64_t > ( n ) );

			if ( !c )
				break;

			out [ n ] = static_cast < wchar_t > ( c );

		}

		out [ n ] = 0;

	};

	uint64_t at = header_bytes;
	uint64_t commands_end = header_bytes + command_bytes;

	for ( uint32_t i = 0; i < command_count && i < 65536; i++ ) {

		if ( at + 8 > commands_end )
			break;

		uint32_t command = r.u32 ( at );
		uint32_t length = r.u32 ( at + 4 );

		if ( length < 8 || at + length > commands_end )
			break;

		switch ( command ) {

			case 0x1:
			case 0x19: {

				bool big_segment = command == 0x19;
				macho_segment& segment = segments.emplace ( );

				fixed_name ( at + 8, segment.name );
				segment.address = big_segment ? r.u64 ( at + 24 ) : r.u32 ( at + 24 );
				segment.memory = big_segment ? r.u64 ( at + 32 ) : r.u32 ( at + 28 );
				segment.offset = big_segment ? r.u64 ( at + 40 ) : r.u32 ( at + 32 );
				segment.file = big_segment ? r.u64 ( at + 48 ) : r.u32 ( at + 36 );
				segment.initial = r.u32 ( at + ( big_segment ? 60 : 44 ) );
				segment.flags = r.u32 ( at + ( big_segment ? 68 : 52 ) );

				uint32_t count = r.u32 ( at + ( big_segment ? 64 : 48 ) );
				uint64_t step = big_segment ? 80 : 68;
				uint64_t first = at + ( big_segment ? 72 : 56 );

				for ( uint32_t k = 0; k < count && first + step * ( k + 1 ) <= at + length; k++ ) {

					uint64_t s = first + step * k;
					macho_section& piece = pieces.emplace ( );

					fixed_name ( s, piece.name );
					fixed_name ( s + 16, piece.segment );
					piece.address = big_segment ? r.u64 ( s + 32 ) : r.u32 ( s + 32 );
					piece.size = big_segment ? r.u64 ( s + 40 ) : r.u32 ( s + 36 );
					piece.offset = r.u32 ( s + ( big_segment ? 48 : 40 ) );
					piece.flags = r.u32 ( s + ( big_segment ? 64 : 56 ) );
					piece.first = r.u32 ( s + ( big_segment ? 68 : 60 ) );
					piece.stride = r.u32 ( s + ( big_segment ? 72 : 64 ) );

				}

				break;

			}

			case 0x2:
				symbol_offset = r.u32 ( at + 8 );
				symbol_count = r.u32 ( at + 12 );
				string_offset = r.u32 ( at + 16 );
				string_size = r.u32 ( at + 20 );
				break;

			case 0xB:
				indirect_offset = r.u32 ( at + 56 );
				indirect_count = r.u32 ( at + 60 );
				break;

			case 0xC:
			case 0x20:
			case 0x80000018u:
			case 0x8000001Fu:
			case 0x80000023u: {

				uint32_t name_at = r.u32 ( at + 8 );
				wchar_t path [ 512 ];

				r.cstring ( at + name_at, at + length, path, 512 );

				const wchar_t* leaf = path;

				for ( const wchar_t* p = path; *p; p++ ) {

					if ( *p == L'/' )
						leaf = p + 1;

				}

				dylibs.push ( base::text ( leaf [ 0 ] ? leaf : L"(unnamed)" ) );

				break;

			}

			case 0xD: {

				wchar_t path [ 512 ];

				r.cstring ( at + r.u32 ( at + 8 ), at + length, path, 512 );
				install_name.set ( path );

				break;

			}

			case 0x4:
			case 0x5: {

				uint64_t p = at + 8;

				while ( p + 8 <= at + length ) {

					uint32_t flavor = r.u32 ( p );
					uint32_t words = r.u32 ( p + 4 );
					uint64_t state = p + 8;

					if ( cpu == 0x01000007u && flavor == 4 )
						thread_entry = r.u64 ( state + 128 );
					else if ( cpu == 7 && flavor == 1 )
						thread_entry = r.u32 ( state + 40 );
					else if ( ( cpu == 0x0100000Cu || cpu == 0x0200000Cu ) && flavor == 6 )
						thread_entry = r.u64 ( state + 256 );
					else if ( cpu == 12 && flavor == 1 )
						thread_entry = r.u32 ( state + 60 );
					else if ( cpu == 18 && flavor == 1 )
						thread_entry = r.u32 ( state );
					else if ( cpu == 0x01000012u && flavor == 5 )
						thread_entry = r.u64 ( state );

					if ( thread_entry ) {

						has_thread = true;

						break;

					}

					if ( !words )
						break;

					p = state + static_cast < uint64_t > ( words ) * 4;

				}

				break;

			}

			case 0x80000028u:
				main_offset = r.u64 ( at + 8 );
				has_main = true;
				break;

			case 0x22:
			case 0x80000022u:
				bind_offset = r.u32 ( at + 16 );
				bind_size = r.u32 ( at + 20 );
				weak_offset = r.u32 ( at + 24 );
				weak_size = r.u32 ( at + 28 );
				lazy_offset = r.u32 ( at + 32 );
				lazy_size = r.u32 ( at + 36 );

				if ( !export_offset ) {

					export_offset = r.u32 ( at + 40 );
					export_size = r.u32 ( at + 44 );

				}

				break;

			case 0x80000033u:
				export_offset = r.u32 ( at + 8 );
				export_size = r.u32 ( at + 12 );
				break;

			case 0x80000034u:
				chained_offset = r.u32 ( at + 8 );
				chained_size = r.u32 ( at + 12 );
				break;

			case 0x26:
				starts_offset = r.u32 ( at + 8 );
				starts_size = r.u32 ( at + 12 );
				break;

			case 0x21:
			case 0x2C:
				encrypted = encrypted || r.u32 ( at + 16 ) != 0;
				break;

			default:
				break;

		}

		at += length;

	}

	file.type = r.wide ? format::MACHO64 : format::MACHO32;
	file.arch = macho_machine ( cpu );
	file.macho_cpu = cpu;
	file.macho_subtype = subtype;
	file.dll = file_type == 6 || file_type == 8;

	uint64_t text_address = 0;
	bool header_mapped = false;
	uint64_t lowest = ~0ull;

	for ( const macho_segment& segment : segments ) {

		if ( !segment.offset && segment.file && !header_mapped ) {

			text_address = segment.address;
			header_mapped = true;

		}

		if ( segment.memory && ( segment.initial || segment.file ) )
			lowest = base::min ( lowest, segment.address );

	}

	for ( const macho_section& piece : pieces )
		lowest = base::min ( lowest, piece.address );

	file.base = header_mapped ? text_address : ( lowest == ~0ull ? 0 : lowest );

	if ( !header_mapped )
		text_address = file.base;

	section& head = file.sections.emplace ( );
	const wchar_t* head_name = L"HEADER";

	for ( int32_t i = 0; head_name [ i ]; i++ )
		head.name [ i ] = head_name [ i ];

	head.address = file.base;
	head.size = header_mapped ? header_bytes + command_bytes : 0;
	head.raw = header_mapped ? base::min ( head.size, r.size ) : 0;
	head.offset = origin;
	head.type = kind::HEADER;
	head.read = true;
	file.header_size = static_cast < uint32_t > ( header_bytes + command_bytes );

	auto segment_of = [ & ] ( const wchar_t* name ) {

		for ( const macho_segment& segment : segments ) {

			if ( base::same_text ( segment.name, name ) )
				return &segment;

		}

		return static_cast < const macho_segment* > ( nullptr );

	};

	for ( macho_section& piece : pieces ) {

		const macho_segment* owner = segment_of ( piece.segment );
		uint32_t section_type = piece.flags & 0xFF;
		bool zero = section_type == 1 || section_type == 0x0C || section_type == 0x12;
		bool code = ( piece.flags & 0x80000400u ) != 0;
		bool constant = base::same_text ( piece.segment, L"__TEXT" ) || base::same_text ( piece.segment, L"__DATA_CONST" ) || base::same_text ( piece.segment, L"__AUTH_CONST" );
		uint32_t initial = owner ? owner->initial : 3;

		piece.index = file.sections.count ( );

		section& item = file.sections.emplace ( );
		base::writer label;

		label.add ( piece.segment ).add ( L"," ).add ( piece.name );

		for ( int32_t k = 0; label.text ( ) [ k ] && k < 31; k++ )
			item.name [ k ] = label.text ( ) [ k ];

		item.address = piece.address;
		item.size = piece.size;
		item.offset = origin + piece.offset;
		item.raw = zero || piece.offset >= r.size ? 0 : base::min ( piece.size, r.size - piece.offset );
		item.flags = piece.flags;
		item.read = ( initial & 1 ) != 0 || !initial;
		item.write = ( initial & 2 ) != 0 && !( owner && ( owner->flags & 0x10 ) ) && !constant;
		item.execute = code;
		item.type = code ? kind::CODE : ( zero ? kind::EMPTY : ( item.write ? kind::DATA : kind::CONSTANT ) );

	}

	if ( pieces.empty ( ) ) {

		for ( const macho_segment& segment : segments ) {

			if ( !segment.memory || ( !segment.initial && !segment.file ) )
				continue;

			section& item = file.sections.emplace ( );

			for ( int32_t k = 0; segment.name [ k ] && k < 16; k++ )
				item.name [ k ] = segment.name [ k ];

			item.address = segment.address;
			item.size = segment.memory;
			item.offset = origin + segment.offset;
			item.raw = segment.offset >= r.size ? 0 : base::min ( segment.file, r.size - segment.offset );
			item.read = ( segment.initial & 1 ) != 0;
			item.write = ( segment.initial & 2 ) != 0;
			item.execute = ( segment.initial & 4 ) != 0;
			item.type = item.execute ? kind::CODE : ( !item.raw ? kind::EMPTY : ( item.write ? kind::DATA : kind::CONSTANT ) );

		}

	}

	auto section_at = [ & ] ( uint64_t address ) {

		for ( int32_t i = 1; i < file.sections.count ( ); i++ ) {

			const section& item = file.sections [ static_cast < size_t > ( i ) ];

			if ( address >= item.address && address < item.address + base::max ( item.size, item.raw ) )
				return i;

		}

		return -1;

	};

	auto code_at = [ & ] ( uint64_t address ) {

		int32_t index = section_at ( address );

		return index > 0 && file.sections [ static_cast < size_t > ( index ) ].type == kind::CODE;

	};

	if ( has_main ) {

		file.entry = text_address + main_offset;

		for ( const macho_segment& segment : segments ) {

			if ( segment.file && main_offset >= segment.offset && main_offset < segment.offset + segment.file ) {

				file.entry = segment.address + ( main_offset - segment.offset );

				break;

			}

		}

	} else if ( has_thread )
		file.entry = thread_entry;

	if ( file.arch == machine::ARM )
		file.entry &= ~1ull;

	bool stripped = false;
	base::list < macho_symbol > table;

	if ( symbol_count && symbol_offset < r.size ) {

		uint64_t step = r.wide ? 16 : 12;
		uint64_t total = base::min ( static_cast < uint64_t > ( symbol_count ), ( r.size - symbol_offset ) / step );

		table.reserve ( static_cast < size_t > ( total ) );

		for ( uint64_t k = 0; k < total; k++ ) {

			uint64_t s = symbol_offset + k * step;
			macho_symbol& item = table.emplace ( );

			item.name = r.u32 ( s );
			item.type = r.u8 ( s + 4 );
			item.section = r.u8 ( s + 5 );
			item.desc = r.u16 ( s + 6 );
			item.value = r.wide ? r.u64 ( s + 8 ) : r.u32 ( s + 8 );

		}

	}

	uint64_t strings_end = base::min ( static_cast < uint64_t > ( string_offset ) + string_size, r.size );

	auto symbol_name = [ & ] ( const macho_symbol& item, wchar_t* out, int32_t room ) {

		out [ 0 ] = 0;

		if ( !string_size || item.name >= string_size )
			return 0;

		return r.cstring ( string_offset + item.name, strings_end, out, room );

	};

	auto signed_ordinal = [ ] ( uint32_t value ) {

		return value >= 0xF0 ? static_cast < int32_t > ( value ) - 0x100 : static_cast < int32_t > ( value );

	};

	base::list < macho_bind > binds;
	bool from_chained = false;
	bool from_opcodes = false;
	bool from_indirect = false;

	auto add_bind = [ & ] ( const wchar_t* name, int32_t ordinal, uint64_t slot, bool weak ) {

		if ( !name [ 0 ] || !slot || binds.count ( ) >= 1000000 )
			return;

		macho_bind& item = binds.emplace ( );

		item.name.set ( name );
		item.ordinal = ordinal;
		item.slot = slot;
		item.weak = weak;
		item.order = binds.count ( ) - 1;

	};

	auto run_binds = [ & ] ( uint32_t offset, uint32_t length, bool lazy, bool weak ) {

		if ( !length || offset >= r.size )
			return;

		uint64_t p = offset;
		uint64_t end = base::min ( static_cast < uint64_t > ( offset ) + length, r.size );
		int32_t ordinal = weak ? -100 : 0;
		uint32_t segment = 0;
		uint64_t delta = 0;
		uint32_t symbol_flags = 0;
		wchar_t name [ 512 ];
		int32_t steps = 0;

		name [ 0 ] = 0;

		auto bind_here = [ & ] ( ) {

			if ( weak && ( symbol_flags & 0x08 ) )
				return;

			if ( segment < segments.size ( ) )
				add_bind ( name, ordinal, segments [ segment ].address + delta, weak );

		};

		while ( p < end && steps++ < 4000000 ) {

			uint8_t value = r.u8 ( p++ );
			uint8_t op = value & 0xF0;
			uint8_t immediate = value & 0x0F;

			if ( op == 0x00 ) {

				if ( !lazy )
					break;

				continue;

			}

			if ( op == 0x10 )
				ordinal = immediate;
			else if ( op == 0x20 )
				ordinal = static_cast < int32_t > ( r.uleb ( p, end ) );
			else if ( op == 0x30 )
				ordinal = immediate ? static_cast < int32_t > ( static_cast < int8_t > ( 0xF0 | immediate ) ) : 0;
			else if ( op == 0x40 ) {

				symbol_flags = immediate;
				p += static_cast < uint64_t > ( r.cstring ( p, end, name, 512 ) ) + 1;

			} else if ( op == 0x60 )
				r.sleb ( p, end );
			else if ( op == 0x70 ) {

				segment = immediate;
				delta = r.uleb ( p, end );

			} else if ( op == 0x80 )
				delta += r.uleb ( p, end );
			else if ( op == 0x90 ) {

				bind_here ( );
				delta += pointer;

			} else if ( op == 0xA0 ) {

				bind_here ( );
				delta += r.uleb ( p, end ) + pointer;

			} else if ( op == 0xB0 ) {

				bind_here ( );
				delta += static_cast < uint64_t > ( immediate ) * pointer + pointer;

			} else if ( op == 0xC0 ) {

				uint64_t count = r.uleb ( p, end );
				uint64_t skip = r.uleb ( p, end );

				for ( uint64_t k = 0; k < count && k < 65536; k++ ) {

					bind_here ( );
					delta += skip + pointer;

				}

			} else if ( op == 0xD0 && immediate == 0 )
				r.uleb ( p, end );
			else if ( op != 0x50 )
				break;

		}

		from_opcodes = from_opcodes || binds.count ( ) > 0;

	};

	run_binds ( bind_offset, bind_size, false, false );
	run_binds ( lazy_offset, lazy_size, true, false );
	run_binds ( weak_offset, weak_size, false, true );

	if ( chained_size && chained_offset < r.size ) {

		uint64_t cf = chained_offset;
		uint64_t cf_end = base::min ( cf + chained_size, r.size );
		uint32_t starts = r.u32 ( cf + 4 );
		uint32_t imports_at = r.u32 ( cf + 8 );
		uint32_t names_at = r.u32 ( cf + 12 );
		uint32_t import_count = r.u32 ( cf + 16 );
		uint32_t import_format = r.u32 ( cf + 20 );
		base::list < macho_bind > targets;
		uint64_t entry_size = import_format == 3 ? 16 : ( import_format == 2 ? 8 : 4 );

		for ( uint32_t i = 0; i < import_count && cf + imports_at + entry_size * ( i + 1 ) <= cf_end; i++ ) {

			uint64_t e = cf + imports_at + entry_size * i;
			macho_bind& item = targets.emplace ( );
			uint64_t name_offset = 0;
			wchar_t name [ 512 ];

			if ( import_format == 3 ) {

				uint64_t value = r.u64 ( e );
				uint32_t ordinal = static_cast < uint32_t > ( value & 0xFFFF );

				item.ordinal = ordinal >= 0xFFF0 ? static_cast < int32_t > ( ordinal ) - 0x10000 : static_cast < int32_t > ( ordinal );
				item.weak = ( ( value >> 16 ) & 1 ) != 0;
				name_offset = value >> 32;

			} else {

				uint32_t value = r.u32 ( e );

				item.ordinal = signed_ordinal ( value & 0xFF );
				item.weak = ( ( value >> 8 ) & 1 ) != 0;
				name_offset = value >> 9;

			}

			r.cstring ( cf + names_at + name_offset, cf_end, name, 512 );
			item.name.set ( name );

		}

		uint32_t segment_count = r.u32 ( cf + starts );
		int32_t walked = 0;

		for ( uint32_t s = 0; s < segment_count && s < segments.size ( ) && s < 256; s++ ) {

			uint32_t info = r.u32 ( cf + starts + 4 + 4 * static_cast < uint64_t > ( s ) );

			if ( !info )
				continue;

			uint64_t seg_at = cf + starts + info;
			uint16_t page_size = r.u16 ( seg_at + 4 );
			uint16_t pointer_format = r.u16 ( seg_at + 6 );
			uint16_t page_count = r.u16 ( seg_at + 20 );
			const macho_segment& segment = segments [ s ];

			for ( uint16_t page = 0; page < page_count; page++ ) {

				uint16_t first = r.u16 ( seg_at + 22 + 2 * static_cast < uint64_t > ( page ) );

				if ( first == 0xFFFF || ( first & 0x8000 ) )
					continue;

				uint64_t delta = static_cast < uint64_t > ( page ) * page_size + first;

				while ( delta < segment.file && walked++ < 8000000 ) {

					uint64_t location = segment.offset + delta;
					bool bind = false;
					uint64_t next = 0;
					uint64_t stride = 4;
					uint32_t ordinal = 0;

					if ( pointer_format == 3 ) {

						uint32_t value = r.u32 ( location );

						bind = ( value >> 31 ) != 0;
						next = ( value >> 26 ) & 0x1F;
						ordinal = value & 0xFFFFF;

					} else if ( pointer_format == 1 || pointer_format == 9 || pointer_format == 12 ) {

						uint64_t value = r.u64 ( location );

						bind = ( ( value >> 62 ) & 1 ) != 0;
						next = ( value >> 51 ) & 0x7FF;
						stride = 8;
						ordinal = static_cast < uint32_t > ( pointer_format == 12 ? value & 0xFFFFFF : value & 0xFFFF );

					} else if ( pointer_format == 2 || pointer_format == 6 ) {

						uint64_t value = r.u64 ( location );

						bind = ( value >> 63 ) != 0;
						next = ( value >> 51 ) & 0xFFF;
						ordinal = static_cast < uint32_t > ( value & 0xFFFFFF );

					} else
						break;

					if ( bind && ordinal < targets.size ( ) ) {

						const macho_bind& target = targets [ ordinal ];

						add_bind ( target.name.get ( ), target.ordinal, segment.address + delta, target.weak );
						from_chained = true;

					}

					if ( !next )
						break;

					delta += next * stride;

				}

			}

		}

	}

	int32_t indirect_first = binds.count ( );

	if ( indirect_count && indirect_offset < r.size ) {

		for ( const macho_section& piece : pieces ) {

			uint32_t section_type = piece.flags & 0xFF;

			if ( section_type != 6 && section_type != 7 && section_type != 0x10 )
				continue;

			uint64_t total = piece.size / pointer;

			for ( uint64_t k = 0; k < total && k < 1000000; k++ ) {

				uint64_t index = static_cast < uint64_t > ( piece.first ) + k;

				if ( index >= indirect_count )
					break;

				uint32_t which = r.u32 ( indirect_offset + index * 4 );

				if ( ( which & 0xC0000000u ) || which >= table.size ( ) )
					continue;

				const macho_symbol& sym = table [ which ];

				if ( sym.type & 0xE0 )
					continue;

				wchar_t name [ 512 ];

				if ( !symbol_name ( sym, name, 512 ) )
					continue;

				add_bind ( name, ( sym.type & 0x0E ) == 0 ? signed_ordinal ( ( sym.desc >> 8 ) & 0xFF ) : 0, piece.address + k * pointer, false );

			}

		}

	}

	base::sort ( binds.data ( ), binds.count ( ), [ ] ( const macho_bind& a, const macho_bind& b ) { return a.slot != b.slot ? a.slot < b.slot : a.order < b.order; } );

	int32_t kept = 0;

	for ( int32_t i = 0; i < binds.count ( ); i++ ) {

		if ( kept && binds [ static_cast < size_t > ( kept - 1 ) ].slot == binds [ static_cast < size_t > ( i ) ].slot )
			continue;

		if ( kept != i )
			binds [ static_cast < size_t > ( kept ) ] = base::move ( binds [ static_cast < size_t > ( i ) ] );

		kept++;

	}

	binds.resize ( static_cast < size_t > ( kept ) );

	for ( macho_bind& item : binds ) {

		from_indirect = from_indirect || item.order >= indirect_first;

		if ( item.ordinal != -100 )
			continue;

		item.ordinal = -3;

		for ( const macho_symbol& sym : table ) {

			if ( ( sym.type & 0xE0 ) || ( sym.type & 0x0E ) != 0 )
				continue;

			wchar_t name [ 512 ];

			if ( symbol_name ( sym, name, 512 ) && base::same_text ( name, item.name.get ( ) ) ) {

				item.ordinal = signed_ordinal ( ( sym.desc >> 8 ) & 0xFF );

				break;

			}

		}

	}

	base::list < base::list < import > > by_module;
	base::list < base::text > module_names;

	auto module_index = [ & ] ( const wchar_t* text ) {

		for ( int32_t i = 0; i < module_names.count ( ); i++ ) {

			if ( base::same_text ( module_names [ static_cast < size_t > ( i ) ].get ( ), text ) )
				return i;

		}

		module_names.push ( base::text ( text ) );
		by_module.emplace ( );

		return module_names.count ( ) - 1;

	};

	for ( const base::text& item : dylibs ) {

		module_names.push ( item );
		by_module.emplace ( );

	}

	for ( const macho_bind& item : binds ) {

		int32_t owner = -1;

		if ( item.ordinal >= 1 && item.ordinal <= dylibs.count ( ) )
			owner = item.ordinal - 1;
		else if ( item.ordinal == 0 )
			owner = module_index ( L"(self)" );
		else if ( item.ordinal == -1 )
			owner = module_index ( L"(main executable)" );
		else if ( item.ordinal == -2 )
			owner = module_index ( L"(flat lookup)" );
		else if ( item.ordinal == -3 )
			owner = module_index ( L"(weak lookup)" );
		else
			owner = module_index ( L"(external)" );

		wchar_t name [ 512 ];

		base::copy_text ( item.name.get ( ), name, 512 );
		stripped = macho_strip ( name ) || stripped;

		import& made = by_module [ static_cast < size_t > ( owner ) ].emplace ( );

		made.name.set ( name );
		made.slot = item.slot;

	}

	for ( int32_t m = 0; m < module_names.count ( ); m++ ) {

		module& owner = file.modules.emplace ( );

		owner.name.set ( module_names [ static_cast < size_t > ( m ) ].get ( ) );
		owner.first = file.imports.count ( );

		for ( import& item : by_module [ static_cast < size_t > ( m ) ] ) {

			item.owner = m;
			file.imports.push ( base::move ( item ) );

		}

		owner.count = file.imports.count ( ) - owner.first;

	}

	auto import_at = [ & ] ( uint64_t slot ) {

		int32_t low = 0;
		int32_t high = binds.count ( ) - 1;

		while ( low <= high ) {

			int32_t middle = ( low + high ) / 2;
			uint64_t value = binds [ static_cast < size_t > ( middle ) ].slot;

			if ( value == slot )
				return middle;

			if ( value < slot )
				low = middle + 1;
			else
				high = middle - 1;

		}

		return -1;

	};

	if ( export_size && export_offset < r.size ) {

		wchar_t prefix [ 1024 ];
		int32_t budget = 2000000;

		prefix [ 0 ] = 0;
		macho_walk_trie ( r, export_offset, base::min ( static_cast < uint64_t > ( export_offset ) + export_size, r.size ), 0, prefix, 0, 0, budget, text_address, file.exports, stripped );

	}

	bool trie_exports = !file.exports.empty ( );
	base::list < macho_candidate > candidates;
	bool named_entry = false;

	auto add_candidate = [ & ] ( const wchar_t* name, uint64_t address, symbol_kind type, int32_t rank ) {

		macho_candidate& item = candidates.emplace ( );

		item.item.name.set ( name );
		item.item.address = address;
		item.item.type = type;
		item.rank = rank;
		item.order = candidates.count ( ) - 1;

	};

	for ( const macho_symbol& sym : table ) {

		if ( ( sym.type & 0xE0 ) || ( sym.type & 0x0E ) != 0x0E || !sym.section )
			continue;

		wchar_t name [ 512 ];

		if ( !symbol_name ( sym, name, 512 ) )
			continue;

		if ( !( sym.type & 0x01 ) && ( name [ 0 ] == L'l' || name [ 0 ] == L'L' ) )
			continue;

		stripped = macho_strip ( name ) || stripped;

		uint64_t address = sym.value;

		if ( file.arch == machine::ARM )
			address &= ~1ull;

		bool external = ( sym.type & 0x01 ) != 0;

		if ( code_at ( address ) ) {

			bool at_entry = file.entry && address == file.entry;

			add_candidate ( name, address, at_entry ? symbol_kind::ENTRY : ( external && file.dll ? symbol_kind::EXPORT : symbol_kind::DEBUG ), at_entry ? 0 : 1 );
			named_entry = named_entry || at_entry;

		} else {

			symbol& item = file.labels.emplace ( );

			item.name.set ( name );
			item.address = address;
			item.type = symbol_kind::DEBUG;

		}

		if ( external && !trie_exports && file_type != 1 ) {

			exported& item = file.exports.emplace ( );

			item.name.set ( name );
			item.address = address;

		}

	}

	for ( const exported& item : file.exports ) {

		if ( item.address && item.forward.empty ( ) && code_at ( item.address ) )
			add_candidate ( item.name.get ( ), item.address, symbol_kind::EXPORT, 2 );

	}

	if ( file.entry && !named_entry )
		add_candidate ( L"start", file.entry, symbol_kind::ENTRY, 0 );

	for ( const macho_section& piece : pieces ) {

		uint32_t section_type = piece.flags & 0xFF;
		bool stubs = section_type == 8 || base::same_text ( piece.name, L"__stubs" ) || base::same_text ( piece.name, L"__auth_stubs" );

		if ( !stubs || piece.offset >= r.size )
			continue;

		uint64_t stride = piece.stride;

		if ( !stride )
			stride = cpu == 0x01000007u || cpu == 7 ? 6 : ( ( subtype & 0xFF ) == 2 && cpu == 0x0100000Cu ? 16 : 12 );

		uint64_t total = piece.size / stride;

		for ( uint64_t k = 0; k < total && k < 1000000; k++ ) {

			uint64_t p = piece.offset + k * stride;
			uint64_t address = piece.address + k * stride;
			uint64_t slot = 0;

			if ( p + 6 > r.size )
				break;

			if ( ( cpu == 0x01000007u || cpu == 7 ) && r.u8 ( p ) == 0xFF && r.u8 ( p + 1 ) == 0x25 ) {

				uint32_t displacement = r.u32 ( p + 2 );

				slot = cpu == 7 ? displacement : address + 6 + static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( displacement ) ) );

			} else if ( ( cpu == 0x0100000Cu || cpu == 0x0200000Cu ) && p + 12 <= r.size ) {

				uint32_t first = r.u32 ( p );
				uint32_t second = r.u32 ( p + 4 );

				if ( ( first & 0x9F000000u ) == 0x90000000u ) {

					uint64_t immediate = ( static_cast < uint64_t > ( ( first >> 5 ) & 0x7FFFF ) << 2 ) | ( ( first >> 29 ) & 3 );

					if ( immediate & 0x100000 )
						immediate |= ~0x1FFFFFull;

					uint64_t page = ( address & ~0xFFFull ) + ( immediate << 12 );

					if ( ( second & 0xFFC00000u ) == 0xF9400000u )
						slot = page + ( ( second >> 10 ) & 0xFFF ) * 8;
					else if ( ( second & 0xFFC00000u ) == 0xB9400000u )
						slot = page + ( ( second >> 10 ) & 0xFFF ) * 4;
					else if ( ( second & 0xFFC00000u ) == 0x91000000u )
						slot = page + ( ( second >> 10 ) & 0xFFF );

				}

			}

			int32_t found = slot ? import_at ( slot ) : -1;
			wchar_t name [ 512 ];

			name [ 0 ] = 0;

			if ( found >= 0 )
				base::copy_text ( binds [ static_cast < size_t > ( found ) ].name.get ( ), name, 512 );
			else if ( section_type == 8 && indirect_count && piece.first + k < indirect_count ) {

				uint32_t which = r.u32 ( indirect_offset + ( piece.first + k ) * 4 );

				if ( !( which & 0xC0000000u ) && which < table.size ( ) )
					symbol_name ( table [ which ], name, 512 );

			}

			if ( !name [ 0 ] )
				continue;

			stripped = macho_strip ( name ) || stripped;
			add_candidate ( name, address, symbol_kind::DEBUG, 3 );

		}

	}

	if ( starts_size && starts_offset < r.size ) {

		uint64_t p = starts_offset;
		uint64_t end = base::min ( static_cast < uint64_t > ( starts_offset ) + starts_size, r.size );
		uint64_t address = text_address;

		while ( p < end && candidates.count ( ) < 4000000 ) {

			uint64_t delta = r.uleb ( p, end );

			if ( !delta )
				break;

			address += delta;
			add_candidate ( L"", file.arch == machine::ARM ? address & ~1ull : address, symbol_kind::DEBUG, 4 );

		}

	}

	base::sort ( candidates.data ( ), candidates.count ( ), [ ] ( const macho_candidate& a, const macho_candidate& b ) { return a.item.address != b.item.address ? a.item.address < b.item.address : ( a.rank != b.rank ? a.rank < b.rank : a.order < b.order ); } );

	for ( int32_t i = 0; i < candidates.count ( ); i++ ) {

		if ( i && candidates [ static_cast < size_t > ( i - 1 ) ].item.address == candidates [ static_cast < size_t > ( i ) ].item.address )
			continue;

		file.functions.push ( base::move ( candidates [ static_cast < size_t > ( i ) ].item ) );

	}

	base::sort ( file.labels.data ( ), file.labels.count ( ), [ ] ( const symbol& a, const symbol& b ) { return a.address < b.address; } );

	kept = 0;

	for ( int32_t i = 0; i < file.labels.count ( ); i++ ) {

		if ( kept && file.labels [ static_cast < size_t > ( kept - 1 ) ].address == file.labels [ static_cast < size_t > ( i ) ].address )
			continue;

		if ( kept != i )
			file.labels [ static_cast < size_t > ( kept ) ] = base::move ( file.labels [ static_cast < size_t > ( i ) ] );

		kept++;

	}

	file.labels.resize ( static_cast < size_t > ( kept ) );

	base::writer summary;

	summary.add ( L"Mach-O " ).add ( r.wide ? L"64" : L"32" ).add ( L"-bit " ).add ( r.big ? L"big" : L"little" ).add ( L"-endian " ).add ( macho_cpu_name ( cpu, subtype ) ).add ( L" " ).add ( macho_file_type ( file_type ) ).add ( L", " ).number ( file.sections.count ( ) - 1 ).add ( L" sections, base 0x" ).hex ( file.base ).add ( L"." );
	file.notes.push ( base::text ( summary.text ( ) ) );

	if ( slice_count ) {

		base::writer fat;

		fat.add ( L"Universal binary with " ).number ( slice_count ).add ( slice_count == 1 ? L" slice (" : L" slices (" ).add ( slices.text ( ) ).add ( L"), showing the " ).add ( macho_cpu_name ( cpu, subtype ) ).add ( L" slice at offset 0x" ).hex ( origin ).add ( L"." );
		file.notes.push ( base::text ( fat.text ( ) ) );

	}

	if ( !install_name.empty ( ) ) {

		base::writer id;

		id.add ( L"Install name " ).add ( install_name.get ( ) ).add ( L"." );
		file.notes.push ( base::text ( id.text ( ) ) );

	}

	if ( !binds.empty ( ) ) {

		base::writer source;

		source.add ( L"Imports read from " ).add ( from_chained ? L"chained fixups" : ( from_opcodes ? L"dyld bind info" : L"the indirect symbol table" ) ).add ( from_indirect && ( from_chained || from_opcodes ) ? L" and the indirect symbol table." : L"." );
		file.notes.push ( base::text ( source.text ( ) ) );

	}

	if ( stripped )
		file.notes.push ( base::text ( L"Leading underscores were removed from C symbol names, as IDA shows them." ) );

	if ( encrypted )
		file.notes.push ( base::text ( L"This image is encrypted, so its code won't disassemble until it's decrypted." ) );
	else {

		objc_counts counts;

		objc_apply ( file, counts );

	}

	if ( file.arch == machine::UNKNOWN )
		file.notes.push ( base::text ( L"Plumb can't disassemble this processor yet, so code shows as data." ) );

	return true;

}