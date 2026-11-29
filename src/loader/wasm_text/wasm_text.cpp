#include "loader/wasm_text/wasm_text.h"
#include "wasm/decoder/decoder.h"
#include "base/strings/strings.h"

void loader::wasm_text_put ( base::writer& line, wasm::kind type, uint32_t index, const wasm_image& image ) {

	wchar_t text [ 200 ];
	wasm::text_line piece = { text, 200, 0 };

	text [ 0 ] = 0;
	wasm::put_named ( piece, type, index, 0, wasm_name, &image );
	line.add ( text );

}

void loader::wasm_text_value ( wasm_text_state& state, base::writer& line ) {

	wchar_t text [ 200 ];
	wasm::text_line piece = { text, 200, 0 };
	int64_t value = 0;
	int64_t heap = 0;

	text [ 0 ] = 0;

	if ( state.r.at < state.r.size && ( state.r.data [ state.r.at ] == 0x78 || state.r.data [ state.r.at ] == 0x77 ) ) {

		line.add ( state.r.data [ state.r.at++ ] == 0x78 ? L"i8" : L"i16" );

		return;

	}

	if ( !wasm::read_typed ( state.r.data, state.r.size, state.r.at, value, heap ) ) {

		state.r.failed = true;

		return;

	}

	wasm::put_value_type ( piece, value, heap, wasm_name, state.image );
	line.add ( text );

}

void loader::wasm_text_limits ( wasm_text_state& state, base::writer& line ) {

	uint8_t flags = state.r.byte ( );
	uint64_t low = state.r.u64 ( );

	if ( flags & 4 )
		line.add ( L"i64 " );

	line.number ( static_cast < int64_t > ( low ) );

	if ( flags & 1 )
		line.add ( L" " ).number ( static_cast < int64_t > ( state.r.u64 ( ) ) );

	if ( flags & 2 )
		line.add ( L" shared" );

	if ( flags & 8 )
		line.add ( L" (pagesize " ).number ( static_cast < int64_t > ( 1ull << ( state.r.u32 ( ) & 63 ) ) ).add ( L")" );

}

void loader::wasm_text_expression ( wasm_text_state& state, base::writer& line ) {

	int32_t depth = 0;

	for ( int32_t guard = 0; guard < 4096 && state.r.at < state.r.size; guard++ ) {

		wasm::instruction ins;
		wchar_t text [ 300 ];

		if ( !wasm::decode ( state.r.data + state.r.at, static_cast < size_t > ( state.r.size - state.r.at ), state.r.at, ins ) ) {

			state.r.failed = true;

			return;

		}

		state.r.at += ins.length;

		if ( ins.kind == wasm::role::END ) {

			if ( !depth )
				return;

			depth--;

		} else if ( wasm::structured ( ins.kind ) )
			depth++;

		wasm::format_text ( ins, text, 300, wasm_name, state.image );
		line.add ( L" " ).add ( text );

	}

	state.r.failed = true;

}

void loader::wasm_text_types ( wasm_text_state& state, uint64_t end, base::list < base::text >& out ) {

	const wasm_image& image = *state.image;

	for ( uint32_t index = 0; index < image.types.size ( ); index++ ) {

		const wasm_type& shape = image.types [ index ];
		base::writer line;
		bool grouped = shape.group_size > 1;

		if ( grouped && shape.group == index )
			out.push ( base::text ( L"  (rec" ) );

		line.add ( grouped ? L"    (type " : L"  (type " );
		wasm_text_put ( line, wasm::kind::TYPEDEF, index, image );
		line.add ( L" " );

		if ( shape.declared_sub ) {

			line.add ( shape.final ? L"(sub final " : L"(sub " );

			if ( shape.super != 0xFFFFFFFFu ) {

				wasm_text_put ( line, wasm::kind::TYPEDEF, shape.super, image );
				line.add ( L" " );

			}

		}

		if ( shape.form == 0x60 ) {

			line.add ( L"(func" );
			state.r.at = shape.params;

			if ( shape.param_count ) {

				line.add ( L" (param" );

				for ( uint32_t k = 0; k < shape.param_count && !state.r.failed; k++ ) {

					line.add ( L" " );
					wasm_text_value ( state, line );

				}

				line.add ( L")" );

			}

			state.r.at = shape.results;

			if ( shape.result_count ) {

				line.add ( L" (result" );

				for ( uint32_t k = 0; k < shape.result_count && !state.r.failed; k++ ) {

					line.add ( L" " );
					wasm_text_value ( state, line );

				}

				line.add ( L")" );

			}

			line.add ( L")" );

		} else {

			line.add ( shape.form == 0x5F ? L"(struct" : L"(array" );
			state.r.at = shape.fields;

			for ( uint32_t k = 0; k < shape.field_count && !state.r.failed; k++ ) {

				const base::text* field = wasm_group_name ( image.field_names, index, k );
				base::writer kind;

				wasm_text_value ( state, kind );

				bool mutable_field = state.r.byte ( ) == 1;

				line.add ( shape.form == 0x5F ? L" (field " : L" " );

				if ( field )
					line.add ( L"$" ).add ( field->get ( ) ).add ( L" " );

				if ( mutable_field )
					line.add ( L"(mut " ).add ( kind.text ( ) ).add ( L")" );
				else
					line.add ( kind.text ( ) );

				if ( shape.form == 0x5F )
					line.add ( L")" );

			}

			line.add ( L")" );

		}

		if ( shape.declared_sub )
			line.add ( L")" );

		line.add ( L")" );
		out.push ( base::text ( line.text ( ) ) );

		if ( grouped && index + 1 == shape.group + shape.group_size )
			out.push ( base::text ( L"  )" ) );

		state.r.failed = false;

	}

	state.r.at = end;

}

