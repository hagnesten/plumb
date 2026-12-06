#include "ui/views/memory/memory.h"
#include "ui/style/icons/icons.h"
#include "base/clock/clock.h"
#include "fitting/values/values.h"
#include "fitting/address/address.h"
#include "fitting/guess/guess.h"
#include "fitting/export/export.h"
#include "gauge/objects/objects.h"
#include "debugger/control/session/session.h"
#include "platform/keys/keys.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"

const ui::fit_type_group ui::fit_type_groups [ 7 ] = {

	{ L"Hex", static_cast < int32_t > ( fitting::kind::HEX8 ), 4, { L"8", L"16", L"32", L"64", nullptr } },
	{ L"Int", static_cast < int32_t > ( fitting::kind::INT8 ), 4, { L"8", L"16", L"32", L"64", nullptr } },
	{ L"UInt", static_cast < int32_t > ( fitting::kind::UINT8 ), 4, { L"8", L"16", L"32", L"64", nullptr } },
	{ L"Real", static_cast < int32_t > ( fitting::kind::BOOL ), 3, { L"Bool", L"Float", L"Double", nullptr, nullptr } },
	{ L"Math", static_cast < int32_t > ( fitting::kind::VEC2 ), 5, { L"Vec2", L"Vec3", L"Vec4", L"Mat3", L"Mat4" } },
	{ L"Text", static_cast < int32_t > ( fitting::kind::TEXT ), 4, { L"ASCII", L"UTF-16", L"char*", L"wchar_t*", nullptr } },
	{ L"Link", static_cast < int32_t > ( fitting::kind::POINTER ), 5, { L"Ptr", L"Class", L"Array", L"VTable", L"Func" } },

};

const wchar_t* ui::memory_leaf_name ( const wchar_t* path ) {

	const wchar_t* leaf = path;

	for ( const wchar_t* p = path; *p; p++ ) {

		if ( *p == L'/' || *p == L'\\' )
			leaf = p + 1;

	}

	return leaf;

}

bool ui::fit_vtable_name ( void* context, int32_t owner, int32_t node, int32_t entry, wchar_t* out, int32_t room ) {

	app& self = *static_cast < app* > ( context );
	int32_t width = self.fit_pointer_size ( );
	uint64_t table = 0;
	uint64_t function = 0;
	uint64_t slot = self.fit_base ( owner ) + static_cast < uint64_t > ( fitting::node_offset ( self.fit, owner, node, width ) );

	if ( !self.fit_read ( slot, &table, width ) || !table || !self.fit_read ( table + static_cast < uint64_t > ( entry * width ), &function, width ) || !function )
		return false;

	base::writer text;

	self.describe_pointer ( function, text );

	const wchar_t* name = text.text ( );

	for ( const wchar_t* at = name; *at; at++ ) {

		if ( *at == L'!' )
			name = at + 1;

	}

	if ( !*name || name [ 0 ] == L'+' )
		return false;

	int32_t length = 0;

	for ( ; name [ length ] && length < room - 1; length++ ) {

		wchar_t c = name [ length ];

		out [ length ] = ( c >= L'a' && c <= L'z' ) || ( c >= L'A' && c <= L'Z' ) || ( c >= L'0' && c <= L'9' ) || c == L'_' ? c : L'_';

	}

	out [ length ] = 0;

	return length > 0;

}

int32_t ui::app::fit_pointer_size ( ) const {

	if ( gauge::process_open ( gauge_process ) )
		return gauge_process.wide ? 8 : 4;

	return debug_state.wide || !debugger::active ( ) ? 8 : 4;

}

bool ui::app::fit_read ( uint64_t address, void* out, int32_t size ) {

	if ( size <= 0 || !gauge_ready ( ) )
		return false;

	uint64_t end = address + static_cast < uint64_t > ( size );

	for ( const fit_block& item : fit_blocks ) {

		if ( address >= item.base && end <= item.base + static_cast < uint64_t > ( item.data.count ( ) ) ) {

			if ( !item.ok )
				return false;

			__builtin_memcpy ( out, item.data.data ( ) + ( address - item.base ), static_cast < size_t > ( size ) );

			return true;

		}

	}

	gauge::source from = gauge_source ( );

	if ( !from.read )
		return false;

	if ( fit_blocks.count ( ) >= 256 )
		return from.read ( from.context, address, out, static_cast < size_t > ( size ) );

	uint64_t start = address & ~0xFFFull;
	uint64_t stop = ( end + 0xFFFull ) & ~0xFFFull;
	fit_block& made = fit_blocks.emplace ( );

	made.base = start;
	made.data.resize ( static_cast < size_t > ( stop - start ) );
	made.ok = from.read ( from.context, start, made.data.data ( ), static_cast < size_t > ( stop - start ) );

	if ( !made.ok ) {

		fit_blocks.pop ( );

		return from.read ( from.context, address, out, static_cast < size_t > ( size ) );

	}

	__builtin_memcpy ( out, made.data.data ( ) + ( address - start ), static_cast < size_t > ( size ) );

	return true;

}

uint64_t ui::app::fit_base ( int32_t index ) {

	if ( index < 0 || index >= fit.classes.count ( ) )
		return memory_base;

	const fitting::klass& owner = fit.classes [ static_cast < size_t > ( index ) ];

	if ( owner.address.empty ( ) )
		return memory_base;

	uint64_t value = 0;
	gauge::source from = gauge_source ( );

	if ( fitting::evaluate_address ( owner.address.get ( ), from, gauge_modules, value ) )
		return value;

	return 0;

}

