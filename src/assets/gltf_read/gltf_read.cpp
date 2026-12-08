#include "assets/gltf_read/gltf_read.h"
#include "assets/gltf/gltf.h"
#include "base/strings/strings.h"

const json::value* assets::json_array ( const json::value* object, const char* key ) {

	const json::value* found = object ? object->get ( key ) : nullptr;

	return found && found->kind == json::type::ARRAY ? found : nullptr;

}

int32_t assets::json_int ( const json::value* object, const char* key, int32_t fallback ) {

	const json::value* found = object ? object->get ( key ) : nullptr;

	return found && found->kind == json::type::NUMBER ? static_cast < int32_t > ( found->number ) : fallback;

}

int32_t assets::gltf_type_width ( const char* type ) {

	const char* names [ 5 ] = { "SCALAR", "VEC2", "VEC3", "VEC4", "MAT4" };
	const int32_t widths [ 5 ] = { 1, 2, 3, 4, 16 };

	for ( int32_t i = 0; i < 5; i++ ) {

		const char* a = type;
		const char* b = names [ i ];

		while ( *a && *a == *b ) {

			a++;
			b++;

		}

		if ( !*a && !*b )
			return widths [ i ];

	}

	return 0;

}

bool assets::read_accessor ( const gltf_source& source, int32_t accessor, base::list < float >& out, int32_t& width ) {

	out.clear ( );
	width = 0;

	const json::value* accessors = json_array ( source.root, "accessors" );
	const json::value* views = json_array ( source.root, "bufferViews" );

	if ( !accessors || !views || accessor < 0 || accessor >= accessors->items.count ( ) )
		return false;

	const json::value& item = accessors->items [ static_cast < size_t > ( accessor ) ];
	const json::value* type = item.get ( "type" );
	const json::value* normalized = item.get ( "normalized" );
	int32_t view_index = json_int ( &item, "bufferView", -1 );
	int32_t component = json_int ( &item, "componentType", 5126 );
	int32_t count = json_int ( &item, "count", 0 );
	uint64_t offset = static_cast < uint64_t > ( json_int ( &item, "byteOffset", 0 ) );

	width = gltf_type_width ( type ? type->string ( ) : "" );

	if ( width <= 0 || view_index < 0 || view_index >= views->items.count ( ) || count < 0 )
		return false;

	const json::value& view = views->items [ static_cast < size_t > ( view_index ) ];
	uint64_t start = static_cast < uint64_t > ( json_int ( &view, "byteOffset", 0 ) ) + offset;
	int32_t size = component == 5126 || component == 5125 ? 4 : component == 5123 || component == 5122 ? 2 : 1;
	uint64_t stride = static_cast < uint64_t > ( json_int ( &view, "byteStride", width * size ) );
	bool scale = normalized && normalized->kind == json::type::BOOLEAN && normalized->flag;

	if ( count > 0 && start + stride * static_cast < uint64_t > ( count - 1 ) + static_cast < uint64_t > ( width * size ) > source.bin_size )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		for ( int32_t k = 0; k < width; k++ ) {

			const uint8_t* at = source.bin + start + stride * static_cast < uint64_t > ( i ) + static_cast < uint64_t > ( k * size );
			float value = 0.0f;

			if ( component == 5126 ) {

				uint32_t bits = static_cast < uint32_t > ( at [ 0 ] ) | static_cast < uint32_t > ( at [ 1 ] ) << 8 | static_cast < uint32_t > ( at [ 2 ] ) << 16 | static_cast < uint32_t > ( at [ 3 ] ) << 24;

				value = __builtin_bit_cast ( float, bits );

			} else if ( component == 5125 )
				value = static_cast < float > ( static_cast < uint32_t > ( at [ 0 ] ) | static_cast < uint32_t > ( at [ 1 ] ) << 8 | static_cast < uint32_t > ( at [ 2 ] ) << 16 | static_cast < uint32_t > ( at [ 3 ] ) << 24 );
			else if ( component == 5123 )
				value = static_cast < float > ( at [ 0 ] | at [ 1 ] << 8 ) / ( scale ? 65535.0f : 1.0f );
			else if ( component == 5121 )
				value = static_cast < float > ( at [ 0 ] ) / ( scale ? 255.0f : 1.0f );
			else if ( component == 5122 )
				value = scale ? base::max ( static_cast < float > ( static_cast < int16_t > ( at [ 0 ] | at [ 1 ] << 8 ) ) / 32767.0f, -1.0f ) : static_cast < float > ( static_cast < int16_t > ( at [ 0 ] | at [ 1 ] << 8 ) );
			else if ( component == 5120 )
				value = scale ? base::max ( static_cast < float > ( static_cast < int8_t > ( at [ 0 ] ) ) / 127.0f, -1.0f ) : static_cast < float > ( static_cast < int8_t > ( at [ 0 ] ) );
			else
				return false;

			out.push ( value );

		}

	return true;

}

