#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "assets/editable_doc/editable_doc.h"

namespace doc_history {

	constexpr int32_t step_limit = 200;

	struct doc_raw {

		int32_t block = -1;
		base::list < uint8_t > before;
		base::list < uint8_t > after;

	};

	struct doc_tree {

		int32_t block = -1;
		assets::kv3_tree before;
		assets::kv3_tree after;

	};

	struct doc_step {

		int32_t block = -1;
		base::text label;
		assets::kv3_tree before;
		assets::kv3_tree after;
		base::list < doc_raw > raws;
		base::list < doc_tree > trees;

	};

	class history {

	public:

		void clear ( );

		void commit ( assets::editable_doc& doc, doc_step&& step );

		bool undo ( assets::editable_doc& doc );

		bool redo ( assets::editable_doc& doc );

		void go ( assets::editable_doc& doc, int32_t target );

		bool set_value ( assets::editable_doc& doc, int32_t block, int32_t item, const wchar_t* text, const wchar_t* label );

		base::list < doc_step > steps;
		int32_t at = 0;

	};

	bool parse_value ( const wchar_t* text, assets::kv3_kind kind, double& number, bool& flag );

}