void ui::app::fit_walk ( int32_t index, uint64_t base, int32_t depth, int32_t chain ) {

	if ( index < 0 || index >= fit.classes.count ( ) || chain > fit_chain_limit )
		return;

	int32_t width = fit_pointer_size ( );
	int32_t offset = 0;
	int32_t count = fit.classes [ static_cast < size_t > ( index ) ].nodes.count ( );

	for ( int32_t i = 0; i < count && fit_rows.count ( ) < fit_row_limit; i++ ) {

		const fitting::node& item = fit.classes [ static_cast < size_t > ( index ) ].nodes [ static_cast < size_t > ( i ) ];
		int32_t size = fitting::node_size ( fit, item, width );
		fit_row& row = fit_rows.emplace ( );

		row.owner = index;
		row.node = i;
		row.depth = depth;
		row.offset = offset;
		row.size = size;
		row.address = base + static_cast < uint64_t > ( offset );

		uint64_t here = row.address;

		if ( item.open ) {

			if ( item.type == fitting::kind::INSTANCE )
				fit_walk ( item.target, here, depth + 1, chain + 1 );
			else if ( item.type == fitting::kind::POINTER ) {

				uint64_t value = 0;

				if ( item.target >= 0 && fit_read ( here, &value, width ) && value )
					fit_walk ( item.target, value, depth + 1, chain + 1 );

			} else if ( item.type == fitting::kind::VTABLE || item.type == fitting::kind::ARRAY ) {

				uint64_t table = here;
				int32_t step = width;
				int32_t entries = item.length > 0 ? item.length : 1;

				if ( item.type == fitting::kind::VTABLE ) {

					table = 0;
					fit_read ( here, &table, width );

				} else
					step = item.element == fitting::kind::INSTANCE ? fitting::class_size ( fit, item.target, width ) : fitting::fixed_size ( item.element, width );

				for ( int32_t e = 0; e < entries && e < 512 && table && fit_rows.count ( ) < fit_row_limit; e++ ) {

					fit_row& entry = fit_rows.emplace ( );

					entry.owner = index;
					entry.node = i;
					entry.depth = depth + 1;
					entry.entry = e;
					entry.offset = e * step;
					entry.size = step;
					entry.address = table + static_cast < uint64_t > ( e * step );

					if ( item.type == fitting::kind::ARRAY && item.element == fitting::kind::INSTANCE )
						fit_walk ( item.target, entry.address, depth + 2, chain + 1 );

				}

			}

		}

		offset += size;

	}

}

void ui::app::fit_flatten ( ) {

	fit_rows.clear ( );

	if ( fit_class >= 0 && fit_class < fit.classes.count ( ) )
		fit_walk ( fit_class, fit_base ( fit_class ), 0, 0 );

	if ( memory_cursor >= fit_rows.count ( ) )
		memory_cursor = base::max ( fit_rows.count ( ) - 1, 0 );

}

double ui::app::fit_changed ( uint64_t address, const uint8_t* bytes, int32_t size ) {

	uint64_t hash = 0xCBF29CE484222325ull ^ static_cast < uint64_t > ( size );

	for ( int32_t i = 0; i < size; i++ ) {

		hash ^= bytes [ i ];
		hash *= 0x100000001B3ull;

	}

	for ( change_mark& item : fit_marks ) {

		if ( item.address != address )
			continue;

		if ( item.hash != hash ) {

			item.hash = hash;
			item.at = clock;

		}

		return clock - item.at;

	}

	if ( fit_marks.count ( ) > 8192 )
		fit_marks.clear ( );

	change_mark& made = fit_marks.emplace ( );

	made.address = address;
	made.hash = hash;

	return 100.0;

}

void ui::app::fit_selection ( int32_t& owner, int32_t& first, int32_t& last ) const {

	owner = -1;
	first = -1;
	last = -1;

	if ( memory_cursor < 0 || memory_cursor >= fit_rows.count ( ) )
		return;

	const fit_row& cursor = fit_rows [ static_cast < size_t > ( memory_cursor ) ];

	if ( cursor.entry >= 0 )
		return;

	owner = cursor.owner;
	first = cursor.node;
	last = cursor.node;

	if ( fit_anchor < 0 || fit_anchor >= fit_rows.count ( ) )
		return;

	const fit_row& anchor = fit_rows [ static_cast < size_t > ( fit_anchor ) ];

	if ( anchor.owner != owner || anchor.entry >= 0 || anchor.depth != cursor.depth )
		return;

	first = base::min ( anchor.node, cursor.node );
	last = base::max ( anchor.node, cursor.node );

}

void ui::app::fit_retype ( fitting::kind type ) {

	int32_t owner = -1;
	int32_t first = -1;
	int32_t last = -1;

	fit_selection ( owner, first, last );

	if ( owner < 0 ) {

		fit_status.set ( L"Pick a field first." );

		return;

	}

	remember_undo ( );

	for ( int32_t i = last; i >= first; i-- )
		fitting::retype ( fit, owner, i, type, fit_pointer_size ( ) );

	fit_anchor = -1;
	changed ( );
	pending = base::max ( pending, 2 );

}

void ui::app::fit_select_class ( int32_t index ) {

	fit_class = index;
	memory_cursor = 0;
	fit_anchor = -1;
	memory_scroll = scroller ( );
	set_field_text ( fit_address, index >= 0 && index < fit.classes.count ( ) ? fit.classes [ static_cast < size_t > ( index ) ].address.get ( ) : L"" );
	pending = base::max ( pending, 2 );

}

void ui::app::fit_new_class ( uint64_t address ) {

	base::writer where;

	if ( address )
		where.hex ( address );

	remember_undo ( );
	fit_select_class ( fitting::add_class ( fit, nullptr, where.text ( ), 64 ) );
	changed ( );

}

void ui::app::fit_follow ( int32_t row ) {

	if ( row < 0 || row >= fit_rows.count ( ) )
		return;

	const fit_row& at = fit_rows [ static_cast < size_t > ( row ) ];
	fitting::node& item = fit.classes [ static_cast < size_t > ( at.owner ) ].nodes [ static_cast < size_t > ( at.node ) ];

	if ( at.entry >= 0 )
		return;

	if ( item.type == fitting::kind::POINTER && item.target < 0 ) {

		uint64_t value = 0;

		if ( !fit_read ( at.address, &value, fit_pointer_size ( ) ) || !value ) {

			fit_status.set ( L"The pointer is null, so there is nothing to follow yet." );

			return;

		}

		remember_undo ( );

		int32_t made = fitting::add_class ( fit, nullptr, L"", 64 );
		fitting::node& again = fit.classes [ static_cast < size_t > ( at.owner ) ].nodes [ static_cast < size_t > ( at.node ) ];

		again.target = made;
		again.open = true;

		fitting::guess_context context;
		gauge::source from = gauge_source ( );

		fitting::prepare_guess ( context, from );
		fitting::guess_class ( fit, made, context, value );
		fit_status.set ( base::writer ( ).add ( L"Followed the pointer into the new class " ).add ( fit.classes [ static_cast < size_t > ( made ) ].name.get ( ) ).add ( L" and guessed its fields." ).text ( ) );
		changed ( );

		return;

	}

	if ( item.type == fitting::kind::INSTANCE || item.type == fitting::kind::POINTER || item.type == fitting::kind::VTABLE || item.type == fitting::kind::ARRAY ) {

		item.open = !item.open;
		changed ( );

	}

}

void ui::app::fit_guess ( ) {

	if ( fit_class < 0 ) {

		fit_status.set ( L"Make or pick a class first." );

		return;

	}

	if ( !gauge_ready ( ) ) {

		fit_status.set ( L"Open a process in Gauge or start the debugger to read memory to guess from." );

		return;

	}

	fitting::guess_context context;
	gauge::source from = gauge_source ( );

	fitting::prepare_guess ( context, from );
	remember_undo ( );

	int32_t changed_count = fitting::guess_class ( fit, fit_class, context, fit_base ( fit_class ) );

	fit_status.set ( base::writer ( ).add ( L"Guessed " ).number ( changed_count ).add ( changed_count == 1 ? L" field from memory." : L" fields from memory." ).text ( ) );
	changed ( );

}

