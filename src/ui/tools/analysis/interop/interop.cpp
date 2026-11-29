#include "ui/tools/analysis/interop/interop.h"
#include "ui/scripting/run/run.h"
#include "ui/scripting/core/core.h"
#include "base/strings/strings.h"

void ui::interop_put ( base::list < wchar_t >& out, const wchar_t* text ) {

	for ( ; *text; text++ )
		out.push ( *text );

}

void ui::interop_put_quoted ( base::list < wchar_t >& out, const wchar_t* text ) {

	out.push ( L'"' );

	for ( ; *text; text++ ) {

		if ( *text == L'"' || *text == L'\\' ) {

			out.push ( L'\\' );
			out.push ( *text );

		} else if ( *text == L'\n' )
			interop_put ( out, L"\\n" );
		else if ( *text != L'\r' )
			out.push ( *text );

	}

	out.push ( L'"' );

}

void ui::interop_put_offset ( base::list < wchar_t >& out, uint64_t value ) {

	interop_put ( out, base::writer ( ).add ( L"0x" ).hex ( value ).text ( ) );

}

bool ui::interop_hex_token ( const wchar_t* text, int32_t length, uint64_t& out ) {

	if ( length <= 0 || length > 16 )
		return false;

	out = 0;

	for ( int32_t i = 0; i < length; i++ ) {

		wchar_t c = text [ i ];
		uint32_t digit = c >= L'0' && c <= L'9' ? static_cast < uint32_t > ( c - L'0' ) : ( c >= L'a' && c <= L'f' ? static_cast < uint32_t > ( c - L'a' + 10 ) : ( c >= L'A' && c <= L'F' ? static_cast < uint32_t > ( c - L'A' + 10 ) : 99 ) );

		if ( digit > 15 )
			return false;

		out = out * 16 + digit;

	}

	return true;

}

bool ui::interop_contains ( const wchar_t* text, const wchar_t* needle ) {

	for ( const wchar_t* at = text; *at; at++ ) {

		int32_t k = 0;

		while ( needle [ k ] && at [ k ] == needle [ k ] )
			k++;

		if ( !needle [ k ] )
			return true;

	}

	return false;

}

ui::import_format ui::interop_detect ( const wchar_t* path, const wchar_t* text ) {

	int32_t length = base::text_length ( path );

	if ( length > 4 && base::compare_folded ( path + length - 4, L".idc" ) == 0 )
		return import_format::IDC;

	if ( length > 4 && base::compare_folded ( path + length - 4, L".xml" ) == 0 && interop_contains ( text, L"<PROGRAM" ) )
		return import_format::GHIDRA;

	if ( interop_contains ( text, L"<PROGRAM" ) && interop_contains ( text, L"<SYMBOL" ) )
		return import_format::GHIDRA;

	if ( interop_contains ( text, L"set_name" ) || interop_contains ( text, L"MakeName" ) || interop_contains ( text, L"#include <idc.idc>" ) )
		return import_format::IDC;

	return import_format::MAP;

}

void ui::interop_skip_space ( const wchar_t*& at ) {

	while ( *at == L' ' || *at == L'\t' || *at == L'\r' || *at == L'\n' )
		at++;

}

bool ui::interop_number ( const wchar_t*& at, uint64_t& value ) {

	value = 0;

	if ( at [ 0 ] == L'0' && ( at [ 1 ] == L'x' || at [ 1 ] == L'X' ) ) {

		at += 2;

		const wchar_t* start = at;

		while ( ( *at >= L'0' && *at <= L'9' ) || ( *at >= L'a' && *at <= L'f' ) || ( *at >= L'A' && *at <= L'F' ) )
			at++;

		return interop_hex_token ( start, static_cast < int32_t > ( at - start ), value );

	}

	if ( *at < L'0' || *at > L'9' )
		return false;

	while ( *at >= L'0' && *at <= L'9' )
		value = value * 10 + static_cast < uint64_t > ( *at++ - L'0' );

	return true;

}

