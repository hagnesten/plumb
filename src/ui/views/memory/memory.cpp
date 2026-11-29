#include "ui/views/memory/memory.h"
#include "ui/style/icons/icons.h"
#include "ui/style/format/format.h"
#include "debugger/control/session/session.h"
#include "debugger/target/memory/memory.h"
#include "debugger/target/modules/modules.h"
#include "debugger/target/slots/slots.h"
#include "platform/keys/keys.h"
#include "base/strings/strings.h"

const wchar_t* const ui::memory_kind_names [ 6 ] = { L"hex", L"int32", L"float", L"double", L"pointer", L"text" };

const wchar_t* ui::memory_leaf_name ( const wchar_t* path ) {

	const wchar_t* leaf = path;

	for ( const wchar_t* p = path; *p; p++ ) {

		if ( *p == L'/' || *p == L'\\' )
			leaf = p + 1;

	}

	return leaf;

}

ui::memory_kind ui::app::kind_at ( uint64_t address ) const {

	for ( const memory_override& item : memory_overrides ) {

		if ( item.address == address )
			return item.kind;

	}

	return memory_kind::HEX;

}

void ui::app::set_memory_kind ( memory_kind kind ) {

	int32_t size = 8;
	const user_field* field = nullptr;
	uint64_t address = memory_row_address ( memory_cursor, size, field );

	for ( int32_t i = memory_overrides.count ( ) - 1; i >= 0; i-- ) {

		if ( memory_overrides [ static_cast < size_t > ( i ) ].address == address )
			memory_overrides.remove_at ( static_cast < size_t > ( i ) );

	}

	if ( kind != memory_kind::HEX ) {

		memory_override& item = memory_overrides.emplace ( );

		item.address = address;
		item.kind = kind;

	}

	pending = base::max ( pending, 2 );

}

int32_t ui::app::memory_rows ( ) const {

	if ( memory_struct >= 0 && memory_struct < structs.count ( ) )
		return base::max ( structs [ static_cast < size_t > ( memory_struct ) ].fields.count ( ), 1 );

	return 4096;

}

uint64_t ui::app::memory_row_address ( int32_t row, int32_t& size, const user_field*& field ) const {

	field = nullptr;
	size = 8;

	if ( memory_struct >= 0 && memory_struct < structs.count ( ) ) {

		const user_struct& shape = structs [ static_cast < size_t > ( memory_struct ) ];

		if ( row >= 0 && row < shape.fields.count ( ) ) {

			field = &shape.fields [ static_cast < size_t > ( row ) ];
			size = base::clamp ( field->size, 1, 8 );

			return memory_base + static_cast < uint64_t > ( field->offset );

		}

		return memory_base;

	}

	return memory_base + static_cast < uint64_t > ( row ) * 8;

}

void ui::app::memory_go ( uint64_t address, bool remember ) {

	if ( remember && memory_base && address != memory_base ) {

		memory_history.push ( memory_base );

		if ( memory_history.count ( ) > 256 )
			memory_history.remove_at ( 0 );

	}

	memory_base = address;
	memory_cursor = 0;
	memory_scroll = scroller ( );
	pending = base::max ( pending, 2 );

}

bool ui::app::memory_back ( ) {

	if ( memory_history.empty ( ) )
		return false;

	memory_base = memory_history.back ( );
	memory_history.pop ( );
	memory_cursor = 0;
	memory_scroll = scroller ( );
	pending = base::max ( pending, 2 );

	return true;

}

void ui::app::describe_pointer ( uint64_t value, base::writer& out ) const {

	if ( value < 0x10000 )
		return;

	wchar_t name [ 200 ];

	if ( debug_state.image_base && value >= debug_state.image_base ) {

		uint64_t address = value - debug_state.image_base + file.base;
		uint64_t offset = 0;

		if ( file.offset_of ( address, offset ) || ( address >= file.base && address < file.base + 0x10000000ull && db && db->map_of ( address ) >= 0 ) ) {

			if ( db && analysis_applied ) {

				for ( const analysis::class_info& item : db->classes ) {

					if ( item.vtable == address ) {

						out.add ( L"vtable for " ).add ( item.name.get ( ) );

						return;

					}

				}

			}

			out.add ( file.name.get ( ) ).add ( L"!" );

			if ( symbol_name ( address, true, name, 200 ) )
				out.add ( name );
			else
				out.add ( L"+" ).hex ( value - debug_state.image_base );

			return;

		}

	}

	for ( const debugger::module_info& item : memory_modules ) {

		if ( value >= item.base && value < item.base + item.size ) {

			out.add ( memory_leaf_name ( item.path ) ).add ( L"+" ).hex ( value - item.base );

			return;

		}

	}

	uint8_t bytes [ 48 ] = { };

	if ( !debugger::peek ( value, bytes, sizeof ( bytes ) ) )
		return;

	int32_t length = 0;

	while ( length < 47 && bytes [ length ] >= 0x20 && bytes [ length ] < 0x7F )
		length++;

	if ( length >= 4 && ( bytes [ length ] == 0 || length == 47 ) ) {

		out.add ( L"\"" );

		for ( int32_t i = 0; i < length && i < 40; i++ )
			out.add ( static_cast < wchar_t > ( bytes [ i ] ) );

		out.add ( length > 40 ? L"...\"" : L"\"" );

		return;

	}

	int32_t wide = 0;

	while ( wide < 23 && bytes [ wide * 2 ] >= 0x20 && bytes [ wide * 2 ] < 0x7F && bytes [ wide * 2 + 1 ] == 0 )
		wide++;

	if ( wide >= 4 ) {

		out.add ( L"L\"" );

		for ( int32_t i = 0; i < wide && i < 40; i++ )
			out.add ( static_cast < wchar_t > ( bytes [ i * 2 ] ) );

		out.add ( L"\"" );

		return;

	}

	out.add ( L"heap or stack" );

}

