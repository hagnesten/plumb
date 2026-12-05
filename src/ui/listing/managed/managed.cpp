#include "ui/listing/managed/managed.h"
#include "cil/printer/printer.h"
#include "jvm/printer/printer.h"
#include "loader/clr/metadata/metadata.h"
#include "loader/clr/names/names.h"
#include "loader/jvm/classfile/classfile.h"
#include "loader/jvm/names/names.h"
#include "analysis/jvm/jvm.h"
#include "base/strings/strings.h"

void ui::managed_put_text ( token_line& line, const wchar_t* text, x86::token type, uint64_t target ) {

	int32_t length = base::text_length ( text );
	int32_t room = 396 - line.length;

	if ( room <= 0 )
		return;

	if ( length > room ) {

		wchar_t cut [ 400 ];

		for ( int32_t i = 0; i < room - 3; i++ )
			cut [ i ] = text [ i ];

		cut [ room - 3 ] = L'.';
		cut [ room - 2 ] = L'.';
		cut [ room - 1 ] = L'.';
		cut [ room ] = 0;
		line.put ( cut, room, type, target );

		return;

	}

	line.put ( text, length, type, target );

}

void ui::managed_put_label ( token_line& line, const app* owner, uint64_t target ) {

	wchar_t name [ 200 ];

	if ( owner && owner->symbol_name ( target, true, name, 200 ) )
		managed_put_text ( line, name, x86::token::SYMBOL, target );
	else {

		base::writer text;

		text.hex ( target );
		managed_put_text ( line, text.text ( ), x86::token::ADDRESS, target );

	}

}

void ui::managed_cil_operand ( const analysis::managed_ins& ins, token_line& line, const app* owner ) {

	const cil::instruction& il = ins.il;
	const loader::clr::model* source = owner ? owner->file.dotnet : nullptr;
	base::writer text;

	switch ( il.kind ) {

		case cil::operand::BRANCH8:
		case cil::operand::BRANCH32:
			managed_put_label ( line, owner, il.target ( ) );
			return;

		case cil::operand::SWITCH:

			managed_put_text ( line, L"(", x86::token::PUNCT, 0 );

			for ( uint32_t i = 0; i < il.cases; i++ ) {

				if ( i )
					managed_put_text ( line, L", ", x86::token::PUNCT, 0 );

				managed_put_label ( line, owner, il.case_target ( i ) );

			}

			managed_put_text ( line, L")", x86::token::PUNCT, 0 );

			return;

		case cil::operand::METHOD:
		case cil::operand::FIELD:
		case cil::operand::TYPE:
		case cil::operand::TOKEN:
		case cil::operand::SIGNATURE:
		case cil::operand::STRING: {

			uint64_t target = 0;

			if ( !source ) {

				text.add ( L"0x" ).hex ( il.token, 8 );
				managed_put_text ( line, text.text ( ), x86::token::NUMBER, 0 );

				return;

			}

			loader::clr::generic_scope caller = loader::clr::method_scope ( *source, source->method_at ( ins.origin ) );

			if ( il.kind == cil::operand::METHOD || il.kind == cil::operand::FIELD )
				loader::clr::member_name ( *source, il.token, text, &caller );
			else if ( il.kind == cil::operand::TYPE )
				loader::clr::type_token_name ( *source, il.token, text, 0, &caller );
			else if ( il.kind == cil::operand::STRING )
				loader::clr::string_text ( *source, il.token, text, 300 );
			else
				loader::clr::token_text ( *source, il.token, text, &caller );

			if ( il.kind == cil::operand::METHOD )
				target = ins.direct ? ins.target : 0;
			else if ( il.kind == cil::operand::STRING )
				target = source->user_string_address ( il.token & 0xFFFFFF );
			else if ( ( il.token >> 24 ) == 0x04 )
				target = source->field_address ( il.token & 0xFFFFFF );

			managed_put_text ( line, text.text ( ), x86::token::SYMBOL, target );

			return;

		}

		default: {

			wchar_t value [ 64 ];
			cil::text_line piece = { value, 64, 0 };

			value [ 0 ] = 0;
			cil::put_operand ( piece, il, ins.origin, nullptr );
			managed_put_text ( line, value, x86::token::NUMBER, 0 );

			return;

		}

	}

}

