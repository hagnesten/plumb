#include "ui/plugins/registry/registry.h"
#include "ui/plugins/bridge/bridge.h"
#include "ui/views/tabs/tabs.h"
#include "ui/style/icons/icons.h"
#include "platform/libraries/libraries.h"
#include "platform/process/process.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

const wchar_t* ui::plugin_command_labels [ plugin_command_slots ] = { };

const wchar_t* ui::plugin_command_keys [ plugin_command_slots ] = { };

bool ui::plugin_in_list ( const wchar_t* list, const wchar_t* id ) {

	int32_t length = base::text_length ( id );

	for ( const wchar_t* at = list; at && *at; ) {

		const wchar_t* end = at;

		while ( *end && *end != L',' )
			end++;

		if ( end - at == length && base::starts_with ( at, length, id ) )
			return true;

		at = *end ? end + 1 : end;

	}

	return false;

}

void ui::app::plugin_adopt ( plugin::entry create, void* library, const wchar_t* file, bool built_in ) {

	plugin_slot& made = plugins.emplace ( );

	made.create = create;
	made.library = library;
	made.file = base::text ( file );
	made.built_in = built_in;

	plugin::tool* probe = create ? create ( plugin::api_version ) : nullptr;

	if ( !probe ) {

		made.id = base::text ( file );
		made.name = base::text ( file );
		made.summary = base::text ( L"This plugin was built for a different plugin API version." );
		made.failed = true;

		return;

	}

	const plugin::about& info = probe->describe ( );

	made.id = base::text ( info.id );
	made.name = base::text ( info.name );
	made.summary = base::text ( info.summary );
	made.version = base::text ( info.version );
	made.glyph = info.glyph;
	delete probe;

}

void ui::app::plugins_start ( ) {

	if ( !plugins.empty ( ) )
		return;

	wchar_t executable [ 520 ] = { };
	int32_t length = platform::executable_path ( executable, 520 );

	while ( length > 0 && executable [ length - 1 ] != L'\\' && executable [ length - 1 ] != L'/' )
		length--;

	base::writer folder;

	for ( int32_t i = 0; i < length; i++ )
		folder.add ( executable [ i ] );

	folder.add ( L"plugins" );

	base::list < platform::folder_entry > entries;

	if ( length > 0 && platform::list_folder ( folder.text ( ), entries ) ) {

		for ( const platform::folder_entry& entry : entries ) {

			if ( entry.folder || !base::ends_with_folded ( entry.name.get ( ), L".dll" ) || plugins.count ( ) >= plugin_view_slots )
				continue;

			base::writer path;

			path.add ( folder.text ( ) ).add ( L"\\" ).add ( entry.name.get ( ) );

			void* library = platform::open_library ( path.text ( ) );
			plugin::entry create = reinterpret_cast < plugin::entry > ( platform::library_symbol ( library, plugin::entry_name ) );

			if ( !create ) {

				platform::close_library ( library );

				continue;

			}

			plugin_adopt ( create, library, path.text ( ), false );

		}

	}

	for ( int32_t i = 0; i < builtin_plugin_count && plugins.count ( ) < plugin_view_slots; i++ )
		if ( builtin_plugins [ i ].create && plugin_find ( builtin_plugins [ i ].id ) < 0 )
			plugin_adopt ( builtin_plugins [ i ].create, nullptr, builtin_plugins [ i ].id, true );

	for ( int32_t i = 0; i < plugins.count ( ); i++ )
		if ( plugin_in_list ( plugins_wanted.get ( ), plugins [ static_cast < size_t > ( i ) ].id.get ( ) ) )
			plugin_load ( i );

	plugins_remember ( );

}
void ui::app::plugins_stop ( ) {

	for ( int32_t i = 0; i < plugins.count ( ); i++ )
		plugin_unload ( i );

	for ( plugin_slot& item : plugins ) {

		delete item.bridge;
		item.bridge = nullptr;
		platform::close_library ( item.library );
		item.library = nullptr;

	}

	plugins.clear ( );

}

bool ui::app::plugin_load ( int32_t index, bool remember ) {

	if ( index < 0 || index >= plugins.count ( ) || index >= plugin_view_slots )
		return false;

	plugin_slot& item = plugins [ static_cast < size_t > ( index ) ];

	if ( item.loaded )
		return true;

	item.tool = item.create ? item.create ( plugin::api_version ) : nullptr;

	if ( !item.tool ) {

		item.failed = true;
		log ( log_kind::FAIL, base::writer ( ).add ( L"The " ).add ( item.name.get ( ) ).add ( L" plugin could not start." ).text ( ) );

		return false;

	}

	if ( !item.bridge )
		item.bridge = new plugin_bridge ( *this, index );

	item.tool->attach ( *item.bridge );
	item.loaded = true;
	item.failed = false;

	if ( remember )
		plugins_remember ( );
	pending = base::max ( pending, 3 );

	return true;

}

