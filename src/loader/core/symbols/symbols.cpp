#include "loader/core/symbols/symbols.h"
#include "loader/crash/splice/splice.h"
#include "base/sort/sort.h"

bool loader::core_module_layout ( const crash_view& view, const crash_module& module, bool wide, core_dynamic& out ) {

	out = core_dynamic ( );

	uint64_t base = module.base;

	if ( view.u8 ( base ) != 0x7F || view.u8 ( base + 1 ) != 'E' || view.u8 ( base + 2 ) != 'L' || view.u8 ( base + 3 ) != 'F' )
		return false;

	if ( ( view.u8 ( base + 4 ) == 2 ) != wide )
		return false;

	uint64_t phoff = wide ? view.u64 ( base + 32 ) : view.u32 ( base + 28 );
	uint16_t phent = view.u16 ( base + ( wide ? 54 : 42 ) );
	uint16_t phnum = view.u16 ( base + ( wide ? 56 : 44 ) );

	out.type = view.u16 ( base + 16 );

	if ( !phnum || phnum > 512 || phent < ( wide ? 56 : 32 ) || phoff > module.size )
		return false;

	uint64_t first_load = ~0ull;
	uint64_t zero_load = ~0ull;
	uint64_t dynamic = 0;
	uint64_t dynamic_size = 0;
	uint64_t header = 0;

	for ( uint16_t i = 0; i < phnum; i++ ) {

		uint64_t at = base + phoff + static_cast < uint64_t > ( i ) * phent;

		if ( !view.readable ( at, phent ) )
			return false;

		uint32_t kind_code = view.u32 ( at );
		uint64_t offset = wide ? view.u64 ( at + 8 ) : view.u32 ( at + 4 );
		uint64_t vaddr = wide ? view.u64 ( at + 16 ) : view.u32 ( at + 8 );
		uint64_t memsz = wide ? view.u64 ( at + 40 ) : view.u32 ( at + 20 );

		if ( kind_code == 1 ) {

			first_load = base::min ( first_load, vaddr );

			if ( offset == 0 && zero_load == ~0ull )
				zero_load = vaddr;

		} else if ( kind_code == 2 ) {

			dynamic = vaddr;
			dynamic_size = memsz;

		} else if ( kind_code == 0x6474E550u )
			header = vaddr;

	}

	uint64_t anchor = zero_load != ~0ull ? zero_load : first_load;

	if ( anchor == ~0ull )
		return false;

	out.bias = base - ( anchor & ~0xFFFull );
	out.found = true;

	if ( header )
		out.eh_frame_header = header + out.bias;

	if ( !dynamic )
		return true;

	uint64_t step = wide ? 16 : 8;
	uint64_t at = dynamic + out.bias;

	for ( uint64_t k = 0; k < 4096 && k * step < base::max ( dynamic_size, step ); k++ ) {

		uint64_t tag = 0;
		uint64_t value = 0;

		if ( !view.read_word ( at + k * step, wide, tag ) || !view.read_word ( at + k * step + step / 2, wide, value ) || !tag )
			break;

		if ( tag == 6 )
			out.symbols = value;
		else if ( tag == 5 )
			out.strings = value;
		else if ( tag == 10 )
			out.string_size = value;
		else if ( tag == 11 )
			out.entry_size = value;
		else if ( tag == 4 )
			out.hash = value;
		else if ( tag == 0x6FFFFEF5ull )
			out.gnu_hash = value;

	}

	out.symbols = core_relocated ( module, out, out.symbols );
	out.strings = core_relocated ( module, out, out.strings );
	out.hash = core_relocated ( module, out, out.hash );
	out.gnu_hash = core_relocated ( module, out, out.gnu_hash );

	return true;

}

uint64_t loader::core_relocated ( const crash_module& module, const core_dynamic& layout, uint64_t pointer ) {

	if ( !pointer || ( pointer >= module.base && pointer - module.base < module.size ) )
		return pointer;

	return pointer + layout.bias;

}

