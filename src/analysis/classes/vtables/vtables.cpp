#include "analysis/classes/vtables/vtables.h"
#include "base/sort/sort.h"
#include "base/writer/writer.h"

bool analysis::vtable_store_at ( const database& db, uint64_t source, uint64_t target, int32_t& offset ) {

	x86::instruction ins;

	if ( !db.decode ( source, ins ) || ins.count < 2 )
		return false;

	const x86::operand& left = ins.operands [ 0 ];
	const x86::operand& right = ins.operands [ 1 ];

	auto plain_memory = [ ] ( const x86::operand& item ) {

		return item.memory ( ) && !item.rip_relative ( ) && item.base != x86::NONE && item.index == x86::NONE;

	};

	if ( ins.name == x86::mnemonic::mov && plain_memory ( left ) && right.type == x86::kind::IMM && static_cast < uint32_t > ( right.value ) == static_cast < uint32_t > ( target ) && !db.long_mode ) {

		offset = static_cast < int32_t > ( left.value );

		return true;

	}

	bool loaded = false;

	if ( ins.name == x86::mnemonic::lea && left.type == x86::kind::REG && right.rip_relative ( ) && ins.next ( ) + static_cast < uint64_t > ( right.value ) == target )
		loaded = true;

	if ( ins.name == x86::mnemonic::mov && left.type == x86::kind::REG && right.type == x86::kind::IMM && static_cast < uint32_t > ( right.value ) == static_cast < uint32_t > ( target ) && !db.long_mode )
		loaded = true;

	if ( !loaded )
		return false;

	uint8_t held = left.reg;
	uint64_t at = ins.next ( );

	for ( int32_t step = 0; step < 6; step++ ) {

		x86::instruction next;

		if ( !db.decode ( at, next ) || next.control != x86::flow::NONE )
			return false;

		if ( next.name == x86::mnemonic::mov && next.count >= 2 && plain_memory ( next.operands [ 0 ] ) && next.operands [ 1 ].type == x86::kind::REG && next.operands [ 1 ].reg == held && next.operands [ 0 ].base != held ) {

			offset = static_cast < int32_t > ( next.operands [ 0 ].value );

			return true;

		}

		if ( next.count && next.operands [ 0 ].type == x86::kind::REG && x86::same_family ( next.operands [ 0 ].reg, held ) && next.name != x86::mnemonic::cmp && next.name != x86::mnemonic::test )
			return false;

		at = next.next ( );

	}

	return false;

}

int32_t analysis::shared_slots ( const uint64_t* base, int32_t base_count, const uint64_t* derived, int32_t derived_count ) {

	int32_t shared = 0;

	for ( int32_t k = 0; k < base_count && k < derived_count; k++ )
		shared += base [ k ] == derived [ k ] ? 1 : 0;

	return shared;

}

bool analysis::base_of ( const uint64_t* base, int32_t base_count, const uint64_t* derived, int32_t derived_count ) {

	if ( base_count <= 0 || base_count > derived_count )
		return false;

	int32_t shared = shared_slots ( base, base_count, derived, derived_count );

	if ( shared == base_count && base_count == derived_count )
		return false;

	if ( shared )
		return true;

	bool abstract = true;

	for ( int32_t k = 1; k < base_count && abstract; k++ )
		abstract = base [ k ] == base [ 0 ];

	for ( int32_t k = 0; k < derived_count && abstract; k++ )
		abstract = derived [ k ] != base [ 0 ];

	return abstract && base_count > 1;

}

