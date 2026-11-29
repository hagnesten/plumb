#pragma once

#include "decompiler/output/output.h"
#include "base/text/text.h"

namespace decompiler::java {

	struct text_sink {

		result* out = nullptr;
		int32_t indent = 0;
		bool open = false;
		uint64_t address = 0;
		line current;
		base::list < base::text >* imports = nullptr;

	};

	void sink_begin ( text_sink& sink, uint64_t address );

	void sink_put ( text_sink& sink, const wchar_t* text, syntax kind = syntax::PLAIN, uint64_t target = 0 );

	void sink_char ( text_sink& sink, wchar_t value, syntax kind = syntax::PLAIN );

	void sink_end ( text_sink& sink );

	void sink_line ( text_sink& sink, const wchar_t* text, syntax kind, uint64_t address );

	void sink_blank ( text_sink& sink, uint64_t address );

	bool sink_empty_line ( const text_sink& sink );

	void note_import ( text_sink& sink, const wchar_t* name );

	void put_integer ( base::writer& out, int64_t value );

	void flatten_result ( const result& code, base::list < wchar_t >& out );

	void append_result ( result& out, const result& part, int32_t indent );

}
