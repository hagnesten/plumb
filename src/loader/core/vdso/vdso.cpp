#include "loader/core/vdso/vdso.h"

void loader::core_vdso_module ( binary& file, crash_image& image ) {

	int32_t place = image.vdso ? file.section_at ( image.vdso ) : -1;

	if ( place <= 0 )
		return;

	const section& item = file.sections [ static_cast < size_t > ( place ) ];
	uint64_t end = item.address + base::max ( item.size, item.raw );

	for ( const crash_module& existing : image.modules ) {

		if ( image.vdso >= existing.base && image.vdso < existing.base + existing.size )
			return;

	}

	crash_module& made = image.modules.emplace ( );

	made.name.set ( L"[vdso]" );
	made.path.set ( L"[vdso]" );
	made.base = image.vdso;
	made.size = end - image.vdso;
	made.mapped = true;
	made.present = true;

}

void loader::core_kernel_pages ( binary& file, const crash_image& image ) {

	int32_t vdso = image.vdso ? file.section_at ( image.vdso ) : -1;

	for ( int32_t i = 1; i < file.sections.count ( ); i++ ) {

		section& item = file.sections [ static_cast < size_t > ( i ) ];

		if ( file.wide ( ) && item.address == 0xFFFFFFFFFF600000ull )
			crash_section_name ( item, L"[vsyscall]" );

	}

	if ( vdso <= 0 )
		return;

	uint64_t next = file.sections [ static_cast < size_t > ( vdso ) ].address;

	for ( int32_t i = vdso - 1; i > 0; i-- ) {

		section& item = file.sections [ static_cast < size_t > ( i ) ];

		if ( item.execute || item.write || item.address + base::max ( item.size, item.raw ) != next )
			break;

		crash_section_name ( item, L"[vvar]" );
		next = item.address;

	}

}