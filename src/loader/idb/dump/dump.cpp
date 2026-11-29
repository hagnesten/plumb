#include "loader/idb/dump/dump.h"
#include "loader/idb/header/header.h"
#include "base/writer/writer.h"

void loader::idb::dump_put ( base::list < wchar_t >& out, const wchar_t* text ) {

	for ( ; text && *text; text++ )
		out.push ( *text );

}

void loader::idb::dump_escaped ( base::list < wchar_t >& out, const wchar_t* text ) {

	for ( ; text && *text; text++ ) {

		if ( *text == L'\n' )
			dump_put ( out, L"\\n" );
		else if ( *text == L'\r' )
			dump_put ( out, L"\\r" );
		else if ( *text == L'\t' )
			dump_put ( out, L"\\t" );
		else
			out.push ( *text );

	}

}

void loader::idb::dump_database ( const database& data, const wchar_t* path, base::list < wchar_t >& out ) {

	base::writer line;

	auto flush = [ & ] ( ) {

		dump_put ( out, line.text ( ) );
		out.push ( L'\n' );
		line.clear ( );

	};

	line.add ( L"database " ).add ( path );
	flush ( );
	line.add ( L"magic " ).add ( data.header.magic ).add ( L" version " ).number ( data.header.version ).add ( data.wide ? L" 64-bit" : L" 32-bit" );
	flush ( );

	for ( int32_t i = 0; i < 6; i++ ) {

		const section_entry& entry = data.header.sections [ i ];

		if ( !entry.present )
			continue;

		line.add ( L"section " ).add ( section_titles [ i ] ).add ( L" offset 0x" ).hex ( entry.offset ).add ( L" stored " ).number ( static_cast < int64_t > ( entry.stored ) ).add ( L" size " ).number ( static_cast < int64_t > ( entry.size ) ).add ( entry.method ? L" compressed " : L" plain " ).number ( entry.method ).add ( L" checksum " ).hex ( entry.checksum, 8 );
		flush ( );

	}

	line.add ( L"btree page " ).number ( data.index.page_size ).add ( L" root " ).number ( data.index.root ).add ( L" pages " ).number ( data.index.visited ).add ( L" records " ).number ( data.index.records.count ( ) ).add ( L" declared " ).number ( data.index.declared ).add ( data.index.sorted ? L" sorted" : L" resorted" );
	flush ( );
	line.add ( L"flags " ).add ( data.has_flags ? L"read " : L"missing " ).number ( data.flags.ranges.count ( ) ).add ( L" ranges" );
	flush ( );

	for ( const flag_range& range : data.flags.ranges ) {

		line.add ( L"  range 0x" ).hex ( range.start ).add ( L"-0x" ).hex ( range.end ).add ( L" at 0x" ).hex ( range.offset );
		flush ( );

	}

	line.add ( L"input " ).add ( data.input_path.get ( ) );
	flush ( );
	line.add ( L"input size " ).number ( static_cast < int64_t > ( data.input_size ) ).add ( L" crc32 " ).hex ( data.input_crc, 8 ).add ( L" image base 0x" ).hex ( data.image_base ).add ( L" ida " ).add ( data.version.get ( ) );
	flush ( );

	if ( data.has_md5 ) {

		line.add ( L"md5 " );

		for ( int32_t i = 0; i < 16; i++ )
			line.hex ( data.md5 [ i ], 2 );

		flush ( );

	}

	if ( data.has_sha256 ) {

		line.add ( L"sha256 " );

		for ( int32_t i = 0; i < 32; i++ )
			line.hex ( data.sha256 [ i ], 2 );

		flush ( );

	}

	for ( const base::text& note : data.notes ) {

		line.add ( L"note " ).add ( note.get ( ) );
		flush ( );

	}

	int32_t automatic = 0;

	for ( const name_entry& item : data.names )
		automatic += item.automatic ? 1 : 0;

	int32_t user_types = 0;

	for ( const prototype_entry& item : data.prototypes )
		user_types += item.user ? 1 : 0;

	line.add ( L"counts segments " ).number ( data.segments.count ( ) ).add ( L" functions " ).number ( data.functions.count ( ) ).add ( L" names " ).number ( data.names.count ( ) ).add ( L" auto " ).number ( automatic ).add ( L" comments " ).number ( data.comments.count ( ) ).add ( L" function comments " ).number ( data.function_comments.count ( ) ).add ( L" prototypes " ).number ( data.prototypes.count ( ) ).add ( L" user " ).number ( user_types ).add ( L" typed " ).number ( data.typed.count ( ) ).add ( L" data types " ).number ( data.data_types ).add ( L" structs " ).number ( data.structs.count ( ) ).add ( L" enums " ).number ( data.enums.count ( ) ).add ( L" local types " ).number ( data.local_types.count ( ) ).add ( L" extra lines " ).number ( data.extra_lines );
	flush ( );

	for ( const segment_entry& item : data.segments ) {

		line.add ( L"segment 0x" ).hex ( item.start ).add ( L"-0x" ).hex ( item.end ).add ( L" " ).add ( item.name.get ( ) ).add ( L" " ).add ( item.kind.get ( ) ).add ( L" perm " ).number ( item.permissions ).add ( L" bits " ).number ( item.bitness ).add ( L" type " ).number ( item.type );
		flush ( );

	}

	for ( const function_entry& item : data.functions ) {

		line.add ( L"function 0x" ).hex ( item.start ).add ( L"-0x" ).hex ( item.end ).add ( L" flags 0x" ).hex ( item.flags );
		flush ( );

	}

	for ( const name_entry& item : data.names ) {

		line.add ( L"name 0x" ).hex ( item.address ).add ( item.automatic ? L" auto " : L" " );
		dump_put ( out, line.text ( ) );
		line.clear ( );
		dump_escaped ( out, item.text.get ( ) );
		out.push ( L'\n' );

	}

	for ( const comment_entry& item : data.comments ) {

		line.add ( item.repeatable ? L"repeatable 0x" : L"comment 0x" ).hex ( item.address ).add ( L" " );
		dump_put ( out, line.text ( ) );
		line.clear ( );
		dump_escaped ( out, item.text.get ( ) );
		out.push ( L'\n' );

	}

	for ( const comment_entry& item : data.function_comments ) {

		line.add ( item.repeatable ? L"function repeatable 0x" : L"function comment 0x" ).hex ( item.address ).add ( L" " );
		dump_put ( out, line.text ( ) );
		line.clear ( );
		dump_escaped ( out, item.text.get ( ) );
		out.push ( L'\n' );

	}

	for ( const prototype_entry& item : data.prototypes ) {

		line.add ( item.user ? L"prototype user 0x" : L"prototype 0x" ).hex ( item.address ).add ( L" " );
		dump_put ( out, line.text ( ) );
		line.clear ( );
		dump_escaped ( out, item.text.get ( ) );
		out.push ( L'\n' );

	}

	for ( const struct_entry& item : data.structs ) {

		line.add ( item.is_union ? L"union " : L"struct " ).add ( item.name.get ( ) ).add ( L" size " ).number ( static_cast < int64_t > ( item.size ) ).add ( L" members " ).number ( item.members.count ( ) ).add ( L" props 0x" ).hex ( item.properties );

		if ( !item.comment.empty ( ) )
			line.add ( L" // " ).add ( item.comment.get ( ) );

		flush ( );

		for ( const member_entry& member : item.members ) {

			line.add ( L"  +0x" ).hex ( member.offset ).add ( L" size " ).number ( static_cast < int64_t > ( member.size ) ).add ( L" flags 0x" ).hex ( member.flags, 8 ).add ( L" " ).add ( member.type.get ( ) ).add ( L" " ).add ( member.name.get ( ) );

			if ( !member.comment.empty ( ) )
				line.add ( L" // " ).add ( member.comment.get ( ) );

			flush ( );

		}

	}

	for ( const enum_entry& item : data.enums ) {

		line.add ( L"enum " ).add ( item.name.get ( ) ).add ( L" members " ).number ( item.members.count ( ) );
		flush ( );

		for ( const enum_member& member : item.members ) {

			line.add ( L"  " ).add ( member.name.get ( ) ).add ( L" = 0x" ).hex ( member.value );
			flush ( );

		}

	}

	for ( const local_type& item : data.local_types ) {

		line.add ( L"local " ).number ( item.ordinal ).add ( L" " ).add ( item.name.get ( ) );
		flush ( );

	}

}
