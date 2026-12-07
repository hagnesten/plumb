#include "assets/texture/texture.h"
#include "assets/bcn/bcn.h"
#include "assets/bc6h/bc6h.h"
#include "assets/etc/etc.h"
#include "assets/resource/resource.h"
#include "assets/kv3/kv3.h"
#include "assets/unity/unity.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const wchar_t* assets::texture_format_name ( int32_t format ) {

	const wchar_t* names [ 29 ] = { L"Unknown", L"DXT1", L"DXT5", L"I8", L"RGBA8888", L"R16", L"RG1616", L"RGBA16161616", L"R16F", L"RG1616F", L"RGBA16161616F", L"R32F", L"RG3232F", L"RGB323232F", L"RGBA32323232F", L"JPEG RGBA8888", L"PNG RGBA8888", L"JPEG DXT5", L"PNG DXT5", L"BC6H", L"BC7", L"BC5 (ATI2N)", L"IA88", L"ETC2", L"ETC2 EAC", L"R11 EAC", L"RG11 EAC", L"BC4 (ATI1N)", L"BGRA8888" };

	if ( format == vtex_r8 )
		return L"R8";

	return format >= 0 && format < 29 ? names [ format ] : L"Unknown";

}

bool assets::texture_block_bytes ( int32_t format, int32_t& block_bytes ) {

	block_bytes = 0;

	if ( format == vtex_dxt1 || format == vtex_ati1n || format == vtex_etc2 || format == vtex_r11_eac )
		block_bytes = 8;
	else if ( format == vtex_dxt5 || format == vtex_bc7 || format == vtex_bc6h || format == vtex_ati2n || format == vtex_etc2_eac || format == vtex_rg11_eac )
		block_bytes = 16;

	return block_bytes > 0;

}

int32_t assets::texture_pixel_bytes ( int32_t format ) {

	switch ( format ) {

	case vtex_i8:
	case vtex_r8:
		return 1;

	case vtex_r16:
	case vtex_r16f:
	case vtex_ia88:
		return 2;

	case vtex_rgba8888:
	case vtex_bgra8888:
	case vtex_rg1616:
	case vtex_rg1616f:
	case vtex_r32f:
		return 4;

	case vtex_rgba16161616:
	case vtex_rgba16161616f:
	case vtex_rg3232f:
		return 8;

	case vtex_rgb323232f:
		return 12;

	case vtex_rgba32323232f:
		return 16;

	default:
		return 0;

	}

}

uint64_t assets::texture_level_bytes ( int32_t format, int32_t width, int32_t height ) {

	int32_t block_bytes = 0;

	width = width < 1 ? 1 : width;
	height = height < 1 ? 1 : height;

	if ( texture_block_bytes ( format, block_bytes ) )
		return static_cast < uint64_t > ( ( width + 3 ) / 4 ) * static_cast < uint64_t > ( ( height + 3 ) / 4 ) * static_cast < uint64_t > ( block_bytes );

	return static_cast < uint64_t > ( width ) * static_cast < uint64_t > ( height ) * static_cast < uint64_t > ( texture_pixel_bytes ( format ) );

}

