#include "loader/dwarf/parse/parse.h"
#include "loader/dwarf/context/context.h"
#include "loader/dwarf/image/image.h"
#include "loader/dwarf/units/units.h"
#include "loader/dwarf/info/info.h"

bool loader::dwarf::parse ( const input* sections, int32_t count, bool big, int32_t address_size, result& out, const options& settings ) {

	out.clear ( );

	context* state = new context ( );

	state->big = big;
	state->address_size = static_cast < uint8_t > ( address_size == 4 ? 4 : ( address_size == 2 ? 2 : 8 ) );
	state->settings = settings;
	state->out = &out;

	load_sections ( *state, sections, count );

	if ( state->section ( part::INFO ).data && state->section ( part::ABBREV ).data ) {

		index_units ( *state );
		walk_units ( *state );

	}

	finish_result ( *state );

	bool found = out.found;

	delete state;

	return found;

}

bool loader::dwarf::parse ( const loader::binary& file, result& out, const options& settings ) {

	out.clear ( );

	if ( !file.data || !file.size )
		return false;

	image_sections* image = new image_sections ( );

	if ( !gather_image ( file, *image ) || image->items.empty ( ) ) {

		delete image;

		return false;

	}

	base::list < input > inputs;

	for ( const image_section& item : image->items ) {

		input& made = inputs.emplace ( );

		made.name = item.name.get ( );
		made.data = item.data;
		made.size = item.size;
		made.compressed = item.compressed;

	}

	options adjusted = settings;

	if ( !image->relocatable && image->lowest > 0 )
		adjusted.dead_zero = true;

	bool found = parse ( inputs.data ( ), inputs.count ( ), image->big, image->address_size, out, adjusted );

	delete image;

	return found;

}

bool loader::dwarf::has_dwarf ( const loader::binary& file ) {

	image_sections* image = new image_sections ( );
	bool found = false;

	if ( gather_image ( file, *image ) ) {

		for ( const image_section& item : image->items ) {

			bool zdebug = false;

			found = found || part_of ( item.name.get ( ), zdebug ) == static_cast < int32_t > ( part::INFO );

		}

	}

	delete image;

	return found;

}
