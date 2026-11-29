#include "loader/wasm/wasm.h"
#include "wasm/decoder/decoder.h"
#include "wasm/printer/printer.h"
#include "base/leb/leb.h"
#include "base/utf8/utf8.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

const wchar_t* const loader::wasm_section_names [ 15 ] = { L"custom", L"type", L"import", L"function", L"table", L"memory", L"global", L"export", L"start", L"element", L"code", L"data", L"datacount", L"tag", L"strings" };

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

void loader::wasm_put_groups ( wasm_reader& r, uint64_t end, base::list < wasm_name_group >& out ) {

	uint32_t count = r.u32 ( );

	for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

		uint32_t owner = r.u32 ( );

		if ( r.failed )
			break;

		int32_t slot = -1;

		for ( int32_t k = out.count ( ) - 1; k >= 0 && slot < 0; k-- ) {

			if ( out [ static_cast < size_t > ( k ) ].owner == owner )
				slot = k;
			else if ( out [ static_cast < size_t > ( k ) ].owner < owner )
				break;

		}

		if ( slot < 0 ) {

			size_t place = out.size ( );

			while ( place > 0 && out [ place - 1 ].owner > owner )
				place--;

			wasm_name_group made;

			made.owner = owner;
			out.push ( base::move ( made ) );

			for ( size_t k = out.size ( ) - 1; k > place; k-- ) {

				wasm_name_group swap = base::move ( out [ k - 1 ] );

				out [ k - 1 ] = base::move ( out [ k ] );
				out [ k ] = base::move ( swap );

			}

			slot = static_cast < int32_t > ( place );

		}

		wasm_put_names ( r, end, out [ static_cast < size_t > ( slot ) ].names );

	}

}

void loader::wasm_put_labels ( wasm_reader& r, uint64_t end, base::list < wasm_label_name >& out ) {

	uint32_t count = r.u32 ( );

	for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

		uint32_t function = r.u32 ( );
		uint32_t total = r.u32 ( );

		for ( uint32_t k = 0; k < total && !r.failed && r.at < end; k++ ) {

			wasm_label_name& made = out.emplace ( );

			made.function = function;
			made.label = r.u32 ( );

			if ( !r.name ( made.name ) ) {

				out.pop ( );

				break;

			}

		}

	}

}

void loader::wasm_read_names ( wasm_image& image, wasm_reader& r, uint64_t end, base::list < wasm_label_name >& labels ) {

	while ( r.at < end && !r.failed ) {

		uint8_t id = r.byte ( );
		uint32_t length = r.u32 ( );
		uint64_t next = r.at + length;

		if ( r.failed || next > end )
			break;

		switch ( id ) {

			case 0:
				r.name ( image.module_name );
				break;

			case 1:
				wasm_put_names ( r, next, image.function_names );
				break;

			case 2:
				wasm_put_groups ( r, next, image.local_names );
				break;

			case 3:
				wasm_put_labels ( r, next, labels );
				break;

			case 4:
				wasm_put_names ( r, next, image.type_names );
				break;

			case 5:
				wasm_put_names ( r, next, image.table_names );
				break;

			case 6:
				wasm_put_names ( r, next, image.memory_names );
				break;

			case 7:
				wasm_put_names ( r, next, image.global_names );
				break;

			case 8:
				wasm_put_names ( r, next, image.elem_names );
				break;

			case 9:
				wasm_put_names ( r, next, image.data_names );
				break;

			case 10:
				wasm_put_groups ( r, next, image.field_names );
				break;

			case 11:
				wasm_put_names ( r, next, image.tag_names );
				break;

			default:
				break;

		}

		r.at = next;
		r.failed = false;

	}

}

void loader::wasm_read_hints ( wasm_image& image, wasm_reader& r, uint64_t end ) {

	uint32_t count = r.u32 ( );

	for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

		uint32_t function = r.u32 ( );
		uint32_t total = r.u32 ( );

		for ( uint32_t k = 0; k < total && !r.failed && r.at < end; k++ ) {

			uint32_t offset = r.u32 ( );
			uint32_t length = r.u32 ( );
			uint64_t value = r.at;

			r.at += length;

			if ( r.failed || r.at > end || length != 1 )
				break;

			wasm_hint& made = image.hints.emplace ( );

			made.function = function;
			made.offset = offset;
			made.likely = r.data [ value ] == 1;

		}

	}

}

