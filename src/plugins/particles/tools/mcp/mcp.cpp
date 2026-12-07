#include "plugins/particles/tools/mcp/mcp.h"
#include "plugins/particles/tools/edits/edits.h"
#include "plugins/particles/tools/import/import.h"
#include "plugins/particles/tools/save/save.h"
#include "plugins/particles/tools/templates/templates.h"
#include "plugins/particles/views/start/start.h"
#include "plugins/particles/views/tree/tree.h"
#include "plugins/particles/views/checks/checks.h"
#include "plugins/particles/views/viewport/viewport.h"
#include "assets/kv3_text/kv3_text.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

const plugin::mcp_tool_info particles::particle_mcp_tools [ particle_mcp_count ] = {
	{ "particle_archive", "Open a Source 2 game archive (for Counter-Strike 2: game\\csgo\\pak01_dir.vpk) so particle systems, children and textures can be read from it. Game files are never changed.", "path!:Full path to the archive" },
	{ "particle_list_systems", "List the particle systems (.vpcf) in the open archive. Filter matches part of the path.", "filter:Part of the path|limit#:Most results, default 100" },
	{ "particle_new", "Start a new effect from a template: sprite, smoke, sparks, tracer, trail, rope or explosion (a flash with spark, ember and smoke children).", "template:Template name, default sprite|name:Name for the effect and its files" },
	{ "particle_open", "Open a particle system as the effect: a game path from the open archive like particles/explosions_fx/explosion_hegrenade_brief.vpcf (children load as linked game systems), or a .vpcf or .vpcf_c file on disk.", "path!:Game path or file path" },
	{ "particle_effect", "The open effect: every system with its index, path and whether it is a linked game file, and every module numbered per system (the numbers other tools take), plus child systems with their delays.", "" },
	{ "particle_module", "One module of a system as KV3 text with every field, or the system settings with module -1.", "system#:System index, default 0|module#!:Module number from particle_effect, -1 for system settings" },
	{ "particle_text", "A whole system as the .vpcf KV3 text that particle_save writes.", "system#:System index, default 0" },
	{ "particle_set", "Set a field of a module or of the system settings. Nested fields use dots (m_InputValue.m_flLiteralValue), array parts use numbers (m_Gravity.2). Missing fields are added. Vectors and colours take several numbers separated by spaces.", "system#:System index, default 0|module#!:Module number, -1 for system settings|key!:Field path|value!:Number, true or false, text, or several numbers" },
	{ "particle_add_module", "Add a module by class name to a system, after the selected module of the same section.", "system#:System index, default 0|class!:Class like C_OP_BasicMovement (see particle_classes)" },
	{ "particle_remove_module", "Delete a module, or a child entry, from a system.", "system#:System index, default 0|module#!:Module number" },
	{ "particle_move_module", "Move a module up or down within its section.", "system#:System index, default 0|module#!:Module number|direction#!:-1 up, 1 down" },
	{ "particle_classes", "Module classes from the schema of every class used by Counter-Strike 2, with readable names, sections and help. Filter matches the name or help.", "filter:Part of the name or help|limit#:Most results, default 60" },
	{ "particle_class", "A class's fields: key, type, typical default, range and enum options.", "class!:Class name" },
	{ "particle_add_child", "Add a child system to a system. Mode new makes a blank sprite system, link points at a game system read-only, fork copies a game system and its children into the effect's folder so they can be edited.", "system#:Parent system index, default 0|mode!:new, link or fork|path:Game path for link and fork" },
	{ "particle_fork", "Copy a linked game system and its children into the effect's folder and point every reference at the copy, so it can be edited.", "system#!:Index of the linked system" },
	{ "particle_control_point", "Place a control point and choose how it moves while the effect plays: still, orbit, sway or line.", "cp#!:Control point 0 to 7|x:X|y:Y|z:Z|motion:still, orbit, sway or line" },
	{ "particle_simulate", "Run the effect for some seconds and report live particles per system, the bounds they cover, and module costs. Stop makes emitters end and end caps run at that time.", "seconds:Seconds to simulate, default 1|stop:Stop time in seconds, or -1 for none" },
	{ "particle_checks", "Every warning in the effect: systems that emit or draw nothing, missing textures or children, modules the preview does not simulate.", "" },
	{ "particle_undo", "Undo the last edit.", "" },
	{ "particle_redo", "Redo the last undone edit.", "" },
	{ "particle_history", "The edit history, with the current step marked.", "" },
	{ "particle_save", "Write every editable system as .vpcf text and compiled .vpcf_c into a folder, keeping game paths under it, or pack them into one VPK. Linked game systems are not written.", "folder!:Folder to write into|vpk:true to write one .vpk in the folder instead" },
	{ "particle_verify", "Reopen what particle_save wrote, from the .vpcf and then the .vpcf_c files, and compare every saved system with the edited effect.", "folder!:The folder given to particle_save" },
	{ "particle_preset", "Add a ready-made module set to a system: gravity, drag, fade, grow, warm or spin.", "system#:System index, default 0|preset!:gravity, drag, fade, grow, warm or spin" }
};