bool ui::interop_address ( const wchar_t*& at, uint64_t& value, bool& relative ) {

	value = 0;
	relative = false;

	bool any = false;

	while ( true ) {

		interop_skip_space ( at );

		uint64_t term = 0;

		if ( interop_number ( at, term ) ) {

			value += term;
			any = true;

		} else if ( ( *at >= L'a' && *at <= L'z' ) || ( *at >= L'A' && *at <= L'Z' ) || *at == L'_' ) {

			const wchar_t* start = at;

			while ( ( *at >= L'a' && *at <= L'z' ) || ( *at >= L'A' && *at <= L'Z' ) || ( *at >= L'0' && *at <= L'9' ) || *at == L'_' )
				at++;

			int32_t length = static_cast < int32_t > ( at - start );
			bool base_word = ( length == 4 && start [ 0 ] == L'b' && start [ 1 ] == L'a' && start [ 2 ] == L's' && start [ 3 ] == L'e' ) || ( length == 13 && start [ 0 ] == L'g' && start [ 4 ] == L'i' && start [ 9 ] == L'b' );

			if ( !base_word )
				return false;

			interop_skip_space ( at );

			if ( *at == L'(' ) {

				at++;
				interop_skip_space ( at );

				if ( *at != L')' )
					return false;

				at++;

			}

			relative = true;
			any = true;

		} else {

			return false;

		}

		interop_skip_space ( at );

		if ( *at != L'+' )
			return any;

		at++;

	}

}

bool ui::interop_string ( const wchar_t*& at, wchar_t* out, int32_t room ) {

	if ( *at != L'"' )
		return false;

	at++;

	int32_t k = 0;

	while ( *at && *at != L'"' ) {

		wchar_t c = *at++;

		if ( c == L'\\' && *at ) {

			wchar_t e = *at++;

			if ( e == L'n' )
				c = L'\n';
			else if ( e == L't' )
				c = L'\t';
			else if ( e == L'r' )
				c = L'\r';
			else if ( e == L'x' ) {

				uint64_t value = 0;

				for ( int32_t digits = 0; digits < 2; digits++ ) {

					uint64_t digit = 0;

					if ( !interop_hex_token ( at, 1, digit ) )
						break;

					value = value * 16 + digit;
					at++;

				}

				c = static_cast < wchar_t > ( value );

			} else
				c = e;

		}

		if ( k < room - 1 )
			out [ k++ ] = c;

	}

	out [ k ] = 0;

	if ( *at == L'"' )
		at++;

	return true;

}

bool ui::interop_idc_call ( const wchar_t*& at, idc_call& out ) {

	while ( *at ) {

		if ( at [ 0 ] == L'/' && at [ 1 ] == L'/' ) {

			while ( *at && *at != L'\n' )
				at++;

			continue;

		}

		if ( *at == L'"' ) {

			wchar_t skip [ 4 ];

			interop_string ( at, skip, 4 );

			continue;

		}

		bool start = ( ( *at >= L'a' && *at <= L'z' ) || ( *at >= L'A' && *at <= L'Z' ) || *at == L'_' );

		if ( !start ) {

			at++;

			continue;

		}

		const wchar_t* name = at;

		while ( ( *at >= L'a' && *at <= L'z' ) || ( *at >= L'A' && *at <= L'Z' ) || ( *at >= L'0' && *at <= L'9' ) || *at == L'_' )
			at++;

		int32_t length = static_cast < int32_t > ( at - name );
		const wchar_t* after = at;

		interop_skip_space ( after );

		if ( *after != L'(' || length >= 32 )
			continue;

		out = idc_call ( );

		for ( int32_t i = 0; i < length; i++ )
			out.name [ i ] = name [ i ];

		out.name [ length ] = 0;
		at = after + 1;

		const wchar_t* arguments = at;

		if ( !interop_address ( at, out.address, out.relative ) ) {

			at = arguments;

			continue;

		}

		interop_skip_space ( at );

		if ( *at == L',' ) {

			at++;
			interop_skip_space ( at );
			out.has_text = interop_string ( at, out.text, 1024 );

		}

		while ( *at && *at != L';' && *at != L'\n' )
			at++;

		return true;

	}

	return false;

}

