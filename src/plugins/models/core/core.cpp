#include "plugins/models/core/core.h"
#include "plugins/models/harness/roundtrip/roundtrip.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

const plugin::about models::plugin_about = { L"models", L"Model Editor", L"Build and edit Source 2 models, characters, weapons and animations: meshes, materials, skeletons, weights, hitboxes, physics and animation graphs, saved as .vmdl and .vmdl_c.", L"1.0", L"Plumb", icons::PERSON };

const plugin::command_info models::plugin_commands [ plugin_command_count ] = {
	{ L"Model Editor: build and edit Source 2 models and animations", L"Ctrl+Alt+M", 'M', icons::PERSON, true }
};

const plugin::about& models::editor::describe ( ) const {

	return plugin_about;

}

void models::editor::attach ( plugin::host& owner_host ) {

	bind ( owner_host, "models" );

}

int32_t models::editor::command_count ( ) const {

	return plugin_command_count;

}

const plugin::command_info* models::editor::command ( int32_t index ) const {

	return index >= 0 && index < plugin_command_count ? &plugin_commands [ index ] : nullptr;

}

void models::editor::run ( int32_t ) {

	sync ( );

	if ( !binary_loaded ( ) )
		model_alone = true;

	owner->show ( *this );
	redraw ( 2 );

}

void models::editor::draw ( math::rect area ) {

	sync ( );
	draw_model_editor ( area );

}

bool models::editor::alone ( ) const {

	return model_alone && !binary_loaded ( );

}

bool models::editor::script ( const wchar_t* word, const wchar_t* rest ) {

	sync ( );

	if ( base::same_text ( word, L"modelopen" ) ) {

		services::archive_access* archive = archive_service ( );
		int32_t entry = archive && rest ? archive->find ( rest ) : -1;

		if ( entry >= 0 )
			open_model_entry ( entry );

		return true;

	}

	if ( base::same_text ( word, L"modelpick" ) ) {

		for ( int32_t r = 0; rest && r < model_outline.count ( ); r++ ) {

			if ( model_outline [ static_cast < size_t > ( r ) ].kind != assets::outline_kind::GROUP && base::same_text ( model_outline [ static_cast < size_t > ( r ) ].name.get ( ), rest ) ) {

				outline_pick = r;
				break;

			}

		}

		return true;

	}

	return false;

}

int32_t models::editor::self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"models fail " ).add ( what ).add ( L"\n" );

	};

	wchar_t name [ 5 ] = { };

	assets::fourcc_text ( 0x41544144u, name );
	verify ( name [ 0 ] == L'D' && name [ 3 ] == L'A' && name [ 4 ] == 0, L"block names read as four letters" );

	notes.add ( L"models: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );

	int32_t length = 0;

	for ( const wchar_t* at = notes.text ( ); *at && length < room - 1; at++ )
		report [ length++ ] = *at;

	report [ length ] = 0;

	return failed;

}

bool models::editor::harness ( ) {

#ifdef PLUMB_HARNESS

	return owner && harness::model_roundtrip_mode ( *owner );

#else

	return false;

#endif

}

plugin::tool* models::create ( uint32_t version ) {

	return version == plugin::api_version ? new editor ( ) : nullptr;

}