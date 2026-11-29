#include "isa/matcher/matcher.h"
#include "isa/operands/operands.h"
#include "isa/flow/flow.h"

bool isa::prepare ( const description& cpu ) {

	compiled* cache = cpu.cache;

	if ( !cache || !cpu.entries || cpu.count <= 0 )
		return false;

	int32_t state = __atomic_load_n ( &cache->state, __ATOMIC_ACQUIRE );

	if ( state == 2 )
		return true;

	if ( state == 3 )
		return false;

	cache->guard.enter ( );

	if ( !__atomic_load_n ( &cache->state, __ATOMIC_ACQUIRE ) ) {

		bool ok = compile ( cpu, *cache );

		__atomic_store_n ( &cache->state, ok ? 2 : 3, __ATOMIC_RELEASE );

	}

	cache->guard.leave ( );

	return __atomic_load_n ( &cache->state, __ATOMIC_ACQUIRE ) == 2;

}

bool isa::check_template ( const description& cpu, const entry& item, const compiled_entry& form, const char* text, int32_t room ) {

	int32_t length = 0;

	for ( int32_t i = 0; text && text [ i ]; i++ ) {

		length++;

		if ( text [ i ] != '%' )
			continue;

		if ( text [ i + 1 ] == '%' ) {

			i++;

			continue;

		}

		placeholder spot;

		if ( !scan_placeholder ( text, i, spot ) )
			return false;

		if ( table_style ( spot.style ) && spot.style - 'A' >= cpu.table_count )
			return false;

		bool present = false;

		for ( int32_t k = 0; k < form.field_count; k++ )
			present = present || form.letters [ k ] == spot.letter;

		if ( !present && !( item.flags & HOOKED ) )
			return false;

		i = spot.end - 1;

	}

	return length < room;

}

bool isa::compile_entry ( const description& cpu, const entry& item, compiled_entry& out ) {

	out = compiled_entry ( );

	if ( !item.pattern || !item.name )
		return false;

	int32_t width = cpu.unit_bits;
	int32_t bits = 0;

	for ( const char* at = item.pattern; *at; at++ ) {

		char c = *at;

		if ( c == ' ' )
			continue;

		int32_t unit = bits / width;

		if ( unit >= entry_units )
			return false;

		uint32_t bit = 1u << ( width - 1 - bits % width );

		if ( c == '0' )
			out.mask [ unit ] |= bit;
		else if ( c == '1' ) {

			out.mask [ unit ] |= bit;
			out.match [ unit ] |= bit;

		} else if ( c >= 'a' && c <= 'z' ) {

			int32_t slot = -1;

			for ( int32_t k = 0; k < out.field_count; k++ ) {

				if ( out.letters [ k ] == c )
					slot = k;

			}

			if ( slot < 0 ) {

				if ( out.field_count >= entry_fields )
					return false;

				slot = out.field_count++;
				out.letters [ slot ] = c;

			}

			out.bits [ slot ] [ unit ] |= bit;
			out.widths [ slot ]++;

		} else if ( c != '.' )
			return false;

		bits++;

	}

	if ( !bits || bits % width )
		return false;

	out.units = static_cast < uint8_t > ( bits / width );

	return check_template ( cpu, item, out, item.name, name_room ) && check_template ( cpu, item, out, item.syntax, syntax_room );

}

bool isa::in_bucket ( const description& cpu, const compiled_entry& form, uint32_t bucket ) {

	uint32_t whole = cpu.unit_bits >= 32 ? 0xFFFFFFFFu : ( 1u << cpu.unit_bits ) - 1;
	uint32_t index = ( 0xFFu << cpu.index_shift ) & whole;
	uint32_t probe = ( bucket << cpu.index_shift ) & whole;

	return ( ( probe ^ form.match [ 0 ] ) & form.mask [ 0 ] & index ) == 0;

}

bool isa::compile ( const description& cpu, compiled& out ) {

	out.entries = static_cast < compiled_entry* > ( runtime_allocate_zero ( sizeof ( compiled_entry ) * static_cast < size_t > ( cpu.count ) ) );

	if ( !out.entries || cpu.count > 65535 )
		return false;

	for ( int32_t i = 0; i < cpu.count; i++ ) {

		if ( !compile_entry ( cpu, cpu.entries [ i ], out.entries [ i ] ) ) {

			out.broken = i;

			return false;

		}

	}

	uint32_t total = 0;

	for ( uint32_t bucket = 0; bucket < 256; bucket++ ) {

		out.starts [ bucket ] = total;

		for ( int32_t i = 0; i < cpu.count; i++ ) {

			if ( in_bucket ( cpu, out.entries [ i ], bucket ) )
				total++;

		}

	}

	out.starts [ 256 ] = total;
	out.items = static_cast < uint16_t* > ( runtime_allocate_zero ( sizeof ( uint16_t ) * ( total + 1 ) ) );

	if ( !out.items )
		return false;

	uint32_t at = 0;

	for ( uint32_t bucket = 0; bucket < 256; bucket++ ) {

		for ( int32_t i = 0; i < cpu.count; i++ ) {

			if ( in_bucket ( cpu, out.entries [ i ], bucket ) )
				out.items [ at++ ] = static_cast < uint16_t > ( i );

		}

	}

	return true;

}

