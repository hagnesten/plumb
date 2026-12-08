#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/math/math.h"
#include "base/murmur/murmur.h"
#include "base/strings/strings.h"

const wchar_t* const assets::skeleton_arrays [ 7 ] = { L"m_boneName", L"m_nParent", L"m_boneSphere", L"m_nFlag", L"m_bonePosParent", L"m_boneRotParent", L"m_boneScaleParent" };

int32_t assets::skeleton_node ( const kv3_tree& data ) {

	return tree_child ( data, data.root, L"m_modelSkeleton" );

}

int32_t assets::skeleton_array ( const kv3_tree& data, const wchar_t* key ) {

	return tree_child ( data, skeleton_node ( data ), key );

}

int32_t assets::skeleton_bone_count ( const editable_doc& doc ) {

	int32_t block = editable_doc_block ( doc, "DATA" );

	if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
		return 0;

	const kv3_tree& data = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int32_t names = skeleton_array ( data, L"m_boneName" );

	return names < 0 ? 0 : data.items [ static_cast < size_t > ( names ) ].children.count ( );

}

const wchar_t* assets::skeleton_bone_name ( const editable_doc& doc, int32_t bone ) {

	if ( bone < 0 || bone >= skeleton_bone_count ( doc ) )
		return nullptr;

	const kv3_tree& data = doc.blocks [ static_cast < size_t > ( editable_doc_block ( doc, "DATA" ) ) ].tree;
	int32_t names = skeleton_array ( data, L"m_boneName" );

	return data.items [ static_cast < size_t > ( data.items [ static_cast < size_t > ( names ) ].children [ static_cast < size_t > ( bone ) ] ) ].text.get ( );

}

int32_t assets::skeleton_bone_index ( const editable_doc& doc, const wchar_t* name ) {

	if ( !name || !*name )
		return -1;

	int32_t count = skeleton_bone_count ( doc );

	for ( int32_t i = 0; i < count; i++ ) {

		const wchar_t* candidate = skeleton_bone_name ( doc, i );

		if ( candidate && base::same_text ( candidate, name ) )
			return i;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		const wchar_t* candidate = skeleton_bone_name ( doc, i );

		if ( candidate && base::text_length ( candidate ) == base::text_length ( name ) && base::ends_with_folded ( candidate, name ) )
			return i;

	}

	return -1;

}

int32_t assets::skeleton_parent ( const editable_doc& doc, int32_t bone ) {

	if ( bone < 0 || bone >= skeleton_bone_count ( doc ) )
		return -1;

	const kv3_tree& data = doc.blocks [ static_cast < size_t > ( editable_doc_block ( doc, "DATA" ) ) ].tree;
	int32_t parents = skeleton_array ( data, L"m_nParent" );

	if ( parents < 0 || bone >= data.items [ static_cast < size_t > ( parents ) ].children.count ( ) )
		return -1;

	return static_cast < int32_t > ( data.items [ static_cast < size_t > ( data.items [ static_cast < size_t > ( parents ) ].children [ static_cast < size_t > ( bone ) ] ) ].integer );

}

bool assets::read_bone_local ( const editable_doc& doc, int32_t bone, bone_transform& out ) {

	out = bone_transform ( );

	if ( bone < 0 || bone >= skeleton_bone_count ( doc ) )
		return false;

	const kv3_tree& data = doc.blocks [ static_cast < size_t > ( editable_doc_block ( doc, "DATA" ) ) ].tree;

	auto number = [ & ] ( int32_t item ) {

		const kv3_item& value = data.items [ static_cast < size_t > ( item ) ];

		return static_cast < float > ( value.kind == kv3_kind::REAL ? value.real : static_cast < double > ( value.integer ) );

	};

	auto element = [ & ] ( const wchar_t* key ) {

		int32_t list = skeleton_array ( data, key );

		return list >= 0 && bone < data.items [ static_cast < size_t > ( list ) ].children.count ( ) ? data.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( bone ) ] : -1;

	};

	int32_t position = element ( L"m_bonePosParent" );
	int32_t rotation = element ( L"m_boneRotParent" );
	int32_t scale = element ( L"m_boneScaleParent" );

	for ( int32_t k = 0; position >= 0 && k < 3 && k < data.items [ static_cast < size_t > ( position ) ].children.count ( ); k++ )
		out.position [ k ] = number ( data.items [ static_cast < size_t > ( position ) ].children [ static_cast < size_t > ( k ) ] );

	for ( int32_t k = 0; rotation >= 0 && k < 4 && k < data.items [ static_cast < size_t > ( rotation ) ].children.count ( ); k++ )
		out.rotation [ k ] = number ( data.items [ static_cast < size_t > ( rotation ) ].children [ static_cast < size_t > ( k ) ] );

	if ( scale >= 0 )
		out.scale = number ( scale );

	return true;

}

