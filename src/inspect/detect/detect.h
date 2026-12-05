#pragma once

#include "inspect/report/report.h"

namespace inspect {

	enum class finding_kind : int32_t {

		FORMAT,
		COMPILER,
		LINKER,
		LANGUAGE,
		PACKER,
		PROTECTOR,
		INSTALLER,
		HEURISTIC,

	};

	struct finding {

		finding_kind kind = finding_kind::FORMAT;
		base::text name;
		base::text evidence;

	};

	struct text_mark {

		const char* text;
		finding_kind kind;
		const wchar_t* name;

	};

	struct section_mark {

		const char* name;
		finding_kind kind;
		const wchar_t* label;

	};

	constexpr int32_t text_mark_count = 22;

	constexpr int32_t section_mark_count = 18;

	extern const text_mark text_marks [ text_mark_count ];

	extern const section_mark section_marks [ section_mark_count ];

	const wchar_t* finding_word ( finding_kind kind );

	void add_finding ( base::list < finding >& out, finding_kind kind, const wchar_t* name, const wchar_t* evidence );

	bool has_finding ( const base::list < finding >& out, const wchar_t* name );

	void detect ( const byte_view& view, base::list < finding >& out );

	void detect_report ( const byte_view& view, info_report& out );

}
