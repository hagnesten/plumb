#include "assets/obj_io/obj_io.h"
#include "base/scan/scan.h"
#include "base/math/math.h"

void assets::write_real ( base::writer& out, float value ) {

	float size = math::abs ( value );
	int32_t whole = 1;

	if ( !( size < 1e9f ) ) {

		double mantissa = size < 3.0e38f ? static_cast < double > ( size ) : 3.0e38;
		int32_t exponent = 0;

		while ( mantissa >= 10.0 ) {

			mantissa /= 10.0;
			exponent++;

		}

		out.fixed ( value < 0.0f ? -mantissa : mantissa, 8 ).add ( L"e" ).number ( exponent );

		return;

	}

	for ( float limit = 10.0f; size >= limit && whole < 12; limit *= 10.0f )
		whole++;

	int32_t decimals = 9 - whole;

	out.fixed ( value, decimals < 2 ? 2 : decimals );

}

void assets::narrow_text ( const wchar_t* text, base::list < char >& out ) {

	for ( const wchar_t* at = text; at && *at; at++ )
		out.push ( *at < 128 ? static_cast < char > ( *at ) : *at == 0x2212 ? '-' : '_' );

}

void assets::write_obj ( const model_mesh& mesh, const wchar_t* name, base::list < char >& out ) {

	base::writer line;

	auto emit = [ & ] ( ) {

		narrow_text ( line.text ( ), out );
		line.clear ( );

	};

	auto triple = [ & ] ( const wchar_t* tag, const float* value ) {

		line.add ( tag );

		for ( int32_t k = 0; k < 3; k++ ) {

			line.add ( L" " );
			write_real ( line, value [ k ] );

		}

		line.add ( L"\n" );
		emit ( );

	};

	line.add ( L"o " ).add ( name && *name ? name : L"model" ).add ( L"\n" );
	emit ( );

	for ( const model_vertex& vertex : mesh.vertices ) {

		triple ( L"v", vertex.position );
		triple ( L"vn", vertex.normal );
		line.add ( L"vt " );
		write_real ( line, vertex.uv [ 0 ] );
		line.add ( L" " );
		write_real ( line, 1.0f - vertex.uv [ 1 ] );
		line.add ( L"\n" );
		emit ( );

	}

	for ( int32_t p = 0; p < mesh.parts.count ( ); p++ ) {

		const model_part& part = mesh.parts [ static_cast < size_t > ( p ) ];

		if ( !( part.lod_mask & 1 ) || !part.index_count )
			continue;

		line.add ( L"g part" ).number ( p ).add ( L"\nusemtl " ).add ( part.material.get ( ) && *part.material.get ( ) ? part.material.get ( ) : L"default" ).add ( L"\n" );
		emit ( );

		for ( uint32_t k = 0; k + 2 < part.index_count; k += 3 ) {

			line.add ( L"f" );

			for ( uint32_t c = 0; c < 3; c++ ) {

				int64_t index = static_cast < int64_t > ( mesh.indices [ static_cast < size_t > ( part.first_index + k + c ) ] ) + 1;

				line.add ( L" " ).number ( index ).add ( L"/" ).number ( index ).add ( L"/" ).number ( index );

			}

			line.add ( L"\n" );
			emit ( );

		}

	}

}

bool assets::read_obj ( const uint8_t* data, uint64_t size, obj_scene& out ) {

	out = obj_scene ( );

	base::scanner text;

	text.at = reinterpret_cast < const char* > ( data );
	text.end = text.at + size;

	while ( !base::scan_done ( text ) ) {

		base::scan_spaces ( text );

		bool position = base::scan_word ( text, "v" );
		bool normal = !position && base::scan_word ( text, "vn" );

		if ( position || normal ) {

			float value [ 3 ] = { };
			bool ok = base::scan_float ( text, value [ 0 ] ) && base::scan_float ( text, value [ 1 ] ) && base::scan_float ( text, value [ 2 ] );

			if ( !ok )
				out.bad_lines++;

			for ( float component : value )
				( normal ? out.normals : out.positions ).push ( component );

		}
		else if ( base::scan_word ( text, "vt" ) ) {

			float value [ 2 ] = { };

			if ( !base::scan_float ( text, value [ 0 ] ) )
				out.bad_lines++;

			base::scan_float ( text, value [ 1 ] );
			out.uvs.push ( value [ 0 ] );
			out.uvs.push ( 1.0f - value [ 1 ] );

		}
		else if ( base::scan_word ( text, "f" ) ) {

			int32_t corners [ 3 ] [ 64 ] = { };
			int32_t count = 0;
			int32_t limits [ 3 ] = { out.positions.count ( ) / 3, out.uvs.count ( ) / 2, out.normals.count ( ) / 3 };

			while ( count < 64 ) {

				int32_t value [ 3 ] = { 0, 0, 0 };

				if ( !base::scan_int ( text, value [ 0 ] ) )
					break;

				for ( int32_t slot = 1; slot < 3 && text.at < text.end && *text.at == '/'; slot++ ) {

					text.at++;

					if ( text.at < text.end && *text.at != '/' )
						base::scan_int ( text, value [ slot ] );

				}

				for ( int32_t slot = 0; slot < 3; slot++ )
					corners [ slot ] [ count ] = value [ slot ] < 0 ? limits [ slot ] + value [ slot ] : value [ slot ] - 1;

				count++;

			}

			if ( count < 3 )
				out.bad_lines++;

			for ( int32_t k = 1; k + 1 < count; k++ ) {

				const int32_t order [ 3 ] = { 0, k, k + 1 };

				for ( int32_t c : order ) {

					out.triangles.push ( corners [ 0 ] [ c ] );
					out.triangle_uvs.push ( corners [ 1 ] [ c ] );
					out.triangle_normals.push ( corners [ 2 ] [ c ] );

				}

			}

		}
		else if ( base::scan_word ( text, "g" ) || base::scan_word ( text, "o" ) ) {

			char name [ 256 ] = { };
			base::writer wide;

			base::scan_token ( text, name, 256 );

			for ( const char* at = name; *at; at++ )
				wide.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( *at ) ) );

			out.groups.push ( base::text ( wide.text ( ) ) );

		}

		base::scan_line_end ( text );

	}

	int32_t positions = out.positions.count ( ) / 3;

	for ( int32_t index : out.triangles )
		if ( index < 0 || index >= positions )
			return false;

	return positions > 0;

}