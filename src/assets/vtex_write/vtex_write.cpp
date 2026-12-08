#include "assets/vtex_write/vtex_write.h"
#include "assets/dxt_encode/dxt_encode.h"
#include "assets/resource_writer/resource_writer.h"
#include "assets/writers/writers.h"
#include "assets/kv3_writer/kv3_writer.h"
#include "base/utility/utility.h"
#include "base/math/math.h"

bool assets::vtex_write_format ( int32_t format ) {

	return format == vtex_rgba8888 || format == vtex_bgra8888 || format == vtex_bc7 || format == vtex_dxt1 || format == vtex_dxt5;

}

int32_t assets::vtex_write_mip_count ( int32_t format, int32_t width, int32_t height ) {

	int32_t block_bytes = 0;
	int32_t mips = 1;

	if ( texture_block_bytes ( format, block_bytes ) ) {

		int32_t smallest = base::min ( width, height );

		while ( ( smallest >> mips ) >= 4 )
			mips++;

		return mips;

	}

	int32_t largest = base::max ( width, height );

	while ( ( largest >> mips ) >= 1 )
		mips++;

	return mips;

}

void assets::vtex_light_build ( vtex_light_table& out ) {

	auto to_linear = [ ] ( float value ) -> float {

		return value <= 0.04045f ? value / 12.92f : math::pow ( ( value + 0.055f ) / 1.055f, 2.4f );

	};

	for ( int32_t i = 0; i < 256; i++ )
		out.to_linear [ i ] = to_linear ( static_cast < float > ( i ) / 255.0f );

	for ( int32_t i = 0; i < 255; i++ )
		out.edges [ i ] = to_linear ( ( static_cast < float > ( i ) + 0.5f ) / 255.0f );

}

uint8_t assets::vtex_light_encode ( const vtex_light_table& table, float value ) {

	int32_t low = 0;
	int32_t high = 255;

	while ( low < high ) {

		int32_t middle = ( low + high ) >> 1;

		if ( table.edges [ middle ] <= value )
			low = middle + 1;
		else
			high = middle;

	}

	return static_cast < uint8_t > ( low );

}

void assets::vtex_box_axis_build ( int32_t from, int32_t to, vtex_box_axis& out ) {

	out = vtex_box_axis ( );

	double ratio = static_cast < double > ( from ) / static_cast < double > ( to );

	for ( int32_t i = 0; i < to; i++ ) {

		double begin = static_cast < double > ( i ) * ratio;
		double end = static_cast < double > ( i + 1 ) * ratio;
		int32_t first = base::clamp ( static_cast < int32_t > ( begin ), 0, from - 1 );
		int32_t last = base::clamp ( static_cast < int32_t > ( end ), first, from - 1 );

		if ( static_cast < double > ( last ) >= end && last > first )
			last--;

		out.start.push ( first );
		out.offset.push ( out.weight.count ( ) );

		int32_t taps = 0;

		for ( int32_t j = first; j <= last; j++ ) {

			double cover = base::min ( end, static_cast < double > ( j + 1 ) ) - base::max ( begin, static_cast < double > ( j ) );

			if ( cover <= 0.0 )
				continue;

			out.weight.push ( static_cast < float > ( cover / ratio ) );
			taps++;

		}

		if ( !taps ) {

			out.weight.push ( 1.0f );
			taps = 1;

		}

		out.count.push ( taps );

	}

}

