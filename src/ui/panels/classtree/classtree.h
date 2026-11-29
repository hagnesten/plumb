#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace loader {

	struct dex_image;

}

namespace loader::jvm {

	class model;

}

namespace ui {

	struct classtree_type {

		uint64_t code = 0;
		uint32_t access = 0;
		uint32_t part = 0;
		uint32_t index = 0;
		int32_t outer = -1;

	};

	struct classtree_member {

		uint64_t code = 0;
		uint32_t index = 0;
		uint32_t part = 0;
		uint32_t access = 0;
		int32_t owner = -1;
		bool method = false;
		bool body = false;

	};

	struct classtree_state {

		const void* source = nullptr;
		bool dex = false;
		base::list < classtree_type > types;
		base::list < base::text > full_names;
		base::list < base::text > names;
		base::list < base::text > packages;
		base::list < classtree_member > members;

	};

	void classtree_put_access ( uint32_t access, bool method, base::writer& out );

	void classtree_class_side ( uint32_t access, base::writer& out );

	bool classtree_descriptor ( const wchar_t*& at, base::writer& out );

	void classtree_add_type ( classtree_state& tree, const wchar_t* binary, uint64_t code, uint32_t access, uint32_t part, uint32_t index );

	void classtree_read_jvm ( classtree_state& tree, const loader::jvm::model& source, uint64_t image );

	void classtree_read_dex ( classtree_state& tree, const loader::dex_image& image );

	void classtree_nest ( classtree_state& tree );

	void classtree_member_name ( const classtree_state& tree, const classtree_member& item, base::writer& out );

	void classtree_member_text ( const classtree_state& tree, const classtree_member& item, base::writer& text, base::writer& side );

}
