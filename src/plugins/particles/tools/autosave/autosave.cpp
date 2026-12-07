#include "plugins/particles/tools/autosave/autosave.h"
#include "plugins/particles/tools/save/save.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

bool particles::editor::editor_headless ( ) const {

	return owner && ( owner->argument ( L"--capture" ) || owner->argument ( L"--self-test" ) || owner->argument ( L"--script-file" ) );

}

bool particles::editor::editor_autosave_folder ( base::writer& out ) const {

	wchar_t folder [ autosave_path_room ] = { };

	if ( editor_headless ( ) || !platform::settings_folder ( folder, autosave_path_room ) )
		return false;

	out.add ( folder ).add ( L"\\particle-autosave" );

	return true;

}

bool particles::editor::editor_autosave_root ( base::writer& out ) const {

	base::writer folder;

	if ( !editor_autosave_folder ( folder ) )
		return false;

	base::writer manifest;
	base::list < char > text;

	manifest.add ( folder.text ( ) ).add ( L"\\effect.txt" );

	base::writer native_manifest;

	native_path ( manifest.text ( ), native_manifest );

	if ( !files::read_limited ( native_manifest.text ( ), text, 4096 ) || text.count ( ) < 2 )
		return false;

	out.add ( folder.text ( ) ).add ( L"\\" );

	for ( char letter : text ) {

		if ( letter == 0 || letter == '\r' || letter == '\n' )
			break;

		out.add ( letter == '/' ? L'\\' : static_cast < wchar_t > ( static_cast < uint8_t > ( letter ) ) );

	}

	base::writer native;

	native_path ( out.text ( ), native );

	return platform::exists ( native.text ( ) ) && !platform::is_folder ( native.text ( ) );

}

void particles::editor::editor_autosave_tick ( ) {

	if ( !editor_open || editor_headless ( ) || !assets::effect_dirty ( editor_effect ) ) {

		editor_autosave_clock = clock;

		return;

	}

	if ( clock - editor_autosave_clock < autosave_interval )
		return;

	editor_autosave_clock = clock;

	base::writer folder;

	if ( !editor_autosave_folder ( folder ) || editor_effect.systems.empty ( ) )
		return;

	int32_t written = 0;

	for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

		if ( editor_effect.systems [ static_cast < size_t > ( s ) ].linked )
			continue;

		base::list < uint8_t > text;
		base::list < uint8_t > compiled;
		base::writer path;

		editor_system_files ( s, text, compiled );
		path.add ( folder.text ( ) ).add ( L"\\" );

		for ( const wchar_t* at = editor_effect.systems [ static_cast < size_t > ( s ) ].path.get ( ); *at; at++ )
			path.add ( *at == L'/' ? L'\\' : *at );

		written += write_bytes ( path.text ( ), text ) ? 1 : 0;

	}

	base::list < uint8_t > manifest;
	base::writer manifest_path;

	for ( const wchar_t* at = editor_effect.systems [ 0 ].path.get ( ); *at; at++ )
		manifest.push ( static_cast < uint8_t > ( *at < 128 ? *at : L'_' ) );

	manifest_path.add ( folder.text ( ) ).add ( L"\\effect.txt" );

	if ( written )
		write_bytes ( manifest_path.text ( ), manifest );

}

bool particles::editor::editor_recover ( ) {

	base::writer root;

	return editor_autosave_root ( root ) && editor_open_file ( root.text ( ) );

}