particles::mcp_output& particles::mcp_output::add ( const wchar_t* value ) {

	for ( const wchar_t* at = value; at && *at; at++ )
		chars.push ( *at );

	return *this;

}

particles::mcp_output& particles::mcp_output::add ( wchar_t value ) {

	chars.push ( value );

	return *this;

}

particles::mcp_output& particles::mcp_output::number ( int64_t value ) {

	return add ( base::writer ( ).number ( value ).text ( ) );

}

particles::mcp_output& particles::mcp_output::fixed ( double value, int32_t decimals ) {

	return add ( base::writer ( ).fixed ( value, decimals ).text ( ) );

}

const wchar_t* particles::mcp_output::text ( ) {

	chars.push ( 0 );
	chars.pop ( );

	return chars.data ( ) ? chars.data ( ) : L"";

}

const wchar_t* particles::mcp_text ( const plugin::mcp_argument* args, int32_t count, const wchar_t* key ) {

	for ( int32_t i = 0; i < count; i++ )
		if ( args [ i ].key && base::same_text ( args [ i ].key, key ) )
			return args [ i ].value ? args [ i ].value : L"";

	return nullptr;

}

double particles::mcp_number ( const plugin::mcp_argument* args, int32_t count, const wchar_t* key, double fallback ) {

	const wchar_t* text = mcp_text ( args, count, key );
	double value = 0.0;

	return text && *text && base::parse_real ( text, value ) ? value : fallback;

}

int32_t particles::module_item ( const assets::kv3_tree& tree, int32_t number ) {

	if ( number < 0 )
		return tree.root;

	int32_t seen = 0;

	for ( int32_t s = 0; s <= assets::schema_section_count; s++ ) {

		int32_t list = assets::tree_child ( tree, tree.root, s < assets::schema_section_count ? assets::schema_section_keys [ s ] : L"m_Children" );

		for ( int32_t i = 0; list >= 0 && i < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); i++ )
			if ( seen++ == number )
				return tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ];

	}

	return -1;

}

int32_t particles::field_path ( assets::kv3_tree& tree, int32_t from, const wchar_t* path, const wchar_t* value, bool create ) {

	int32_t at = from;
	const wchar_t* cursor = path;

	while ( cursor && *cursor && at >= 0 ) {

		wchar_t part [ 128 ] = { };
		int32_t n = 0;

		while ( *cursor && *cursor != L'.' && n < 127 )
			part [ n++ ] = *cursor++;

		if ( *cursor == L'.' )
			cursor++;

		bool last = !*cursor;
		int64_t index = 0;
		int32_t next = -1;

		if ( tree.items [ static_cast < size_t > ( at ) ].kind == assets::kv3_kind::ARRAY && base::parse_integer ( part, index ) ) {

			int32_t seen = 0;

			for ( int32_t child : tree.items [ static_cast < size_t > ( at ) ].children )
				if ( tree.items [ static_cast < size_t > ( child ) ].alive && seen++ == index )
					next = child;

		} else
			next = assets::tree_child ( tree, at, part );

		if ( next < 0 && create && last && tree.items [ static_cast < size_t > ( at ) ].kind == assets::kv3_kind::OBJECT ) {

			double number = 0.0;
			assets::kv3_kind kind = assets::kv3_kind::STRING;

			if ( base::same_text ( value, L"true" ) || base::same_text ( value, L"false" ) )
				kind = assets::kv3_kind::BOOLEAN;
			else if ( base::contains_folded ( value, L" " ) )
				kind = assets::kv3_kind::ARRAY;
			else if ( base::parse_real ( value, number ) )
				kind = assets::kv3_kind::REAL;

			next = assets::tree_add ( tree, at, -1, kind, part );

		}

		at = next;

	}

	return at;

}

