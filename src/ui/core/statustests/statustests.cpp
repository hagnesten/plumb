#ifdef PLUMB_HARNESS

#include "ui/core/statustests/statustests.h"
#include "ui/core/status/status.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t ui::status_self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"status fail " ).add ( what ).add ( L"\n" );

	};

	status_line line;

	verify ( line.empty ( ) && line.alpha ( 0.0 ) == 0.0f && line.remaining ( 0.0 ) < 0.0, L"a blank status shows nothing" );

	line.set ( L"Opened target" );

	double start = line.at;

	verify ( !line.empty ( ) && base::same_text ( line.get ( ), L"Opened target" ), L"a fresh status shows" );
	verify ( line.alpha ( start + 1.0 ) == 1.0f, L"full strength while new" );
	verify ( line.alpha ( start + status_life - status_fade * 0.5 ) > 0.0f && line.alpha ( start + status_life - status_fade * 0.5 ) < 1.0f, L"fades near the end" );
	verify ( line.alpha ( start + status_life + 0.1 ) == 0.0f && line.remaining ( start + status_life + 0.1 ) < 0.0, L"gone once its time is up" );
	verify ( line.remaining ( start + 1.0 ) > status_life - status_fade - 1.0 && line.remaining ( start + 1.0 ) < status_life, L"wakes the window for the fade" );

	line.set ( L"" );
	verify ( line.empty ( ), L"clearing hides it at once" );

	base::writer out;

	out.add ( notes.text ( ) ).add ( L"status: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );
	base::copy_text ( out.text ( ), report, room );

	return failed;

}

#endif