bool assets::read_glb ( const uint8_t* data, uint64_t size, gltf_scene& out, base::text& problem ) {

	out = gltf_scene ( );

	auto u32 = [ & ] ( uint64_t at ) {

		return static_cast < uint32_t > ( data [ at ] ) | static_cast < uint32_t > ( data [ at + 1 ] ) << 8 | static_cast < uint32_t > ( data [ at + 2 ] ) << 16 | static_cast < uint32_t > ( data [ at + 3 ] ) << 24;

	};

	if ( size < 28 || u32 ( 0 ) != glb_magic || u32 ( 4 ) != 2 || u32 ( 8 ) > size ) {

		problem.set ( L"not a glTF 2.0 binary" );

		return false;

	}

	uint32_t json_length = u32 ( 12 );

	if ( u32 ( 16 ) != glb_json || 20ull + json_length + 8 > size ) {

		problem.set ( L"the JSON chunk is missing" );

		return false;

	}

	uint64_t bin_at = 20ull + json_length;
	uint32_t bin_length = u32 ( bin_at );

	if ( u32 ( bin_at + 4 ) != glb_binary || bin_at + 8 + bin_length > size ) {

		problem.set ( L"the binary chunk is missing" );

		return false;

	}

	json::value root;

	if ( !json::parse ( reinterpret_cast < const char* > ( data + 20 ), json_length, root ) ) {

		problem.set ( L"the JSON does not parse" );

		return false;

	}

	gltf_source source;

	source.root = &root;
	source.bin = data + bin_at + 8;
	source.bin_size = bin_length;

	const json::value* meshes = json_array ( &root, "meshes" );
	const json::value* nodes = json_array ( &root, "nodes" );
	const json::value* skins = json_array ( &root, "skins" );
	const json::value* animations = json_array ( &root, "animations" );
	base::list < int32_t > loaded_positions;
	base::list < int32_t > loaded_bases;

	out.animations = animations ? animations->items.count ( ) : 0;

	for ( int32_t m = 0; meshes && m < meshes->items.count ( ); m++ ) {

		const json::value* primitives = json_array ( &meshes->items [ static_cast < size_t > ( m ) ], "primitives" );

		for ( int32_t p = 0; primitives && p < primitives->items.count ( ); p++ ) {

			const json::value& primitive = primitives->items [ static_cast < size_t > ( p ) ];
			const json::value* attributes = primitive.get ( "attributes" );
			int32_t position = json_int ( attributes, "POSITION", -1 );
			int32_t base_vertex = -1;

			for ( int32_t k = 0; k < loaded_positions.count ( ); k++ )
				if ( loaded_positions [ static_cast < size_t > ( k ) ] == position )
					base_vertex = loaded_bases [ static_cast < size_t > ( k ) ];

			if ( base_vertex < 0 ) {

				base::list < float > values;
				int32_t width = 0;

				base_vertex = out.positions.count ( ) / 3;

				if ( !read_accessor ( source, position, values, width ) || width != 3 ) {

					problem.set ( L"a primitive has no readable positions" );

					return false;

				}

				int32_t count = values.count ( ) / 3;

				for ( float value : values )
					out.positions.push ( value );

				auto append = [ & ] ( const char* key, int32_t expected, base::list < float >& target ) {

					base::list < float > read;
					int32_t got = 0;

					if ( read_accessor ( source, json_int ( attributes, key, -1 ), read, got ) && got == expected && read.count ( ) == count * expected ) {

						for ( float value : read )
							target.push ( value );

					} else
						for ( int32_t i = 0; i < count * expected; i++ )
							target.push ( 0.0f );

				};

				append ( "NORMAL", 3, out.normals );
				append ( "TEXCOORD_0", 2, out.uvs );
				append ( "WEIGHTS_0", 4, out.weights );

				base::list < float > joint_values;
				int32_t joint_width = 0;

				if ( read_accessor ( source, json_int ( attributes, "JOINTS_0", -1 ), joint_values, joint_width ) && joint_width == 4 && joint_values.count ( ) == count * 4 ) {

					for ( float value : joint_values )
						out.joints.push ( static_cast < uint16_t > ( value ) );

				} else
					for ( int32_t i = 0; i < count * 4; i++ )
						out.joints.push ( 0 );

				loaded_positions.push ( position );
				loaded_bases.push ( base_vertex );

			}

			base::list < float > index_values;
			int32_t index_width = 0;

			if ( !read_accessor ( source, json_int ( &primitive, "indices", -1 ), index_values, index_width ) || index_width != 1 ) {

				problem.set ( L"a primitive has no readable indices" );

				return false;

			}

			for ( float value : index_values )
				out.indices.push ( static_cast < uint32_t > ( value ) + static_cast < uint32_t > ( base_vertex ) );

			out.primitives++;

		}

	}

	for ( int32_t n = 0; nodes && n < nodes->items.count ( ); n++ ) {

		const json::value* name = nodes->items [ static_cast < size_t > ( n ) ].get ( "name" );
		wchar_t wide [ 256 ] = { };

		json::to_wide ( name ? name->string ( ) : "", wide, 256 );
		out.node_names.push ( base::text ( wide ) );
		out.node_parents.push ( -1 );

	}

	for ( int32_t n = 0; nodes && n < nodes->items.count ( ); n++ ) {

		const json::value* children = json_array ( &nodes->items [ static_cast < size_t > ( n ) ], "children" );

		for ( int32_t c = 0; children && c < children->items.count ( ); c++ ) {

			int32_t child = static_cast < int32_t > ( children->items [ static_cast < size_t > ( c ) ].number );

			if ( child >= 0 && child < out.node_parents.count ( ) )
				out.node_parents [ static_cast < size_t > ( child ) ] = n;

		}

	}

	const json::value* joints = skins && !skins->items.empty ( ) ? json_array ( &skins->items [ 0 ], "joints" ) : nullptr;

	for ( int32_t j = 0; joints && j < joints->items.count ( ); j++ )
		out.skin_joints.push ( static_cast < int32_t > ( joints->items [ static_cast < size_t > ( j ) ].number ) );

	return out.positions.count ( ) > 0;

}