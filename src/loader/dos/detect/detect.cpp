#include "loader/dos/detect/detect.h"
#include "loader/dos/mz/mz.h"
#include "loader/dos/com/com.h"
#include "loader/dos/boot/boot.h"
#include "loader/dos/ne/ne.h"
#include "loader/dos/le/le.h"

bool loader::dos_parse ( binary& file ) {

	return ne_parse ( file ) || le_parse ( file ) || mz_parse ( file ) || boot_parse ( file ) || com_parse ( file );

}

bool loader::dos_format ( format type ) {

	return type == format::MZ || type == format::COM || type == format::BOOT || type == format::NE || type == format::LE || type == format::LX;

}