bool assets::read_vtex_sheet ( const uint8_t* data, uint64_t size, const vtex_layout& layout, texture_sheet& out ) {

	out = texture_sheet ( );

	if ( !layout.sheet_at || layout.sheet_at + layout.sheet_size > size || layout.sheet_size < 8 )
		return false;

	const uint8_t* base_at = data + layout.sheet_at;
	uint64_t length = layout.sheet_size;

	auto u32 = [ & ] ( uint64_t at ) -> uint32_t {

		return at + 4 <= length ? read_u32 ( base_at + at ) : 0;

	};

	auto f32 = [ & ] ( uint64_t at ) -> float {

		return __builtin_bit_cast ( float, u32 ( at ) );

	};

	uint64_t sequences_at = u32 ( 0 );
	uint32_t count = u32 ( 4 );

	for ( uint32_t s = 0; s < count && s < 256; s++ ) {

		uint64_t at = sequences_at + static_cast < uint64_t > ( s ) * 32;

		if ( at + 32 > length )
			break;

		sheet_sequence& sequence = out.sequences.emplace ( );
		uint64_t frames_at = at + 8 + u32 ( at + 8 );
		uint32_t frames = u32 ( at + 12 );

		sequence.id = u32 ( at );
		sequence.clamp = base_at [ at + 4 ] != 0;
		sequence.total = f32 ( at + 16 );

		for ( uint32_t f = 0; f < frames && f < 4096; f++ ) {

			uint64_t frame_at = frames_at + static_cast < uint64_t > ( f ) * 12;

			if ( frame_at + 12 > length )
				break;

			sheet_frame& frame = sequence.frames.emplace ( );
			uint64_t images_at = frame_at + 4 + u32 ( frame_at + 4 );

			frame.time = f32 ( frame_at );

			if ( u32 ( frame_at + 8 ) > 0 && images_at + 16 <= length )
				for ( int32_t k = 0; k < 4; k++ )
					frame.uv [ k ] = f32 ( images_at + static_cast < uint64_t > ( k ) * 4 );

		}

	}

	return !out.sequences.empty ( );

}

const assets::sheet_frame* assets::sheet_frame_at ( const texture_sheet& sheet, int32_t sequence, float time, bool fit, float fraction ) {

	if ( sheet.sequences.empty ( ) )
		return nullptr;

	const sheet_sequence& chosen = sheet.sequences [ static_cast < size_t > ( base::clamp ( sequence, 0, sheet.sequences.count ( ) - 1 ) ) ];

	if ( chosen.frames.empty ( ) )
		return nullptr;

	int32_t frames = chosen.frames.count ( );

	if ( fit )
		return &chosen.frames [ static_cast < size_t > ( base::clamp ( static_cast < int32_t > ( fraction * static_cast < float > ( frames ) ), 0, frames - 1 ) ) ];

	float total = chosen.total > 0.0f ? chosen.total : static_cast < float > ( frames );
	float local = chosen.clamp ? base::min ( time, total ) : time - total * static_cast < float > ( static_cast < int64_t > ( time / total ) );
	float spent = 0.0f;

	for ( int32_t f = 0; f < frames; f++ ) {

		float step = chosen.frames [ static_cast < size_t > ( f ) ].time > 0.0f ? chosen.frames [ static_cast < size_t > ( f ) ].time : total / static_cast < float > ( frames );

		spent += step;

		if ( local < spent )
			return &chosen.frames [ static_cast < size_t > ( f ) ];

	}

	return &chosen.frames [ static_cast < size_t > ( frames - 1 ) ];

}

bool assets::read_vtex_layout ( const uint8_t* data, uint64_t size, vtex_layout& out ) {

	out = vtex_layout ( );

	if ( !read_vtex_info ( data, size, out.info ) )
		return false;

	uint64_t offset = 0;
	uint64_t length = 0;

	if ( !find_resource_block ( data, size, "DATA", offset, length ) )
		return false;

	const uint8_t* header = data + offset;
	uint64_t extra_at = offset + 32 + read_u32 ( header + 32 );
	uint32_t extra_count = read_u32 ( header + 36 );

	out.flags = read_u16 ( header + 2 );
	out.depth = base::max ( static_cast < int32_t > ( read_u16 ( header + 24 ) ), 1 );
	out.faces = out.flags & vtex_flag_cube ? 6 : 1;
	out.image_file = out.info.format >= vtex_jpeg_rgba8888 && out.info.format <= vtex_png_dxt5;
	out.data_end = size;

	for ( uint32_t i = 0; i < extra_count && i < 16; i++ ) {

		uint64_t at = extra_at + static_cast < uint64_t > ( i ) * 12;

		if ( at + 12 > size )
			break;

		uint32_t type = read_u32 ( data + at );
		uint64_t payload = at + 4 + read_u32 ( data + at + 4 );

		if ( type == vtex_extra_sheet && payload + read_u32 ( data + at + 8 ) <= size ) {

			out.sheet_at = payload;
			out.sheet_size = read_u32 ( data + at + 8 );

		}

		if ( type == vtex_extra_fill && payload + 8 <= size ) {

			int32_t wide = static_cast < int32_t > ( read_u16 ( data + payload + 2 ) );
			int32_t tall = static_cast < int32_t > ( read_u16 ( data + payload + 4 ) );

			if ( wide > 0 && tall > 0 && wide <= out.info.width && tall <= out.info.height ) {

				out.crop_width = wide;
				out.crop_height = tall;

			}

		}

	}

	resource_info resource;

	if ( read_resource ( data, size, resource ) ) {

		for ( const resource_block& block : resource.blocks ) {

			kv3_document edit;

			if ( !( block.name [ 0 ] == 'R' && block.name [ 1 ] == 'E' && block.name [ 2 ] == 'D' ) || !parse_kv3 ( data + block.offset, block.size, edit ) )
				continue;

			for ( const base::text& item : edit.strings ) {

				out.ycocg = out.ycocg || base::contains_folded ( item.get ( ), L"YCoCg" );
				out.hemi_normal = out.hemi_normal || base::contains_folded ( item.get ( ), L"HemiOct" );

			}

		}

	}

	return true;

}

