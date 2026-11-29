#include "ui/tools/raw/raw.h"
#include "base/strings/strings.h"

void ui::app::load_raw ( const wchar_t* text ) {

	if ( !file.loaded ( ) )
		return;

	loader::raw_options options;
	base::writer problem;

	if ( !loader::raw_options_parse ( text, options, problem ) ) {

		log ( log_kind::WARN, problem.text ( ) );

		return;

	}

	base::text target ( file.path.get ( ) );

	raw_request = options;
	raw_request_path = target;
	raw_requested = true;
	open_file ( target.get ( ) );

}

void ui::app::raw_prompt_text ( wchar_t* out, int32_t room ) const {

	if ( room > 0 )
		out [ 0 ] = 0;

	bool decoded = file.type == loader::format::INTEL_HEX || file.type == loader::format::SREC;

	if ( !file.loaded ( ) || ( file.arch == loader::machine::UNKNOWN && !decoded ) )
		return;

	loader::raw_options shown;
	base::writer text;
	bool guess = file.arch == loader::machine::UNKNOWN;

	shown.arch = guess ? loader::machine::ARM : file.arch;
	shown.wide = !guess && file.wide ( );
	shown.big = !guess && file.big_endian ( );
	shown.thumb = guess || ( file.arch == loader::machine::ARM && file.thumb_entry );
	shown.bits = file.code_bits == 16 ? 16 : 0;
	shown.has_arch = true;
	text.add ( loader::raw_machine_label ( shown ) ).add ( L" 0x" ).hex ( file.low ( ) );

	if ( shown.big && file.arch != loader::machine::MIPS && file.arch != loader::machine::PPC )
		text.add ( L" be" );

	base::copy_text ( text.text ( ), out, room );

}
