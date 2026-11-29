#include "loader/crash/pdb/pdb.h"
#include "loader/symbols/symbols.h"
#include "loader/crash/splice/splice.h"

void loader::crash_save_debug ( const binary& file, crash_debug_state& out ) {

	out.path = file.debug_path;
	out.symbol_file = file.symbol_file;
	out.age = file.debug_age;
	out.base = file.base;
	out.known = file.debug_known;

	for ( int32_t g = 0; g < 16; g++ )
		out.guid [ g ] = file.debug_guid [ g ];

}

void loader::crash_restore_debug ( binary& file, const crash_debug_state& state ) {

	file.debug_path = state.path;
	file.symbol_file = state.symbol_file;
	file.debug_age = state.age;
	file.base = state.base;
	file.debug_known = state.known;

	for ( int32_t g = 0; g < 16; g++ )
		file.debug_guid [ g ] = state.guid [ g ];

}

int32_t loader::crash_module_pdbs ( binary& file, base::writer& report ) {

	if ( !file.crash )
		return 0;

	crash_debug_state saved;
	int32_t loaded = 0;
	int32_t missing = 0;

	crash_save_debug ( file, saved );

	for ( int32_t i = 1; i < file.crash->modules.count ( ); i++ ) {

		crash_module& item = file.crash->modules [ static_cast < size_t > ( i ) ];

		if ( item.unloaded || !item.codeview || item.pdb.empty ( ) || ( !item.present && !item.from_disk ) )
			continue;

		base::writer detail;

		file.debug_path = item.pdb;
		file.debug_age = item.age;
		file.base = item.base;
		file.debug_known = true;

		for ( int32_t g = 0; g < 16; g++ )
			file.debug_guid [ g ] = item.guid [ g ];

		if ( load_symbols ( file, detail ) ) {

			report.add ( loaded ? L"; " : L"" ).add ( item.name.get ( ) ).add ( L": " ).add ( detail.text ( ) );
			loaded++;

		} else
			missing++;

	}

	crash_restore_debug ( file, saved );
	crash_unique_functions ( file );

	if ( loaded && missing )
		report.add ( L". " ).number ( missing ).add ( missing == 1 ? L" other module has no PDB next to the dump or in the symbol caches." : L" other modules have no PDB next to the dump or in the symbol caches." );

	return loaded;

}
