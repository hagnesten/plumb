#include "analysis/jvm/jvm.h"
#include "loader/jvm/classfile/classfile.h"

int32_t analysis::jvm_owner ( const loader::binary& file, uint64_t address ) {

	if ( !file.java || address < file.base )
		return -1;

	const loader::jvm::model& source = *file.java;
	uint64_t offset = address - file.base;
	int32_t low = 0;
	int32_t high = source.classes.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const loader::jvm::class_info& item = source.classes [ static_cast < size_t > ( middle ) ];

		if ( offset < item.offset )
			high = middle - 1;
		else if ( offset >= item.offset + item.size )
			low = middle + 1;
		else
			return middle;

	}

	return -1;

}

uint64_t analysis::jvm_call_target ( const loader::binary& file, uint64_t address, uint32_t index ) {

	int32_t owner = jvm_owner ( file, address );

	if ( owner < 0 )
		return 0;

	int32_t method = file.java->resolve ( owner, index );

	if ( method < 0 || !file.java->methods [ static_cast < size_t > ( method ) ].body )
		return 0;

	return file.base + file.java->methods [ static_cast < size_t > ( method ) ].code;

}

void analysis::jvm_refs ( const loader::binary& file, const managed_ins& ins, base::list < managed_ref >& out ) {

	if ( ins.control == x86::flow::CALL && ins.direct ) {

		managed_ref& item = out.emplace ( );

		item.target = ins.target;
		item.type = ref::CALL;

		return;

	}

	if ( ins.java.kind != jvm::operand::POOL8 && ins.java.kind != jvm::operand::POOL16 )
		return;

	int32_t owner = jvm_owner ( file, ins.address );
	const loader::jvm::pool_entry* entry = owner >= 0 ? file.java->entry ( owner, ins.java.index ) : nullptr;

	if ( !entry || entry->tag != loader::jvm::POOL_STRING )
		return;

	const loader::jvm::pool_entry* text = file.java->entry ( owner, entry->a );

	if ( !text || text->tag != loader::jvm::POOL_UTF8 )
		return;

	managed_ref& item = out.emplace ( );

	item.target = file.base + text->offset + 3;
	item.type = ref::ADDRESS;

}

void analysis::jvm_roots ( const loader::binary& file, uint64_t code, base::list < uint64_t >& out ) {

	if ( !file.java || code < file.base )
		return;

	int32_t method = file.java->method_at ( code - file.base );

	if ( method < 0 )
		return;

	const loader::jvm::method_info& item = file.java->methods [ static_cast < size_t > ( method ) ];

	for ( uint32_t i = 0; i < item.handler_count; i++ ) {

		loader::jvm::handler part = file.java->handler_at ( method, i );

		out.push ( code + part.start );
		out.push ( code + part.target );

	}

}
