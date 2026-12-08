#ifdef PLUMB_HARNESS

#include "plugins/models/harness/vpk_all/vpk_all.h"
#include "plugins/models/tools/vpk_out/vpk_out.h"
#include "plugins/shared/harness/harness.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_vpk_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-vpk-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"vpk", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	base::list < assets::sample_file > files;
	base::list < base::list < char > > names;
	base::list < int32_t > sources;
	int32_t models = 0;

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		if ( models++ % 10 != 0 || assets::entry_missing ( archive, entry ) )
			continue;

		sources.push ( i );

	}

	names.resize ( sources.count ( ) );

	for ( int32_t k = 0; k < sources.count ( ); k++ ) {

		assets::sample_file& file = files.emplace ( );

		models::narrow_game_path ( archive.entries [ static_cast < size_t > ( sources [ static_cast < size_t > ( k ) ] ) ].path.get ( ), names [ static_cast < size_t > ( k ) ] );
		file.path = names [ static_cast < size_t > ( k ) ].data ( );
		assets::extract_asset ( archive, sources [ static_cast < size_t > ( k ) ], file.bytes );

	}

	base::list < uint8_t > packed;
	assets::asset_archive back;
	int32_t matched = 0;
	int32_t listed = 0;
	uint64_t total = 0;

	assets::build_vpk ( files, packed );

	bool opened = assets::open_archive_view ( packed.data ( ), static_cast < uint64_t > ( packed.count ( ) ), L"packed", back );

	for ( int32_t k = 0; opened && k < files.count ( ); k++ ) {

		const assets::sample_file& file = files [ static_cast < size_t > ( k ) ];
		const wchar_t* wanted = archive.entries [ static_cast < size_t > ( sources [ static_cast < size_t > ( k ) ] ) ].path.get ( );
		int32_t found = -1;

		for ( int32_t e = 0; e < back.entries.count ( ) && found < 0; e++ )
			if ( base::compare_folded ( back.entries [ static_cast < size_t > ( e ) ].path.get ( ), wanted ) == 0 )
				found = e;

		base::list < uint8_t > bytes;
		bool same = found >= 0 && assets::extract_asset ( back, found, bytes ) && bytes.count ( ) == file.bytes.count ( );

		for ( int32_t b = 0; same && b < bytes.count ( ); b++ )
			same = bytes [ static_cast < size_t > ( b ) ] == file.bytes [ static_cast < size_t > ( b ) ];

		total += static_cast < uint64_t > ( file.bytes.count ( ) );

		if ( same )
			matched++;
		else if ( listed++ < 20 ) {

			base::writer line;

			line.add ( found < 0 ? L"FAIL not found " : L"FAIL different " ).add ( wanted ).add ( L" packed as " );

			for ( const char* at = file.path; *at; at++ )
				line.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( *at ) ) );

			for ( int32_t e = 0; e < back.entries.count ( ); e++ )
				if ( back.entries [ static_cast < size_t > ( e ) ].size == static_cast < uint64_t > ( file.bytes.count ( ) ) )
					line.add ( L" | same size entry " ).add ( back.entries [ static_cast < size_t > ( e ) ].path.get ( ) );

			append ( report, line );

		}

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" packed into one VPK (every 10th) " ).number ( files.count ( ) ).add ( L" opened by Plumb's reader " ).add ( opened ? L"yes" : L"no" ).add ( L" entries " ).number ( opened ? back.entries.count ( ) : 0 ).add ( L" found at their game paths with identical bytes " ).number ( matched ).add ( L" bytes " ).number ( static_cast < int64_t > ( total ) ).add ( L" vpk bytes " ).number ( packed.count ( ) ) );
	write_text ( out_path, report );

	return true;

}

#endif