int32_t particles::editor::mcp_tool_count ( ) const {

	return particle_mcp_count;

}

const plugin::mcp_tool_info* particles::editor::mcp_tool ( int32_t index ) const {

	return index >= 0 && index < particle_mcp_count ? &particle_mcp_tools [ index ] : nullptr;

}

bool particles::editor::mcp_call ( int32_t index, const plugin::mcp_argument* args, int32_t count, wchar_t* out, int32_t room ) {

	sync ( );
	editor_load_schema ( );

	if ( !editor_archive_override && editor_local_archive.ready )
		editor_archive_override = &editor_local_archive;

	editor_stage.source = archive_service ( );

	if ( !editor_open && index != 0 && index != 1 && index != 2 && index != 3 && index != 11 && index != 12 )
		editor_new_template ( 0 );

	mcp_output text;
	bool ok = true;
	int32_t system =base::clamp ( static_cast < int32_t > ( mcp_number ( args, count, L"system", 0.0 ) ), 0, base::max ( editor_effect.systems.count ( ) - 1, 0 ) );

	auto line = [ & ] ( const wchar_t* value ) {

		text.add ( value ).add ( L'\n' );

	};

	auto fail = [ & ] ( const wchar_t* why ) {

		line ( why );
		ok = false;

	};

	auto select = [ & ] ( int32_t number ) {

		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( system ) ].tree;
		int32_t item = module_item ( tree, number );

		editor_system = system;
		editor_item = item >= 0 && number >= 0 ? tree.items [ static_cast < size_t > ( item ) ].id : 0;

		return item;

	};

	auto describe_effect = [ & ] ( ) {

		text.add ( L"effect " ).add ( editor_effect.name.get ( ) ).add ( L", " ).number ( editor_effect.systems.count ( ) ).add ( L" systems" ).add ( assets::effect_dirty ( editor_effect ) ? L", unsaved edits" : L"" ).add ( L'\n' );

		for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

			const assets::effect_system& item = editor_effect.systems [ static_cast < size_t > ( s ) ];
			const assets::kv3_tree& tree = item.tree;
			int32_t number = 0;

			text.add ( L"system " ).number ( s ).add ( L"  " ).add ( item.path.get ( ) ).add ( item.linked ? L"  (linked game file, read-only)" : L"" ).add ( L'\n' );

			for ( int32_t section = 0; section <= assets::schema_section_count; section++ ) {

				int32_t list = assets::tree_child ( tree, tree.root, section < assets::schema_section_count ? assets::schema_section_keys [ section ] : L"m_Children" );

				for ( int32_t k = 0; list >= 0 && k < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++, number++ ) {

					int32_t module = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ];

					text.add ( L"  " ).number ( number ).add ( L"  " ).add ( section < assets::schema_section_count ? assets::schema_section_names [ section ] : L"child" ).add ( L"  " );

					if ( section < assets::schema_section_count ) {

						const wchar_t* name = assets::tree_string ( tree, module, L"_class" );

						text.add ( name );

						if ( assets::tree_number ( tree, module, L"m_bDisableOperator", 0.0 ) > 0.5 )
							text.add ( L"  (disabled)" );

					} else {

						text.add ( assets::tree_string ( tree, module, L"m_ChildRef" ) );

						double delay = assets::tree_number ( tree, module, L"m_flDelay", 0.0 );

						if ( delay > 0.0 )
							text.add ( L"  delay " ).fixed ( delay, 2 );

						if ( assets::tree_number ( tree, module, L"m_bEndCap", 0.0 ) > 0.5 )
							text.add ( L"  end cap" );

					}

					text.add ( L'\n' );

				}

			}

		}

	};

	switch ( index ) {

		case 0: {

			const wchar_t* path = mcp_text ( args, count, L"path" );

			if ( !path || !editor_local_archive.open ( path ) ) {

				fail ( L"That archive could not be opened." );

				break;

			}

			editor_archive_override = &editor_local_archive;
			editor_stage.source = archive_service ( );
			editor_import_archive = -1;

			int32_t systems = 0;

			for ( const assets::asset_entry& entry : editor_local_archive.files.entries )
				systems += base::ends_with_folded ( entry.path.get ( ), L".vpcf_c" ) ? 1 : 0;

			text.add ( L"Opened " ).add ( path ).add ( L": " ).number ( editor_local_archive.files.entries.count ( ) ).add ( L" files, " ).number ( systems ).add ( L" particle systems." );

			break;

		}

		case 1: {

			const wchar_t* filter = mcp_text ( args, count, L"filter" );
			int32_t limit = base::clamp ( static_cast < int32_t > ( mcp_number ( args, count, L"limit", 100.0 ) ), 1, particle_mcp_list_limit );
			int32_t shown = 0;
			int32_t matched = 0;

			if ( !archive_count ( ) ) {

				fail ( L"No archive is open. Call particle_archive first." );

				break;

			}

			for ( int32_t i = 0; i < archive_count ( ); i++ ) {

				const wchar_t* path = archive_path ( i );

				if ( !base::ends_with_folded ( path, L".vpcf_c" ) || ( filter && *filter && !base::contains_folded ( path, filter ) ) )
					continue;

				matched++;

				if ( shown < limit ) {

					base::writer game;

					game_path_of ( path, game );
					line ( game.text ( ) );
					shown++;

				}

			}

			text.number ( shown ).add ( L" shown of " ).number ( matched ).add ( L" matching systems." );

			break;

		}

		case 2: {

			const wchar_t* wanted = mcp_text ( args, count, L"template" );
			int32_t kind = 0;

			for ( int32_t k = 0; wanted && k < template_count; k++ )
				if ( base::contains_folded ( template_names [ k ], wanted ) || base::same_text ( template_files [ k ], wanted ) )
					kind = k;

			const wchar_t* name = mcp_text ( args, count, L"name" );

			editor_new_template ( kind, name && *name ? name : nullptr );
			describe_effect ( );

			break;

		}

		case 3: {

			const wchar_t* path = mcp_text ( args, count, L"path" );
			base::writer compiled;

			if ( !path || !*path ) {

				fail ( L"Give a game path or a file path." );

				break;

			}

			compiled.add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" );

			int32_t entry = archive_find ( compiled.text ( ) );
			base::writer native;

			native_path ( path, native );

			if ( entry >= 0 )
				ok = editor_open_entry ( entry );
			else
				ok = editor_open_file ( native.text ( ) );

			if ( !ok ) {

				fail ( L"That system was not found in the open archive or on disk." );

				break;

			}

			describe_effect ( );

			break;

		}

		case 4:
			describe_effect ( );
			break;

		case 5:
		case 6: {

			assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( system ) ].tree;

			if ( index == 6 ) {

				base::list < uint8_t > bytes;
				base::list < uint8_t > compiled;

				editor_system_files ( system, bytes, compiled );

				for ( uint8_t value : bytes )
					text.add ( static_cast < wchar_t > ( value ) );

				break;

			}

			int32_t item = module_item ( tree, static_cast < int32_t > ( mcp_number ( args, count, L"module", -1.0 ) ) );

			if ( item < 0 ) {

				fail ( L"No such module. particle_effect lists the numbers." );

				break;

			}

			base::list < wchar_t > written;

			assets::kv3_text_item ( tree, item, 0, written );
			written.push ( 0 );
			text.add ( written.data ( ) );

			break;

		}

		case 7: {

			int32_t number = static_cast < int32_t > ( mcp_number ( args, count, L"module", -1.0 ) );
			const wchar_t* key = mcp_text ( args, count, L"key" );
			const wchar_t* value = mcp_text ( args, count, L"value" );

			if ( editor_effect.systems [ static_cast < size_t > ( system ) ].linked ) {

				fail ( L"That system is a linked game file. Fork it with particle_fork first." );

				break;

			}

			assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( system ) ].tree;
			int32_t item = module_item ( tree, number );
			int32_t field = item >= 0 && key && value ? field_path ( tree, item, key, value, true ) : -1;

			if ( field < 0 ) {

				fail ( L"That field could not be found or added." );

				break;

			}

			assets::kv3_item& node = tree.items [ static_cast < size_t > ( field ) ];
			double number_value = 0.0;

			if ( node.kind == assets::kv3_kind::BOOLEAN )
				assets::tree_set_bool ( tree, field, base::same_text ( value, L"true" ) || base::same_text ( value, L"1" ) );
			else if ( node.kind == assets::kv3_kind::ARRAY ) {

				plugin::words parts = { value };
				base::list < int32_t > parts_held = node.children;

				for ( int32_t child : parts_held ) {

					wchar_t piece [ 64 ] = { };

					if ( !parts.next ( piece, 64 ) )
						break;

					if ( base::parse_real ( piece, number_value ) && tree.items [ static_cast < size_t > ( child ) ].alive )
						assets::tree_set_number ( tree, child, number_value );

				}

				while ( true ) {

					wchar_t piece [ 64 ] = { };

					if ( !parts.next ( piece, 64 ) || !base::parse_real ( piece, number_value ) )
						break;

					assets::tree_set_number ( tree, assets::tree_add ( tree, field, -1, assets::kv3_kind::REAL, nullptr ), number_value );

				}

			} else if ( ( node.kind == assets::kv3_kind::INTEGER || node.kind == assets::kv3_kind::REAL || node.kind == assets::kv3_kind::NONE ) && base::parse_real ( value, number_value ) )
				assets::tree_set_number ( tree, field, number_value );
			else
				assets::tree_set_string ( tree, field, value );

			select ( number );
			editor_changed ( base::writer ( ).add ( L"Set " ).add ( key ).text ( ), 0 );

			base::writer shown;

			assets::kv3_short_value ( editor_effect.systems [ static_cast < size_t > ( system ) ].tree, assets::tree_find_id ( editor_effect.systems [ static_cast < size_t > ( system ) ].tree, tree.items [ static_cast < size_t > ( field ) ].id ), shown );
			text.add ( key ).add ( L" = " ).add ( shown.text ( ) );

			break;

		}

		case 8: {

			const wchar_t* name = mcp_text ( args, count, L"class" );

			editor_system = system;
			editor_item = 0;

			if ( !name || !editor_add_module ( name ) ) {

				fail ( editor_effect.systems [ static_cast < size_t > ( system ) ].linked ? L"That system is a linked game file. Fork it first." : L"Unknown class. particle_classes lists them." );

				break;

			}

			describe_effect ( );

			break;

		}

		case 9:
		case 10: {

			int32_t number = static_cast < int32_t > ( mcp_number ( args, count, L"module", -1.0 ) );

			if ( number < 0 || select ( number ) < 0 ) {

				fail ( L"No such module." );

				break;

			}

			if ( editor_effect.systems [ static_cast < size_t > ( system ) ].linked ) {

				fail ( L"That system is a linked game file. Fork it first." );

				break;

			}

			if ( index == 9 )
				editor_delete_selected ( );
			else
				editor_move_module ( mcp_number ( args, count, L"direction", 1.0 ) < 0.0 ? -1 : 1 );

			describe_effect ( );

			break;

		}

		case 11: {

			const wchar_t* filter = mcp_text ( args, count, L"filter" );
			int32_t limit = base::clamp ( static_cast < int32_t > ( mcp_number ( args, count, L"limit", 60.0 ) ), 1, particle_mcp_list_limit );
			int32_t shown = 0;

			for ( const assets::schema_class& owner : editor_schema.classes ) {

				if ( assets::schema_section_index ( owner.section.get ( ) ) < 0 )
					continue;

				if ( filter && *filter && !base::contains_folded ( owner.name.get ( ), filter ) && !base::contains_folded ( owner.friendly.get ( ), filter ) && !base::contains_folded ( owner.help.get ( ) ? owner.help.get ( ) : L"", filter ) )
					continue;

				if ( shown++ >= limit )
					break;

				text.add ( owner.name.get ( ) ).add ( L"  (" ).add ( owner.friendly.get ( ) ).add ( L", " ).add ( owner.section.get ( ) ).add ( L", used by " ).number ( owner.uses ).add ( L" game systems)" );

				if ( owner.help.get ( ) && *owner.help.get ( ) )
					text.add ( L"  " ).add ( owner.help.get ( ) );

				text.add ( L'\n' );

			}

			if ( !shown )
				line ( L"No classes match." );

			break;

		}

		case 12: {

			const wchar_t* name = mcp_text ( args, count, L"class" );
			const assets::schema_class* owner = name ? assets::schema_find ( editor_schema, name ) : nullptr;
			const wchar_t* types [ 13 ] = { L"raw", L"bool", L"int", L"float", L"enum", L"string", L"resource", L"vector", L"color", L"float input", L"vector input", L"object", L"array" };

			if ( !owner ) {

				fail ( L"Unknown class." );

				break;

			}

			text.add ( owner->name.get ( ) ).add ( L"  " ).add ( owner->friendly.get ( ) ).add ( L"  section " ).add ( owner->section.get ( ) ).add ( L"  category " ).add ( assets::schema_category_titles [ static_cast < int32_t > ( owner->category ) ] ).add ( editor_simulated ( owner->name.get ( ), owner->section.get ( ) ) ? L"  simulated in the preview" : L"  not simulated in the preview, kept and saved as is" ).add ( L'\n' );

			if ( owner->help.get ( ) && *owner->help.get ( ) )
				line ( owner->help.get ( ) );

			for ( const assets::schema_param& param : owner->params ) {

				text.add ( L"  " ).add ( param.key.get ( ) ).add ( L"  " ).add ( types [ static_cast < int32_t > ( param.type ) ] );

				if ( !param.fallback.empty ( ) )
					text.add ( L"  typical " ).add ( param.fallback.get ( ) );

				if ( param.ranged )
					text.add ( L"  range " ).fixed ( param.low, 3 ).add ( L" to " ).fixed ( param.high, 3 );

				for ( int32_t o = 0; o < param.options.count ( ); o++ )
					text.add ( o == 0 ? L"  options " : L", " ).add ( param.options [ static_cast < size_t > ( o ) ].get ( ) );

				text.add ( L'\n' );

			}

			break;

		}

		case 13: {

			const wchar_t* mode = mcp_text ( args, count, L"mode" );
			const wchar_t* path = mcp_text ( args, count, L"path" );
			int32_t before = editor_effect.systems.count ( );

			editor_system = system;
			editor_item = 0;

			if ( mode && base::same_text ( mode, L"new" ) )
				editor_new_child ( );
			else if ( mode && path && *path ) {

				base::writer compiled;

				compiled.add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" );

				int32_t entry = archive_find ( compiled.text ( ) );

				if ( entry < 0 ) {

					fail ( L"That game system is not in the open archive." );

					break;

				}

				if ( base::same_text ( mode, L"fork" ) )
					editor_import_fork ( entry );
				else
					editor_import_link ( entry );

			} else {

				fail ( L"Mode is new, link or fork; link and fork need a path." );

				break;

			}

			if ( editor_effect.systems.count ( ) == before && !base::same_text ( mode, L"link" ) )
				fail ( L"No child was added. The parent may be a linked game file." );

			describe_effect ( );

			break;

		}

		case 14:
			if ( !editor_fork_linked ( static_cast < int32_t > ( mcp_number ( args, count, L"system", -1.0 ) ) ) )
				fail ( L"That system is not a linked game system, or it could not be read." );
			else
				describe_effect ( );
			break;

		case 15: {

			int32_t cp = base::clamp ( static_cast < int32_t > ( mcp_number ( args, count, L"cp", 0.0 ) ), 0, assets::particle_control_limit - 1 );
			const wchar_t* motion = mcp_text ( args, count, L"motion" );
			const wchar_t* axes [ 3 ] = { L"x", L"y", L"z" };

			for ( int32_t i = 0; i < 3; i++ )
				editor_control_base [ cp ] [ i ] = static_cast < float > ( mcp_number ( args, count, axes [ i ], static_cast < double > ( editor_control_base [ cp ] [ i ] ) ) );

			for ( int32_t m = 0; motion && m < static_cast < int32_t > ( assets::control_motion::COUNT ); m++ )
				if ( !base::compare_folded ( motion, editor_motion_names [ m ] ) )
					editor_control_motion [ cp ] = m;

			editor_control_tick ( );
			text.add ( L"CP " ).number ( cp ).add ( L" at " ).fixed ( editor_control_base [ cp ] [ 0 ], 1 ).add ( L" " ).fixed ( editor_control_base [ cp ] [ 1 ], 1 ).add ( L" " ).fixed ( editor_control_base [ cp ] [ 2 ], 1 ).add ( L", " ).add ( editor_motion_names [ editor_control_motion [ cp ] ] );

			break;

		}

		case 16: {

			float seconds = static_cast < float > ( base::clamp ( mcp_number ( args, count, L"seconds", 1.0 ), 0.0, 60.0 ) );
			float stop = static_cast < float > ( mcp_number ( args, count, L"stop", -1.0 ) );

			editor_stop_time = stop;
			editor_player.playing = false;
			editor_seek ( seconds );

			int32_t total = 0;
			float low [ 3 ] = { };
			float high [ 3 ] = { };

			text.add ( L"At " ).fixed ( editor_scene.time, 2 ).add ( L" s\n" );

			for ( const assets::particle_instance& instance : editor_scene.instances ) {

				base::writer label;

				if ( instance.entry >= 0 && instance.entry < editor_effect.systems.count ( ) )
					label.add ( editor_effect.systems [ static_cast < size_t > ( instance.entry ) ].path.get ( ) );

				text.add ( L"  " ).add ( label.text ( ) ).add ( L"  " ).number ( instance.particles.count ( ) ).add ( L" live" );

				if ( instance.delay >= assets::particle_never * 0.5f )
					text.add ( L"  (end cap, waits for a stop)" );
				else if ( editor_scene.time < instance.delay )
					text.add ( L"  (starts at " ).fixed ( instance.delay, 2 ).add ( L" s)" );

				text.add ( L'\n' );

				for ( const assets::particle& item : instance.particles ) {

					for ( int32_t i = 0; i < 3; i++ ) {

						low [ i ] = total ? base::min ( low [ i ], item.position [ i ] ) : item.position [ i ];
						high [ i ] = total ? base::max ( high [ i ], item.position [ i ] ) : item.position [ i ];

					}

					total++;

				}

			}

			text.add ( L"Total " ).number ( total ).add ( L" live particles" );

			if ( total )
				text.add ( L", spanning " ).fixed ( high [ 0 ] - low [ 0 ], 1 ).add ( L" x " ).fixed ( high [ 1 ] - low [ 1 ], 1 ).add ( L" x " ).fixed ( high [ 2 ] - low [ 2 ], 1 ).add ( L" units" );

			text.add ( L'\n' );

			base::writer heavy;

			editor_heaviest ( heavy );
			text.add ( heavy.text ( ) );

			break;

		}

		case 17: {

			int32_t found = 0;

			for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

				const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( s ) ].tree;
				base::writer note;

				if ( editor_system_warning ( s, note ) ) {

					text.add ( L"system " ).number ( s ).add ( L": " ).add ( note.text ( ) ).add ( L'\n' );
					found++;

				}

				int32_t number = 0;

				for ( int32_t section = 0; section <= assets::schema_section_count; section++ ) {

					int32_t list = assets::tree_child ( tree, tree.root, section < assets::schema_section_count ? assets::schema_section_keys [ section ] : L"m_Children" );

					for ( int32_t k = 0; list >= 0 && k < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++, number++ ) {

						base::writer module_note;

						if ( editor_module_warning ( tree, tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ], section < assets::schema_section_count ? section : editor_children_section, module_note ) ) {

							text.add ( L"system " ).number ( s ).add ( L" module " ).number ( number ).add ( L": " ).add ( module_note.text ( ) ).add ( L'\n' );
							found++;

						}

					}

				}

			}

			if ( !found )
				line ( L"No problems found." );

			break;

		}

		case 18:
		case 19:
			editor_go ( editor_effect.at + ( index == 18 ? -1 : 1 ) );
			text.add ( L"Now at step " ).number ( editor_effect.at ).add ( L": " ).add ( editor_effect.history [ static_cast < size_t > ( editor_effect.at ) ].label.get ( ) );
			break;

		case 20:
			for ( int32_t h = 0; h < editor_effect.history.count ( ); h++ )
				text.add ( h == editor_effect.at ? L"> " : L"  " ).number ( h ).add ( L"  " ).add ( editor_effect.history [ static_cast < size_t > ( h ) ].label.get ( ) ).add ( L'\n' );
			break;

		case 21: {

			const wchar_t* folder = mcp_text ( args, count, L"folder" );
			const wchar_t* vpk = mcp_text ( args, count, L"vpk" );

			if ( !folder || !*folder ) {

				fail ( L"Give the folder to write into." );

				break;

			}

			if ( vpk && base::same_text ( vpk, L"true" ) ) {

				base::writer path;

				path.add ( folder ).add ( L"/" ).add ( editor_effect.name.get ( ) ).add ( L".vpk" );

				base::writer native;

				native_path ( path.text ( ), native );
				ok = editor_save_vpk ( native.text ( ) );
				text.add ( ok ? L"Wrote " : L"Could not write " ).add ( native.text ( ) );

				break;

			}

			int32_t written = editor_save_folder ( folder );

			ok = written >= 0;

			if ( !ok ) {

				fail ( L"Some files could not be written." );

				break;

			}

			text.add ( L"Wrote " ).number ( written ).add ( L" files under " ).add ( folder ).add ( L":\n" );

			for ( const assets::effect_system& item : editor_effect.systems )
				if ( !item.linked )
					text.add ( L"  " ).add ( item.path.get ( ) ).add ( L" and .vpcf_c\n" );

			break;

		}

		case 22: {

			const wchar_t* folder = mcp_text ( args, count, L"folder" );

			if ( !folder || !*folder || editor_effect.systems.empty ( ) ) {

				fail ( L"Give the folder used with particle_save." );

				break;

			}

			base::writer root;

			root.add ( folder ).add ( L"/" ).add ( editor_effect.systems [ 0 ].path.get ( ) );

			base::writer root_native;

			native_path ( root.text ( ), root_native );

			base::text text_path ( root_native.text ( ) );
			base::writer compiled_path;

			compiled_path.add ( root_native.text ( ) ).add ( L"_c" );
			script ( L"editsnapshot", L"" );

			const wchar_t* paths [ 2 ] = { text_path.get ( ), compiled_path.text ( ) };
			const wchar_t* kinds [ 2 ] = { L".vpcf: ", L".vpcf_c: " };

			for ( int32_t k = 0; k < 2; k++ ) {

				if ( !editor_open_file ( paths [ k ] ) ) {

					text.add ( kinds [ k ] ).add ( L"could not open " ).add ( paths [ k ] ).add ( L'\n' );
					ok = false;

					continue;

				}

				script ( L"editcompare", L"" );
				text.add ( kinds [ k ] ).add ( editor_save_note.get ( ) ).add ( L'\n' );

				const wchar_t* note = editor_save_note.get ( );
				plugin::words numbers = { note };
				wchar_t skip [ 64 ] = { };

				numbers.next ( skip, 64 );

				int64_t same = numbers.whole ( );

				numbers.next ( skip, 64 );
				ok = ok && same == numbers.whole ( ) && same > 0;

			}

			break;

		}

		case 23: {

			const wchar_t* preset = mcp_text ( args, count, L"preset" );
			const wchar_t* names [ preset_count ] = { L"gravity", L"drag", L"fade", L"grow", L"warm", L"spin" };
			int32_t chosen = -1;

			for ( int32_t p = 0; preset && p < preset_count; p++ )
				if ( base::contains_folded ( preset, names [ p ] ) )
					chosen = p;

			editor_system = system;
			editor_item = 0;

			if ( chosen < 0 || !editor_apply_preset ( chosen ) ) {

				fail ( L"Unknown preset, or the system is a linked game file." );

				break;

			}

			describe_effect ( );

			break;

		}

		default:
			fail ( L"Unknown particle tool." );
			break;

	}

	base::copy_text ( text.text ( ), out, room );

	return ok;

}