void analysis::find_constructor_classes ( database& db, const class_reader& reader ) {

	if ( !reader.image || db.arm || db.risc ( ) || db.managed ( ) || db.bytecode ( ) || db.sixteen )
		return;

	const loader::binary& image = *reader.image;
	uint32_t pointer = reader.pointer;
	base::list < uint64_t > known;

	for ( const class_info& item : db.classes )
		known.push ( item.vtable );

	base::sort ( known.data ( ), known.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	auto is_known = [ & ] ( uint64_t address ) {

		int32_t low = 0;
		int32_t high = known.count ( ) - 1;

		while ( low <= high ) {

			int32_t middle = ( low + high ) / 2;
			uint64_t value = known [ static_cast < size_t > ( middle ) ];

			if ( value == address )
				return true;

			if ( value < address )
				low = middle + 1;
			else
				high = middle - 1;

		}

		return false;

	};

	base::list < vtable_store > stores;

	for ( const xref& item : db.refs ) {

		if ( item.type == ref::CALL || item.type == ref::JUMP )
			continue;

		uint64_t target = db.ref_target ( item );
		uint64_t entry = 0;
		int32_t offset = 0;

		if ( target % pointer || !reader.data_address ( target ) || !reader.code_pointer ( target, entry ) || db.function_starting ( entry ) < 0 || is_known ( target ) )
			continue;

		uint64_t source = db.ref_source ( item );

		if ( !vtable_store_at ( db, source, target, offset ) || offset < 0 || offset > 0x10000 )
			continue;

		vtable_store& made = stores.emplace ( );

		made.vtable = target;
		made.site = source;
		made.function = db.function_at ( source );
		made.offset = offset;

	}

	if ( stores.empty ( ) )
		return;

	base::sort ( stores.data ( ), stores.count ( ), [ ] ( const vtable_store& a, const vtable_store& b ) { return a.vtable < b.vtable || ( a.vtable == b.vtable && a.site < b.site ); } );

	base::list < vtable_shape > shapes;
	base::list < uint64_t > entries;
	base::list < int32_t > store_shape;

	store_shape.fill ( static_cast < size_t > ( stores.count ( ) ), -1 );

	for ( int32_t i = 0; i < stores.count ( ); ) {

		uint64_t vtable = stores [ static_cast < size_t > ( i ) ].vtable;
		int32_t end = i;
		int32_t lowest = 0x7FFFFFFF;

		while ( end < stores.count ( ) && stores [ static_cast < size_t > ( end ) ].vtable == vtable ) {

			lowest = base::min ( lowest, stores [ static_cast < size_t > ( end ) ].offset );
			end++;

		}

		vtable_shape shape;
		int32_t section = image.section_at ( vtable );

		shape.vtable = vtable;
		shape.first = entries.count ( );

		for ( int32_t k = 0; k < 4096; k++ ) {

			uint64_t slot = vtable + static_cast < uint64_t > ( k ) * pointer;
			uint64_t entry = 0;

			if ( !reader.code_pointer ( slot, entry ) || image.section_at ( slot ) != section )
				break;

			if ( k > 0 ) {

				int32_t first_ref = 0;
				int32_t ref_count = 0;

				db.refs_to ( slot, first_ref, ref_count );

				if ( ref_count )
					break;

			}

			entries.push ( entry );
			shape.methods++;

		}

		int32_t index = shapes.count ( );

		shape.offset = lowest;
		shapes.push ( shape );

		for ( int32_t k = i; k < end; k++ )
			store_shape [ static_cast < size_t > ( k ) ] = index;

		i = end;

	}

	base::list < int32_t > shape_class;

	shape_class.fill ( static_cast < size_t > ( shapes.count ( ) ), -1 );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t s = 0; s < shapes.count ( ); s++ ) {

			const vtable_shape& shape = shapes [ static_cast < size_t > ( s ) ];
			bool primary = shape.offset == 0;

			if ( primary != ( pass == 0 ) || !shape.methods )
				continue;

			base::writer name;
			int32_t owner = -1;

			if ( !primary ) {

				uint64_t nearest = ~0ull;

				for ( int32_t k = 0; k < stores.count ( ) && owner < 0; k++ ) {

					const vtable_store& mine = stores [ static_cast < size_t > ( k ) ];

					if ( mine.vtable != shape.vtable || mine.function < 0 )
						continue;

					for ( int32_t j = 0; j < stores.count ( ); j++ ) {

						const vtable_store& other = stores [ static_cast < size_t > ( j ) ];
						int32_t other_shape = store_shape [ static_cast < size_t > ( j ) ];

						if ( other.function != mine.function || other.offset != 0 || other_shape < 0 || shape_class [ static_cast < size_t > ( other_shape ) ] < 0 )
							continue;

						uint64_t gap = other.site > mine.site ? other.site - mine.site : mine.site - other.site;

						if ( gap < nearest ) {

							nearest = gap;
							owner = shape_class [ static_cast < size_t > ( other_shape ) ];

						}

					}

				}

			}

			if ( owner >= 0 )
				name.add ( db.classes [ static_cast < size_t > ( owner ) ].name.get ( ) );
			else
				name.add ( L"class_" ).hex ( shape.vtable );

			shape_class [ static_cast < size_t > ( s ) ] = db.classes.count ( );

			class_info& item = db.classes.emplace ( );

			item.name.set ( name.text ( ) );
			item.vtable = shape.vtable;
			item.methods = shape.methods;
			item.offset = shape.offset;
			item.source = class_source::CONSTRUCTOR;
			item.first_base = db.class_bases.count ( );

		}

	}

	base::list < int32_t > by_function;

	for ( int32_t k = 0; k < stores.count ( ); k++ ) {

		if ( stores [ static_cast < size_t > ( k ) ].offset == 0 && stores [ static_cast < size_t > ( k ) ].function >= 0 && shape_class [ static_cast < size_t > ( store_shape [ static_cast < size_t > ( k ) ] ) ] >= 0 )
			by_function.push ( k );

	}

	base::sort ( by_function.data ( ), by_function.count ( ), [ & ] ( int32_t a, int32_t b ) { return stores [ static_cast < size_t > ( a ) ].function < stores [ static_cast < size_t > ( b ) ].function; } );

	base::list < uint64_t > edges;

	auto consider = [ & ] ( int32_t base_shape, int32_t derived_shape ) {

		if ( base_shape == derived_shape )
			return;

		const vtable_shape& a = shapes [ static_cast < size_t > ( base_shape ) ];
		const vtable_shape& b = shapes [ static_cast < size_t > ( derived_shape ) ];
		const uint64_t* ae = entries.data ( ) + a.first;
		const uint64_t* be = entries.data ( ) + b.first;

		if ( base_of ( ae, a.methods, be, b.methods ) && !base_of ( be, b.methods, ae, a.methods ) )
			edges.push ( ( static_cast < uint64_t > ( derived_shape ) << 32 ) | static_cast < uint32_t > ( base_shape ) );

	};

	auto shapes_in = [ & ] ( int32_t function, base::list < int32_t >& out ) {

		out.clear ( );

		int32_t low = 0;
		int32_t high = by_function.count ( );

		while ( low < high ) {

			int32_t middle = ( low + high ) / 2;

			if ( stores [ static_cast < size_t > ( by_function [ static_cast < size_t > ( middle ) ] ) ].function < function )
				low = middle + 1;
			else
				high = middle;

		}

		for ( int32_t k = low; k < by_function.count ( ) && stores [ static_cast < size_t > ( by_function [ static_cast < size_t > ( k ) ] ) ].function == function; k++ )
			out.push ( store_shape [ static_cast < size_t > ( by_function [ static_cast < size_t > ( k ) ] ) ] );

	};

	base::list < int32_t > here;
	base::list < int32_t > called;

	for ( int32_t k : by_function ) {

		const vtable_store& store = stores [ static_cast < size_t > ( k ) ];
		int32_t derived = store_shape [ static_cast < size_t > ( k ) ];

		shapes_in ( store.function, here );

		for ( int32_t other : here )
			consider ( other, derived );

		uint64_t at = db.functions [ static_cast < size_t > ( store.function ) ].start;

		for ( int32_t step = 0; step < 300 && at < store.site; step++ ) {

			x86::instruction ins;

			if ( !db.decode ( at, ins ) )
				break;

			if ( ins.control == x86::flow::CALL && ins.direct ( ) ) {

				int32_t callee = db.function_starting ( ins.target ( ) );

				if ( callee >= 0 && callee != store.function ) {

					shapes_in ( callee, called );

					for ( int32_t other : called )
						consider ( other, derived );

				}

			}

			at = ins.next ( );

		}

	}

	base::sort ( edges.data ( ), edges.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	for ( int32_t e = 0; e < edges.count ( ); ) {

		uint64_t derived = edges [ static_cast < size_t > ( e ) ] >> 32;
		class_info& item = db.classes [ static_cast < size_t > ( shape_class [ static_cast < size_t > ( derived ) ] ) ];
		uint64_t previous = ~0ull;

		item.first_base = db.class_bases.count ( );
		item.base_count = 0;

		while ( e < edges.count ( ) && ( edges [ static_cast < size_t > ( e ) ] >> 32 ) == derived ) {

			uint64_t edge = edges [ static_cast < size_t > ( e ) ];

			if ( edge != previous ) {

				int32_t base_class = shape_class [ static_cast < size_t > ( edge & 0xFFFFFFFFull ) ];

				db.class_bases.push ( base::text ( db.classes [ static_cast < size_t > ( base_class ) ].name.get ( ) ) );
				item.base_count++;
				previous = edge;

			}

			e++;

		}

	}

}
