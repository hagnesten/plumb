#include "loader/wasm/wasm.h"
#include "wasm/decoder/decoder.h"
#include "wasm/printer/printer.h"
#include "base/leb/leb.h"
#include "base/utf8/utf8.h"
#include "base/strings/strings.h"

const wchar_t* const loader::wasm_section_names [ 14 ] = { L"custom", L"type", L"import", L"function", L"table", L"memory", L"global", L"export", L"start", L"element", L"code", L"data", L"datacount", L"tag" };

void loader::wasm_set_name ( section& item, const wchar_t* text ) {

	int32_t i = 0;

	for ( ; text [ i ] && i < 31; i++ )
		item.name [ i ] = text [ i ];

	item.name [ i ] = 0;

}

void loader::wasm_put_names ( wasm_reader& r, uint64_t end, base::list < base::text >& out ) {

	uint32_t count = r.u32 ( );

	for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

		uint32_t index = r.u32 ( );
		base::text text;

		if ( !r.name ( text ) )
			break;

		if ( index < 0x1000000 && static_cast < size_t > ( index ) >= out.size ( ) )
			out.resize ( static_cast < size_t > ( index ) + 1 );

		if ( index < out.size ( ) )
			out [ index ] = base::move ( text );

	}

}

void loader::wasm_read_names ( wasm_image& image, wasm_reader& r, uint64_t end ) {

	while ( r.at < end && !r.failed ) {

		uint8_t id = r.byte ( );
		uint32_t length = r.u32 ( );
		uint64_t next = r.at + length;

		if ( r.failed || next > end )
			break;

		if ( id == 1 )
			wasm_put_names ( r, next, image.function_names );
		else if ( id == 7 )
			wasm_put_names ( r, next, image.global_names );

		r.at = next;
		r.failed = false;

	}

}

uint8_t loader::wasm_reader::byte ( ) {

	if ( at >= size ) {

		failed = true;

		return 0;

	}

	return data [ at++ ];

}

uint32_t loader::wasm_reader::u32 ( ) {

	uint32_t value = 0;

	if ( !base::read_u32 ( data, size, at, value ) )
		failed = true;

	return value;

}

uint64_t loader::wasm_reader::u64 ( ) {

	uint64_t value = 0;

	if ( !base::read_unsigned ( data, size, at, value ) )
		failed = true;

	return value;

}

int64_t loader::wasm_reader::s64 ( ) {

	int64_t value = 0;

	if ( !base::read_signed ( data, size, at, value ) )
		failed = true;

	return value;

}

bool loader::wasm_reader::name ( base::text& out ) {

	uint32_t length = u32 ( );

	if ( failed || at + length > size ) {

		failed = true;

		return false;

	}

	wchar_t text [ 512 ];
	int32_t made = base::wide_from_utf8 ( reinterpret_cast < const char* > ( data + at ), static_cast < int32_t > ( base::min ( length, 1500u ) ), text, 511 );

	text [ base::clamp ( made, 0, 511 ) ] = 0;
	out.set ( text );
	at += length;

	return true;

}

void loader::wasm_reader::skip_limits ( ) {

	uint8_t flags = byte ( );

	u64 ( );

	if ( flags & 1 )
		u64 ( );

	if ( flags & 8 )
		u32 ( );

}

void loader::wasm_reader::skip_value ( ) {

	int64_t value = 0;

	if ( !wasm::read_value_type ( data, size, at, value ) )
		failed = true;

}

bool loader::wasm_reader::skip_expression ( uint64_t* constant ) {

	int32_t depth = 0;
	bool first = true;

	for ( int32_t guard = 0; guard < 100000 && at < size; guard++ ) {

		wasm::instruction ins;

		if ( !wasm::decode ( data + at, static_cast < size_t > ( size - at ), at, ins ) ) {

			failed = true;

			return false;

		}

		if ( first && constant && ( ins.opcode == 0x41 || ins.opcode == 0x42 ) )
			*constant = static_cast < uint64_t > ( ins.operands [ 0 ].value );

		first = false;
		at += ins.length;

		if ( ins.kind == wasm::role::BLOCK || ins.kind == wasm::role::LOOP || ins.kind == wasm::role::IF || ins.kind == wasm::role::TRY || ins.kind == wasm::role::TRY_TABLE )
			depth++;
		else if ( ins.kind == wasm::role::END ) {

			if ( !depth )
				return true;

			depth--;

		}

	}

	failed = true;

	return false;

}

const wchar_t* loader::wasm_section_name ( uint8_t id ) {

	return id < 14 ? wasm_section_names [ id ] : L"unknown";

}

