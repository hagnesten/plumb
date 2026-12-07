#ifdef PLUMB_HARNESS

#include "plugins/particles/harness/edit/edit.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/particles/tools/save/save.h"
#include "assets/texture/texture.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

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

bool harness::edit_all_mode ( particles::editor& editor, plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--particle-edit-all" );
	const wchar_t* out_path = argument ( L"--particle-out" );
	const wchar_t* work = argument ( L"--particle-work" );

	if ( !archive_path || !out_path || !work )
		return false;

	base::list < char > report;
	particles::local_archive archive;
	int32_t tried = 0;
	int32_t passed = 0;

	if ( !archive.open ( archive_path ) ) {

		append ( report, base::writer ( ).add ( L"FAIL cannot open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	editor.editor_archive_override = &archive;
	editor.editor_stage.source = &archive;

	for ( int32_t entry = 0; entry < archive.files.entries.count ( ); entry++ ) {

		const wchar_t* path = archive.files.entries [ static_cast < size_t > ( entry ) ].path.get ( );
		base::list < uint8_t > bytes;
		assets::particle_system probe;

		if ( !base::ends_with_folded ( path, L".vpcf_c" ) || !archive.extract ( entry, bytes ) || !assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), probe ) )
			continue;

		tried++;

		base::writer folder;
		base::writer why;
		bool ok = editor.open_entry ( entry );

		folder.add ( work ).add ( L"/all/" ).number ( tried );

		if ( !ok )
			why.add ( L"open failed" );

		if ( ok ) {

			editor.editor_system = 0;
			editor.editor_item = 0;
			editor.script ( L"editset", L"m_flConstantRadius 7.5" );
			ok = editor.editor_effect.history.count ( ) >= 2;

			if ( !ok )
				why.add ( L"edit failed" );

		}

		int32_t systems_before = editor.editor_effect.systems.count ( );

		if ( ok ) {

			editor.editor_system = 0;
			editor.editor_new_child ( );
			ok = editor.editor_effect.systems.count ( ) == systems_before + 1;

			if ( !ok )
				why.add ( L"new child failed" );

		}

		if ( ok ) {

			editor.editor_control_motion [ 0 ] = 1;
			editor.editor_seek ( 0.75f );
			editor.editor_step_frame ( 1 );
			editor.editor_control_motion [ 0 ] = 0;
			ok = editor.editor_scene.instances.count ( ) >= 1;

			if ( !ok )
				why.add ( L"preview failed" );

		}

		if ( ok ) {

			int32_t written = editor.editor_save_folder ( folder.text ( ) );

			ok = written >= 4;

			if ( !ok )
				why.add ( L"save failed" );

		}

		for ( int32_t form = 0; ok && form < 2; form++ ) {

			base::writer root;

			root.add ( folder.text ( ) ).add ( L"/" ).add ( editor.editor_effect.systems [ 0 ].path.get ( ) ).add ( form ? L"_c" : L"" );
			editor.script ( L"editsnapshot", L"" );

			base::writer native;

			particles::native_path ( root.text ( ), native );

			if ( !editor.editor_open_file ( native.text ( ) ) ) {

				ok = false;
				why.add ( form ? L"reopen .vpcf_c failed" : L"reopen .vpcf failed" );

				break;

			}

			editor.script ( L"editcompare", L"" );

			const wchar_t* note = editor.editor_save_note.get ( ) ? editor.editor_save_note.get ( ) : L"";
			plugin::words numbers = { note };
			wchar_t skip [ 64 ] = { };

			numbers.next ( skip, 64 );

			int64_t same = numbers.whole ( );

			numbers.next ( skip, 64 );

			int64_t total = numbers.whole ( );

			if ( same != total || total < 2 ) {

				ok = false;
				why.add ( form ? L".vpcf_c " : L".vpcf " ).add ( note );

			}

		}

		passed += ok ? 1 : 0;

		if ( !ok )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( path ).add ( L"  " ).add ( why.text ( ) ) );

	}

	editor.editor_archive_override = nullptr;
	append ( report, base::writer ( ).add ( L"opened, edited, given a new child, previewed with a moving control point and the timeline, saved as .vpcf and .vpcf_c and reloaded identically from both: " ).number ( passed ).add ( L" of " ).number ( tried ).add ( L" systems" ) );
	write_text ( out_path, report );

	return true;

}

bool harness::edit_mode ( particles::editor& editor, plugin::host& owner ) {

	bind ( owner );

	const wchar_t* script_path = argument ( L"--particle-edit" );
	const wchar_t* out_path = argument ( L"--particle-out" );

	if ( !script_path || !out_path )
		return false;

	base::list < char > script;
	base::list < char > report;
	particles::local_archive archive;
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