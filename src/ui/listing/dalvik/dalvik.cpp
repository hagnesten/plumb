#include "ui/listing/dalvik/dalvik.h"
#include "ui/listing/bytecode/bytecode.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

ui::dalvik_head_cache ui::dalvik_heads;

bool ui::dalvik_listing ( const app& owner ) {

	return owner.db && owner.db->cpu == analysis::isa::DALVIK && owner.file.dex && owner.db->code_state;

}

int32_t ui::bytecode_head_rows ( const app& owner, int32_t function ) {

	if ( !dalvik_listing ( owner ) || function < 0 || function >= owner.db->functions.count ( ) )
		return 0;

	base::list < loader::dex_line > lines;

	return loader::dex_head_lines ( *owner.file.dex, owner.db->functions [ static_cast < size_t > ( function ) ].start, lines );

}

void ui::bytecode_splits ( const app& owner, uint64_t from, uint64_t to, base::list < uint64_t >& splits ) {

	if ( !dalvik_listing ( owner ) )
		return;

	base::list < uint64_t > found;

	analysis::bytecode_event_addresses ( *owner.db, from, to, found );

	if ( found.empty ( ) )
		return;

	for ( uint64_t address : found ) {

		if ( owner.db->is_start ( address ) )
			splits.push ( address );

	}

	base::sort ( splits.data ( ), splits.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	int32_t kept = 0;

	for ( int32_t i = 0; i < splits.count ( ); i++ ) {

		if ( !kept || splits [ static_cast < size_t > ( kept - 1 ) ] != splits [ static_cast < size_t > ( i ) ] )
			splits [ static_cast < size_t > ( kept++ ) ] = splits [ static_cast < size_t > ( i ) ];

	}

	splits.resize ( static_cast < size_t > ( kept ) );

}

int32_t ui::bytecode_directive_rows ( const app& owner, uint64_t address ) {

	if ( !dalvik_listing ( owner ) || !owner.db->is_start ( address ) )
		return 0;

	const analysis::bytecode_event* first = nullptr;

	return analysis::bytecode_events_at ( *owner.db, address, first );

}

const loader::dex_part* ui::dalvik_part ( const app& owner, uint64_t address ) {

	if ( !owner.file.dex )
		return nullptr;

	int32_t part = loader::dex_part_at ( *owner.file.dex, address );

	return part >= 0 ? &owner.file.dex->parts [ static_cast < size_t > ( part ) ] : nullptr;

}

void ui::dalvik_event_line ( const loader::dex_part& part, const analysis::bytecode_event& item, base::writer& text, base::writer& note ) {

	loader::dex_debug_event event;

	event.reg = item.reg;
	event.value = item.value;
	event.type = item.type;
	event.signature = item.signature;
	event.kind = static_cast < loader::dex_event_kind > ( item.kind );
	loader::dex_event_text ( part, event, text, note );

}

void ui::dalvik_compose ( const wchar_t* text, const wchar_t* note, uint8_t depth, uint64_t target, const row_columns& cols, row_line& out ) {

	wchar_t piece [ 400 ];
	int32_t length = 0;
	int32_t head = 0;
	tone color = tone::INK;
	bool quoted = false;
	bool first = true;

	if ( text [ 0 ] == L'.' ) {

		while ( text [ head ] && text [ head ] != L' ' )
			head++;

		if ( base::starts_with ( text, head + 1, L".end " ) || base::starts_with ( text, head + 1, L".restart " ) ) {

			head++;

			while ( text [ head ] && text [ head ] != L' ' )
				head++;

		}

	}

	out.pad ( cols.code + depth * 4 );

	auto flush = [ & ] ( ) {

		if ( !length )
			return;

		piece [ length ] = 0;
		out.put ( piece, color, first ? target : 0 );
		length = 0;

	};

	for ( int32_t i = 0; text [ i ]; i++ ) {

		wchar_t c = text [ i ];
		tone wanted = color;

		if ( quoted ) {

			if ( length < 398 )
				piece [ length++ ] = c;

			if ( c == L'\\' && text [ i + 1 ] && length < 398 ) {

				piece [ length++ ] = text [ ++i ];

				continue;

			}

			if ( c == L'"' ) {

				quoted = false;
				flush ( );
				color = tone::INK;

			}

			continue;

		}

		if ( c == L'"' ) {

			flush ( );
			color = tone::STRING;
			quoted = true;
			piece [ length++ ] = c;

			continue;

		}

		bool start = i == 0 || text [ i - 1 ] == L' ' || text [ i - 1 ] == L'{' || text [ i - 1 ] == L',';

		if ( i < head )
			wanted = tone::KEYWORD;
		else if ( i == head && head ) {

			flush ( );
			first = false;
			wanted = tone::INK;

		} else if ( start && ( c == L'v' || c == L'p' ) && text [ i + 1 ] >= L'0' && text [ i + 1 ] <= L'9' )
			wanted = tone::REGISTER;
		else if ( color == tone::REGISTER && !( c >= L'0' && c <= L'9' ) )
			wanted = tone::INK;

		if ( wanted != color ) {

			flush ( );
			color = wanted;

		}

		if ( length < 398 )
			piece [ length++ ] = c;

	}

	flush ( );

	if ( note && note [ 0 ] )
		out.put_at ( base::max ( cols.note, out.length + 2 ), note, tone::COMMENT );

}

bool ui::dalvik_remark ( const app& owner, uint64_t address, int32_t kind, uint32_t sub, const row_columns& cols, row_line& out ) {

	if ( !dalvik_listing ( owner ) )
		return false;

	const loader::dex_part* part = dalvik_part ( owner, address );

	if ( !part )
		return false;

	if ( kind == dalvik_directive_remark ) {

		const analysis::bytecode_event* first = nullptr;
		int32_t count = analysis::bytecode_events_at ( *owner.db, address, first );

		if ( static_cast < int32_t > ( sub ) >= count )
			return false;

		base::writer text;
		base::writer note;

		dalvik_event_line ( *part, first [ sub ], text, note );
		dalvik_compose ( text.text ( ), note.text ( ), 0, 0, cols, out );

		return true;

	}

	if ( kind != dalvik_head_remark )
		return false;

	if ( !dalvik_heads.filled || dalvik_heads.db != owner.db || dalvik_heads.function != address ) {

		dalvik_heads.db = owner.db;
		dalvik_heads.function = address;
		dalvik_heads.filled = true;
		loader::dex_head_lines ( *owner.file.dex, address, dalvik_heads.lines );

	}

	if ( sub >= dalvik_heads.lines.size ( ) )
		return false;

	const loader::dex_line& line = dalvik_heads.lines [ sub ];

	dalvik_compose ( line.text.get ( ), line.note.get ( ), line.depth, line.target, cols, out );

	return true;

}

void ui::dalvik_summary ( const app& owner, uint64_t function, base::writer& out ) {

	if ( !dalvik_listing ( owner ) )
		return;

	base::writer flags;

	loader::dex_method_access ( *owner.file.dex, function, flags );

	if ( flags.size ( ) )
		out.add ( L", " ).add ( flags.text ( ) );

}

void ui::dalvik_register_names ( const app& owner, uint64_t address, const analysis::machine_ins& ins, base::writer& out ) {

	if ( !dalvik_listing ( owner ) || ins.cpu != analysis::isa::DALVIK )
		return;

	const dalvik::instruction& d = ins.body.as_dalvik;
	const loader::dex_part* part = dalvik_part ( owner, address );
	uint32_t regs [ 16 ];
	int32_t count = 0;

	if ( !part || d.part != dalvik::piece::NONE || d.shape == dalvik::format::PAYLOAD )
		return;

	auto add = [ & ] ( uint32_t reg ) {

		for ( int32_t k = 0; k < count; k++ ) {

			if ( regs [ k ] == reg )
				return;

		}

		if ( count < 16 )
			regs [ count++ ] = reg;

	};

	for ( int32_t i = 0; i < d.count; i++ ) {

		const dalvik::operand& item = d.operands [ i ];

		if ( item.type == dalvik::kind::REG )
			add ( item.reg );
		else if ( item.type == dalvik::kind::LIST ) {

			for ( uint32_t k = 0; k < item.count && k < 5; k++ )
				add ( item.regs [ k ] );

		} else if ( item.type == dalvik::kind::RANGE ) {

			for ( uint32_t k = 0; k < item.count && k < 16; k++ )
				add ( static_cast < uint32_t > ( item.reg ) + k );

		}

	}

	bool any = false;

	for ( int32_t k = 0; k < count; k++ ) {

		const analysis::bytecode_local* local = analysis::bytecode_local_at ( *owner.db, regs [ k ], address );

		if ( !local )
			continue;

		out.add ( any ? L", v" : L"v" ).number ( regs [ k ] ).add ( L" " );

		if ( local->kind == static_cast < uint8_t > ( loader::dex_local_kind::SELF ) )
			out.add ( L"this" );
		else if ( local->name != 0xFFFFFFFFu )
			loader::dex_string ( *part, local->name, out, false );
		else
			out.add ( L"?" );

		any = true;

	}

}

bool ui::dalvik_core_note ( const app& owner, uint64_t address, const analysis::machine_ins& ins, base::writer& out, tone& color, uint64_t& target ) {

	const analysis::database* db = owner.db;
	const dalvik::instruction& d = ins.body.as_dalvik;
	const analysis::bytecode_try* scope = analysis::bytecode_try_at ( *db, address );

	if ( scope && db->code_state ) {

		out.add ( L"; try to " );
		bytecode_label ( owner, scope->end, out );

		for ( uint32_t k = 0; k < scope->count && k < 3; k++ ) {

			const analysis::bytecode_catch& item = db->code_state->catches [ scope->first + k ];
			const loader::dex_part* part = static_cast < const loader::dex_part* > ( d.names );

			out.add ( k ? L", " : L": " );

			if ( item.type == 0xFFFFFFFFu )
				out.add ( L"catch-all " );
			else if ( part ) {

				out.add ( L"catch " );
				loader::dex_type ( *part, item.type, out );
				out.add ( L" " );

			}

			bytecode_label ( owner, item.handler, out );

		}

		if ( scope->count > 3 )
			out.add ( L", \x2026" );

		return true;

	}

	if ( d.opcode == 0x2B || d.opcode == 0x2C ) {

		base::list < uint64_t > cases;

		if ( analysis::bytecode_targets ( *db, address, cases ) ) {

			out.add ( L"; switch, " ).number ( cases.count ( ) ).add ( cases.count ( ) == 1 ? L" case" : L" cases" );

			return true;

		}

		return false;

	}

	if ( d.opcode == 0x26 && db->file ) {

		const analysis::bytecode_payload* payload = analysis::bytecode_payload_at ( *db, d.payload ( ) );

		if ( payload ) {

			const uint8_t* bytes = db->file->data + payload->address;
			uint32_t width = static_cast < uint32_t > ( bytes [ 2 ] | ( bytes [ 3 ] << 8 ) );
			uint32_t count = static_cast < uint32_t > ( bytes [ 4 ] ) | ( static_cast < uint32_t > ( bytes [ 5 ] ) << 8 ) | ( static_cast < uint32_t > ( bytes [ 6 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 7 ] ) << 24 );

			out.add ( L"; " ).number ( count ).add ( count == 1 ? L" element of " : L" elements of " ).number ( width ).add ( width == 1 ? L" byte" : L" bytes" );

			return true;

		}

		return false;

	}

	const analysis::bytecode_method* shape = analysis::bytecode_method_at ( *db, address );

	if ( shape ) {

		out.add ( L"; ins " ).number ( shape->ins ).add ( L", outs " ).number ( shape->outs );

		if ( shape->tries )
			out.add ( L", " ).number ( shape->tries ).add ( shape->tries == 1 ? L" try" : L" tries" );

		color = tone::INK_FAINT;

		return true;

	}

	return false;

}

bool ui::dalvik_note ( const app& owner, uint64_t address, const analysis::machine_ins& ins, base::writer& out, tone& color, uint64_t& target ) {

	base::writer names;

	dalvik_register_names ( owner, address, ins, names );

	bool noted = dalvik_core_note ( owner, address, ins, out, color, target );

	if ( !names.size ( ) )
		return noted;

	if ( !noted ) {

		out.add ( L"; " ).add ( names.text ( ) );
		color = tone::COMMENT;

		return true;

	}

	out.add ( L"  \x00B7  " ).add ( names.text ( ) );

	return true;

}