int32_t assets::vtex_level_width ( const vtex_layout& layout, int32_t mip ) {

	return base::max ( layout.info.width >> mip, 1 );

}

int32_t assets::vtex_level_height ( const vtex_layout& layout, int32_t mip ) {

	return base::max ( layout.info.height >> mip, 1 );

}

int32_t assets::vtex_level_depth ( const vtex_layout& layout, int32_t mip ) {

	return layout.flags & vtex_flag_volume ? base::max ( layout.depth >> mip, 1 ) : layout.depth;

}

uint64_t assets::vtex_mip_total ( const vtex_layout& layout, int32_t mip ) {

	return texture_level_bytes ( layout.info.format, vtex_level_width ( layout, mip ), vtex_level_height ( layout, mip ) ) * static_cast < uint64_t > ( vtex_level_depth ( layout, mip ) ) * static_cast < uint64_t > ( layout.faces );

}

bool assets::vtex_mip_bytes_at ( const uint8_t* data, uint64_t size, const vtex_layout& layout, int32_t mip, base::list < uint8_t >& out, base::text& problem ) {

	out.clear ( );

	if ( mip < 0 || mip >= layout.info.mips ) {

		problem.set ( L"That mip level does not exist." );

		return false;

	}

	if ( layout.image_file ) {

		if ( layout.info.data_at >= size ) {

			problem.set ( L"The texture has no image data." );

			return false;

		}

		for ( uint64_t i = layout.info.data_at; i < size; i++ )
			out.push ( data [ i ] );

		return true;

	}

	uint64_t wanted = vtex_mip_total ( layout, mip );

	if ( !wanted ) {

		problem.set ( base::writer ( ).add ( L"Texture format " ).number ( layout.info.format ).add ( L" is not supported yet." ).text ( ) );

		return false;

	}

	if ( layout.info.compressed && layout.info.packed_sizes.count ( ) == layout.info.mips ) {

		uint64_t at = layout.info.data_at;
		uint64_t packed = layout.info.packed_sizes [ static_cast < size_t > ( mip ) ];

		for ( int32_t k = mip + 1; k < layout.info.packed_sizes.count ( ); k++ )
			at += layout.info.packed_sizes [ static_cast < size_t > ( k ) ];

		if ( at + packed > size ) {

			problem.set ( L"The texture data is shorter than its header says." );

			return false;

		}

		if ( packed == wanted ) {

			out.resize_raw ( static_cast < size_t > ( wanted ) );

			for ( uint64_t i = 0; i < wanted; i++ )
				out [ static_cast < size_t > ( i ) ] = data [ at + i ];

			return true;

		}

		out.resize_raw ( static_cast < size_t > ( wanted ) );

		if ( lz4_block ( data + at, packed, out.data ( ), wanted ) )
			return true;

		out.clear ( );
		problem.set ( L"The texture's compressed mip level did not unpack." );

		return false;

	}

	uint64_t at = layout.info.data_at;

	for ( int32_t k = layout.info.mips - 1; k > mip; k-- )
		at += vtex_mip_total ( layout, k );

	if ( at + wanted > size ) {

		problem.set ( L"The texture data is shorter than its header says." );

		return false;

	}

	out.resize_raw ( static_cast < size_t > ( wanted ) );

	for ( uint64_t i = 0; i < wanted; i++ )
		out [ static_cast < size_t > ( i ) ] = data [ at + i ];

	return true;

}