void ui::managed_jvm_operand ( const analysis::managed_ins& ins, token_line& line, const app* owner ) {

	const jvm::instruction& java = ins.java;

	switch ( java.kind ) {

		case jvm::operand::BRANCH16:
		case jvm::operand::BRANCH32:
			managed_put_label ( line, owner, java.target ( ) );
			return;

		case jvm::operand::TABLE:
		case jvm::operand::LOOKUP:

			managed_put_text ( line, L"{ ", x86::token::PUNCT, 0 );

			for ( uint32_t i = 0; i <= java.cases; i++ ) {

				base::writer key;

				if ( i < java.cases )
					key.number ( java.case_key ( i ) );
				else
					key.add ( L"default" );

				managed_put_text ( line, key.text ( ), i < java.cases ? x86::token::NUMBER : x86::token::PREFIX, 0 );
				managed_put_text ( line, L": ", x86::token::PUNCT, 0 );
				managed_put_label ( line, owner, i < java.cases ? java.case_target ( i ) : java.fallback_target ( ) );
				managed_put_text ( line, i < java.cases ? L", " : L" }", x86::token::PUNCT, 0 );

			}

			return;

		case jvm::operand::ARRAY:

			if ( java.value >= 4 && java.value < 12 ) {

				wchar_t name [ 16 ];
				int32_t i = 0;

				for ( ; jvm::array_types [ java.value ] [ i ]; i++ )
					name [ i ] = static_cast < wchar_t > ( jvm::array_types [ java.value ] [ i ] );

				name [ i ] = 0;
				managed_put_text ( line, name, x86::token::PREFIX, 0 );

				return;

			}

			break;

		default:
			break;

	}

	wchar_t value [ 64 ];
	jvm::text_line piece = { value, 64, 0 };

	value [ 0 ] = 0;
	jvm::put_operand ( piece, java, nullptr );
	managed_put_text ( line, value, x86::token::NUMBER, 0 );

}

void ui::managed_label_text ( base::writer& out, uint64_t offset, bool cil ) {

	if ( cil )
		out.add ( L"IL_" ).hex ( offset, 4 );
	else
		out.add ( L"L" ).number ( static_cast < int64_t > ( offset ) );

}

void ui::format_managed ( const analysis::managed_ins& ins, token_line& line, const app* owner ) {

	wchar_t text [ 48 ];
	const char* name = ins.name ( );
	int32_t length = 0;

	while ( name [ length ] && length < 47 ) {

		text [ length ] = static_cast < wchar_t > ( name [ length ] );
		length++;

	}

	text [ length ] = 0;
	line.put ( text, length, x86::token::MNEMONIC, 0 );

	bool operands = ins.scripted ( ) ? ins.script.has_operand : ( ins.cpu == analysis::isa::CIL ? ins.il.kind != cil::operand::NONE : ins.java.kind != jvm::operand::NONE );

	if ( !operands )
		return;

	line.put ( L" ", 1, x86::token::TEXT, 0 );

	if ( ins.scripted ( ) ) {

		if ( ins.script.labeled ) {

			if ( ins.script.text [ 0 ] ) {

				managed_put_text ( line, ins.script.text, x86::token::NUMBER, 0 );
				line.put ( L" ", 1, x86::token::TEXT, 0 );

			}

			managed_put_label ( line, owner, ins.script.target );

		} else
			managed_put_text ( line, ins.script.text, x86::token::NUMBER, 0 );

		return;

	}

	if ( ins.cpu == analysis::isa::CIL )
		managed_cil_operand ( ins, line, owner );
	else
		managed_jvm_operand ( ins, line, owner );

}

ui::tone ui::managed_tone ( const analysis::managed_ins& ins ) {

	switch ( ins.control ) {

		case x86::flow::CALL:
			return tone::FUNCTION;

		case x86::flow::JUMP:
		case x86::flow::BRANCH:
		case x86::flow::RETURN:
			return tone::CONTROL;

		case x86::flow::STOP:
			return tone::DANGER;

		default:
			break;

	}

	return analysis::managed_nop ( ins ) ? tone::INK_FAINT : tone::MNEMONIC;

}

