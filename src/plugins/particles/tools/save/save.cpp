#include "plugins/particles/tools/save/save.h"
#include "plugins/particles/tools/document/document.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/kv3_writer/kv3_writer.h"
#include "assets/resource_writer/resource_writer.h"
#include "assets/writers/writers.h"
#include "assets/particles/particles.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"

const wchar_t* const particles::game_roots [ game_root_count ] = { L"particles", L"models", L"materials", L"maps", L"weapons", L"characters" };

const wchar_t* particles::game_path_start ( const wchar_t* path ) {

	for ( int32_t r = 0; r < game_root_count; r++ ) {

		int32_t length = base::text_length ( game_roots [ r ] );
		const wchar_t* found = nullptr;

		for ( const wchar_t* at = path; *at; at++ )
			if ( ( at == path || at [ -1 ] == L'\\' || at [ -1 ] == L'/' ) && base::starts_with ( at, base::text_length ( at ), game_roots [ r ] ) && ( at [ length ] == L'\\' || at [ length ] == L'/' ) )
				found = at;

		if ( found )
			return found;

	}

	return nullptr;

}

void particles::native_path ( const wchar_t* path, base::writer& out ) {

	wchar_t separator = platform::path_separator ( );

	for ( const wchar_t* at = path; at && *at; at++ )
		out.add ( *at == L'/' || *at == L'\\' ? separator : *at );

}

bool particles::make_folders ( const wchar_t* path ) {

	base::writer partial;
	wchar_t separator = platform::path_separator ( );

	for ( const wchar_t* at = path; *at; at++ ) {

		if ( ( *at == L'\\' || *at == L'/' ) && partial.size ( ) > 2 && !platform::is_folder ( partial.text ( ) ) )
			platform::make_folder ( partial.text ( ) );

		partial.add ( *at == L'/' || *at == L'\\' ? separator : *at );

	}

	return true;

}

bool particles::write_bytes ( const wchar_t* path, const base::list < uint8_t >& bytes ) {

	base::writer native;

	native_path ( path, native );
	make_folders ( native.text ( ) );

	int64_t handle = platform::open_write ( native.text ( ) );

	if ( handle == platform::no_file )
		return false;

	bool ok = platform::write ( handle, bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) ) == static_cast < int64_t > ( bytes.count ( ) );

	platform::close ( handle );

	return ok;

}

bool particles::read_bytes_from_disk ( const wchar_t* path, base::list < uint8_t >& out ) {

	out.clear ( );

	base::writer native;

	native_path ( path, native );

	int64_t handle = platform::open_read ( native.text ( ) );

	if ( handle == platform::no_file )
		return false;

	int64_t size = platform::file_size ( handle );

	if ( size < 0 || size > ( 1ll << 30 ) ) {

		platform::close ( handle );

		return false;

	}

	out.resize_raw ( static_cast < size_t > ( size ) );

	bool ok = platform::read ( handle, out.data ( ), static_cast < uint64_t > ( size ) ) == size;

	platform::close ( handle );

	return ok;

}

void particles::editor::editor_system_files ( int32_t system, base::list < uint8_t >& text, base::list < uint8_t >& compiled ) const {

	const assets::effect_system& item = editor_effect.systems [ static_cast < size_t > ( system ) ];
	base::list < char > source;
	base::list < uint8_t > kv3;

	assets::kv3_write_text ( item.tree, source );
	text.clear ( );

	for ( char c : source )
		text.push ( static_cast < uint8_t > ( c ) );

	assets::kv3_write_binary ( item.tree, true, kv3 );
	assets::build_particle_resource ( item.compiled.empty ( ) ? nullptr : item.compiled.data ( ), static_cast < uint64_t > ( item.compiled.count ( ) ), kv3, compiled );

}

int32_t particles::editor::editor_save_folder ( const wchar_t* folder ) {

	int32_t written = 0;
	int32_t failed = 0;

	for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

		const assets::effect_system& item = editor_effect.systems [ static_cast < size_t > ( s ) ];

		if ( item.linked )
			continue;

		base::list < uint8_t > text;
		base::list < uint8_t > compiled;
		base::writer path;

		editor_system_files ( s, text, compiled );
		path.add ( folder );

		if ( path.size ( ) && path.text ( ) [ path.size ( ) - 1 ] != L'\\' && path.text ( ) [ path.size ( ) - 1 ] != L'/' )
			path.add ( L"\\" );

		for ( const wchar_t* at = item.path.get ( ); *at; at++ )
			path.add ( *at == L'/' ? L'\\' : *at );

		bool ok = write_bytes ( path.text ( ), text );

		path.add ( L"_c" );
		ok = write_bytes ( path.text ( ), compiled ) && ok;
		written += ok ? 2 : 0;
		failed += ok ? 0 : 1;

	}

	editor_saved_folder = !failed;

	if ( !failed )
		editor_effect.saved_at = editor_effect.at;

	return failed ? -1 : written;

}