void assets::write_bone_local ( editable_doc& doc, int32_t bone, const bone_transform& value ) {

	if ( bone < 0 || bone >= skeleton_bone_count ( doc ) )
		return;

	int32_t block = editable_doc_block ( doc, "DATA" );
	kv3_tree& data = doc.blocks [ static_cast < size_t > ( block ) ].tree;

	auto element = [ & ] ( const wchar_t* key ) {

		int32_t list = skeleton_array ( data, key );

		return list >= 0 && bone < data.items [ static_cast < size_t > ( list ) ].children.count ( ) ? data.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( bone ) ] : -1;

	};

	int32_t position = element ( L"m_bonePosParent" );
	int32_t rotation = element ( L"m_boneRotParent" );
	int32_t scale = element ( L"m_boneScaleParent" );

	for ( int32_t k = 0; position >= 0 && k < 3 && k < data.items [ static_cast < size_t > ( position ) ].children.count ( ); k++ )
		tree_set_number ( data, data.items [ static_cast < size_t > ( position ) ].children [ static_cast < size_t > ( k ) ], value.position [ k ] );

	for ( int32_t k = 0; rotation >= 0 && k < 4 && k < data.items [ static_cast < size_t > ( rotation ) ].children.count ( ); k++ )
		tree_set_number ( data, data.items [ static_cast < size_t > ( rotation ) ].children [ static_cast < size_t > ( k ) ], value.rotation [ k ] );

	if ( scale >= 0 )
		tree_set_number ( data, scale, value.scale );

	doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

}

void assets::quaternion_multiply ( const float* a, const float* b, float* out ) {

	float x = a [ 3 ] * b [ 0 ] + a [ 0 ] * b [ 3 ] + a [ 1 ] * b [ 2 ] - a [ 2 ] * b [ 1 ];
	float y = a [ 3 ] * b [ 1 ] - a [ 0 ] * b [ 2 ] + a [ 1 ] * b [ 3 ] + a [ 2 ] * b [ 0 ];
	float z = a [ 3 ] * b [ 2 ] + a [ 0 ] * b [ 1 ] - a [ 1 ] * b [ 0 ] + a [ 2 ] * b [ 3 ];
	float w = a [ 3 ] * b [ 3 ] - a [ 0 ] * b [ 0 ] - a [ 1 ] * b [ 1 ] - a [ 2 ] * b [ 2 ];

	out [ 0 ] = x;
	out [ 1 ] = y;
	out [ 2 ] = z;
	out [ 3 ] = w;

}

void assets::quaternion_rotate ( const float* q, const float* v, float* out ) {

	float matrix [ 12 ];
	bone_transform turn;

	for ( int32_t k = 0; k < 4; k++ )
		turn.rotation [ k ] = q [ k ];

	transform_to_matrix ( turn, matrix );

	for ( int32_t r = 0; r < 3; r++ )
		out [ r ] = matrix [ r * 4 ] * v [ 0 ] + matrix [ r * 4 + 1 ] * v [ 1 ] + matrix [ r * 4 + 2 ] * v [ 2 ];

}

void assets::euler_to_quaternion ( const float* degrees, float* out ) {

	float x [ 4 ] = { math::sin ( degrees [ 0 ] * 0.00872664626f ), 0.0f, 0.0f, math::cos ( degrees [ 0 ] * 0.00872664626f ) };
	float y [ 4 ] = { 0.0f, math::sin ( degrees [ 1 ] * 0.00872664626f ), 0.0f, math::cos ( degrees [ 1 ] * 0.00872664626f ) };
	float z [ 4 ] = { 0.0f, 0.0f, math::sin ( degrees [ 2 ] * 0.00872664626f ), math::cos ( degrees [ 2 ] * 0.00872664626f ) };
	float zy [ 4 ];

	quaternion_multiply ( z, y, zy );
	quaternion_multiply ( zy, x, out );

}

void assets::quaternion_to_euler ( const float* q, float* degrees ) {

	float x = q [ 0 ];
	float y = q [ 1 ];
	float z = q [ 2 ];
	float w = q [ 3 ];
	float pitch = 2.0f * ( w * y - z * x );

	pitch = pitch > 1.0f ? 1.0f : pitch < -1.0f ? -1.0f : pitch;
	degrees [ 0 ] = math::atan2 ( 2.0f * ( w * x + y * z ), 1.0f - 2.0f * ( x * x + y * y ) ) * 57.2957795f;
	degrees [ 1 ] = math::asin ( pitch ) * 57.2957795f;
	degrees [ 2 ] = math::atan2 ( 2.0f * ( w * z + x * y ), 1.0f - 2.0f * ( y * y + z * z ) ) * 57.2957795f;

}

