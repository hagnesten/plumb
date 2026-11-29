#include "loader/jvm/archive/archive.h"
#include "base/inflate/inflate.h"
#include "base/strings/strings.h"

uint32_t loader::jvm::zip_le16 ( const uint8_t* at ) {

	return static_cast < uint32_t > ( at [ 0 ] ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 8 );

}

uint32_t loader::jvm::zip_le32 ( const uint8_t* at ) {

	return zip_le16 ( at ) | ( zip_le16 ( at + 2 ) << 16 );

}

uint64_t loader::jvm::zip_le64 ( const uint8_t* at ) {

	return static_cast < uint64_t > ( zip_le32 ( at ) ) | ( static_cast < uint64_t > ( zip_le32 ( at + 4 ) ) << 32 );

}

bool loader::jvm::zip_wide_fields ( const uint8_t* data, uint64_t size, uint64_t extra, uint32_t length, zip_entry& item, bool wide_size, bool wide_packed, bool wide_local ) {

	uint64_t end = extra + length;

	if ( end > size )
		return false;

	for ( uint64_t at = extra; at + 4 <= end; ) {

		uint32_t id = zip_le16 ( data + at );
		uint32_t field = zip_le16 ( data + at + 2 );
		uint64_t value = at + 4;

		if ( value + field > end )
			return false;

		if ( id == 0x0001 ) {

			uint64_t cursor = value;

			if ( wide_size ) {

				if ( cursor + 8 > value + field )
					return false;

				item.size = zip_le64 ( data + cursor );
				cursor += 8;

			}

			if ( wide_packed ) {

				if ( cursor + 8 > value + field )
					return false;

				item.packed = zip_le64 ( data + cursor );
				cursor += 8;

			}

			if ( wide_local ) {

				if ( cursor + 8 > value + field )
					return false;

				item.local = zip_le64 ( data + cursor );

			}

			return true;

		}

		at = value + field;

	}

	return !wide_size && !wide_packed && !wide_local;

}

bool loader::jvm::zip_encrypted ( const zip_entry& item ) {

	return ( item.flags & 1 ) != 0 || item.method == 99;

}

bool loader::jvm::zip_entries ( const uint8_t* data, uint64_t size, base::list < zip_entry >& out ) {

	out.clear ( );

	if ( !data || size < 22 )
		return false;

	uint64_t lowest = size > 65557 ? size - 65557 : 0;
	uint64_t end = 0;
	bool found = false;

	for ( uint64_t at = size - 22; ; at-- ) {

		if ( zip_le32 ( data + at ) == 0x06054B50u ) {

			end = at;
			found = true;

			break;

		}

		if ( at == lowest )
			break;

	}

	if ( !found )
		return false;

	uint64_t count = zip_le16 ( data + end + 10 );
	uint64_t directory = zip_le32 ( data + end + 16 );

	if ( ( count == 0xFFFF || directory == 0xFFFFFFFFu ) && end >= 20 && zip_le32 ( data + end - 20 ) == 0x07064B50u ) {

		uint64_t record = zip_le64 ( data + end - 20 + 8 );

		if ( record + 56 <= size && zip_le32 ( data + record ) == 0x06064B50u ) {

			count = zip_le64 ( data + record + 32 );
			directory = zip_le64 ( data + record + 48 );

		}

	}

	uint64_t at = directory;

	if ( count > size / 46 )
		count = size / 46;

	out.reserve ( static_cast < size_t > ( count ) );

	for ( uint64_t i = 0; i < count; i++ ) {

		if ( at + 46 > size || zip_le32 ( data + at ) != 0x02014B50u )
			return !out.empty ( );

		zip_entry& item = out.emplace ( );
		uint32_t name_length = zip_le16 ( data + at + 28 );
		uint32_t extra = zip_le16 ( data + at + 30 );
		uint32_t comment = zip_le16 ( data + at + 32 );

		item.flags = static_cast < uint16_t > ( zip_le16 ( data + at + 8 ) );
		item.method = static_cast < uint16_t > ( zip_le16 ( data + at + 10 ) );
		item.crc = zip_le32 ( data + at + 16 );
		item.packed = zip_le32 ( data + at + 20 );
		item.size = zip_le32 ( data + at + 24 );
		item.local = zip_le32 ( data + at + 42 );
		item.name = at + 46;
		item.name_length = name_length;

		if ( item.name + name_length > size ) {

			out.pop ( );

			return !out.empty ( );

		}

		bool wide_size = item.size == 0xFFFFFFFFu;
		bool wide_packed = item.packed == 0xFFFFFFFFu;
		bool wide_local = item.local == 0xFFFFFFFFu;

		if ( ( wide_size || wide_packed || wide_local ) && !zip_wide_fields ( data, size, item.name + name_length, extra, item, wide_size, wide_packed, wide_local ) ) {

			out.pop ( );

			return !out.empty ( );

		}

		at += 46 + static_cast < uint64_t > ( name_length ) + extra + comment;

	}

	return true;

}

bool loader::jvm::zip_extract ( const uint8_t* data, uint64_t size, const zip_entry& item, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( zip_encrypted ( item ) || item.local + 30 > size || zip_le32 ( data + item.local ) != 0x04034B50u || item.size > ( 1ull << 31 ) )
		return false;

	uint64_t start = item.local + 30 + zip_le16 ( data + item.local + 26 ) + zip_le16 ( data + item.local + 28 );

	if ( start > size || item.packed > size - start )
		return false;

	if ( item.method == 0 ) {

		if ( item.size > item.packed )
			return false;

		out.resize ( static_cast < size_t > ( item.size ) );
		__builtin_memcpy ( out.data ( ), data + start, static_cast < size_t > ( item.size ) );

	} else if ( item.method == 8 ) {

		if ( !base::inflate ( data + start, item.packed, out, item.size ) || out.size ( ) != item.size )
			return false;

	} else
		return false;

	return base::crc32 ( out.data ( ), out.size ( ) ) == item.crc;

}

bool loader::jvm::zip_name_ends ( const uint8_t* data, const zip_entry& item, const char* suffix ) {

	int32_t length = base::text_length ( suffix );

	if ( item.name_length < static_cast < uint32_t > ( length ) )
		return false;

	const uint8_t* tail = data + item.name + item.name_length - length;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( tail [ i ] != static_cast < uint8_t > ( suffix [ i ] ) )
			return false;

	}

	return true;

}
