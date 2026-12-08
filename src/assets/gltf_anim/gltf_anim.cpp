#include "assets/gltf_anim/gltf_anim.h"
#include "assets/gltf/gltf.h"
#include "assets/keys/keys.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

void assets::rotation_matrix_quaternion ( const float* matrix, float* out ) {

	float m [ 3 ] [ 3 ] = { };

	for ( int32_t c = 0; c < 3; c++ ) {

		float length = math::sqrt ( matrix [ c * 4 ] * matrix [ c * 4 ] + matrix [ c * 4 + 1 ] * matrix [ c * 4 + 1 ] + matrix [ c * 4 + 2 ] * matrix [ c * 4 + 2 ] );

		for ( int32_t r = 0; r < 3; r++ )
			m [ r ] [ c ] = length > 1e-12f ? matrix [ c * 4 + r ] / length : ( r == c ? 1.0f : 0.0f );

	}

	float trace = m [ 0 ] [ 0 ] + m [ 1 ] [ 1 ] + m [ 2 ] [ 2 ];

	if ( trace > 0.0f ) {

		float s = math::sqrt ( trace + 1.0f ) * 2.0f;

		out [ 3 ] = 0.25f * s;
		out [ 0 ] = ( m [ 2 ] [ 1 ] - m [ 1 ] [ 2 ] ) / s;
		out [ 1 ] = ( m [ 0 ] [ 2 ] - m [ 2 ] [ 0 ] ) / s;
		out [ 2 ] = ( m [ 1 ] [ 0 ] - m [ 0 ] [ 1 ] ) / s;

	} else if ( m [ 0 ] [ 0 ] > m [ 1 ] [ 1 ] && m [ 0 ] [ 0 ] > m [ 2 ] [ 2 ] ) {

		float s = math::sqrt ( 1.0f + m [ 0 ] [ 0 ] - m [ 1 ] [ 1 ] - m [ 2 ] [ 2 ] ) * 2.0f;

		out [ 3 ] = ( m [ 2 ] [ 1 ] - m [ 1 ] [ 2 ] ) / s;
		out [ 0 ] = 0.25f * s;
		out [ 1 ] = ( m [ 0 ] [ 1 ] + m [ 1 ] [ 0 ] ) / s;
		out [ 2 ] = ( m [ 0 ] [ 2 ] + m [ 2 ] [ 0 ] ) / s;

	} else if ( m [ 1 ] [ 1 ] > m [ 2 ] [ 2 ] ) {

		float s = math::sqrt ( 1.0f + m [ 1 ] [ 1 ] - m [ 0 ] [ 0 ] - m [ 2 ] [ 2 ] ) * 2.0f;

		out [ 3 ] = ( m [ 0 ] [ 2 ] - m [ 2 ] [ 0 ] ) / s;
		out [ 0 ] = ( m [ 0 ] [ 1 ] + m [ 1 ] [ 0 ] ) / s;
		out [ 1 ] = 0.25f * s;
		out [ 2 ] = ( m [ 1 ] [ 2 ] + m [ 2 ] [ 1 ] ) / s;

	} else {

		float s = math::sqrt ( 1.0f + m [ 2 ] [ 2 ] - m [ 0 ] [ 0 ] - m [ 1 ] [ 1 ] ) * 2.0f;

		out [ 3 ] = ( m [ 1 ] [ 0 ] - m [ 0 ] [ 1 ] ) / s;
		out [ 0 ] = ( m [ 0 ] [ 2 ] + m [ 2 ] [ 0 ] ) / s;
		out [ 1 ] = ( m [ 1 ] [ 2 ] + m [ 2 ] [ 1 ] ) / s;
		out [ 2 ] = 0.25f * s;

	}

}

