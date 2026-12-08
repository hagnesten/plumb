#include "plugins/materials/core/core.h"
#include "plugins/materials/harness/roundtrip/roundtrip.h"
#include "plugins/materials/harness/edit_all/edit_all.h"
#include "plugins/materials/harness/texture_roundtrip/texture_roundtrip.h"
#include "plugins/materials/tools/templates/templates.h"
#include "plugins/materials/tools/texture_out/texture_out.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "assets/kv3_text/kv3_text.h"

const plugin::about materials::plugin_about = { L"materials", L"Material Editor", L"Build and edit Source 2 materials: chams, weapon finishes and map surfaces, with shader parameters, textures, painting and image layers, saved as .vmat and .vmat_c.", L"1.0", L"Plumb", icons::COLOR };

const plugin::command_info materials::plugin_commands [ plugin_command_count ] = {
	{ L"Material Editor: build and edit Source 2 materials", L"Ctrl+Alt+L", 'L', icons::COLOR, true }
};

const plugin::about& materials::editor::describe ( ) const {

	return plugin_about;

}

void materials::editor::attach ( plugin::host& owner_host ) {

	bind ( owner_host, "materials" );

}

int32_t materials::editor::command_count ( ) const {

	return plugin_command_count;

}

const plugin::command_info* materials::editor::command ( int32_t index ) const {

	return index >= 0 && index < plugin_command_count ? &plugin_commands [ index ] : nullptr;

}

void materials::editor::run ( int32_t ) {

	sync ( );

	if ( !binary_loaded ( ) )
		material_alone = true;

	owner->show ( *this );
	redraw ( 2 );

}

void materials::editor::draw ( math::rect area ) {

	sync ( );
	draw_material_editor ( area );

}

bool materials::editor::alone ( ) const {

	return material_alone && !binary_loaded ( );

}

bool materials::editor::key ( uint32_t code ) {

	if ( !owner || !owner->shown ( *this ) || !material_open )
		return false;

	sync ( );

	if ( key_control && !key_alt && ( code == 'Z' || code == 'Y' ) && !owner->editing ( ) ) {

		if ( code == 'Z' && !key_shift )
			material_undo ( );
		else
			material_redo ( );

		return true;

	}

	return false;

}

bool materials::editor::script ( const wchar_t* word, const wchar_t* rest ) {

	sync ( );

	if ( base::same_text ( word, L"matopen" ) ) {

		services::archive_access* archive = archive_service ( );
		int32_t entry = archive && rest ? archive->find ( rest ) : -1;

		if ( entry >= 0 )
			open_material_entry ( entry );

		return true;

	}

	if ( base::same_text ( word, L"matsave" ) ) {

		if ( rest && *rest )
			set_field_text ( material_save_folder, rest );

		material_save ( material_save_folder.text );

		return true;

	}

	if ( base::same_text ( word, L"matnew" ) && rest ) {

		plugin::words line = { rest };
		wchar_t key_name [ 64 ] = { };
		wchar_t file_name [ 128 ] = { };

		line.next ( key_name, 64 );
		line.next ( file_name, 128 );
		material_new ( find_template ( key_name ), file_name [ 0 ] ? file_name : nullptr );

		return true;

	}

	if ( base::same_text ( word, L"matadd" ) && rest ) {

		plugin::words line = { rest };
		wchar_t name [ 128 ] = { };

		line.next ( name, 128 );

		while ( line.cursor && *line.cursor == L' ' )
			line.cursor++;

		material_add ( -1, name, line.cursor ? line.cursor : L"", base::writer ( ).add ( L"Add " ).add ( name ).text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"matundo" ) )
		return material_undo ( ) || true;

	if ( base::same_text ( word, L"matredo" ) )
		return material_redo ( ) || true;

	if ( base::same_text ( word, L"matpick" ) ) {

		param_pick = assets::material_find_row ( material_table, rest );

		return true;

	}

	if ( base::same_text ( word, L"matshader" ) && rest && *rest ) {

		material_set_item ( material_table.shader_item, rest, L"Set shader" );

		return true;

	}

	if ( base::same_text ( word, L"matset" ) && rest ) {

		plugin::words line = { rest };
		wchar_t name [ 128 ] = { };

		line.next ( name, 128 );

		while ( line.cursor && *line.cursor == L' ' )
			line.cursor++;

		int32_t row = assets::material_find_row ( material_table, name );

		if ( row >= 0 ) {

			param_pick = row;
			material_set_value ( row, line.cursor ? line.cursor : L"", base::writer ( ).add ( L"Set " ).add ( name ).text ( ) );

		}

		return true;

	}

	if ( base::same_text ( word, L"mattexture" ) && rest ) {

		plugin::words line = { rest };
		wchar_t format_name [ 32 ] = { };
		wchar_t game [ 260 ] = { };
		wchar_t param [ 128 ] = { };
		int32_t format = 0;

		line.next ( format_name, 32 );
		line.next ( game, 260 );
		line.next ( param, 128 );

		while ( line.cursor && *line.cursor == L' ' )
			line.cursor++;

		base::writer written;
		base::writer path;
		texture_written info;
		base::text problem;
		bool data = base::ends_with_folded ( format_name, L"-data" );

		if ( data )
			format_name [ base::text_length ( format_name ) - 5 ] = 0;

		if ( !texture_format_named ( format_name, format ) || !write_png_texture ( line.cursor, game, format, data, material_save_folder.text, written, info, problem ) ) {

			material_save_note = base::text ( problem.get ( ) && *problem.get ( ) ? problem.get ( ) : L"The texture could not be written." );

			return true;

		}

		texture_game_path ( game, path );
		material_save_note = base::text ( base::writer ( ).add ( L"Wrote texture " ).add ( written.text ( ) ).text ( ) );

		int32_t row = material_open && param [ 0 ] != L'-' ? assets::material_find_row ( material_table, param ) : -1;

		if ( row >= 0 ) {

			param_pick = row;
			material_set_value ( row, path.text ( ), base::writer ( ).add ( L"Set " ).add ( param ).text ( ) );

		}

		return true;

	}

	return false;

}