void ui::app::fit_export_header ( bool save ) {

	if ( fit.classes.empty ( ) ) {

		fit_status.set ( L"There are no classes to export." );

		return;

	}

	base::list < wchar_t > text;
	fitting::vtable_names names;

	names.context = this;
	names.name_of = fit_vtable_name;
	fitting::header_text ( fit, fit_pointer_size ( ), names, text );
	text.push ( 0 );

	if ( !save ) {

		copy_text ( text.data ( ) );
		fit_status.set ( base::writer ( ).add ( L"Copied the C header for " ).number ( fit.classes.count ( ) ).add ( fit.classes.count ( ) == 1 ? L" class." : L" classes." ).text ( ) );

		return;

	}

	base::writer path;

	project_beside ( path );

	int32_t cut = path.size ( );

	while ( cut > 0 && path.text ( ) [ cut - 1 ] != L'.' )
		cut--;

	base::writer target;

	for ( int32_t i = 0; i < ( cut > 0 ? cut - 1 : path.size ( ) ); i++ )
		target.add ( path.text ( ) [ i ] );

	target.add ( L"_fitting.h" );

	base::list < char > bytes;
	char utf8 [ 8 ];

	for ( int32_t i = 0; text [ static_cast < size_t > ( i ) ]; i++ ) {

		wchar_t one [ 2 ] = { text [ static_cast < size_t > ( i ) ], 0 };
		int32_t made = base::utf8_from_wide ( one, 1, utf8, 8 );

		for ( int32_t k = 0; k < made; k++ )
			bytes.push ( utf8 [ k ] );

	}

	files::write_later ( target.text ( ), bytes.data ( ), bytes.count ( ) );
	fit_status.set ( base::writer ( ).add ( L"Saved " ).add ( target.text ( ) ).text ( ) );

}

void ui::app::fit_to_structs ( ) {

	if ( fit.classes.empty ( ) ) {

		fit_status.set ( L"There are no classes to hand to the decompiler." );

		return;

	}

	base::list < int32_t > order;
	int32_t written = 0;

	fitting::class_order ( fit, order );
	remember_undo ( );

	for ( int32_t c : order ) {

		const fitting::klass& owner = fit.classes [ static_cast < size_t > ( c ) ];
		int32_t index = -1;

		for ( int32_t s = 0; s < structs.count ( ); s++ ) {

			if ( base::same_text ( structs [ static_cast < size_t > ( s ) ].name.get ( ), owner.name.get ( ) ) )
				index = s;

		}

		if ( index < 0 ) {

			user_struct& made = structs.emplace ( );

			made.name.set ( owner.name.get ( ) );
			index = structs.count ( ) - 1;

		}

		structs [ static_cast < size_t > ( index ) ].fields.clear ( );

		base::list < fitting::field_out > fields;

		fitting::decompiler_fields ( fit, c, fit_pointer_size ( ), fields );

		for ( const fitting::field_out& item : fields ) {

			if ( !add_field ( index, item.offset, item.name.get ( ), item.type.get ( ) ) )
				add_field ( index, item.offset, item.name.get ( ), base::writer ( ).add ( L"char[" ).number ( item.size ).add ( L"]" ).text ( ) );

		}

		written++;

	}

	names_revision++;
	refresh_filter ( panel::STRUCTS );
	changed ( );
	fit_status.set ( base::writer ( ).add ( L"The decompiler now knows " ).number ( written ).add ( written == 1 ? L" class from Fitting." : L" classes from Fitting." ).text ( ) );

}

void ui::app::fit_begin_edit ( int32_t row, int32_t column ) {

	base::writer text;

	if ( column == 3 ) {

		if ( row < 0 || row >= fit.classes.count ( ) )
			return;

		text.add ( fit.classes [ static_cast < size_t > ( row ) ].name.get ( ) );

	} else {

		if ( row < 0 || row >= fit_rows.count ( ) || fit_rows [ static_cast < size_t > ( row ) ].entry >= 0 )
			return;

		const fit_row& at = fit_rows [ static_cast < size_t > ( row ) ];
		const fitting::node& item = fit.classes [ static_cast < size_t > ( at.owner ) ].nodes [ static_cast < size_t > ( at.node ) ];

		if ( column == 0 )
			fitting::field_name ( item, at.offset, text );
		else if ( column == 2 )
			text.add ( item.comment.get ( ) );
		else {

			uint8_t bytes [ 64 ] = { };
			int32_t size = base::min ( at.size, 64 );

			if ( fit_read ( at.address, bytes, size ) )
				fitting::format_value ( item, bytes, size, fit_pointer_size ( ), text );

			if ( fitting::is_hex ( item.type ) ) {

				uint64_t value = 0;

				__builtin_memcpy ( &value, bytes, static_cast < size_t > ( base::min ( size, 8 ) ) );
				text.clear ( );
				text.hex ( value, size * 2 );

			}

			if ( item.type == fitting::kind::TEXT || item.type == fitting::kind::WTEXT ) {

				base::writer bare;
				const wchar_t* inner = text.text ( );

				while ( *inner && *inner != L'"' )
					inner++;

				if ( *inner )
					inner++;

				for ( ; *inner && *inner != L'"'; inner++ )
					bare.add ( *inner );

				text.clear ( );
				text.add ( bare.text ( ) );

			}

		}

	}

	fit_edit_row = row;
	fit_edit_column = column;
	set_field_text ( fit_edit, text.text ( ) );
	focus_field ( make_id ( "fit_edit" ), fit_edit, true );

}