void assets::transform_to_matrix ( const bone_transform& value, float* out ) {

	float x = value.rotation [ 0 ];
	float y = value.rotation [ 1 ];
	float z = value.rotation [ 2 ];
	float w = value.rotation [ 3 ];
	float s = value.scale;

	out [ 0 ] = ( 1.0f - 2.0f * ( y * y + z * z ) ) * s;
	out [ 1 ] = ( 2.0f * ( x * y - w * z ) ) * s;
	out [ 2 ] = ( 2.0f * ( x * z + w * y ) ) * s;
	out [ 3 ] = value.position [ 0 ];
	out [ 4 ] = ( 2.0f * ( x * y + w * z ) ) * s;
	out [ 5 ] = ( 1.0f - 2.0f * ( x * x + z * z ) ) * s;
	out [ 6 ] = ( 2.0f * ( y * z - w * x ) ) * s;
	out [ 7 ] = value.position [ 1 ];
	out [ 8 ] = ( 2.0f * ( x * z - w * y ) ) * s;
	out [ 9 ] = ( 2.0f * ( y * z + w * x ) ) * s;
	out [ 10 ] = ( 1.0f - 2.0f * ( x * x + y * y ) ) * s;
	out [ 11 ] = value.position [ 2 ];

}

void assets::matrix_multiply ( const float* a, const float* b, float* out ) {

	float made [ 12 ];

	for ( int32_t r = 0; r < 3; r++ ) {

		for ( int32_t c = 0; c < 4; c++ )
			made [ r * 4 + c ] = a [ r * 4 ] * b [ c ] + a [ r * 4 + 1 ] * b [ 4 + c ] + a [ r * 4 + 2 ] * b [ 8 + c ];

		made [ r * 4 + 3 ] += a [ r * 4 + 3 ];

	}

	for ( int32_t k = 0; k < 12; k++ )
		out [ k ] = made [ k ];

}

bool assets::matrix_invert ( const float* m, float* out ) {

	float a = m [ 0 ], b = m [ 1 ], c = m [ 2 ];
	float d = m [ 4 ], e = m [ 5 ], f = m [ 6 ];
	float g = m [ 8 ], h = m [ 9 ], i = m [ 10 ];
	float co0 = e * i - f * h;
	float co1 = f * g - d * i;
	float co2 = d * h - e * g;
	float determinant = a * co0 + b * co1 + c * co2;

	if ( math::abs ( determinant ) < 1e-12f )
		return false;

	float inverse = 1.0f / determinant;
	float made [ 12 ];

	made [ 0 ] = co0 * inverse;
	made [ 1 ] = ( c * h - b * i ) * inverse;
	made [ 2 ] = ( b * f - c * e ) * inverse;
	made [ 4 ] = co1 * inverse;
	made [ 5 ] = ( a * i - c * g ) * inverse;
	made [ 6 ] = ( c * d - a * f ) * inverse;
	made [ 8 ] = co2 * inverse;
	made [ 9 ] = ( b * g - a * h ) * inverse;
	made [ 10 ] = ( a * e - b * d ) * inverse;

	for ( int32_t r = 0; r < 3; r++ )
		made [ r * 4 + 3 ] = -( made [ r * 4 ] * m [ 3 ] + made [ r * 4 + 1 ] * m [ 7 ] + made [ r * 4 + 2 ] * m [ 11 ] );

	for ( int32_t k = 0; k < 12; k++ )
		out [ k ] = made [ k ];

	return true;

}

void assets::matrix_to_transform ( const float* m, bone_transform& out ) {

	float scale = math::sqrt ( m [ 0 ] * m [ 0 ] + m [ 4 ] * m [ 4 ] + m [ 8 ] * m [ 8 ] );

	if ( scale < 1e-12f )
		scale = 1.0f;

	float r [ 9 ];

	for ( int32_t row = 0; row < 3; row++ )
		for ( int32_t c = 0; c < 3; c++ )
			r [ row * 3 + c ] = m [ row * 4 + c ] / scale;

	float trace = r [ 0 ] + r [ 4 ] + r [ 8 ];
	float q [ 4 ];

	if ( trace > 0.0f ) {

		float s = math::sqrt ( trace + 1.0f ) * 2.0f;

		q [ 3 ] = 0.25f * s;
		q [ 0 ] = ( r [ 7 ] - r [ 5 ] ) / s;
		q [ 1 ] = ( r [ 2 ] - r [ 6 ] ) / s;
		q [ 2 ] = ( r [ 3 ] - r [ 1 ] ) / s;

	} else if ( r [ 0 ] > r [ 4 ] && r [ 0 ] > r [ 8 ] ) {

		float s = math::sqrt ( 1.0f + r [ 0 ] - r [ 4 ] - r [ 8 ] ) * 2.0f;

		q [ 3 ] = ( r [ 7 ] - r [ 5 ] ) / s;
		q [ 0 ] = 0.25f * s;
		q [ 1 ] = ( r [ 1 ] + r [ 3 ] ) / s;
		q [ 2 ] = ( r [ 2 ] + r [ 6 ] ) / s;

	} else if ( r [ 4 ] > r [ 8 ] ) {

		float s = math::sqrt ( 1.0f + r [ 4 ] - r [ 0 ] - r [ 8 ] ) * 2.0f;

		q [ 3 ] = ( r [ 2 ] - r [ 6 ] ) / s;
		q [ 0 ] = ( r [ 1 ] + r [ 3 ] ) / s;
		q [ 1 ] = 0.25f * s;
		q [ 2 ] = ( r [ 5 ] + r [ 7 ] ) / s;

	} else {

		float s = math::sqrt ( 1.0f + r [ 8 ] - r [ 0 ] - r [ 4 ] ) * 2.0f;

		q [ 3 ] = ( r [ 3 ] - r [ 1 ] ) / s;
		q [ 0 ] = ( r [ 2 ] + r [ 6 ] ) / s;
		q [ 1 ] = ( r [ 5 ] + r [ 7 ] ) / s;
		q [ 2 ] = 0.25f * s;

	}

	float length = math::sqrt ( q [ 0 ] * q [ 0 ] + q [ 1 ] * q [ 1 ] + q [ 2 ] * q [ 2 ] + q [ 3 ] * q [ 3 ] );

	for ( int32_t k = 0; k < 4; k++ )
		out.rotation [ k ] = q [ k ] / ( length > 0.0f ? length : 1.0f );

	out.position [ 0 ] = m [ 3 ];
	out.position [ 1 ] = m [ 7 ];
	out.position [ 2 ] = m [ 11 ];
	out.scale = scale;

}

