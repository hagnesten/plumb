#include "loader/dos/resources/resources.h"
#include "loader/dos/segments/segments.h"
#include "base/strings/strings.h"

const wchar_t* const loader::ne_resource_types [ ] = {
	nullptr,
	L"RT_CURSOR",
	L"RT_BITMAP",
	L"RT_ICON",
	L"RT_MENU",
	L"RT_DIALOG",
	L"RT_STRING",
	L"RT_FONTDIR",
	L"RT_FONT",
	L"RT_ACCELERATOR",
	L"RT_RCDATA",
	L"RT_MESSAGETABLE",
	L"RT_GROUP_CURSOR",
	nullptr,
	L"RT_GROUP_ICON",
	L"RT_NAMETABLE",
	L"RT_VERSION",
	L"RT_DLGINCLUDE",
	nullptr,
	L"RT_PLUGPLAY",
	L"RT_VXD",
	L"RT_ANICURSOR",
	L"RT_ANIICON",
	L"RT_HTML",
	L"RT_MANIFEST",
};

const int32_t loader::ne_resource_type_count = static_cast < int32_t > ( sizeof ( ne_resource_types ) / sizeof ( ne_resource_types [ 0 ] ) );

const wchar_t* loader::ne_resource_type_name ( uint16_t type ) {

	if ( type >= ne_resource_type_count )
		return nullptr;

	return ne_resource_types [ type ];

}

void loader::ne_read_resources ( const binary& file, const ne_info& info, base::list < ne_resource >& out ) {

	out.clear ( );

	if ( !info.at || info.resource_table == info.resident_table )
		return;

	uint64_t at = info.at + info.resource_table;
	uint64_t end = info.resident_table > info.resource_table ? info.at + info.resident_table : file.size;

	end = base::min ( end, file.size );

	if ( at + 2 > end )
		return;

	uint32_t shift = file.read16 ( at );

	if ( shift > 16 )
		return;

	uint64_t place = at + 2;

	while ( place + 2 <= end && out.count ( ) < 0x10000 ) {

		uint16_t type = file.read16 ( place );

		if ( !type || place + 8 > end )
			break;

		uint32_t count = file.read16 ( place + 2 );

		place += 8;

		for ( uint32_t k = 0; k < count && place + 12 <= end; k++, place += 12 ) {

			ne_resource& item = out.emplace ( );
			uint16_t id = file.read16 ( place + 6 );

			item.offset = static_cast < uint64_t > ( file.read16 ( place ) ) << shift;
			item.length = static_cast < uint32_t > ( static_cast < uint64_t > ( file.read16 ( place + 2 ) ) << shift );
			item.flags = file.read16 ( place + 4 );

			if ( type & 0x8000 )
				item.type = static_cast < uint16_t > ( type & 0x7FFF );
			else
				real_pascal ( file, at + type, item.type_name );

			if ( id & 0x8000 )
				item.id = static_cast < uint16_t > ( id & 0x7FFF );
			else
				real_pascal ( file, at + id, item.id_name );

		}

	}

}

void loader::ne_resource_identifier ( const wchar_t* value, base::writer& out ) {

	int32_t length = 0;

	for ( ; value [ length ] && length < 48; length++ ) {

		wchar_t c = value [ length ];
		bool plain = ( c >= L'a' && c <= L'z' ) || ( c >= L'A' && c <= L'Z' ) || ( c >= L'0' && c <= L'9' ) || c == L'_';

		out.add ( plain ? c : L'_' );

	}

	if ( !length )
		out.add ( L"_" );

}

void loader::ne_resource_type_text ( const ne_resource& item, base::writer& out ) {

	if ( !item.type_name.empty ( ) ) {

		ne_resource_identifier ( item.type_name.get ( ), out );

		return;

	}

	const wchar_t* name = ne_resource_type_name ( item.type );

	if ( name )
		out.add ( name );
	else
		out.add ( L"RT_" ).number ( item.type );

}

