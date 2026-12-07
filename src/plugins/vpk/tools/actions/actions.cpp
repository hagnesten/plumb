#include "plugins/vpk/tools/actions/actions.h"
#include "assets/source2/source2.h"
#include "base/files/files.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"

void vpk::browser::assets_open ( const wchar_t* path ) {

	assets::asset_archive made;
	platform::mapping main_map;

	if ( !platform::map_file ( path, false, main_map ) || !main_map.data ) {

		assets_note.set ( L"Could not read that file." );

		return;

	}

	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'\\' || *at == L'/' ? at + 1 : leaf;

	made.maps.push ( main_map );

	if ( !assets::open_archive_view ( main_map.data, main_map.size, leaf, made ) ) {

		assets::release_archive ( made );
		assets_note.set ( L"Plumb does not recognise that file as a Source VPK, Unreal pak or IoStore, or a Unity bundle." );

		return;

	}

	int32_t length = base::text_length ( path );

	if ( made.format == assets::archive_format::VPK && assets::ends_with_folded ( path, L"_dir.vpk" ) ) {

		for ( int32_t part = 0; part < 1000; part++ ) {

			base::writer sibling;
			platform::mapping map;

			for ( int32_t i = 0; i < length - 8; i++ )
				sibling.add ( path [ i ] );

			sibling.add ( L"_" );

			if ( part < 100 )
				sibling.add ( L"0" );

			if ( part < 10 )
				sibling.add ( L"0" );

			sibling.number ( part ).add ( L".vpk" );

			assets::data_view& view = made.part_views.emplace ( );

			if ( !platform::exists ( sibling.text ( ) ) )
				continue;

			if ( !platform::map_file ( sibling.text ( ), false, map ) || !map.data )
				continue;

			made.maps.push ( map );
			view.data = map.data;
			view.size = map.size;

		}

	}

	if ( made.format == assets::archive_format::IOSTORE && assets::ends_with_folded ( path, L".utoc" ) ) {

		base::writer sibling;
		platform::mapping map;

		for ( int32_t i = 0; i < length - 5; i++ )
			sibling.add ( path [ i ] );

		sibling.add ( L".ucas" );

		if ( !platform::map_file ( sibling.text ( ), false, map ) || !map.data ) {

			assets::release_archive ( made );
			assets_note.set ( L"The matching .ucas file is missing next to the .utoc." );

			return;

		}

		made.maps.push ( map );
		made.part_views.emplace ( );
		assets::data_view& store = made.part_views.emplace ( );

		store.data = map.data;
		store.size = map.size;
		assets::classify_entries ( made );

	}

	assets_adopt ( made, path, true );

}