uint64_t loader::core_symbol_total ( const crash_view& view, const core_dynamic& layout, bool wide ) {

	if ( layout.hash ) {

		uint32_t chains = view.u32 ( layout.hash + 4 );

		if ( chains )
			return base::min ( static_cast < uint64_t > ( chains ), static_cast < uint64_t > ( 0x100000 ) );

	}

	if ( layout.gnu_hash ) {

		uint32_t buckets = view.u32 ( layout.gnu_hash );
		uint32_t offset = view.u32 ( layout.gnu_hash + 4 );
		uint32_t bloom = view.u32 ( layout.gnu_hash + 8 );
		uint64_t bucket_at = layout.gnu_hash + 16 + static_cast < uint64_t > ( bloom ) * ( wide ? 8 : 4 );
		uint64_t chain_at = bucket_at + static_cast < uint64_t > ( buckets ) * 4;
		uint32_t highest = 0;

		if ( buckets && buckets < 0x100000 && view.readable ( bucket_at, static_cast < uint64_t > ( buckets ) * 4 ) ) {

			for ( uint32_t i = 0; i < buckets; i++ )
				highest = base::max ( highest, view.u32 ( bucket_at + static_cast < uint64_t > ( i ) * 4 ) );

			if ( highest < offset )
				return offset;

			for ( uint32_t guard = 0; guard < 0x100000; guard++, highest++ ) {

				uint8_t raw [ 4 ];

				if ( !view.bytes ( chain_at + static_cast < uint64_t > ( highest - offset ) * 4, raw, 4 ) )
					break;

				if ( view.u32 ( chain_at + static_cast < uint64_t > ( highest - offset ) * 4 ) & 1 )
					return static_cast < uint64_t > ( highest ) + 1;

			}

		}

	}

	uint64_t step = layout.entry_size ? layout.entry_size : ( wide ? 24 : 16 );

	if ( layout.strings > layout.symbols && layout.symbols )
		return base::min ( ( layout.strings - layout.symbols ) / step, static_cast < uint64_t > ( 0x100000 ) );

	return 0;

}

int32_t loader::core_memory_symbols ( binary& file, crash_module& module ) {

	crash_view view;
	core_dynamic layout;
	bool wide = file.wide ( );

	crash_open_view ( file, view );

	if ( !core_module_layout ( view, module, wide, layout ) || !layout.symbols || !layout.strings )
		return 0;

	uint64_t total = core_symbol_total ( view, layout, wide );
	uint64_t step = layout.entry_size ? layout.entry_size : ( wide ? 24 : 16 );
	int32_t added = 0;
	bool arm = file.arch == machine::ARM;

	for ( uint64_t k = 1; k < total; k++ ) {

		uint64_t at = layout.symbols + k * step;
		uint8_t entry [ 24 ];

		if ( !view.bytes ( at, entry, wide ? 24 : 16 ) )
			break;

		uint32_t name = view.u32 ( at );
		uint8_t info = wide ? view.u8 ( at + 4 ) : view.u8 ( at + 12 );
		uint16_t index = wide ? view.u16 ( at + 6 ) : view.u16 ( at + 14 );
		uint64_t value = wide ? view.u64 ( at + 8 ) : view.u32 ( at + 4 );
		uint8_t symbol_type = info & 15;

		if ( !index || !value || ( symbol_type != 1 && symbol_type != 2 && symbol_type != 10 ) )
			continue;

		if ( layout.string_size && name >= layout.string_size )
			continue;

		base::text label;

		if ( !view.name ( layout.strings + name, label, 255 ) )
			continue;

		uint64_t address = index == 0xFFF1 ? value : value + ( layout.type == 3 ? layout.bias : 0 );
		bool code = symbol_type != 1;

		if ( arm && code ) {

			mapping& item = file.mappings.emplace ( );

			item.address = address & ~1ull;
			item.kind = ( address & 1 ) ? 't' : 'a';
			address &= ~1ull;

		}

		crash_add_symbol ( file, label.get ( ), address, code );
		added++;

	}

	module.symbols += added;

	return added;

}

void loader::core_add_pending ( binary& file, const base::list < core_pending_symbol >& pending ) {

	for ( const core_pending_symbol& item : pending )
		crash_add_symbol ( file, item.name.get ( ), item.address, item.code );

}