bool assets::bone_world ( const editable_doc& doc, int32_t bone, float* out ) {

	int32_t chain [ 1024 ];
	int32_t length = 0;

	for ( int32_t at = bone; at >= 0 && length < 1024; at = skeleton_parent ( doc, at ) )
		chain [ length++ ] = at;

	if ( length == 0 || length >= 1024 )
		return false;

	for ( int32_t k = 0; k < 12; k++ )
		out [ k ] = k % 5 == 0 ? 1.0f : 0.0f;

	for ( int32_t i = length - 1; i >= 0; i-- ) {

		bone_transform local;
		float matrix [ 12 ];

		if ( !read_bone_local ( doc, chain [ i ], local ) )
			return false;

		transform_to_matrix ( local, matrix );
		matrix_multiply ( out, matrix, out );

	}

	return true;

}

bool assets::is_descendant ( const editable_doc& doc, int32_t bone, int32_t ancestor ) {

	int32_t steps = 0;

	for ( int32_t at = skeleton_parent ( doc, bone ); at >= 0 && steps < 1024; at = skeleton_parent ( doc, at ), steps++ )
		if ( at == ancestor )
			return true;

	return false;

}

bool assets::is_bone_reference ( const kv3_tree& tree, int32_t item ) {

	const kv3_item& value = tree.items [ static_cast < size_t > ( item ) ];

	if ( value.kind != kv3_kind::STRING || value.parent < 0 )
		return false;

	const kv3_item& parent = tree.items [ static_cast < size_t > ( value.parent ) ];
	const wchar_t* key = value.keyed ? value.key.get ( ) : ( parent.keyed ? parent.key.get ( ) : L"" );
	const wchar_t* names [ 6 ] = { L"m_boneName", L"m_parentName", L"m_sBoneName", L"m_boneNames", L"m_influenceNames", L"m_szElementNameArray" };

	for ( const wchar_t* name : names )
		if ( base::same_text ( key, name ) )
			return true;

	if ( value.keyed && base::same_text ( key, L"m_name" ) && !parent.keyed && parent.parent >= 0 ) {

		const kv3_item& list = tree.items [ static_cast < size_t > ( parent.parent ) ];

		return list.keyed && base::same_text ( list.key.get ( ), L"m_boneArray" );

	}

	return false;

}

int32_t assets::rename_bone ( editable_doc& doc, const wchar_t* from, const wchar_t* to ) {

	if ( !from || !to || !*to || skeleton_bone_index ( doc, from ) < 0 || skeleton_bone_index ( doc, to ) >= 0 )
		return -1;

	int32_t changed = 0;
	uint32_t old_hash = base::murmur2_lower ( from, base::murmur_seed );
	uint32_t new_hash = base::murmur2_lower ( to, base::murmur_seed );

	for ( editable_block& block : doc.blocks ) {

		if ( !block.structured )
			continue;

		kv3_tree& tree = block.tree;
		int32_t block_changed = 0;

		for ( int32_t i = 0; i < tree.items.count ( ); i++ ) {

			const kv3_item& item = tree.items [ static_cast < size_t > ( i ) ];

			if ( !item.alive || item.kind != kv3_kind::STRING || !base::same_text ( item.text.get ( ), from ) || !is_bone_reference ( tree, i ) )
				continue;

			tree_set_string ( tree, i, to );
			block_changed++;

		}

		int32_t names = tree_child ( tree, tree.root, L"m_boneNames" );
		int32_t hashes = tree_child ( tree, tree.root, L"m_bonesHash" );

		for ( int32_t k = 0; names >= 0 && hashes >= 0 && k < tree.items [ static_cast < size_t > ( names ) ].children.count ( ) && k < tree.items [ static_cast < size_t > ( hashes ) ].children.count ( ); k++ ) {

			const kv3_item& name = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( names ) ].children [ static_cast < size_t > ( k ) ] ) ];
			int32_t hash = tree.items [ static_cast < size_t > ( hashes ) ].children [ static_cast < size_t > ( k ) ];

			if ( base::same_text ( name.text.get ( ), to ) && static_cast < uint32_t > ( tree.items [ static_cast < size_t > ( hash ) ].integer ) == old_hash ) {

				tree_set_number ( tree, hash, static_cast < double > ( new_hash ) );
				block_changed++;

			}

		}

		if ( block_changed ) {

			block.changed = true;
			changed += block_changed;

		}

	}

	return changed;

}