void assets::sample_gltf_channel ( const gltf_channel& channel, float time, float* out ) {

	int32_t keys = channel.times.count ( );
	int32_t width = channel.width;
	int32_t stride = channel.mode == gltf_mode_cubic ? 3 : 1;
	int32_t middle = channel.mode == gltf_mode_cubic ? 1 : 0;

	if ( keys <= 0 || width <= 0 || channel.values.count ( ) < keys * stride * width )
		return;

	auto value = [ & ] ( int32_t key, int32_t part ) {

		return channel.values.data ( ) + static_cast < size_t > ( ( key * stride + part ) * width );

	};

	auto copy = [ & ] ( const float* from ) {

		for ( int32_t k = 0; k < width; k++ )
			out [ k ] = from [ k ];

	};

	if ( keys == 1 || time <= channel.times [ 0 ] ) {

		copy ( value ( 0, middle ) );

		return;

	}

	if ( time >= channel.times [ static_cast < size_t > ( keys - 1 ) ] ) {

		copy ( value ( keys - 1, middle ) );

		return;

	}

	int32_t low = 0;
	int32_t high = keys - 1;

	while ( high - low > 1 ) {

		int32_t mid = ( low + high ) / 2;

		if ( channel.times [ static_cast < size_t > ( mid ) ] <= time )
			low = mid;
		else
			high = mid;

	}

	float t0 = channel.times [ static_cast < size_t > ( low ) ];
	float span = channel.times [ static_cast < size_t > ( high ) ] - t0;
	float u = span > 0.0f ? ( time - t0 ) / span : 0.0f;

	if ( channel.mode == gltf_mode_step ) {

		copy ( value ( low, middle ) );

		return;

	}

	if ( channel.mode == gltf_mode_cubic ) {

		float u2 = u * u;
		float u3 = u2 * u;
		const float* p0 = value ( low, 1 );
		const float* m0 = value ( low, 2 );
		const float* p1 = value ( high, 1 );
		const float* m1 = value ( high, 0 );

		for ( int32_t k = 0; k < width; k++ )
			out [ k ] = ( 2.0f * u3 - 3.0f * u2 + 1.0f ) * p0 [ k ] + ( u3 - 2.0f * u2 + u ) * span * m0 [ k ] + ( -2.0f * u3 + 3.0f * u2 ) * p1 [ k ] + ( u3 - u2 ) * span * m1 [ k ];

	} else if ( width == 4 ) {

		slerp ( value ( low, 0 ), value ( high, 0 ), u, out );

		return;

	} else
		for ( int32_t k = 0; k < width; k++ )
			out [ k ] = value ( low, 0 ) [ k ] + ( value ( high, 0 ) [ k ] - value ( low, 0 ) [ k ] ) * u;

	if ( width == 4 ) {

		float length = math::sqrt ( out [ 0 ] * out [ 0 ] + out [ 1 ] * out [ 1 ] + out [ 2 ] * out [ 2 ] + out [ 3 ] * out [ 3 ] );

		for ( int32_t k = 0; k < 4; k++ )
			out [ k ] = length > 1e-12f ? out [ k ] / length : ( k == 3 ? 1.0f : 0.0f );

	}

}

