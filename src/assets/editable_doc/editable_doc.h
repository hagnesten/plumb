#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "assets/kv3_edit/kv3_edit.h"
#include "assets/vmdl/vmdl.h"

namespace assets {

	struct editable_block {

		uint32_t fourcc = 0;
		bool structured = false;
		bool changed = false;
		kv3_tree tree;
		base::list < uint8_t > raw;

	};

	struct editable_doc {

		base::text path;
		uint16_t version = 0;
		base::list < editable_block > blocks;

	};

	struct editable_compare {

		int32_t blocks = 0;
		int32_t structured = 0;
		int32_t raw = 0;
		int32_t differing = 0;
		uint32_t first_fourcc = 0;

	};

	void fourcc_text ( uint32_t fourcc, wchar_t* out );

	bool load_editable_doc ( const uint8_t* data, uint64_t size, editable_doc& out );

	bool save_editable_doc ( const editable_doc& doc, base::list < uint8_t >& out );

	int32_t editable_doc_block ( const editable_doc& doc, const char* name );

	bool compare_editable_docs ( const editable_doc& a, const editable_doc& b, editable_compare& out );

}