#include "assets/dmx_model/dmx_model.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void assets::model_to_dmx ( const model_mesh& mesh, dmx_document& out ) {

	out = dmx_document ( );
	out.format = base::text ( L"model" );
	out.format_version = 18;

	auto element_attribute = [ ] ( const wchar_t* name, int32_t target ) {

		dmx_attribute made;

		made.name = base::text ( name );
		made.kind = dmx_kind::ELEMENT;
		made.elements.push ( target );

		return made;

	};

	auto list_attribute = [ ] ( const wchar_t* name, dmx_kind kind ) {

		dmx_attribute made;

		made.name = base::text ( name );
		made.kind = kind;
		made.array = true;

		return made;

	};

	auto attach = [ & ] ( int32_t element, dmx_attribute&& attribute ) {

		out.elements [ static_cast < size_t > ( element ) ].attributes.push ( static_cast < dmx_attribute&& > ( attribute ) );

	};

	int32_t root = dmx_add_element ( out, L"DmElement", L"root" );
	int32_t model = dmx_add_element ( out, L"DmeModel", mesh.name.get ( ) && *mesh.name.get ( ) ? mesh.name.get ( ) : L"model" );
	int32_t dag = dmx_add_element ( out, L"DmeDag", L"body" );
	int32_t shape = dmx_add_element ( out, L"DmeMesh", L"body" );
	int32_t vertex_data = dmx_add_element ( out, L"DmeVertexData", L"bind" );
	base::list < int32_t > joints;
	base::list < dmx_attribute > joint_children;

	attach ( root, element_attribute ( L"skeleton", model ) );
	attach ( root, element_attribute ( L"model", model ) );

	for ( int32_t b = 0; b < mesh.bones.count ( ); b++ ) {

		const model_bone& bone = mesh.bones [ static_cast < size_t > ( b ) ];
		int32_t joint = dmx_add_element ( out, L"DmeJoint", bone.name.get ( ) );
		int32_t transform = dmx_add_element ( out, L"DmeTransform", bone.name.get ( ) );
		dmx_attribute position;
		dmx_attribute orientation;

		position.name = base::text ( L"position" );
		position.kind = dmx_kind::VECTOR3;
		orientation.name = base::text ( L"orientation" );
		orientation.kind = dmx_kind::QUATERNION;

		for ( int32_t k = 0; k < 3; k++ )
			position.numbers.push ( bone.position [ k ] );

		for ( int32_t k = 0; k < 4; k++ )
			orientation.numbers.push ( bone.rotation [ k ] );

		attach ( transform, static_cast < dmx_attribute&& > ( position ) );
		attach ( transform, static_cast < dmx_attribute&& > ( orientation ) );
		attach ( joint, element_attribute ( L"transform", transform ) );
		joints.push ( joint );
		joint_children.push ( list_attribute ( L"children", dmx_kind::ELEMENT ) );

	}

	dmx_attribute model_children = list_attribute ( L"children", dmx_kind::ELEMENT );
	dmx_attribute joint_list = list_attribute ( L"jointList", dmx_kind::ELEMENT );

	model_children.elements.push ( dag );

	for ( int32_t b = 0; b < mesh.bones.count ( ); b++ ) {

		int32_t parent = mesh.bones [ static_cast < size_t > ( b ) ].parent;

		joint_list.elements.push ( joints [ static_cast < size_t > ( b ) ] );

		if ( parent >= 0 && parent < joints.count ( ) )
			joint_children [ static_cast < size_t > ( parent ) ].elements.push ( joints [ static_cast < size_t > ( b ) ] );
		else
			model_children.elements.push ( joints [ static_cast < size_t > ( b ) ] );

	}

	for ( int32_t b = 0; b < joints.count ( ); b++ )
		attach ( joints [ static_cast < size_t > ( b ) ], static_cast < dmx_attribute&& > ( joint_children [ static_cast < size_t > ( b ) ] ) );

	attach ( model, static_cast < dmx_attribute&& > ( model_children ) );
	attach ( model, static_cast < dmx_attribute&& > ( joint_list ) );
	attach ( dag, element_attribute ( L"shape", shape ) );
	attach ( shape, element_attribute ( L"bindState", vertex_data ) );
	attach ( shape, element_attribute ( L"currentState", vertex_data ) );

	dmx_attribute formats = list_attribute ( L"vertexFormat", dmx_kind::STRING );
	const wchar_t* names [ 5 ] = { L"position$0", L"normal$0", L"texcoord$0", L"blendweights$0", L"blendindices$0" };

	for ( int32_t k = 0; k < ( mesh.skinned ? 5 : 3 ); k++ )
		formats.strings.push ( base::text ( names [ k ] ) );

	dmx_attribute joint_count;
	dmx_attribute flip;

	joint_count.name = base::text ( L"jointCount" );
	joint_count.kind = dmx_kind::INTEGER;
	joint_count.numbers.push ( mesh.skinned ? 4 : 0 );
	flip.name = base::text ( L"flipVCoordinates" );
	flip.kind = dmx_kind::BOOLEAN;
	flip.numbers.push ( 0 );

	dmx_attribute positions = list_attribute ( L"position$0", dmx_kind::VECTOR3 );
	dmx_attribute position_indices = list_attribute ( L"position$0Indices", dmx_kind::INTEGER );
	dmx_attribute normals = list_attribute ( L"normal$0", dmx_kind::VECTOR3 );
	dmx_attribute normal_indices = list_attribute ( L"normal$0Indices", dmx_kind::INTEGER );
	dmx_attribute uvs = list_attribute ( L"texcoord$0", dmx_kind::VECTOR2 );
	dmx_attribute uv_indices = list_attribute ( L"texcoord$0Indices", dmx_kind::INTEGER );
	dmx_attribute weights = list_attribute ( L"blendweights$0", dmx_kind::REAL );
	dmx_attribute indices = list_attribute ( L"blendindices$0", dmx_kind::INTEGER );

	for ( int32_t v = 0; v < mesh.vertices.count ( ); v++ ) {

		const model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( v ) ];
		float source [ 3 ] = { };
		float normal [ 3 ] = { };

		view_to_source ( vertex.position, source );
		view_to_source ( vertex.normal, normal );

		for ( int32_t k = 0; k < 3; k++ ) {

			positions.numbers.push ( source [ k ] );
			normals.numbers.push ( normal [ k ] );

		}

		uvs.numbers.push ( vertex.uv [ 0 ] );
		uvs.numbers.push ( vertex.uv [ 1 ] );
		position_indices.numbers.push ( v );
		normal_indices.numbers.push ( v );
		uv_indices.numbers.push ( v );

		for ( int32_t k = 0; mesh.skinned && k < 4; k++ ) {

			weights.numbers.push ( vertex.weights [ k ] );
			indices.numbers.push ( vertex.bones [ k ] );

		}

	}

	attach ( vertex_data, static_cast < dmx_attribute&& > ( formats ) );
	attach ( vertex_data, static_cast < dmx_attribute&& > ( joint_count ) );
	attach ( vertex_data, static_cast < dmx_attribute&& > ( flip ) );
	attach ( vertex_data, static_cast < dmx_attribute&& > ( positions ) );
	attach ( vertex_data, static_cast < dmx_attribute&& > ( position_indices ) );
	attach ( vertex_data, static_cast < dmx_attribute&& > ( normals ) );
	attach ( vertex_data, static_cast < dmx_attribute&& > ( normal_indices ) );
	attach ( vertex_data, static_cast < dmx_attribute&& > ( uvs ) );
	attach ( vertex_data, static_cast < dmx_attribute&& > ( uv_indices ) );

	if ( mesh.skinned ) {

		attach ( vertex_data, static_cast < dmx_attribute&& > ( weights ) );
		attach ( vertex_data, static_cast < dmx_attribute&& > ( indices ) );

	}

	dmx_attribute face_sets = list_attribute ( L"faceSets", dmx_kind::ELEMENT );

	for ( const model_part& part : mesh.parts ) {

		if ( !( part.lod_mask & 1 ) || !part.index_count )
			continue;

		int32_t set = dmx_add_element ( out, L"DmeFaceSet", part.material.get ( ) );
		int32_t material = dmx_add_element ( out, L"DmeMaterial", part.material.get ( ) );
		dmx_attribute faces = list_attribute ( L"faces", dmx_kind::INTEGER );
		dmx_attribute name;

		name.name = base::text ( L"mtlName" );
		name.kind = dmx_kind::STRING;
		name.strings.push ( part.material );

		for ( uint32_t k = 0; k + 2 < part.index_count; k += 3 ) {

			for ( uint32_t c = 0; c < 3; c++ )
				faces.numbers.push ( mesh.indices [ static_cast < size_t > ( part.first_index + k + c ) ] );

			faces.numbers.push ( -1 );

		}

		attach ( material, static_cast < dmx_attribute&& > ( name ) );
		attach ( set, static_cast < dmx_attribute&& > ( faces ) );
		attach ( set, element_attribute ( L"material", material ) );
		face_sets.elements.push ( set );

	}

	attach ( shape, static_cast < dmx_attribute&& > ( face_sets ) );

}
bool assets::dmx_joint_worlds ( const dmx_document& doc, int32_t model, base::list < int32_t >& joints, base::list < int32_t >& parents, base::list < float >& positions ) {

	joints.clear ( );
	parents.clear ( );
	positions.clear ( );

	if ( model < 0 )
		return false;

	const dmx_attribute* list = dmx_find ( doc.elements [ static_cast < size_t > ( model ) ], L"jointList" );

	if ( !list )
		return false;

	for ( int32_t element : list->elements )
		if ( element >= 0 && element != model )
			joints.push ( element );

	parents.fill ( static_cast < size_t > ( joints.count ( ) ), -1 );

	for ( int32_t j = 0; j < joints.count ( ); j++ ) {

		const dmx_attribute* children = dmx_find ( doc.elements [ static_cast < size_t > ( joints [ static_cast < size_t > ( j ) ] ) ], L"children" );

		for ( int32_t c = 0; children && c < children->elements.count ( ); c++ )
			for ( int32_t k = 0; k < joints.count ( ); k++ )
				if ( joints [ static_cast < size_t > ( k ) ] == children->elements [ static_cast < size_t > ( c ) ] )
					parents [ static_cast < size_t > ( k ) ] = j;

	}

	base::list < float > rotations;

	positions.fill ( static_cast < size_t > ( joints.count ( ) ) * 3, 0.0f );
	rotations.fill ( static_cast < size_t > ( joints.count ( ) ) * 4, 0.0f );

	base::list < uint8_t > done;

	done.fill ( static_cast < size_t > ( joints.count ( ) ), 0 );

	for ( int32_t pass = 0; pass < joints.count ( ) + 1; pass++ ) {

		for ( int32_t j = 0; j < joints.count ( ); j++ ) {

			int32_t parent = parents [ static_cast < size_t > ( j ) ];

			if ( done [ static_cast < size_t > ( j ) ] || ( parent >= 0 && !done [ static_cast < size_t > ( parent ) ] ) )
				continue;

			int32_t transform = dmx_element_ref ( doc, doc.elements [ static_cast < size_t > ( joints [ static_cast < size_t > ( j ) ] ) ], L"transform" );
			float local [ 3 ] = { };
			float rotation [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

			if ( transform >= 0 ) {

				const dmx_attribute* position = dmx_find ( doc.elements [ static_cast < size_t > ( transform ) ], L"position" );
				const dmx_attribute* orientation = dmx_find ( doc.elements [ static_cast < size_t > ( transform ) ], L"orientation" );

				for ( int32_t k = 0; position && k < 3 && k < position->numbers.count ( ); k++ )
					local [ k ] = static_cast < float > ( position->numbers [ static_cast < size_t > ( k ) ] );

				for ( int32_t k = 0; orientation && k < 4 && k < orientation->numbers.count ( ); k++ )
					rotation [ k ] = static_cast < float > ( orientation->numbers [ static_cast < size_t > ( k ) ] );

			}

			float* world = positions.data ( ) + static_cast < size_t > ( j ) * 3;
			float* world_rotation = rotations.data ( ) + static_cast < size_t > ( j ) * 4;

			if ( parent >= 0 ) {

				const float* parent_world = positions.data ( ) + static_cast < size_t > ( parent ) * 3;
				const float* parent_rotation = rotations.data ( ) + static_cast < size_t > ( parent ) * 4;
				float turned [ 3 ] = { };

				quaternion_rotate ( parent_rotation, local, turned );

				for ( int32_t k = 0; k < 3; k++ )
					world [ k ] = parent_world [ k ] + turned [ k ];

				quaternion_multiply ( parent_rotation, rotation, world_rotation );

			} else {

				for ( int32_t k = 0; k < 3; k++ )
					world [ k ] = local [ k ];

				for ( int32_t k = 0; k < 4; k++ )
					world_rotation [ k ] = rotation [ k ];

			}

			done [ static_cast < size_t > ( j ) ] = 1;

		}

	}

	return true;

}

bool assets::import_from_dmx ( const dmx_document& doc, import_mesh& out ) {

	out = import_mesh ( );

	int32_t model = -1;

	for ( int32_t e = 0; e < doc.elements.count ( ) && model < 0; e++ )
		if ( base::same_text ( doc.elements [ static_cast < size_t > ( e ) ].type.get ( ), L"DmeModel" ) && dmx_find ( doc.elements [ static_cast < size_t > ( e ) ], L"jointList" ) )
			model = e;

	base::list < int32_t > joints;

	if ( dmx_joint_worlds ( doc, model, joints, out.bone_parents, out.bone_positions ) )
		for ( int32_t joint : joints )
			out.bone_names.push ( doc.elements [ static_cast < size_t > ( joint ) ].name );

	for ( int32_t e = 0; e < doc.elements.count ( ); e++ ) {

		const dmx_element& shape = doc.elements [ static_cast < size_t > ( e ) ];

		if ( !base::same_text ( shape.type.get ( ), L"DmeMesh" ) )
			continue;

		int32_t state = dmx_element_ref ( doc, shape, L"bindState" );

		if ( state < 0 )
			state = dmx_element_ref ( doc, shape, L"currentState" );

		if ( state < 0 )
			continue;

		const dmx_element& data = doc.elements [ static_cast < size_t > ( state ) ];
		const dmx_attribute* positions = dmx_find ( data, L"position$0" );
		const dmx_attribute* position_indices = dmx_find ( data, L"position$0Indices" );
		const dmx_attribute* normals = dmx_find ( data, L"normal$0" );
		const dmx_attribute* normal_indices = dmx_find ( data, L"normal$0Indices" );
		const dmx_attribute* uvs = dmx_find ( data, L"texcoord$0" );
		const dmx_attribute* uv_indices = dmx_find ( data, L"texcoord$0Indices" );
		const dmx_attribute* weights = dmx_find ( data, L"blendweights$0" );
		const dmx_attribute* indices = dmx_find ( data, L"blendindices$0" );
		const dmx_attribute* joint_count = dmx_find ( data, L"jointCount" );
		const dmx_attribute* flip = dmx_find ( data, L"flipVCoordinates" );
		int32_t per = joint_count && !joint_count->numbers.empty ( ) ? static_cast < int32_t > ( joint_count->numbers [ 0 ] ) : 0;
		bool flipped = flip && !flip->numbers.empty ( ) && flip->numbers [ 0 ] != 0.0;

		if ( !positions || !position_indices )
			continue;

		int32_t first = import_vertex_count ( out );
		int32_t count = position_indices->numbers.count ( );
		bool has_normals = normals && normal_indices && normal_indices->numbers.count ( ) == count;

		for ( int32_t v = 0; v < count; v++ ) {

			int32_t p = static_cast < int32_t > ( position_indices->numbers [ static_cast < size_t > ( v ) ] );

			if ( p < 0 || p * 3 + 2 >= positions->numbers.count ( ) )
				return false;

			for ( int32_t k = 0; k < 3; k++ )
				out.positions.push ( static_cast < float > ( positions->numbers [ static_cast < size_t > ( p * 3 + k ) ] ) );

			if ( has_normals ) {

				int32_t n = static_cast < int32_t > ( normal_indices->numbers [ static_cast < size_t > ( v ) ] );

				for ( int32_t k = 0; k < 3; k++ )
					out.normals.push ( n >= 0 && n * 3 + 2 < normals->numbers.count ( ) ? static_cast < float > ( normals->numbers [ static_cast < size_t > ( n * 3 + k ) ] ) : 0.0f );

			}

			int32_t t = uv_indices && v < uv_indices->numbers.count ( ) ? static_cast < int32_t > ( uv_indices->numbers [ static_cast < size_t > ( v ) ] ) : -1;
			bool has_uv = uvs && t >= 0 && t * 2 + 1 < uvs->numbers.count ( );
			float u = has_uv ? static_cast < float > ( uvs->numbers [ static_cast < size_t > ( t * 2 ) ] ) : 0.0f;
			float w = has_uv ? static_cast < float > ( uvs->numbers [ static_cast < size_t > ( t * 2 + 1 ) ] ) : 0.0f;

			out.uvs.push ( u );
			out.uvs.push ( flipped ? 1.0f - w : w );

			if ( per > 0 && weights && indices ) {

				for ( int32_t k = 0; k < 4; k++ ) {

					int64_t slot = static_cast < int64_t > ( p ) * per + k;
					bool present = k < per && slot < weights->numbers.count ( ) && slot < indices->numbers.count ( );
					float weight = present ? static_cast < float > ( weights->numbers [ static_cast < size_t > ( slot ) ] ) : 0.0f;

					out.joints.push ( present && weight > 0.0f ? static_cast < int32_t > ( indices->numbers [ static_cast < size_t > ( slot ) ] ) : -1 );
					out.weights.push ( present && weight > 0.0f ? weight : 0.0f );

				}

			}

		}

		const dmx_attribute* sets = dmx_find ( shape, L"faceSets" );

		for ( int32_t s = 0; sets && s < sets->elements.count ( ); s++ ) {

			int32_t set = sets->elements [ static_cast < size_t > ( s ) ];

			if ( set < 0 )
				continue;

			const dmx_attribute* faces = dmx_find ( doc.elements [ static_cast < size_t > ( set ) ], L"faces" );
			base::list < int32_t > polygon;

			for ( int32_t k = 0; faces && k <= faces->numbers.count ( ); k++ ) {

				int32_t value = k < faces->numbers.count ( ) ? static_cast < int32_t > ( faces->numbers [ static_cast < size_t > ( k ) ] ) : -1;

				if ( value >= 0 ) {

					polygon.push ( value );

					continue;

				}

				for ( int32_t c = 1; c + 1 < polygon.count ( ); c++ ) {

					int32_t corners [ 3 ] = { polygon [ 0 ], polygon [ static_cast < size_t > ( c ) ], polygon [ static_cast < size_t > ( c + 1 ) ] };

					for ( int32_t corner : corners )
						if ( corner < count )
							out.triangles.push ( static_cast < uint32_t > ( first + corner ) );

				}

				polygon.clear ( );

			}

		}

	}

	if ( out.normals.count ( ) != out.positions.count ( ) )
		out.normals.clear ( );

	if ( out.joints.count ( ) != import_vertex_count ( out ) * 4 ) {

		out.joints.clear ( );
		out.weights.clear ( );

	}

	out.triangles.resize ( static_cast < size_t > ( out.triangles.count ( ) / 3 * 3 ) );

	return !out.triangles.empty ( );

}