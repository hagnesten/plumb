#include "plugins/materials/tools/mcp/mcp.h"
#include "plugins/materials/tools/save/save.h"
#include "plugins/materials/tools/templates/templates.h"
#include "plugins/materials/tools/texture_out/texture_out.h"
#include "plugins/shared/disk/disk.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const plugin::mcp_tool_info materials::material_mcp_tools [ material_mcp_count ] = {
	{ "material_archive", "Open a Source 2 game archive (for Counter-Strike 2: game\\csgo\\pak01_dir.vpk) so materials and their textures can be read from it. Game files are never changed.", "path!:Full path to the archive" },
	{ "material_list", "List the materials (.vmat) in the open archive with their shaders. Filter matches part of the path or the shader name.", "filter:Part of the path or shader|limit#:Most results, default 100" },
	{ "material_open", "Open a material to edit: a game path from the open archive like materials/models/weapons/customization/paints/vmats/aa_fade.vmat, or a .vmat_c file on disk.", "path!:Game path or file path" },
	{ "material_show", "The open material: its game path, shader, and every parameter with its kind and value. Textures show the texture path they point at.", "" },
	{ "material_set", "Set a parameter by name. Floats and integers take a number or a sum, vectors and colours take up to four numbers separated by spaces, textures take a texture game path.", "name!:Parameter name like g_vColorTint or g_flMetalness|value!:New value" },
	{ "material_shader", "Change the shader the material uses, for example csgo_unlitgeneric.vfx for flat chams or csgo_complex.vfx for lit surfaces.", "name!:Shader file name" },
	{ "material_rename", "Change the game path the material is saved under, so it becomes a new material instead of replacing the original.", "path!:New game path ending in .vmat" },
	{ "material_undo", "Undo the last edit.", "" },
	{ "material_redo", "Redo the last undone edit.", "" },
	{ "material_history", "The edit history, with the current step marked.", "" },
	{ "material_save", "Write the material as compiled .vmat_c into a folder, keeping its game path under it, then reload and compare.", "folder!:Folder to write into" },
	{ "material_verify", "Reopen what material_save wrote and compare every block with the edited material.", "folder!:The folder given to material_save" },
	{ "material_new", "Start a new material from a template that forks a game material and saves under materials/custom: chams_xqz (solid colour drawn through walls), chams_flat (solid colour hidden by walls), chams_glow (self-lit colour), chams_lit (shaded colour), map_surface (lit csgo_simple surface) or weapon_finish (csgo_customweapon paint). Needs an open archive.", "template!:chams_xqz, chams_flat, chams_glow, chams_lit, map_surface or weapon_finish|name:File name without extension|color:Up to four numbers for g_vColorTint, for chams" },
	{ "material_add", "Add a parameter the material does not have yet, such as a feature flag like F_DISABLE_Z_BUFFERING, or set it if it exists. The kind is guessed from the name prefix (F_, g_n and g_b integers, g_fl floats, g_v vectors) unless given.", "name!:Parameter name|value!:Number, or up to four numbers for a vector|kind:int, float or vector" },
	{ "material_texture", "Write a PNG as a compiled CS2 texture (.vtex_c) at a game path under a folder, with a full box-filtered mip chain (linear light for colour, plain values with data), then read it back. Optionally point a texture parameter of the open material at it as one undo step; the parameter must already exist.", "png!:Full path to the PNG|path!:Game path like materials/vex/vex_suit_color.vtex|folder!:Folder to write into|format:bc7 (default), rgba8888, bgra8888, dxt1 or dxt5|data:true for normal, mask or other data maps|param:Texture parameter to set, like g_tColor" }
};

int32_t materials::editor::mcp_tool_count ( ) const {

	return material_mcp_count;

}

const plugin::mcp_tool_info* materials::editor::mcp_tool ( int32_t index ) const {

	return index >= 0 && index < material_mcp_count ? &material_mcp_tools [ index ] : nullptr;

}