const wchar_t* ui::interop_attribute ( const wchar_t* tag, const wchar_t* end, const wchar_t* name, wchar_t* out, int32_t room ) {

	int32_t length = base::text_length ( name );

	for ( const wchar_t* at = tag; at + length + 2 < end; at++ ) {

		if ( at [ -1 ] != L' ' && at [ -1 ] != L'\t' && at [ -1 ] != L'\n' && at [ -1 ] != L'\r' )
			continue;

		bool same = true;

		for ( int32_t k = 0; k < length && same; k++ )
			same = at [ k ] == name [ k ];

		if ( !same || at [ length ] != L'=' || at [ length + 1 ] != L'"' )
			continue;

		const wchar_t* value = at + length + 2;
		int32_t k = 0;

		while ( value < end && *value != L'"' && k < room - 1 )
			out [ k++ ] = *value++;

		out [ k ] = 0;
		interop_unescape_xml ( out );

		return out;

	}

	return nullptr;

}

void ui::interop_unescape_xml ( wchar_t* text ) {

	wchar_t* write = text;

	for ( const wchar_t* at = text; *at; ) {

		if ( *at != L'&' ) {

			*write++ = *at++;

			continue;

		}

		const wchar_t* names [ 5 ] = { L"&amp;", L"&lt;", L"&gt;", L"&quot;", L"&apos;" };
		const wchar_t values [ 5 ] = { L'&', L'<', L'>', L'"', L'\'' };
		bool done = false;

		for ( int32_t n = 0; n < 5 && !done; n++ ) {

			int32_t length = base::text_length ( names [ n ] );
			bool same = true;

			for ( int32_t k = 0; k < length && same; k++ )
				same = at [ k ] == names [ n ] [ k ];

			if ( same ) {

				*write++ = values [ n ];
				at += length;
				done = true;

			}

		}

		if ( !done )
			*write++ = *at++;

	}

	*write = 0;

}

bool ui::app::import_note ( base::list < user_name >& list, uint64_t address, const wchar_t* text ) {

	if ( !text || !text [ 0 ] || file.section_at ( address ) < 0 || user_text ( list, address ) )
		return false;

	if ( &list == &renamed ) {

		wchar_t clean [ 256 ];

		if ( !clean_name ( text, clean, 250 ) )
			return false;

		set_user_text ( list, address, clean );

		return true;

	}

	set_user_text ( list, address, text );

	return true;

}

int32_t ui::app::import_idc ( const wchar_t* text, const wchar_t* path ) {

	const wchar_t* at = text;
	idc_call call;
	int32_t names = 0;
	int32_t notes_added = 0;
	int32_t types = 0;

	while ( interop_idc_call ( at, call ) ) {

		if ( !call.has_text )
			continue;

		uint64_t address = call.relative ? file.base + call.address : call.address;
		const wchar_t* name = call.name;

		if ( base::same_text ( name, L"set_name" ) || base::same_text ( name, L"MakeName" ) || base::same_text ( name, L"MakeNameEx" ) ) {

			names += import_note ( renamed, address, call.text ) ? 1 : 0;

		} else if ( base::same_text ( name, L"set_cmt" ) || base::same_text ( name, L"MakeComm" ) || base::same_text ( name, L"MakeRptCmt" ) ) {

			notes_added += import_note ( comments, address, call.text ) ? 1 : 0;

		} else if ( base::same_text ( name, L"set_func_cmt" ) || base::same_text ( name, L"SetFunctionCmt" ) ) {

			notes_added += import_note ( notes, address, call.text ) ? 1 : 0;

		} else if ( base::same_text ( name, L"SetType" ) || base::same_text ( name, L"apply_type" ) ) {

			int32_t length = base::text_length ( call.text );

			while ( length > 0 && ( call.text [ length - 1 ] == L';' || call.text [ length - 1 ] == L' ' ) )
				call.text [ --length ] = 0;

			types += import_note ( prototypes, address, call.text ) ? 1 : 0;

		}

	}

	log ( names + notes_added + types ? log_kind::GOOD : log_kind::WARN, base::writer ( ).add ( L"Imported " ).grouped ( static_cast < uint64_t > ( names ) ).add ( L" names, " ).grouped ( static_cast < uint64_t > ( notes_added ) ).add ( L" comments and " ).grouped ( static_cast < uint64_t > ( types ) ).add ( L" prototypes from the IDA script " ).add ( path ).add ( L"." ).text ( ) );

	return names + notes_added + types;

}