int64_t isa::gather ( const description& cpu, const compiled_entry& form, int32_t slot, const uint32_t* units ) {

	uint64_t value = 0;

	for ( int32_t step = 0; step < form.units; step++ ) {

		int32_t unit = cpu.high_first ? step : form.units - 1 - step;
		uint32_t bits = form.bits [ slot ] [ unit ];

		for ( int32_t b = cpu.unit_bits - 1; b >= 0; b-- ) {

			if ( ( bits >> b ) & 1 )
				value = ( value << 1 ) | ( ( units [ unit ] >> b ) & 1 );

		}

	}

	return static_cast < int64_t > ( value );

}

bool isa::try_entry ( const description& cpu, int32_t index, const uint32_t* units, int32_t available, const uint8_t* bytes, size_t size, uint64_t address, instruction& out ) {

	const entry& item = cpu.entries [ index ];
	const compiled_entry& form = cpu.cache->entries [ index ];

	if ( form.units > available || ( item.need & ~cpu.mode ) || ( item.deny & cpu.mode ) )
		return false;

	for ( int32_t u = 0; u < form.units; u++ ) {

		if ( ( units [ u ] & form.mask [ u ] ) != form.match [ u ] )
			return false;

	}

	instruction made;

	made.address = address;
	made.cpu = &cpu;
	made.row = index;
	made.count = form.units;
	made.length = static_cast < uint8_t > ( form.units * unit_bytes ( cpu ) );

	for ( int32_t u = 0; u < form.units; u++ )
		made.units [ u ] = units [ u ];

	for ( int32_t f = 0; f < form.field_count; f++ ) {

		made.letters [ f ] = form.letters [ f ];
		made.widths [ f ] = form.widths [ f ];
		made.values [ f ] = gather ( cpu, form, f, units );

	}

	made.fields = form.field_count;
	set_text ( made.syntax, syntax_room, item.syntax );
	made.control = item.control;
	made.conditional = ( item.flags & CONDITIONAL ) != 0 || item.control == flow::BRANCH;
	made.writes = ( item.flags & WRITES ) != 0;
	made.delay = static_cast < uint8_t > ( ( item.flags & DELAY_ONE ) ? 1 : ( ( item.flags & DELAY_TWO ) ? 2 : 0 ) );

	if ( !render_name ( cpu, made, item.name ) )
		return false;

	if ( ( item.flags & HOOKED ) && ( !cpu.hook || !cpu.hook ( cpu, made, bytes, size ) ) )
		return false;

	if ( !made.name [ 0 ] || !names_valid ( cpu, made, made.syntax ) )
		return false;

	if ( !made.aimed )
		locate_target ( made );

	out = made;

	return true;

}

bool isa::decode ( const description& cpu, const uint8_t* bytes, size_t size, uint64_t address, instruction& out ) {

	out = instruction ( );
	out.address = address;
	out.cpu = &cpu;

	if ( !bytes || !prepare ( cpu ) )
		return false;

	uint8_t normal [ 32 ];

	if ( cpu.normalize ) {

		size = cpu.normalize ( cpu, bytes, size, normal, sizeof ( normal ) );
		bytes = normal;

	}

	int32_t step = unit_bytes ( cpu );
	size_t whole = size / static_cast < size_t > ( step );
	int32_t available = whole > static_cast < size_t > ( entry_units ) ? entry_units : static_cast < int32_t > ( whole );

	if ( !available )
		return false;

	uint32_t units [ entry_units ] = { };

	for ( int32_t i = 0; i < available; i++ )
		units [ i ] = read_unit ( cpu, bytes + i * step );

	const compiled& table = *cpu.cache;
	uint32_t bucket = ( units [ 0 ] >> cpu.index_shift ) & 0xFF;

	for ( uint32_t k = table.starts [ bucket ]; k < table.starts [ bucket + 1 ]; k++ ) {

		if ( try_entry ( cpu, table.items [ k ], units, available, bytes, size, address, out ) )
			return true;

	}

	return false;

}