void assets::vtex_box_reduce ( const uint8_t* bytes, const vtex_float_image* floats, int32_t width, int32_t height, int32_t to_width, int32_t to_height, bool srgb, const vtex_light_table& table, vtex_float_image& out ) {

	vtex_box_axis across;
	vtex_box_axis down;

	vtex_box_axis_build ( width, to_width, across );
	vtex_box_axis_build ( height, to_height, down );
	out.width = to_width;
	out.height = to_height;
	out.values.fill ( static_cast < size_t > ( to_width ) * static_cast < size_t > ( to_height ) * 4, 0.0f );

	for ( int32_t y = 0; y < to_height; y++ ) {

		int32_t y_first = down.start [ static_cast < size_t > ( y ) ];
		int32_t y_taps = down.count [ static_cast < size_t > ( y ) ];
		const float* y_weights = down.weight.data ( ) + down.offset [ static_cast < size_t > ( y ) ];

		for ( int32_t x = 0; x < to_width; x++ ) {

			int32_t x_first = across.start [ static_cast < size_t > ( x ) ];
			int32_t x_taps = across.count [ static_cast < size_t > ( x ) ];
			const float* x_weights = across.weight.data ( ) + across.offset [ static_cast < size_t > ( x ) ];
			float sum [ 4 ] = { };

			for ( int32_t ty = 0; ty < y_taps; ty++ ) {

				size_t row = static_cast < size_t > ( y_first + ty ) * static_cast < size_t > ( width );

				for ( int32_t tx = 0; tx < x_taps; tx++ ) {

					float weight = y_weights [ ty ] * x_weights [ tx ];
					size_t at = ( row + static_cast < size_t > ( x_first + tx ) ) * 4;

					if ( bytes ) {

						for ( int32_t c = 0; c < 4; c++ )
							sum [ c ] += weight * ( srgb && c < 3 ? table.to_linear [ bytes [ at + c ] ] : static_cast < float > ( bytes [ at + c ] ) / 255.0f );

					} else {

						for ( int32_t c = 0; c < 4; c++ )
							sum [ c ] += weight * floats->values [ at + c ];

					}

				}

			}

			float* to = out.values.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( to_width ) + static_cast < size_t > ( x ) ) * 4;

			for ( int32_t c = 0; c < 4; c++ )
				to [ c ] = sum [ c ];

		}

	}

}

void assets::vtex_float_to_bytes ( const vtex_float_image& in, bool srgb, const vtex_light_table& table, texture_image& out ) {

	out = texture_image ( );
	out.width = in.width;
	out.height = in.height;
	out.rgba.resize_raw ( static_cast < size_t > ( in.width ) * static_cast < size_t > ( in.height ) * 4 );

	for ( size_t i = 0; i < out.rgba.size ( ); i++ ) {

		float value = in.values [ i ];

		if ( srgb && ( i & 3 ) < 3 )
			out.rgba [ i ] = vtex_light_encode ( table, value );
		else
			out.rgba [ i ] = static_cast < uint8_t > ( base::clamp ( value, 0.0f, 1.0f ) * 255.0f + 0.5f );

	}

}

void assets::vtex_build_mips ( const texture_image& top, int32_t count, bool srgb, base::list < texture_image >& out ) {

	vtex_light_table table;
	vtex_float_image current;

	vtex_light_build ( table );
	out.clear ( );
	out.push ( top );

	for ( int32_t m = 1; m < count; m++ ) {

		vtex_float_image next;
		int32_t width = base::max ( top.width >> m, 1 );
		int32_t height = base::max ( top.height >> m, 1 );

		if ( m == 1 )
			vtex_box_reduce ( top.rgba.data ( ), nullptr, top.width, top.height, width, height, srgb, table, next );
		else
			vtex_box_reduce ( nullptr, &current, current.width, current.height, width, height, srgb, table, next );

		vtex_float_to_bytes ( next, srgb, table, out.emplace ( ) );
		current.values.swap ( next.values );
		current.width = next.width;
		current.height = next.height;

	}

}

void assets::vtex_resample ( const texture_image& image, int32_t width, int32_t height, bool srgb, texture_image& out ) {

	vtex_light_table table;
	vtex_float_image reduced;

	vtex_light_build ( table );
	vtex_box_reduce ( image.rgba.data ( ), nullptr, image.width, image.height, width, height, srgb, table, reduced );
	vtex_float_to_bytes ( reduced, srgb, table, out );

}

