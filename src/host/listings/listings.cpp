#ifdef PLUMB_HARNESS

#include "host/listings/listings.h"
#include "cil/decoder/decoder.h"
#include "jvm/decoder/decoder.h"
#include "jvm/printer/printer.h"
#include "loader/clr/metadata/metadata.h"
#include "loader/clr/names/names.h"
#include "loader/jvm/classfile/classfile.h"
#include "loader/jvm/names/names.h"
#include "base/utf8/utf8.h"
#include "analysis/managed/managed.h"
#include "loader/script/model/model.h"

void host::listing_emit ( base::list < char >& out, const base::writer& line ) {

	char utf8 [ 8200 ];
	int32_t length = base::utf8_from_wide ( line.text ( ), line.size ( ), utf8, 8199 );

	for ( int32_t i = 0; i < length; i++ )
		out.push ( utf8 [ i ] );

	out.push ( '\n' );

}

void host::listing_pad ( base::writer& line, int32_t column ) {

	while ( line.size ( ) < column )
		line.add ( L' ' );

}

void host::listing_il_label ( base::writer& line, uint32_t offset ) {

	wchar_t text [ 16 ];
	cil::text_line piece = { text, 16, 0 };

	piece.put ( L"IL_" );
	cil::put_hex ( piece, offset, 4 );
	line.add ( text );

}

void host::listing_cil_method ( const loader::binary& file, int32_t index, base::list < char >& out, uint64_t& decoded, uint64_t& bad, uint64_t& bytes ) {

	const loader::clr::model& source = *file.dotnet;
	const loader::clr::method_info& item = source.methods [ static_cast < size_t > ( index ) ];
	host::metadata_names names;
	base::writer line;
	uint64_t offset = 0;

	names.file = &file;
	line.add ( L".method " );
	loader::clr::method_header ( source, index, line );
	listing_emit ( out, line );
	line.clear ( );
	line.add ( L"  // rva 0x" ).hex ( item.rva ).add ( L", code " ).hex ( item.code ).add ( L", " ).number ( item.code_size ).add ( L" bytes, maxstack " ).number ( item.max_stack );

	if ( item.locals ) {

		loader::clr::generic_scope scope = loader::clr::method_scope ( source, index );

		line.add ( L", locals (" );
		loader::clr::locals_text ( source, item.locals, line, &scope );
		line.add ( L")" );

	}

	listing_emit ( out, line );

	if ( !file.offset_of ( item.code, offset ) )
		return;

	bytes += item.code_size;

	for ( uint32_t at = 0; at < item.code_size; ) {

		cil::instruction ins;
		wchar_t text [ 1200 ];

		line.clear ( );
		line.hex ( item.code + at ).add ( L"|" );
		listing_il_label ( line, at );
		line.add ( L": " );

		if ( cil::decode ( file.data + offset + at, item.code_size - at, item.code + at, ins ) ) {

			cil::format_text ( ins, text, 1200, item.code, &names );
			line.add ( text );
			at += ins.length;
			decoded++;

		} else {

			line.add ( L"(bad)" );
			at++;
			bad++;

		}

		listing_emit ( out, line );

	}

	for ( int32_t i = 0; i < item.clause_count; i++ ) {

		const loader::clr::clause& part = source.clauses [ static_cast < size_t > ( item.first_clause + i ) ];

		line.clear ( );
		line.add ( L"  .try " );
		listing_il_label ( line, part.try_offset );
		line.add ( L" to " );
		listing_il_label ( line, part.try_offset + part.try_length );
		line.add ( L' ' );

		if ( ( part.flags & 7 ) == loader::clr::CLAUSE_FILTER ) {

			line.add ( L"filter " );
			listing_il_label ( line, part.extra );

		} else
			loader::clr::clause_text ( source, part, line );

		line.add ( L" handler " );
		listing_il_label ( line, part.handler_offset );
		line.add ( L" to " );
		listing_il_label ( line, part.handler_offset + part.handler_length );
		listing_emit ( out, line );

	}

}

