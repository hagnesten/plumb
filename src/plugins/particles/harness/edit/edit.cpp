#ifdef PLUMB_HARNESS

#include "plugins/particles/harness/edit/edit.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/particles/tools/save/save.h"
#include "assets/texture/texture.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

harness::edit_archive::~edit_archive ( ) {

	if ( ready )
		assets::release_archive ( files );

}

bool harness::edit_archive::open ( const wchar_t* path ) {

	if ( ready )
		assets::release_archive ( files );

	ready = platform::map_file ( path, false, map ) && assets::open_archive_view ( map.data, map.size, L"edit", files );

	if ( ready )
		map_archive_parts ( path, files );

	return ready;

}

const assets::asset_archive* harness::edit_archive::archive ( ) const {

	return ready ? &files : nullptr;

}

int32_t harness::edit_archive::find ( const wchar_t* path ) {

	for ( int32_t i = 0; ready && path && i < files.entries.count ( ); i++ )
		if ( !base::compare_folded ( files.entries [ static_cast < size_t > ( i ) ].path.get ( ), path ) )
			return i;

	return -1;

}

bool harness::edit_archive::extract ( int32_t entry, base::list < uint8_t >& out ) {

	return ready && entry >= 0 && entry < files.entries.count ( ) && !assets::entry_missing ( files, files.entries [ static_cast < size_t > ( entry ) ] ) && assets::extract_asset ( files, entry, out );

}

int32_t harness::edit_archive::picked ( ) const {

	return -1;

}

bool harness::edit_archive::read_bytes ( const wchar_t* path, base::list < uint8_t >& out ) {

	return extract ( find ( path ), out );

}

bool harness::edit_archive::read_map ( const wchar_t* texture, stage::model_map& out ) {

	out = stage::model_map ( );

	base::writer compiled;
	base::list < uint8_t > bytes;
	assets::vtex_layout layout;
	assets::texture_image image;
	base::text problem;

	compiled.add ( texture ).add ( base::ends_with_folded ( texture, L"_c" ) ? L"" : L"_c" );

	if ( !read_bytes ( compiled.text ( ), bytes ) || !assets::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
		return false;

	int32_t mip = 0;

	while ( mip + 1 < layout.info.mips && assets::vtex_level_width ( layout, mip ) > 256 )
		mip++;

	if ( !assets::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, image, problem ) )
		return false;

	assets::texture_display ( image, assets::channel_red | assets::channel_green | assets::channel_blue | assets::channel_alpha, 0.0f, out.pixels );
	out.width = image.width;
	out.height = image.height;
	out.format = 9;

	return !out.pixels.empty ( );

}

bool harness::edit_check ( particles::editor& editor, const wchar_t* rest, base::writer& result ) {

	plugin::words line = { rest };
	wchar_t what [ 64 ] = { };

	line.next ( what, 64 );

	if ( base::same_text ( what, L"particles" ) ) {

		int32_t wanted = static_cast < int32_t > ( line.whole ( ) );
		int32_t live = assets::live_particles ( editor.editor_scene );

		result.add ( L"live particles " ).number ( live ).add ( L", wanted at least " ).number ( wanted );

		return live >= wanted;

	}

	if ( base::same_text ( what, L"systems" ) ) {

		int32_t wanted = static_cast < int32_t > ( line.whole ( ) );

		result.add ( L"systems " ).number ( editor.editor_effect.systems.count ( ) ).add ( L", wanted " ).number ( wanted );

		return editor.editor_effect.systems.count ( ) == wanted;

	}

	if ( base::same_text ( what, L"history" ) ) {

		int32_t wanted = static_cast < int32_t > ( line.whole ( ) );

		result.add ( L"history steps " ).number ( editor.editor_effect.history.count ( ) ).add ( L", wanted at least " ).number ( wanted );

		return editor.editor_effect.history.count ( ) >= wanted;

	}

	if ( base::same_text ( what, L"note" ) ) {

		const wchar_t* text = line.cursor;

		while ( text && *text == L' ' )
			text++;

		result.add ( L"note \"" ).add ( editor.editor_save_note.get ( ) ? editor.editor_save_note.get ( ) : L"" ).add ( L"\"" );

		return text && editor.editor_save_note.get ( ) && base::contains_folded ( editor.editor_save_note.get ( ), text );

	}

	if ( base::same_text ( what, L"reloaded" ) ) {

		const wchar_t* note = editor.editor_save_note.get ( ) ? editor.editor_save_note.get ( ) : L"";
		plugin::words numbers = { note };
		wchar_t skip [ 64 ] = { };
		int64_t same = -1;
		int64_t total = -2;

		numbers.next ( skip, 64 );
		same = numbers.whole ( );
		numbers.next ( skip, 64 );
		total = numbers.whole ( );
		result.add ( L"note \"" ).add ( note ).add ( L"\"" );

		return base::starts_with ( note, base::text_length ( note ), L"Reloaded " ) && same == total && total > 0;

	}

	if ( base::same_text ( what, L"file" ) ) {

		const wchar_t* path = line.cursor;

		while ( path && *path == L' ' )
			path++;

		base::writer native;

		particles::native_path ( path, native );

		bool there = path && platform::exists ( native.text ( ) );

		result.add ( L"file " ).add ( path ? path : L"" ).add ( there ? L" exists" : L" is missing" );

		return there;

	}

	result.add ( L"unknown check " ).add ( what );

	return false;

}

