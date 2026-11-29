#include "loader/dexdebug/dexdebug.h"

uint32_t loader::dex_compact_debug ( const dex_part& part, uint32_t method ) {

	if ( !part.compact || method >= part.method_count || ( !part.debug_pos && !part.debug_table ) )
		return 0;

	uint64_t data = part.data_base + part.debug_pos;
	uint64_t table = data + part.debug_table;

	if ( table + ( method / 16 ) * 4ull + 4 > part.size )
		return 0;

	uint64_t at = data + dex_u32 ( part, table + ( method / 16 ) * 4ull );

	if ( at + 2 > part.size )
		return 0;

	const uint8_t* bytes = part.data + part.offset;
	uint32_t mask = ( static_cast < uint32_t > ( bytes [ at ] ) << 8 ) | bytes [ at + 1 ];
	uint32_t bit = method % 16;

	if ( !( mask & ( 1u << bit ) ) )
		return 0;

	uint32_t count = 0;

	for ( uint32_t k = 0; k <= bit; k++ )
		count += ( mask >> k ) & 1;

	dex_cursor r;

	r.data = bytes;
	r.size = part.size;
	r.at = at + 2;

	uint32_t offset = part.debug_base;

	for ( uint32_t k = 0; k < count && !r.failed; k++ )
		offset += r.uleb ( );

	return r.failed ? 0 : offset;

}

void loader::dex_method_parameters ( const dex_part& part, uint32_t method, base::list < uint32_t >& types ) {

	types.clear ( );

	if ( method >= part.method_count )
		return;

	uint32_t proto = dex_u16 ( part, part.method_ids + method * 8ull + 2 );

	if ( proto >= part.proto_count )
		return;

	uint64_t params = dex_data ( part, dex_u32 ( part, part.proto_ids + proto * 12ull + 8 ) );

	if ( !params || params + 4 > part.size )
		return;

	uint32_t count = dex_u32 ( part, params );

	for ( uint32_t i = 0; i < count && i < 255; i++ )
		types.push ( dex_u16 ( part, params + 4 + i * 2ull ) );

}

void loader::dex_debug_end ( dex_debug& out, base::list < dex_live >& table, uint32_t reg, uint32_t address ) {

	if ( reg >= table.size ( ) )
		return;

	dex_live& slot = table [ reg ];

	if ( !slot.live )
		return;

	dex_local& made = out.locals.emplace ( );

	made.reg = reg;
	made.name = slot.name;
	made.type = slot.type;
	made.signature = slot.signature;
	made.start = slot.start;
	made.end = address;
	made.kind = slot.kind;
	slot.live = false;

}

