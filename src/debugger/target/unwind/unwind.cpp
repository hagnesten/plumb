#include "debugger/target/unwind/unwind.h"

bool debugger::read_u64 ( const unwind_reader& reader, uint64_t address, uint64_t& value ) {

	value = 0;

	return reader.read && reader.read ( reader.context, address, &value, 8 );

}

bool debugger::load_unwind_table ( const unwind_reader& reader, unwind_module& module ) {

	if ( module.loaded )
		return module.usable;

	module.loaded = true;
	module.usable = false;

	uint8_t head [ 0x40 ] = { };

	if ( !reader.read ( reader.context, module.base, head, sizeof ( head ) ) || head [ 0 ] != 'M' || head [ 1 ] != 'Z' )
		return false;

	uint32_t pe = static_cast < uint32_t > ( head [ 0x3C ] | ( head [ 0x3D ] << 8 ) | ( head [ 0x3E ] << 16 ) | ( head [ 0x3F ] << 24 ) );
	uint8_t nt [ 0x108 ] = { };

	if ( pe > 0x1000 || !reader.read ( reader.context, module.base + pe, nt, sizeof ( nt ) ) || nt [ 0 ] != 'P' || nt [ 1 ] != 'E' )
		return false;

	uint32_t magic = static_cast < uint32_t > ( nt [ 24 ] | ( nt [ 25 ] << 8 ) );

	if ( magic != 0x20B )
		return false;

	uint32_t directory = 24 + 112 + 3 * 8;
	uint32_t rva = static_cast < uint32_t > ( nt [ directory ] | ( nt [ directory + 1 ] << 8 ) | ( nt [ directory + 2 ] << 16 ) | ( nt [ directory + 3 ] << 24 ) );
	uint32_t size = static_cast < uint32_t > ( nt [ directory + 4 ] | ( nt [ directory + 5 ] << 8 ) | ( nt [ directory + 6 ] << 16 ) | ( nt [ directory + 7 ] << 24 ) );

	if ( !rva || size < 12 || size > ( 64u << 20 ) )
		return false;

	module.table.resize ( size - size % 12 );

	if ( !reader.read ( reader.context, module.base + rva, module.table.data ( ), static_cast < size_t > ( module.table.count ( ) ) ) ) {

		module.table.clear ( );

		return false;

	}

	module.usable = true;

	return true;

}

bool debugger::find_function ( const unwind_module& module, uint32_t rva, uint32_t& begin, uint32_t& end, uint32_t& info ) {

	int32_t low = 0;
	int32_t high = module.table.count ( ) / 12;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;
		const uint8_t* entry = module.table.data ( ) + middle * 12;
		uint32_t start = 0;
		uint32_t stop = 0;

		__builtin_memcpy ( &start, entry, 4 );
		__builtin_memcpy ( &stop, entry + 4, 4 );

		if ( rva < start )
			high = middle;
		else if ( rva >= stop )
			low = middle + 1;
		else {

			begin = start;
			end = stop;
			__builtin_memcpy ( &info, entry + 8, 4 );

			return true;

		}

	}

	return false;

}

int32_t debugger::unwind_slots ( uint8_t op, uint8_t info ) {

	switch ( op ) {

		case 1: return info ? 3 : 2;
		case 4: return 2;
		case 5: return 3;
		case 6: return 2;
		case 7: return 3;
		case 8: return 2;
		case 9: return 3;
		default: return 1;

	}

}