bool harness::edit_mode ( particles::editor& editor, plugin::host& owner ) {

	bind ( owner );

	const wchar_t* script_path = argument ( L"--particle-edit" );
	const wchar_t* out_path = argument ( L"--particle-out" );

	if ( !script_path || !out_path )
		return false;

	base::list < char > script;
	base::list < char > report;
	edit_archive archive;
	int32_t passed = 0;
	int32_t failed = 0;

	if ( !files::read_limited ( script_path, script, 1 << 20 ) ) {

		append ( report, base::writer ( ).add ( L"FAIL cannot read " ).add ( script_path ) );
		write_text ( out_path, report );

		return true;

	}

	editor.editor_archive_override = &archive;

	int32_t at = 0;

	while ( at < script.count ( ) ) {

		wchar_t text [ edit_line_room ] = { };
		int32_t length = 0;

		while ( at < script.count ( ) && script [ static_cast < size_t > ( at ) ] != '\n' ) {

			char letter = script [ static_cast < size_t > ( at++ ) ];

			if ( letter != '\r' && letter != 0 && length < edit_line_room - 1 )
				text [ length++ ] = static_cast < wchar_t > ( static_cast < uint8_t > ( letter ) );

		}

		at++;

		if ( !length || text [ 0 ] == L'#' )
			continue;

		base::writer expanded;
		const wchar_t* archive_value = argument ( L"--particle-archive" );
		const wchar_t* work_value = argument ( L"--particle-work" );

		for ( int32_t k = 0; k < length; k++ ) {

			if ( base::starts_with ( text + k, length - k, L"@archive" ) && archive_value ) {

				expanded.add ( archive_value );
				k += 7;

			} else if ( base::starts_with ( text + k, length - k, L"@out" ) && work_value ) {

				expanded.add ( work_value );
				k += 3;

			} else
				expanded.add ( text [ k ] );

		}

		base::copy_text ( expanded.text ( ), text, edit_line_room );

		plugin::words line = { text };
		wchar_t word [ 64 ] = { };

		line.next ( word, 64 );

		const wchar_t* rest = line.cursor;

		while ( rest && *rest == L' ' )
			rest++;

		if ( base::same_text ( word, L"archive" ) ) {

			bool opened = archive.open ( rest );

			append ( report, base::writer ( ).add ( opened ? L"ok archive " : L"FAIL archive " ).add ( rest ) );
			passed += opened ? 1 : 0;
			failed += opened ? 0 : 1;

		} else if ( base::same_text ( word, L"check" ) ) {

			base::writer result;
			bool ok = edit_check ( editor, rest, result );

			append ( report, base::writer ( ).add ( ok ? L"ok " : L"FAIL " ).add ( result.text ( ) ) );
			passed += ok ? 1 : 0;
			failed += ok ? 0 : 1;

		} else if ( base::same_text ( word, L"open" ) ) {

			int32_t entry = archive.find ( rest );
			bool opened = entry >= 0 && editor.open_entry ( entry );

			append ( report, base::writer ( ).add ( opened ? L"ok open " : L"FAIL open " ).add ( rest ) );
			passed += opened ? 1 : 0;
			failed += opened ? 0 : 1;

		} else {

			bool known = editor.script ( word, rest );

			append ( report, base::writer ( ).add ( known ? L"> " : L"? " ).add ( text ) );

		}

	}

	editor.editor_archive_override = nullptr;
	append ( report, base::writer ( ).add ( L"particle edit: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" ) );
	write_text ( out_path, report );

	return true;

}

#endif