bool assets::add_bone ( editable_doc& doc, const wchar_t* name, const wchar_t* parent, const bone_transform& local ) {

	int32_t count = skeleton_bone_count ( doc );
	int32_t parent_index = parent && *parent ? skeleton_bone_index ( doc, parent ) : -1;

	if ( count <= 0 || !name || !*name || skeleton_bone_index ( doc, name ) >= 0 || ( parent && *parent && parent_index < 0 ) )
		return false;

	int32_t block = editable_doc_block ( doc, "DATA" );
	kv3_tree& data = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int64_t flag = 0;
	int32_t flags = skeleton_array ( data, L"m_nFlag" );

	if ( flags >= 0 && parent_index >= 0 && parent_index < data.items [ static_cast < size_t > ( flags ) ].children.count ( ) )
		flag = data.items [ static_cast < size_t > ( data.items [ static_cast < size_t > ( flags ) ].children [ static_cast < size_t > ( parent_index ) ] ) ].integer;

	for ( const wchar_t* key : skeleton_arrays ) {

		int32_t list = skeleton_array ( data, key );

		if ( list < 0 || data.items [ static_cast < size_t > ( list ) ].children.count ( ) != count )
			continue;

		int32_t source = data.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( count - 1 ) ];
		int32_t made = tree_clone ( data, source, data, list, -1 );

		if ( made < 0 )
			return false;

		if ( base::same_text ( key, L"m_boneName" ) )
			tree_set_string ( data, made, name );
		else if ( base::same_text ( key, L"m_nParent" ) )
			tree_set_number ( data, made, parent_index );
		else if ( base::same_text ( key, L"m_nFlag" ) )
			tree_set_number ( data, made, static_cast < double > ( flag ) );
		else if ( base::same_text ( key, L"m_boneSphere" ) ) {

			for ( int32_t child : data.items [ static_cast < size_t > ( made ) ].children )
				tree_set_number ( data, child, 0.0 );

		}

	}

	doc.blocks [ static_cast < size_t > ( block ) ].changed = true;
	write_bone_local ( doc, count, local );

	return skeleton_bone_count ( doc ) == count + 1;

}