void ui::app::fit_finish_edit ( ) {

	wchar_t text [ 257 ];

	base::copy_text ( fit_edit.text, text, base::min ( fit_edit.length + 1, 257 ) );
	text [ fit_edit.length ] = 0;

	int32_t row = fit_edit_row;
	int32_t column = fit_edit_column;

	fit_edit_row = -1;
	focus_id = 0;
	focused_field = nullptr;

	if ( column == 3 ) {

		if ( row >= 0 && row < fit.classes.count ( ) && text [ 0 ] ) {

			remember_undo ( );
			fit.classes [ static_cast < size_t > ( row ) ].name.set ( text );
			changed ( );

		}

		return;

	}

	if ( row < 0 || row >= fit_rows.count ( ) )
		return;

	const fit_row& at = fit_rows [ static_cast < size_t > ( row ) ];
	fitting::node& item = fit.classes [ static_cast < size_t > ( at.owner ) ].nodes [ static_cast < size_t > ( at.node ) ];

	if ( column == 0 || column == 2 ) {

		remember_undo ( );

		if ( column == 0 )
			item.name.set ( text );
		else
			item.comment.set ( text );

		changed ( );

		return;

	}

	uint8_t bytes [ 512 ];
	int32_t length = 0;
	gauge::source from = gauge_source ( );

	if ( !fitting::encode_value ( item, text, fit_pointer_size ( ), bytes, 512, length ) || !length ) {

		fit_status.set ( L"That value does not fit this field's type." );

		return;

	}

	if ( !from.write || !from.write ( from.context, at.address, bytes, static_cast < size_t > ( length ) ) ) {

		fit_status.set ( L"The process refused the write." );

		return;

	}

	fit_blocks.clear ( );
	fit_status.set ( base::writer ( ).add ( L"Wrote " ).number ( length ).add ( length == 1 ? L" byte at " : L" bytes at " ).hex ( at.address ).text ( ) );

}

void ui::app::memory_go ( uint64_t address, bool remember ) {

	if ( fit_class < 0 || fit_class >= fit.classes.count ( ) ) {

		fit_new_class ( address );

		return;

	}

	if ( remember ) {

		memory_history.push ( fit_base ( fit_class ) );

		if ( memory_history.count ( ) > 256 )
			memory_history.remove_at ( 0 );

	}

	base::writer where;

	where.hex ( address );
	fit.classes [ static_cast < size_t > ( fit_class ) ].address.set ( where.text ( ) );
	set_field_text ( fit_address, where.text ( ) );
	memory_base = address;
	memory_cursor = 0;
	memory_scroll = scroller ( );
	changed ( );
	pending = base::max ( pending, 2 );

}

bool ui::app::memory_back ( ) {

	if ( memory_history.empty ( ) || fit_class < 0 )
		return false;

	uint64_t address = memory_history.back ( );

	memory_history.pop ( );
	memory_go ( address, false );

	return true;

}

