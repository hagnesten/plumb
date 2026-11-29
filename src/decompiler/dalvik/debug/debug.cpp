#include "decompiler/dalvik/debug/debug.h"
#include "decompiler/java/types/types.h"

void decompiler::dalvik::close_local ( java::method_state& state, base::list < open_local >& open, uint32_t reg, uint64_t address ) {

	if ( reg >= static_cast < uint32_t > ( open.count ( ) ) )
		return;

	open_local& item = open [ reg ];

	if ( !item.live )
		return;

	item.live = false;

	if ( item.name < 0 || address <= item.start )
		return;

	java::debug_local& made = state.debug.emplace ( );

	made.storage = static_cast < int32_t > ( reg );
	made.start = item.start;
	made.end = address;
	made.name = item.name;
	made.type = item.type;

}

void decompiler::dalvik::read_debug ( java::method_state& state, const dex_source& from ) {

	const loader::dex_method& method = from.image->methods [ static_cast < size_t > ( from.method ) ];
	const loader::dex_part& part = *from.part;
	uint64_t at = loader::dex_data ( part, method.debug );

	if ( !method.debug || !at || at >= part.size )
		return;

	loader::dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = at;
	r.uleb ( );

	uint32_t params = r.uleb ( );

	for ( uint32_t i = 0; i < params && !r.failed && i < 1024; i++ ) {

		uint32_t name = r.uleb ( );

		if ( name && i < static_cast < uint32_t > ( state.param_names.count ( ) ) )
			state.param_names [ i ] = string_of ( state, part, name - 1 );

	}

	base::list < open_local > open;
	uint64_t units = ( method.end - method.code ) / 2;
	uint64_t address = 0;

	open.resize ( static_cast < size_t > ( method.registers ) );

	auto absolute = [ & ] ( uint64_t unit ) {

		return method.code + unit * 2;

	};

	for ( int32_t guard = 0; guard < 1000000 && !r.failed; guard++ ) {

		if ( r.at >= r.size )
			break;

		uint8_t op = r.data [ r.at++ ];

		if ( op == 0x00 )
			break;

		switch ( op ) {

			case 0x01:
				address += r.uleb ( );
				break;

			case 0x02:
				r.sleb ( );
				break;

			case 0x03:
			case 0x04: {

				uint32_t reg = r.uleb ( );
				uint32_t name = r.uleb ( );
				uint32_t type = r.uleb ( );
				uint32_t signature = op == 0x04 ? r.uleb ( ) : 0;

				close_local ( state, open, reg, absolute ( address ) );

				if ( reg >= static_cast < uint32_t > ( open.count ( ) ) )
					break;

				open_local& item = open [ reg ];

				item.live = true;
				item.start = absolute ( address );
				item.name = name ? string_of ( state, part, name - 1 ) : -1;
				item.type = type ? type_of ( state, part, type - 1 ) : java::object_type ( state, L"java.lang.Object" );

				if ( signature ) {

					base::writer text;
					base::writer shown;

					loader::dex_string ( part, signature - 1, text, false );

					const wchar_t* cursor = text.text ( );

					java::signature_type ( state, cursor, text.text ( ) + text.size ( ), shown );
					item.type.generic = java::add_text ( state, shown.text ( ) );

				}

				break;

			}

			case 0x05:
				close_local ( state, open, r.uleb ( ), absolute ( address ) );
				break;

			case 0x06: {

				uint32_t reg = r.uleb ( );

				if ( reg < static_cast < uint32_t > ( open.count ( ) ) && open [ reg ].name >= 0 && !open [ reg ].live ) {

					open [ reg ].live = true;
					open [ reg ].start = absolute ( address );

				}

				break;

			}

			case 0x07:
			case 0x08:
				break;

			case 0x09:
				r.uleb ( );
				break;

			default:
				address += static_cast < uint64_t > ( op - 0x0A ) / 15;
				break;

		}

	}

	for ( int32_t reg = 0; reg < open.count ( ); reg++ )
		close_local ( state, open, static_cast < uint32_t > ( reg ), absolute ( units ) );

}