void host::listing_jvm_method ( const loader::binary& file, int32_t index, base::list < char >& out, uint64_t& decoded, uint64_t& bad, uint64_t& bytes ) {

	const loader::jvm::model& source = *file.java;
	const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( index ) ];
	base::writer line;
	uint64_t code = file.base + item.code;

	loader::jvm::method_header ( source, index, line );
	line.add ( L';' );
	listing_emit ( out, line );
	line.clear ( );
	line.add ( L"  Code: stack=" ).number ( item.max_stack ).add ( L", locals=" ).number ( item.max_locals ).add ( L", at " ).hex ( code );
	listing_emit ( out, line );
	bytes += item.code_size;

	for ( uint32_t at = 0; at < item.code_size; ) {

		jvm::instruction ins;
		jvm::text_line piece;
		wchar_t text [ 1200 ];

		line.clear ( );
		line.hex ( code + at ).add ( L"|" );

		base::writer number;

		number.number ( at );
		listing_pad ( line, line.size ( ) + 8 - number.size ( ) );
		line.add ( number.text ( ) ).add ( L": " );

		if ( !jvm::decode ( file.data + item.code + at, item.code_size - at, code + at, code, ins ) ) {

			line.add ( L"(bad)" );
			listing_emit ( out, line );
			at++;
			bad++;

			continue;

		}

		int32_t start = line.size ( );

		line.add ( ins.name );
		decoded++;

		if ( ins.kind == jvm::operand::TABLE || ins.kind == jvm::operand::LOOKUP ) {

			int32_t indent = start;

			listing_pad ( line, start + 14 );
			line.add ( L"{ // " );

			if ( ins.kind == jvm::operand::TABLE )
				line.number ( ins.low ).add ( L" to " ).number ( ins.high );
			else
				line.number ( ins.cases );

			listing_emit ( out, line );

			for ( uint32_t c = 0; c <= ins.cases; c++ ) {

				base::writer key;

				line.clear ( );

				if ( c < ins.cases )
					key.number ( ins.case_key ( c ) );
				else
					key.add ( L"default" );

				listing_pad ( line, indent + 20 - key.size ( ) );
				line.add ( key.text ( ) ).add ( L": " ).number ( static_cast < int64_t > ( ( c < ins.cases ? ins.case_target ( c ) : ins.fallback_target ( ) ) - code ) );
				listing_emit ( out, line );

			}

			line.clear ( );
			listing_pad ( line, indent );
			line.add ( L"}" );
			listing_emit ( out, line );
			at += ins.length;

			continue;

		}

		if ( ins.kind != jvm::operand::NONE ) {

			piece = { text, 1200, 0 };
			text [ 0 ] = 0;
			jvm::put_operand ( piece, ins, nullptr );
			listing_pad ( line, start + 13 );
			line.add ( L' ' ).add ( text );

			if ( ins.pooled ( ) ) {

				base::writer comment;
				int32_t owner = item.owner;

				if ( loader::jvm::pool_comment ( source, owner, ins.index, comment ) ) {

					listing_pad ( line, start + 33 );
					line.add ( L" // " ).add ( comment.text ( ) );

				}

			}

		}

		listing_emit ( out, line );
		at += ins.length;

	}

	if ( item.handler_count ) {

		line.clear ( );
		line.add ( L"  Exception table:" );
		listing_emit ( out, line );
		line.clear ( );
		line.add ( L"     from    to  target type" );
		listing_emit ( out, line );

		for ( uint32_t i = 0; i < item.handler_count; i++ ) {

			loader::jvm::handler part = source.handler_at ( index, i );
			base::writer cell;

			line.clear ( );
			cell.number ( part.start );
			listing_pad ( line, 9 - cell.size ( ) );
			line.add ( cell.text ( ) );
			cell.clear ( );
			cell.number ( part.end );
			listing_pad ( line, 15 - cell.size ( ) );
			line.add ( cell.text ( ) );
			cell.clear ( );
			cell.number ( part.target );
			listing_pad ( line, 21 - cell.size ( ) );
			line.add ( cell.text ( ) ).add ( L"   " );

			if ( part.type )
				line.add ( L"Class " );

			loader::jvm::handler_text ( source, item.owner, part, line );
			listing_emit ( out, line );

		}

	}

}

