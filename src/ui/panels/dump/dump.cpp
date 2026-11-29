#include "ui/panels/dump/dump.h"

int32_t ui::app::dump_current_thread ( ) const {

	if ( !file.crash || file.crash->threads.empty ( ) )
		return -1;

	const loader::crash_image& image = *file.crash;

	if ( dump_thread >= 0 && dump_thread < image.threads.count ( ) )
		return dump_thread;

	return image.faulting >= 0 && image.faulting < image.threads.count ( ) ? image.faulting : 0;

}

void ui::app::draw_dump_inspector ( float x, float value_x, float inner, float& y ) {

	int32_t current = dump_current_thread ( );

	if ( current < 0 )
		return;

	render::canvas& c = canvas;
	const loader::crash_image& image = *file.crash;
	float row = metric::list_row;
	bool decimal = file.type != loader::format::MINIDUMP;

	auto heading = [ & ] ( const wchar_t* title ) {

		y += 6.0f;
		section_heading ( math::rect ( x, y, inner - 20.0f, 18.0f ), title, nullptr );
		y += 20.0f;
		c.fill ( math::rect ( x, y - 2.0f, inner - 20.0f, 1.0f ), 0.0f, ink ( tone::LINE ) );
		y += 2.0f;

	};

	auto pair = [ & ] ( const wchar_t* key, const wchar_t* value, render::color tint ) {

		c.text ( key, render::font::SMALL, math::vec2 ( x, y + row * 0.5f ), ink ( tone::INK_SOFT ) );
		c.text ( value, render::font::MONO_SMALL, math::vec2 ( value_x, y + row * 0.5f ), tint, render::align::LEFT, inner - 116.0f );
		y += row;

	};

	auto link = [ & ] ( uint64_t id, const wchar_t* key, const wchar_t* value, render::color tint ) {

		math::rect area ( x - 6.0f, y, inner - 8.0f, row );
		widget& item = state ( id );
		bool clicked = interact ( id, area, item );

		if ( item.hover > 0.01f )
			c.fill ( area, metric::radius, ink ( tone::HOVER ).fade ( item.hover ) );

		if ( item.hover > 0.5f )
			wanted_cursor = pointer::HAND;

		pair ( key, value, tint );

		return clicked;

	};

	heading ( image.threads.count ( ) == 1 ? L"THREAD" : L"THREADS" );

	for ( int32_t i = 0; i < image.threads.count ( ) && i < 64; i++ ) {

		const loader::crash_thread& thread = image.threads [ static_cast < size_t > ( i ) ];
		base::writer key;
		base::writer where;

		if ( decimal )
			key.number ( thread.id );
		else
			key.add ( L"0x" ).hex ( thread.id );

		if ( i == image.faulting )
			key.add ( L" \x2022" );

		if ( thread.context )
			loader::crash_place ( image, thread.pc, where );
		else
			where.add ( L"no registers" );

		if ( link ( make_id ( "dump_thread", i ), key.text ( ), where.text ( ), ink ( i == current ? tone::ACCENT : tone::INK ) ) ) {

			dump_thread = i;
			pending = base::max ( pending, 2 );

		}

	}

	const loader::crash_thread& thread = image.threads [ static_cast < size_t > ( current ) ];

	heading ( L"CALL STACK" );

	if ( !thread.frame_count )
		pair ( L"", L"No frames for this thread", ink ( tone::INK_FAINT ) );

	for ( int32_t i = 0; i < thread.frame_count; i++ ) {

		const loader::crash_frame& frame = image.frames [ static_cast < size_t > ( thread.first_frame + i ) ];
		base::writer key;
		base::writer text;

		uint64_t lookup = frame.how == loader::frame_source::CONTEXT || !frame.pc ? frame.pc : frame.pc - 1;
		const loader::symbol* named = loader::crash_nearest_symbol ( file, image, lookup );

		key.add ( L"#" ).number ( i );

		if ( named && loader::crash_symbol_fits ( file, image, *named, lookup ) ) {

			text.add ( named->name.get ( ) );

			if ( frame.pc != named->address )
				text.add ( L"+0x" ).hex ( frame.pc - named->address );

			text.add ( L"  " );

		}

		loader::crash_place ( image, frame.pc, text );

		if ( link ( make_id ( "dump_frame", static_cast < int64_t > ( current ) * 4096 + i ), key.text ( ), text.text ( ), ink ( i ? tone::FUNCTION : tone::WARNING ) ) )
			go ( frame.pc, true );

	}

	if ( thread.count ) {

		heading ( L"REGISTERS" );

		for ( int32_t i = 0; i < thread.count; i++ ) {

			const loader::crash_register& item = image.registers [ static_cast < size_t > ( thread.first + i ) ];
			base::writer value;

			value.hex ( item.value, item.width * 2 );

			if ( file.section_at ( item.value ) > 0 && item.width >= 4 ) {

				if ( link ( make_id ( "dump_register", static_cast < int64_t > ( current ) * 4096 + i ), item.name, value.text ( ), ink ( item.value == thread.pc ? tone::WARNING : tone::ADDRESS ) ) )
					go ( item.value, true );

			} else
				pair ( item.name, value.text ( ), ink ( tone::INK ) );

		}

	}

	if ( thread.vector_count ) {

		heading ( L"FLOATING POINT AND VECTORS" );

		for ( int32_t i = 0; i < thread.vector_count; i++ ) {

			const loader::crash_vector& item = image.vectors [ static_cast < size_t > ( thread.first_vector + i ) ];
			base::writer value;

			loader::crash_vector_text ( item, value );
			pair ( item.name, value.text ( ), ink ( item.kind == 2 ? tone::INK_SOFT : tone::NUMBER ) );

		}

	}

}
