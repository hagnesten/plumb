#include "host/painting/painting.h"
#include "host/state/state.h"
#include "host/window/window.h"
#include "base/clock/clock.h"
#include <windows.h>
#include <objbase.h>
#include <shobjidl.h>

void host::render_main ( ) {

	if ( device_lost )
		return;

	program->frame ( base::seconds ( ) );
	device->present ( main_output, device->chrome );

	ui::request asked = program->take_request ( );

	switch ( asked ) {

		case ui::request::MINIMIZE:
			ShowWindow ( main_window, SW_MINIMIZE );
			break;

		case ui::request::MAXIMIZE:
			ShowWindow ( main_window, IsZoomed ( main_window ) ? SW_RESTORE : SW_MAXIMIZE );
			break;

		case ui::request::CLOSE:
			PostMessageW ( main_window, WM_CLOSE, 0, 0 );
			break;

		case ui::request::FULLSCREEN:
		case ui::request::WINDOWED:
			set_fullscreen ( asked == ui::request::FULLSCREEN );
			break;

		case ui::request::OPEN_PLUGIN_FILE: {

			IFileOpenDialog* dialog = nullptr;

			if ( SUCCEEDED ( CoCreateInstance ( CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS ( &dialog ) ) ) ) {

				wchar_t parts [ 1024 ] = { };
				COMDLG_FILTERSPEC kinds [ 8 ] = { };
				uint32_t kind_count = 0;
				const wchar_t* source = program->plugin_file_filter.get ( );
				int32_t used = 0;
				const wchar_t* pieces [ 16 ] = { };
				int32_t piece_count = 0;

				pieces [ piece_count++ ] = parts;

				for ( int32_t i = 0; source [ i ] && used < 1023; i++ ) {

					if ( source [ i ] == L'\x0001' ) {

						parts [ used++ ] = 0;

						if ( piece_count < 16 )
							pieces [ piece_count++ ] = parts + used;

					} else
						parts [ used++ ] = source [ i ];

				}

				for ( int32_t i = 0; i + 1 < piece_count && kind_count < 8; i += 2 )
					kinds [ kind_count++ ] = { pieces [ i ], pieces [ i + 1 ] };

				if ( !kind_count )
					kinds [ kind_count++ ] = { L"All files", L"*.*" };

				IShellItem* picked = nullptr;

				dialog->SetFileTypes ( kind_count, kinds );

				if ( SUCCEEDED ( dialog->Show ( main_window ) ) && SUCCEEDED ( dialog->GetResult ( &picked ) ) ) {

					wchar_t* path = nullptr;

					if ( SUCCEEDED ( picked->GetDisplayName ( SIGDN_FILESYSPATH, &path ) ) ) {

						program->plugin_file_picked ( path );
						CoTaskMemFree ( path );

					}

					picked->Release ( );

				}

				dialog->Release ( );

			}

			break;

		}

		case ui::request::OPEN:
		case ui::request::COMPARE:
		case ui::request::SCRIPT: {

			IFileOpenDialog* dialog = nullptr;

			if ( SUCCEEDED ( CoCreateInstance ( CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS ( &dialog ) ) ) ) {

				COMDLG_FILTERSPEC kinds [ 5 ] = { { L"Executables and libraries", L"*.exe;*.dll;*.sys;*.ocx;*.cpl;*.scr;*.efi" }, { L"Plumb projects", L"*.plumb" }, { L"IDA databases", L"*.i64;*.idb;*.i32" }, { L"Object and data files", L"*.obj;*.bin;*.dat;*.rom" }, { L"All files", L"*.*" } };
				COMDLG_FILTERSPEC scripts [ 2 ] = { { L"Plumb, Python and IDC scripts", L"*.psc;*.py;*.idc" }, { L"All files", L"*.*" } };
				IShellItem* picked = nullptr;

				if ( asked == ui::request::SCRIPT )
					dialog->SetFileTypes ( 2, scripts );
				else
					dialog->SetFileTypes ( 5, kinds );

				dialog->SetTitle ( asked == ui::request::COMPARE ? L"Compare with another build" : ( asked == ui::request::SCRIPT ? L"Run a Plumb script" : L"Open a binary" ) );

				if ( SUCCEEDED ( dialog->Show ( main_window ) ) && SUCCEEDED ( dialog->GetResult ( &picked ) ) ) {

					wchar_t* path = nullptr;

					if ( SUCCEEDED ( picked->GetDisplayName ( SIGDN_FILESYSPATH, &path ) ) ) {

						if ( asked == ui::request::COMPARE )
							program->compare_with ( path );
						else if ( asked == ui::request::SCRIPT )
							program->run_script_file ( path, nullptr );
						else
							program->open_file ( path );

						CoTaskMemFree ( path );

					}

					picked->Release ( );

				}

				dialog->Release ( );

			}

			break;

		}

		default:
			break;

	}

	apply_dark_frame ( );

}

void host::set_fullscreen ( bool wanted ) {

	if ( wanted == fullscreen )
		return;

	if ( wanted ) {

		RECT window = { };
		MONITORINFO monitor = { };

		monitor.cbSize = sizeof ( monitor );
		windowed_zoomed = IsZoomed ( main_window ) != FALSE;

		if ( windowed_zoomed )
			ShowWindow ( main_window, SW_RESTORE );

		GetWindowRect ( main_window, &window );
		windowed_rect [ 0 ] = window.left;
		windowed_rect [ 1 ] = window.top;
		windowed_rect [ 2 ] = window.right - window.left;
		windowed_rect [ 3 ] = window.bottom - window.top;

		if ( !GetMonitorInfoW ( MonitorFromWindow ( main_window, MONITOR_DEFAULTTONEAREST ), &monitor ) )
			return;

		fullscreen = true;
		SetWindowLongPtrW ( main_window, GWL_STYLE, WS_POPUP | WS_VISIBLE );
		SetWindowPos ( main_window, HWND_TOP, monitor.rcMonitor.left, monitor.rcMonitor.top, monitor.rcMonitor.right - monitor.rcMonitor.left, monitor.rcMonitor.bottom - monitor.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER );

	} else {

		fullscreen = false;
		SetWindowLongPtrW ( main_window, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE );
		SetWindowPos ( main_window, nullptr, windowed_rect [ 0 ], windowed_rect [ 1 ], windowed_rect [ 2 ], windowed_rect [ 3 ], SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_NOZORDER );

		if ( windowed_zoomed )
			ShowWindow ( main_window, SW_MAXIMIZE );

	}

	sync_size ( );

}

void host::recover_device ( ) {

	RECT client = { };
	render::gpu* fresh = new render::gpu ( );

	device_retry = base::seconds ( ) + 1.0;
	device->release ( main_output );
	GetClientRect ( main_window, &client );

	if ( !fresh->setup ( software_only ) || !fresh->attach ( main_output, main_window, client.right, client.bottom ) ) {

		fresh->release ( main_output );
		fresh->shutdown ( );
		delete fresh;

		return;

	}

	program->rebuild_gpu ( fresh );
	device->shutdown ( );
	delete device;
	device = fresh;
	device_lost = false;
	sync_size ( );
	render_main ( );

}