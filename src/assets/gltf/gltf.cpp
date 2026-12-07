#include "assets/gltf/gltf.h"
#include "assets/model/model.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

void assets::gltf_number ( json::writer& out, double value ) {

	char text [ 48 ] = { };
	int32_t at = 0;

	if ( value != value )
		value = 0.0;

	if ( value < 0.0 ) {

		text [ at++ ] = '-';
		value = -value;

	}

	uint64_t whole = static_cast < uint64_t > ( value );
	uint64_t fraction = static_cast < uint64_t > ( ( value - static_cast < double > ( whole ) ) * 1000000.0 + 0.5 );

	if ( fraction >= 1000000 ) {

		whole++;
		fraction -= 1000000;

	}

	char digits [ 24 ] = { };
	int32_t count = 0;

	do {

		digits [ count++ ] = static_cast < char > ( '0' + whole % 10 );
		whole /= 10;

	} while ( whole && count < 20 );

	while ( count > 0 )
		text [ at++ ] = digits [ --count ];

	if ( fraction ) {

		text [ at++ ] = '.';

		for ( int64_t place = 100000; place > 0 && fraction; place /= 10 ) {

			text [ at++ ] = static_cast < char > ( '0' + fraction / static_cast < uint64_t > ( place ) );
			fraction %= static_cast < uint64_t > ( place );

		}

	}

	if ( at == 1 && text [ 0 ] == '-' )
		text [ at++ ] = '0';

	if ( at == 2 && text [ 0 ] == '-' && text [ 1 ] == '0' ) {

		text [ 0 ] = '0';
		text [ 1 ] = 0;

	}

	out.raw ( text );

}

void assets::invert_rigid ( const float* matrix, float* out ) {

	for ( int32_t row = 0; row < 3; row++ )
		for ( int32_t column = 0; column < 3; column++ )
			out [ row * 4 + column ] = matrix [ column * 4 + row ];

	out [ 3 ] = 0.0f;
	out [ 7 ] = 0.0f;
	out [ 11 ] = 0.0f;
	out [ 15 ] = 1.0f;

	for ( int32_t column = 0; column < 3; column++ )
		out [ 12 + column ] = -( matrix [ 12 ] * out [ column ] + matrix [ 13 ] * out [ 4 + column ] + matrix [ 14 ] * out [ 8 + column ] );

}

