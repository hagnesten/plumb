#include "ui/tools/analysis/syscalls/syscalls.h"

int32_t ui::app::apply_syscalls ( ) {

	if ( !db )
		return 0;

	base::list < analysis::syscall_site > sites;

	analysis::find_syscalls ( *db, sites );

	int32_t named = 0;

	for ( const analysis::syscall_site& site : sites ) {

		if ( user_text ( comments, site.address ) )
			continue;

		base::writer note;

		analysis::describe_syscall ( site, note );
		set_user_text ( comments, site.address, note.text ( ) );
		named++;

	}

	if ( named )
		log ( log_kind::INFO, base::writer ( ).add ( L"Named " ).number ( named ).add ( named == 1 ? L" system call for " : L" system calls for " ).add ( analysis::system_label ( analysis::binary_system ( file ) ) ).add ( L"." ).text ( ) );

	return named;

}