int32_t ui::app::import_ghidra ( const wchar_t* text, const wchar_t* path ) {

	wchar_t value [ 1024 ];
	uint64_t image_base = file.base;
	const wchar_t* program = nullptr;

	for ( const wchar_t* at = text; *at && !program; at++ ) {

		if ( at [ 0 ] == L'<' && at [ 1 ] == L'P' && at [ 2 ] == L'R' && at [ 3 ] == L'O' && at [ 4 ] == L'G' && at [ 5 ] == L'R' && at [ 6 ] == L'A' && at [ 7 ] == L'M' )
			program = at;

	}

	if ( program ) {

		const wchar_t* end = program;

		while ( *end && *end != L'>' )
			end++;

		if ( interop_attribute ( program + 1, end, L"IMAGE_BASE", value, 64 ) ) {

			const wchar_t* digits = value;
			uint64_t parsed = 0;

			if ( digits [ 0 ] == L'0' && ( digits [ 1 ] == L'x' || digits [ 1 ] == L'X' ) )
				digits += 2;

			if ( interop_hex_token ( digits, base::text_length ( digits ), parsed ) )
				image_base = parsed;

		}

	}

	auto address_of = [ & ] ( const wchar_t* raw, uint64_t& out ) {

		const wchar_t* digits = raw;

		for ( const wchar_t* p = raw; *p; p++ ) {

			if ( *p == L':' )
				digits = p + 1;

		}

		if ( digits [ 0 ] == L'0' && ( digits [ 1 ] == L'x' || digits [ 1 ] == L'X' ) )
			digits += 2;

		uint64_t parsed = 0;

		if ( !interop_hex_token ( digits, base::text_length ( digits ), parsed ) )
			return false;

		out = parsed - image_base + file.base;

		return true;

	};

	auto default_name = [ ] ( const wchar_t* name ) {

		const wchar_t* prefixes [ 6 ] = { L"FUN_", L"LAB_", L"DAT_", L"PTR_", L"SUB_", L"thunk_FUN_" };

		for ( const wchar_t* prefix : prefixes ) {

			int32_t k = 0;

			while ( prefix [ k ] && name [ k ] == prefix [ k ] )
				k++;

			if ( !prefix [ k ] )
				return true;

		}

		return false;

	};

	auto element_text = [ ] ( const wchar_t* open_end, wchar_t* out, int32_t room ) {

		const wchar_t* at = open_end + 1;
		int32_t k = 0;

		while ( *at && !( at [ 0 ] == L'<' && at [ 1 ] == L'/' ) && k < room - 1 )
			out [ k++ ] = *at++;

		out [ k ] = 0;
		interop_unescape_xml ( out );

	};

	int32_t names = 0;
	int32_t comments_added = 0;
	int32_t types = 0;
	uint64_t function_entry = 0;

	for ( const wchar_t* at = text; *at; at++ ) {

		if ( *at != L'<' )
			continue;

		const wchar_t* tag = at + 1;
		const wchar_t* end = tag;

		while ( *end && *end != L'>' )
			end++;

		if ( !*end )
			break;

		auto named = [ & ] ( const wchar_t* word ) {

			int32_t k = 0;

			while ( word [ k ] && tag [ k ] == word [ k ] )
				k++;

			return !word [ k ] && ( tag [ k ] == L' ' || tag [ k ] == L'>' || tag [ k ] == L'/' || tag [ k ] == L'\n' || tag [ k ] == L'\r' || tag [ k ] == L'\t' );

		};

		uint64_t address = 0;
		wchar_t name [ 512 ];
		wchar_t raw [ 64 ];

		if ( named ( L"SYMBOL" ) ) {

			wchar_t source [ 32 ] = { };

			interop_attribute ( tag, end, L"SOURCE_TYPE", source, 32 );

			if ( interop_attribute ( tag, end, L"ADDRESS", raw, 64 ) && interop_attribute ( tag, end, L"NAME", name, 512 ) && address_of ( raw, address ) && !base::same_text ( source, L"DEFAULT" ) && !default_name ( name ) )
				names += import_note ( renamed, address, name ) ? 1 : 0;

		} else if ( named ( L"FUNCTION" ) ) {

			function_entry = 0;

			if ( interop_attribute ( tag, end, L"ENTRY_POINT", raw, 64 ) && address_of ( raw, address ) ) {

				function_entry = address;

				if ( interop_attribute ( tag, end, L"NAME", name, 512 ) && !default_name ( name ) )
					names += import_note ( renamed, address, name ) ? 1 : 0;

			}

		} else if ( named ( L"TYPEINFO_CMT" ) && function_entry ) {

			element_text ( end, value, 1024 );
			types += import_note ( prototypes, function_entry, value ) ? 1 : 0;

		} else if ( named ( L"REGULAR_CMT" ) && function_entry ) {

			element_text ( end, value, 1024 );
			comments_added += import_note ( notes, function_entry, value ) ? 1 : 0;

		} else if ( named ( L"/FUNCTION" ) ) {

			function_entry = 0;

		} else if ( named ( L"COMMENT" ) ) {

			wchar_t kind [ 32 ] = { };

			interop_attribute ( tag, end, L"TYPE", kind, 32 );

			if ( interop_attribute ( tag, end, L"ADDRESS", raw, 64 ) && address_of ( raw, address ) ) {

				element_text ( end, value, 1024 );

				bool block = base::same_text ( kind, L"plate" ) || base::same_text ( kind, L"pre" );

				comments_added += import_note ( block ? notes : comments, address, value ) ? 1 : 0;

			}

		}

		at = end;

	}

	log ( names + comments_added + types ? log_kind::GOOD : log_kind::WARN, base::writer ( ).add ( L"Imported " ).grouped ( static_cast < uint64_t > ( names ) ).add ( L" names, " ).grouped ( static_cast < uint64_t > ( comments_added ) ).add ( L" comments and " ).grouped ( static_cast < uint64_t > ( types ) ).add ( L" prototypes from the Ghidra export " ).add ( path ).add ( L"." ).text ( ) );

	return names + comments_added + types;

}

