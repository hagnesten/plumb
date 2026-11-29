#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "python/tokens/tokens.h"
#include "python/tree/tree.h"

namespace python {

	extern const operator_spelling spellings [ ];

	extern const int32_t spelling_count;

	bool name_start ( wchar_t c );

	bool name_part ( wchar_t c );

	bool unescape ( const wchar_t* text, int32_t length, bool bytes, base::list < wchar_t >& out );

	bool set_problem ( problem& error, int32_t line, int32_t column, const wchar_t* message );

	class lexer {

	public:

		lexer ( program& target, problem& report ) : code ( target ), error ( report ) { }

		bool run ( const wchar_t* source, base::list < token >& out );

	private:

		bool fail ( const wchar_t* message );

		void advance ( );

		bool read_number ( token& item );

		bool read_string ( token& item, uint8_t flags );

		program& code;
		problem& error;
		const wchar_t* at = nullptr;
		const wchar_t* line_start = nullptr;
		int32_t line = 1;

	};

}