bool materials::editor::mcp_call ( int32_t index, const plugin::mcp_argument* args, int32_t count, wchar_t* out, int32_t room ) {

	sync ( );

	if ( !material_archive_override && material_local_archive.ready )
		material_archive_override = &material_local_archive;

	mcp_args::mcp_output text;
	bool ok = true;

	auto fail = [ & ] ( const wchar_t* why ) {

		text.add ( why ).add ( L'\n' );
		ok = false;

	};

	auto show = [ & ] ( ) {

		const assets::kv3_tree& tree = material.blocks [ static_cast < size_t > ( material_table.block ) ].tree;

		text.add ( L"material " ).add ( material.path.get ( ) ).add ( material_steps.at ? L", unsaved edits" : L"" ).add ( L'\n' );
		text.add ( L"shader " ).add ( material_table.shader.get ( ) ).add ( L'\n' );

		for ( const assets::material_row& row : material_table.rows ) {

			base::writer value;

			assets::material_row_text ( tree, row, value );
			text.add ( assets::material_section_names [ row.kind ] ).add ( L"  " ).add ( row.name.get ( ) ).add ( L" = " ).add ( value.text ( ) ).add ( L'\n' );

		}

	};

	if ( index >= 3 && index != 9 && index != 12 && index != 14 && !material_open ) {

		fail ( L"No material is open. Call material_open first." );
		base::copy_text ( text.text ( ), out, room );

		return false;

	}

	switch ( index ) {

		case 0: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );

			if ( !path || !material_local_archive.open ( path ) ) {

				fail ( L"That archive could not be opened." );

				break;

			}

			material_archive_override = &material_local_archive;

			int32_t found = 0;

			for ( const assets::asset_entry& entry : material_local_archive.files.entries )
				found += base::ends_with_folded ( entry.path.get ( ), L".vmat_c" ) ? 1 : 0;

			text.add ( L"Opened " ).add ( path ).add ( L": " ).number ( material_local_archive.files.entries.count ( ) ).add ( L" files, " ).number ( found ).add ( L" materials." );

			break;

		}

		case 1: {

			services::archive_access* archive = archive_service ( );
			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );
			int32_t limit = base::clamp ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"limit", 100.0 ) ), 1, material_mcp_list_limit );
			int32_t shown = 0;
			int32_t matched = 0;

			if ( !archive || !archive->archive ( ) ) {

				fail ( L"No archive is open. Call material_archive first." );

				break;

			}

			const assets::asset_archive& files = *archive->archive ( );

			for ( int32_t i = 0; i < files.entries.count ( ) && shown < limit; i++ ) {

				const wchar_t* path = files.entries [ static_cast < size_t > ( i ) ].path.get ( );

				if ( !base::ends_with_folded ( path, L".vmat_c" ) )
					continue;

				bool path_match = !filter || !*filter || base::contains_folded ( path, filter );
				assets::material_info info;
				base::list < uint8_t > bytes;

				if ( !path_match && !( archive->extract ( i, bytes ) && assets::read_material ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) && base::contains_folded ( info.shader.get ( ), filter ) ) )
					continue;

				matched++;

				if ( !info.shader.get ( ) && archive->extract ( i, bytes ) )
					assets::read_material ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info );

				text.add ( path ).add ( L"  " ).add ( info.shader.get ( ) ? info.shader.get ( ) : L"" ).add ( L'\n' );
				shown++;

			}

			text.add ( L"listed " ).number ( shown ).add ( shown >= limit ? L" (limit reached)" : L"" );

			break;

		}

		case 2: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );
			services::archive_access* archive = archive_service ( );
			base::writer compiled;
			int32_t entry = -1;

			if ( !path || !*path ) {

				fail ( L"Give a path." );

				break;

			}

			compiled.add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" );

			if ( archive && archive->archive ( ) )
				entry = archive->find ( compiled.text ( ) );

			bool opened = false;

			if ( entry >= 0 )
				opened = open_material_entry ( entry );
			else {

				base::list < uint8_t > bytes;
				const wchar_t* game = disk::game_path_start ( path );

				if ( disk::read_bytes_from_disk ( path, bytes ) )
					opened = open_material_bytes ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), game ? game : path );

			}

			if ( !opened ) {

				fail ( material_problem.get ( ) && *material_problem.get ( ) ? material_problem.get ( ) : L"That material could not be found in the archive or on disk." );

				break;

			}

			show ( );

			break;

		}

		case 3: show ( ); break;

		case 4: {

			const wchar_t* name = mcp_args::mcp_text ( args, count, L"name" );
			const wchar_t* value = mcp_args::mcp_text ( args, count, L"value" );
			int32_t row = assets::material_find_row ( material_table, name );

			if ( row < 0 ) {

				fail ( L"The material has no parameter with that name. material_show lists them." );

				break;

			}

			if ( !material_set_value ( row, value ? value : L"", base::writer ( ).add ( L"Set " ).add ( name ).text ( ) ) ) {

				fail ( L"That value does not fit the parameter. Vectors take up to four numbers, numbers take a number or a sum." );

				break;

			}

			base::writer now;

			assets::material_row_text ( material.blocks [ static_cast < size_t > ( material_table.block ) ].tree, material_table.rows [ static_cast < size_t > ( row ) ], now );
			text.add ( name ).add ( L" = " ).add ( now.text ( ) );

			break;

		}

		case 5: {

			const wchar_t* name = mcp_args::mcp_text ( args, count, L"name" );

			if ( material_table.shader_item < 0 || !name || !*name || !material_set_item ( material_table.shader_item, name, L"Set shader" ) ) {

				fail ( L"The shader could not be set." );

				break;

			}

			text.add ( L"shader " ).add ( material_table.shader.get ( ) );

			break;

		}

		case 6: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );

			if ( !path || !base::ends_with_folded ( path, L".vmat" ) ) {

				fail ( L"Give a game path ending in .vmat." );

				break;

			}

			if ( material_table.name_item >= 0 )
				material_set_item ( material_table.name_item, path, L"Rename" );

			material.path = base::text ( base::writer ( ).add ( path ).add ( L"_c" ).text ( ) );
			build_preview_sphere ( material.path.get ( ), preview_mesh );
			preview_mesh_revision++;
			material_rebuild ( );
			text.add ( L"material " ).add ( material.path.get ( ) );

			break;

		}

		case 7: text.add ( material_undo ( ) ? L"Undone." : L"Nothing to undo." ); break;

		case 8: text.add ( material_redo ( ) ? L"Redone." : L"Nothing to redo." ); break;

		case 9: {

			text.add ( material_steps.at == 0 ? L"> " : L"  " ).add ( L"Opened\n" );

			for ( int32_t k = 0; k < material_steps.steps.count ( ); k++ )
				text.add ( k + 1 == material_steps.at ? L"> " : L"  " ).add ( material_steps.steps [ static_cast < size_t > ( k ) ].label.get ( ) ).add ( L'\n' );

			break;

		}

		case 10:
		case 11: {

			const wchar_t* folder = mcp_args::mcp_text ( args, count, L"folder" );
			base::writer path;
			assets::editable_compare compared;

			if ( !folder || !material_output_path ( folder, material.path.get ( ), path ) ) {

				fail ( L"Give a folder." );

				break;

			}

			if ( index == 10 && !save_material_to ( material, path.text ( ) ) ) {

				fail ( L"The file could not be written." );

				break;

			}

			bool same = verify_saved_material ( material, path.text ( ), compared );

			text.add ( index == 10 ? L"Wrote " : L"Checked " ).add ( path.text ( ) ).add ( L'\n' );
			text.add ( same ? L"Reloaded identically: " : L"Differs after reload: " ).number ( compared.blocks ).add ( L" blocks, " ).number ( compared.differing ).add ( L" differing." );
			ok = same;

			break;

		}

		case 12: {

			int32_t made = find_template ( mcp_args::mcp_text ( args, count, L"template" ) );
			const wchar_t* color = mcp_args::mcp_text ( args, count, L"color" );

			if ( made < 0 ) {

				fail ( L"Unknown template. Use chams_xqz, chams_flat, chams_glow, chams_lit, map_surface or weapon_finish." );

				break;

			}

			if ( !material_new ( made, mcp_args::mcp_text ( args, count, L"name" ) ) ) {

				fail ( material_problem.get ( ) );

				break;

			}

			if ( color && *color && !material_set_value ( assets::material_find_row ( material_table, L"g_vColorTint" ), color, L"Set g_vColorTint" ) ) {

				fail ( L"The colour could not be set; this template has no g_vColorTint or the numbers are wrong." );

				break;

			}

			show ( );

			break;

		}

		case 13: {

			const wchar_t* name = mcp_args::mcp_text ( args, count, L"name" );
			const wchar_t* value = mcp_args::mcp_text ( args, count, L"value" );
			const wchar_t* kind_text = mcp_args::mcp_text ( args, count, L"kind" );
			int32_t kind = -1;

			if ( kind_text && *kind_text )
				kind = base::same_text ( kind_text, L"int" ) ? assets::material_param_int : ( base::same_text ( kind_text, L"float" ) ? assets::material_param_float : ( base::same_text ( kind_text, L"vector" ) ? assets::material_param_vector : -2 ) );

			if ( kind == -2 || !name || !*name || !material_add ( kind, name, value ? value : L"", base::writer ( ).add ( L"Add " ).add ( name ).text ( ) ) ) {

				fail ( L"The parameter could not be added. Give a kind of int, float or vector when the name has no F_, g_n, g_b, g_fl or g_v prefix, and numbers that fit it." );

				break;

			}

			base::writer now;
			int32_t row = assets::material_find_row ( material_table, name );

			assets::material_row_text ( material.blocks [ static_cast < size_t > ( material_table.block ) ].tree, material_table.rows [ static_cast < size_t > ( row ) ], now );
			text.add ( assets::material_section_names [ material_table.rows [ static_cast < size_t > ( row ) ].kind ] ).add ( L"  " ).add ( name ).add ( L" = " ).add ( now.text ( ) );

			break;

		}

		case 14: {

			const wchar_t* param = mcp_args::mcp_text ( args, count, L"param" );
			const wchar_t* data = mcp_args::mcp_text ( args, count, L"data" );
			int32_t format = 0;
			int32_t row = -1;

			if ( !texture_format_named ( mcp_args::mcp_text ( args, count, L"format" ), format ) ) {

				fail ( L"Unknown format. Use bc7, rgba8888, bgra8888, dxt1 or dxt5." );

				break;

			}

			if ( param && *param ) {

				row = material_open ? assets::material_find_row ( material_table, param ) : -1;

				if ( row < 0 ) {

					fail ( material_open ? L"The open material has no parameter with that name; adding texture parameters is not supported, so pick one material_show lists." : L"No material is open to set the parameter on. Call material_open first, or leave out param." );

					break;

				}

			}

			base::writer written;
			base::writer game;
			texture_written info;
			base::text problem;

			if ( !write_png_texture ( mcp_args::mcp_text ( args, count, L"png" ), mcp_args::mcp_text ( args, count, L"path" ), format, data && ( base::same_text ( data, L"true" ) || base::same_text ( data, L"yes" ) || base::same_text ( data, L"1" ) ), mcp_args::mcp_text ( args, count, L"folder" ), written, info, problem ) ) {

				fail ( problem.get ( ) && *problem.get ( ) ? problem.get ( ) : L"The texture could not be written." );

				break;

			}

			texture_game_path ( mcp_args::mcp_text ( args, count, L"path" ), game );
			text.add ( L"Wrote " ).add ( written.text ( ) ).add ( L'\n' );
			text.add ( assets::texture_format_name ( info.format ) ).add ( L" " ).number ( info.width ).add ( L"x" ).number ( info.height ).add ( L", " ).number ( info.mips ).add ( L" mips, " ).number ( info.bytes ).add ( L" bytes, read back at " ).fixed ( info.psnr, 2 ).add ( L" dB PSNR" ).add ( info.psnr >= assets::vtex_psnr_identical ? L" (identical)" : L"" ).add ( L'\n' );

			if ( row >= 0 ) {

				if ( !material_set_value ( row, game.text ( ), base::writer ( ).add ( L"Set " ).add ( param ).text ( ) ) ) {

					fail ( L"The texture was written but the parameter could not be set." );

					break;

				}

				text.add ( param ).add ( L" = " ).add ( game.text ( ) );

			}

			break;

		}

		default: fail ( L"Unknown tool." ); break;

	}

	base::copy_text ( text.text ( ), out, room );

	return ok;

}