bool particles::editor::editor_save_vpk ( const wchar_t* path ) {

	base::list < assets::sample_file > files;
	base::list < base::list < char > > names;

	for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

		const assets::effect_system& item = editor_effect.systems [ static_cast < size_t > ( s ) ];

		if ( item.linked )
			continue;

		base::list < uint8_t > text;
		base::list < uint8_t > compiled;

		editor_system_files ( s, text, compiled );

		for ( int32_t k = 0; k < 2; k++ ) {

			base::list < char >& name = names.emplace ( );

			for ( const wchar_t* at = item.path.get ( ); *at; at++ )
				name.push ( static_cast < char > ( *at < 128 ? *at : '_' ) );

			if ( k == 1 ) {

				name.push ( '_' );
				name.push ( 'c' );

			}

			name.push ( 0 );

		}

		files.emplace ( ).bytes = text;
		files.emplace ( ).bytes = compiled;

	}

	for ( int32_t i = 0; i < files.count ( ); i++ )
		files [ static_cast < size_t > ( i ) ].path = names [ static_cast < size_t > ( i ) ].data ( );

	base::list < uint8_t > archive;

	assets::build_vpk ( files, archive );

	return write_bytes ( path, archive );

}

bool particles::editor::editor_open_file ( const wchar_t* path ) {

	base::list < uint8_t > bytes;

	if ( !read_bytes_from_disk ( path, bytes ) )
		return false;

	assets::kv3_tree tree;
	bool compiled = base::ends_with_folded ( path, L"_c" );

	if ( compiled ) {

		assets::particle_system loaded;

		if ( !assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded ) || !assets::tree_from_document ( loaded.document, tree ) )
			return false;

	} else {

		base::text problem;

		if ( !assets::kv3_read_text ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), tree, problem ) ) {

			log ( plugin::note::WARN, base::writer ( ).add ( L"Could not read " ).add ( path ).add ( L": " ).add ( problem.get ( ) ).text ( ) );

			return false;

		}

	}

	const wchar_t* leaf = path;
	base::writer name;
	base::writer relative;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'\\' || *at == L'/' ? at + 1 : leaf;

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		name.add ( *at );

	const wchar_t* game_at = game_path_start ( path );

	for ( const wchar_t* at = game_at ? game_at : leaf; *at; at++ )
		relative.add ( *at == L'\\' ? L'/' : *at );

	if ( compiled && relative.size ( ) > 2 ) {

		base::writer trimmed;

		for ( int32_t i = 0; i < relative.size ( ) - 2; i++ )
			trimmed.add ( relative.text ( ) [ i ] );

		relative = trimmed;

	}

	base::writer root_folder;

	for ( const wchar_t* at = path; at < ( game_at ? game_at : leaf ); at++ )
		root_folder.add ( *at );

	assets::kv3_document document;

	assets::tree_to_document ( tree, document );
	assets::effect_begin ( editor_effect, name.text ( ) );

	int32_t added = assets::effect_add_system ( editor_effect, relative.text ( ), false, document );

	if ( added < 0 )
		return false;

	if ( compiled )
		editor_effect.systems [ static_cast < size_t > ( added ) ].compiled = bytes;

	editor_disk_root = base::text ( root_folder.text ( ) );
	editor_load_children ( );
	editor_open = true;
	editor_system = 0;
	editor_item = 0;
	editor_muted.clear ( );
	editor_solo = -1;
	editor_scene = assets::particle_scene ( );
	assets::effect_commit ( editor_effect, L"Open file", 0 );
	editor_rebuild ( true );
	editor_preview_controls ( );
	editor_frame_camera ( );
	show_particle_editor ( );
	set_field_text ( editor_save_folder_field, root_folder.text ( ) );

	return true;

}

int32_t particles::editor::editor_load_disk_system ( const wchar_t* path ) {

	if ( editor_disk_root.empty ( ) )
		return -1;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		base::writer file;

		file.add ( editor_disk_root.get ( ) );

		for ( const wchar_t* at = path; *at; at++ )
			file.add ( *at == L'/' ? L'\\' : *at );

		if ( pass == 1 && !base::ends_with_folded ( path, L"_c" ) )
			file.add ( L"_c" );

		base::list < uint8_t > bytes;

		if ( !read_bytes_from_disk ( file.text ( ), bytes ) )
			continue;

		assets::kv3_tree tree;

		if ( pass == 1 ) {

			assets::particle_system loaded;

			if ( !assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded ) || !assets::tree_from_document ( loaded.document, tree ) )
				continue;

		} else {

			base::text problem;

			if ( !assets::kv3_read_text ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), tree, problem ) )
				continue;

		}

		assets::kv3_document document;

		assets::tree_to_document ( tree, document );

		int32_t added = assets::effect_add_system ( editor_effect, path, false, document );

		if ( added >= 0 && pass == 1 )
			editor_effect.systems [ static_cast < size_t > ( added ) ].compiled = bytes;

		return added;

	}

	return -1;

}

void particles::editor::editor_changes ( int32_t system, base::list < base::text >& out ) const {

	out.clear ( );

	const assets::effect_system& item = editor_effect.systems [ static_cast < size_t > ( system ) ];

	if ( item.compiled.empty ( ) )
		return;

	assets::particle_system original;
	assets::kv3_tree before;

	if ( !assets::load_particle_system ( item.compiled.data ( ), static_cast < uint64_t > ( item.compiled.count ( ) ), original ) || !assets::tree_from_document ( original.document, before ) )
		return;

	assets::kv3_tree_diff ( before, before.root, item.tree, item.tree.root, L"", out, editor_change_limit );

}