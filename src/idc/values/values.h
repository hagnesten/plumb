#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/extended/extended.h"

namespace idc {

	enum class kind : uint8_t {

		LONG,
		REAL,
		TEXT,
		OBJECT,
		FUNCTION,
		REFERENCE,
		EMPTY,

	};

	struct text_data;

	struct object_data;

	struct value {

		kind type = kind::LONG;
		int64_t number = 0;
		base::extended real;
		text_data* text = nullptr;
		object_data* object = nullptr;

		value ( ) = default;

		value ( const value& other );

		value ( value&& other ) noexcept;

		value& operator= ( const value& other );

		value& operator= ( value&& other ) noexcept;

		~value ( );

		void release ( );

		bool is_long ( ) const {

			return type == kind::LONG;

		}

		bool is_text ( ) const {

			return type == kind::TEXT;

		}

		bool is_real ( ) const {

			return type == kind::REAL;

		}

		bool is_object ( ) const {

			return type == kind::OBJECT;

		}

		const wchar_t* chars ( ) const;

		int32_t length ( ) const;

	};

	struct text_data {

		int32_t uses = 1;
		base::list < wchar_t > chars;

	};

	struct attribute {

		value key;
		value item;

	};

	struct object_data {

		int32_t uses = 1;
		int32_t owner = -1;
		base::list < attribute > attributes;

	};

	value make_long ( int64_t number );

	value make_real ( const base::extended& real );

	value make_text ( const wchar_t* chars, int32_t length = -1 );

	value make_object ( int32_t owner );

	value make_function ( int64_t index );

	value make_reference ( int64_t slot );

	value make_empty ( );

	bool same_key ( const value& a, const value& b );

	int32_t compare_keys ( const value& a, const value& b );

	int32_t find_attribute ( const object_data* object, const value& key, bool& found );

	value* get_attribute ( object_data* object, const value& key );

	void set_attribute ( object_data* object, const value& key, const value& item );

	bool remove_attribute ( object_data* object, const value& key );

	value key_of ( const wchar_t* name );

}
