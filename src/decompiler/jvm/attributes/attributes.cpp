#include "decompiler/jvm/attributes/attributes.h"
#include "loader/jvm/names/names.h"

uint64_t decompiler::jvm::pool_end ( const loader::jvm::model& source, int32_t owner ) {

	const loader::jvm::class_info& item = source.classes [ static_cast < size_t > ( owner ) ];
	uint64_t at = item.offset + 10;

	for ( uint32_t i = 1; i < item.pool_count; i++ ) {

		const loader::jvm::pool_entry* entry = source.entry ( owner, i );

		if ( !entry || !entry->tag )
			continue;

		at = entry->offset;

		switch ( entry->tag ) {

			case loader::jvm::POOL_UTF8:
				at += 3 + static_cast < uint64_t > ( entry->a );
				break;

			case loader::jvm::POOL_INTEGER:
			case loader::jvm::POOL_FLOAT:
			case loader::jvm::POOL_FIELD:
			case loader::jvm::POOL_METHOD:
			case loader::jvm::POOL_INTERFACE_METHOD:
			case loader::jvm::POOL_NAME_TYPE:
			case loader::jvm::POOL_DYNAMIC:
			case loader::jvm::POOL_INVOKE_DYNAMIC:
				at += 5;
				break;

			case loader::jvm::POOL_LONG:
			case loader::jvm::POOL_DOUBLE:
				at += 9;
				break;

			case loader::jvm::POOL_HANDLE:
				at += 4;
				break;

			default:
				at += 3;
				break;

		}

	}

	return at;

}

bool decompiler::jvm::skip_table ( const loader::jvm::model& source, uint64_t& at, uint64_t end ) {

	if ( at + 2 > end )
		return false;

	uint32_t count = source.u16 ( at );

	at += 2;

	for ( uint32_t i = 0; i < count; i++ ) {

		if ( at + 6 > end )
			return false;

		uint32_t length = source.u32 ( at + 2 );

		if ( length > end - at - 6 )
			return false;

		at += 6 + static_cast < uint64_t > ( length );

	}

	return true;

}

bool decompiler::jvm::read_layout ( const loader::jvm::model& source, int32_t owner, class_layout& out ) {

	out = class_layout ( );

	if ( owner < 0 || owner >= source.classes.count ( ) )
		return false;

	const loader::jvm::class_info& item = source.classes [ static_cast < size_t > ( owner ) ];
	uint64_t end = item.offset + item.size;
	uint64_t at = item.interfaces + static_cast < uint64_t > ( item.interface_count ) * 2;

	out.end = end;

	if ( at + 2 > end )
		return false;

	uint32_t fields = source.u16 ( at );

	at += 2;

	for ( uint32_t i = 0; i < fields; i++ ) {

		out.fields.push ( at );
		at += 6;

		if ( !skip_table ( source, at, end ) )
			return false;

	}

	if ( at + 2 > end )
		return false;

	uint32_t methods = source.u16 ( at );

	at += 2;

	for ( uint32_t i = 0; i < methods; i++ ) {

		out.methods.push ( at );
		at += 6;

		if ( !skip_table ( source, at, end ) )
			return false;

	}

	out.attributes = at;
	out.ok = true;

	return true;

}

bool decompiler::jvm::find_attribute ( const loader::jvm::model& source, int32_t owner, uint64_t at, uint64_t end, const char* name, uint64_t& body, uint32_t& length ) {

	body = 0;
	length = 0;

	if ( !at || at + 2 > end )
		return false;

	uint32_t count = source.u16 ( at );

	at += 2;

	for ( uint32_t i = 0; i < count; i++ ) {

		if ( at + 6 > end )
			return false;

		uint32_t index = source.u16 ( at );
		uint32_t size = source.u32 ( at + 2 );

		if ( size > end - at - 6 )
			return false;

		if ( source.same ( owner, index, name ) ) {

			body = at + 6;
			length = size;

			return true;

		}

		at += 6 + static_cast < uint64_t > ( size );

	}

	return false;

}

uint64_t decompiler::jvm::code_attributes ( const loader::jvm::model& source, int32_t method ) {

	const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( method ) ];

	if ( !item.body )
		return 0;

	return item.handlers + static_cast < uint64_t > ( item.handler_count ) * 8;

}

bool decompiler::jvm::read_bootstrap ( const loader::jvm::model& source, int32_t owner, const class_layout& layout, uint32_t index, bootstrap_info& out ) {

	out = bootstrap_info ( );

	uint64_t body = 0;
	uint32_t length = 0;

	if ( !layout.ok || !find_attribute ( source, owner, layout.attributes, layout.end, "BootstrapMethods", body, length ) || length < 2 )
		return false;

	uint64_t end = body + length;
	uint32_t count = source.u16 ( body );
	uint64_t at = body + 2;

	for ( uint32_t i = 0; i < count && at + 4 <= end; i++ ) {

		uint32_t method = source.u16 ( at );
		uint32_t args = source.u16 ( at + 2 );

		if ( i == index ) {

			out.method = static_cast < uint16_t > ( method );

			for ( uint32_t k = 0; k < args && at + 6 + k * 2ull <= end; k++ )
				out.args.push ( source.u16 ( at + 4 + k * 2ull ) );

			return true;

		}

		at += 4 + args * 2ull;

	}

	return false;

}

void decompiler::jvm::utf8_text ( const loader::jvm::model& source, int32_t owner, uint32_t index, base::writer& out ) {

	const uint8_t* at = nullptr;
	uint32_t length = 0;

	if ( source.utf8 ( owner, index, at, length ) )
		loader::jvm::put_modified ( out, at, length, false );

}

void decompiler::jvm::class_text ( const loader::jvm::model& source, int32_t owner, uint32_t index, base::writer& out ) {

	const uint8_t* at = nullptr;
	uint32_t length = 0;

	if ( source.class_name ( owner, index, at, length ) )
		loader::jvm::put_modified ( out, at, length, false );

}

int32_t decompiler::jvm::method_index ( const loader::jvm::model& source, int32_t owner, int32_t method ) {

	const loader::jvm::class_info& item = source.classes [ static_cast < size_t > ( owner ) ];

	return method - item.first_method;

}
