#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/utility/utility.h"
#include "python/big/big.h"

namespace python {

	enum class kind : uint8_t {

		EMPTY,
		NONE,
		BOOL,
		INT,
		FLOAT,
		OBJECT,

	};

	enum class shape : uint8_t {

		BIG,
		STR,
		BYTES,
		LIST,
		TUPLE,
		DICT,
		SET,
		FUNCTION,
		BUILTIN,
		CLASS,
		INSTANCE,
		METHOD,
		RANGE,
		ITERATOR,
		GENERATOR,
		MODULE,
		SCOPE,
		SLICE,
		WRAPPER,
		SUPER,

	};

	struct object {

		int32_t refs = 1;
		shape type = shape::STR;
		bool marked = false;
		int32_t gc_refs = 0;
		object* prev = nullptr;
		object* next = nullptr;

	};

	void destroy ( object* item );

	inline void drop ( object* item ) {

		if ( --item->refs == 0 )
			destroy ( item );

	}

	class value {

	public:

		value ( ) {

			bits = 0;

		}

		value ( const value& other ) : tag ( other.tag ), bits ( other.bits ) {

			if ( tag == kind::OBJECT )
				item->refs++;

		}

		value ( value&& other ) noexcept : tag ( other.tag ), bits ( other.bits ) {

			other.tag = kind::EMPTY;
			other.bits = 0;

		}

		~value ( ) {

			if ( tag == kind::OBJECT )
				drop ( item );

		}

		value& operator= ( const value& other ) {

			if ( other.tag == kind::OBJECT )
				other.item->refs++;

			kind old_tag = tag;
			object* old = item;

			tag = other.tag;
			bits = other.bits;

			if ( old_tag == kind::OBJECT )
				drop ( old );

			return *this;

		}

		value& operator= ( value&& other ) noexcept {

			if ( this != &other ) {

				kind old_tag = tag;
				object* old = item;

				tag = other.tag;
				bits = other.bits;
				other.tag = kind::EMPTY;
				other.bits = 0;

				if ( old_tag == kind::OBJECT )
					drop ( old );

			}

			return *this;

		}

		static value none ( ) {

			value made;

			made.tag = kind::NONE;

			return made;

		}

		static value boolean ( bool flag ) {

			value made;

			made.tag = kind::BOOL;
			made.number = flag ? 1 : 0;

			return made;

		}

		static value integer ( int64_t number ) {

			value made;

			made.tag = kind::INT;
			made.number = number;

			return made;

		}

		static value real ( double number ) {

			value made;

			made.tag = kind::FLOAT;
			made.decimal = number;

			return made;

		}

		static value adopt ( object* held ) {

			value made;

			made.tag = kind::OBJECT;
			made.item = held;

			return made;

		}

		static value share ( object* held ) {

			held->refs++;

			return adopt ( held );

		}

		bool is ( shape wanted ) const {

			return tag == kind::OBJECT && item->type == wanted;

		}

		bool empty ( ) const {

			return tag == kind::EMPTY;

		}

		bool none_value ( ) const {

			return tag == kind::NONE;

		}

		void clear ( ) {

			if ( tag == kind::OBJECT )
				drop ( item );

			tag = kind::EMPTY;
			bits = 0;

		}

		kind tag = kind::EMPTY;

		union {

			int64_t number;
			double decimal;
			object* item;
			uint64_t bits;

		};

	};

	struct entry {

		uint64_t hash = 0;
		value key;
		value item;

	};

	struct table {

		base::list < entry > entries;
		base::list < int32_t > slots;
		int32_t live = 0;

	};

	struct big_object : object {

		big number;

	};

	struct str_object : object {

		base::list < wchar_t > chars;
		uint64_t hash = 0;
		bool hashed = false;

		int32_t size ( ) const {

			return chars.count ( ) - 1;

		}

		const wchar_t* text ( ) const {

			return chars.data ( );

		}

	};

	struct bytes_object : object {

		base::list < uint8_t > data;

	};