bool assets::build_motion_glb ( const base::list < base::text >& names, const base::list < int32_t >& parents, const base::list < nm_transform >& poses, int32_t frames, float step, const wchar_t* name, base::list < uint8_t >& out ) {

	out.clear ( );

	int32_t count = names.count ( );

	if ( count <= 0 || frames <= 0 || parents.count ( ) != count || poses.count ( ) < frames * count )
		return false;

	base::list < uint8_t > bin;
	base::list < uint64_t > offsets;
	base::list < uint64_t > lengths;

	auto put_float = [ & ] ( float value ) {

		uint32_t bits = __builtin_bit_cast ( uint32_t, value );

		for ( int32_t i = 0; i < 4; i++ )
			bin.push ( static_cast < uint8_t > ( bits >> ( i * 8 ) ) );

	};

	auto section = [ & ] ( int32_t node, int32_t kind ) {

		offsets.push ( static_cast < uint64_t > ( bin.count ( ) ) );

		for ( int32_t f = 0; f < frames; f++ ) {

			if ( node < 0 ) {

				put_float ( static_cast < float > ( f ) * step );

				continue;

			}

			const nm_transform& pose = poses [ static_cast < size_t > ( f * count + node ) ];

			if ( kind == gltf_path_translation )
				for ( int32_t k = 0; k < 3; k++ )
					put_float ( pose.translation [ k ] );
			else if ( kind == gltf_path_scale )
				for ( int32_t k = 0; k < 3; k++ )
					put_float ( pose.scale );
			else {

				float length = math::sqrt ( pose.rotation [ 0 ] * pose.rotation [ 0 ] + pose.rotation [ 1 ] * pose.rotation [ 1 ] + pose.rotation [ 2 ] * pose.rotation [ 2 ] + pose.rotation [ 3 ] * pose.rotation [ 3 ] );

				for ( int32_t k = 0; k < 4; k++ )
					put_float ( length > 1e-12f ? pose.rotation [ k ] / length : ( k == 3 ? 1.0f : 0.0f ) );

			}

		}

		lengths.push ( static_cast < uint64_t > ( bin.count ( ) ) - offsets [ static_cast < size_t > ( offsets.count ( ) - 1 ) ] );

	};

	section ( -1, 0 );

	for ( int32_t n = 0; n < count; n++ ) {

		section ( n, gltf_path_translation );
		section ( n, gltf_path_rotation );
		section ( n, gltf_path_scale );

	}

	json::writer j;

	j.open_object ( );
	j.key ( "asset" ).open_object ( ).key ( "version" ).string ( "2.0" ).key ( "generator" ).string ( "Plumb" ).close_object ( );
	j.key ( "scene" ).number ( 0 );
	j.key ( "scenes" ).open_array ( ).open_object ( ).key ( "nodes" ).open_array ( );

	for ( int32_t n = 0; n < count; n++ )
		if ( parents [ static_cast < size_t > ( n ) ] < 0 || parents [ static_cast < size_t > ( n ) ] >= count )
			j.number ( n );

	j.close_array ( ).close_object ( ).close_array ( );
	j.key ( "nodes" ).open_array ( );

	for ( int32_t n = 0; n < count; n++ ) {

		const nm_transform& rest = poses [ static_cast < size_t > ( n ) ];
		bool parent_of = false;

		j.open_object ( ).key ( "name" ).string ( names [ static_cast < size_t > ( n ) ].get ( ) ? names [ static_cast < size_t > ( n ) ].get ( ) : L"" );
		j.key ( "translation" ).open_array ( );

		for ( int32_t k = 0; k < 3; k++ )
			gltf_number ( j, rest.translation [ k ] );

		j.close_array ( ).key ( "rotation" ).open_array ( );

		for ( int32_t k = 0; k < 4; k++ )
			gltf_number ( j, rest.rotation [ k ] );

		j.close_array ( );

		if ( rest.scale != 1.0f ) {

			j.key ( "scale" ).open_array ( );

			for ( int32_t k = 0; k < 3; k++ )
				gltf_number ( j, rest.scale );

			j.close_array ( );

		}

		for ( int32_t c = 0; c < count; c++ ) {

			if ( parents [ static_cast < size_t > ( c ) ] != n || c == n )
				continue;

			if ( !parent_of )
				j.key ( "children" ).open_array ( );

			parent_of = true;
			j.number ( c );

		}

		if ( parent_of )
			j.close_array ( );

		j.close_object ( );

	}

	j.close_array ( );
	j.key ( "skins" ).open_array ( ).open_object ( ).key ( "joints" ).open_array ( );

	for ( int32_t n = 0; n < count; n++ )
		j.number ( n );

	j.close_array ( ).close_object ( ).close_array ( );
	j.key ( "animations" ).open_array ( ).open_object ( ).key ( "name" ).string ( name && *name ? name : L"clip" ).key ( "samplers" ).open_array ( );

	for ( int32_t a = 1; a < offsets.count ( ); a++ )
		j.open_object ( ).key ( "input" ).number ( 0 ).key ( "output" ).number ( a ).key ( "interpolation" ).string ( "LINEAR" ).close_object ( );

	j.close_array ( ).key ( "channels" ).open_array ( );

	const char* paths [ 3 ] = { "translation", "rotation", "scale" };

	for ( int32_t a = 1; a < offsets.count ( ); a++ )
		j.open_object ( ).key ( "sampler" ).number ( a - 1 ).key ( "target" ).open_object ( ).key ( "node" ).number ( ( a - 1 ) / 3 ).key ( "path" ).string ( paths [ ( a - 1 ) % 3 ] ).close_object ( ).close_object ( );

	j.close_array ( ).close_object ( ).close_array ( );
	j.key ( "accessors" ).open_array ( );

	for ( int32_t a = 0; a < offsets.count ( ); a++ ) {

		const char* type = a == 0 ? "SCALAR" : ( a - 1 ) % 3 == 1 ? "VEC4" : "VEC3";

		j.open_object ( ).key ( "bufferView" ).number ( a ).key ( "componentType" ).number ( 5126 ).key ( "count" ).number ( frames ).key ( "type" ).string ( type );

		if ( a == 0 ) {

			j.key ( "min" ).open_array ( );
			gltf_number ( j, 0.0 );
			j.close_array ( ).key ( "max" ).open_array ( );
			gltf_number ( j, static_cast < double > ( static_cast < float > ( frames - 1 ) * step ) );
			j.close_array ( );

		}

		j.close_object ( );

	}

	j.close_array ( ).key ( "bufferViews" ).open_array ( );

	for ( int32_t a = 0; a < offsets.count ( ); a++ )
		j.open_object ( ).key ( "buffer" ).number ( 0 ).key ( "byteOffset" ).number ( static_cast < int64_t > ( offsets [ static_cast < size_t > ( a ) ] ) ).key ( "byteLength" ).number ( static_cast < int64_t > ( lengths [ static_cast < size_t > ( a ) ] ) ).close_object ( );

	j.close_array ( ).key ( "buffers" ).open_array ( ).open_object ( ).key ( "byteLength" ).number ( bin.count ( ) ).close_object ( ).close_array ( );
	j.close_object ( );

	const char* text = j.text ( );
	uint32_t json_length = static_cast < uint32_t > ( j.size ( ) );
	uint32_t json_padded = ( json_length + 3 ) & ~3u;
	uint32_t bin_length = static_cast < uint32_t > ( bin.count ( ) );
	uint32_t total = 12 + 8 + json_padded + 8 + bin_length;

	auto emit32 = [ & ] ( uint32_t value ) {

		for ( int32_t i = 0; i < 4; i++ )
			out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

	};

	out.reserve ( total );
	emit32 ( glb_magic );
	emit32 ( 2 );
	emit32 ( total );
	emit32 ( json_padded );
	emit32 ( glb_json );

	for ( uint32_t i = 0; i < json_padded; i++ )
		out.push ( i < json_length ? static_cast < uint8_t > ( text [ i ] ) : static_cast < uint8_t > ( ' ' ) );

	emit32 ( bin_length );
	emit32 ( glb_binary );

	for ( uint8_t value : bin )
		out.push ( value );

	return true;

}

