#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "assets/kv3_edit/kv3_edit.h"
#include "assets/vmdl/vmdl.h"

namespace assets {

	struct model_block {

		uint32_t fourcc = 0;
		bool structured = false;
		bool changed = false;
		kv3_tree tree;
		base::list < uint8_t > raw;

	};

	struct model_doc {

		base::text path;
		uint16_t version = 0;
		base::list < model_block > blocks;

	};

	struct model_compare {

		int32_t blocks = 0;
		int32_t structured = 0;
		int32_t raw = 0;
		int32_t differing = 0;
		uint32_t first_fourcc = 0;

	};

	void fourcc_text ( uint32_t fourcc, wchar_t* out );

	bool load_model_doc ( const uint8_t* data, uint64_t size, model_doc& out );

	bool save_model_doc ( const model_doc& doc, base::list < uint8_t >& out );

	int32_t model_doc_block ( const model_doc& doc, const char* name );

	bool compare_model_docs ( const model_doc& a, const model_doc& b, model_compare& out );

}