	struct sequence_object : object {

		base::list < value > items;

	};

	struct dict_object : object {

		table map;

	};

	struct function_object : object {

		int32_t definition = -1;
		value scope;
		value owner;
		base::list < value > defaults;

	};

	struct builtin_object : object {

		int32_t name = -1;
		value self;
		value label;

	};

	struct class_object : object {

		value name;
		value base;
		table attributes;
		int32_t native = -1;
		bool exception = false;

	};

	struct instance_object : object {

		value owner;
		table attributes;

	};

	struct method_object : object {

		value function;
		value self;

	};

	struct range_object : object {

		int64_t start = 0;
		int64_t stop = 0;
		int64_t step = 1;

	};

	enum class walk : uint8_t {

		SEQUENCE,
		TEXT,
		BYTES,
		RANGE,
		TABLE_KEYS,
		ENUMERATE,
		ZIP,
		MAP,
		FILTER,
		REVERSED,

	};

	struct iterator_object : object {

		walk mode = walk::SEQUENCE;
		value source;
		value function;
		base::list < value > parts;
		int64_t index = 0;
		int64_t stop = 0;
		int64_t step = 1;

	};

	struct scope_object : object {

		base::list < value > slots;
		value parent;

	};

	enum class run_state : uint8_t {

		FRESH,
		SUSPENDED,
		RUNNING,
		DONE,

	};

	struct generator_object : object {

		value function;
		value scope;
		run_state state = run_state::FRESH;
		base::list < int32_t > positions;
		base::list < value > saved;
		value yielded;
		value sent;

	};

	struct module_object : object {

		value name;
		table attributes;
		int32_t native = -1;

	};

	struct slice_object : object {

		value start;
		value stop;
		value step;

	};

	enum class wrap : uint8_t {

		STATIC,
		CLASS,
		PROPERTY,

	};

	struct wrapper_object : object {

		wrap mode = wrap::STATIC;
		value function;
		value setter;

	};

	struct super_object : object {

		value start;
		value self;

	};

	struct heap {

		object head;
		int64_t count = 0;
		int64_t allocated = 0;

		heap ( ) {

			head.prev = &head;
			head.next = &head;

		}

		void adopt ( object* item ) {

			item->next = &head;
			item->prev = head.prev;
			head.prev->next = item;
			head.prev = item;
			count++;
			allocated++;

		}

	};

	void unlink ( object* item );

	void clear_contents ( object* item );

	void visit_children ( object* item, void ( *visit ) ( object* child, void* context ), void* context );

	void lower_reference ( object* child, void* context );

	void mark_reachable ( object* child, void* context );

	int64_t collect_cycles ( heap& memory );

	void release_all ( heap& memory );

	str_object* new_str ( heap& memory, const wchar_t* chars, int32_t length );

	big_object* new_big ( heap& memory );

	bytes_object* new_bytes ( heap& memory );

	sequence_object* new_sequence ( heap& memory, shape type );

	dict_object* new_dict ( heap& memory, shape type );

	template < typename made >
	made* create ( heap& memory, shape type ) {

		made* item = new made ( );

		item->type = type;
		memory.adopt ( item );

		return item;

	}

	inline str_object* as_str ( const value& item ) {

		return static_cast < str_object* > ( item.item );

	}

	inline sequence_object* as_sequence ( const value& item ) {

		return static_cast < sequence_object* > ( item.item );

	}

	inline dict_object* as_dict ( const value& item ) {

		return static_cast < dict_object* > ( item.item );

	}

	inline big_object* as_big ( const value& item ) {

		return static_cast < big_object* > ( item.item );

	}

	inline class_object* as_class ( const value& item ) {

		return static_cast < class_object* > ( item.item );

	}

	inline instance_object* as_instance ( const value& item ) {

		return static_cast < instance_object* > ( item.item );

	}

	inline bytes_object* as_bytes ( const value& item ) {

		return static_cast < bytes_object* > ( item.item );

	}

}