void loader::ne_resource_label ( const ne_resource& item, base::writer& out ) {

	ne_resource_type_text ( item, out );
	out.add ( L"_" );

	if ( !item.id_name.empty ( ) )
		ne_resource_identifier ( item.id_name.get ( ), out );
	else
		out.number ( item.id );

}

uint32_t loader::ne_map_resources ( binary& file, base::list < ne_resource >& items, uint32_t paragraph ) {

	uint64_t low = ~0ull;
	uint64_t high = 0;

	for ( const ne_resource& item : items ) {

		if ( !item.length || item.offset >= file.size )
			continue;

		low = base::min ( low, item.offset );
		high = base::max ( high, base::min < uint64_t > ( item.offset + item.length, file.size ) );

	}

	if ( high <= low )
		return paragraph;

	uint64_t span = high - low;
	uint64_t start = static_cast < uint64_t > ( paragraph ) * 16;
	section& made = real_section ( file, L"resources", -1, start, span, low, span, kind::CONSTANT );

	made.read = true;

	for ( uint64_t step = 0; step < span; step += 0x10000 )
		real_paragraph ( file, paragraph + static_cast < uint32_t > ( step >> 4 ) );

	for ( ne_resource& item : items ) {

		if ( !item.length || item.offset >= file.size )
			continue;

		item.address = start + ( item.offset - low );
		item.entry = item.offset;

		base::writer label;
		symbol& mark = file.labels.emplace ( );

		ne_resource_label ( item, label );
		mark.name.set ( label.text ( ) );
		mark.address = item.address;

	}

	return paragraph + static_cast < uint32_t > ( ( span + 15 ) >> 4 );

}

void loader::ne_resource_notes ( binary& file, const base::list < ne_resource >& items ) {

	if ( items.empty ( ) )
		return;

	base::writer line;
	int32_t shown = 0;

	line.add ( L"Resources " ).number ( items.count ( ) ).add ( L":" );

	for ( int32_t i = 0; i < items.count ( ); i++ ) {

		const ne_resource& item = items [ static_cast < size_t > ( i ) ];
		bool first = true;

		for ( int32_t k = 0; k < i && first; k++ ) {

			const ne_resource& other = items [ static_cast < size_t > ( k ) ];

			if ( other.type == item.type && base::same_text ( other.type_name.get ( ), item.type_name.get ( ) ) )
				first = false;

		}

		if ( !first )
			continue;

		int32_t same = 0;

		for ( const ne_resource& other : items ) {

			if ( other.type == item.type && base::same_text ( other.type_name.get ( ), item.type_name.get ( ) ) )
				same++;

		}

		line.add ( L" " );
		ne_resource_type_text ( item, line );
		line.add ( L" " ).number ( same );

	}

	line.add ( L"." );
	real_note ( file, line );

	for ( const ne_resource& item : items ) {

		if ( shown == 64 ) {

			line.clear ( );
			line.add ( L"And " ).number ( items.count ( ) - shown ).add ( L" more resources." );
			real_note ( file, line );

			break;

		}

		wchar_t place [ 16 ];

		line.clear ( );
		line.add ( L"Resource " );
		ne_resource_label ( item, line );

		if ( item.address && real_text ( file, item.address, place, 16 ) > 0 )
			line.add ( L" at " ).add ( place );

		line.add ( L", " ).grouped ( item.length ).add ( L" bytes at file offset " ).hex ( item.offset ).add ( L"h" );

		if ( item.flags & 0x0070 ) {

			line.add ( L" (" );

			const wchar_t* gap = L"";

			if ( item.flags & 0x0010 ) {

				line.add ( gap ).add ( L"moveable" );
				gap = L", ";

			}

			if ( item.flags & 0x0020 ) {

				line.add ( gap ).add ( L"pure" );
				gap = L", ";

			}

			if ( item.flags & 0x0040 )
				line.add ( gap ).add ( L"preload" );

			line.add ( L")" );

		}

		line.add ( L"." );
		real_note ( file, line );
		shown++;

	}

}
