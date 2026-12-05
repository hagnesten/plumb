#include "analysis/classes/reader/reader.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

void analysis::class_reader::load ( const database& owner ) {

	db = &owner;
	image = owner.file;
	pointer = owner.long_mode ? 8 : 4;
	relative.clear ( );

	if ( !image || image->type != loader::format::ELF64 || image->big_endian ( ) )
		return;

	for ( const loader::section& item : image->sections ) {

		if ( !base::same_text ( item.name, L".rela.dyn" ) || !item.raw || item.offset + item.raw > image->size )
			continue;

		for ( uint64_t at = item.offset; at + 24 <= item.offset + item.raw; at += 24 ) {

			if ( ( image->read64 ( at + 8 ) & 0xFFFFFFFFull ) != 8 )
				continue;

			relative_slot& made = relative.emplace ( );

			made.place = image->read64 ( at );
			made.value = image->read64 ( at + 16 );

		}

	}

	base::sort ( relative.data ( ), relative.count ( ), [ ] ( const relative_slot& a, const relative_slot& b ) { return a.place < b.place; } );

}

bool analysis::class_reader::read_pointer ( uint64_t address, uint64_t& value ) const {

	uint64_t offset = 0;

	if ( !image || !image->offset_of ( address, offset ) || offset + pointer > image->size )
		return false;

	value = pointer == 8 ? image->read64 ( offset ) : image->read32 ( offset );

	if ( value || relative.empty ( ) )
		return true;

	int32_t low = 0;
	int32_t high = relative.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const relative_slot& slot = relative [ static_cast < size_t > ( middle ) ];

		if ( slot.place == address ) {

			value = slot.value;

			return true;

		}

		if ( slot.place < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return true;

}

bool analysis::class_reader::read_u32 ( uint64_t address, uint32_t& value ) const {

	uint64_t offset = 0;

	if ( !image || !image->offset_of ( address, offset ) || offset + 4 > image->size )
		return false;

	value = image->read32 ( offset );

	return true;

}

bool analysis::class_reader::read_text ( uint64_t address, char* out, int32_t room ) const {

	uint64_t offset = 0;

	if ( !image || !image->offset_of ( address, offset ) )
		return false;

	int32_t length = 0;

	while ( length < room - 1 && offset + static_cast < uint64_t > ( length ) < image->size ) {

		char c = static_cast < char > ( image->byte ( offset + static_cast < uint64_t > ( length ) ) );

		if ( !c )
			break;

		if ( c < 0x20 || c > 0x7E )
			return false;

		out [ length++ ] = c;

	}

	out [ length ] = 0;

	return length > 0 && length < room - 1;

}

bool analysis::class_reader::code_pointer ( uint64_t address, uint64_t& value ) const {

	return read_pointer ( address, value ) && value && db->map_of ( value ) >= 0;

}

bool analysis::class_reader::data_address ( uint64_t address ) const {

	int32_t section = image ? image->section_at ( address ) : -1;

	return section > 0 && image->sections [ static_cast < size_t > ( section ) ].type != loader::kind::CODE;

}