void assets::vtex_reflectivity ( const texture_image& image, bool srgb, float* out ) {

	vtex_light_table table;
	double sum [ 4 ] = { };
	size_t pixels = static_cast < size_t > ( image.width ) * static_cast < size_t > ( image.height );

	vtex_light_build ( table );

	for ( size_t i = 0; i < pixels; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			sum [ c ] += srgb && c < 3 ? static_cast < double > ( table.to_linear [ image.rgba [ i * 4 + c ] ] ) : static_cast < double > ( image.rgba [ i * 4 + c ] ) / 255.0;

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = pixels ? static_cast < float > ( sum [ c ] / static_cast < double > ( pixels ) ) : 0.0f;

}

bool assets::vtex_encode_level ( const texture_image& image, int32_t format, const bc7_encode_settings& settings, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( format == vtex_rgba8888 ) {

		out = image.rgba;

		return true;

	}

	if ( format == vtex_bgra8888 ) {

		out = image.rgba;

		for ( size_t i = 0; i + 3 < out.size ( ); i += 4 )
			base::swap ( out [ i ], out [ i + 2 ] );

		return true;

	}

	if ( format == vtex_bc7 ) {

		encode_bc7_image ( image.rgba.data ( ), image.width, image.height, settings, out );

		return true;

	}

	if ( format == vtex_dxt1 || format == vtex_dxt5 ) {

		encode_dxt_image ( image.rgba.data ( ), image.width, image.height, format == vtex_dxt5, out );

		return true;

	}

	return false;

}

void assets::vtex_dependencies ( const wchar_t* source, base::list < uint8_t >& out ) {

	kv3_tree tree;

	tree.items.emplace ( ).kind = kv3_kind::OBJECT;
	tree.items [ 0 ].id = tree.next_id++;
	tree.root = 0;

	int32_t inputs = tree_add ( tree, 0, -1, kv3_kind::ARRAY, L"m_InputDependencies" );

	if ( source && *source ) {

		int32_t input = tree_add ( tree, inputs, -1, kv3_kind::OBJECT, nullptr );

		tree_set_string ( tree, tree_add ( tree, input, -1, kv3_kind::STRING, L"m_RelativeFilename" ), source );
		tree_set_string ( tree, tree_add ( tree, input, -1, kv3_kind::STRING, L"m_SearchPath" ), L"csgo" );
		tree_set_number ( tree, tree_add ( tree, input, -1, kv3_kind::INTEGER, L"m_nFileCRC" ), 0.0 );
		tree_set_bool ( tree, tree_add ( tree, input, -1, kv3_kind::BOOLEAN, L"m_bOptional" ), false );
		tree_set_bool ( tree, tree_add ( tree, input, -1, kv3_kind::BOOLEAN, L"m_bFileExists" ), true );
		tree_set_bool ( tree, tree_add ( tree, input, -1, kv3_kind::BOOLEAN, L"m_bIsGameFile" ), false );

	}

	tree_add ( tree, 0, -1, kv3_kind::ARRAY, L"m_AdditionalInputDependencies" );
	tree_add ( tree, 0, -1, kv3_kind::ARRAY, L"m_ArgumentDependencies" );

	int32_t specials = tree_add ( tree, 0, -1, kv3_kind::ARRAY, L"m_SpecialDependencies" );
	int32_t compiler = tree_add ( tree, specials, -1, kv3_kind::OBJECT, nullptr );

	tree_set_string ( tree, tree_add ( tree, compiler, -1, kv3_kind::STRING, L"m_String" ), L"Texture Compiler Version" );
	tree_set_string ( tree, tree_add ( tree, compiler, -1, kv3_kind::STRING, L"m_CompilerIdentifier" ), L"CompileTexture" );
	tree_set_number ( tree, tree_add ( tree, compiler, -1, kv3_kind::INTEGER, L"m_nFingerprint" ), 0.0 );
	tree_set_number ( tree, tree_add ( tree, compiler, -1, kv3_kind::INTEGER, L"m_nUserData" ), 0.0 );
	tree_add ( tree, 0, -1, kv3_kind::ARRAY, L"m_SubassetReferences" );
	tree_add ( tree, 0, -1, kv3_kind::ARRAY, L"m_SubassetDefinitions" );
	tree_add ( tree, 0, -1, kv3_kind::ARRAY, L"m_AdditionalRelatedFiles" );
	tree_add ( tree, 0, -1, kv3_kind::ARRAY, L"m_ChildResourceList" );
	tree_add ( tree, 0, -1, kv3_kind::ARRAY, L"m_WeakReferenceList" );
	tree_add ( tree, 0, -1, kv3_kind::OBJECT, L"m_SearchableUserData" );
	kv3_write_binary ( tree, false, out );

}

bool assets::write_vtex ( const texture_image& image, const vtex_write_options& options, base::list < uint8_t >& out, base::text& problem ) {

	out.clear ( );

	if ( image.hdr || image.width < 1 || image.height < 1 || image.width > vtex_write_largest || image.height > vtex_write_largest || image.rgba.size ( ) != static_cast < size_t > ( image.width ) * static_cast < size_t > ( image.height ) * 4 ) {

		problem.set ( L"The image must be 8-bit RGBA between 1 and 16384 pixels on each side." );

		return false;

	}

	if ( !vtex_write_format ( options.format ) ) {

		problem.set ( L"Textures can be written as RGBA8888, BGRA8888, BC7, DXT1 or DXT5." );

		return false;

	}

	int32_t mips = options.mips ? vtex_write_mip_count ( options.format, image.width, image.height ) : 1;
	base::list < texture_image > levels;
	base::list < base::list < uint8_t > > encoded;
	float reflectivity [ 4 ] = { };

	vtex_build_mips ( image, mips, options.srgb, levels );
	vtex_reflectivity ( image, options.srgb, reflectivity );

	for ( int32_t m = 0; m < mips; m++ ) {

		if ( !vtex_encode_level ( levels [ static_cast < size_t > ( m ) ], options.format, options.bc7, encoded.emplace ( ) ) ) {

			problem.set ( L"A mip level could not be encoded." );

			return false;

		}

	}

	base::list < uint8_t > fallback;

	if ( options.fallback ) {

		texture_image small;

		vtex_resample ( image, vtex_fallback_side, vtex_fallback_side, options.srgb, small );
		encode_dxt_image ( small.rgba.data ( ), small.width, small.height, true, fallback );

	}

	base::list < resource_block_out > blocks;

	if ( options.dependencies ) {

		resource_block_out& red = blocks.emplace ( );

		red.fourcc = resource_red2_fourcc;
		vtex_dependencies ( options.source, red.data );

	}

	resource_block_out& data_block = blocks.emplace ( );
	base::list < uint8_t >& header = data_block.data;
	uint32_t extras = options.fallback ? 2 : 1;

	data_block.fourcc = resource_data_fourcc;
	put_u16 ( header, 1 );
	put_u16 ( header, 0 );

	for ( int32_t c = 0; c < 4; c++ )
		put_u32 ( header, __builtin_bit_cast ( uint32_t, reflectivity [ c ] ) );

	put_u16 ( header, static_cast < uint32_t > ( image.width ) );
	put_u16 ( header, static_cast < uint32_t > ( image.height ) );
	put_u16 ( header, 1 );
	header.push ( static_cast < uint8_t > ( options.format ) );
	header.push ( static_cast < uint8_t > ( mips ) );
	put_u32 ( header, 0 );
	put_u32 ( header, 8 );
	put_u32 ( header, extras );

	uint32_t payload = 40 + extras * 12;
	uint32_t entry = 40;

	if ( options.fallback ) {

		put_u32 ( header, vtex_extra_fallback );
		put_u32 ( header, payload - ( entry + 4 ) );
		put_u32 ( header, static_cast < uint32_t > ( fallback.count ( ) ) );
		payload += static_cast < uint32_t > ( fallback.count ( ) );
		entry += 12;

	}

	put_u32 ( header, vtex_extra_compressed );
	put_u32 ( header, payload - ( entry + 4 ) );
	put_u32 ( header, 12 );

	if ( options.fallback )
		put_bytes ( header, fallback );

	put_u32 ( header, 0 );
	put_u32 ( header, 8 );
	put_u32 ( header, static_cast < uint32_t > ( mips ) );

	for ( int32_t m = 0; m < mips; m++ )
		put_u32 ( header, static_cast < uint32_t > ( encoded [ static_cast < size_t > ( m ) ].count ( ) ) );

	write_resource ( blocks, vtex_write_resource_version, out );

	for ( int32_t m = mips - 1; m >= 0; m-- )
		put_bytes ( out, encoded [ static_cast < size_t > ( m ) ] );

	return true;

}

double assets::vtex_psnr_of ( double squared, double samples ) {

	if ( samples <= 0.0 || squared <= 0.0 )
		return vtex_psnr_identical;

	return base::min ( vtex_psnr_identical, 10.0 * static_cast < double > ( math::log ( static_cast < float > ( 65025.0 * samples / squared ) ) ) / 2.302585093 );

}

double assets::vtex_psnr ( const texture_image& a, const texture_image& b, double& squared ) {

	squared = 0.0;

	if ( a.width != b.width || a.height != b.height || a.rgba.size ( ) != b.rgba.size ( ) || a.rgba.empty ( ) )
		return 0.0;

	for ( size_t i = 0; i < a.rgba.size ( ); i++ ) {

		double d = static_cast < double > ( a.rgba [ i ] ) - static_cast < double > ( b.rgba [ i ] );

		squared += d * d;

	}

	return vtex_psnr_of ( squared, static_cast < double > ( a.rgba.size ( ) ) );

}