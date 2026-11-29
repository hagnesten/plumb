#pragma once

#include "loader/binary/binary.h"

namespace loader::clr {

	bool attach ( binary& file );

	void add_strings ( binary& file );

	void release ( binary& file );

	bool method_bodies ( const binary& file );

}