void ui::app::export_idc ( ) {

	if ( !file.loaded ( ) )
		return;

	base::list < wchar_t > out;
	base::writer target;
	int32_t written = 0;

	interop_put ( out, L"#include <idc.idc>\n\nstatic main ( ) {\n\n\tauto base = get_imagebase ( );\n\n" );

	if ( db && analysis_applied ) {

		for ( const analysis::function_info& item : db->functions ) {

			interop_put ( out, L"\tadd_func ( base + " );
			interop_put_offset ( out, item.start - file.base );
			interop_put ( out, L" );\n" );

		}

		interop_put ( out, L"\n" );

	}

	for ( const user_name& item : renamed ) {

		interop_put ( out, L"\tset_name ( base + " );
		interop_put_offset ( out, item.address - file.base );
		interop_put ( out, L", " );
		interop_put_quoted ( out, item.text.get ( ) );
		interop_put ( out, L", SN_NOWARN | SN_NOCHECK );\n" );
		written++;

	}

	for ( const user_name& item : comments ) {

		interop_put ( out, L"\tset_cmt ( base + " );
		interop_put_offset ( out, item.address - file.base );
		interop_put ( out, L", " );
		interop_put_quoted ( out, item.text.get ( ) );
		interop_put ( out, L", 0 );\n" );
		written++;

	}

	for ( const user_name& item : notes ) {

		interop_put ( out, L"\tset_func_cmt ( base + " );
		interop_put_offset ( out, item.address - file.base );
		interop_put ( out, L", " );
		interop_put_quoted ( out, item.text.get ( ) );
		interop_put ( out, L", 1 );\n" );
		written++;

	}

	for ( const user_name& item : prototypes ) {

		base::writer typed;

		typed.add ( item.text.get ( ) ).add ( L";" );
		interop_put ( out, L"\tSetType ( base + " );
		interop_put_offset ( out, item.address - file.base );
		interop_put ( out, L", " );
		interop_put_quoted ( out, typed.text ( ) );
		interop_put ( out, L" );\n" );
		written++;

	}

	interop_put ( out, L"\n\tmsg ( \"Plumb: names, comments and prototypes applied.\\n\" );\n\n}\n" );

	if ( write_beside ( L".idc", out, target ) )
		log ( log_kind::GOOD, base::writer ( ).add ( L"Wrote " ).grouped ( static_cast < uint64_t > ( written ) ).add ( L" names, comments and prototypes for IDA to " ).add ( target.text ( ) ).add ( L". Run it with File > Script file." ).text ( ) );
	else
		log ( log_kind::FAIL, L"Couldn't write the IDC script." );

}