bool debugger::unwind_step ( const unwind_reader& reader, base::list < unwind_module >& modules, uint64_t* registers, uint64_t& pc, bool& from_tables ) {

	from_tables = false;

	unwind_module* owner = nullptr;

	for ( unwind_module& item : modules ) {

		if ( pc >= item.base && pc - item.base < item.size ) {

			owner = &item;

			break;

		}

	}

	uint64_t& sp = registers [ 4 ];
	uint32_t begin = 0;
	uint32_t end = 0;
	uint32_t info = 0;
	bool known = owner && load_unwind_table ( reader, *owner ) && find_function ( *owner, static_cast < uint32_t > ( pc - owner->base ), begin, end, info );

	if ( known ) {

		uint8_t first = 0;

		reader.read ( reader.context, pc, &first, 1 );

		if ( first == 0xC3 || first == 0xC2 )
			known = false;

	}

	if ( known ) {

		uint32_t offset = static_cast < uint32_t > ( pc - owner->base ) - begin;
		bool primary = true;

		for ( int32_t chain = 0; chain < 32; chain++ ) {

			uint8_t head [ 4 ] = { };

			if ( info & 1 ) {

				uint8_t indirect [ 12 ] = { };

				if ( !reader.read ( reader.context, owner->base + ( info & ~1u ), indirect, 12 ) )
					return false;

				__builtin_memcpy ( &info, indirect + 8, 4 );

				continue;

			}

			if ( !reader.read ( reader.context, owner->base + info, head, 4 ) )
				return false;

			uint8_t flags = static_cast < uint8_t > ( head [ 0 ] >> 3 );
			uint8_t count = head [ 2 ];
			uint8_t frame = static_cast < uint8_t > ( head [ 3 ] & 15 );
			uint8_t frame_offset = static_cast < uint8_t > ( head [ 3 ] >> 4 );
			uint8_t codes [ 512 ] = { };

			if ( count && !reader.read ( reader.context, owner->base + info + 4, codes, static_cast < size_t > ( count ) * 2 ) )
				return false;

			if ( frame && primary ) {

				bool established = false;

				for ( int32_t i = 0; i < count; i += unwind_slots ( codes [ i * 2 + 1 ] & 15, codes [ i * 2 + 1 ] >> 4 ) ) {

					if ( ( codes [ i * 2 + 1 ] & 15 ) == 3 )
						established = codes [ i * 2 ] <= offset;

				}

				if ( established )
					sp = registers [ frame ] - static_cast < uint64_t > ( frame_offset ) * 16;

			}

			for ( int32_t i = 0; i < count; ) {

				uint8_t code_offset = codes [ i * 2 ];
				uint8_t op = codes [ i * 2 + 1 ] & 15;
				uint8_t op_info = codes [ i * 2 + 1 ] >> 4;
				int32_t slots = unwind_slots ( op, op_info );
				bool applies = !primary || code_offset <= offset;

				auto slot16 = [ & ] ( int32_t k ) {

					return static_cast < uint32_t > ( codes [ ( i + k ) * 2 ] | ( codes [ ( i + k ) * 2 + 1 ] << 8 ) );

				};

				if ( applies ) {

					switch ( op ) {

						case 0: {

							uint64_t value = 0;

							read_u64 ( reader, sp, value );
							registers [ op_info ] = value;
							sp += 8;
							break;

						}

						case 1:
							sp += op_info ? ( slot16 ( 1 ) | ( slot16 ( 2 ) << 16 ) ) : slot16 ( 1 ) * 8;
							break;

						case 2:
							sp += static_cast < uint64_t > ( op_info ) * 8 + 8;
							break;

						case 4: {

							uint64_t value = 0;

							read_u64 ( reader, sp + slot16 ( 1 ) * 8, value );
							registers [ op_info ] = value;
							break;

						}

						case 5: {

							uint64_t value = 0;

							read_u64 ( reader, sp + ( slot16 ( 1 ) | ( slot16 ( 2 ) << 16 ) ), value );
							registers [ op_info ] = value;
							break;

						}

						case 10: {

							uint64_t next_pc = 0;
							uint64_t next_sp = 0;

							if ( op_info )
								sp += 8;

							read_u64 ( reader, sp, next_pc );
							read_u64 ( reader, sp + 24, next_sp );
							pc = next_pc;
							sp = next_sp;
							from_tables = true;

							return true;

						}

						default:
							break;

					}

				}

				i += slots;

			}

			if ( !( flags & 4 ) )
				break;

			uint32_t chained = info + 4 + ( ( count + 1u ) & ~1u ) * 2;
			uint8_t parent [ 12 ] = { };

			if ( !reader.read ( reader.context, owner->base + chained, parent, 12 ) )
				return false;

			__builtin_memcpy ( &info, parent + 8, 4 );
			primary = false;

		}

		from_tables = true;

	}

	uint64_t next = 0;

	if ( !read_u64 ( reader, sp, next ) )
		return false;

	pc = next;
	sp += 8;

	return true;

}

int32_t debugger::walk_stack ( const unwind_reader& reader, base::list < unwind_module >& modules, uint64_t pc, const uint64_t* registers, stack_frame* out, int32_t room ) {

	uint64_t state [ unwind_registers ] = { };

	for ( int32_t i = 0; i < unwind_registers; i++ )
		state [ i ] = registers [ i ];

	int32_t count = 0;

	if ( room <= 0 )
		return 0;

	out [ count ].pc = pc;
	out [ count ].sp = state [ 4 ];
	out [ count ].from_tables = true;
	count++;

	while ( count < room ) {

		uint64_t before = state [ 4 ];
		bool tables = false;

		if ( !unwind_step ( reader, modules, state, pc, tables ) || !pc || state [ 4 ] <= before )
			break;

		out [ count ].pc = pc;
		out [ count ].sp = state [ 4 ];
		out [ count ].from_tables = tables;
		count++;

	}

	return count;

}

int32_t debugger::walk_frames32 ( const unwind_reader& reader, uint64_t pc, uint64_t sp, uint64_t frame, stack_frame* out, int32_t room ) {

	int32_t count = 0;

	if ( room <= 0 )
		return 0;

	out [ count ].pc = pc;
	out [ count ].sp = sp;
	count++;

	while ( count < room && frame ) {

		uint32_t pair [ 2 ] = { };

		if ( !reader.read ( reader.context, frame, pair, 8 ) || !pair [ 1 ] || ( pair [ 0 ] && pair [ 0 ] <= frame ) )
			break;

		out [ count ].pc = pair [ 1 ];
		out [ count ].sp = frame + 8;
		count++;
		frame = pair [ 0 ];

	}

	return count;

}
