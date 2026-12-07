#include "plugins/particles/tools/presets/presets.h"
#include "plugins/particles/tools/edits/edits.h"
#include "plugins/particles/tools/save/save.h"
#include "plugins/particles/tools/autosave/autosave.h"
#include "assets/kv3_text/kv3_text.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t particles::presets_list ( assets::kv3_tree& tree ) {

	if ( tree.root < 0 ) {

		tree = assets::kv3_tree ( );

		assets::kv3_item& root = tree.items.emplace ( );

		root.kind = assets::kv3_kind::OBJECT;
		root.id = tree.next_id++;
		tree.root = 0;

	}

	int32_t list = assets::tree_child ( tree, tree.root, L"m_Presets" );

	if ( list < 0 )
		list = assets::tree_add ( tree, tree.root, -1, assets::kv3_kind::ARRAY, L"m_Presets" );

	return list;

}

int32_t particles::presets_entry ( const assets::kv3_tree& tree, int32_t index ) {

	int32_t list = tree.root >= 0 ? assets::tree_child ( tree, tree.root, L"m_Presets" ) : -1;

	if ( list < 0 || index < 0 )
		return -1;

	int32_t seen = 0;

	for ( int32_t entry : tree.items [ static_cast < size_t > ( list ) ].children ) {

		const assets::kv3_item& node = tree.items [ static_cast < size_t > ( entry ) ];

		if ( !node.alive || node.kind != assets::kv3_kind::OBJECT || assets::tree_child ( tree, entry, L"m_Module" ) < 0 )
			continue;

		if ( seen == index )
			return entry;

		seen++;

	}

	return -1;

}

bool particles::editor::editor_presets_file ( base::writer& out ) const {

	wchar_t folder [ autosave_path_room ] = { };

	if ( editor_headless ( ) || !platform::settings_folder ( folder, autosave_path_room ) )
		return false;

	base::writer path;

	path.add ( folder ).add ( L"\\particle-presets.kv3" );
	native_path ( path.text ( ), out );

	return true;

}

void particles::editor::editor_presets_load ( ) {

	if ( editor_presets_loaded )
		return;

	editor_presets_loaded = true;

	base::writer path;
	base::list < char > text;
	base::text problem;
	assets::kv3_tree read;

	if ( editor_presets_file ( path ) && files::read_limited ( path.text ( ), text, presets_file_room ) && text.count ( ) > 1 && assets::kv3_read_text ( reinterpret_cast < const uint8_t* > ( text.data ( ) ), static_cast < uint64_t > ( text.count ( ) ), read, problem ) )
		editor_presets = read;

	presets_list ( editor_presets );

}

void particles::editor::editor_presets_store ( ) {

	base::writer path;

	if ( !editor_presets_file ( path ) )
		return;

	base::list < char > text;
	base::list < uint8_t > bytes;

	assets::kv3_write_text ( editor_presets, text );

	for ( char value : text )
		bytes.push ( static_cast < uint8_t > ( value ) );

	write_bytes ( path.text ( ), bytes );

}

int32_t particles::editor::editor_user_preset_count ( ) {

	editor_presets_load ( );

	int32_t count = 0;

	while ( presets_entry ( editor_presets, count ) >= 0 )
		count++;

	return count;

}

const wchar_t* particles::editor::editor_user_preset_name ( int32_t index ) {

	editor_presets_load ( );

	int32_t entry = presets_entry ( editor_presets, index );

	return entry >= 0 ? assets::tree_string ( editor_presets, entry, L"m_Name" ) : L"";

}

bool particles::editor::editor_save_user_preset ( ) {

	int32_t item = editor_selected ( );

	editor_presets_load ( );

	if ( item < 0 || editor_user_preset_count ( ) >= presets_limit )
		return false;

	const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t section = section_of_list ( tree, tree.items [ static_cast < size_t > ( item ) ].parent );

	if ( section < 0 || section >= assets::schema_section_count )
		return false;

	base::writer base_name;
	base::writer name;
	int32_t number = 1;

	assets::schema_friendly ( assets::tree_string ( tree, item, L"_class" ), base_name );

	auto taken = [ & ] ( const wchar_t* candidate ) {

		for ( int32_t k = 0; k < editor_user_preset_count ( ); k++ )
			if ( base::same_text ( editor_user_preset_name ( k ), candidate ) )
				return true;

		return false;

	};

	name.add ( base_name.text ( ) );

	while ( taken ( name.text ( ) ) && number < 999 ) {

		number++;
		name.clear ( );
		name.add ( base_name.text ( ) ).add ( L' ' ).number ( number );

	}

	int32_t list = presets_list ( editor_presets );
	int32_t entry = assets::tree_add ( editor_presets, list, -1, assets::kv3_kind::OBJECT, nullptr );

	assets::tree_set_string ( editor_presets, assets::tree_add ( editor_presets, entry, -1, assets::kv3_kind::STRING, L"m_Name" ), name.text ( ) );
	assets::tree_set_string ( editor_presets, assets::tree_add ( editor_presets, entry, -1, assets::kv3_kind::STRING, L"m_Section" ), assets::schema_section_keys [ section ] );

	int32_t holder = assets::tree_add ( editor_presets, entry, -1, assets::kv3_kind::ARRAY, L"m_Module" );

	assets::tree_clone ( tree, item, editor_presets, holder, -1 );
	editor_presets_store ( );

	return true;

}

bool particles::editor::editor_apply_user_preset ( int32_t index ) {

	editor_presets_load ( );

	int32_t entry = presets_entry ( editor_presets, index );

	if ( entry < 0 || editor_read_only ( ) )
		return false;

	int32_t holder = assets::tree_child ( editor_presets, entry, L"m_Module" );
	const wchar_t* key = assets::tree_string ( editor_presets, entry, L"m_Section" );
	bool known = false;

	for ( int32_t s = 0; s < assets::schema_section_count; s++ )
		known = known || base::same_text ( assets::schema_section_keys [ s ], key );

	if ( holder < 0 || editor_presets.items [ static_cast < size_t > ( holder ) ].children.empty ( ) || !known )
		return false;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t list = assets::tree_child ( tree, tree.root, key );

	if ( list < 0 )
		list = assets::tree_add ( tree, tree.root, -1, assets::kv3_kind::ARRAY, key );

	int32_t made = assets::tree_clone ( editor_presets, editor_presets.items [ static_cast < size_t > ( holder ) ].children [ 0 ], tree, list, -1 );

	if ( made < 0 )
		return false;

	editor_item = tree.items [ static_cast < size_t > ( made ) ].id;
	editor_changed ( base::writer ( ).add ( L"Preset " ).add ( editor_user_preset_name ( index ) ).text ( ), 0 );

	return true;

}

bool particles::editor::editor_delete_user_preset ( int32_t index ) {

	editor_presets_load ( );

	int32_t entry = presets_entry ( editor_presets, index );

	if ( entry < 0 )
		return false;

	assets::tree_remove ( editor_presets, entry );
	editor_presets_store ( );

	return true;

}