bool assets::reparent_bone ( editable_doc& doc, const wchar_t* name, const wchar_t* parent ) {

	int32_t bone = skeleton_bone_index ( doc, name );
	int32_t target = parent && *parent ? skeleton_bone_index ( doc, parent ) : -1;

	if ( bone < 0 || ( parent && *parent && target < 0 ) || target == bone || ( target >= 0 && ( target > bone || is_descendant ( doc, target, bone ) ) ) )
		return false;

	float world [ 12 ];
	float parent_world [ 12 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
	float inverse [ 12 ];
	float local [ 12 ];

	if ( !bone_world ( doc, bone, world ) || ( target >= 0 && !bone_world ( doc, target, parent_world ) ) || !matrix_invert ( parent_world, inverse ) )
		return false;

	matrix_multiply ( inverse, world, local );

	bone_transform made;

	matrix_to_transform ( local, made );

	int32_t block = editable_doc_block ( doc, "DATA" );
	kv3_tree& data = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int32_t parents = skeleton_array ( data, L"m_nParent" );

	tree_set_number ( data, data.items [ static_cast < size_t > ( parents ) ].children [ static_cast < size_t > ( bone ) ], target );
	write_bone_local ( doc, bone, made );

	const wchar_t* parent_name = target >= 0 ? skeleton_bone_name ( doc, target ) : L"";
	base::text kept ( parent_name );

	for ( editable_block& other : doc.blocks ) {

		if ( !other.structured )
			continue;

		kv3_tree& tree = other.tree;

		for ( int32_t i = 0; i < tree.items.count ( ); i++ ) {

			const kv3_item& item = tree.items [ static_cast < size_t > ( i ) ];

			if ( !item.alive || item.kind != kv3_kind::STRING || !item.keyed || !base::same_text ( item.key.get ( ), L"m_boneName" ) || !base::same_text ( item.text.get ( ), name ) || item.parent < 0 )
				continue;

			int32_t parent_item = tree_child ( tree, item.parent, L"m_parentName" );

			if ( parent_item >= 0 ) {

				tree_set_string ( tree, parent_item, kept.get ( ) );
				other.changed = true;

			}

		}

	}

	return true;

}

const wchar_t* assets::bone_removal_blocker ( const editable_doc& doc, const wchar_t* name ) {

	int32_t bone = skeleton_bone_index ( doc, name );

	if ( bone < 0 )
		return L"there is no bone with that name";

	if ( skeleton_bone_count ( doc ) <= 1 )
		return L"the last bone cannot be removed";

	int32_t block = editable_doc_block ( doc, "DATA" );
	const kv3_tree& data = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int32_t remap = tree_child ( data, data.root, L"m_remappingTable" );

	for ( int32_t i = 0; remap >= 0 && i < data.items [ static_cast < size_t > ( remap ) ].children.count ( ); i++ )
		if ( data.items [ static_cast < size_t > ( data.items [ static_cast < size_t > ( remap ) ].children [ static_cast < size_t > ( i ) ] ) ].integer == bone )
			return L"vertices are skinned to it";

	for ( const editable_block& other : doc.blocks ) {

		if ( !other.structured )
			continue;

		const kv3_tree& tree = other.tree;

		for ( int32_t i = 0; i < tree.items.count ( ); i++ ) {

			const kv3_item& item = tree.items [ static_cast < size_t > ( i ) ];

			if ( !item.alive || item.kind != kv3_kind::STRING || !base::same_text ( item.text.get ( ), name ) || !is_bone_reference ( tree, i ) )
				continue;

			const kv3_item& parent = tree.items [ static_cast < size_t > ( item.parent ) ];
			const wchar_t* key = item.keyed ? item.key.get ( ) : ( parent.keyed ? parent.key.get ( ) : L"" );

			if ( base::same_text ( key, L"m_sBoneName" ) )
				return L"a hitbox is on it";

			if ( base::same_text ( key, L"m_influenceNames" ) )
				return L"an attachment follows it";

			if ( base::same_text ( key, L"m_boneNames" ) )
				return L"a physics body is on it";

			if ( base::same_text ( key, L"m_boneName" ) && &other != &doc.blocks [ static_cast < size_t > ( block ) ] )
				return L"a mesh lists it in its skeleton";

		}

	}

	return nullptr;

}

bool assets::remove_bone ( editable_doc& doc, const wchar_t* name ) {

	if ( bone_removal_blocker ( doc, name ) )
		return false;

	int32_t bone = skeleton_bone_index ( doc, name );
	int32_t count = skeleton_bone_count ( doc );
	int32_t grand = skeleton_parent ( doc, bone );
	base::list < bone_transform > moved;
	base::list < int32_t > children;

	for ( int32_t i = bone + 1; i < count; i++ ) {

		if ( skeleton_parent ( doc, i ) != bone )
			continue;

		float world [ 12 ];
		float parent_world [ 12 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
		float inverse [ 12 ];
		float local [ 12 ];

		if ( !bone_world ( doc, i, world ) || ( grand >= 0 && !bone_world ( doc, grand, parent_world ) ) || !matrix_invert ( parent_world, inverse ) )
			return false;

		matrix_multiply ( inverse, world, local );
		matrix_to_transform ( local, moved.emplace ( ) );
		children.push ( i );

	}

	for ( int32_t c = 0; c < children.count ( ); c++ )
		write_bone_local ( doc, children [ static_cast < size_t > ( c ) ], moved [ static_cast < size_t > ( c ) ] );

	int32_t block = editable_doc_block ( doc, "DATA" );
	kv3_tree& data = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int32_t parents = skeleton_array ( data, L"m_nParent" );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t item = data.items [ static_cast < size_t > ( parents ) ].children [ static_cast < size_t > ( i ) ];
		int64_t value = data.items [ static_cast < size_t > ( item ) ].integer;

		if ( value == bone )
			tree_set_number ( data, item, grand );
		else if ( value > bone )
			tree_set_number ( data, item, static_cast < double > ( value - 1 ) );

	}

	for ( const wchar_t* key : skeleton_arrays ) {

		int32_t list = skeleton_array ( data, key );

		if ( list >= 0 && bone < data.items [ static_cast < size_t > ( list ) ].children.count ( ) )
			tree_remove ( data, data.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( bone ) ] );

	}

	int32_t remap = tree_child ( data, data.root, L"m_remappingTable" );

	for ( int32_t i = 0; remap >= 0 && i < data.items [ static_cast < size_t > ( remap ) ].children.count ( ); i++ ) {

		int32_t item = data.items [ static_cast < size_t > ( remap ) ].children [ static_cast < size_t > ( i ) ];

		if ( data.items [ static_cast < size_t > ( item ) ].integer > bone )
			tree_set_number ( data, item, static_cast < double > ( data.items [ static_cast < size_t > ( item ) ].integer - 1 ) );

	}

	doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

	return skeleton_bone_count ( doc ) == count - 1;

}

