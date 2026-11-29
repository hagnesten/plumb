#include "decompiler/managed/members/members.h"
#include "decompiler/managed/types/types.h"
#include "loader/clr/references/references.h"

bool decompiler::managed::resolve_member ( method_state& state, uint32_t token, member_ref& out ) {

	const loader::clr::model& source = *state.source;
	uint32_t table = token >> 24;
	uint32_t row = token & 0xFFFFFF;
	const uint8_t* type_at = nullptr;
	const uint8_t* type_end = nullptr;

	out = member_ref ( );
	out.token = token;

	if ( table == 0x2B ) {

		uint32_t inner = source.decode_coded ( loader::clr::coded::METHOD_DEF_OR_REF, source.cell ( loader::clr::table::METHOD_SPEC, row, 0 ) );
		const uint8_t* spec = nullptr;
		uint32_t length = 0;

		if ( !inner || ( inner >> 24 ) == 0x2B || !resolve_member ( state, inner, out ) )
			return false;

		out.token = token;

		if ( !source.blob ( source.cell ( loader::clr::table::METHOD_SPEC, row, 1 ), spec, length ) || !length )
			return true;

		if ( out.context >= 0 ) {

			generic_args merged = state.contexts [ static_cast < size_t > ( out.context ) ];
			bool ok = true;
			const uint8_t* at = spec + 1;
			const uint8_t* end = spec + length;
			uint32_t count = *spec == 0x0A ? loader::clr::compressed ( at, end, ok ) : 0;

			merged.method_count = 0;

			for ( uint32_t i = 0; i < count && ok && i < 16; i++ ) {

				merged.method_args [ i ] = at;
				ok = skip_type ( at, end, 0 );
				merged.method_ends [ i ] = at;
				merged.method_count++;

			}

			state.contexts.push ( merged );
			out.context = state.contexts.count ( ) - 1;

		} else
			out.context = make_context ( state, nullptr, nullptr, spec, spec + length, -1 );

		return true;

	}

	if ( table == 0x06 ) {

		int32_t index = source.method_row ( row );

		if ( index < 0 )
			return false;

		const loader::clr::method_info& item = source.methods [ static_cast < size_t > ( index ) ];

		out.name = source.string ( item.name );
		out.method = index;
		out.signature = item.signature;
		out.flags = item.flags;
		out.owner = item.owner >= 0 ? 0x02000000u | static_cast < uint32_t > ( item.owner + 1 ) : 0;

		return true;

	}

	if ( table == 0x04 ) {

		if ( !row || row > static_cast < uint32_t > ( source.fields.count ( ) ) )
			return false;

		const loader::clr::field_info& item = source.fields [ row - 1 ];

		out.name = source.string ( item.name );
		out.field = static_cast < int32_t > ( row - 1 );
		out.signature = item.signature;
		out.flags = item.flags;
		out.is_field = true;
		out.owner = item.owner >= 0 ? 0x02000000u | static_cast < uint32_t > ( item.owner + 1 ) : 0;

		return true;

	}

	if ( table != 0x0A )
		return false;

	uint32_t parent = source.decode_coded ( loader::clr::coded::MEMBER_REF_PARENT, source.cell ( loader::clr::table::MEMBER_REF, row, 0 ) );
	const uint8_t* sig = nullptr;
	uint32_t length = 0;

	out.name = source.string ( source.cell ( loader::clr::table::MEMBER_REF, row, 1 ) );
	out.signature = source.cell ( loader::clr::table::MEMBER_REF, row, 2 );
	out.is_field = source.blob ( out.signature, sig, length ) && length && *sig == 0x06;

	if ( ( parent >> 24 ) == 0x06 ) {

		int32_t index = source.method_row ( parent & 0xFFFFFF );

		out.owner = index >= 0 && source.methods [ static_cast < size_t > ( index ) ].owner >= 0 ? 0x02000000u | static_cast < uint32_t > ( source.methods [ static_cast < size_t > ( index ) ].owner + 1 ) : 0;

	} else if ( ( parent >> 24 ) == 0x1B ) {

		uint32_t spec_length = 0;

		out.owner = parent;

		if ( source.blob ( source.cell ( loader::clr::table::TYPE_SPEC, parent & 0xFFFFFF, 0 ), type_at, spec_length ) && spec_length ) {

			type_end = type_at + spec_length;
			out.context = make_context ( state, type_at, type_end, nullptr, nullptr, -1 );

		}

	} else if ( ( parent >> 24 ) != 0x1A )
		out.owner = parent;

	if ( !out.is_field && out.method < 0 ) {

		int32_t local = loader::clr::local_method ( source, token );

		if ( local >= 0 ) {

			out.method = local;
			out.flags = source.methods [ static_cast < size_t > ( local ) ].flags;

		}

	}

	return true;

}

bool decompiler::managed::member_shape ( method_state& state, const member_ref& item, method_shape& out ) {

	return read_shape ( state, item.signature, item.context, out );

}

decompiler::managed::sig_type decompiler::managed::member_field_type ( method_state& state, const member_ref& item ) {

	sig_type made;

	field_type ( state, item.signature, item.context, made );

	return made;

}

bool decompiler::managed::same_owner ( const method_state& state, uint32_t owner ) {

	return state.owner >= 0 && owner == ( 0x02000000u | static_cast < uint32_t > ( state.owner + 1 ) );

}

int32_t decompiler::managed::owner_type ( const method_state& state, uint32_t owner ) {

	if ( ( owner >> 24 ) != 0x02 )
		return -1;

	int32_t index = static_cast < int32_t > ( owner & 0xFFFFFF ) - 1;

	return index >= 0 && index < state.source->types.count ( ) ? index : -1;

}

uint64_t decompiler::managed::member_address ( const method_state& state, const member_ref& item ) {

	if ( item.method >= 0 ) {

		const loader::clr::method_info& info = state.source->methods [ static_cast < size_t > ( item.method ) ];

		return info.body ? info.code : 0;

	}

	if ( item.field >= 0 )
		return state.source->field_address ( static_cast < uint32_t > ( item.field + 1 ) );

	return 0;

}
