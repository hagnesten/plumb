#pragma once

#include "assets/editable_doc/editable_doc.h"

namespace assets {

	struct bone_transform {

		float position [ 3 ] = { };
		float rotation [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float scale = 1.0f;

	};

	struct skeleton_check {

		int32_t mesh_bones = 0;
		int32_t matching = 0;
		int32_t hashed = 0;
		int32_t hash_matching = 0;

	};

	extern const wchar_t* const skeleton_arrays [ 7 ];

	int32_t skeleton_node ( const kv3_tree& data );

	int32_t skeleton_array ( const kv3_tree& data, const wchar_t* key );

	int32_t skeleton_bone_count ( const editable_doc& doc );

	int32_t skeleton_bone_index ( const editable_doc& doc, const wchar_t* name );

	const wchar_t* skeleton_bone_name ( const editable_doc& doc, int32_t bone );

	int32_t skeleton_parent ( const editable_doc& doc, int32_t bone );

	bool read_bone_local ( const editable_doc& doc, int32_t bone, bone_transform& out );

	void write_bone_local ( editable_doc& doc, int32_t bone, const bone_transform& value );

	void quaternion_multiply ( const float* a, const float* b, float* out );

	void quaternion_rotate ( const float* q, const float* v, float* out );

	void euler_to_quaternion ( const float* degrees, float* out );

	void quaternion_to_euler ( const float* q, float* degrees );

	void transform_to_matrix ( const bone_transform& value, float* out );

	void matrix_multiply ( const float* a, const float* b, float* out );

	bool matrix_invert ( const float* m, float* out );

	void matrix_to_transform ( const float* m, bone_transform& out );

	bool bone_world ( const editable_doc& doc, int32_t bone, float* out );

	bool is_descendant ( const editable_doc& doc, int32_t bone, int32_t ancestor );

	bool is_bone_reference ( const kv3_tree& tree, int32_t item );

	int32_t rename_bone ( editable_doc& doc, const wchar_t* from, const wchar_t* to );

	bool add_bone ( editable_doc& doc, const wchar_t* name, const wchar_t* parent, const bone_transform& local );

	bool reparent_bone ( editable_doc& doc, const wchar_t* name, const wchar_t* parent );

	const wchar_t* bone_removal_blocker ( const editable_doc& doc, const wchar_t* name );

	bool remove_bone ( editable_doc& doc, const wchar_t* name );

	int32_t update_inverse_binds ( editable_doc& doc, int32_t bone );

	bool set_bind_pose ( editable_doc& doc, const wchar_t* name, const bone_transform& local );

	void check_skeleton ( const editable_doc& doc, skeleton_check& out );

	int32_t attachment_node ( const kv3_tree& tree, const wchar_t* name );

	bool find_attachment ( const editable_doc& doc, const wchar_t* name, int32_t& block, int32_t& node );

	bool add_attachment ( editable_doc& doc, const wchar_t* name, const wchar_t* bone, const float* offset );

	bool move_attachment ( editable_doc& doc, const wchar_t* name, const float* offset );

}