void ui::app::export_ghidra ( ) {

	if ( !file.loaded ( ) )
		return;

	base::list < wchar_t > out;
	base::writer target;
	int32_t written = 0;

	interop_put ( out, L"# Names, comments and prototypes from Plumb. Run it in Ghidra's Script Manager.\n" );
	interop_put ( out, L"from ghidra.program.model.symbol import SourceType\n" );
	interop_put ( out, L"from ghidra.app.cmd.function import ApplyFunctionSignatureCmd\n" );
	interop_put ( out, L"from ghidra.app.util.parser import FunctionSignatureParser\n\n" );
	interop_put ( out, L"base = currentProgram.getImageBase()\n\n" );
	interop_put ( out, L"def at(rva):\n    return base.add(rva)\n\n" );
	interop_put ( out, L"def function(rva):\n    if getFunctionAt(at(rva)) is None:\n        createFunction(at(rva), None)\n\n" );
	interop_put ( out, L"def name(rva, text):\n    owner = getFunctionAt(at(rva))\n    if owner is not None:\n        owner.setName(text, SourceType.USER_DEFINED)\n    else:\n        createLabel(at(rva), text, True, SourceType.USER_DEFINED)\n\n" );
	interop_put ( out, L"def comment(rva, text):\n    setEOLComment(at(rva), text)\n\n" );
	interop_put ( out, L"def note(rva, text):\n    setPlateComment(at(rva), text)\n\n" );
	interop_put ( out, L"def prototype(rva, text):\n    owner = getFunctionAt(at(rva))\n    if owner is None:\n        return\n    try:\n        parser = FunctionSignatureParser(currentProgram.getDataTypeManager(), None)\n        signature = parser.parse(owner.getSignature(), text)\n        ApplyFunctionSignatureCmd(owner.getEntryPoint(), signature, SourceType.USER_DEFINED).applyTo(currentProgram)\n    except Exception:\n        pass\n\n" );

	if ( db && analysis_applied ) {

		for ( const analysis::function_info& item : db->functions ) {

			interop_put ( out, L"function(" );
			interop_put_offset ( out, item.start - file.base );
			interop_put ( out, L")\n" );

		}

	}

	auto emit = [ & ] ( const wchar_t* call, const base::list < user_name >& list ) {

		for ( const user_name& item : list ) {

			interop_put ( out, call );
			interop_put ( out, L"(" );
			interop_put_offset ( out, item.address - file.base );
			interop_put ( out, L", " );
			interop_put_quoted ( out, item.text.get ( ) );
			interop_put ( out, L")\n" );
			written++;

		}

	};

	emit ( L"name", renamed );
	emit ( L"comment", comments );
	emit ( L"note", notes );
	emit ( L"prototype", prototypes );
	interop_put ( out, L"\nprint(\"Plumb: names, comments and prototypes applied.\")\n" );

	if ( write_beside ( L".ghidra.py", out, target ) )
		log ( log_kind::GOOD, base::writer ( ).add ( L"Wrote " ).grouped ( static_cast < uint64_t > ( written ) ).add ( L" names, comments and prototypes for Ghidra to " ).add ( target.text ( ) ).add ( L"." ).text ( ) );
	else
		log ( log_kind::FAIL, L"Couldn't write the Ghidra script." );

}