bool ui::managed_note ( const app& owner, const analysis::managed_ins& ins, base::writer& out, tone& color, uint64_t& target ) {

	const loader::binary& file = owner.file;
	bool cil = ins.cpu == analysis::isa::CIL;
	uint64_t offset = ins.address - ins.origin;
	base::writer handlers;

	if ( cil && file.dotnet ) {

		const loader::clr::model& source = *file.dotnet;
		int32_t method = source.method_at ( ins.address );

		if ( method >= 0 ) {

			const loader::clr::method_info& item = source.methods [ static_cast < size_t > ( method ) ];

			for ( int32_t i = 0; i < item.clause_count; i++ ) {

				const loader::clr::clause& part = source.clauses [ static_cast < size_t > ( item.first_clause + i ) ];

				if ( part.try_offset == offset ) {

					handlers.add ( handlers.size ( ) ? L", " : L"; " ).add ( L".try to " );
					managed_label_text ( handlers, part.try_offset + part.try_length, true );
					handlers.add ( L", handler " );
					managed_label_text ( handlers, part.handler_offset, true );

				}

				if ( part.handler_offset == offset || ( ( part.flags & 7 ) == loader::clr::CLAUSE_FILTER && part.extra == offset ) ) {

					handlers.add ( handlers.size ( ) ? L", " : L"; " );

					if ( part.handler_offset == offset )
						loader::clr::clause_text ( source, part, handlers );
					else
						handlers.add ( L"filter" );

					handlers.add ( L" for try " );
					managed_label_text ( handlers, part.try_offset, true );
					handlers.add ( L"-" );
					managed_label_text ( handlers, part.try_offset + part.try_length, true );

				}

			}

		}

	}

	if ( !cil && file.java ) {

		const loader::jvm::model& source = *file.java;
		int32_t method = ins.origin >= file.base ? source.method_at ( ins.origin - file.base ) : -1;

		if ( method >= 0 ) {

			const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( method ) ];

			for ( uint32_t i = 0; i < item.handler_count; i++ ) {

				loader::jvm::handler part = source.handler_at ( method, i );

				if ( part.start == offset ) {

					handlers.add ( handlers.size ( ) ? L", " : L"; " ).add ( L"try to " );
					managed_label_text ( handlers, part.end, false );
					handlers.add ( L", handler " );
					managed_label_text ( handlers, part.target, false );

				}

				if ( part.target == offset ) {

					handlers.add ( handlers.size ( ) ? L", " : L"; " ).add ( L"catch " );
					loader::jvm::handler_text ( source, item.owner, part, handlers );
					handlers.add ( L" for try " );
					managed_label_text ( handlers, part.start, false );
					handlers.add ( L"-" );
					managed_label_text ( handlers, part.end, false );

				}

			}

		}

		if ( ins.java.pooled ( ) ) {

			int32_t owner_class = analysis::jvm_owner ( file, ins.address );
			base::writer comment;

			if ( owner_class >= 0 && loader::jvm::pool_comment ( source, owner_class, ins.java.index, comment ) ) {

				const loader::jvm::pool_entry* entry = source.entry ( owner_class, ins.java.index );

				out.add ( L"; " ).add ( comment.text ( ) );

				if ( handlers.size ( ) )
					out.add ( L"  " ).add ( handlers.text ( ) );

				color = ins.direct ? tone::FUNCTION : ( entry && entry->tag == loader::jvm::POOL_STRING ? tone::STRING : tone::COMMENT );
				target = ins.direct ? ins.target : 0;

				return true;

			}

		}

	}

	if ( !handlers.size ( ) )
		return false;

	out.add ( handlers.text ( ) );
	color = tone::COMMENT;
	target = 0;

	return true;

}

void ui::managed_summary ( const app& owner, uint64_t function, base::writer& out ) {

	const loader::binary& file = owner.file;

	if ( file.dotnet && file.arch == loader::machine::CIL ) {

		int32_t method = file.dotnet->method_at ( function );

		if ( method < 0 )
			return;

		const loader::clr::method_info& item = file.dotnet->methods [ static_cast < size_t > ( method ) ];

		out.add ( L", maxstack " ).number ( item.max_stack );

		if ( item.locals ) {

			loader::clr::generic_scope scope = loader::clr::method_scope ( *file.dotnet, method );

			out.add ( L", locals (" );
			loader::clr::locals_text ( *file.dotnet, item.locals, out, &scope );
			out.add ( L")" );

		}

		if ( item.clause_count )
			out.add ( L", " ).number ( item.clause_count ).add ( item.clause_count == 1 ? L" handler" : L" handlers" );

		return;

	}

	if ( file.java && function >= file.base ) {

		int32_t method = file.java->method_at ( function - file.base );

		if ( method < 0 )
			return;

		const loader::jvm::method_info& item = file.java->methods [ static_cast < size_t > ( method ) ];

		out.add ( L", stack " ).number ( item.max_stack ).add ( L", locals " ).number ( item.max_locals );

		if ( item.handler_count )
			out.add ( L", " ).number ( item.handler_count ).add ( item.handler_count == 1 ? L" handler" : L" handlers" );

	}

}