float assets::half_bits_to_float ( uint32_t bits ) {

	uint32_t sign = ( bits >> 15 ) & 1;
	int32_t exponent = static_cast < int32_t > ( ( bits >> 10 ) & 31 );
	uint32_t mantissa = bits & 1023;
	float value = 0.0f;

	if ( exponent == 0 )
		value = static_cast < float > ( mantissa ) / 1024.0f / 16384.0f;
	else if ( exponent == 31 )
		value = 65504.0f;
	else {

		value = 1.0f + static_cast < float > ( mantissa ) / 1024.0f;

		for ( int32_t i = 15; i < exponent; i++ )
			value *= 2.0f;

		for ( int32_t i = exponent; i < 15; i++ )
			value *= 0.5f;

	}

	return sign ? -value : value;

}

bool assets::decode_texture_surface ( int32_t format, const uint8_t* data, uint64_t size, int32_t width, int32_t height, texture_image& out, base::text& problem ) {

	out = texture_image ( );
	out.width = width;
	out.height = height;

	if ( format == vtex_png_rgba8888 || format == vtex_png_dxt5 ) {

		loader::picture picture;

		if ( !loader::decode_png ( data, size, picture ) ) {

			problem.set ( L"The embedded PNG did not decode." );

			return false;

		}

		out.width = picture.width;
		out.height = picture.height;
		out.rgba.resize_raw ( static_cast < size_t > ( picture.width ) * picture.height * 4 );

		for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {

			out.rgba [ static_cast < size_t > ( i * 4 ) ] = picture.bgra [ static_cast < size_t > ( i * 4 + 2 ) ];
			out.rgba [ static_cast < size_t > ( i * 4 + 1 ) ] = picture.bgra [ static_cast < size_t > ( i * 4 + 1 ) ];
			out.rgba [ static_cast < size_t > ( i * 4 + 2 ) ] = picture.bgra [ static_cast < size_t > ( i * 4 ) ];
			out.rgba [ static_cast < size_t > ( i * 4 + 3 ) ] = picture.bgra [ static_cast < size_t > ( i * 4 + 3 ) ];

		}

		return true;

	}

	if ( format == vtex_jpeg_rgba8888 || format == vtex_jpeg_dxt5 ) {

		problem.set ( L"JPEG textures are not decoded yet." );

		return false;

	}

	if ( texture_level_bytes ( format, width, height ) > size || !texture_level_bytes ( format, width, height ) ) {

		problem.set ( base::writer ( ).add ( L"Texture format " ).add ( texture_format_name ( format ) ).add ( L" (" ).number ( format ).add ( L") is not supported or the data is short." ).text ( ) );

		return false;

	}

	int32_t block_bytes = 0;
	size_t pixels = static_cast < size_t > ( width ) * static_cast < size_t > ( height );

	if ( texture_block_bytes ( format, block_bytes ) ) {

		int32_t blocks_x = ( width + 3 ) / 4;
		int32_t blocks_y = ( height + 3 ) / 4;
		bool floats = format == vtex_bc6h;

		out.hdr = floats;

		if ( floats )
			out.rgbaf.resize_raw ( pixels * 4 );
		else
			out.rgba.resize_raw ( pixels * 4 );

		for ( int32_t by = 0; by < blocks_y; by++ ) {

			for ( int32_t bx = 0; bx < blocks_x; bx++ ) {

				const uint8_t* block = data + ( static_cast < size_t > ( by ) * blocks_x + bx ) * block_bytes;
				uint8_t rgba [ 64 ];
				float hdr [ 64 ];

				for ( int32_t i = 0; i < 64; i++ )
					rgba [ i ] = 255;

				if ( format == vtex_dxt1 )
					decode_bc1_block ( block, rgba, true );
				else if ( format == vtex_dxt5 ) {

					decode_bc1_block ( block + 8, rgba, false );
					decode_bc3_alpha ( block, rgba, 3 );

				} else if ( format == vtex_ati1n ) {

					uint8_t values [ 16 ];

					decode_bc4_block ( block, values, false );

					for ( int32_t i = 0; i < 16; i++ ) {

						rgba [ i * 4 ] = values [ i ];
						rgba [ i * 4 + 1 ] = values [ i ];
						rgba [ i * 4 + 2 ] = values [ i ];

					}

				} else if ( format == vtex_ati2n ) {

					uint8_t x [ 16 ];
					uint8_t y [ 16 ];

					decode_bc4_block ( block, x, false );
					decode_bc4_block ( block + 8, y, false );

					for ( int32_t i = 0; i < 16; i++ ) {

						float nx = static_cast < float > ( x [ i ] ) / 127.5f - 1.0f;
						float ny = static_cast < float > ( y [ i ] ) / 127.5f - 1.0f;
						float nz = 1.0f - nx * nx - ny * ny;

						rgba [ i * 4 ] = x [ i ];
						rgba [ i * 4 + 1 ] = y [ i ];
						rgba [ i * 4 + 2 ] = static_cast < uint8_t > ( base::clamp ( ( math::sqrt ( nz > 0.0f ? nz : 0.0f ) * 0.5f + 0.5f ) * 255.0f + 0.5f, 0.0f, 255.0f ) );

					}

				} else if ( format == vtex_bc7 )
					decode_bc7_block ( block, rgba );
				else if ( format == vtex_bc6h )
					decode_bc6h_block ( block, hdr, false );
				else if ( format == vtex_etc2 )
					decode_etc2_block ( block, rgba, false );
				else if ( format == vtex_etc2_eac ) {

					decode_etc2_block ( block + 8, rgba, false );
					decode_eac_block ( block, rgba, 3, false );

				} else if ( format == vtex_r11_eac ) {

					decode_eac_block ( block, rgba, 0, true );

					for ( int32_t i = 0; i < 16; i++ ) {

						rgba [ i * 4 + 1 ] = rgba [ i * 4 ];
						rgba [ i * 4 + 2 ] = rgba [ i * 4 ];

					}

				} else if ( format == vtex_rg11_eac ) {

					decode_eac_block ( block, rgba, 0, true );
					decode_eac_block ( block + 8, rgba, 1, true );

					for ( int32_t i = 0; i < 16; i++ )
						rgba [ i * 4 + 2 ] = 0;

				}

				for ( int32_t py = 0; py < 4; py++ ) {

					int32_t y = by * 4 + py;

					if ( y >= height )
						break;

					for ( int32_t px = 0; px < 4; px++ ) {

						int32_t x = bx * 4 + px;

						if ( x >= width )
							break;

						size_t to = ( static_cast < size_t > ( y ) * width + x ) * 4;
						int32_t from = ( py * 4 + px ) * 4;

						for ( int32_t k = 0; k < 4; k++ ) {

							if ( floats )
								out.rgbaf [ to + k ] = hdr [ from + k ];
							else
								out.rgba [ to + k ] = rgba [ from + k ];

						}

					}

				}

			}

		}

		return true;

	}

	bool floats = format == vtex_r16 || format == vtex_rg1616 || format == vtex_rgba16161616 || format == vtex_r16f || format == vtex_rg1616f || format == vtex_rgba16161616f || format == vtex_r32f || format == vtex_rg3232f || format == vtex_rgb323232f || format == vtex_rgba32323232f;

	out.hdr = floats;

	if ( floats )
		out.rgbaf.resize_raw ( pixels * 4 );
	else
		out.rgba.resize_raw ( pixels * 4 );

	int32_t stride = texture_pixel_bytes ( format );

	for ( size_t i = 0; i < pixels; i++ ) {

		const uint8_t* p = data + i * static_cast < size_t > ( stride );

		if ( !floats ) {

			uint8_t* q = out.rgba.data ( ) + i * 4;

			if ( format == vtex_rgba8888 ) {

				q [ 0 ] = p [ 0 ];
				q [ 1 ] = p [ 1 ];
				q [ 2 ] = p [ 2 ];
				q [ 3 ] = p [ 3 ];

			} else if ( format == vtex_bgra8888 ) {

				q [ 0 ] = p [ 2 ];
				q [ 1 ] = p [ 1 ];
				q [ 2 ] = p [ 0 ];
				q [ 3 ] = p [ 3 ];

			} else if ( format == vtex_i8 || format == vtex_r8 ) {

				q [ 0 ] = p [ 0 ];
				q [ 1 ] = p [ 0 ];
				q [ 2 ] = p [ 0 ];
				q [ 3 ] = 255;

			} else {

				q [ 0 ] = p [ 0 ];
				q [ 1 ] = p [ 0 ];
				q [ 2 ] = p [ 0 ];
				q [ 3 ] = p [ 1 ];

			}

			continue;

		}

		float* q = out.rgbaf.data ( ) + i * 4;
		int32_t channels = 0;

		q [ 0 ] = 0.0f;
		q [ 1 ] = 0.0f;
		q [ 2 ] = 0.0f;
		q [ 3 ] = 1.0f;

		if ( format == vtex_r16 || format == vtex_rg1616 || format == vtex_rgba16161616 ) {

			channels = format == vtex_r16 ? 1 : ( format == vtex_rg1616 ? 2 : 4 );

			for ( int32_t k = 0; k < channels; k++ )
				q [ k ] = static_cast < float > ( read_u16 ( p + k * 2 ) ) / 65535.0f;

		} else if ( format == vtex_r16f || format == vtex_rg1616f || format == vtex_rgba16161616f ) {

			channels = format == vtex_r16f ? 1 : ( format == vtex_rg1616f ? 2 : 4 );

			for ( int32_t k = 0; k < channels; k++ )
				q [ k ] = half_bits_to_float ( read_u16 ( p + k * 2 ) );

		} else {

			channels = format == vtex_r32f ? 1 : ( format == vtex_rg3232f ? 2 : ( format == vtex_rgb323232f ? 3 : 4 ) );

			for ( int32_t k = 0; k < channels; k++ ) {

				uint32_t bits = read_u32 ( p + k * 4 );
				float value = 0.0f;

				for ( int32_t b = 0; b < 4; b++ )
					reinterpret_cast < uint8_t* > ( &value ) [ b ] = static_cast < uint8_t > ( bits >> ( b * 8 ) );

				q [ k ] = value;

			}

		}

		if ( channels == 1 ) {

			q [ 1 ] = q [ 0 ];
			q [ 2 ] = q [ 0 ];

		}

	}

	return true;

}