int32_t assets::update_inverse_binds ( editable_doc& doc, int32_t bone ) {

	int32_t updated = 0;
	int32_t count = skeleton_bone_count ( doc );

	for ( editable_block& other : doc.blocks ) {

		if ( !other.structured )
			continue;

		kv3_tree& tree = other.tree;

		for ( int32_t i = 0; i < tree.items.count ( ); i++ ) {

			const kv3_item& item = tree.items [ static_cast < size_t > ( i ) ];

			if ( !item.alive || item.kind != kv3_kind::STRING || !item.keyed || !base::same_text ( item.key.get ( ), L"m_boneName" ) || item.parent < 0 )
				continue;

			int32_t index = skeleton_bone_index ( doc, item.text.get ( ) );
			int32_t inverse_item = tree_child ( tree, item.parent, L"m_invBindPose" );

			if ( index < 0 || index >= count || inverse_item < 0 || ( index != bone && !is_descendant ( doc, index, bone ) ) || tree.items [ static_cast < size_t > ( inverse_item ) ].children.count ( ) < 12 )
				continue;

			float world [ 12 ];
			float inverse [ 12 ];

			if ( !bone_world ( doc, index, world ) || !matrix_invert ( world, inverse ) )
				continue;

			for ( int32_t k = 0; k < 12; k++ )
				tree_set_number ( tree, tree.items [ static_cast < size_t > ( inverse_item ) ].children [ static_cast < size_t > ( k ) ], inverse [ k ] );

			other.changed = true;
			updated++;

		}

	}

	return updated;

}

bool assets::set_bind_pose ( editable_doc& doc, const wchar_t* name, const bone_transform& local ) {

	int32_t bone = skeleton_bone_index ( doc, name );

	if ( bone < 0 )
		return false;

	write_bone_local ( doc, bone, local );
	update_inverse_binds ( doc, bone );

	return true;

}

void assets::check_skeleton ( const editable_doc& doc, skeleton_check& out ) {

	out = skeleton_check ( );

	for ( const editable_block& other : doc.blocks ) {

		if ( !other.structured )
			continue;

		const kv3_tree& tree = other.tree;

		for ( int32_t i = 0; i < tree.items.count ( ); i++ ) {

			const kv3_item& item = tree.items [ static_cast < size_t > ( i ) ];

			if ( !item.alive || item.kind != kv3_kind::STRING || !item.keyed || !base::same_text ( item.key.get ( ), L"m_boneName" ) || item.parent < 0 )
				continue;

			int32_t inverse_item = tree_child ( tree, item.parent, L"m_invBindPose" );
			int32_t index = skeleton_bone_index ( doc, item.text.get ( ) );

			if ( inverse_item < 0 || index < 0 || tree.items [ static_cast < size_t > ( inverse_item ) ].children.count ( ) < 12 )
				continue;

			float world [ 12 ];
			float stored [ 12 ];
			float product [ 12 ];
			bool same = bone_world ( doc, index, world );

			for ( int32_t k = 0; k < 12; k++ ) {

				const kv3_item& value = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( inverse_item ) ].children [ static_cast < size_t > ( k ) ] ) ];

				stored [ k ] = static_cast < float > ( value.kind == kv3_kind::REAL ? value.real : static_cast < double > ( value.integer ) );

			}

			matrix_multiply ( stored, world, product );

			for ( int32_t k = 0; same && k < 12; k++ ) {

				float expected = k % 5 == 0 ? 1.0f : 0.0f;
				float tolerance = k % 4 == 3 ? 0.01f : 0.001f;

				same = math::abs ( product [ k ] - expected ) < tolerance;

			}

			out.mesh_bones++;
			out.matching += same ? 1 : 0;

		}

		int32_t names = tree_child ( tree, tree.root, L"m_boneNames" );
		int32_t hashes = tree_child ( tree, tree.root, L"m_bonesHash" );

		for ( int32_t k = 0; names >= 0 && hashes >= 0 && k < tree.items [ static_cast < size_t > ( names ) ].children.count ( ) && k < tree.items [ static_cast < size_t > ( hashes ) ].children.count ( ); k++ ) {

			const kv3_item& name = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( names ) ].children [ static_cast < size_t > ( k ) ] ) ];
			const kv3_item& hash = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( hashes ) ].children [ static_cast < size_t > ( k ) ] ) ];

			out.hashed++;
			out.hash_matching += static_cast < uint32_t > ( hash.integer ) == base::murmur2_lower ( name.text.get ( ), base::murmur_seed ) ? 1 : 0;

		}

	}

}

int32_t assets::attachment_node ( const kv3_tree& tree, const wchar_t* name ) {

	int32_t list = tree_child ( tree, tree.root, L"m_attachments" );

	for ( int32_t i = 0; list >= 0 && i < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); i++ ) {

		int32_t entry = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ];
		const wchar_t* key = tree_string ( tree, entry, L"key" );

		if ( key && base::same_text ( key, name ) )
			return tree_child ( tree, entry, L"value" );

	}

	return -1;

}

bool assets::find_attachment ( const editable_doc& doc, const wchar_t* name, int32_t& block, int32_t& node ) {

	for ( int32_t b = 0; b < doc.blocks.count ( ); b++ ) {

		if ( !doc.blocks [ static_cast < size_t > ( b ) ].structured )
			continue;

		int32_t found = attachment_node ( doc.blocks [ static_cast < size_t > ( b ) ].tree, name );

		if ( found >= 0 ) {

			block = b;
			node = found;

			return true;

		}

	}

	return false;

}