int32_t materials::editor::self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"materials fail " ).add ( what ).add ( L"\n" );

	};

	assets::editable_doc saved_material = material;
	assets::material_rows saved_table = material_table;
	doc_history::history saved_steps = material_steps;

	material = assets::editable_doc ( );
	material_steps.clear ( );

	assets::editable_block& block = material.blocks.emplace ( );

	block.fourcc = 0x41544144u;
	block.structured = true;
	block.tree.items.emplace ( ).kind = assets::kv3_kind::OBJECT;
	block.tree.items [ 0 ].id = block.tree.next_id++;
	block.tree.root = 0;

	assets::kv3_tree& tree = block.tree;
	int32_t shader = assets::tree_add ( tree, 0, -1, assets::kv3_kind::STRING, L"m_shaderName" );
	int32_t floats = assets::tree_add ( tree, 0, -1, assets::kv3_kind::ARRAY, L"m_floatParams" );
	int32_t vectors = assets::tree_add ( tree, 0, -1, assets::kv3_kind::ARRAY, L"m_vectorParams" );
	int32_t float_param = assets::tree_add ( tree, floats, -1, assets::kv3_kind::OBJECT, nullptr );
	int32_t vector_param = assets::tree_add ( tree, vectors, -1, assets::kv3_kind::OBJECT, nullptr );

	assets::tree_set_string ( tree, shader, L"csgo_unlitgeneric.vfx" );
	assets::tree_set_string ( tree, assets::tree_add ( tree, float_param, -1, assets::kv3_kind::STRING, L"m_name" ), L"g_flSelfIllum" );
	assets::tree_set_number ( tree, assets::tree_add ( tree, float_param, -1, assets::kv3_kind::REAL, L"m_flValue" ), 0.5 );
	assets::tree_set_string ( tree, assets::tree_add ( tree, vector_param, -1, assets::kv3_kind::STRING, L"m_name" ), L"g_vColorTint" );

	int32_t vector_value = assets::tree_add ( tree, vector_param, -1, assets::kv3_kind::ARRAY, L"m_value" );

	for ( int32_t k = 0; k < 4; k++ )
		assets::tree_set_number ( tree, assets::tree_add ( tree, vector_value, -1, assets::kv3_kind::REAL, nullptr ), 1.0 );

	base::list < char > original;
	base::list < char > undone;

	assets::kv3_write_text ( material.blocks [ 0 ].tree, original );
	material_rebuild ( );

	int32_t tint = assets::material_find_row ( material_table, L"g_vColorTint" );
	int32_t illum = assets::material_find_row ( material_table, L"g_flSelfIllum" );

	verify ( material_table.rows.count ( ) == 2 && tint >= 0 && illum >= 0 && material_table.rows [ static_cast < size_t > ( tint ) ].kind == assets::material_param_vector && base::same_text ( material_table.shader.get ( ), L"csgo_unlitgeneric.vfx" ), L"parameters are listed by kind with their shader" );

	bool set_ok = material_set_value ( tint, L"1 0 0.25 1", L"Tint" ) && material_set_value ( illum, L"2*2", L"Glow" ) && material_set_item ( material_table.shader_item, L"csgo_complex.vfx", L"Shader" );
	bool rejected = !material_set_value ( tint, L"1 x", L"Broken" ) && !material_set_value ( tint, L"1 2 3 4 5", L"Too many" );
	base::writer tint_text;

	assets::material_row_text ( material.blocks [ 0 ].tree, material_table.rows [ static_cast < size_t > ( tint ) ], tint_text );

	verify ( set_ok && rejected && material_steps.steps.count ( ) == 3 && base::same_text ( tint_text.text ( ), L"1.0000 0.0000 0.2500 1.0000" ) && base::same_text ( material_table.shader.get ( ), L"csgo_complex.vfx" ), L"vectors take several numbers, floats take sums, the shader can change, and bad input is refused" );

	base::writer negative;
	bool minus_ok = material_set_value ( tint, L"-0.5 1 0 1", L"Minus" );

	assets::material_row_text ( material.blocks [ 0 ].tree, material_table.rows [ static_cast < size_t > ( tint ) ], negative );
	minus_ok = minus_ok && base::same_text ( negative.text ( ), L"-0.5000 1.0000 0.0000 1.0000" ) && material_set_value ( tint, negative.text ( ), L"Again" );

	verify ( minus_ok, L"values shown with a minus sign can be typed back unchanged" );

	bool added = material_add ( -1, L"F_DISABLE_Z_BUFFERING", L"1", L"Add" ) && material_add ( -1, L"g_flAlpha", L"0.5", L"Add" ) && !material_add ( -1, L"mystery", L"1", L"Add" );
	int32_t flag = assets::material_find_row ( material_table, L"F_DISABLE_Z_BUFFERING" );
	int32_t alpha = assets::material_find_row ( material_table, L"g_flAlpha" );

	verify ( added && flag >= 0 && alpha >= 0 && material_table.rows [ static_cast < size_t > ( flag ) ].kind == assets::material_param_int && alpha < assets::material_find_row ( material_table, L"g_flSelfIllum" ), L"missing parameters are added by name with their kind, sorted into their list" );

	while ( material_undo ( ) ) { }

	assets::kv3_write_text ( material.blocks [ 0 ].tree, undone );

	bool same = original.count ( ) == undone.count ( );

	for ( int32_t k = 0; same && k < original.count ( ); k++ )
		same = original [ static_cast < size_t > ( k ) ] == undone [ static_cast < size_t > ( k ) ];

	verify ( same, L"undoing every material edit restores it exactly" );

	base::writer texture_notes;
	int32_t texture_failed = texture_self_test ( texture_notes );

	failed += texture_failed;
	passed += 7 - texture_failed;
	notes.add ( texture_notes.text ( ) );

	material = saved_material;
	material_table = saved_table;
	material_steps = saved_steps;

	if ( material_open )
		material_rebuild ( );

	notes.add ( L"materials: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );

	int32_t length = 0;

	for ( const wchar_t* at = notes.text ( ); *at && length < room - 1; at++ )
		report [ length++ ] = *at;

	report [ length ] = 0;

	return failed;

}

bool materials::editor::harness ( ) {

#ifdef PLUMB_HARNESS

	return owner && ( harness::material_roundtrip_mode ( *owner ) || harness::material_edit_all_mode ( *owner ) || harness::texture_roundtrip_mode ( *owner ) );

#else

	return false;

#endif

}

plugin::tool* materials::create ( uint32_t version ) {

	return version == plugin::api_version ? new editor ( ) : nullptr;

}