void ui::app::describe_pointer ( uint64_t value, base::writer& out ) const {

	if ( value < 0x10000 )
		return;

	wchar_t name [ 200 ];

	if ( debug_state.image_base && value >= debug_state.image_base && debugger::active ( ) ) {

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

	for ( const gauge::module_span& item : gauge_modules ) {

		if ( value >= item.base && value < item.base + item.size ) {

			if ( file.loaded ( ) && base::compare_folded ( item.name.get ( ), file.name.get ( ) ) == 0 ) {

				uint64_t address = value - item.base + file.base;

				if ( db && analysis_applied ) {

					for ( const analysis::class_info& entry : db->classes ) {

						if ( entry.vtable == address ) {

							out.add ( L"vtable for " ).add ( entry.name.get ( ) );

							return;

						}

					}

				}

				if ( symbol_name ( address, true, name, 200 ) ) {

					out.add ( item.name.get ( ) ).add ( L"!" ).add ( name );

					return;

				}

			}

			out.add ( item.name.get ( ) ).add ( L"+" ).hex ( value - item.base );

			return;

		}

	}

	uint8_t bytes [ 48 ] = { };
	app* self = const_cast < app* > ( this );

	if ( !self->fit_read ( value, bytes, sizeof ( bytes ) ) )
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

	if ( self->object_name ( value, out ) )
		return;

	if ( debugger::active ( ) && self->debug_regions_serial != debug_state.serial ) {

		self->debug_regions_serial = debug_state.serial;
		debugger::regions ( self->debug_regions );

	}

	for ( const debugger::memory_region& item : debug_regions ) {

		if ( value >= item.base && value - item.base < item.size && item.name [ 0 ] ) {

			out.add ( item.name );

			return;

		}

	}

	out.add ( L"heap or stack" );

}

bool ui::app::object_name ( uint64_t object, base::writer& out ) {

	gauge::source from = gauge_source ( );
	gauge::object_type found;

	if ( gauge::identify_object ( from, object, found ) ) {

		out.add ( found.name.get ( ) );

		if ( found.offset )
			out.add ( L" at +" ).hex ( static_cast < uint64_t > ( found.offset ) );

		if ( !found.bases.empty ( ) )
			out.add ( L" : " ).add ( found.bases [ 0 ].get ( ) );

		return true;

	}

	uint64_t vtable = 0;

	if ( !db || !analysis_applied || !gauge::source_ready ( from ) || !gauge::read_pointer ( from, object, vtable ) )
		return false;

	for ( const gauge::module_span& item : gauge_modules ) {

		if ( vtable < item.base || vtable >= item.base + item.size || base::compare_folded ( item.name.get ( ), file.name.get ( ) ) != 0 )
			continue;

		int32_t owner = db->class_at_vtable ( vtable - item.base + file.base );

		if ( owner < 0 )
			return false;

		const analysis::class_info& info = db->classes [ static_cast < size_t > ( owner ) ];

		out.add ( info.name.get ( ) );

		if ( info.offset )
			out.add ( L" at +" ).hex ( static_cast < uint64_t > ( info.offset ) );

		return true;

	}

	return false;

}

bool ui::app::memory_key ( uint32_t code ) {

	int32_t rows = fit_rows.count ( );
	int32_t before = memory_cursor;

	auto move_cursor = [ & ] ( int32_t to ) {

		if ( key_shift ) {

			if ( fit_anchor < 0 )
				fit_anchor = memory_cursor;

		} else
			fit_anchor = -1;

		memory_cursor = base::clamp ( to, 0, base::max ( rows - 1, 0 ) );

	};

	switch ( code ) {

		case keys::UP:

			if ( key_control && memory_cursor < rows ) {

				const fit_row& at = fit_rows [ static_cast < size_t > ( memory_cursor ) ];

				if ( at.entry < 0 && at.node > 0 ) {

					remember_undo ( );
					fitting::move_node ( fit, at.owner, at.node, at.node - 1 );
					memory_cursor--;
					changed ( );

				}

				return true;

			}

			move_cursor ( memory_cursor - 1 );
			break;

		case keys::DOWN:

			if ( key_control && memory_cursor < rows ) {

				const fit_row& at = fit_rows [ static_cast < size_t > ( memory_cursor ) ];

				if ( at.entry < 0 && at.node + 1 < fit.classes [ static_cast < size_t > ( at.owner ) ].nodes.count ( ) ) {

					remember_undo ( );
					fitting::move_node ( fit, at.owner, at.node, at.node + 1 );
					memory_cursor++;
					changed ( );

				}

				return true;

			}

			move_cursor ( memory_cursor + 1 );
			break;

		case keys::PRIOR:
			move_cursor ( memory_cursor - 24 );
			break;

		case keys::NEXT:
			move_cursor ( memory_cursor + 24 );
			break;

		case keys::HOME:
			move_cursor ( 0 );
			break;

		case keys::END:
			move_cursor ( rows - 1 );
			break;

		case keys::RETURN:
			fit_follow ( memory_cursor );
			return true;

		case keys::BACK:
			memory_back ( );
			return true;

		case keys::INSERT:

			if ( fit_class >= 0 ) {

				int32_t owner = -1;
				int32_t first = -1;
				int32_t last = -1;

				fit_selection ( owner, first, last );
				remember_undo ( );
				fitting::add_bytes ( fit, owner >= 0 ? owner : fit_class, owner >= 0 ? last + 1 : -1, key_shift ? 64 : 8 );
				changed ( );

			}

			return true;

		case keys::DELETE_KEY: {

			int32_t owner = -1;
			int32_t first = -1;
			int32_t last = -1;

			fit_selection ( owner, first, last );

			if ( owner >= 0 ) {

				remember_undo ( );
				fitting::remove_nodes ( fit, owner, first, last - first + 1 );
				fit_anchor = -1;
				changed ( );

			}

			return true;

		}

		case 'N':
			fit_begin_edit ( memory_cursor, 0 );
			return true;

		case 'Q': fit_retype ( fitting::kind::HEX64 ); return true;
		case 'D': fit_retype ( fitting::kind::INT32 ); return true;
		case 'F': fit_retype ( fitting::kind::FLOAT ); return true;
		case 'E': fit_retype ( fitting::kind::DOUBLE ); return true;
		case 'P': fit_retype ( fitting::kind::POINTER ); return true;
		case 'T': fit_retype ( fitting::kind::TEXT ); return true;
		case 'U': fit_retype ( fitting::kind::WTEXT ); return true;
		case 'V': fit_retype ( fitting::kind::VEC3 ); return true;
		case 'M': fit_retype ( fitting::kind::MAT4 ); return true;
		case 'C': fit_retype ( fitting::kind::INSTANCE ); return true;
		case 'B': fit_retype ( fitting::kind::BOOL ); return true;
		case 'L': fit_retype ( fitting::kind::VTABLE ); return true;
		case 'A': fit_retype ( fitting::kind::ARRAY ); return true;

		case 'R':
			fit_guess ( );
			return true;

		default:
			return false;

	}

	if ( before != memory_cursor ) {

		float visible = 20.0f;

		if ( static_cast < float > ( memory_cursor ) < memory_scroll.target )
			memory_scroll.target = static_cast < float > ( memory_cursor );
		else if ( static_cast < float > ( memory_cursor ) > memory_scroll.target + visible )
			memory_scroll.target = static_cast < float > ( memory_cursor ) - visible;

	}

	pending = base::max ( pending, 2 );

	return true;

}

void ui::app::draw_fit_classes ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	math::rect bar ( area.x, area.y, area.w, metric::header );
	int32_t width = fit_pointer_size ( );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Classes", render::font::SMALL_STRONG, math::vec2 ( bar.x + 12.0f, bar.center ( ).y ), ink ( tone::INK_SOFT ) );

	float bw = c.measure ( L"Delete", render::font::SMALL ) + 14.0f;

	if ( gauge_chip ( make_id ( "fit_delete_class" ), math::rect ( bar.right ( ) - bw - 6.0f, bar.y + 3.0f, bw, bar.h - 6.0f ), L"Delete", false, fit_class >= 0 ) ) {

		remember_undo ( );
		fitting::remove_class ( fit, fit_class );
		fit_select_class ( base::min ( fit_class, fit.classes.count ( ) - 1 ) );
		changed ( );

	}

	float nw = c.measure ( L"New", render::font::SMALL ) + 14.0f;

	if ( gauge_chip ( make_id ( "fit_new_class" ), math::rect ( bar.right ( ) - bw - nw - 8.0f, bar.y + 3.0f, nw, bar.h - 6.0f ), L"New", false, true ) )
		fit_new_class ( fit_class >= 0 ? fit_base ( fit_class ) : memory_base );

	math::rect list ( area.x, bar.bottom ( ), area.w, area.bottom ( ) - bar.bottom ( ) );
	int32_t total = fit.classes.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "fit_classes", list, fit_class_scroll, total, first, shift, doubled );

	if ( fit_edit_row >= 0 && fit_edit_column == 3 && focus_id != make_id ( "fit_edit" ) )
		fit_edit_row = -1;

	if ( picked >= 0 ) {

		if ( picked != fit_class )
			fit_select_class ( picked );

		if ( doubled )
			fit_begin_edit ( picked, 3 );

	}

	c.push_clip ( list );

	if ( !total )
		c.text ( L"Press New to start a class.", render::font::SMALL, math::vec2 ( list.x + 12.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t index = first + k;
		const fitting::klass& owner = fit.classes [ static_cast < size_t > ( index ) ];
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;
		base::writer size;

		if ( index == fit_class )
			c.fill ( math::rect ( list.x, y, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		size.add ( L"0x" ).hex ( static_cast < uint64_t > ( fitting::class_size ( fit, index, width ) ) );

		if ( fit_edit_row == index && fit_edit_column == 3 ) {

			if ( text_field ( make_id ( "fit_edit" ), fit_edit, math::rect ( list.x + 6.0f, y + 1.0f, list.w - 12.0f, row_h - 2.0f ), L"Class name", 0, render::font::UI ) )
				fit_finish_edit ( );

			continue;

		}

		c.text ( owner.name.get ( ), render::font::UI, math::vec2 ( list.x + 12.0f, ry ), index == fit_class ? ink ( tone::INK ) : ink ( tone::INK_SOFT ), render::align::LEFT, list.w - 70.0f );
		c.text ( size.text ( ), render::font::MONO, math::vec2 ( list.right ( ) - 10.0f, ry ), ink ( tone::INK_FAINT ), render::align::RIGHT );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "fit_classes_bar" ), list, fit_class_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

int32_t ui::app::draw_fit_types ( math::rect area, bool draw ) {

	render::canvas& c = canvas;
	float x = area.x + 10.0f;
	float row = area.h;
	int32_t picked = -1;
	int32_t owner = -1;
	int32_t first = -1;
	int32_t last = -1;

	fit_selection ( owner, first, last );

	if ( owner >= 0 )
		picked = static_cast < int32_t > ( fit.classes [ static_cast < size_t > ( owner ) ].nodes [ static_cast < size_t > ( first ) ].type );

	float pad = 4.0f;
	float gap = 1.0f;
	float caption_gap = 5.0f;
	float group_gap = 10.0f;
	float limit = area.right ( ) - 10.0f;
	float top = area.y;
	int32_t lines = 1;

	for ( const fit_type_group& group : fit_type_groups ) {

		float caption_w = math::ceil ( c.measure ( group.caption, render::font::SMALL ) );
		float group_w = caption_w + caption_gap;

		for ( int32_t i = 0; i < group.count; i++ )
			group_w += math::ceil ( c.measure ( group.labels [ i ], render::font::SMALL ) ) + pad * 2.0f + gap;

		if ( x > area.x + 10.0f && x + group_w - gap > limit ) {

			x = area.x + 10.0f;
			top += row;
			lines++;

		}

		if ( draw )
			c.text ( group.caption, render::font::SMALL, math::vec2 ( x, top + row * 0.5f ), ink ( tone::INK_FAINT ) );

		x += caption_w + caption_gap;

		for ( int32_t i = 0; i < group.count; i++ ) {

			int32_t kind_index = group.first + i;
			float w = math::ceil ( c.measure ( group.labels [ i ], render::font::SMALL ) ) + pad * 2.0f;

			if ( x + w > limit ) {

				x = area.x + 10.0f + caption_w + caption_gap;
				top += row;
				lines++;

			}

			if ( draw && gauge_chip ( make_id ( "fit_type", kind_index ), math::rect ( x, top + 2.0f, w, row - 4.0f ), group.labels [ i ], picked == kind_index, owner >= 0 ) )
				fit_retype ( static_cast < fitting::kind > ( kind_index ) );

			x += w + gap;

		}

		x += group_gap - gap;

	}

	return lines;

}

void ui::app::draw_memory ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::code_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	int32_t width = fit_pointer_size ( );
	math::rect header ( area.x, area.y, area.w, metric::header );
	const wchar_t* tool_labels [ 7 ] = { L"Add 8", L"Add 64", L"Add 1K", L"Guess types", L"Copy C header", L"Save C header", L"To structs" };
	float tools_w = 20.0f;

	for ( int32_t i = 0; i < 7; i++ )
		tools_w += math::ceil ( c.measure ( tool_labels [ i ], render::font::SMALL ) ) + 14.0f + 2.0f + ( i == 2 || i == 3 ? 10.0f : 0.0f );

	bool tools_below = 10.0f + 52.0f + 306.0f + adv * 16.0f + tools_w > area.w;
	math::rect tools ( area.x, header.bottom ( ), area.w, metric::field + 8.0f + ( tools_below ? metric::field : 0.0f ) );
	int32_t type_lines = draw_fit_types ( math::rect ( area.x, tools.bottom ( ), area.w, metric::field ), false );
	math::rect types ( area.x, tools.bottom ( ), area.w, metric::field * static_cast < float > ( type_lines ) );
	math::rect lower ( area.x, types.bottom ( ) + 4.0f, area.w, area.bottom ( ) - types.bottom ( ) - 4.0f );
	math::rect classes ( lower.x, lower.y, 200.0f, lower.h );
	math::rect tree ( classes.right ( ) + 1.0f, lower.y, lower.w - 201.0f, lower.h );

	fit_blocks.clear ( );

	if ( fit_class >= fit.classes.count ( ) )
		fit_select_class ( fit.classes.count ( ) - 1 );

	if ( fit_class < 0 && !fit.classes.empty ( ) )
		fit_select_class ( 0 );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( header.x, header.bottom ( ) - 1.0f, header.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::GRID, math::vec2 ( area.x + 19.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );
	c.text ( L"Fitting", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );

	base::writer target;

	if ( gauge::process_open ( gauge_process ) )
		target.add ( gauge_process.name.get ( ) ).add ( L" (" ).number ( gauge_process.id ).add ( L")" );
	else if ( debugger::active ( ) )
		target.add ( L"the process under the debugger" );
	else
		target.add ( L"no process: open one in Gauge (Ctrl+6) or start the debugger" );

	float target_w = c.text ( target.text ( ), render::font::SMALL, math::vec2 ( area.x + 92.0f, header.center ( ).y ), ink ( tone::INK_FAINT ) );
	base::writer object;

	if ( fit_class >= 0 && fit_base ( fit_class ) && object_name ( fit_base ( fit_class ), object ) ) {

		base::writer line;

		line.add ( L"object: " ).add ( object.text ( ) );
		c.text ( line.text ( ), render::font::SMALL, math::vec2 ( area.x + 92.0f + target_w + 18.0f, header.center ( ).y ), ink ( tone::TYPE ), render::align::LEFT, header.w * 0.4f );

	}

	if ( !fit_status.empty ( ) )
		c.text ( fit_status.get ( ), render::font::SMALL, math::vec2 ( header.right ( ) - 14.0f, header.center ( ).y ), ink ( tone::INK_FAINT ).fade ( fit_status.alpha ( base::seconds ( ) ) ),render::align::RIGHT, header.w * 0.45f );

	c.fill ( tools, 0.0f, ink ( tone::PANEL ) );

	float x = tools.x + 10.0f;
	float ty = tools.y + 4.0f;

	float line_y = ty + metric::field * 0.5f;

	c.text ( L"Address", render::font::SMALL, math::vec2 ( x, line_y ), ink ( tone::INK_FAINT ) );
	x += 52.0f;

	if ( text_field ( make_id ( "fit_address" ), fit_address, math::rect ( x, ty, 300.0f, metric::field ), L"Like game.exe+1A2B0 or [game.exe+10]+18", 0, render::font::MONO ) && fit_class >= 0 ) {

		wchar_t text [ 257 ];

		base::copy_text ( fit_address.text, text, base::min ( fit_address.length + 1, 257 ) );
		text [ fit_address.length ] = 0;
		remember_undo ( );
		fit.classes [ static_cast < size_t > ( fit_class ) ].address.set ( text );
		focus_id = 0;
		focused_field = nullptr;
		changed ( );

	}

	x += 306.0f;

	if ( fit_class >= 0 ) {

		base::writer resolved;
		uint64_t value = fit_base ( fit_class );

		resolved.add ( L"= " );

		if ( value )
			resolved.hex ( value );
		else
			resolved.add ( L"??" );

		c.text ( resolved.text ( ), render::font::MONO, math::vec2 ( x, line_y ), value ? ink ( tone::ADDRESS ) : ink ( tone::WARNING ) );

	}

	x += adv * 16.0f;

	if ( tools_below ) {

		x = tools.x + 10.0f;
		ty += metric::field;

	}

	{

		const wchar_t* const* labels = tool_labels;

		for ( int32_t i = 0; i < 7; i++ ) {

			float w = math::ceil ( c.measure ( labels [ i ], render::font::SMALL ) ) + 14.0f;
			bool enabled = i < 4 ? fit_class >= 0 : !fit.classes.empty ( );

			if ( gauge_chip ( make_id ( "fit_tool", i ), math::rect ( x, ty + 2.0f, w, metric::field - 4.0f ), labels [ i ], false, enabled ) ) {

				if ( i < 3 ) {

					remember_undo ( );
					fitting::add_bytes ( fit, fit_class, -1, i == 0 ? 8 : ( i == 1 ? 64 : 1024 ) );
					changed ( );

				} else if ( i == 3 )
					fit_guess ( );
				else if ( i == 4 || i == 5 )
					fit_export_header ( i == 5 );
				else
					fit_to_structs ( );

			}

			x += w + 2.0f;

			if ( i == 2 || i == 3 )
				x += 10.0f;

		}

	}

	c.fill ( types, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( types.x, types.bottom ( ) + 3.0f, types.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	draw_fit_types ( math::rect ( types.x, types.y, types.w, metric::field ), true );
	draw_fit_classes ( classes );
	c.fill ( math::rect ( classes.right ( ), lower.y, 1.0f, lower.h ), 0.0f, ink ( tone::LINE ) );

	fit_flatten ( );

	uint64_t id = make_id ( "memory" );
	widget& surface = state ( id );
	int32_t rows = fit_rows.count ( );
	float visible = tree.h / row_h;

	c.fill ( tree, 0.0f, ink ( tone::BASE ) );
	scroll_region ( id, tree );
	memory_scroll.target -= take_wheel ( id ) * 3.0f;
	glide ( memory_scroll, static_cast < float > ( rows ) - visible + 1.0f, row_h );
	interact ( id, tree, surface );

	float offset = base::max ( memory_scroll.shown, 0.0f );
	int32_t first = static_cast < int32_t > ( offset );
	float shift = ( offset - static_cast < float > ( first ) ) * row_h;
	float x_off = tree.x + 12.0f;
	float x_addr = x_off + adv * 7.0f;
	float x_tree = x_addr + adv * ( width == 8 ? 14.0f : 10.0f );
	float type_w = adv * 11.0f;
	float name_w = adv * 20.0f;
	int32_t hovered = first + static_cast < int32_t > ( ( mouse.y - tree.y + shift ) / row_h );

	if ( fit_edit_row >= 0 && fit_edit_column != 3 && focus_id != make_id ( "fit_edit" ) )
		fit_edit_row = -1;

	if ( active_id == id && press_event && hovered >= 0 && hovered < rows ) {

		if ( key_shift ) {

			if ( fit_anchor < 0 )
				fit_anchor = memory_cursor;

		} else
			fit_anchor = -1;

		memory_cursor = hovered;
		fit_drag = key_shift ? -1 : hovered;
		fit_moved = false;

		const fit_row& at = fit_rows [ static_cast < size_t > ( hovered ) ];
		float indent = x_tree + static_cast < float > ( at.depth ) * 16.0f;

		if ( mouse.x >= indent && mouse.x < indent + 14.0f )
			fit_follow ( hovered );
		else if ( double_event ) {

			float name_x = indent + 16.0f + type_w;
			float value_x = name_x + name_w;

			if ( mouse.x >= value_x + adv * 30.0f && at.entry < 0 )
				fit_begin_edit ( hovered, 2 );
			else if ( mouse.x >= value_x )
				fit_begin_edit ( hovered, 1 );
			else if ( mouse.x >= name_x )
				fit_begin_edit ( hovered, 0 );
			else
				fit_follow ( hovered );

		}

	}

	if ( mouse_down && active_id == id && fit_drag >= 0 && fit_drag < rows && hovered >= 0 && hovered < rows && hovered != fit_drag ) {

		const fit_row& from_row = fit_rows [ static_cast < size_t > ( fit_drag ) ];
		const fit_row& to_row = fit_rows [ static_cast < size_t > ( hovered ) ];

		if ( from_row.entry < 0 && to_row.entry < 0 && from_row.owner == to_row.owner && from_row.depth == to_row.depth ) {

			if ( !fit_moved )
				remember_undo ( );

			fitting::move_node ( fit, from_row.owner, from_row.node, to_row.node );
			fit_moved = true;
			fit_drag = hovered;
			memory_cursor = hovered;
			fit_flatten ( );
			rows = fit_rows.count ( );

		}

	}

	if ( !mouse_down && fit_drag >= 0 ) {

		if ( fit_moved )
			changed ( );

		fit_drag = -1;

	}

	if ( fit_drag >= 0 && fit_moved )
		wanted_cursor = pointer::SIZE_NS;

	int32_t sel_owner = -1;
	int32_t sel_first = -1;
	int32_t sel_last = -1;

	fit_selection ( sel_owner, sel_first, sel_last );
	c.push_clip ( tree );

	if ( fit_class < 0 )
		c.paragraph ( L"Fitting lays classes over live memory. Press New, set an address, then retype the rows with the chips above or keys: Q hex, D int, F float, E double, P pointer, T text, V vector, M matrix, C class, L vtable, A array, R guess.", render::font::SMALL, math::vec2 ( tree.x + 14.0f, tree.y + 9.0f ), tree.w - 28.0f, ink ( tone::INK_FAINT ) );

	for ( int32_t k = 0; k < static_cast < int32_t > ( visible ) + 2; k++ ) {

		int32_t index = first + k;

		if ( index >= rows )
			break;

		const fit_row& at = fit_rows [ static_cast < size_t > ( index ) ];
		const fitting::node& item = fit.classes [ static_cast < size_t > ( at.owner ) ].nodes [ static_cast < size_t > ( at.node ) ];
		float y = tree.y + static_cast < float > ( k ) * row_h - shift;
		float cy = y + row_h * 0.5f;
		float indent = x_tree + static_cast < float > ( at.depth ) * 16.0f;
		bool selected = index == memory_cursor || ( at.entry < 0 && at.owner == sel_owner && at.node >= sel_first && at.node <= sel_last && fit_rows [ static_cast < size_t > ( memory_cursor ) ].depth == at.depth );

		if ( selected )
			c.fill ( math::rect ( tree.x, y, tree.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		base::writer rel;
		base::writer where;

		if ( at.entry >= 0 )
			rel.add ( L"[" ).number ( at.entry ).add ( L"]" );
		else
			rel.add ( L"+" ).hex ( static_cast < uint64_t > ( at.offset ), 4 );

		where.hex ( at.address, width == 8 ? 12 : 8 );
		c.text ( rel.text ( ), render::font::MONO, math::vec2 ( x_off, cy ), ink ( tone::INK_FAINT ) );
		c.text ( where.text ( ), render::font::MONO, math::vec2 ( x_addr, cy ), ink ( tone::ADDRESS ) );

		bool expandable = at.entry < 0 && ( item.type == fitting::kind::INSTANCE || item.type == fitting::kind::POINTER || item.type == fitting::kind::VTABLE || item.type == fitting::kind::ARRAY );

		if ( expandable )
			c.icon ( item.open ? icons::CHEVRON_DOWN : icons::CHEVRON_RIGHT, math::vec2 ( indent + 6.0f, cy ), 8.0f, ink ( tone::INK_SOFT ) );

		fitting::node shown = item;
		base::writer type;
		base::writer name;

		if ( at.entry >= 0 ) {

			if ( item.type == fitting::kind::VTABLE )
				shown.type = fitting::kind::FUNCTION;
			else {

				shown.type = item.element;
				shown.target = item.target;

			}

			name.add ( L"[" ).number ( at.entry ).add ( L"]" );

		} else
			fitting::field_name ( item, at.offset, name );

		if ( shown.type == fitting::kind::POINTER || shown.type == fitting::kind::INSTANCE ) {

			if ( shown.target >= 0 && shown.target < fit.classes.count ( ) )
				type.add ( fit.classes [ static_cast < size_t > ( shown.target ) ].name.get ( ) );
			else
				type.add ( shown.type == fitting::kind::POINTER ? L"void" : L"?" );

			if ( shown.type == fitting::kind::POINTER )
				type.add ( L"*" );

		} else if ( shown.type == fitting::kind::ARRAY ) {

			type.add ( fitting::kind_names [ static_cast < int32_t > ( item.element ) ] ).add ( L"[" ).number ( item.length ).add ( L"]" );

		} else if ( shown.type == fitting::kind::TEXT || shown.type == fitting::kind::WTEXT )
			type.add ( fitting::kind_names [ static_cast < int32_t > ( shown.type ) ] ).add ( L"[" ).number ( shown.length ).add ( L"]" );
		else
			type.add ( fitting::kind_names [ static_cast < int32_t > ( shown.type ) ] );

		bool hex = fitting::is_hex ( shown.type );

		c.text ( type.text ( ), render::font::MONO, math::vec2 ( indent + 16.0f, cy ), hex ? ink ( tone::INK_FAINT ) : ( fitting::is_pointer ( shown.type ) || shown.type == fitting::kind::INSTANCE ? ink ( tone::GLOBAL ) : ink ( tone::KEYWORD ) ), render::align::LEFT, type_w - 6.0f );

		float name_x = indent + 16.0f + type_w;
		float value_x = name_x + name_w;

		if ( fit_edit_row == index && fit_edit_column == 0 ) {

			if ( text_field ( make_id ( "fit_edit" ), fit_edit, math::rect ( name_x - 6.0f, y, name_w, row_h ), L"Name", 0, render::font::MONO ) )
				fit_finish_edit ( );

		} else
			c.text ( name.text ( ), render::font::MONO, math::vec2 ( name_x, cy ), hex && item.name.empty ( ) ? ink ( tone::INK_FAINT ) : ink ( tone::NAME ), render::align::LEFT, name_w - 6.0f );

		int32_t size = base::min ( shown.type == fitting::kind::INSTANCE || shown.type == fitting::kind::ARRAY ? 0 : at.size, 64 );
		uint8_t bytes [ 64 ] = { };
		bool known = size > 0 && fit_read ( at.address, bytes, size );
		base::writer value;
		base::writer note;

		if ( shown.type == fitting::kind::INSTANCE || shown.type == fitting::kind::ARRAY ) {

			value.add ( L"size 0x" ).hex ( static_cast < uint64_t > ( at.size ) );

		} else if ( !known )
			value.add ( L"??" );
		else {

			fitting::format_value ( shown, bytes, size, width, value );

			if ( hex ) {

				note.add ( L"\"" );

				for ( int32_t i = 0; i < size; i++ )
					note.add ( bytes [ i ] >= 32 && bytes [ i ] < 127 ? static_cast < wchar_t > ( bytes [ i ] ) : L'.' );

				note.add ( L"\"" );

				if ( size >= 4 ) {

					uint32_t low = 0;
					float real = 0.0f;

					__builtin_memcpy ( &low, bytes, 4 );
					__builtin_memcpy ( &real, bytes, 4 );
					note.add ( L"  " ).number ( static_cast < int32_t > ( low ) );

					if ( fitting::plausible_float ( low ) )
						note.add ( L"  " ).fixed ( real, 3 ).add ( L"f" );

				}

			}

			if ( fitting::is_pointer ( shown.type ) ) {

				uint64_t pointed = 0;

				__builtin_memcpy ( &pointed, bytes, static_cast < size_t > ( width ) );
				describe_pointer ( pointed, note );

			}

		}

		double since = known ? fit_changed ( at.address, bytes, size ) : 100.0;
		render::color normal = hex ? ink ( tone::BYTES ) : ( shown.type == fitting::kind::TEXT || shown.type == fitting::kind::WTEXT ? ink ( tone::STRING ) : ink ( tone::NUMBER ) );
		render::color tint = since < fit_fade ? render::mix ( ink ( tone::WARNING ), normal, static_cast < float > ( since / fit_fade ) ) : normal;

		if ( since < fit_fade )
			pending = base::max ( pending, 2 );

		if ( fit_edit_row == index && fit_edit_column == 1 ) {

			if ( text_field ( make_id ( "fit_edit" ), fit_edit, math::rect ( value_x - 6.0f, y, adv * 34.0f, row_h ), L"New value", 0, render::font::MONO ) )
				fit_finish_edit ( );

		} else
			c.text ( value.text ( ), render::font::MONO, math::vec2 ( value_x, cy ), tint, render::align::LEFT, adv * 34.0f );

		float note_x = value_x + adv * 35.0f;

		if ( fit_edit_row == index && fit_edit_column == 2 ) {

			if ( text_field ( make_id ( "fit_edit" ), fit_edit, math::rect ( note_x - 6.0f, y, tree.right ( ) - note_x - 10.0f, row_h ), L"Comment", 0, render::font::UI ) )
				fit_finish_edit ( );

		} else {

			if ( note.size ( ) )
				c.text ( note.text ( ), render::font::MONO, math::vec2 ( note_x, cy ), note.text ( ) [ 0 ] == L'"' || note.text ( ) [ 0 ] == L'L' ? ink ( tone::STRING ) : ink ( tone::FUNCTION ), render::align::LEFT, tree.right ( ) - note_x - 16.0f - ( item.comment.empty ( ) || at.entry >= 0 ? 0.0f : 200.0f ) );

			if ( !item.comment.empty ( ) && at.entry < 0 )
				c.text ( item.comment.get ( ), render::font::UI, math::vec2 ( tree.right ( ) - 14.0f, cy ), ink ( tone::COMMENT ), render::align::RIGHT, 190.0f );

		}

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "memory_bar" ), tree, memory_scroll, static_cast < float > ( rows ) + 1.0f, visible );

}