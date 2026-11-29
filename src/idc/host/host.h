#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "idc/values/values.h"

namespace idc {

	struct host {

		virtual void print ( const wchar_t* text, int32_t length ) = 0;

		virtual bool ready ( ) {

			return false;

		}

		virtual bool invoke ( const wchar_t* name, const value* args, int32_t count, value& result, base::writer& reason ) {

			reason.add ( L"No file is open." );

			return false;

		}

		virtual bool read_file ( const wchar_t* path, const wchar_t* from, base::list < wchar_t >& source, base::writer& resolved ) {

			return false;

		}

	};

}
