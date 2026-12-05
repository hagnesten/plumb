#include "loader/script/model/model.h"
#include "loader/firmware/images/images.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

int32_t loader::script_image::function_at ( uint64_t address ) const {

	int32_t low = 0;
	int32_t high = functions.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const script_function& item = functions [ static_cast < size_t > ( middle ) ];

		if ( address < item.address )
			high = middle - 1;
		else if ( address >= item.address + item.size )
			low = middle + 1;
		else
			return middle;

	}

	return -1;

}

void loader::script_release ( binary& file ) {

	delete file.script;
	file.script = nullptr;

}

void loader::script_layout ( binary& file, uint64_t header ) {

	script_image& image = *file.script;

	base::sort ( image.functions.data ( ), image.functions.count ( ), [ ] ( const script_function& a, const script_function& b ) { return a.address < b.address; } );

	file.sections.clear ( );
	file.functions.clear ( );
	file.labels.clear ( );
	file.base = 0;
	file.entry = 0;

	section& head = file.sections.emplace ( );

	base::copy_text ( L"header", head.name, 32 );
	head.size = header;
	head.raw = header;
	head.type = kind::HEADER;
	head.read = true;

	uint64_t cursor = header;

	for ( const script_function& item : image.functions ) {

		if ( item.address > cursor )
			image_section ( file, L"data", cursor, cursor, item.address - cursor, item.address - cursor, kind::CONSTANT );

		if ( item.address < cursor || !item.size )
			continue;

		image_section ( file, item.name.empty ( ) ? L"code" : item.name.get ( ), item.address, item.address, item.size, item.size, kind::CODE );
		cursor = item.address + item.size;

		symbol& made = file.functions.emplace ( );

		made.name = item.name;
		made.address = item.address;
		made.type = item.parent < 0 ? symbol_kind::ENTRY : symbol_kind::DEBUG;

	}

	if ( cursor < file.size )
		image_section ( file, L"data", cursor, cursor, file.size - cursor, file.size - cursor, kind::CONSTANT );

	for ( section& item : file.sections ) {

		if ( item.type != kind::CODE )
			item.write = false;

	}

}