void ui::app::plugin_unload ( int32_t index ) {

	if ( index < 0 || index >= plugins.count ( ) )
		return;

	plugin_slot& item = plugins [ static_cast < size_t > ( index ) ];

	if ( !item.loaded )
		return;

	view kind = static_cast < view > ( static_cast < int32_t > ( view::PLUGIN_0 ) + index );

	for ( int32_t p = pane_count - 1; p >= 0; p-- )
		for ( int32_t t = panes [ p ].count - 1; t >= 0; t-- )
			if ( documents [ panes [ p ].tabs [ t ] ].kind == kind )
				close_document ( p, t );

	item.tool->detach ( );
	delete item.tool;
	item.tool = nullptr;
	item.loaded = false;

	if ( plugin_file_owner == index )
		plugin_file_owner = -1;

	scene_claimant = nullptr;
	plugins_remember ( );
	pending = base::max ( pending, 3 );

}

int32_t ui::app::plugin_find ( const wchar_t* id ) const {

	for ( int32_t i = 0; i < plugins.count ( ); i++ )
		if ( base::same_text ( plugins [ static_cast < size_t > ( i ) ].id.get ( ), id ) )
			return i;

	return -1;

}

int32_t ui::app::plugin_of_view ( view kind ) const {

	int32_t index = static_cast < int32_t > ( kind ) - static_cast < int32_t > ( view::PLUGIN_0 );

	if ( index < 0 || index >= plugin_view_slots || index >= plugins.count ( ) || !plugins [ static_cast < size_t > ( index ) ].loaded )
		return -1;

	return index;

}

bool ui::app::plugin_command ( command action, int32_t& slot, int32_t& index ) const {

	int32_t wanted = static_cast < int32_t > ( action ) - static_cast < int32_t > ( command::PLUGIN_COMMAND_0 );
	int32_t seen = 0;

	if ( wanted < 0 || wanted >= plugin_command_slots )
		return false;

	for ( int32_t i = 0; i < plugins.count ( ); i++ ) {

		const plugin_slot& item = plugins [ static_cast < size_t > ( i ) ];

		if ( !item.loaded )
			continue;

		int32_t count = item.tool->command_count ( );

		if ( wanted < seen + count ) {

			slot = i;
			index = wanted - seen;

			return true;

		}

		seen += count;

	}

	return false;

}

void ui::app::plugins_remember ( ) {

	for ( int32_t k = 0; k < plugin_command_slots; k++ ) {

		plugin_command_labels [ k ] = nullptr;
		plugin_command_keys [ k ] = nullptr;

		int32_t slot = -1;
		int32_t index = -1;

		if ( !plugin_command ( static_cast < command > ( static_cast < int32_t > ( command::PLUGIN_COMMAND_0 ) + k ), slot, index ) )
			continue;

		const plugin::command_info* info = plugins [ static_cast < size_t > ( slot ) ].tool->command ( index );

		if ( info ) {

			plugin_command_labels [ k ] = info->label;
			plugin_command_keys [ k ] = info->keys;

		}

	}

}

void ui::app::plugin_text_command ( const wchar_t* rest ) {

	wchar_t verb [ 32 ] = { };
	wchar_t id [ 64 ] = { };
	int32_t at = 0;
	int32_t length = 0;

	while ( rest && rest [ at ] == L' ' )
		at++;

	while ( rest && rest [ at ] && rest [ at ] != L' ' && length < 31 )
		verb [ length++ ] = rest [ at++ ];

	length = 0;

	while ( rest && rest [ at ] == L' ' )
		at++;

	while ( rest && rest [ at ] && rest [ at ] != L' ' && length < 63 )
		id [ length++ ] = rest [ at++ ];

	int32_t index = plugin_find ( id );

	if ( base::same_text ( verb, L"load" ) && index >= 0 )
		plugin_load ( index );
	else if ( base::same_text ( verb, L"unload" ) && index >= 0 )
		plugin_unload ( index );
	else if ( base::same_text ( verb, L"show" ) && index >= 0 && plugins [ static_cast < size_t > ( index ) ].loaded && plugins [ static_cast < size_t > ( index ) ].tool->command_count ( ) > 0 )
		plugins [ static_cast < size_t > ( index ) ].tool->run ( 0 );
	else {

		base::writer names;

		for ( const plugin_slot& item : plugins )
			names.add ( names.size ( ) ? L", " : L"" ).add ( item.id.get ( ) ).add ( item.loaded ? L" (loaded)" : L"" );

		log ( log_kind::INFO, base::writer ( ).add ( L"Plugins: " ).add ( names.text ( ) ).add ( L". Use plugin load, unload or show with an id." ).text ( ) );

	}

}