bool assets::read_glb_motion ( const uint8_t* data, uint64_t size, int32_t animation, float step, gltf_motion& out, base::text& problem ) {

	out = gltf_motion ( );

	auto u32 = [ & ] ( uint64_t at ) {

		return static_cast < uint32_t > ( data [ at ] ) | static_cast < uint32_t > ( data [ at + 1 ] ) << 8 | static_cast < uint32_t > ( data [ at + 2 ] ) << 16 | static_cast < uint32_t > ( data [ at + 3 ] ) << 24;

	};

	if ( !data || size < 28 || u32 ( 0 ) != glb_magic || u32 ( 4 ) != 2 || u32 ( 8 ) > size ) {

		problem.set ( L"not a glTF 2.0 binary" );

		return false;

	}

	uint32_t json_length = u32 ( 12 );

	if ( u32 ( 16 ) != glb_json || 20ull + json_length + 8 > size ) {

		problem.set ( L"the JSON or binary chunk is missing" );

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

	const json::value* nodes = json_array ( &root, "nodes" );
	const json::value* animations = json_array ( &root, "animations" );
	int32_t node_count = nodes ? nodes->items.count ( ) : 0;
	base::list < nm_transform > rest;

	out.animations = animations ? animations->items.count ( ) : 0;

	if ( node_count <= 0 || animation < 0 || animation >= out.animations || step <= 0.0f ) {

		problem.set ( out.animations ? L"the file has no animation with that number" : L"the file has no nodes or no animation" );

		return false;

	}

	for ( int32_t n = 0; n < node_count; n++ ) {

		const json::value& node = nodes->items [ static_cast < size_t > ( n ) ];
		const json::value* name = node.get ( "name" );
		const json::value* matrix = json_array ( &node, "matrix" );
		const json::value* translation = json_array ( &node, "translation" );
		const json::value* rotation = json_array ( &node, "rotation" );
		const json::value* scale = json_array ( &node, "scale" );
		wchar_t wide [ 256 ] = { };
		nm_transform pose;

		json::to_wide ( name ? name->string ( ) : "", wide, 256 );
		out.names.push ( base::text ( wide ) );
		out.parents.push ( -1 );

		if ( matrix && matrix->items.count ( ) == 16 ) {

			float m [ 16 ] = { };

			for ( int32_t k = 0; k < 16; k++ )
				m [ k ] = static_cast < float > ( matrix->items [ static_cast < size_t > ( k ) ].number );

			rotation_matrix_quaternion ( m, pose.rotation );

			for ( int32_t k = 0; k < 3; k++ )
				pose.translation [ k ] = m [ 12 + k ];

			pose.scale = ( math::sqrt ( m [ 0 ] * m [ 0 ] + m [ 1 ] * m [ 1 ] + m [ 2 ] * m [ 2 ] ) + math::sqrt ( m [ 4 ] * m [ 4 ] + m [ 5 ] * m [ 5 ] + m [ 6 ] * m [ 6 ] ) + math::sqrt ( m [ 8 ] * m [ 8 ] + m [ 9 ] * m [ 9 ] + m [ 10 ] * m [ 10 ] ) ) / 3.0f;

		}

		for ( int32_t k = 0; translation && k < 3 && k < translation->items.count ( ); k++ )
			pose.translation [ k ] = static_cast < float > ( translation->items [ static_cast < size_t > ( k ) ].number );

		for ( int32_t k = 0; rotation && rotation->items.count ( ) == 4 && k < 4; k++ )
			pose.rotation [ k ] = static_cast < float > ( rotation->items [ static_cast < size_t > ( k ) ].number );

		if ( scale && scale->items.count ( ) == 3 )
			pose.scale = static_cast < float > ( ( scale->items [ 0 ].number + scale->items [ 1 ].number + scale->items [ 2 ].number ) / 3.0 );

		rest.push ( pose );

	}

	for ( int32_t n = 0; n < node_count; n++ ) {

		const json::value* children = json_array ( &nodes->items [ static_cast < size_t > ( n ) ], "children" );

		for ( int32_t c = 0; children && c < children->items.count ( ); c++ ) {

			int32_t child = static_cast < int32_t > ( children->items [ static_cast < size_t > ( c ) ].number );

			if ( child >= 0 && child < node_count && child != n )
				out.parents [ static_cast < size_t > ( child ) ] = n;

		}

	}

	const json::value& clip = animations->items [ static_cast < size_t > ( animation ) ];
	const json::value* samplers = json_array ( &clip, "samplers" );
	const json::value* channels = json_array ( &clip, "channels" );
	base::list < gltf_channel > read;
	float start = 1e30f;
	float end = -1e30f;

	for ( int32_t c = 0; channels && samplers && c < channels->items.count ( ); c++ ) {

		const json::value& item = channels->items [ static_cast < size_t > ( c ) ];
		const json::value* target = item.get ( "target" );
		const json::value* path = target ? target->get ( "path" ) : nullptr;
		int32_t sampler_index = json_int ( &item, "sampler", -1 );
		int32_t node = json_int ( target, "node", -1 );
		const char* path_name = path ? path->string ( ) : "";
		int32_t kind = base::same_text ( path_name, "translation" ) ? gltf_path_translation : base::same_text ( path_name, "rotation" ) ? gltf_path_rotation : base::same_text ( path_name, "scale" ) ? gltf_path_scale : 0;

		if ( !kind || node < 0 || node >= node_count || sampler_index < 0 || sampler_index >= samplers->items.count ( ) )
			continue;

		const json::value& sampler = samplers->items [ static_cast < size_t > ( sampler_index ) ];
		const json::value* interpolation = sampler.get ( "interpolation" );
		const char* mode = interpolation ? interpolation->string ( ) : "LINEAR";
		gltf_channel made;
		int32_t time_width = 0;

		made.node = node;
		made.path = kind;
		made.mode = base::same_text ( mode, "STEP" ) ? gltf_mode_step : base::same_text ( mode, "CUBICSPLINE" ) ? gltf_mode_cubic : gltf_mode_linear;

		if ( !read_accessor ( source, json_int ( &sampler, "input", -1 ), made.times, time_width ) || time_width != 1 || made.times.empty ( ) || !read_accessor ( source, json_int ( &sampler, "output", -1 ), made.values, made.width ) ) {

			problem.set ( L"an animation sampler could not be read" );

			return false;

		}

		if ( made.width != ( kind == gltf_path_rotation ? 4 : 3 ) || made.values.count ( ) != made.times.count ( ) * made.width * ( made.mode == gltf_mode_cubic ? 3 : 1 ) ) {

			problem.set ( L"an animation sampler has the wrong size" );

			return false;

		}

		start = base::min ( start, made.times [ 0 ] );
		end = base::max ( end, made.times [ static_cast < size_t > ( made.times.count ( ) - 1 ) ] );
		read.push ( static_cast < gltf_channel&& > ( made ) );

	}

	if ( read.empty ( ) ) {

		problem.set ( L"the animation moves no node" );

		return false;

	}

	out.channels = read.count ( );
	out.duration = end - start;
	out.frames = static_cast < int32_t > ( out.duration / step + 0.5f ) + 1;

	if ( out.frames > gltf_frame_limit ) {

		problem.set ( L"the animation is too long" );

		return false;

	}

	out.poses.reserve ( out.frames * node_count );

	for ( int32_t f = 0; f < out.frames; f++ ) {

		int32_t first = out.poses.count ( );
		float time = base::min ( start + static_cast < float > ( f ) * step, end );

		for ( const nm_transform& pose : rest )
			out.poses.push ( pose );

		for ( const gltf_channel& channel : read ) {

			nm_transform& pose = out.poses [ static_cast < size_t > ( first + channel.node ) ];
			float value [ 4 ] = { };

			sample_gltf_channel ( channel, time, value );

			if ( channel.path == gltf_path_translation )
				for ( int32_t k = 0; k < 3; k++ )
					pose.translation [ k ] = value [ k ];
			else if ( channel.path == gltf_path_rotation )
				for ( int32_t k = 0; k < 4; k++ )
					pose.rotation [ k ] = value [ k ];
			else
				pose.scale = ( value [ 0 ] + value [ 1 ] + value [ 2 ] ) / 3.0f;

		}

	}

	return true;

}