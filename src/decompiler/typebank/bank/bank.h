#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "typelib/store/store.h"
#include "decompiler/winstructs/winstructs.h"

namespace decompiler {

	struct bank_prototype {

		int32_t name = 0;
		int32_t text = 0;

	};

	struct bank_range {

		int32_t first = 0;
		int32_t count = 0;

	};

	struct type_bank {

		typelib::store db;
		bool ready = false;
		base::list < wchar_t > chars;
		base::list < bank_prototype > prototypes;
		base::list < slot_field > shape_fields;
		base::list < slot_struct > shapes;
		base::list < bank_range > shape_ranges;
		base::list < int32_t > shape_names;
		base::list < builtin_field > members;
		base::list < bank_range > member_ranges;
		base::list < int32_t > shape_of_type;
		base::list < int32_t > member_of_type;
		base::list < int32_t > alias_of_type;
		base::list < int32_t > field_names;
		base::list < int32_t > member_texts;
		base::list < int32_t > interned;
		int32_t interned_used = 0;

	};

	extern type_bank* current_bank;

	int32_t bank_text ( type_bank& bank, const char* text, int32_t length = -1 );

	int32_t bank_wide ( type_bank& bank, const wchar_t* text );

	int32_t bank_intern ( type_bank& bank, const char* text, int32_t length = -1 );

	const wchar_t* bank_at ( const type_bank& bank, int32_t offset );

	void render_prototype ( const typelib::store& db, int32_t function, base::list < char >& out );

	void flatten_record ( type_bank& bank, int32_t record, int64_t base, const char* prefix, int32_t depth );

	void collect_members ( type_bank& bank, int32_t record, int64_t base, const char* owner, const char* prefix, int32_t depth );

	bool finish_bank ( type_bank& bank );

	bool load_bank ( type_bank& bank, const wchar_t* path );

	bool load_bank_data ( type_bank& bank, const uint8_t* data, uint64_t size );

	void use_bank ( type_bank* bank );

	bool library_path ( typelib::target_kind target, base::list < wchar_t >& out );

	bool use_library ( typelib::target_kind target );

	void drop_library ( );

	type_bank* active_bank ( );

	const wchar_t* bank_prototype_of ( const wchar_t* name, int32_t length );

	int32_t bank_record ( const wchar_t* name, bool pointer, int32_t* alias = nullptr );

	bool bank_pointer_alias ( const wchar_t* name, wchar_t* pointee, int32_t room );

	int32_t bank_shape_for ( const wchar_t* pointer_type );

	const slot_struct* bank_shape ( int32_t kind );

	bool member_inside ( const builtin_field& item, const builtin_field& outer );

	bool member_siblings ( const builtin_field& a, const builtin_field& b );

	const builtin_field* bank_member ( const wchar_t* owner, int64_t offset, int32_t& index, int32_t wanted = 0 );

	int32_t compare_wide ( const wchar_t* a, const wchar_t* b, int32_t b_length );

}