bool loader::dex_debug_read ( const dex_part& part, uint32_t method, uint32_t debug, uint16_t registers, uint16_t ins, bool is_static, uint32_t units, dex_debug& out ) {

	out = dex_debug ( );

	uint64_t at = dex_data ( part, debug );

	if ( !at || at >= part.size )
		return false;

	dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = at;
	out.offset = at;
	out.units = units;
	out.line_start = r.uleb ( );

	uint32_t count = r.uleb ( );

	if ( r.failed || count > 255 )
		return false;

	for ( uint32_t i = 0; i < count && !r.failed; i++ )
		out.parameters.push ( r.uleb ( ) - 1 );

	base::list < dex_live > table;
	base::list < uint32_t > types;
	uint32_t arg = ins <= registers ? static_cast < uint32_t > ( registers - ins ) : 0;

	table.resize ( registers ? registers : 1 );
	dex_method_parameters ( part, method, types );

	if ( !is_static && arg < registers && method < part.method_count ) {

		dex_live& slot = table [ arg ];

		slot.type = dex_u16 ( part, part.method_ids + method * 8ull );
		slot.kind = dex_local_kind::SELF;
		slot.live = true;
		slot.known = true;
		arg++;

	}

	for ( uint32_t i = 0; i < count && i < types.size ( ); i++ ) {

		uint32_t name = out.parameters [ i ];
		base::writer descriptor;

		dex_type ( part, types [ i ], descriptor );
		out.parameter_registers.push ( arg );
		out.parameter_types.push ( types [ i ] );

		if ( arg < registers && name != 0xFFFFFFFFu ) {

			dex_live& slot = table [ arg ];

			slot.name = name;
			slot.type = types [ i ];
			slot.kind = dex_local_kind::PARAMETER;
			slot.live = true;
			slot.known = true;

		}

		arg += descriptor.text ( ) [ 0 ] == L'J' || descriptor.text ( ) [ 0 ] == L'D' ? 2 : 1;

	}

	uint32_t address = 0;
	uint32_t line = out.line_start;
	bool ended = false;

	while ( !r.failed && !ended ) {

		if ( r.at >= r.size ) {

			r.failed = true;

			break;

		}

		uint8_t op = r.data [ r.at++ ];

		switch ( op ) {

			case 0x00:
				ended = true;
				break;

			case 0x01:
				address += r.uleb ( );
				break;

			case 0x02:
				line = static_cast < uint32_t > ( static_cast < int32_t > ( line ) + r.sleb ( ) );
				break;

			case 0x03:
			case 0x04: {

				uint32_t reg = r.uleb ( );
				uint32_t name = r.uleb ( ) - 1;
				uint32_t type = r.uleb ( ) - 1;
				uint32_t signature = op == 0x04 ? r.uleb ( ) - 1 : 0xFFFFFFFFu;

				if ( r.failed || reg >= table.size ( ) )
					break;

				dex_debug_end ( out, table, reg, address );

				dex_live& slot = table [ reg ];

				slot.name = name;
				slot.type = type;
				slot.signature = signature;
				slot.start = address;
				slot.kind = dex_local_kind::LOCAL;
				slot.live = true;
				slot.known = true;
				dex_event_add ( out, dex_event_kind::START, address, reg, &slot, 0 );

				break;

			}

			case 0x05: {

				uint32_t reg = r.uleb ( );

				if ( r.failed || reg >= table.size ( ) )
					break;

				dex_event_add ( out, dex_event_kind::END, address, reg, &table [ reg ], 0 );
				dex_debug_end ( out, table, reg, address );

				break;

			}

			case 0x06: {

				uint32_t reg = r.uleb ( );

				if ( r.failed || reg >= table.size ( ) )
					break;

				dex_live& slot = table [ reg ];

				if ( slot.known && !slot.live ) {

					slot.start = address;
					slot.live = true;
					slot.kind = slot.kind == dex_local_kind::LOCAL ? dex_local_kind::RESTART : slot.kind;
					dex_event_add ( out, dex_event_kind::RESTART, address, reg, &slot, 0 );

				}

				break;

			}

			case 0x07:
				dex_event_add ( out, dex_event_kind::PROLOGUE, address, 0, nullptr, 0 );
				break;

			case 0x08:
				dex_event_add ( out, dex_event_kind::EPILOGUE, address, 0, nullptr, 0 );
				break;

			case 0x09: {

				uint32_t name = r.uleb ( ) - 1;

				if ( !r.failed )
					dex_event_add ( out, dex_event_kind::SOURCE, address, 0, nullptr, name );

				break;

			}

			default: {

				uint32_t adjusted = op - 0x0Au;
				dex_position& made = out.positions.emplace ( );

				address += adjusted / 15;
				line = static_cast < uint32_t > ( static_cast < int32_t > ( line ) - 4 + static_cast < int32_t > ( adjusted % 15 ) );
				made.address = address;
				made.line = line;
				dex_event_add ( out, dex_event_kind::LINE, address, 0, nullptr, line );

				break;

			}

		}

	}

	for ( uint32_t reg = 0; reg < table.size ( ); reg++ )
		dex_debug_end ( out, table, reg, base::max ( units, address ) );

	for ( int32_t i = 1; i < out.locals.count ( ); i++ ) {

		dex_local held = out.locals [ static_cast < size_t > ( i ) ];
		int32_t k = i;

		while ( k > 0 && ( out.locals [ static_cast < size_t > ( k - 1 ) ].start > held.start || ( out.locals [ static_cast < size_t > ( k - 1 ) ].start == held.start && out.locals [ static_cast < size_t > ( k - 1 ) ].reg > held.reg ) ) ) {

			out.locals [ static_cast < size_t > ( k ) ] = out.locals [ static_cast < size_t > ( k - 1 ) ];
			k--;

		}

		out.locals [ static_cast < size_t > ( k ) ] = held;

	}

	out.valid = ended && !r.failed;

	return out.valid;

}