bool host::metadata_names::token ( const cil::instruction& ins, wchar_t* out, int32_t room ) {

	if ( !file || !file->dotnet )
		return false;

	const loader::clr::model& source = *file->dotnet;
	base::writer text;
	loader::clr::generic_scope caller = loader::clr::method_scope ( source, source.method_at ( ins.address ) );

	switch ( ins.kind ) {

		case cil::operand::METHOD:
		case cil::operand::FIELD:
			loader::clr::member_name ( source, ins.token, text, &caller );
			break;

		case cil::operand::TYPE:
			loader::clr::type_token_name ( source, ins.token, text, 0, &caller );
			break;

		case cil::operand::STRING:
			loader::clr::string_text ( source, ins.token, text, 300 );
			break;

		default:
			loader::clr::token_text ( source, ins.token, text, &caller );
			break;

	}

	int32_t i = 0;

	for ( ; i < text.size ( ) && i < room - 1; i++ )
		out [ i ] = text.text ( ) [ i ];

	out [ i ] = 0;

	return true;

}

bool host::managed_listing ( const loader::binary& file, base::list < char >& out, uint64_t& decoded, uint64_t& bad, uint64_t& bytes ) {

	if ( file.arch == loader::machine::CIL && file.dotnet ) {

		for ( int32_t index : file.dotnet->by_code )
			listing_cil_method ( file, index, out, decoded, bad, bytes );

		return true;

	}

	if ( file.arch == loader::machine::JVM && file.java ) {

		const loader::jvm::model& source = *file.java;

		for ( int32_t c = 0; c < source.classes.count ( ); c++ ) {

			const loader::jvm::class_info& item = source.classes [ static_cast < size_t > ( c ) ];
			base::writer line;

			line.add ( L"class " );
			loader::jvm::class_title ( source, c, line );
			listing_emit ( out, line );

			for ( int32_t f = 0; f < item.field_count; f++ ) {

				line.clear ( );
				line.add ( L"  " );
				loader::jvm::field_header ( source, item.first_field + f, line );
				line.add ( L';' );
				listing_emit ( out, line );

			}

			for ( int32_t m = 0; m < item.method_count; m++ ) {

				int32_t index = item.first_method + m;

				if ( source.methods [ static_cast < size_t > ( index ) ].body )
					listing_jvm_method ( file, index, out, decoded, bad, bytes );
				else {

					line.clear ( );
					loader::jvm::method_header ( source, index, line );
					line.add ( L';' );
					listing_emit ( out, line );

				}

			}

		}

		return true;

	}

	if ( ( file.arch == loader::machine::PYTHON || file.arch == loader::machine::LUA ) && file.script ) {

		for ( int32_t index = 0; index < file.script->functions.count ( ); index++ )
			listing_script_function ( file, index, out, decoded, bad, bytes );

		return true;

	}

	return false;

}

void host::listing_script_function ( const loader::binary& file, int32_t index, base::list < char >& out, uint64_t& decoded, uint64_t& bad, uint64_t& bytes ) {

	const loader::script_function& item = file.script->functions [ static_cast < size_t > ( index ) ];
	analysis::isa cpu = file.arch == loader::machine::PYTHON ? analysis::isa::PYTHON : analysis::isa::LUA;
	base::writer line;
	uint64_t at = item.address;

	line.add ( L"function " ).add ( item.name.get ( ) ).add ( L" at 0x" ).hex ( item.address ).add ( L", " ).number ( static_cast < int64_t > ( item.size ) ).add ( L" bytes" );
	listing_emit ( out, line );
	bytes += item.size;

	while ( at < item.address + item.size ) {

		analysis::managed_ins ins;

		line.clear ( );

		if ( !analysis::script_read ( file, cpu, at, 0, ins ) ) {

			bad++;
			line.add ( L"  " ).number ( static_cast < int64_t > ( at - item.address ) ).add ( L" ??" );
			listing_emit ( out, line );
			at += file.arch == loader::machine::PYTHON ? 2 : 4;

			continue;

		}

		decoded++;
		line.add ( L"  " ).number ( static_cast < int64_t > ( at - item.address ) );
		listing_pad ( line, 10 );
		line.add ( ins.script.name ).add ( L' ' );
		listing_pad ( line, 46 );
		line.add ( ins.script.text );

		if ( ins.script.labeled || ( ins.script.target && ins.script.control == bytecode::flow::BRANCH ) )
			line.add ( L" -> " ).number ( static_cast < int64_t > ( ins.script.target - item.address ) );

		listing_emit ( out, line );
		at += ins.length;

	}

}

#endif