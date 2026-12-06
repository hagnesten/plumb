#pragma once

#include "ui/core/app/app.h"

namespace ui {

	constexpr double tap_poll_seconds = 0.2;

	bool tap_row_before ( const debugger::tap_writer& a, const debugger::tap_writer& b );

}