void vpk::browser::assets_open_nested ( int32_t index ) {

	if ( index < 0 || index >= assets_archive.entries.count ( ) )
		return;

	assets::asset_archive made;
	const wchar_t* inner = assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( );
	const wchar_t* leaf = inner;
	base::writer label;

	for ( const wchar_t* at = inner; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	if ( !assets::extract_asset ( assets_archive, index, made.data ) || !assets::open_archive_view ( made.data.data ( ), static_cast < uint64_t > ( made.data.count ( ) ), leaf, made ) ) {

		assets::release_archive ( made );
		assets_note.set ( L"That file is not an archive Plumb can open." );

		return;

	}

	label.add ( assets_open_path.get ( ) ).add ( L" > " ).add ( inner );
	assets_adopt ( made, label.text ( ), false );

}

void vpk::browser::assets_adopt ( assets::asset_archive& made, const wchar_t* path, bool remember ) {

	for ( int32_t k = 0; k < assets_tabs.count ( ); k++ ) {

		if ( k != assets_tab && !base::compare_folded ( assets_tabs [ static_cast < size_t > ( k ) ].path.get ( ), path ) ) {

			assets::release_archive ( made );
			assets_switch_tab ( k );
			show_assets ( );

			return;

		}

	}

	if ( assets_tab < 0 ) {

		assets_tabs.emplace ( );
		assets_tab = assets_tabs.count ( ) - 1;

	} else if ( !assets_archive.entries.empty ( ) && base::compare_folded ( assets_open_path.get ( ), path ) ) {

		assets_stash_tab ( );
		assets_tabs.emplace ( );
		assets_tab = assets_tabs.count ( ) - 1;

	}

	assets_open_path.set ( path );
	assets::release_archive ( assets_archive );
	assets_archive = base::move ( made );
	assets_catalog = assets::item_catalog ( );
	assets_catalog_tried = false;
	assets_pick = -1;
	assets_previewed = -2;
	assets_kind = -1;
	assets_scroll = scroller ( );
	assets_open_folders.clear ( );
	assets_status.clear ( );
	assets_verify_at = -1;
	assets_verify_chunk = -1;
	assets_resort ( );
	show_assets ( );

	if ( remember )
		remember_recent ( path );

}

void vpk::browser::show_assets ( ) {

	if ( !binary_loaded ( ) )
		assets_alone = true;

	owner->show ( *this );

	redraw ( 2 );

}

void vpk::browser::assets_open_picked ( const wchar_t* path ) {

	base::copy_text ( path, assets_path.text, 256 );
	assets_path.length = base::text_length ( assets_path.text );
	assets_open ( path );

}

void vpk::browser::assets_capture ( const wchar_t* path, int32_t index ) {

	base::copy_text ( path, assets_path.text, 256 );
	assets_path.length = base::text_length ( assets_path.text );
	assets_open ( path );
	assets_select ( index );

}

void vpk::browser::assets_resort ( ) {

	assets::sort_entries ( assets_archive, assets_sort, assets_order );
	assets_refilter ( );

}

void vpk::browser::assets_sort_by ( assets::sort_key key ) {

	assets_sort.descending = assets_sort.key == key ? !assets_sort.descending : false;
	assets_sort.key = key;
	assets_resort ( );

}

bool vpk::browser::assets_filter_match ( const wchar_t* path ) const {

	if ( !base::has_wildcards ( assets_filter.text ) )
		return base::contains_folded ( path, assets_filter.text );

	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	return base::wildcard_folded ( path, assets_filter.text ) || base::wildcard_folded ( leaf, assets_filter.text );

}

void vpk::browser::assets_refilter ( ) {

	assets_shown.clear ( );
	assets_rows.clear ( );
	assets_filter_revision = assets_filter.revision;

	bool flat = assets_kind >= 0 || assets_filter.length > 0;
	base::list < base::text > stack;

	for ( int32_t k = 0; k < assets_order.count ( ); k++ ) {

		int32_t index = assets_order [ static_cast < size_t > ( k ) ];
		const assets::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( index ) ];

		if ( assets_kind >= 0 && static_cast < int32_t > ( entry.kind ) != assets_kind )
			continue;

		if ( assets_filter.length && !assets_filter_match ( entry.path.get ( ) ) )
			continue;

		assets_shown.push ( index );

		if ( flat ) {

			asset_row& made = assets_rows.emplace ( );

			made.entry = index;
			made.label.set ( entry.path.get ( ) );

			continue;

		}

		const wchar_t* path = entry.path.get ( );
		int32_t length = base::text_length ( path );
		int32_t depth = 0;
		int32_t start = 0;
		bool visible = true;

		for ( int32_t i = 0; i <= length; i++ ) {

			if ( i < length && path [ i ] != L'/' )
				continue;

			if ( i == length ) {

				if ( visible ) {

					asset_row& made = assets_rows.emplace ( );
					base::writer name;

					for ( int32_t c = start; c < length; c++ )
						name.add ( path [ c ] );

					made.entry = index;
					made.depth = depth;
					made.label.set ( name.text ( ) );

				}

				break;

			}

			base::writer folder;

			for ( int32_t c = 0; c < i; c++ )
				folder.add ( path [ c ] );

			bool same = depth < stack.count ( ) && base::same_text ( stack [ static_cast < size_t > ( depth ) ].get ( ), folder.text ( ) );

			bool open = false;

			for ( const base::text& item : assets_open_folders )
				open = open || base::same_text ( item.get ( ), folder.text ( ) );

			if ( !same ) {

				while ( stack.count ( ) > depth )
					stack.remove_at ( static_cast < size_t > ( stack.count ( ) - 1 ) );

				stack.push ( base::text ( folder.text ( ) ) );

				if ( visible ) {

					asset_row& made = assets_rows.emplace ( );
					base::writer name;

					for ( int32_t c = start; c < i; c++ )
						name.add ( path [ c ] );

					made.depth = depth;
					made.label.set ( name.text ( ) );
					made.folder.set ( folder.text ( ) );
					made.open = open;

				}

			}

			visible = visible && open;
			depth++;
			start = i + 1;

		}

	}

}

void vpk::browser::assets_toggle_folder ( const wchar_t* folder ) {

	for ( int32_t i = 0; i < assets_open_folders.count ( ); i++ ) {

		if ( base::same_text ( assets_open_folders [ static_cast < size_t > ( i ) ].get ( ), folder ) ) {

			assets_open_folders.remove_at ( static_cast < size_t > ( i ) );
			assets_refilter ( );

			return;

		}

	}

	assets_open_folders.push ( base::text ( folder ) );
	assets_refilter ( );

}