bool ui::app::memory_key ( uint32_t code ) {

	int32_t rows = memory_rows ( );

	switch ( code ) {

		case keys::UP:
			memory_cursor = base::max ( memory_cursor - 1, 0 );
			break;

		case keys::DOWN:
			memory_cursor = base::min ( memory_cursor + 1, rows - 1 );
			break;

		case keys::PRIOR:
			memory_cursor = base::max ( memory_cursor - 24, 0 );
			break;

		case keys::NEXT:
			memory_cursor = base::min ( memory_cursor + 24, rows - 1 );
			break;

		case keys::HOME:
			memory_cursor = 0;
			break;

		case keys::RETURN: {

			int32_t size = 8;
			const user_field* field = nullptr;
			uint64_t address = memory_row_address ( memory_cursor, size, field );
			uint64_t value = 0;
			int32_t width = debug_state.wide ? 8 : 4;

			if ( debugger::peek ( address, &value, static_cast < size_t > ( width ) ) && value >= 0x10000 )
				memory_go ( value, true );

			return true;

		}

		case keys::BACK:
			memory_back ( );
			return true;

		case 'Q':
			set_memory_kind ( memory_kind::HEX );
			return true;

		case 'D':
			set_memory_kind ( memory_kind::INT32 );
			return true;

		case 'F':
			set_memory_kind ( memory_kind::FLOAT );
			return true;

		case 'E':
			set_memory_kind ( memory_kind::DOUBLE );
			return true;

		case 'P':
			set_memory_kind ( memory_kind::POINTER );
			return true;

		case 'T':
			set_memory_kind ( memory_kind::TEXT );
			return true;

		case 'C': {

			if ( memory_struct >= 0 )
				return true;

			user_struct& made = structs.emplace ( );
			base::writer label;

			label.add ( L"memory_" ).hex ( memory_base );
			made.name.set ( label.text ( ) );

			for ( int32_t row = 0; row <= memory_cursor && row < 512; row++ ) {

				uint64_t address = memory_base + static_cast < uint64_t > ( row ) * 8;
				memory_kind kind = kind_at ( address );
				int32_t offset = row * 8;

				auto field = [ & ] ( int32_t at, int32_t size, const wchar_t* type ) {

					user_field& item = made.fields.emplace ( );
					base::writer name;

					name.add ( L"field_" ).hex ( static_cast < uint64_t > ( at ) );
					item.offset = at;
					item.size = size;
					item.name.set ( name.text ( ) );
					item.type.set ( type );

				};

				if ( kind == memory_kind::INT32 ) {

					field ( offset, 4, L"int" );
					field ( offset + 4, 4, L"int" );

				} else if ( kind == memory_kind::FLOAT ) {

					field ( offset, 4, L"float" );
					field ( offset + 4, 4, L"float" );

				} else if ( kind == memory_kind::DOUBLE )
					field ( offset, 8, L"double" );
				else if ( kind == memory_kind::POINTER )
					field ( offset, 8, L"void *" );
				else if ( kind == memory_kind::TEXT )
					field ( offset, 8, L"char[8]" );
				else
					field ( offset, 8, L"__int64" );

			}

			memory_struct = structs.count ( ) - 1;
			memory_cursor = 0;
			memory_scroll = scroller ( );
			script_touch ( );
			refresh_filter ( panel::STRUCTS );
			log ( log_kind::GOOD, base::writer ( ).add ( L"Made the structure " ).add ( made.name.get ( ) ).add ( L" from memory. Rename it and its fields in Structures." ).text ( ) );
			pending = base::max ( pending, 2 );

			return true;

		}

		case 'O': {

			int32_t count = structs.count ( );

			memory_struct = count ? ( memory_struct + 2 > count ? -1 : memory_struct + 1 ) : -1;
			memory_cursor = 0;
			memory_scroll = scroller ( );
			pending = base::max ( pending, 2 );

			return true;

		}

		default:
			return false;

	}

	float visible = 20.0f;

	if ( static_cast < float > ( memory_cursor ) < memory_scroll.target )
		memory_scroll.target = static_cast < float > ( memory_cursor );
	else if ( static_cast < float > ( memory_cursor ) > memory_scroll.target + visible )
		memory_scroll.target = static_cast < float > ( memory_cursor ) - visible;

	pending = base::max ( pending, 2 );

	return true;

}

