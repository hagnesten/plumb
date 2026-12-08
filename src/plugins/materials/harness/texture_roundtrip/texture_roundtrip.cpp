#ifdef PLUMB_HARNESS

#include "plugins/materials/harness/texture_roundtrip/texture_roundtrip.h"
#include "plugins/shared/harness/harness.h"
#include "assets/vtex_write/vtex_write.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/clock/clock.h"
#include "base/writer/writer.h"

bool harness::texture_layout_matches ( const uint8_t* data, uint64_t size, int32_t format, int32_t width, int32_t height, int32_t mips, assets::vtex_layout& layout ) {

	return assets::read_vtex_layout ( data, size, layout ) && layout.info.format == format && layout.info.width == width && layout.info.height == height && layout.info.mips == mips && !layout.info.compressed && layout.faces == 1 && layout.depth == 1;

}

bool harness::texture_roundtrip_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--texture-roundtrip" );
	const wchar_t* out_path = argument ( L"--material-out" );

	if ( !archive_path || !out_path )
		return false;

	int32_t limit = static_cast < int32_t > ( number_argument ( L"--texture-limit", 0 ) );
	int32_t every = base::max ( static_cast < int32_t > ( number_argument ( L"--texture-every", 1 ) ), 1 );
	int32_t bc7_every = base::max ( static_cast < int32_t > ( number_argument ( L"--texture-bc7-every", 10 ) ), 1 );
	int32_t largest = static_cast < int32_t > ( number_argument ( L"--texture-largest", 4096 ) );
	int32_t bc7_largest = static_cast < int32_t > ( number_argument ( L"--texture-bc7-largest", 2048 ) );
	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	texture_gate_totals totals;
	int32_t listed = 0;
	double started = base::seconds ( );

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"textures", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	auto note = [ & ] ( const wchar_t* what, const wchar_t* path ) {

		if ( listed >= 40 )
			return;

		append ( report, base::writer ( ).add ( L"FAIL " ).add ( what ).add ( L" " ).add ( path ) );
		listed++;

	};

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vtex_c" ) )
			continue;

		totals.files++;

		if ( ( totals.files - 1 ) % every || ( limit > 0 && totals.considered >= limit ) )
			continue;

		totals.considered++;

		base::list < uint8_t > bytes;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) ) {

			totals.missing++;
			continue;

		}

		assets::vtex_layout layout;

		if ( !assets::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) ) {

			totals.no_layout++;
			continue;

		}

		if ( layout.flags & ( assets::vtex_flag_cube | assets::vtex_flag_volume | assets::vtex_flag_array ) || layout.depth > 1 ) {

			totals.not_flat++;
			continue;

		}

		assets::texture_image image;
		base::text problem;

		if ( !assets::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, 0, 0, image, problem ) || image.hdr || image.rgba.size ( ) != static_cast < size_t > ( image.width ) * static_cast < size_t > ( image.height ) * 4 ) {

			totals.not_decoded++;
			continue;

		}

		if ( image.width > largest || image.height > largest ) {

			totals.too_large++;
			continue;

		}

		totals.decoded++;
		totals.pixels += static_cast < int64_t > ( image.width ) * image.height;

		double rgba_started = base::seconds ( );
		assets::vtex_write_options options;
		base::list < uint8_t > written;
		assets::vtex_layout again;

		options.format = assets::vtex_rgba8888;

		if ( !assets::write_vtex ( image, options, written, problem ) ) {

			note ( L"write", entry.path.get ( ) );
			continue;

		}

		totals.rgba_written++;

		int32_t mips = assets::vtex_write_mip_count ( assets::vtex_rgba8888, image.width, image.height );
		base::list < assets::texture_image > levels;

		if ( !texture_layout_matches ( written.data ( ), static_cast < uint64_t > ( written.count ( ) ), assets::vtex_rgba8888, image.width, image.height, mips, again ) ) {

			note ( L"header", entry.path.get ( ) );
			continue;

		}

		assets::vtex_build_mips ( image, mips, true, levels );

		bool exact = true;

		for ( int32_t m = 0; m < mips; m++ ) {

			assets::texture_image level;
			bool same = assets::decode_vtex_image ( written.data ( ), static_cast < uint64_t > ( written.count ( ) ), again, m, 0, level, problem ) && level.rgba.size ( ) == levels [ static_cast < size_t > ( m ) ].rgba.size ( ) && level.width == levels [ static_cast < size_t > ( m ) ].width && level.height == levels [ static_cast < size_t > ( m ) ].height;

			for ( size_t k = 0; same && k < level.rgba.size ( ); k++ )
				same = level.rgba [ k ] == levels [ static_cast < size_t > ( m ) ].rgba [ k ];

			if ( m == 0 ) {

				for ( size_t k = 0; same && k < level.rgba.size ( ); k++ )
					same = level.rgba [ k ] == image.rgba [ k ];

				totals.rgba_exact += same ? 1 : 0;

			} else {

				totals.mips_checked++;
				totals.mips_exact += same ? 1 : 0;

			}

			exact = exact && same;

		}

		if ( !exact )
			note ( L"rgba8888 differs", entry.path.get ( ) );

		totals.rgba_seconds += base::seconds ( ) - rgba_started;

		if ( ( totals.decoded - 1 ) % bc7_every )
			continue;

		if ( image.width > bc7_largest || image.height > bc7_largest ) {

			totals.bc7_skipped_large++;
			continue;

		}

		double bc7_started = base::seconds ( );
		int32_t bc7_mips = assets::vtex_write_mip_count ( assets::vtex_bc7, image.width, image.height );

		options.format = assets::vtex_bc7;
		options.bc7.partitions = base::clamp ( static_cast < int32_t > ( number_argument ( L"--texture-partitions", static_cast < uint64_t > ( options.bc7.partitions ) ) ), 1, assets::bc7_encode_most_partitions );
		options.bc7.refine = base::clamp ( static_cast < int32_t > ( number_argument ( L"--texture-refine", static_cast < uint64_t > ( options.bc7.refine ) ) ), 0, 8 );
		options.bc7.jitter = base::clamp ( static_cast < int32_t > ( number_argument ( L"--texture-jitter", static_cast < uint64_t > ( options.bc7.jitter ) ) ), 0, 64 );
		totals.bc7_tested++;

		if ( !assets::write_vtex ( image, options, written, problem ) || !texture_layout_matches ( written.data ( ), static_cast < uint64_t > ( written.count ( ) ), assets::vtex_bc7, image.width, image.height, bc7_mips, again ) ) {

			note ( L"bc7 write", entry.path.get ( ) );
			continue;

		}

		bool decoded = true;
		assets::texture_image top;
		double squared = 0.0;

		for ( int32_t m = 0; m < bc7_mips && decoded; m++ ) {

			assets::texture_image level;

			decoded = assets::decode_vtex_image ( written.data ( ), static_cast < uint64_t > ( written.count ( ) ), again, m, 0, level, problem );

			if ( m == 0 )
				top = level;

		}

		double psnr = decoded ? assets::vtex_psnr ( image, top, squared ) : 0.0;

		if ( decoded )
			totals.bc7_decoded++;
		else
			note ( L"bc7 decode", entry.path.get ( ) );

		totals.bc7_psnr_sum += psnr;
		totals.bc7_psnr_low = totals.bc7_tested == 1 ? psnr : base::min ( totals.bc7_psnr_low, psnr );
		totals.bc7_squared += squared;
		totals.bc7_samples += static_cast < double > ( image.rgba.size ( ) );

		if ( psnr < texture_psnr_floor ) {

			totals.bc7_below++;

			if ( listed < 40 ) {

				append ( report, base::writer ( ).add ( L"LOW PSNR " ).fixed ( psnr, 2 ).add ( L" dB " ).add ( entry.path.get ( ) ) );
				listed++;

			}

		}

		totals.bc7_seconds += base::seconds ( ) - bc7_started;

	}

	double aggregate = assets::vtex_psnr_of ( totals.bc7_squared, totals.bc7_samples );

	append ( report, base::writer ( ).add ( L"textures " ).number ( totals.files ).add ( L" in archive, checked " ).number ( totals.considered ).add ( L" (every " ).number ( every ).add ( L", limit " ).number ( limit ).add ( L"), missing parts " ).number ( totals.missing ).add ( L", no texture header " ).number ( totals.no_layout ).add ( L", cube/volume/array " ).number ( totals.not_flat ).add ( L", not 8-bit RGBA (HDR, JPEG or unsupported) " ).number ( totals.not_decoded ).add ( L", larger than " ).number ( largest ).add ( L" " ).number ( totals.too_large ) );
	append ( report, base::writer ( ).add ( L"decoded 2D RGBA8 images " ).number ( totals.decoded ).add ( L", pixels " ).number ( totals.pixels ) );
	append ( report, base::writer ( ).add ( L"rgba8888 written " ).number ( totals.rgba_written ).add ( L", mip 0 bit-exact " ).number ( totals.rgba_exact ).add ( L", smaller mips matching the box-filtered chain " ).number ( totals.mips_exact ).add ( L" of " ).number ( totals.mips_checked ).add ( L", seconds " ).fixed ( totals.rgba_seconds, 1 ) );
	append ( report, base::writer ( ).add ( L"bc7 every " ).number ( bc7_every ).add ( L"th decoded image: encoded " ).number ( totals.bc7_tested ).add ( L", every mip read back " ).number ( totals.bc7_decoded ).add ( L", PSNR mean " ).fixed ( totals.bc7_tested ? totals.bc7_psnr_sum / totals.bc7_tested : 0.0, 2 ).add ( L" dB, aggregate " ).fixed ( aggregate, 2 ).add ( L" dB, lowest " ).fixed ( totals.bc7_psnr_low, 2 ).add ( L" dB, below " ).fixed ( texture_psnr_floor, 0 ).add ( L" dB " ).number ( totals.bc7_below ).add ( L", skipped larger than " ).number ( bc7_largest ).add ( L" " ).number ( totals.bc7_skipped_large ).add ( L", seconds " ).fixed ( totals.bc7_seconds, 1 ) );
	append ( report, base::writer ( ).add ( L"total seconds " ).fixed ( base::seconds ( ) - started, 1 ) );
	write_text ( out_path, report );

	return true;

}

#endif