bool assets::add_attachment ( editable_doc& doc, const wchar_t* name, const wchar_t* bone, const float* offset ) {

	int32_t block = -1;
	int32_t node = -1;

	if ( !name || !*name || skeleton_bone_index ( doc, bone ) < 0 || find_attachment ( doc, name, block, node ) )
		return false;

	for ( int32_t b = 0; b < doc.blocks.count ( ); b++ ) {

		editable_block& other = doc.blocks [ static_cast < size_t > ( b ) ];

		if ( !other.structured )
			continue;

		kv3_tree& tree = other.tree;
		int32_t list = tree_child ( tree, tree.root, L"m_attachments" );

		if ( list < 0 || tree.items [ static_cast < size_t > ( list ) ].children.count ( ) == 0 )
			continue;

		int32_t made = tree_clone ( tree, tree.items [ static_cast < size_t > ( list ) ].children [ 0 ], tree, list, -1 );
		int32_t key = tree_child ( tree, made, L"key" );
		int32_t value = tree_child ( tree, made, L"value" );

		if ( key < 0 || value < 0 )
			return false;

		tree_set_string ( tree, key, name );

		int32_t own_name = tree_child ( tree, value, L"m_name" );
		int32_t influences = tree_child ( tree, value, L"m_influenceNames" );
		int32_t rotations = tree_child ( tree, value, L"m_vInfluenceRotations" );
		int32_t offsets = tree_child ( tree, value, L"m_vInfluenceOffsets" );
		int32_t weights = tree_child ( tree, value, L"m_influenceWeights" );
		int32_t roots = tree_child ( tree, value, L"m_bInfluenceRootTransform" );
		int32_t count = tree_child ( tree, value, L"m_nInfluences" );

		if ( own_name >= 0 )
			tree_set_string ( tree, own_name, name );

		for ( int32_t k = 0; influences >= 0 && k < tree.items [ static_cast < size_t > ( influences ) ].children.count ( ); k++ )
			tree_set_string ( tree, tree.items [ static_cast < size_t > ( influences ) ].children [ static_cast < size_t > ( k ) ], k == 0 ? bone : L"" );

		for ( int32_t k = 0; rotations >= 0 && k < tree.items [ static_cast < size_t > ( rotations ) ].children.count ( ); k++ ) {

			int32_t quaternion = tree.items [ static_cast < size_t > ( rotations ) ].children [ static_cast < size_t > ( k ) ];

			for ( int32_t c = 0; c < tree.items [ static_cast < size_t > ( quaternion ) ].children.count ( ); c++ )
				tree_set_number ( tree, tree.items [ static_cast < size_t > ( quaternion ) ].children [ static_cast < size_t > ( c ) ], c == 3 ? 1.0 : 0.0 );

		}

		for ( int32_t k = 0; offsets >= 0 && k < tree.items [ static_cast < size_t > ( offsets ) ].children.count ( ); k++ ) {

			int32_t vector = tree.items [ static_cast < size_t > ( offsets ) ].children [ static_cast < size_t > ( k ) ];

			for ( int32_t c = 0; c < tree.items [ static_cast < size_t > ( vector ) ].children.count ( ) && c < 3; c++ )
				tree_set_number ( tree, tree.items [ static_cast < size_t > ( vector ) ].children [ static_cast < size_t > ( c ) ], k == 0 ? offset [ c ] : 0.0 );

		}

		for ( int32_t k = 0; weights >= 0 && k < tree.items [ static_cast < size_t > ( weights ) ].children.count ( ); k++ )
			tree_set_number ( tree, tree.items [ static_cast < size_t > ( weights ) ].children [ static_cast < size_t > ( k ) ], k == 0 ? 1.0 : 0.0 );

		for ( int32_t k = 0; roots >= 0 && k < tree.items [ static_cast < size_t > ( roots ) ].children.count ( ); k++ )
			tree_set_bool ( tree, tree.items [ static_cast < size_t > ( roots ) ].children [ static_cast < size_t > ( k ) ], false );

		if ( count >= 0 )
			tree_set_number ( tree, count, 1.0 );

		other.changed = true;

		return true;

	}

	return false;

}

bool assets::move_attachment ( editable_doc& doc, const wchar_t* name, const float* offset ) {

	int32_t block = -1;
	int32_t node = -1;

	if ( !find_attachment ( doc, name, block, node ) )
		return false;

	kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int32_t offsets = tree_child ( tree, node, L"m_vInfluenceOffsets" );

	if ( offsets < 0 || tree.items [ static_cast < size_t > ( offsets ) ].children.count ( ) == 0 )
		return false;

	int32_t vector = tree.items [ static_cast < size_t > ( offsets ) ].children [ 0 ];

	for ( int32_t c = 0; c < tree.items [ static_cast < size_t > ( vector ) ].children.count ( ) && c < 3; c++ )
		tree_set_number ( tree, tree.items [ static_cast < size_t > ( vector ) ].children [ static_cast < size_t > ( c ) ], offset [ c ] );

	doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

	return true;

}