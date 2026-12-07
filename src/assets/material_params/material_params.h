#pragma once

#include "assets/editable_doc/editable_doc.h"
#include "assets/vmat/vmat.h"
#include "base/writer/writer.h"

namespace assets {

	constexpr int32_t material_list_count = 9;

	extern const wchar_t* const material_list_keys [ material_list_count ];

	extern const int32_t material_list_kinds [ material_list_count ];

	struct material_row {

		int32_t kind = material_param_int;
		int32_t list = -1;
		int32_t node = -1;
		int32_t value = -1;
		base::text name;

	};

	struct material_rows {

		int32_t block = -1;
		int32_t shader_item = -1;
		int32_t name_item = -1;
		base::text shader;
		base::text name;
		base::list < material_row > rows;

	};

	bool build_material_rows ( const editable_doc& doc, material_rows& out );

	void material_row_text ( const kv3_tree& tree, const material_row& row, base::writer& out );

	void material_number_text ( const kv3_item& value, base::writer& out );

	int32_t material_find_row ( const material_rows& rows, const wchar_t* name );

	int32_t material_guess_kind ( const wchar_t* name );

	int32_t material_add_param ( kv3_tree& tree, int32_t kind, const wchar_t* name, const double* numbers, int32_t count );

}