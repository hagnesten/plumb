#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace demangle::rust {

	struct identifier {

		const char* text = nullptr;
		int32_t length = 0;
		bool punycode = false;

	};

	const char* basic_type ( char tag );

	bool signed_integer ( char tag );

	bool unsigned_integer ( char tag );

	int32_t hex_value ( char value );

	int32_t puny_digit ( char value );

	uint32_t puny_adapt ( uint32_t delta, uint32_t points, bool first );

	class parser {

	public:

		parser ( const char* text, int32_t length, bool brief );

		bool run ( );

		bool copy ( wchar_t* out, int32_t room ) const;

		static constexpr int32_t depth_limit = 256;
		static constexpr int32_t output_limit = 1 << 16;

	private:

		const char* text = nullptr;
		int32_t length = 0;
		int32_t at = 0;
		int32_t depth = 0;
		int32_t quiet = 0;
		uint64_t bound_lifetimes = 0;
		bool brief = false;
		bool failed = false;
		base::list < wchar_t > out;

		char peek ( ) const;
		bool eat ( char value );
		char next ( );
		bool fail ( );

		void emit ( const char* value );
		void emit ( wchar_t value );
		void emit_number ( uint64_t value );
		void emit_code_point ( uint32_t value );

		bool integer62 ( uint64_t& value );
		bool optional62 ( char tag, uint64_t& value );
		bool decimal ( uint64_t& value );
		bool read_identifier ( identifier& value );
		bool emit_identifier ( const identifier& value );
		bool emit_punycode ( const identifier& value );

		bool enter ( );
		void leave ( );
		bool backref ( int32_t& target );

		bool path ( bool in_value );
		bool path_open_generics ( bool& open );
		bool generic_arguments ( );
		bool generic_argument ( );
		bool lifetime_index ( uint64_t index );
		bool binder ( uint64_t& count );
		bool type ( );
		bool function_signature ( );
		bool dyn_bounds ( );
		bool constant ( );
		bool constant_hex ( uint64_t& value, int32_t& digits, int32_t& start );

	};

}