void ui::app::draw_memory ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::code_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	bool live = debugger::active ( ) && debug_state.process_id != 0;
	float scanner_h = base::min ( 250.0f, area.h * 0.45f );
	math::rect header ( area.x, area.y, area.w, metric::header );
	math::rect body ( area.x, header.bottom ( ), area.w, area.h - metric::header - scanner_h );
	math::rect lower ( area.x, body.bottom ( ), area.w, scanner_h );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( header.x, header.bottom ( ) - 1.0f, header.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( !live ) {

		c.text ( L"Fitting", render::font::SMALL_STRONG, math::vec2 ( area.x + 14.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );
		c.text ( L"Start the program (F9) or attach to a process to read its memory here.", render::font::UI, math::vec2 ( area.center ( ).x, area.y + 90.0f ), ink ( tone::INK_SOFT ), render::align::CENTER );
		c.text ( L"Enter follows a pointer, Q D F E P T set how a row reads, C makes a structure from the rows above the cursor, O lays a structure over the memory, and the scanner finds values.", render::font::SMALL, math::vec2 ( area.center ( ).x, area.y + 114.0f ), ink ( tone::INK_FAINT ), render::align::CENTER );

		return;

	}

	if ( !memory_base )
		memory_base = debug_state.image_base ? debug_state.image_base : debug_state.registers [ debugger::stack_slot ( debug_state.wide ) ];

	debugger::modules ( memory_modules );

	const user_struct* shape = memory_struct >= 0 && memory_struct < structs.count ( ) ? &structs [ static_cast < size_t > ( memory_struct ) ] : nullptr;
	base::writer title;

	title.add ( L"Fitting at " ).hex ( memory_base );

	if ( shape )
		title.add ( L"  as  " ).add ( shape->name.get ( ) );

	c.text ( title.text ( ), render::font::SMALL_STRONG, math::vec2 ( area.x + 14.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );
	c.text ( debug_state.state == debugger::status::RUNNING ? L"Live, the process is running  \x00B7  G goes to an address, Backspace goes back" : L"G goes to an address  \x00B7  Enter follows a pointer  \x00B7  Backspace goes back", render::font::SMALL, math::vec2 ( area.right ( ) - 16.0f, header.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT );

	uint64_t id = make_id ( "memory" );
	widget& surface = state ( id );
	int32_t rows = memory_rows ( );
	float visible = body.h / row_h;

	scroll_region ( id, body );
	memory_scroll.target -= take_wheel ( id ) * 3.0f;
	glide ( memory_scroll, static_cast < float > ( rows ) - visible + 1.0f, row_h );
	interact ( id, body, surface );

	float offset = base::max ( memory_scroll.shown, 0.0f );
	int32_t first = static_cast < int32_t > ( offset );
	float shift = ( offset - static_cast < float > ( first ) ) * row_h;
	float x_off = area.x + 14.0f;
	float x_name = x_off + adv * 8.0f;
	float x_addr = x_name + ( shape ? adv * 18.0f : 0.0f );
	float x_hex = x_addr + adv * 18.0f;
	float x_value = x_hex + adv * 25.0f;
	float x_note = x_value + adv * 28.0f;

	if ( active_id == id && press_event ) {

		int32_t picked = first + static_cast < int32_t > ( ( mouse.y - body.y + shift ) / row_h );

		if ( picked >= 0 && picked < rows )
			memory_cursor = picked;

		if ( double_event )
			memory_key ( keys::RETURN );

	}

	c.push_clip ( body );

	for ( int32_t k = 0; k < static_cast < int32_t > ( visible ) + 2; k++ ) {

		int32_t row = first + k;

		if ( row >= rows )
			break;

		float y = body.y + static_cast < float > ( k ) * row_h - shift;
		float cy = y + row_h * 0.5f;
		int32_t size = 8;
		const user_field* field = nullptr;
		uint64_t address = memory_row_address ( row, size, field );
		uint8_t bytes [ 8 ] = { };
		bool known = debugger::peek ( address, bytes, 8 );
		memory_kind kind = field ? memory_kind::HEX : kind_at ( address );

		if ( row == memory_cursor )
			c.fill ( math::rect ( area.x, y, area.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		base::writer rel;

		rel.add ( L"+" ).hex ( address - memory_base, 3 );
		c.text ( rel.text ( ), render::font::MONO, math::vec2 ( x_off, cy ), ink ( tone::INK_FAINT ) );

		if ( field )
			c.text ( field->name.get ( ), render::font::MONO, math::vec2 ( x_name, cy ), ink ( tone::NAME ), render::align::LEFT, adv * 17.0f );

		base::writer where;

		where.hex ( address, debug_state.wide ? 12 : 8 );
		c.text ( where.text ( ), render::font::MONO, math::vec2 ( x_addr, cy ), ink ( tone::ADDRESS ) );

		if ( !known ) {

			c.text ( L"?? ?? ?? ?? ?? ?? ?? ??", render::font::MONO, math::vec2 ( x_hex, cy ), ink ( tone::INK_FAINT ) );

			continue;

		}

		base::writer hex_text;

		for ( int32_t i = 0; i < 8; i++ ) {

			if ( i )
				hex_text.add ( L" " );

			hex_text.hex ( bytes [ i ], 2 );

		}

		c.text ( hex_text.text ( ), render::font::MONO, math::vec2 ( x_hex, cy ), ink ( tone::BYTES ) );

		uint64_t qword = 0;
		uint32_t dwords [ 2 ] = { };
		float floats [ 2 ] = { };
		double real = 0.0;

		__builtin_memcpy ( &qword, bytes, 8 );
		__builtin_memcpy ( dwords, bytes, 8 );
		__builtin_memcpy ( floats, bytes, 8 );
		__builtin_memcpy ( &real, bytes, 8 );

		base::writer value;
		base::writer note;
		render::color value_tint = ink ( tone::NUMBER );

		if ( field && kind == memory_kind::HEX ) {

			const wchar_t* type = field->type.get ( );
			bool pointer = false;

			for ( const wchar_t* p = type; *p; p++ )
				pointer = pointer || *p == L'*';

			if ( pointer )
				kind = memory_kind::POINTER;
			else if ( base::same_text ( type, L"float" ) )
				kind = memory_kind::FLOAT;
			else if ( base::same_text ( type, L"double" ) )
				kind = memory_kind::DOUBLE;

		}

		switch ( kind ) {

			case memory_kind::INT32:
				value.number ( static_cast < int32_t > ( dwords [ 0 ] ) ).add ( L"   " ).number ( static_cast < int32_t > ( dwords [ 1 ] ) );
				break;

			case memory_kind::FLOAT:
				value.fixed ( floats [ 0 ], 4 ).add ( L"   " ).fixed ( floats [ 1 ], 4 );
				break;

			case memory_kind::DOUBLE:
				value.fixed ( real, 6 );
				break;

			case memory_kind::TEXT:

				value.add ( L"\"" );

				for ( int32_t i = 0; i < 8; i++ )
					value.add ( printable ( bytes [ i ] ) );

				value.add ( L"\"" );
				value_tint = ink ( tone::STRING );
				break;

			default: {

				uint64_t shown = debug_state.wide || size > 4 ? qword : dwords [ 0 ];

				if ( field && size < 8 ) {

					uint64_t mask = size >= 8 ? ~0ull : ( ( 1ull << ( size * 8 ) ) - 1 );

					shown = qword & mask;
					value.number ( static_cast < int64_t > ( shown ) );

				} else
					value.hex ( shown );

				describe_pointer ( shown, note );

				if ( kind == memory_kind::POINTER )
					value_tint = ink ( tone::GLOBAL );

				break;

			}

		}

		c.text ( value.text ( ), render::font::MONO, math::vec2 ( x_value, cy ), value_tint, render::align::LEFT, adv * 27.0f );

		if ( note.size ( ) )
			c.text ( note.text ( ), render::font::MONO, math::vec2 ( x_note, cy ), ink ( note.text ( ) [ 0 ] == L'"' || note.text ( ) [ 0 ] == L'L' ? tone::STRING : tone::FUNCTION ), render::align::LEFT, area.right ( ) - x_note - 70.0f );

		if ( kind != memory_kind::HEX )
			c.text ( memory_kind_names [ static_cast < int32_t > ( kind ) ], render::font::SMALL, math::vec2 ( area.right ( ) - 16.0f, cy ), ink ( tone::INK_FAINT ), render::align::RIGHT );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "memory_bar" ), body, memory_scroll, static_cast < float > ( rows ) + 1.0f, visible );
	draw_scanner ( lower );

}
