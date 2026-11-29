#include "loader/dos/com/com.h"
#include "loader/dos/segments/segments.h"

bool loader::com_parse ( binary& file ) {

	if ( !file.size || file.size > com_limit || !real_extension ( file, L".com" ) )
		return false;

	uint64_t start = static_cast < uint64_t > ( com_load_segment ) * 16;

	real_start ( file, format::COM, 16 );
	real_paragraph ( file, com_load_segment );
	real_section ( file, L"psp", -1, start, 0x100, 0, 0, kind::EMPTY );
	real_section ( file, L"seg", 0, start + 0x100, file.size, 0, file.size, kind::CODE );
	if ( file.size < com_limit )
		real_section ( file, L"stack", -1, start + 0x100 + file.size, 0x10000 - 0x100 - file.size, 0, 0, kind::EMPTY );

	file.base = start;
	file.entry = start + 0x100;

	symbol& entry = file.functions.emplace ( );

	entry.name.set ( L"start" );
	entry.address = file.entry;
	entry.type = symbol_kind::ENTRY;

	base::writer line;

	line.add ( L"DOS COM program of " ).grouped ( file.size ).add ( L" bytes loaded at " ).hex ( com_load_segment, 4 ).add ( L":0100 with CS = DS = ES = SS and the program segment prefix at " ).hex ( com_load_segment, 4 ).add ( L":0000." );
	real_note ( file, line );

	return true;

}
