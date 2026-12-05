#include "ui/listing/conventions/conventions.h"
#include "cpus/conventions/conventions.h"
#include "cpus/registry/registry.h"

int32_t ui::described_arguments ( const loader::binary& file, uint64_t start, uint64_t end, const char* const** names ) {

	const isa::description* cpu = cpus::described_for ( file );
	const isa::calling_convention* cc = cpus::convention_for ( file.arch );
	uint64_t offset = 0;

	if ( !cpu || !cc || !cc->count || end <= start || !file.offset_of ( start, offset ) || offset >= file.size )
		return 0;

	uint64_t size = end - start;

	if ( size > file.size - offset )
		size = file.size - offset;

	isa::argument_scan scan;

	isa::infer_arguments ( *cpu, *cc, file.data + offset, static_cast < size_t > ( size ), start, scan );

	if ( names )
		*names = cc->slot_names;

	int32_t count = isa::argument_count ( scan );

	return count < cc->slots ? count : cc->slots;

}

void ui::described_summary ( const loader::binary& file, const analysis::function_info& info, base::writer& out ) {

	const char* const* names = nullptr;
	int32_t count = described_arguments ( file, info.start, info.end, &names );

	if ( count <= 0 || !names )
		return;

	out.add ( count == 1 ? L", arg " : L", args " );

	for ( int32_t k = 0; k < count; k++ )
		out.add ( k ? L" " : L"" ).add ( names [ k ] );

}