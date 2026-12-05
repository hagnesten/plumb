#include "ui/tools/analysis/driver/driver.h"
#include "analysis/drivers/names/names.h"

const wchar_t* ui::dispatch_label ( const analysis::driver_report& report, uint64_t function, int32_t& majors ) {

	const wchar_t* first = nullptr;

	majors = 0;

	for ( const analysis::dispatch_entry& item : report.dispatch ) {

		if ( item.function != function )
			continue;

		if ( !first )
			first = analysis::irp_dispatch_name ( item.major );

		majors++;

	}

	return majors > 3 ? L"DispatchDefault" : first;

}

void ui::learn_sorted ( base::list < user_name >& list, uint64_t address, const wchar_t* text ) {

	int32_t at = 0;

	while ( at < list.count ( ) && list [ static_cast < size_t > ( at ) ].address < address )
		at++;

	if ( at < list.count ( ) && list [ static_cast < size_t > ( at ) ].address == address ) {

		list [ static_cast < size_t > ( at ) ].text.set ( text );

		return;

	}

	list.push ( user_name ( ) );

	for ( int32_t k = list.count ( ) - 1; k > at; k-- )
		list [ static_cast < size_t > ( k ) ] = base::move ( list [ static_cast < size_t > ( k - 1 ) ] );

	user_name& item = list [ static_cast < size_t > ( at ) ];

	item.address = address;
	item.text.set ( text );

}

void ui::app::apply_driver ( ) {

	driver_info = analysis::driver_report ( );

	if ( !db || !analysis::find_driver ( *db, driver_info ) )
		return;

	auto name_once = [ & ] ( uint64_t address, const wchar_t* text ) {

		if ( address && text && !user_text ( renamed, address ) )
			learn_sorted ( learned, address, text );

	};

	name_once ( driver_info.entry, driver_info.driver_entry ? L"GsDriverEntry" : L"DriverEntry" );
	name_once ( driver_info.driver_entry, L"DriverEntry" );
	name_once ( driver_info.unload, L"DriverUnload" );
	name_once ( driver_info.start_io, L"DriverStartIo" );

	for ( const analysis::dispatch_entry& item : driver_info.dispatch ) {

		int32_t majors = 0;
		const wchar_t* label = dispatch_label ( driver_info, item.function, majors );

		name_once ( item.function, label );

	}

	for ( const analysis::ioctl_entry& item : driver_info.ioctls ) {

		base::writer note;

		analysis::describe_ioctl ( item.code, note );

		if ( !user_text ( comments, item.site ) )
			set_user_text ( comments, item.site, note.text ( ) );

		if ( item.handler && db->function_starting ( item.handler ) < 0 ) {

			base::writer label;

			label.add ( L"ioctl_" ).hex ( item.code );
			name_once ( item.handler, label.text ( ) );

		}

	}

	log ( log_kind::INFO, base::writer ( ).add ( L"Windows driver: " ).number ( driver_info.dispatch.count ( ) ).add ( driver_info.dispatch.count ( ) == 1 ? L" dispatch routine, " : L" dispatch routines, " ).number ( driver_info.ioctls.count ( ) ).add ( driver_info.ioctls.count ( ) == 1 ? L" IOCTL code." : L" IOCTL codes." ).text ( ) );

}