#pragma once

#include "ui/core/app/app.h"

namespace ui {

	bool wire_token_match ( const wire::packet& item, wire::format kind, const wchar_t* token, int32_t length );

}