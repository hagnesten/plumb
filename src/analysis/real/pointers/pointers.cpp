#include "analysis/real/pointers/pointers.h"
#include "analysis/real/walk/walk.h"
#include "base/strings/strings.h"

bool analysis::real_prologue ( const loader::binary& file, uint64_t linear ) {

	uint8_t bytes [ 8 ] = { };

	for ( int32_t i = 0; i < 8; i++ ) {

		uint32_t value = 0;

		if ( !real_read ( file, linear + static_cast < uint64_t > ( i ), 1, value ) ) {

			if ( i < 3 )
				return false;

			break;

		}

		bytes [ i ] = static_cast < uint8_t > ( value );

	}

	if ( bytes [ 0 ] == 0x55 && ( ( bytes [ 1 ] == 0x8B && bytes [ 2 ] == 0xEC ) || ( bytes [ 1 ] == 0x89 && bytes [ 2 ] == 0xE5 ) ) )
		return true;

	if ( bytes [ 0 ] == 0xC8 && bytes [ 3 ] == 0x00 )
		return true;

	if ( bytes [ 0 ] == 0x45 && bytes [ 1 ] == 0x55 && bytes [ 2 ] == 0x8B && bytes [ 3 ] == 0xEC )
		return true;

	if ( ( ( bytes [ 0 ] == 0x1E && bytes [ 1 ] == 0x58 ) || ( bytes [ 0 ] == 0x8C && bytes [ 1 ] == 0xD8 ) ) && bytes [ 2 ] == 0x90 && bytes [ 3 ] == 0x45 && bytes [ 4 ] == 0x55 )
		return true;

	return false;

}

bool analysis::real_boundary ( const engine& e, const code_map& map, uint64_t offset ) {

	if ( !offset )
		return true;

	if ( atomic_test ( map.covered, offset - 1 ) )
		return true;

	uint8_t before = e.file->data [ map.offset + offset - 1 ];

	if ( before == 0xC3 || before == 0xCB || before == 0xCF || before == 0x90 || before == 0xCC || before == 0x00 )
		return true;

	if ( offset >= 3 ) {

		uint8_t lead = e.file->data [ map.offset + offset - 3 ];

		if ( lead == 0xC2 || lead == 0xCA )
			return true;

	}

	return false;

}

bool analysis::real_single_code_segment ( const engine& e, uint64_t& base_out ) {

	bool first = true;

	for ( const code_map& map : e.db->maps ) {

		uint64_t start = real_code_base ( *e.file, map.start );
		uint64_t last = real_code_base ( *e.file, map.start + ( map.decodable ? map.decodable - 1 : 0 ) );

		if ( start != last )
			return false;

		if ( first ) {

			base_out = start;
			first = false;

		} else if ( base_out != start )
			return false;

	}

	return !first;

}

bool analysis::real_known_paragraph ( const loader::binary& file, uint32_t paragraph ) {

	int32_t low = 0;
	int32_t high = file.paragraphs.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint32_t value = file.paragraphs [ static_cast < size_t > ( middle ) ];

		if ( value == paragraph )
			return true;

		if ( value < paragraph )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return false;

}

bool analysis::real_near_target ( const engine& e, uint64_t place, uint64_t code_base, bool single, uint64_t& target ) {

	uint64_t base_value = code_base;

	if ( !single ) {

		int32_t index = e.file->section_at ( place );

		if ( index <= 0 || e.file->sections [ static_cast < size_t > ( index ) ].type != loader::kind::CODE )
			return false;

		base_value = real_code_base ( *e.file, place );

	}

	uint32_t value = 0;

	if ( !real_read ( *e.file, place, 2, value ) || !value )
		return false;

	target = base_value + value;

	return real_code_at ( *e.db, target );

}

bool analysis::real_far_target ( const engine& e, uint64_t place, uint64_t& target ) {

	uint32_t offset = 0;
	uint32_t segment = 0;

	if ( !real_read ( *e.file, place, 2, offset ) || !real_read ( *e.file, place + 2, 2, segment ) || !real_known_paragraph ( *e.file, segment ) )
		return false;

	target = static_cast < uint64_t > ( segment ) * 16 + offset;

	return real_code_at ( *e.db, target );

}

bool analysis::real_pointer_place ( const engine& e, const loader::section& item, uint64_t place ) {

	if ( item.type != loader::kind::CODE )
		return true;

	int32_t index = e.db->map_of ( place );

	if ( index < 0 )
		return true;

	const code_map& map = e.db->maps [ static_cast < size_t > ( index ) ];
	uint64_t offset = place - map.start;

	if ( offset + 1 >= map.size )
		return !atomic_test ( map.covered, offset );


	return !atomic_test ( map.covered, offset ) && !atomic_test ( map.covered, offset + 1 );

}

void analysis::real_pointers ( engine& e, base::list < uint64_t >& seeds, bool record, base::list < xref >& found ) {

	const loader::binary& file = *e.file;
	database& db = *e.db;
	uint64_t single_base = 0;
	bool single = real_single_code_segment ( e, single_base );

	for ( int32_t s = 1; s < file.sections.count ( ); s++ ) {

		const loader::section& item = file.sections [ static_cast < size_t > ( s ) ];

		if ( !item.raw || item.type == loader::kind::HEADER || item.type == loader::kind::EMPTY || item.offset >= file.size || base::same_text ( item.name, L"resources" ) )
			continue;

		uint64_t end = item.address + base::min ( item.raw, file.size - item.offset );
		uint64_t place = ( item.address + 1 ) & ~1ull;

		while ( place + 2 <= end ) {

			if ( !real_pointer_place ( e, item, place ) ) {

				place += 2;

				continue;

			}

			uint64_t target = 0;
			bool far = place + 4 <= end && real_pointer_place ( e, item, place + 2 ) && real_far_target ( e, place, target );

			if ( !far && !real_near_target ( e, place, single_base, single, target ) ) {

				place += 2;

				continue;

			}

			int32_t index = db.map_of ( target );
			const code_map& map = db.maps [ static_cast < size_t > ( index ) ];
			uint64_t offset = target - map.start;
			uint64_t step = far ? 4 : 2;

			if ( record ) {

				bool strong = atomic_test ( map.labels, offset ) || real_prologue ( file, target ) || real_boundary ( e, map, offset );

				if ( atomic_test ( map.starts, offset ) && strong ) {

					xref entry;

					if ( db.make_ref ( target, place, ref::POINTER, entry ) )
						found.push ( entry );

				}

				place += step;

				continue;

			}

			if ( atomic_test ( map.covered, offset ) ) {

				place += step;

				continue;

			}

			bool accepted = real_prologue ( file, target );

			if ( !accepted && real_boundary ( e, map, offset ) ) {

				uint64_t other = 0;

				if ( far )
					accepted = ( place >= item.address + 4 && real_far_target ( e, place - 4, other ) && other != target ) || ( place + 8 <= end && real_far_target ( e, place + 4, other ) && other != target );
				else
					accepted = ( place >= item.address + 2 && real_near_target ( e, place - 2, single_base, single, other ) && other != target ) || ( place + 4 <= end && real_near_target ( e, place + 2, single_base, single, other ) && other != target );

			}

			if ( accepted )
				seeds.push ( target );

			place += step;

		}

	}

}
