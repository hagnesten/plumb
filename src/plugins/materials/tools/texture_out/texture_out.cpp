#include "plugins/materials/tools/texture_out/texture_out.h"
#include "plugins/materials/tools/save/save.h"
#include "plugins/shared/disk/disk.h"
#include "assets/dxt_encode/dxt_encode.h"
#include "assets/bcn/bcn.h"
#include "loader/images/images.h"
#include "base/strings/strings.h"

bool materials::texture_format_named ( const wchar_t* name, int32_t& format ) {

	format = assets::vtex_bc7;

	if ( !name || !*name || base::same_text ( name, L"bc7" ) )
		return true;

	if ( base::same_text ( name, L"rgba8888" ) || base::same_text ( name, L"rgba" ) )
		format = assets::vtex_rgba8888;
	else if ( base::same_text ( name, L"bgra8888" ) )
		format = assets::vtex_bgra8888;
	else if ( base::same_text ( name, L"dxt1" ) || base::same_text ( name, L"bc1" ) )
		format = assets::vtex_dxt1;
	else if ( base::same_text ( name, L"dxt5" ) || base::same_text ( name, L"bc3" ) )
		format = assets::vtex_dxt5;
	else
		return false;

	return true;

}

void materials::texture_game_path ( const wchar_t* path, base::writer& out ) {

	int32_t length = base::text_length ( path );

	if ( base::ends_with_folded ( path, L"_c" ) )
		length -= 2;

	for ( int32_t i = 0; i < length; i++ )
		out.add ( path [ i ] == L'\\' ? L'/' : path [ i ] );

	if ( !base::ends_with_folded ( out.text ( ), L".vtex" ) )
		out.add ( L".vtex" );

}

bool materials::write_png_texture ( const wchar_t* png_path, const wchar_t* game_path, int32_t format, bool data, const wchar_t* folder, base::writer& written_path, texture_written& info, base::text& problem ) {

	info = texture_written ( );

	base::list < uint8_t > png;
	loader::picture picture;

	if ( !png_path || !*png_path || !disk::read_bytes_from_disk ( png_path, png ) || !loader::decode_png ( png.data ( ), static_cast < uint64_t > ( png.count ( ) ), picture ) ) {

		problem.set ( L"The PNG could not be read or decoded." );

		return false;

	}

	base::writer game;
	base::writer source;

	texture_game_path ( game_path, game );

	if ( !material_output_path ( folder, game.text ( ), written_path ) ) {

		problem.set ( L"Give a game path and a folder." );

		return false;

	}

	assets::texture_image image;

	image.width = picture.width;
	image.height = picture.height;
	image.rgba.resize_raw ( static_cast < size_t > ( picture.width ) * static_cast < size_t > ( picture.height ) * 4 );

	for ( size_t i = 0; i + 3 < image.rgba.size ( ); i += 4 ) {

		image.rgba [ i ] = picture.bgra [ i + 2 ];
		image.rgba [ i + 1 ] = picture.bgra [ i + 1 ];
		image.rgba [ i + 2 ] = picture.bgra [ i ];
		image.rgba [ i + 3 ] = picture.bgra [ i + 3 ];

	}

	const wchar_t* rooted = disk::game_path_start ( game.text ( ) );
	int32_t stem = base::text_length ( rooted ? rooted : game.text ( ) ) - 5;

	for ( int32_t i = 0; i < stem; i++ )
		source.add ( ( rooted ? rooted : game.text ( ) ) [ i ] );

	source.add ( L".png" );

	assets::vtex_write_options options;
	base::list < uint8_t > bytes;

	options.format = format;
	options.srgb = !data;
	options.source = source.text ( );

	if ( !assets::write_vtex ( image, options, bytes, problem ) )
		return false;

	if ( !disk::write_bytes ( written_path.text ( ), bytes ) ) {

		problem.set ( L"The texture file could not be written." );

		return false;

	}

	base::list < uint8_t > again;
	assets::vtex_layout layout;
	assets::texture_image top;
	double squared = 0.0;

	if ( !disk::read_bytes_from_disk ( written_path.text ( ), again ) || !assets::read_vtex_layout ( again.data ( ), static_cast < uint64_t > ( again.count ( ) ), layout ) || !assets::decode_vtex_image ( again.data ( ), static_cast < uint64_t > ( again.count ( ) ), layout, 0, 0, top, problem ) ) {

		problem.set ( L"The written texture did not read back." );

		return false;

	}

	info.width = layout.info.width;
	info.height = layout.info.height;
	info.mips = layout.info.mips;
	info.format = layout.info.format;
	info.bytes = again.count ( );
	info.psnr = assets::vtex_psnr ( image, top, squared );

	return true;

}