bool assets::build_glb ( const gltf_input& input, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( !input.model || input.model->vertices.empty ( ) || input.parts.empty ( ) )
		return false;

	const model_mesh& model = *input.model;
	int32_t vertex_count = model.vertices.count ( );
	int32_t bone_count = model.bones.count ( );
	bool skinned = model.skinned && bone_count > 0;
	base::list < uint8_t > bin;
	base::list < gltf_view > views;
	base::list < gltf_accessor > accessors;

	auto align = [ & ] ( ) {

		while ( bin.count ( ) % 4 )
			bin.push ( 0 );

	};

	auto put32 = [ & ] ( uint32_t value ) {

		for ( int32_t i = 0; i < 4; i++ )
			bin.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

	};

	auto put_float = [ & ] ( float value ) {

		put32 ( __builtin_bit_cast ( uint32_t, value ) );

	};

	auto begin_view = [ & ] ( int32_t target ) {

		align ( );

		gltf_view& view = views.emplace ( );

		view.offset = static_cast < uint64_t > ( bin.count ( ) );
		view.target = target;

		return views.count ( ) - 1;

	};

	auto end_view = [ & ] ( int32_t view ) {

		views [ static_cast < size_t > ( view ) ].length = static_cast < uint64_t > ( bin.count ( ) ) - views [ static_cast < size_t > ( view ) ].offset;

	};

	auto add_accessor = [ & ] ( int32_t view, uint64_t offset, int32_t component, int32_t count, const char* type, int32_t width ) -> gltf_accessor& {

		gltf_accessor& made = accessors.emplace ( );

		made.view = view;
		made.offset = offset;
		made.component = component;
		made.count = count;
		made.type = type;
		made.width = width;

		return made;

	};

	int32_t position_view = begin_view ( 34962 );
	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( const model_vertex& vertex : model.vertices ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			put_float ( vertex.position [ i ] );
			low [ i ] = base::min ( low [ i ], vertex.position [ i ] );
			high [ i ] = base::max ( high [ i ], vertex.position [ i ] );

		}

	}

	end_view ( position_view );

	gltf_accessor& positions = add_accessor ( position_view, 0, 5126, vertex_count, "VEC3", 12 );

	positions.bounded = true;

	for ( int32_t i = 0; i < 3; i++ ) {

		positions.low [ i ] = low [ i ];
		positions.high [ i ] = high [ i ];

	}

	int32_t normal_view = begin_view ( 34962 );

	for ( const model_vertex& vertex : model.vertices ) {

		float length = math::sqrt ( vertex.normal [ 0 ] * vertex.normal [ 0 ] + vertex.normal [ 1 ] * vertex.normal [ 1 ] + vertex.normal [ 2 ] * vertex.normal [ 2 ] );

		for ( int32_t i = 0; i < 3; i++ )
			put_float ( length > 1e-6f ? vertex.normal [ i ] / length : ( i == 1 ? 1.0f : 0.0f ) );

	}

	end_view ( normal_view );
	add_accessor ( normal_view, 0, 5126, vertex_count, "VEC3", 12 );

	int32_t uv_view = begin_view ( 34962 );

	for ( const model_vertex& vertex : model.vertices ) {

		put_float ( vertex.uv [ 0 ] );
		put_float ( vertex.uv [ 1 ] );

	}

	end_view ( uv_view );
	add_accessor ( uv_view, 0, 5126, vertex_count, "VEC2", 8 );

	int32_t joint_accessor = -1;
	int32_t weight_accessor = -1;

	if ( skinned ) {

		int32_t joint_view = begin_view ( 34962 );

		for ( const model_vertex& vertex : model.vertices ) {

			for ( int32_t i = 0; i < 4; i++ ) {

				uint16_t joint = vertex.weights [ i ] > 0.0f && vertex.bones [ i ] < bone_count ? vertex.bones [ i ] : 0;

				bin.push ( static_cast < uint8_t > ( joint ) );
				bin.push ( static_cast < uint8_t > ( joint >> 8 ) );

			}

		}

		end_view ( joint_view );
		add_accessor ( joint_view, 0, 5123, vertex_count, "VEC4", 8 );
		joint_accessor = accessors.count ( ) - 1;

		int32_t weight_view = begin_view ( 34962 );

		for ( const model_vertex& vertex : model.vertices ) {

			float total = 0.0f;
			float weights [ 4 ] = { };

			for ( int32_t i = 0; i < 4; i++ ) {

				weights [ i ] = vertex.bones [ i ] < bone_count ? base::max ( vertex.weights [ i ], 0.0f ) : 0.0f;
				total += weights [ i ];

			}

			for ( int32_t i = 0; i < 4; i++ )
				put_float ( total > 1e-6f ? weights [ i ] / total : ( i == 0 ? 1.0f : 0.0f ) );

		}

		end_view ( weight_view );
		add_accessor ( weight_view, 0, 5126, vertex_count, "VEC4", 16 );
		weight_accessor = accessors.count ( ) - 1;

	}

	int32_t index_view = begin_view ( 34963 );
	base::list < int32_t > index_accessors;

	for ( int32_t part : input.parts ) {

		const model_part& item = model.parts [ static_cast < size_t > ( part ) ];
		uint64_t offset = static_cast < uint64_t > ( bin.count ( ) ) - views [ static_cast < size_t > ( index_view ) ].offset;

		for ( uint32_t i = 0; i < item.index_count; i++ ) {

			uint32_t index = item.first_index + i < static_cast < uint32_t > ( model.indices.count ( ) ) ? model.indices [ item.first_index + i ] : 0;

			put32 ( index < static_cast < uint32_t > ( vertex_count ) ? index : 0 );

		}

		index_accessors.push ( accessors.count ( ) );
		add_accessor ( index_view, offset, 5125, static_cast < int32_t > ( item.index_count ), "SCALAR", 4 );

	}

	end_view ( index_view );

	int32_t inverse_accessor = -1;

	if ( skinned ) {

		int32_t inverse_view = begin_view ( 0 );

		for ( const model_bone& bone : model.bones ) {

			float inverse [ 16 ] = { };

			invert_rigid ( bone.world, inverse );

			for ( float value : inverse )
				put_float ( value );

		}

		end_view ( inverse_view );
		add_accessor ( inverse_view, 0, 5126, bone_count, "MAT4", 64 );
		inverse_accessor = accessors.count ( ) - 1;

	}

	base::list < int32_t > clip_accessors;

	for ( const gltf_clip& clip : input.clips ) {

		if ( !skinned || clip.frames <= 0 || clip.poses.count ( ) < clip.frames * bone_count )
			continue;

		int32_t time_view = begin_view ( 0 );

		for ( int32_t f = 0; f < clip.frames; f++ )
			put_float ( static_cast < float > ( f ) / base::max ( clip.fps, 1.0f ) );

		end_view ( time_view );

		gltf_accessor& times = add_accessor ( time_view, 0, 5126, clip.frames, "SCALAR", 4 );

		times.bounded = true;
		times.low [ 0 ] = 0.0f;
		times.high [ 0 ] = static_cast < float > ( clip.frames - 1 ) / base::max ( clip.fps, 1.0f );
		clip_accessors.push ( accessors.count ( ) - 1 );

		for ( int32_t b = 0; b < bone_count; b++ ) {

			int32_t move_view = begin_view ( 0 );

			for ( int32_t f = 0; f < clip.frames; f++ )
				for ( int32_t i = 0; i < 3; i++ )
					put_float ( clip.poses [ static_cast < size_t > ( f * bone_count + b ) ].position [ i ] );

			end_view ( move_view );
			add_accessor ( move_view, 0, 5126, clip.frames, "VEC3", 12 );

			int32_t turn_view = begin_view ( 0 );

			for ( int32_t f = 0; f < clip.frames; f++ ) {

				const float* q = clip.poses [ static_cast < size_t > ( f * bone_count + b ) ].rotation;
				float length = math::sqrt ( q [ 0 ] * q [ 0 ] + q [ 1 ] * q [ 1 ] + q [ 2 ] * q [ 2 ] + q [ 3 ] * q [ 3 ] );

				for ( int32_t i = 0; i < 4; i++ )
					put_float ( length > 1e-6f ? q [ i ] / length : ( i == 3 ? 1.0f : 0.0f ) );

			}

			end_view ( turn_view );
			add_accessor ( turn_view, 0, 5126, clip.frames, "VEC4", 16 );

		}

	}

	base::list < int32_t > image_views;

	for ( const gltf_image& image : input.images ) {

		int32_t view = begin_view ( 0 );

		for ( uint8_t value : image.png )
			bin.push ( value );

		end_view ( view );
		image_views.push ( view );

	}

	align ( );

	json::writer j;

	j.open_object ( );
	j.key ( "asset" ).open_object ( ).key ( "version" ).string ( "2.0" ).key ( "generator" ).string ( "Plumb" ).close_object ( );
	j.key ( "scene" ).number ( 0 );
	j.key ( "scenes" ).open_array ( ).open_object ( ).key ( "nodes" ).open_array ( );

	for ( int32_t b = 0; skinned && b < bone_count; b++ )
		if ( model.bones [ static_cast < size_t > ( b ) ].parent < 0 || model.bones [ static_cast < size_t > ( b ) ].parent >= b )
			j.number ( b );

	j.number ( skinned ? bone_count : 0 );
	j.close_array ( ).close_object ( ).close_array ( );
	j.key ( "nodes" ).open_array ( );

	for ( int32_t b = 0; skinned && b < bone_count; b++ ) {

		const model_bone& bone = model.bones [ static_cast < size_t > ( b ) ];
		bool parent_of = false;

		j.open_object ( ).key ( "name" ).string ( bone.name.get ( ) ? bone.name.get ( ) : L"" );
		j.key ( "translation" ).open_array ( );

		for ( int32_t i = 0; i < 3; i++ )
			gltf_number ( j, bone.position [ i ] );

		j.close_array ( ).key ( "rotation" ).open_array ( );

		for ( int32_t i = 0; i < 4; i++ )
			gltf_number ( j, bone.rotation [ i ] );

		j.close_array ( );

		for ( int32_t c = b + 1; c < bone_count; c++ ) {

			if ( model.bones [ static_cast < size_t > ( c ) ].parent != b )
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

	j.open_object ( ).key ( "name" ).string ( input.name.get ( ) ? input.name.get ( ) : L"model" ).key ( "mesh" ).number ( 0 );

	if ( skinned )
		j.key ( "skin" ).number ( 0 );

	j.close_object ( ).close_array ( );
	j.key ( "meshes" ).open_array ( ).open_object ( ).key ( "name" ).string ( input.name.get ( ) ? input.name.get ( ) : L"model" ).key ( "primitives" ).open_array ( );

	for ( int32_t p = 0; p < input.parts.count ( ); p++ ) {

		int32_t material = p < input.part_materials.count ( ) ? input.part_materials [ static_cast < size_t > ( p ) ] : -1;

		j.open_object ( ).key ( "attributes" ).open_object ( ).key ( "POSITION" ).number ( 0 ).key ( "NORMAL" ).number ( 1 ).key ( "TEXCOORD_0" ).number ( 2 );

		if ( skinned )
			j.key ( "JOINTS_0" ).number ( joint_accessor ).key ( "WEIGHTS_0" ).number ( weight_accessor );

		j.close_object ( ).key ( "indices" ).number ( index_accessors [ static_cast < size_t > ( p ) ] ).key ( "mode" ).number ( 4 );

		if ( material >= 0 && material < input.materials.count ( ) )
			j.key ( "material" ).number ( material );

		j.close_object ( );

	}

	j.close_array ( ).close_object ( ).close_array ( );

	if ( skinned ) {

		j.key ( "skins" ).open_array ( ).open_object ( ).key ( "inverseBindMatrices" ).number ( inverse_accessor ).key ( "joints" ).open_array ( );

		for ( int32_t b = 0; b < bone_count; b++ )
			j.number ( b );

		j.close_array ( ).close_object ( ).close_array ( );

	}

	if ( !input.materials.empty ( ) ) {

		j.key ( "materials" ).open_array ( );

		for ( const gltf_material& material : input.materials ) {

			j.open_object ( ).key ( "name" ).string ( material.name.get ( ) ? material.name.get ( ) : L"" );
			j.key ( "pbrMetallicRoughness" ).open_object ( );

			if ( material.color >= 0 )
				j.key ( "baseColorTexture" ).open_object ( ).key ( "index" ).number ( material.color ).close_object ( );

			if ( material.metal_rough >= 0 )
				j.key ( "metallicRoughnessTexture" ).open_object ( ).key ( "index" ).number ( material.metal_rough ).close_object ( );

			j.key ( "metallicFactor" );
			gltf_number ( j, material.metal );
			j.key ( "roughnessFactor" );
			gltf_number ( j, material.rough );
			j.close_object ( );

			if ( material.normal >= 0 )
				j.key ( "normalTexture" ).open_object ( ).key ( "index" ).number ( material.normal ).close_object ( );

			j.close_object ( );

		}

		j.close_array ( );

	}

	if ( !input.images.empty ( ) ) {

		j.key ( "samplers" ).open_array ( ).open_object ( ).key ( "magFilter" ).number ( 9729 ).key ( "minFilter" ).number ( 9987 ).key ( "wrapS" ).number ( 10497 ).key ( "wrapT" ).number ( 10497 ).close_object ( ).close_array ( );
		j.key ( "textures" ).open_array ( );

		for ( int32_t i = 0; i < input.images.count ( ); i++ )
			j.open_object ( ).key ( "sampler" ).number ( 0 ).key ( "source" ).number ( i ).close_object ( );

		j.close_array ( ).key ( "images" ).open_array ( );

		for ( int32_t view : image_views )
			j.open_object ( ).key ( "bufferView" ).number ( view ).key ( "mimeType" ).string ( "image/png" ).close_object ( );

		j.close_array ( );

	}

	if ( !clip_accessors.empty ( ) ) {

		j.key ( "animations" ).open_array ( );

		int32_t used = 0;

		for ( const gltf_clip& clip : input.clips ) {

			if ( !skinned || clip.frames <= 0 || clip.poses.count ( ) < clip.frames * bone_count )
				continue;

			int32_t times = clip_accessors [ static_cast < size_t > ( used++ ) ];

			j.open_object ( ).key ( "name" ).string ( clip.name.get ( ) ? clip.name.get ( ) : L"clip" ).key ( "samplers" ).open_array ( );

			for ( int32_t b = 0; b < bone_count; b++ ) {

				j.open_object ( ).key ( "input" ).number ( times ).key ( "output" ).number ( times + 1 + b * 2 ).key ( "interpolation" ).string ( "LINEAR" ).close_object ( );
				j.open_object ( ).key ( "input" ).number ( times ).key ( "output" ).number ( times + 2 + b * 2 ).key ( "interpolation" ).string ( "LINEAR" ).close_object ( );

			}

			j.close_array ( ).key ( "channels" ).open_array ( );

			for ( int32_t b = 0; b < bone_count; b++ ) {

				j.open_object ( ).key ( "sampler" ).number ( b * 2 ).key ( "target" ).open_object ( ).key ( "node" ).number ( b ).key ( "path" ).string ( "translation" ).close_object ( ).close_object ( );
				j.open_object ( ).key ( "sampler" ).number ( b * 2 + 1 ).key ( "target" ).open_object ( ).key ( "node" ).number ( b ).key ( "path" ).string ( "rotation" ).close_object ( ).close_object ( );

			}

			j.close_array ( ).close_object ( );

		}

		j.close_array ( );

	}

	j.key ( "accessors" ).open_array ( );

	for ( const gltf_accessor& accessor : accessors ) {

		j.open_object ( ).key ( "bufferView" ).number ( accessor.view );

		if ( accessor.offset )
			j.key ( "byteOffset" ).number ( static_cast < int64_t > ( accessor.offset ) );

		j.key ( "componentType" ).number ( accessor.component ).key ( "count" ).number ( accessor.count ).key ( "type" ).string ( accessor.type );

		if ( accessor.bounded ) {

			int32_t width = accessor.type [ 0 ] == 'V' ? 3 : 1;

			j.key ( "min" ).open_array ( );

			for ( int32_t i = 0; i < width; i++ )
				gltf_number ( j, accessor.low [ i ] );

			j.close_array ( ).key ( "max" ).open_array ( );

			for ( int32_t i = 0; i < width; i++ )
				gltf_number ( j, accessor.high [ i ] );

			j.close_array ( );

		}

		j.close_object ( );

	}

	j.close_array ( ).key ( "bufferViews" ).open_array ( );

	for ( const gltf_view& view : views ) {

		j.open_object ( ).key ( "buffer" ).number ( 0 ).key ( "byteOffset" ).number ( static_cast < int64_t > ( view.offset ) ).key ( "byteLength" ).number ( static_cast < int64_t > ( view.length ) );

		if ( view.target )
			j.key ( "target" ).number ( view.target );

		j.close_object ( );

	}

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

bool assets::read_glb_summary ( const uint8_t* data, uint64_t size, gltf_summary& out, base::text& problem ) {

	out = gltf_summary ( );

	if ( size < 28 || read_u32 ( data ) != glb_magic || read_u32 ( data + 4 ) != 2 || read_u32 ( data + 8 ) != size ) {

		problem.set ( L"not a glTF 2.0 binary of the right length" );

		return false;

	}

	uint32_t json_length = read_u32 ( data + 12 );

	if ( read_u32 ( data + 16 ) != glb_json || 20ull + json_length + 8 > size ) {

		problem.set ( L"the JSON chunk is missing" );

		return false;

	}

	uint64_t bin_at = 20ull + json_length;
	uint32_t bin_length = read_u32 ( data + bin_at );

	if ( read_u32 ( data + bin_at + 4 ) != glb_binary || bin_at + 8 + bin_length > size ) {

		problem.set ( L"the binary chunk is missing" );

		return false;

	}

	json::value root;

	if ( !json::parse ( reinterpret_cast < const char* > ( data + 20 ), json_length, root ) ) {

		problem.set ( L"the JSON does not parse" );

		return false;

	}

	auto items = [ & ] ( const char* key ) -> const json::value* {

		const json::value* found = root.get ( key );

		return found && found->kind == json::type::ARRAY ? found : nullptr;

	};

	const json::value* meshes = items ( "meshes" );
	const json::value* nodes = items ( "nodes" );
	const json::value* skins = items ( "skins" );
	const json::value* animations = items ( "animations" );
	const json::value* materials = items ( "materials" );
	const json::value* images = items ( "images" );
	const json::value* accessors = items ( "accessors" );
	const json::value* views = items ( "bufferViews" );

	out.binary = bin_length;
	out.meshes = meshes ? meshes->items.count ( ) : 0;
	out.nodes = nodes ? nodes->items.count ( ) : 0;
	out.animations = animations ? animations->items.count ( ) : 0;
	out.materials = materials ? materials->items.count ( ) : 0;
	out.images = images ? images->items.count ( ) : 0;
	out.accessors = accessors ? accessors->items.count ( ) : 0;

	if ( skins && !skins->items.empty ( ) ) {

		const json::value* joints = skins->items [ 0 ].get ( "joints" );

		out.joints = joints ? joints->items.count ( ) : 0;

	}

	for ( int32_t m = 0; meshes && m < meshes->items.count ( ); m++ ) {

		const json::value* primitives = meshes->items [ static_cast < size_t > ( m ) ].get ( "primitives" );

		out.primitives += primitives ? primitives->items.count ( ) : 0;

	}

	for ( int32_t v = 0; views && v < views->items.count ( ); v++ ) {

		const json::value& view = views->items [ static_cast < size_t > ( v ) ];
		const json::value* offset = view.get ( "byteOffset" );
		const json::value* length = view.get ( "byteLength" );

		if ( !length || ( offset ? offset->number : 0.0 ) + length->number > static_cast < double > ( bin_length ) ) {

			problem.set ( base::writer ( ).add ( L"buffer view " ).number ( v ).add ( L" runs past the binary chunk" ).text ( ) );

			return false;

		}

	}

	for ( int32_t a = 0; accessors && a < accessors->items.count ( ); a++ ) {

		const json::value& accessor = accessors->items [ static_cast < size_t > ( a ) ];
		const json::value* view = accessor.get ( "bufferView" );
		const json::value* count = accessor.get ( "count" );
		const json::value* component = accessor.get ( "componentType" );
		const json::value* type = accessor.get ( "type" );
		const json::value* offset = accessor.get ( "byteOffset" );

		if ( !view || !count || !component || !type || !views || static_cast < int32_t > ( view->number ) >= views->items.count ( ) ) {

			problem.set ( base::writer ( ).add ( L"accessor " ).number ( a ).add ( L" is incomplete" ).text ( ) );

			return false;

		}

		const char* name = type->string ( );
		int32_t width = name [ 0 ] == 'V' ? name [ 3 ] - '0' : ( name [ 0 ] == 'M' ? 16 : 1 );
		int32_t bytes = static_cast < int32_t > ( component->number ) == 5123 ? 2 : ( static_cast < int32_t > ( component->number ) == 5121 ? 1 : 4 );
		const json::value* limit = views->items [ static_cast < size_t > ( view->number ) ].get ( "byteLength" );
		double needed = ( offset ? offset->number : 0.0 ) + count->number * width * bytes;

		if ( !limit || needed > limit->number ) {

			problem.set ( base::writer ( ).add ( L"accessor " ).number ( a ).add ( L" runs past its buffer view" ).text ( ) );

			return false;

		}

		if ( a == 0 )
			out.vertices = static_cast < int32_t > ( count->number );

	}

	return true;

}