bool assets::decode_vtex_image ( const uint8_t* data, uint64_t size, const vtex_layout& layout, int32_t mip, int32_t surface, texture_image& out, base::text& problem ) {

	base::list < uint8_t > level;

	if ( !vtex_mip_bytes_at ( data, size, layout, mip, level, problem ) )
		return false;

	if ( layout.image_file ) {

		if ( !decode_texture_surface ( layout.info.format, level.data ( ), static_cast < uint64_t > ( level.count ( ) ), 0, 0, out, problem ) )
			return false;

		apply_texture_hints ( layout, out );

		return true;

	}

	int32_t width = vtex_level_width ( layout, mip );
	int32_t height = vtex_level_height ( layout, mip );
	int32_t surfaces = vtex_level_depth ( layout, mip ) * layout.faces;
	uint64_t one = texture_level_bytes ( layout.info.format, width, height );

	surface = base::clamp ( surface, 0, surfaces - 1 );

	if ( !decode_texture_surface ( layout.info.format, level.data ( ) + one * static_cast < uint64_t > ( surface ), one, width, height, out, problem ) )
		return false;

	apply_texture_hints ( layout, out );

	return true;

}

void assets::apply_texture_hints ( const vtex_layout& layout, texture_image& image ) {

	if ( image.hdr )
		return;

	size_t pixels = static_cast < size_t > ( image.width ) * static_cast < size_t > ( image.height );

	if ( layout.ycocg && ( layout.info.format == vtex_dxt5 || layout.info.format == vtex_png_dxt5 ) ) {

		for ( size_t i = 0; i < pixels; i++ ) {

			uint8_t* p = image.rgba.data ( ) + i * 4;
			int32_t scale = ( p [ 2 ] >> 3 ) + 1;
			int32_t co = ( static_cast < int32_t > ( p [ 0 ] ) - 128 ) / scale;
			int32_t cg = ( static_cast < int32_t > ( p [ 1 ] ) - 128 ) / scale;
			int32_t y = p [ 3 ];

			p [ 0 ] = static_cast < uint8_t > ( base::clamp ( y + co - cg, 0, 255 ) );
			p [ 1 ] = static_cast < uint8_t > ( base::clamp ( y + cg, 0, 255 ) );
			p [ 2 ] = static_cast < uint8_t > ( base::clamp ( y - co - cg, 0, 255 ) );
			p [ 3 ] = 255;

		}

	}

	if ( layout.hemi_normal ) {

		for ( size_t i = 0; i < pixels; i++ ) {

			uint8_t* p = image.rgba.data ( ) + i * 4;
			float u = static_cast < float > ( p [ 0 ] ) / 127.5f - 1.0f;
			float v = static_cast < float > ( p [ 1 ] ) / 127.5f - 1.0f;
			float x = ( u + v ) * 0.5f;
			float y = ( u - v ) * 0.5f;
			float z = 1.0f - math::abs ( x ) - math::abs ( y );
			float length = math::sqrt ( x * x + y * y + z * z );

			if ( length > 0.0f ) {

				x /= length;
				y /= length;
				z /= length;

			}

			p [ 0 ] = static_cast < uint8_t > ( base::clamp ( ( x * 0.5f + 0.5f ) * 255.0f + 0.5f, 0.0f, 255.0f ) );
			p [ 1 ] = static_cast < uint8_t > ( base::clamp ( ( y * 0.5f + 0.5f ) * 255.0f + 0.5f, 0.0f, 255.0f ) );
			p [ 2 ] = static_cast < uint8_t > ( base::clamp ( ( z * 0.5f + 0.5f ) * 255.0f + 0.5f, 0.0f, 255.0f ) );

		}

	}

}

