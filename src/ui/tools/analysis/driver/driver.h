#pragma once

#include "ui/core/app/app.h"
#include "analysis/drivers/report/report.h"

namespace ui {

	const wchar_t* dispatch_label ( const analysis::driver_report& report, uint64_t function, int32_t& majors );
	void learn_sorted ( base::list < user_name >& list, uint64_t address, const wchar_t* text );

}