void loader::wasm_text_imports ( wasm_text_state& state, uint64_t end, base::list < base::text >& out ) {

	const wasm_image& image = *state.image;
	uint32_t count = state.r.u32 ( );
	uint32_t functions = 0;

	for ( uint32_t i = 0; i < count && !state.r.failed && state.r.at < end; i++ ) {

		base::text space;
		base::text field;
		base::writer line;

		state.r.name ( space );
		state.r.name ( field );

		uint8_t what = state.r.byte ( );

		line.add ( L"  (import \"" ).add ( space.get ( ) ).add ( L"\" \"" ).add ( field.get ( ) ).add ( L"\" " );

		switch ( what ) {

			case 0:
				line.add ( L"(func " );
				wasm_text_put ( line, wasm::kind::FUNCTION, functions++, image );
				line.add ( L" (type " );
				wasm_text_put ( line, wasm::kind::TYPEDEF, state.r.u32 ( ), image );
				line.add ( L"))" );
				break;

			case 1: {

				base::writer kind;

				wasm_text_value ( state, kind );
				line.add ( L"(table " );
				wasm_text_put ( line, wasm::kind::TABLE, state.tables++, image );
				line.add ( L" " );
				wasm_text_limits ( state, line );
				line.add ( L" " ).add ( kind.text ( ) ).add ( L")" );

				break;

			}

			case 2:
				line.add ( L"(memory " );
				wasm_text_put ( line, wasm::kind::MEMORY, state.memories++, image );
				line.add ( L" " );
				wasm_text_limits ( state, line );
				line.add ( L")" );
				break;

			case 3: {

				base::writer kind;

				wasm_text_value ( state, kind );
				line.add ( L"(global " );
				wasm_text_put ( line, wasm::kind::GLOBAL, state.globals++, image );

				if ( state.r.byte ( ) == 1 )
					line.add ( L" (mut " ).add ( kind.text ( ) ).add ( L"))" );
				else
					line.add ( L" " ).add ( kind.text ( ) ).add ( L")" );

				break;

			}

			case 4:
				state.r.byte ( );
				line.add ( L"(tag " );
				wasm_text_put ( line, wasm::kind::TAG, state.tags++, image );
				line.add ( L" (type " );
				wasm_text_put ( line, wasm::kind::TYPEDEF, state.r.u32 ( ), image );
				line.add ( L"))" );
				break;

			default:
				state.r.failed = true;
				break;

		}

		line.add ( L")" );
		out.push ( base::text ( line.text ( ) ) );

	}

}