bool loader::dex_debug_info ( const dex_image& image, const dex_method& method, dex_debug& out ) {

	out = dex_debug ( );

	if ( method.part >= image.parts.size ( ) || !method.debug )
		return false;

	return dex_debug_read ( image.parts [ method.part ], method.method, method.debug, method.registers, method.ins, ( method.access & 0x8 ) != 0, static_cast < uint32_t > ( ( method.end - method.code ) / 2 ), out );

}

const loader::dex_method* loader::dex_method_at ( const dex_image& image, uint64_t address ) {

	int32_t index = dex_method_index ( image, address );

	return index >= 0 ? &image.methods [ static_cast < size_t > ( index ) ] : nullptr;

}

int32_t loader::dex_debug_line ( const dex_debug& info, uint32_t address ) {

	int32_t found = -1;

	for ( const dex_position& item : info.positions ) {

		if ( item.address > address )
			break;

		found = static_cast < int32_t > ( item.line );

	}

	return found;

}

const loader::dex_local* loader::dex_debug_local ( const dex_debug& info, uint32_t reg, uint32_t address ) {

	const dex_local* found = nullptr;

	for ( const dex_local& item : info.locals ) {

		if ( item.reg == reg && item.start <= address && address < item.end )
			found = &item;

	}

	return found;

}

void loader::dex_event_add ( dex_debug& out, dex_event_kind kind, uint32_t address, uint32_t reg, const dex_live* slot, uint32_t value ) {

	dex_debug_event& made = out.events.emplace ( );

	made.address = address;
	made.kind = kind;
	made.reg = reg;
	made.value = value;

	if ( slot ) {

		made.value = slot->kind == dex_local_kind::SELF ? 0xFFFFFFFEu : slot->name;
		made.type = slot->type;
		made.signature = slot->signature;

	}

}

void loader::dex_event_text ( const dex_part& part, const dex_debug_event& item, base::writer& text, base::writer& note ) {

	dex_local named;

	named.reg = item.reg;
	named.name = item.value;
	named.type = item.type;
	named.signature = item.signature;
	named.kind = item.value == 0xFFFFFFFEu ? dex_local_kind::SELF : dex_local_kind::LOCAL;

	switch ( item.kind ) {

		case dex_event_kind::LINE:
			text.add ( L".line " ).number ( item.value );
			break;

		case dex_event_kind::START:
			text.add ( L".local v" ).number ( item.reg ).add ( L", " );
			dex_local_text ( part, named, text );
			break;

		case dex_event_kind::END:
		case dex_event_kind::RESTART:

			text.add ( item.kind == dex_event_kind::END ? L".end local v" : L".restart local v" ).number ( item.reg );

			if ( item.type != 0xFFFFFFFFu || item.value != 0xFFFFFFFFu ) {

				note.add ( L"; " );
				dex_local_text ( part, named, note );

			}

			break;

		case dex_event_kind::PROLOGUE:
			text.add ( L".prologue" );
			break;

		case dex_event_kind::EPILOGUE:
			text.add ( L".epilogue" );
			break;

		case dex_event_kind::SOURCE:

			text.add ( L".source " );

			if ( item.value != 0xFFFFFFFFu )
				dex_string ( part, item.value, text, true );
			else
				text.add ( L"\"\"" );

			break;

	}

}

void loader::dex_local_text ( const dex_part& part, const dex_local& item, base::writer& out ) {

	if ( item.kind == dex_local_kind::SELF )
		out.add ( L"this" );
	else if ( item.name != 0xFFFFFFFFu )
		dex_string ( part, item.name, out, true );
	else
		out.add ( L"?" );

	out.add ( L":" );

	if ( item.type != 0xFFFFFFFFu )
		dex_type ( part, item.type, out );
	else
		out.add ( L"?" );

	if ( item.signature != 0xFFFFFFFFu ) {

		out.add ( L", " );
		dex_string ( part, item.signature, out, true );

	}

}