void assets::texture_display ( const texture_image& image, uint32_t channels, float exposure, base::list < uint8_t >& bgra ) {

	size_t pixels = static_cast < size_t > ( image.width ) * static_cast < size_t > ( image.height );
	float gain = math::exp ( exposure * 0.6931472f );
	int32_t picked = ( channels & channel_red ? 1 : 0 ) + ( channels & channel_green ? 1 : 0 ) + ( channels & channel_blue ? 1 : 0 ) + ( channels & channel_alpha ? 1 : 0 );
	int32_t only = channels == channel_red ? 0 : ( channels == channel_green ? 1 : ( channels == channel_blue ? 2 : ( channels == channel_alpha ? 3 : -1 ) ) );

	bgra.resize_raw ( pixels * 4 );

	for ( size_t i = 0; i < pixels; i++ ) {

		uint8_t value [ 4 ];

		if ( image.hdr ) {

			for ( int32_t k = 0; k < 4; k++ ) {

				float v = image.rgbaf [ i * 4 + k ] * ( k < 3 ? gain : 1.0f );

				v = base::clamp ( v, 0.0f, 1.0f );

				if ( k < 3 )
					v = math::sqrt ( v );

				value [ k ] = static_cast < uint8_t > ( v * 255.0f + 0.5f );

			}

		} else {

			for ( int32_t k = 0; k < 4; k++ )
				value [ k ] = image.rgba [ i * 4 + k ];

		}

		uint8_t* out = bgra.data ( ) + i * 4;

		if ( only >= 0 && picked == 1 ) {

			out [ 0 ] = value [ only ];
			out [ 1 ] = value [ only ];
			out [ 2 ] = value [ only ];
			out [ 3 ] = 255;

			continue;

		}

		out [ 0 ] = channels & channel_blue ? value [ 2 ] : 0;
		out [ 1 ] = channels & channel_green ? value [ 1 ] : 0;
		out [ 2 ] = channels & channel_red ? value [ 0 ] : 0;
		out [ 3 ] = channels & channel_alpha ? value [ 3 ] : 255;

	}

}