#pragma once

#include "ui/core/app/app.h"
#include "decompiler/namer/namer.h"
#include "decompiler/interproc/store/store.h"
#include "decompiler/interproc/hints/hints.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

namespace host {

	bool debug_main ( );

	const wchar_t* argument ( const wchar_t* name );

	bool plugin_harness_mode ( );

	float parse_float ( const wchar_t* text );

	extern int32_t argument_count;

	extern wchar_t** arguments;

	struct harvested_key {

		uint64_t key = 0;
		base::text name;
		bool clash = false;

	};

	struct script_reader {

		const wchar_t* cursor;

		bool word ( wchar_t* out, int32_t room ) {

			while ( *cursor == L' ' || *cursor == L';' || *cursor == L'\n' || *cursor == L'\r' || *cursor == L'\t' )
				cursor++;

			if ( !*cursor )
				return false;

			int32_t length = 0;

			while ( *cursor && *cursor != L' ' && *cursor != L';' && *cursor != L'\n' && *cursor != L'\r' && length < room - 1 )
				out [ length++ ] = *cursor++;

			out [ length ] = 0;

			return true;

		}

		void rest ( wchar_t* out, int32_t room ) {

			int32_t length = 0;

			while ( *cursor == L' ' || *cursor == L'\t' )
				cursor++;

			while ( *cursor && *cursor != L';' && *cursor != L'\n' && *cursor != L'\r' && length < room - 1 )
				out [ length++ ] = *cursor++;

			out [ length ] = 0;

		}

		float number ( ) {

			wchar_t token [ 64 ];

			if ( !word ( token, 64 ) )
				return 0.0f;

			return parse_float ( token );

		}

	};

	struct plain_names : decompiler::namer {

		ui::app* owner = nullptr;

		bool name ( uint64_t address, bool code, wchar_t* out, int32_t room ) override;

		bool literal ( uint64_t address, wchar_t* out, int32_t room ) override;

		wchar_t number_form ( uint64_t address, int64_t value, int32_t occurrence ) override;

		decompiler::derived_store store;
		decompiler::hint_store hints;

		const wchar_t* local_type ( uint64_t function, const wchar_t* key ) override;

		const wchar_t* prototype ( uint64_t function ) override;

		const wchar_t* derived ( uint64_t function ) override;

		const wchar_t* role ( uint64_t function ) override;

		bool derive ( uint64_t function, const decompiler::result& code );

		bool number_notes ( ) override;

		bool expand_ternary ( ) override;

		bool struct_field ( const wchar_t* type, int64_t offset, wchar_t* out, int32_t room, uint64_t& tag, int32_t& size ) override;

	};

	bool disasm_mode ( );

	void write_text ( const wchar_t* path, const base::list < char >& out );

	void append ( base::list < char >& out, const base::writer& line );

	bool analyze_mode ( );

	bool decompile_mode ( );

	bool assemble_mode ( );

	uint64_t number_argument ( const wchar_t* name, uint64_t fallback );

	bool psc_mode ( );

	bool runtime_keys_mode ( );

}