#include "ui/tools/assets/verify/verify.h"
#include "base/inflate/inflate.h"
#include "base/md5/md5.h"

void ui::app::assets_verify_start ( ) {

	assets_status.clear ( );

	for ( int32_t i = 0; i < assets_archive.entries.count ( ); i++ )
		assets_status.push ( asset_status_unknown );

	for ( int32_t i = 0; i < 6; i++ )
		assets_verify_counts [ i ] = 0;

	assets_verify_at = 0;
	assets_verify_chunk = -1;
	assets_note.set ( L"Checking files\x2026" );

}

void ui::app::assets_verify_step ( ) {

	if ( assets_verify_at < 0 && assets_verify_chunk < 0 )
		return;

	uint64_t spent = 0;

	while ( assets_verify_at >= 0 && assets_verify_at < assets_archive.entries.count ( ) && spent < assets_verify_budget ) {

		const assets::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( assets_verify_at ) ];
		uint8_t& status = assets_status [ static_cast < size_t > ( assets_verify_at ) ];

		if ( assets_archive.format != assets::archive_format::VPK )
			status = asset_status_unknown;
		else if ( assets::entry_missing ( assets_archive, entry ) ) {

			status = asset_status_missing;
			assets_verify_counts [ verify_files_missing ]++;

		} else {

			base::list < uint8_t > bytes;
			bool read = assets::extract_asset ( assets_archive, assets_verify_at, bytes );
			bool same = read && base::crc32 ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) ) == static_cast < uint32_t > ( entry.extra );

			status = same ? asset_status_good : asset_status_bad;
			assets_verify_counts [ same ? verify_files_good : verify_files_bad ]++;
			spent += entry.size;

		}

		assets_verify_at++;

	}

	if ( assets_verify_at >= assets_archive.entries.count ( ) ) {

		assets_verify_at = -1;
		assets_verify_chunk = assets_archive.chunks.empty ( ) ? -1 : 0;

	}

	while ( assets_verify_chunk >= 0 && assets_verify_chunk < assets_archive.chunks.count ( ) && spent < assets_verify_budget ) {

		const assets::archive_chunk& chunk = assets_archive.chunks [ static_cast < size_t > ( assets_verify_chunk ) ];
		uint64_t room = 0;
		const uint8_t* source = assets::part_bytes ( assets_archive, chunk.part, room );

		if ( !source || chunk.offset + chunk.size > room )
			assets_verify_counts [ verify_chunks_missing ]++;
		else {

			uint8_t digest [ 16 ];
			bool same = true;

			base::md5 ( source + chunk.offset, chunk.size, digest );

			for ( int32_t k = 0; k < 16; k++ )
				same = same && digest [ k ] == chunk.md5 [ k ];

			assets_verify_counts [ same ? verify_chunks_good : verify_chunks_bad ]++;
			spent += chunk.size;

		}

		assets_verify_chunk++;

	}

	if ( assets_verify_chunk >= assets_archive.chunks.count ( ) )
		assets_verify_chunk = -1;

	base::writer note;

	if ( assets_verify_at >= 0 || assets_verify_chunk >= 0 ) {

		int32_t total = assets_archive.entries.count ( ) + assets_archive.chunks.count ( );
		int32_t done = assets_verify_at >= 0 ? assets_verify_at : assets_archive.entries.count ( ) + assets_verify_chunk;

		note.add ( L"Checking " ).number ( static_cast < int64_t > ( done ) * 100 / base::max ( total, 1 ) ).add ( L"%" );
		pending = base::max ( pending, 2 );

	} else {

		note.grouped ( static_cast < uint64_t > ( assets_verify_counts [ verify_files_good ] ) ).add ( L" files match, " ).number ( assets_verify_counts [ verify_files_bad ] ).add ( L" bad, " ).grouped ( static_cast < uint64_t > ( assets_verify_counts [ verify_files_missing ] ) ).add ( L" in missing parts" );

		if ( !assets_archive.chunks.empty ( ) )
			note.add ( L"; chunks " ).number ( assets_verify_counts [ verify_chunks_good ] ).add ( L" match, " ).number ( assets_verify_counts [ verify_chunks_bad ] ).add ( L" bad, " ).number ( assets_verify_counts [ verify_chunks_missing ] ).add ( L" missing" );

	}

	assets_note.set ( note.text ( ) );

}