bool loader::wasm_read_composite ( wasm_reader& r, wasm_type& shape ) {

	shape.form = r.byte ( );

	if ( shape.form == 0x60 ) {

		shape.param_count = r.u32 ( );
		shape.params = r.at;

		for ( uint32_t k = 0; k < shape.param_count && !r.failed; k++ )
			r.skip_value ( );

		shape.result_count = r.u32 ( );
		shape.results = r.at;

		for ( uint32_t k = 0; k < shape.result_count && !r.failed; k++ )
			r.skip_value ( );

		return !r.failed;

	}

	if ( shape.form == 0x5F || shape.form == 0x5E ) {

		shape.field_count = shape.form == 0x5E ? 1 : r.u32 ( );
		shape.fields = r.at;

		for ( uint32_t k = 0; k < shape.field_count && !r.failed; k++ ) {

			r.skip_value ( );
			r.byte ( );

		}

		return !r.failed;

	}

	return false;

}

void loader::wasm_read_types ( wasm_image& image, wasm_reader& r, uint64_t end ) {

	uint32_t count = r.u32 ( );

	for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

		uint32_t members = 1;
		uint32_t group = static_cast < uint32_t > ( image.types.size ( ) );

		if ( r.at < end && r.data [ r.at ] == 0x4E ) {

			r.at++;
			members = r.u32 ( );

		}

		for ( uint32_t m = 0; m < members && !r.failed && r.at < end; m++ ) {

			image.type_addresses.push ( r.at );

			wasm_type& shape = image.types.emplace ( );
			uint8_t lead = r.at < end ? r.data [ r.at ] : 0;

			shape.group = group;
			shape.group_size = members;

			if ( lead == 0x50 || lead == 0x4F ) {

				r.at++;
				shape.declared_sub = true;
				shape.final = lead == 0x4F;

				uint32_t supers = r.u32 ( );

				for ( uint32_t k = 0; k < supers && !r.failed; k++ ) {

					uint32_t parent = r.u32 ( );

					if ( !k )
						shape.super = parent;

				}

			}

			if ( !wasm_read_composite ( r, shape ) ) {

				image.types.pop ( );
				image.type_addresses.pop ( );
				r.failed = true;

				return;

			}

		}

	}

}