void ui::app::plugin_file_picked ( const wchar_t* path ) {

	if ( plugin_file_owner >= 0 && plugin_file_owner < plugins.count ( ) && plugins [ static_cast < size_t > ( plugin_file_owner ) ].loaded )
		plugins [ static_cast < size_t > ( plugin_file_owner ) ].tool->open ( path );

	plugin_file_owner = -1;
	pending = base::max ( pending, 3 );

}

void ui::app::plugins_render_scene ( ) {

	for ( plugin_slot& item : plugins ) {

		if ( item.loaded && item.tool->wants_scene ( ) ) {

			item.tool->render_scene ( );

			return;

		}

	}

}

void* ui::app::plugin_service ( const wchar_t* name ) {

	for ( plugin_slot& item : plugins ) {

		if ( !item.loaded )
			continue;

		void* found = item.tool->service ( name );

		if ( found )
			return found;

	}

	return nullptr;

}

bool ui::app::plugin_script ( const wchar_t* word, const wchar_t* rest ) {

	for ( plugin_slot& item : plugins )
		if ( item.loaded && item.tool->script ( word, rest ) )
			return true;

	return false;

}

int32_t ui::app::plugin_self_tests ( wchar_t* report, int32_t room ) {

	int32_t failed = 0;
	int32_t used = 0;

	report [ 0 ] = 0;

	for ( plugin_slot& item : plugins ) {

		if ( !item.loaded || used >= room - 2 )
			continue;

		failed += item.tool->self_test ( report + used, room - used );
		used = base::text_length ( report );

		if ( used && used < room - 1 && report [ used - 1 ] != L'\n' ) {

			report [ used++ ] = L'\n';
			report [ used ] = 0;

		}

	}

	return failed;

}

bool ui::app::plugin_harness ( ) {

	for ( plugin_slot& item : plugins )
		if ( item.loaded && item.tool->harness ( ) )
			return true;

	return false;

}

void ui::app::plugin_show ( int32_t index ) {

	if ( index < 0 || index >= plugins.count ( ) || !plugins [ static_cast < size_t > ( index ) ].loaded )
		return;

	plugin_front = index;
	plugins_alone = false;

	if ( file.loaded ( ) )
		show_view ( static_cast < view > ( static_cast < int32_t > ( view::PLUGIN_0 ) + index ), 0 );

	pending = base::max ( pending, 2 );

}

bool ui::app::plugin_claims ( const wchar_t* path ) const {

	for ( const plugin_slot& item : plugins )
		if ( item.loaded && item.tool->claims ( path ) )
			return true;

	return false;

}

bool ui::app::plugin_open_path ( const wchar_t* path ) {

	for ( plugin_slot& item : plugins )
		if ( item.loaded && item.tool->claims ( path ) )
			return item.tool->open ( path );

	return false;

}

int32_t ui::app::plugin_alone ( ) const {

	if ( file.loaded ( ) )
		return -1;

	if ( plugin_front >= 0 && plugin_front < plugins.count ( ) && plugins [ static_cast < size_t > ( plugin_front ) ].loaded && plugins [ static_cast < size_t > ( plugin_front ) ].tool->alone ( ) )
		return plugin_front;

	for ( int32_t i = 0; i < plugins.count ( ); i++ )
		if ( plugins [ static_cast < size_t > ( i ) ].loaded && plugins [ static_cast < size_t > ( i ) ].tool->alone ( ) )
			return i;

	return -1;

}

int32_t ui::app::plugin_fullscreen ( ) const {

	for ( int32_t i = 0; i < plugins.count ( ); i++ )
		if ( plugins [ static_cast < size_t > ( i ) ].loaded && plugins [ static_cast < size_t > ( i ) ].tool->fullscreen ( ) )
			return i;

	return -1;

}

bool ui::app::plugin_key ( uint32_t code ) {

	for ( plugin_slot& item : plugins )
		if ( item.loaded && item.tool->key ( code ) )
			return true;

	return false;

}

double ui::app::plugin_wake ( double now ) const {

	double best = -1.0;

	for ( const plugin_slot& item : plugins ) {

		if ( !item.loaded )
			continue;

		double seconds = item.tool->wake ( now );

		if ( seconds > 0.0 && ( best < 0.0 || seconds < best ) )
			best = seconds;

	}

	return best;

}

const wchar_t* ui::app::view_title ( view kind ) const {

	int32_t index = plugin_of_view ( kind );

	if ( index >= 0 )
		return plugins [ static_cast < size_t > ( index ) ].name.get ( );

	return view_titles [ static_cast < int32_t > ( kind ) ];

}

uint32_t ui::app::view_glyph ( view kind ) const {

	int32_t index = plugin_of_view ( kind );

	if ( index >= 0 )
		return plugins [ static_cast < size_t > ( index ) ].glyph;

	return view_glyphs [ static_cast < int32_t > ( kind ) ];

}