void vpk::browser::assets_select ( int32_t index ) {

	assets_pick = index;
	assets_previewed = index;
	assets_bytes.clear ( );
	assets_image = loader::picture ( );
	assets_has_sound = false;
	assets_lines.clear ( );
	assets_vertices = 0;
	assets_faces = 0;
	assets_text_scroll = scroller ( );
	assets_has_model = false;
	assets_skins.clear ( );
	assets_is_texture = false;
	assets_is_material = false;
	assets_sound_stop ( );
	assets_is_vsnd = false;
	assets_has_pcm = false;
	assets_seek_resume = false;
	assets_has_source = false;
	assets_has_particles = false;
	assets_tex_image = assets::texture_image ( );
	assets_tex_bgra.clear ( );

	if ( index < 0 || index >= assets_archive.entries.count ( ) )
		return;

	if ( !assets::extract_asset ( assets_archive, index, assets_bytes ) ) {

		assets_note.set ( L"That file could not be unpacked (unsupported compression or a missing part)." );

		return;

	}

	const uint8_t* data = assets_bytes.data ( );
	uint64_t size = static_cast < uint64_t > ( assets_bytes.count ( ) );

	assets_problem.set ( L"" );
	assets_load_resource ( );

	if ( assets_inspect == 0 || !assets_is_resource )
		assets_inspect = 0;

	if ( assets::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vtex_c" ) ) {

		assets_load_texture_view ( );

		return;

	}

	if ( assets::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vmdl_c" ) ) {

		assets_load_model ( index );

		return;

	}

	if ( assets::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vpcf_c" ) && assets_load_particles ( index ) )
		return;

	if ( assets::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vsnd_c" ) ) {

		assets_load_sound_view ( );

		return;

	}

	if ( assets::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vmat_c" ) ) {

		assets_load_material_view ( );

		return;

	}

	if ( assets::decode_asset_image ( data, size, assets_image ) ) {

		assets_picture_texture ( assets_image );

		return;

	}

	if ( assets_load_source_view ( index ) )
		return;

	assets_has_sound = assets::read_wav ( data, size, assets_sound );

	if ( !assets_has_sound )
		assets::mesh_wireframe ( data, size, assets_lines, assets_vertices, assets_faces );

}

void vpk::browser::assets_export ( bool everything ) {

	if ( !assets_folder.length ) {

		assets_note.set ( L"Type the folder to export into first." );

		return;

	}

	int32_t done = 0;
	int32_t first = everything ? 0 : assets_pick;
	int32_t last = everything ? assets_archive.entries.count ( ) - 1 : assets_pick;

	for ( int32_t i = first; i >= 0 && i <= last && done < assets_export_limit; i++ ) {

		base::list < uint8_t > bytes;
		base::writer path;
		const assets::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::extract_asset ( assets_archive, i, bytes ) || bytes.empty ( ) )
			continue;

		path.add ( assets_folder.text ).add ( L"\\" );

		for ( const wchar_t* at = entry.path.get ( ); *at; at++ )
			path.add ( *at == L'/' || *at == L'\\' || *at == L':' ? L'_' : *at );

		if ( files::write ( path.text ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) )
			done++;

	}

	assets_note.set ( done ? base::writer ( ).add ( L"Exported " ).number ( done ).add ( done == 1 ? L" file." : L" files." ).text ( ) : L"Nothing was exported. Check that the folder exists." );

}

void vpk::browser::assets_command ( const wchar_t* rest ) {

	const wchar_t* at = rest;

	while ( *at == L' ' )
		at++;

	const wchar_t* verb = at;

	while ( *at && *at != L' ' )
		at++;

	int32_t verb_length = static_cast < int32_t > ( at - verb );

	while ( *at == L' ' )
		at++;

	if ( verb_length == 4 && base::starts_with ( verb, 4, L"open" ) && *at ) {

		base::copy_text ( at, assets_path.text, 256 );
		assets_path.length = base::text_length ( assets_path.text );
		assets_open ( at );

	} else if ( verb_length == 6 && base::starts_with ( verb, 6, L"export" ) && *at ) {

		base::copy_text ( at, assets_folder.text, 256 );
		assets_folder.length = base::text_length ( assets_folder.text );
		assets_export ( true );

	} else
		log ( plugin::note::WARN, L"assets open <archive> or assets export <folder>" );

}