int32_t ui::app::import_names ( const wchar_t* path ) {

	base::list < wchar_t > text;

	if ( !load_text_file ( path, text ) ) {

		log ( log_kind::FAIL, base::writer ( ).add ( L"Couldn't read " ).add ( path ).add ( L"." ).text ( ) );

		return -1;

	}

	text.push ( 0 );

	int32_t added = 0;
	const wchar_t* at = text.data ( );
	import_format format = interop_detect ( path, text.data ( ) );

	remember_undo ( );

	if ( format != import_format::MAP ) {

		added = format == import_format::IDC ? import_idc ( text.data ( ), path ) : import_ghidra ( text.data ( ), path );

		if ( added ) {

			names_revision++;
			annotation_revision++;
			code_cache.clear ( );
			refresh_filter ( panel::FUNCTIONS );
			changed ( );

		}

		return added;

	}

	while ( *at ) {

		const wchar_t* tokens [ 4 ] = { };
		int32_t lengths [ 4 ] = { };
		int32_t count = 0;

		while ( *at && *at != L'\n' ) {

			while ( *at == L' ' || *at == L'\t' || *at == L'\r' )
				at++;

			if ( !*at || *at == L'\n' )
				break;

			const wchar_t* start = at;

			while ( *at && *at != L' ' && *at != L'\t' && *at != L'\r' && *at != L'\n' )
				at++;

			if ( count < 4 ) {

				tokens [ count ] = start;
				lengths [ count ] = static_cast < int32_t > ( at - start );
				count++;

			}

		}

		if ( *at == L'\n' )
			at++;

		const wchar_t* name = nullptr;
		int32_t name_length = 0;
		uint64_t address = 0;
		bool segmented = count >= 3 && lengths [ 0 ] > 5 && tokens [ 0 ] [ 4 ] == L':';

		if ( segmented && interop_hex_token ( tokens [ 2 ], lengths [ 2 ], address ) ) {

			name = tokens [ 1 ];
			name_length = lengths [ 1 ];

		} else if ( count >= 3 && lengths [ 1 ] == 1 && interop_hex_token ( tokens [ 0 ], lengths [ 0 ], address ) ) {

			name = tokens [ 2 ];
			name_length = lengths [ 2 ];

		} else if ( count >= 2 && interop_hex_token ( tokens [ 0 ], lengths [ 0 ], address ) ) {

			name = tokens [ 1 ];
			name_length = lengths [ 1 ];

		}

		uint64_t offset = 0;

		if ( !name || name_length <= 0 || name_length > 250 || !address || !file.offset_of ( address, offset ) )
			continue;

		bool letter = ( name [ 0 ] >= L'a' && name [ 0 ] <= L'z' ) || ( name [ 0 ] >= L'A' && name [ 0 ] <= L'Z' ) || name [ 0 ] == L'_' || name [ 0 ] == L'?' || name [ 0 ] == L'$' || name [ 0 ] == L'@' || name [ 0 ] == L'.';

		if ( !letter || user_text ( renamed, address ) )
			continue;

		wchar_t copy [ 256 ];
		wchar_t clean [ 256 ];

		for ( int32_t i = 0; i < name_length; i++ )
			copy [ i ] = name [ i ];

		copy [ name_length ] = 0;

		if ( !clean_name ( copy, clean, 250 ) )
			continue;

		set_user_text ( renamed, address, clean );
		added++;

	}

	if ( added ) {

		names_revision++;
		annotation_revision++;
		code_cache.clear ( );
		refresh_filter ( panel::FUNCTIONS );
		changed ( );

	}

	log ( added ? log_kind::GOOD : log_kind::WARN, base::writer ( ).add ( L"Imported " ).grouped ( static_cast < uint64_t > ( added ) ).add ( added == 1 ? L" name from " : L" names from " ).add ( path ).add ( L"." ).text ( ) );

	return added;

}