uint64_t loader::wasm_function_address ( const wasm_image& image, uint32_t index ) {

	if ( index < image.imported_functions )
		return index < image.import_slots.size ( ) ? image.import_slots [ index ] : 0;

	uint32_t local = index - image.imported_functions;

	return local < image.functions.size ( ) ? image.functions [ local ].start : 0;

}

uint32_t loader::wasm_function_type ( const wasm_image& image, uint32_t index ) {

	if ( index < image.imported_functions )
		return index < image.import_types.size ( ) ? image.import_types [ index ] : 0xFFFFFFFFu;

	uint32_t local = index - image.imported_functions;

	return local < image.functions.size ( ) ? image.functions [ local ].type : 0xFFFFFFFFu;

}

int32_t loader::wasm_function_at ( const wasm_image& image, uint64_t address ) {

	int32_t low = 0;
	int32_t high = image.functions.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const wasm_function& item = image.functions [ static_cast < size_t > ( middle ) ];

		if ( address < item.start )
			high = middle - 1;
		else if ( address >= item.end )
			low = middle + 1;
		else
			return middle;

	}

	return -1;

}

bool loader::wasm_name ( const void* context, wasm::kind type, uint32_t index, wchar_t* out, int32_t room ) {

	const wasm_image* image = static_cast < const wasm_image* > ( context );

	if ( !image )
		return false;

	const base::list < base::text >* names = type == wasm::kind::FUNCTION ? &image->function_names : ( type == wasm::kind::GLOBAL ? &image->global_names : nullptr );

	if ( !names || index >= names->size ( ) || ( *names ) [ index ].empty ( ) )
		return false;

	base::copy_text ( ( *names ) [ index ].get ( ), out, room );

	return true;

}

void loader::wasm_signature ( const wasm_image& image, uint32_t type, base::writer& out ) {

	if ( type >= image.types.size ( ) ) {

		out.add ( L"(type " ).number ( type ).add ( L")" );

		return;

	}

	const wasm_type& shape = image.types [ type ];
	wchar_t text [ 64 ];
	wasm::text_line line = { text, 64, 0 };
	uint64_t at = shape.params;

	out.add ( L"(" );

	for ( uint32_t i = 0; i < shape.param_count; i++ ) {

		int64_t value = 0;

		if ( !wasm::read_value_type ( image.data, image.size, at, value ) )
			break;

		line.length = 0;
		wasm::put_value_type ( line, value, 0 );
		out.add ( i ? L", " : L"" ).add ( text );

	}

	out.add ( L") -> " );
	at = shape.results;

	if ( !shape.result_count )
		out.add ( L"()" );

	for ( uint32_t i = 0; i < shape.result_count; i++ ) {

		int64_t value = 0;

		if ( !wasm::read_value_type ( image.data, image.size, at, value ) )
			break;

		line.length = 0;
		wasm::put_value_type ( line, value, 0 );
		out.add ( i ? L", " : L"" ).add ( text );

	}

}

void loader::wasm_release ( binary& file ) {

	delete file.wasm;
	file.wasm = nullptr;

}

