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

void ui::app::export_idc ( ) {

	if ( !file.loaded ( ) )
		return;

	base::list < wchar_t > out;
	base::writer target;
	int32_t written = 0;

	interop_put (out, L"#include <idc.idc>\n\nstatic main ( ) {\n\n\tauto base = get_imagebase ( );\n\n" );

	if ( db && analysis_applied ) {

		for ( const analysis::function_info& item : db->functions ) {

			interop_put (out, L"\tadd_func ( base + " );
			interop_put_offset (out, item.start - file.base );
			interop_put (out, L" );\n" );

		}

		interop_put (out, L"\n" );

	}

	for ( const user_name& item : renamed ) {

		interop_put (out, L"\tset_name ( base + " );
		interop_put_offset (out, item.address - file.base );
		interop_put (out, L", " );
		interop_put_quoted (out, item.text.get ( ) );
		interop_put (out, L", SN_NOWARN | SN_NOCHECK );\n" );
		written++;

	}

	for ( const user_name& item : comments ) {

		interop_put (out, L"\tset_cmt ( base + " );
		interop_put_offset (out, item.address - file.base );
		interop_put (out, L", " );
		interop_put_quoted (out, item.text.get ( ) );
		interop_put (out, L", 0 );\n" );
		written++;

	}

	for ( const user_name& item : notes ) {

		interop_put (out, L"\tset_func_cmt ( base + " );
		interop_put_offset (out, item.address - file.base );
		interop_put (out, L", " );
		interop_put_quoted (out, item.text.get ( ) );
		interop_put (out, L", 1 );\n" );
		written++;

	}

	for ( const user_name& item : prototypes ) {

		base::writer typed;

		typed.add ( item.text.get ( ) ).add ( L";" );
		interop_put (out, L"\tSetType ( base + " );
		interop_put_offset (out, item.address - file.base );
		interop_put (out, L", " );
		interop_put_quoted (out, typed.text ( ) );
		interop_put (out, L" );\n" );
		written++;

	}

	interop_put (out, L"\n\tmsg ( \"Plumb: names, comments and prototypes applied.\\n\" );\n\n}\n" );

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

	interop_put (out, L"# Names, comments and prototypes from Plumb. Run it in Ghidra's Script Manager.\n" );
	interop_put (out, L"from ghidra.program.model.symbol import SourceType\n" );
	interop_put (out, L"from ghidra.app.cmd.function import ApplyFunctionSignatureCmd\n" );
	interop_put (out, L"from ghidra.app.util.parser import FunctionSignatureParser\n\n" );
	interop_put (out, L"base = currentProgram.getImageBase()\n\n" );
	interop_put (out, L"def at(rva):\n    return base.add(rva)\n\n" );
	interop_put (out, L"def function(rva):\n    if getFunctionAt(at(rva)) is None:\n        createFunction(at(rva), None)\n\n" );
	interop_put (out, L"def name(rva, text):\n    owner = getFunctionAt(at(rva))\n    if owner is not None:\n        owner.setName(text, SourceType.USER_DEFINED)\n    else:\n        createLabel(at(rva), text, True, SourceType.USER_DEFINED)\n\n" );
	interop_put (out, L"def comment(rva, text):\n    setEOLComment(at(rva), text)\n\n" );
	interop_put (out, L"def note(rva, text):\n    setPlateComment(at(rva), text)\n\n" );
	interop_put (out, L"def prototype(rva, text):\n    owner = getFunctionAt(at(rva))\n    if owner is None:\n        return\n    try:\n        parser = FunctionSignatureParser(currentProgram.getDataTypeManager(), None)\n        signature = parser.parse(owner.getSignature(), text)\n        ApplyFunctionSignatureCmd(owner.getEntryPoint(), signature, SourceType.USER_DEFINED).applyTo(currentProgram)\n    except Exception:\n        pass\n\n" );

	if ( db && analysis_applied ) {

		for ( const analysis::function_info& item : db->functions ) {

			interop_put (out, L"function(" );
			interop_put_offset (out, item.start - file.base );
			interop_put (out, L")\n" );

		}

	}

	auto emit = [ & ] ( const wchar_t* call, const base::list < user_name >& list ) {

		for ( const user_name& item : list ) {

			interop_put (out, call );
			interop_put (out, L"(" );
			interop_put_offset (out, item.address - file.base );
			interop_put (out, L", " );
			interop_put_quoted (out, item.text.get ( ) );
			interop_put (out, L")\n" );
			written++;

		}

	};

	emit ( L"name", renamed );
	emit ( L"comment", comments );
	emit ( L"note", notes );
	emit ( L"prototype", prototypes );
	interop_put (out, L"\nprint(\"Plumb: names, comments and prototypes applied.\")\n" );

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

	remember_undo ( );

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

		if ( segmented && interop_hex_token (tokens [ 2 ], lengths [ 2 ], address ) ) {

			name = tokens [ 1 ];
			name_length = lengths [ 1 ];

		} else if ( count >= 3 && lengths [ 1 ] == 1 && interop_hex_token (tokens [ 0 ], lengths [ 0 ], address ) ) {

			name = tokens [ 2 ];
			name_length = lengths [ 2 ];

		} else if ( count >= 2 && interop_hex_token (tokens [ 0 ], lengths [ 0 ], address ) ) {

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