void loader::wasm_place_labels ( wasm_image& image, const base::list < wasm_label_name >& pending ) {

	base::list < uint64_t > keys;

	for ( int32_t i = 0; i < pending.count ( ); i++ )
		keys.push ( ( static_cast < uint64_t > ( pending [ static_cast < size_t > ( i ) ].function ) << 40 ) | ( static_cast < uint64_t > ( pending [ static_cast < size_t > ( i ) ].label & 0xFFFFFFu ) << 16 ) | static_cast < uint64_t > ( i & 0xFFFF ) );

	if ( keys.empty ( ) || pending.count ( ) > 0xFFFF )
		return;

	base::sort ( keys.data ( ), keys.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	int32_t cursor = 0;

	while ( cursor < keys.count ( ) ) {

		uint32_t function = static_cast < uint32_t > ( keys [ static_cast < size_t > ( cursor ) ] >> 40 );
		int32_t stop = cursor;

		while ( stop < keys.count ( ) && static_cast < uint32_t > ( keys [ static_cast < size_t > ( stop ) ] >> 40 ) == function )
			stop++;

		uint32_t local = function - image.imported_functions;

		if ( function < image.imported_functions || local >= image.functions.size ( ) ) {

			cursor = stop;

			continue;

		}

		const wasm_function& item = image.functions [ local ];
		wasm::instruction ins;

		if ( !wasm::decode_locals ( image.data + item.start, static_cast < size_t > ( item.end - item.start ), item.start, ins ) ) {

			cursor = stop;

			continue;

		}

		uint64_t at = item.start + ins.length;
		uint32_t label = 0;

		while ( cursor < stop && at < item.end && wasm::decode ( image.data + at, static_cast < size_t > ( item.end - at ), at, ins ) ) {

			if ( wasm::structured ( ins.kind ) ) {

				while ( cursor < stop && ( ( keys [ static_cast < size_t > ( cursor ) ] >> 16 ) & 0xFFFFFFu ) < label )
					cursor++;

				if ( cursor < stop && ( ( keys [ static_cast < size_t > ( cursor ) ] >> 16 ) & 0xFFFFFFu ) == label ) {

					const wasm_label_name& name = pending [ static_cast < size_t > ( keys [ static_cast < size_t > ( cursor ) ] & 0xFFFF ) ];

					if ( !name.name.empty ( ) ) {

						wasm_label& made = image.labels.emplace ( );

						made.address = at;
						made.name = name.name;

					}

				}

				label++;

			}

			at += ins.length;

		}

		cursor = stop;

	}

}

void loader::wasm_place_hints ( wasm_image& image ) {

	int32_t kept = 0;

	for ( int32_t i = 0; i < image.hints.count ( ); i++ ) {

		wasm_hint item = image.hints [ static_cast < size_t > ( i ) ];

		if ( item.function < image.imported_functions )
			continue;

		uint32_t local = item.function - image.imported_functions;

		if ( local >= image.functions.size ( ) )
			continue;

		const wasm_function& owner = image.functions [ local ];

		item.address = owner.body + item.offset;

		if ( item.address >= owner.end )
			continue;

		image.hints [ static_cast < size_t > ( kept++ ) ] = item;

	}

	image.hints.resize ( static_cast < size_t > ( kept ) );
	base::sort ( image.hints.data ( ), image.hints.count ( ), [ ] ( const wasm_hint& a, const wasm_hint& b ) { return a.address < b.address; } );

}

bool loader::wasm_evaluate ( const wasm_image& image, const uint8_t* data, uint64_t size, uint64_t at, int64_t& value ) {

	int64_t stack [ 16 ];
	int32_t depth = 0;

	for ( int32_t guard = 0; guard < 64 && at < size; guard++ ) {

		wasm::instruction ins;

		if ( !wasm::decode ( data + at, static_cast < size_t > ( size - at ), at, ins ) )
			return false;

		at += ins.length;

		switch ( ins.opcode ) {

			case 0x0B:

				if ( depth != 1 )
					return false;

				value = stack [ 0 ];

				return true;

			case 0x41:
			case 0x42:

				if ( depth >= 16 )
					return false;

				stack [ depth++ ] = ins.opcode == 0x41 ? static_cast < int64_t > ( static_cast < int32_t > ( ins.operands [ 0 ].value ) ) : ins.operands [ 0 ].value;

				break;

			case 0x23: {

				uint32_t index = ins.operands [ 0 ].index;

				if ( depth >= 16 || index >= image.global_known.size ( ) || !image.global_known [ index ] )
					return false;

				stack [ depth++ ] = image.global_values [ index ];

				break;

			}

			case 0x6A:
			case 0x6B:
			case 0x6C:
			case 0x7C:
			case 0x7D:
			case 0x7E: {

				if ( depth < 2 )
					return false;

				int64_t right = stack [ --depth ];
				int64_t left = stack [ depth - 1 ];
				uint64_t made = 0;
				uint32_t base_code = ins.opcode >= 0x7C ? ins.opcode - 0x7C : ins.opcode - 0x6A;

				if ( base_code == 0 )
					made = static_cast < uint64_t > ( left ) + static_cast < uint64_t > ( right );
				else if ( base_code == 1 )
					made = static_cast < uint64_t > ( left ) - static_cast < uint64_t > ( right );
				else
					made = static_cast < uint64_t > ( left ) * static_cast < uint64_t > ( right );

				stack [ depth - 1 ] = ins.opcode >= 0x7C ? static_cast < int64_t > ( made ) : static_cast < int64_t > ( static_cast < int32_t > ( static_cast < uint32_t > ( made ) ) );

				break;

			}

			default:
				return false;

		}

	}

	return false;

}

void loader::wasm_fallback_name ( base::list < base::text >& names, uint32_t index, const base::text& field ) {

	if ( index >= 0x1000000 )
		return;

	if ( names.size ( ) <= index )
		names.resize ( static_cast < size_t > ( index ) + 1 );

	if ( names [ index ].empty ( ) )
		names [ index ] = field;

}

void loader::wasm_add_labels ( binary& file, const base::list < uint64_t >& addresses, const base::list < base::text >& names ) {

	for ( uint32_t i = 0; i < addresses.size ( ) && i < names.size ( ); i++ ) {

		if ( names [ i ].empty ( ) || !addresses [ i ] )
			continue;

		symbol& made = file.labels.emplace ( );

		made.name = names [ i ];
		made.address = addresses [ i ];
		made.type = symbol_kind::DEBUG;

	}

}

const base::text* loader::wasm_group_name ( const base::list < wasm_name_group >& groups, uint32_t owner, uint32_t index ) {

	int32_t low = 0;
	int32_t high = groups.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const wasm_name_group& item = groups [ static_cast < size_t > ( middle ) ];

		if ( item.owner == owner )
			return index < item.names.size ( ) && !item.names [ index ].empty ( ) ? &item.names [ index ] : nullptr;

		if ( item.owner < owner )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

const loader::wasm_label* loader::wasm_label_at ( const wasm_image& image, uint64_t address ) {

	int32_t low = 0;
	int32_t high = image.labels.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const wasm_label& item = image.labels [ static_cast < size_t > ( middle ) ];

		if ( item.address == address )
			return &item;

		if ( item.address < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

int32_t loader::wasm_hint_at ( const wasm_image& image, uint64_t address ) {

	int32_t low = 0;
	int32_t high = image.hints.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const wasm_hint& item = image.hints [ static_cast < size_t > ( middle ) ];

		if ( item.address == address )
			return item.likely ? 1 : 0;

		if ( item.address < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return -1;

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

	return id < 15 ? wasm_section_names [ id ] : L"unknown";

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

bool loader::wasm_name ( const void* context, wasm::kind type, uint32_t index, uint64_t scope, wchar_t* out, int32_t room ) {

	const wasm_image* image = static_cast < const wasm_image* > ( context );

	if ( !image )
		return false;

	const base::text* found = nullptr;
	const base::list < base::text >* names = nullptr;

	switch ( type ) {

		case wasm::kind::FUNCTION:
			names = &image->function_names;
			break;

		case wasm::kind::GLOBAL:
			names = &image->global_names;
			break;

		case wasm::kind::TYPE:
		case wasm::kind::TYPEDEF:
			names = &image->type_names;
			break;

		case wasm::kind::TABLE:
			names = &image->table_names;
			break;

		case wasm::kind::MEMORY:
			names = &image->memory_names;
			break;

		case wasm::kind::ELEM:
			names = &image->elem_names;
			break;

		case wasm::kind::DATA:
			names = &image->data_names;
			break;

		case wasm::kind::TAG:
			names = &image->tag_names;
			break;

		case wasm::kind::STRING:
			names = &image->strings;
			break;

		case wasm::kind::FIELD:
			found = wasm_group_name ( image->field_names, static_cast < uint32_t > ( scope ), index );
			break;

		case wasm::kind::LOCAL:
		case wasm::kind::VALUES: {

			int32_t owner = image->local_names.empty ( ) ? -1 : wasm_function_at ( *image, scope );

			if ( owner < 0 )
				break;

			const wasm_function& item = image->functions [ static_cast < size_t > ( owner ) ];
			uint32_t first = type == wasm::kind::VALUES && item.type < image->types.size ( ) ? image->types [ item.type ].param_count : 0;

			found = wasm_group_name ( image->local_names, item.index, first + index );

			break;

		}

		case wasm::kind::BLOCK: {

			const wasm_label* label = image->labels.empty ( ) ? nullptr : wasm_label_at ( *image, scope );

			if ( label )
				found = &label->name;

			break;

		}

		default:
			break;

	}

	if ( names && index < names->size ( ) && !( *names ) [ index ].empty ( ) )
		found = &( *names ) [ index ];

	if ( !found || found->empty ( ) )
		return false;

	base::copy_text ( found->get ( ), out, room );

	return true;

}

void loader::wasm_signature ( const wasm_image& image, uint32_t type, base::writer& out, uint32_t function ) {

	if ( type >= image.types.size ( ) ) {

		out.add ( L"(type " ).number ( type ).add ( L")" );

		return;

	}

	const wasm_type& shape = image.types [ type ];
	wchar_t text [ 200 ];
	wasm::text_line line = { text, 200, 0 };
	uint64_t at = shape.params;

	if ( shape.form != 0x60 ) {

		out.add ( shape.form == 0x5F ? L"struct " : L"array " );
		line.length = 0;
		wasm::put_named ( line, wasm::kind::TYPEDEF, type, 0, wasm_name, &image );
		out.add ( text );

		return;

	}

	out.add ( L"(" );

	for ( uint32_t i = 0; i < shape.param_count; i++ ) {

		int64_t value = 0;
		int64_t heap = 0;

		if ( !wasm::read_typed ( image.data, image.size, at, value, heap ) )
			break;

		line.length = 0;
		wasm::put_value_type ( line, value, heap, wasm_name, &image );
		out.add ( i ? L", " : L"" ).add ( text );

		const base::text* name = function != 0xFFFFFFFFu ? wasm_group_name ( image.local_names, function, i ) : nullptr;

		if ( name )
			out.add ( L" $" ).add ( name->get ( ) );

	}

	out.add ( L") -> " );
	at = shape.results;

	if ( !shape.result_count )
		out.add ( L"()" );

	for ( uint32_t i = 0; i < shape.result_count; i++ ) {

		int64_t value = 0;
		int64_t heap = 0;

		if ( !wasm::read_typed ( image.data, image.size, at, value, heap ) )
			break;

		line.length = 0;
		wasm::put_value_type ( line, value, heap, wasm_name, &image );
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
	base::list < wasm_label_name > label_names;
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
					wasm_read_names ( *image, r, end, label_names );
				else if ( !r.failed && base::same_text ( custom.get ( ), L"metadata.code.branch_hint" ) )
					wasm_read_hints ( *image, r, end );

				break;

			case 1:
				wasm_read_types ( *image, r, end );
				break;

			case 13: {

				uint32_t count = r.u32 ( );

				for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

					image->tag_addresses.push ( r.at );
					r.byte ( );
					image->tag_types.push ( r.u32 ( ) );

				}

				break;

			}

			case 4: {

				uint32_t count = r.u32 ( );

				for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

					bool initialized = r.at + 1 < end && r.data [ r.at ] == 0x40 && r.data [ r.at + 1 ] == 0;

					image->table_addresses.push ( r.at );

					if ( initialized )
						r.at += 2;

					r.skip_value ( );
					r.skip_limits ( );

					if ( initialized )
						r.skip_expression ( nullptr );

				}

				break;

			}

			case 5: {

				uint32_t count = r.u32 ( );

				for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

					image->memory_addresses.push ( r.at );
					r.skip_limits ( );

				}

				break;

			}

			case 14: {

				r.byte ( );

				uint32_t count = r.u32 ( );

				for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

					base::text text;

					if ( !r.name ( text ) )
						break;

					image->strings.push ( base::move ( text ) );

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
						image->table_addresses.push ( entry );
						wasm_fallback_name ( image->table_names, image->imported_tables++, field );

					} else if ( what == 2 ) {

						r.skip_limits ( );
						image->memory_addresses.push ( entry );
						wasm_fallback_name ( image->memory_names, image->imported_memories++, field );

					} else if ( what == 3 ) {

						image->global_types.push ( r.at );
						r.skip_value ( );
						r.byte ( );
						image->global_addresses.push ( entry );
						image->global_values.push ( 0 );
						image->global_known.push ( 0 );
						image->imported_globals++;

						if ( image->global_names.size ( ) < image->imported_globals )
							image->global_names.resize ( image->imported_globals );

						if ( image->global_names [ image->imported_globals - 1 ].empty ( ) )
							image->global_names [ image->imported_globals - 1 ] = field;

					} else if ( what == 4 ) {

						r.byte ( );
						image->tag_types.push ( r.u32 ( ) );
						image->tag_addresses.push ( entry );
						wasm_fallback_name ( image->tag_names, image->imported_tags++, field );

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
					image->global_types.push ( r.at );
					r.skip_value ( );
					r.byte ( );

					int64_t value = 0;
					bool known = wasm_evaluate ( *image, r.data, end, r.at, value );

					image->global_values.push ( known ? value : 0 );
					image->global_known.push ( known ? 1 : 0 );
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

					} else if ( what == 1 )
						wasm_fallback_name ( image->table_names, index, field );
					else if ( what == 2 )
						wasm_fallback_name ( image->memory_names, index, field );
					else if ( what == 4 )
						wasm_fallback_name ( image->tag_names, index, field );

				}

				break;

			}

			case 8:
				image->start_function = r.u32 ( );
				break;

			case 9: {

				uint32_t count = r.u32 ( );

				for ( uint32_t i = 0; i < count && !r.failed && r.at < end; i++ ) {

					image->elem_addresses.push ( r.at );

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

						int64_t value = 0;

						made.active = true;

						if ( wasm_evaluate ( *image, r.data, end, r.at, value ) ) {

							made.memory = static_cast < uint64_t > ( value );
							r.skip_expression ( nullptr );

						} else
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

	wasm_place_labels ( *image, label_names );
	wasm_place_hints ( *image );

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

	wasm_add_labels ( file, image->global_addresses, image->global_names );
	wasm_add_labels ( file, image->type_addresses, image->type_names );
	wasm_add_labels ( file, image->table_addresses, image->table_names );
	wasm_add_labels ( file, image->memory_addresses, image->memory_names );
	wasm_add_labels ( file, image->tag_addresses, image->tag_names );
	wasm_add_labels ( file, image->elem_addresses, image->elem_names );

	base::sort ( file.labels.data ( ), file.labels.count ( ), [ ] ( const symbol& a, const symbol& b ) { return a.address < b.address; } );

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