bool loader::wasm_parse ( binary& file ) {

	if ( file.size < 8 || file.read32 ( 0 ) != 0x6D736100u || file.read32 ( 4 ) != 1 )
		return false;

	wasm_image* image = new wasm_image ( );
	wasm_reader r;
	base::list < uint32_t > function_types;
	uint32_t defined_globals = 0;
	uint32_t code_count = 0;
	bool broken = false;

	image->data = file.data;
	image->size = file.size;
	r.data = file.data;
	r.size = file.size;
	r.at = 8;

	file.type = format::WASM;
	file.arch = machine::WASM;
	file.base = 0;

	section& head = file.sections.emplace ( );

	wasm_set_name ( head, L"header" );
	head.size = 8;
	head.raw = 8;
	head.type = kind::HEADER;
	head.read = true;

	while ( r.at < file.size && !r.failed ) {

		uint64_t begin = r.at;
		uint8_t id = r.byte ( );
		uint32_t length = r.u32 ( );
		uint64_t payload = r.at;
		uint64_t end = payload + length;

		if ( r.failed || end > file.size ) {

			broken = true;

			break;

		}

		section& item = file.sections.emplace ( );
		base::text custom;

		item.address = begin;
		item.offset = begin;
		item.size = end - begin;
		item.raw = end - begin;
		item.read = true;
		item.type = kind::CONSTANT;

		if ( id == 0 ) {

			r.name ( custom );
			wasm_set_name ( item, custom.empty ( ) ? L"custom" : custom.get ( ) );

		} else
			wasm_set_name ( item, wasm_section_name ( id ) );

		switch ( id ) {

			case 0:

				if ( !r.failed && base::same_text ( custom.get ( ), L"name" ) )
					wasm_read_names ( *image, r, end );

				break;

			case 1: {

				uint32_t count = r.u32 ( );

				for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

					wasm_type& shape = image->types.emplace ( );
					uint8_t form = r.byte ( );

					if ( form != 0x60 ) {

						image->types.pop ( );

						break;

					}

					shape.param_count = r.u32 ( );
					shape.params = r.at;

					for ( uint32_t k = 0; k < shape.param_count && !r.failed; k++ )
						r.skip_value ( );

					shape.result_count = r.u32 ( );
					shape.results = r.at;

					for ( uint32_t k = 0; k < shape.result_count && !r.failed; k++ )
						r.skip_value ( );

				}

				break;

			}

			case 2: {

				uint32_t count = r.u32 ( );

				for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

					uint64_t entry = r.at;
					base::text space;
					base::text field;

					r.name ( space );
					r.name ( field );

					uint8_t what = r.byte ( );

					if ( what == 0 ) {

						uint32_t type = r.u32 ( );
						int32_t owner = -1;

						for ( int32_t m = 0; m < file.modules.count ( ); m++ ) {

							if ( base::same_text ( file.modules [ static_cast < size_t > ( m ) ].name.get ( ), space.get ( ) ) )
								owner = m;

						}

						if ( owner < 0 ) {

							owner = file.modules.count ( );

							module& made = file.modules.emplace ( );

							made.name = space;
							made.first = file.imports.count ( );

						}

						import& made = file.imports.emplace ( );

						made.owner = owner;
						made.name = field;
						made.ordinal = image->imported_functions;
						made.slot = entry;
						file.modules [ static_cast < size_t > ( owner ) ].count++;
						image->import_slots.push ( entry );
						image->import_types.push ( type );
						image->imported_functions++;

						if ( image->function_names.size ( ) < image->imported_functions )
							image->function_names.resize ( image->imported_functions );

						if ( image->function_names [ image->imported_functions - 1 ].empty ( ) )
							image->function_names [ image->imported_functions - 1 ] = field;

					} else if ( what == 1 ) {

						r.skip_value ( );
						r.skip_limits ( );

					} else if ( what == 2 )
						r.skip_limits ( );
					else if ( what == 3 ) {

						r.skip_value ( );
						r.byte ( );
						image->global_addresses.push ( entry );
						image->imported_globals++;

						if ( image->global_names.size ( ) < image->imported_globals )
							image->global_names.resize ( image->imported_globals );

						if ( image->global_names [ image->imported_globals - 1 ].empty ( ) )
							image->global_names [ image->imported_globals - 1 ] = field;

					} else if ( what == 4 ) {

						r.byte ( );
						r.u32 ( );

					} else
						r.failed = true;

				}

				break;

			}

			case 3: {

				uint32_t count = r.u32 ( );

				for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ )
					function_types.push ( r.u32 ( ) );

				break;

			}

			case 6: {

				uint32_t count = r.u32 ( );

				for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

					image->global_addresses.push ( r.at );
					r.skip_value ( );
					r.byte ( );
					r.skip_expression ( nullptr );
					defined_globals++;

				}

				break;

			}

			case 7: {

				uint32_t count = r.u32 ( );

				for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

					base::text field;

					r.name ( field );

					uint8_t what = r.byte ( );
					uint32_t index = r.u32 ( );

					if ( r.failed )
						break;

					if ( what == 0 ) {

						exported& made = file.exports.emplace ( );

						made.name = field;
						made.ordinal = index;
						made.address = index;

						if ( image->function_names.size ( ) <= index && index < 0x1000000 )
							image->function_names.resize ( static_cast < size_t > ( index ) + 1 );

						if ( index < image->function_names.size ( ) && image->function_names [ index ].empty ( ) )
							image->function_names [ index ] = field;

					} else if ( what == 3 ) {

						if ( image->global_names.size ( ) <= index && index < 0x1000000 )
							image->global_names.resize ( static_cast < size_t > ( index ) + 1 );

						if ( index < image->global_names.size ( ) && image->global_names [ index ].empty ( ) )
							image->global_names [ index ] = field;

					}

				}

				break;

			}

			case 8:
				image->start_function = r.u32 ( );
				break;

			case 9: {

				uint32_t count = r.u32 ( );

				for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

					uint32_t flags = r.u32 ( );
					bool expressions = ( flags & 4 ) != 0;

					if ( flags > 7 ) {

						r.failed = true;

						break;

					}

					if ( ( flags & 3 ) == 2 )
						r.u32 ( );

					if ( !( flags & 1 ) )
						r.skip_expression ( nullptr );

					if ( flags & 3 ) {

						if ( expressions )
							r.skip_value ( );
						else
							r.byte ( );

					}

					uint32_t total = r.u32 ( );

					for ( uint32_t k = 0; k < total && !r.failed; k++ ) {

						uint64_t place = r.at;

						if ( !expressions ) {

							wasm_element& made = image->elements.emplace ( );

							made.address = place;
							made.function = r.u32 ( );

							continue;

						}

						if ( r.at < end && r.data [ r.at ] == 0xD2 ) {

							r.at++;

							wasm_element& made = image->elements.emplace ( );

							made.address = place;
							made.function = r.u32 ( );
							r.at = place;

						}

						r.skip_expression ( nullptr );

					}

				}

				break;

			}

			case 10: {

				code_count = r.u32 ( );
				image->code_start = begin;
				image->code_end = end;
				item.type = kind::CODE;
				item.execute = true;

				for ( uint32_t i = 0; i < code_count && !r.failed && r.at < end; i++ ) {

					uint64_t start = r.at;
					uint32_t body = r.u32 ( );

					if ( r.failed || r.at + body > end ) {

						r.failed = true;

						break;

					}

					wasm_function& made = image->functions.emplace ( );

					made.start = start;
					made.body = r.at;
					made.end = r.at + body;
					made.index = image->imported_functions + i;
					made.type = i < function_types.size ( ) ? function_types [ i ] : 0xFFFFFFFFu;
					r.at = made.end;

				}

				break;

			}

			case 11: {

				uint32_t count = r.u32 ( );

				item.type = kind::DATA;
				item.write = true;

				for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

					uint32_t flags = r.u32 ( );
					wasm_segment& made = image->segments.emplace ( );

					if ( flags == 2 )
						r.u32 ( );

					if ( flags != 1 ) {

						made.active = true;
						r.skip_expression ( &made.memory );

					}

					uint32_t bytes = r.u32 ( );

					made.file = r.at;
					made.size = bytes;
					r.at += bytes;

					if ( r.at > end )
						r.failed = true;

				}

				break;

			}

			default:
				break;

		}

		if ( r.failed )
			broken = true;

		r.failed = false;
		r.at = end;

	}

	file.wasm = image;
	file.entry = image->start_function != ~0ull ? wasm_function_address ( *image, static_cast < uint32_t > ( image->start_function ) ) : 0;

	for ( exported& item : file.exports )
		item.address = wasm_function_address ( *image, item.ordinal );

	for ( const wasm_function& item : image->functions ) {

		symbol& made = file.functions.emplace ( );

		if ( item.index < image->function_names.size ( ) && !image->function_names [ item.index ].empty ( ) )
			made.name = image->function_names [ item.index ];
		else
			made.name.set ( base::writer ( ).add ( L"func_" ).number ( item.index ).text ( ) );

		made.address = item.start;
		made.type = item.index == image->start_function ? symbol_kind::ENTRY : symbol_kind::DEBUG;

		for ( const exported& out : file.exports ) {

			if ( out.address == item.start && made.type != symbol_kind::ENTRY )
				made.type = symbol_kind::EXPORT;

		}

	}

	base::list < import > grouped;

	for ( int32_t m = 0; m < file.modules.count ( ); m++ ) {

		file.modules [ static_cast < size_t > ( m ) ].first = grouped.count ( );

		for ( const import& item : file.imports ) {

			if ( item.owner == m )
				grouped.push ( item );

		}

	}

	file.imports = base::move ( grouped );

	base::writer summary;

	summary.add ( L"WebAssembly module, " ).number ( image->functions.count ( ) ).add ( L" functions, " ).number ( image->imported_functions ).add ( L" imported, " ).number ( file.exports.count ( ) ).add ( L" exports, " ).number ( image->global_addresses.count ( ) ).add ( L" globals, " ).number ( image->segments.count ( ) ).add ( L" data segments." );
	file.notes.push ( base::text ( summary.text ( ) ) );

	if ( broken )
		file.notes.push ( base::text ( L"Some sections are malformed or truncated; Plumb read what it could." ) );

	if ( code_count != image->functions.size ( ) )
		file.notes.push ( base::text ( L"The code section holds fewer bodies than it declares." ) );

	return true;

}
