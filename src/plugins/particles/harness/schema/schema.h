#pragma once

#include "base/types/types.h"
#include "plugins/api/api.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"
#include "assets/kv3_edit/kv3_edit.h"

namespace harness {

	struct schema_field_tally {

		base::text key;
		base::text type;
		int32_t count = 0;
		bool numeric = false;
		double low = 0.0;
		double high = 0.0;
		base::list < base::text > values;
		base::list < int32_t > seen;

	};

	struct schema_class_tally {

		base::text name;
		base::text section;
		int32_t uses = 0;
		base::list < schema_field_tally > fields;

	};

	constexpr int32_t schema_value_limit = 48;

	bool schema_mode ( plugin::host& owner );

	void schema_type_of ( const assets::kv3_tree& tree, int32_t item, base::writer& out );

	void schema_value_of ( const assets::kv3_tree& tree, int32_t item, base::writer& out );

	void schema_tally_object ( const assets::kv3_tree& tree, int32_t object, const wchar_t* name, const wchar_t* section, base::list < schema_class_tally >& classes );

}