int32_t materials::texture_self_test ( base::writer& notes ) {

	int32_t failed = 0;
	uint32_t seed = 0x2545F491u;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok )
			return;

		failed++;
		notes.add ( L"materials fail " ).add ( what ).add ( L"\n" );

	};

	auto next = [ & ] ( ) -> uint32_t {

		seed = seed * 1664525u + 1013904223u;

		return seed >> 24;

	};

	uint8_t noise [ 64 ];
	uint8_t gradient [ 64 ];
	uint8_t split [ 64 ];
	uint8_t ramp [ 64 ];

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t x = i & 3;
		int32_t y = i >> 2;

		for ( int32_t c = 0; c < 4; c++ )
			noise [ i * 4 + c ] = static_cast < uint8_t > ( next ( ) );

		ramp [ i * 4 ] = static_cast < uint8_t > ( 60 + i * 4 );
		ramp [ i * 4 + 1 ] = static_cast < uint8_t > ( 100 + i * 3 );
		ramp [ i * 4 + 2 ] = static_cast < uint8_t > ( 30 + i * 2 );
		ramp [ i * 4 + 3 ] = static_cast < uint8_t > ( 255 - i * 3 );

		gradient [ i * 4 ] = static_cast < uint8_t > ( 40 + x * 30 + y * 5 );
		gradient [ i * 4 + 1 ] = static_cast < uint8_t > ( 90 + x * 20 );
		gradient [ i * 4 + 2 ] = static_cast < uint8_t > ( 200 - y * 25 );
		gradient [ i * 4 + 3 ] = static_cast < uint8_t > ( 255 - x * 40 - y * 10 );
		split [ i * 4 ] = x < 2 ? 220 : 10;
		split [ i * 4 + 1 ] = x < 2 ? 30 : 60;
		split [ i * 4 + 2 ] = x < 2 ? 40 : 230;
		split [ i * 4 + 3 ] = 255;

	}

	const int32_t tries [ 22 ] [ 4 ] = { { 0, 0, 0, 0 }, { 0, 15, 0, 0 }, { 2, 0, 0, 0 }, { 2, 63, 0, 0 }, { 1, 0, 0, 0 }, { 1, 13, 0, 0 }, { 1, 63, 0, 0 }, { 3, 0, 0, 0 }, { 3, 34, 0, 0 }, { 4, 0, 0, 0 }, { 4, 0, 0, 1 }, { 4, 0, 2, 0 }, { 4, 0, 3, 1 }, { 5, 0, 0, 0 }, { 5, 0, 1, 0 }, { 5, 0, 2, 0 }, { 5, 0, 3, 0 }, { 6, 0, 0, 0 }, { 7, 0, 0, 0 }, { 7, 17, 0, 0 }, { 7, 50, 0, 0 }, { 7, 63, 0, 0 } };
	const uint8_t* samples [ 4 ] = { noise, gradient, split, ramp };
	assets::bc7_encode_settings settings;
	int32_t mismatches = 0;

	for ( int32_t s = 0; s < 4; s++ ) {

		int32_t pixels [ 16 ] [ 4 ] = { };

		for ( int32_t i = 0; i < 64; i++ )
			pixels [ i >> 2 ] [ i & 3 ] = samples [ s ] [ i ];

		for ( int32_t t = 0; t < 22; t++ ) {

			assets::bc7_fit fit;
			uint8_t block [ 16 ];

			assets::bc7_try_mode ( pixels, tries [ t ] [ 0 ], tries [ t ] [ 1 ], tries [ t ] [ 2 ], tries [ t ] [ 3 ], settings, fit );
			assets::bc7_fix_anchors ( fit );
			assets::bc7_pack ( fit, block );
			mismatches += assets::bc7_block_error ( samples [ s ], block ) == fit.error ? 0 : 1;

		}

	}

	verify ( mismatches == 0, L"every BC7 mode, partition, rotation and index selector packs blocks the decoder reads back with exactly the error the encoder measured" );

	int32_t solid_errors = 0;

	for ( int32_t k = 0; k < 24; k++ ) {

		uint8_t solid [ 64 ];
		uint8_t color [ 4 ] = { static_cast < uint8_t > ( next ( ) ), static_cast < uint8_t > ( next ( ) ), static_cast < uint8_t > ( next ( ) ), static_cast < uint8_t > ( k & 1 ? 255 : next ( ) ) };
		uint8_t block [ 16 ];

		for ( int32_t i = 0; i < 64; i++ )
			solid [ i ] = color [ i & 3 ];

		assets::encode_bc7_block ( solid, settings, block );
		solid_errors += assets::bc7_block_error ( solid, block ) ? 1 : 0;

	}

	verify ( solid_errors == 0, L"BC7 reproduces any solid colour and alpha exactly" );

	uint8_t block [ 16 ];

	assets::encode_bc7_block ( split, settings, block );

	uint32_t split_error = assets::bc7_block_error ( split, block );

	assets::encode_bc7_block ( ramp, settings, block );

	double ramp_psnr = assets::vtex_psnr_of ( static_cast < double > ( assets::bc7_block_error ( ramp, block ) ), 64.0 );

	assets::encode_bc7_block ( gradient, settings, block );

	double gradient_psnr = assets::vtex_psnr_of ( static_cast < double > ( assets::bc7_block_error ( gradient, block ) ), 64.0 );

	assets::encode_bc7_block ( noise, settings, block );

	double noise_psnr = assets::vtex_psnr_of ( static_cast < double > ( assets::bc7_block_error ( noise, block ) ), 64.0 );

	verify ( split_error == 0 && ramp_psnr >= 45.0 && gradient_psnr >= 30.0 && noise_psnr >= 14.0, L"BC7 blocks: a two-colour split is exact through a partitioned mode, a colour and alpha ramp stays above 45 dB, a planar gradient above 30 dB" );

	uint8_t decoded [ 64 ];
	uint8_t dxt [ 16 ];
	double dxt_squared = 0.0;

	assets::encode_bc3_block ( ramp, dxt );
	assets::decode_bc1_block ( dxt + 8, decoded, false );
	assets::decode_bc3_alpha ( dxt, decoded, 3 );

	for ( int32_t i = 0; i < 64; i++ )
		dxt_squared += static_cast < double > ( ( decoded [ i ] - ramp [ i ] ) * ( decoded [ i ] - ramp [ i ] ) );

	verify ( assets::vtex_psnr_of ( dxt_squared, 64.0 ) >= 32.0, L"DXT5 blocks encode a colour and alpha ramp above 32 dB" );

	assets::texture_image checker;
	base::list < assets::texture_image > levels;

	checker.width = 2;
	checker.height = 2;
	checker.rgba.fill ( 16, 255 );

	for ( int32_t c = 0; c < 3; c++ ) {

		checker.rgba [ static_cast < size_t > ( c ) ] = 0;
		checker.rgba [ static_cast < size_t > ( 12 + c ) ] = 0;

	}

	assets::vtex_build_mips ( checker, 2, true, levels );

	bool light = levels.count ( ) == 2 && levels [ 1 ].rgba [ 0 ] == 188 && levels [ 1 ].rgba [ 3 ] == 255;

	assets::vtex_build_mips ( checker, 2, false, levels );
	light = light && levels [ 1 ].rgba [ 0 ] == 128;
	verify ( light, L"colour mips average in linear light (black and white make 188), data mips average plain values (128)" );

	assets::texture_image odd;

	odd.width = 13;
	odd.height = 7;
	odd.rgba.resize_raw ( 13 * 7 * 4 );

	for ( size_t i = 0; i < odd.rgba.size ( ); i++ )
		odd.rgba [ i ] = static_cast < uint8_t > ( next ( ) );

	const int32_t formats [ 5 ] = { assets::vtex_rgba8888, assets::vtex_bgra8888, assets::vtex_bc7, assets::vtex_dxt1, assets::vtex_dxt5 };
	const int32_t expected_mips [ 5 ] = { 4, 4, 1, 1, 1 };
	bool files_ok = true;

	for ( int32_t f = 0; f < 5; f++ ) {

		assets::vtex_write_options options;
		base::list < uint8_t > bytes;
		assets::vtex_layout layout;
		base::text problem;
		uint64_t offset = 0;
		uint64_t length = 0;

		options.format = formats [ f ];
		options.source = L"materials/custom/test_color.png";
		assets::vtex_build_mips ( odd, expected_mips [ f ], true, levels );

		bool ok = assets::write_vtex ( odd, options, bytes, problem ) && assets::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) && layout.info.format == formats [ f ] && layout.info.width == 13 && layout.info.height == 7 && layout.info.mips == expected_mips [ f ] && assets::find_resource_block ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), "RED2", offset, length );

		for ( int32_t m = 0; ok && m < layout.info.mips; m++ ) {

			assets::texture_image level;
			double squared = 0.0;

			ok = assets::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, m, 0, level, problem );

			if ( ok && f < 2 ) {

				ok = level.rgba.size ( ) == levels [ static_cast < size_t > ( m ) ].rgba.size ( );

				for ( size_t k = 0; ok && k < level.rgba.size ( ); k++ )
					ok = level.rgba [ k ] == levels [ static_cast < size_t > ( m ) ].rgba [ k ];

			} else if ( ok )
				ok = assets::vtex_psnr ( odd, level, squared ) > 6.0;

		}

		files_ok = files_ok && ok;

	}

	verify ( files_ok, L"a 13x7 texture written as RGBA8888, BGRA8888, BC7, DXT1 and DXT5 reads back through the texture reader with its header, dependencies and every mip" );

	assets::texture_image smooth;
	assets::vtex_write_options options;
	base::list < uint8_t > bytes;
	assets::vtex_layout layout;
	base::text problem;
	assets::texture_image top;
	double squared = 0.0;

	smooth.width = 64;
	smooth.height = 32;
	smooth.rgba.resize_raw ( 64 * 32 * 4 );

	for ( int32_t y = 0; y < 32; y++ ) {

		for ( int32_t x = 0; x < 64; x++ ) {

			uint8_t* p = smooth.rgba.data ( ) + ( y * 64 + x ) * 4;

			p [ 0 ] = static_cast < uint8_t > ( x * 4 );
			p [ 1 ] = static_cast < uint8_t > ( y * 8 );
			p [ 2 ] = static_cast < uint8_t > ( 128 + ( ( x + y ) & 63 ) );
			p [ 3 ] = static_cast < uint8_t > ( 255 - y * 2 );

		}

	}

	options.format = assets::vtex_bc7;

	bool smooth_ok = assets::write_vtex ( smooth, options, bytes, problem ) && assets::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) && layout.info.mips == 4 && assets::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, 0, 0, top, problem ) && assets::vtex_psnr ( smooth, top, squared ) >= 40.0;

	verify ( smooth_ok, L"a 64x32 BC7 texture stops its mips at 4 pixels like game files and decodes above 40 dB" );

	return failed;

}