void loader::wasm_text_elements ( wasm_text_state& state, uint64_t end, base::list < base::text >& out ) {

	const wasm_image& image = *state.image;
	uint32_t count = state.r.u32 ( );

	for ( uint32_t i = 0; i < count && !state.r.failed && state.r.at < end; i++ ) {

		base::writer line;
		uint32_t flags = state.r.u32 ( );
		bool expressions = ( flags & 4 ) != 0;

		if ( flags > 7 )
			break;

		line.add ( L"  (elem " );
		wasm_text_put ( line, wasm::kind::ELEM, state.elems++, image );

		if ( ( flags & 3 ) == 3 )
			line.add ( L" declare" );

		if ( !( flags & 1 ) ) {

			uint32_t table = ( flags & 3 ) == 2 ? state.r.u32 ( ) : 0;

			line.add ( L" (table " );
			wasm_text_put ( line, wasm::kind::TABLE, table, image );
			line.add ( L") (offset" );
			wasm_text_expression ( state, line );
			line.add ( L")" );

		}

		if ( flags & 3 ) {

			line.add ( L" " );

			if ( expressions )
				wasm_text_value ( state, line );
			else {

				state.r.byte ( );
				line.add ( L"func" );

			}

		} else
			line.add ( expressions ? L" funcref" : L" func" );

		uint32_t total = state.r.u32 ( );

		for ( uint32_t k = 0; k < total && !state.r.failed; k++ ) {

			if ( k == 16 ) {

				line.add ( L" ;; " ).number ( static_cast < int64_t > ( total ) ).add ( L" entries" );

				for ( ; k < total && !state.r.failed; k++ ) {

					if ( expressions ) {

						base::writer skipped;

						wasm_text_expression ( state, skipped );

					} else
						state.r.u32 ( );

				}

				break;

			}

			if ( expressions ) {

				line.add ( L" (item" );
				wasm_text_expression ( state, line );
				line.add ( L")" );

			} else {

				line.add ( L" " );
				wasm_text_put ( line, wasm::kind::FUNCTION, state.r.u32 ( ), image );

			}

		}

		line.add ( L")" );
		out.push ( base::text ( line.text ( ) ) );

	}

}

void loader::wasm_text_data ( wasm_text_state& state, uint64_t end, base::list < base::text >& out ) {

	const wasm_image& image = *state.image;
	uint32_t count = state.r.u32 ( );

	for ( uint32_t i = 0; i < count && !state.r.failed && state.r.at < end; i++ ) {

		base::writer line;
		uint32_t flags = state.r.u32 ( );

		line.add ( L"  (data " );
		wasm_text_put ( line, wasm::kind::DATA, state.datas++, image );

		if ( flags != 1 ) {

			uint32_t memory = flags == 2 ? state.r.u32 ( ) : 0;

			if ( memory ) {

				line.add ( L" (memory " );
				wasm_text_put ( line, wasm::kind::MEMORY, memory, image );
				line.add ( L")" );

			}

			line.add ( L" (offset" );
			wasm_text_expression ( state, line );
			line.add ( L")" );

		}

		uint32_t bytes = state.r.u32 ( );

		line.add ( L" ;; " ).number ( static_cast < int64_t > ( bytes ) ).add ( bytes == 1 ? L" byte)" : L" bytes)" );
		state.r.at += bytes;
		out.push ( base::text ( line.text ( ) ) );

	}

}

void loader::wasm_text_section ( wasm_text_state& state, uint8_t id, uint64_t end, base::list < base::text >& out ) {

	const wasm_image& image = *state.image;

	switch ( id ) {

		case 1:
			wasm_text_types ( state, end, out );
			break;

		case 2:
			wasm_text_imports ( state, end, out );
			break;

		case 4: {

			uint32_t count = state.r.u32 ( );

			for ( uint32_t i = 0; i < count && !state.r.failed && state.r.at < end; i++ ) {

				base::writer line;
				base::writer kind;
				bool initialized = state.r.at + 1 < end && state.r.data [ state.r.at ] == 0x40 && state.r.data [ state.r.at + 1 ] == 0;

				if ( initialized )
					state.r.at += 2;

				wasm_text_value ( state, kind );
				line.add ( L"  (table " );
				wasm_text_put ( line, wasm::kind::TABLE, state.tables++, image );
				line.add ( L" " );
				wasm_text_limits ( state, line );
				line.add ( L" " ).add ( kind.text ( ) );

				if ( initialized )
					wasm_text_expression ( state, line );

				line.add ( L")" );
				out.push ( base::text ( line.text ( ) ) );

			}

			break;

		}

		case 5: {

			uint32_t count = state.r.u32 ( );

			for ( uint32_t i = 0; i < count && !state.r.failed && state.r.at < end; i++ ) {

				base::writer line;

				line.add ( L"  (memory " );
				wasm_text_put ( line, wasm::kind::MEMORY, state.memories++, image );
				line.add ( L" " );
				wasm_text_limits ( state, line );
				line.add ( L")" );
				out.push ( base::text ( line.text ( ) ) );

			}

			break;

		}

		case 6: {

			uint32_t count = state.r.u32 ( );

			for ( uint32_t i = 0; i < count && !state.r.failed && state.r.at < end; i++ ) {

				base::writer line;
				base::writer kind;

				wasm_text_value ( state, kind );
				line.add ( L"  (global " );
				wasm_text_put ( line, wasm::kind::GLOBAL, state.globals++, image );

				if ( state.r.byte ( ) == 1 )
					line.add ( L" (mut " ).add ( kind.text ( ) ).add ( L")" );
				else
					line.add ( L" " ).add ( kind.text ( ) );

				wasm_text_expression ( state, line );
				line.add ( L")" );
				out.push ( base::text ( line.text ( ) ) );

			}

			break;

		}

		case 7: {

			uint32_t count = state.r.u32 ( );
			const wchar_t* const kinds [ 5 ] = { L"func", L"table", L"memory", L"global", L"tag" };
			const wasm::kind spaces [ 5 ] = { wasm::kind::FUNCTION, wasm::kind::TABLE, wasm::kind::MEMORY, wasm::kind::GLOBAL, wasm::kind::TAG };

			for ( uint32_t i = 0; i < count && !state.r.failed && state.r.at < end; i++ ) {

				base::writer line;
				base::text field;

				state.r.name ( field );

				uint8_t what = state.r.byte ( );
				uint32_t index = state.r.u32 ( );

				if ( what > 4 )
					break;

				line.add ( L"  (export \"" ).add ( field.get ( ) ).add ( L"\" (" ).add ( kinds [ what ] ).add ( L" " );
				wasm_text_put ( line, spaces [ what ], index, image );
				line.add ( L"))" );
				out.push ( base::text ( line.text ( ) ) );

			}

			break;

		}

		case 8: {

			base::writer line;

			line.add ( L"  (start " );
			wasm_text_put ( line, wasm::kind::FUNCTION, state.r.u32 ( ), image );
			line.add ( L")" );
			out.push ( base::text ( line.text ( ) ) );

			break;

		}

		case 9:
			wasm_text_elements ( state, end, out );
			break;

		case 11:
			wasm_text_data ( state, end, out );
			break;

		case 13: {

			uint32_t count = state.r.u32 ( );

			for ( uint32_t i = 0; i < count && !state.r.failed && state.r.at < end; i++ ) {

				base::writer line;

				state.r.byte ( );
				line.add ( L"  (tag " );
				wasm_text_put ( line, wasm::kind::TAG, state.tags++, image );
				line.add ( L" (type " );
				wasm_text_put ( line, wasm::kind::TYPEDEF, state.r.u32 ( ), image );
				line.add ( L"))" );
				out.push ( base::text ( line.text ( ) ) );

			}

			break;

		}

		case 14: {

			base::writer line;

			line.add ( L"  (strings" );

			for ( uint32_t i = 0; i < image.strings.size ( ); i++ ) {

				wchar_t text [ 600 ];
				wasm::text_line piece = { text, 600, 0 };

				text [ 0 ] = 0;
				wasm::put_quoted ( piece, image.strings [ i ].get ( ) );
				line.add ( L" " ).add ( text );

			}

			line.add ( L")" );
			out.push ( base::text ( line.text ( ) ) );

			break;

		}

		default:
			break;

	}

}

void loader::wasm_module_text ( const binary& file, base::list < base::text >& out ) {

	if ( !file.wasm )
		return;

	wasm_text_state state;
	base::writer head;

	state.file = &file;
	state.image = file.wasm;
	state.r.data = file.data;
	state.r.size = file.size;
	head.add ( L"(module" );

	if ( !file.wasm->module_name.empty ( ) )
		head.add ( L" $" ).add ( file.wasm->module_name.get ( ) );

	out.push ( base::text ( head.text ( ) ) );

	for ( int32_t i = 1; i < file.sections.count ( ); i++ ) {

		const section& item = file.sections [ static_cast < size_t > ( i ) ];
		uint64_t begin = item.offset;
		uint64_t end = item.offset + item.raw;

		if ( end > file.size || begin >= end )
			continue;

		state.r.at = begin;
		state.r.failed = false;

		uint8_t id = state.r.byte ( );

		state.r.u32 ( );

		if ( !state.r.failed )
			wasm_text_section ( state, id, end, out );

		if ( state.r.failed ) {

			base::writer line;

			line.add ( L"  ;; " ).add ( wasm_section_name ( id ) ).add ( L" section is malformed past here" );
			out.push ( base::text ( line.text ( ) ) );

		}

	}

	out.push ( base::text ( L")" ) );

}
