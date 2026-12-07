#ifdef PLUMB_HARNESS

#include "host/screenshots/screenshots.h"
#include "ui/core/app/app.h"
#include "base/files/files.h"
#include "gauge/process/process.h"
#include "gauge/scan/scan.h"
#include "debugger/target/memory/memory.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"
#include "platform/keys/keys.h"
#include "platform/process/process.h"

uint32_t host::key_code ( const wchar_t* name, bool& control, bool& shift, bool& alt ) {

	control = false;
	shift = false;
	alt = false;

	while ( true ) {

		if ( name [ 0 ] == L'c' && name [ 1 ] == L't' && name [ 2 ] == L'r' && name [ 3 ] == L'l' && name [ 4 ] == L'+' ) {

			control = true;
			name += 5;

		} else if ( name [ 0 ] == L's' && name [ 1 ] == L'h' && name [ 2 ] == L'i' && name [ 3 ] == L'f' && name [ 4 ] == L't' && name [ 5 ] == L'+' ) {

			shift = true;
			name += 6;

		} else if ( name [ 0 ] == L'a' && name [ 1 ] == L'l' && name [ 2 ] == L't' && name [ 3 ] == L'+' ) {

			alt = true;
			name += 4;

		} else
			break;

	}

	const wchar_t* names [ ] = { L"left", L"right", L"up", L"down", L"escape", L"enter", L"pagedown", L"pageup", L"home", L"end", L"f1", L"f5", L"tab", L"back", L"f2", L"f7", L"f8", L"f9", L"f12", L"space", L"backslash", L"numminus", L"numplus", L"comma", L"slash" };
	const uint32_t codes [ ] = { keys::LEFT, keys::RIGHT, keys::UP, keys::DOWN, keys::ESCAPE, keys::RETURN, keys::NEXT, keys::PRIOR, keys::HOME, keys::END, keys::F1, keys::F5, keys::TAB, keys::BACK, keys::F2, keys::F7, keys::F8, keys::F9, keys::F12, keys::SPACE, keys::OEM_5, keys::SUBTRACT, keys::ADD, keys::OEM_COMMA, keys::OEM_2 };

	for ( int32_t i = 0; i < 25; i++ ) {

		if ( base::same_text ( name, names [ i ] ) )
			return codes [ i ];

	}

	if ( name [ 0 ] && !name [ 1 ] )
		return static_cast < uint32_t > ( name [ 0 ] >= L'a' && name [ 0 ] <= L'z' ? name [ 0 ] - 32 : name [ 0 ] );

	return 0;

}

bool host::capture_mode ( ) {

	const wchar_t* prefix = argument ( L"--capture" );

	if ( !prefix )
		return false;

	float width = 1440.0f;
	float height = 900.0f;
	float scale = 1.0f;
	const wchar_t* size_text = argument ( L"--size" );
	const wchar_t* scale_text = argument ( L"--scale" );
	const wchar_t* script = argument ( L"--script" );
	base::list < char > script_file;
	base::list < wchar_t > script_wide;

	if ( size_text ) {

		width = parse_float ( size_text );

		for ( const wchar_t* p = size_text; *p; p++ ) {

			if ( *p == L'x' ) {

				height = parse_float ( p + 1 );

				break;

			}

		}

	}

	if ( scale_text )
		scale = parse_float ( scale_text );

	const wchar_t* script_path = argument ( L"--script-file" );

	if ( script_path && files::read ( script_path, script_file ) ) {

		int32_t length = base::wide_from_utf8 ( script_file.data ( ), -1, nullptr, 0 );

		script_wide.resize ( static_cast < size_t > ( base::max ( length, 1 ) ) );
		script_wide [ 0 ] = 0;
		base::wide_from_utf8 ( script_file.data ( ), -1, script_wide.data ( ), length );
		script = script_wide.data ( );

	}

	render::gpu* gpu = new render::gpu ( );

	if ( !gpu->setup ( ) )
		return true;

	ui::app* app = new ui::app ( );

	platform::report_crashes ( argument ( L"--crash" ) );

	app->fixed_step = true;
	app->persist = false;
	app->settings_frozen = true;

	if ( !app->setup ( gpu, nullptr ) )
		return true;

	app->resize ( static_cast < int32_t > ( width * scale ), static_cast < int32_t > ( height * scale ), scale );

	double clock = 0.0;
	auto step = [ & ] ( int32_t frames ) {

		for ( int32_t i = 0; i < frames; i++ ) {

			clock += 1.0 / 60.0;
			app->frame ( clock );

			ui::request asked = app->take_request ( );

			if ( asked == ui::request::OPEN || asked == ui::request::COMPARE || asked == ui::request::SCRIPT )
				app->open_path_prompt ( asked );

		}

	};

	step ( 20 );

	script_reader reader = { script ? script : L"shot main" };
	wchar_t command [ 600 ];

	while ( reader.word ( command, 600 ) ) {

		if ( base::same_text ( command, L"wait" ) )
			step ( base::max ( static_cast < int32_t > ( reader.number ( ) * 60.0f + 0.5f ), 1 ) );
		else if ( base::same_text ( command, L"frames" ) )
			step ( static_cast < int32_t > ( reader.number ( ) ) );
		else if ( base::same_text ( command, L"persist" ) ) {

			app->persist = true;
			app->settings_frozen = true;

		}
		else if ( base::same_text ( command, L"library" ) ) {

			wchar_t path [ 600 ];

			reader.word ( path, 600 );
			app->library_path.set ( path );

		}
		else if ( base::same_text ( command, L"async" ) )
			app->analysis_sync = false;
		else if ( base::same_text ( command, L"discard" ) )
			app->ask_discard = true;
		else if ( base::same_text ( command, L"raw" ) ) {

			wchar_t text [ 200 ];

			reader.word ( text, 200 );

			for ( int32_t i = 0; text [ i ]; i++ ) {

				if ( text [ i ] == L'|' )
					text [ i ] = L' ';

			}

			app->load_raw ( text );
			step ( 2 );

		}
		else if ( base::same_text ( command, L"tapptr" ) ) {

			uint64_t global = static_cast < uint64_t > ( reader.number ( ) );
			uint64_t offset = static_cast < uint64_t > ( reader.number ( ) );
			uint64_t pointer = 0;

			if ( app->debug_state.image_base && debugger::read_memory ( app->debug_state.image_base + global, &pointer, 8 ) )
				app->tap_start ( pointer + offset, 4 );

			step ( 3 );

		}
		else if ( base::same_text ( command, L"traceadd" ) ) {

			uint64_t rva = static_cast < uint64_t > ( reader.number ( ) );
			wchar_t name [ 100 ];

			reader.word ( name, 100 );
			app->trace_capture ( rva, name );
			step ( 3 );

		}
		else if ( base::same_text ( command, L"callptr" ) ) {

			uint64_t global = static_cast < uint64_t > ( reader.number ( ) );
			uint64_t rva = static_cast < uint64_t > ( reader.number ( ) );
			wchar_t rest [ 100 ];
			uint64_t pointer = 0;

			reader.word ( rest, 100 );

			for ( int32_t i = 0; rest [ i ]; i++ ) {

				if ( rest [ i ] == L'|' )
					rest [ i ] = L' ';

			}

			if ( app->debug_state.image_base && debugger::read_memory ( app->debug_state.image_base + global, &pointer, 8 ) )
				app->call_capture ( rva, pointer, rest );

			step ( 3 );

		}
		else if ( base::same_text ( command, L"protocol" ) ) {

			wchar_t path [ 400 ];
			wchar_t server [ 64 ];

			reader.word ( path, 400 );
			reader.word ( server, 64 );
			app->protocol_capture ( path, server );
			step ( 3 );

		}
		else if ( base::same_text ( command, L"decrypt" ) ) {

			wchar_t path [ 400 ];
			wchar_t keys [ 400 ];

			reader.word ( path, 400 );
			reader.word ( keys, 400 );
			app->decrypt_capture ( path, keys );
			step ( 3 );

		}
		else if ( base::same_text ( command, L"assets" ) ) {

			wchar_t path [ 400 ];
			wchar_t pick [ 400 ];
			int64_t index = 0;

			reader.word ( path, 400 );
			reader.word ( pick, 400 );

			if ( base::parse_integer ( pick, index ) )
				app->assets_capture ( path, static_cast < int32_t > ( index ) );
			else
				app->assets_capture_entry ( path, pick );

			step ( 3 );

		}
		else if ( base::same_text ( command, L"skin" ) ) {

			wchar_t name [ 200 ];

			reader.word ( name, 200 );
			app->assets_capture_skin ( name );
			step ( 3 );

		}
		else if ( base::same_text ( command, L"panel" ) ) {

			app->assets_model_panel = !app->assets_model_panel;
			step ( 3 );

		}
		else if ( base::same_text ( command, L"view" ) ) {

			int32_t mode = static_cast < int32_t > ( reader.number ( ) );

			app->assets_render_mode = static_cast < render::scene_view > ( base::clamp ( mode, 0, static_cast < int32_t > ( render::scene_view::COUNT ) - 1 ) );
			step ( 3 );

		}
		else if ( base::same_text ( command, L"glb" ) ) {

			wchar_t folder [ 512 ];

			reader.word ( folder, 512 );
			base::copy_text ( folder, app->assets_folder.text, 512 );
			app->assets_folder.length = base::text_length ( app->assets_folder.text );
			app->assets_export_gltf ( );
			step ( 2 );

		}
		else if ( base::same_text ( command, L"shadows" ) ) {

			app->assets_shadows = !app->assets_shadows;
			step ( 3 );

		}
		else if ( base::same_text ( command, L"saveview" ) ) {

			app->assets_views.push ( app->assets_camera );
			step ( 3 );

		}
		else if ( base::same_text ( command, L"fly" ) ) {

			app->assets_fly = !app->assets_fly;
			app->assets_fly_clock = 0.0;
			step ( 3 );

		}
		else if ( base::same_text ( command, L"anim" ) ) {

			app->assets_anim = static_cast < int32_t > ( reader.number ( ) );
			app->assets_anim_time = static_cast < double > ( reader.number ( ) );
			app->assets_anim_playing = false;
			app->assets_anim_frame = -2;
			step ( 3 );

		}
		else if ( base::same_text ( command, L"bones" ) ) {

			app->assets_show_bones = !app->assets_show_bones;
			app->assets_overlay_revision++;
			step ( 3 );

		}
		else if ( base::same_text ( command, L"inspect" ) ) {

			app->assets_inspect = static_cast < int32_t > ( reader.number ( ) );
			step ( 3 );

		}
		else if ( base::same_text ( command, L"fullscreen" ) ) {

			app->assets_fullscreen = !app->assets_fullscreen;
			step ( 3 );

		}
		else if ( base::same_text ( command, L"editor" ) ) {

			wchar_t which [ 64 ];

			reader.word ( which, 64 );

			if ( base::same_text ( which, L"pick" ) )
				app->editor_open_entry ( app->assets_pick );
			else
				app->show_particle_editor ( );

			step ( 4 );

		}
		else if ( base::same_text ( command, L"edititem" ) ) {

			int32_t wanted = static_cast < int32_t > ( reader.number ( ) );
			const assets::kv3_tree& tree = app->editor_effect.systems [ static_cast < size_t > ( app->editor_system ) ].tree;
			int32_t seen = 0;

			app->editor_item = 0;

			for ( const assets::kv3_item& item : tree.items )
				if ( item.alive && item.kind == assets::kv3_kind::OBJECT && item.parent >= 0 && seen++ == wanted )
					app->editor_item = item.id;

			step ( 3 );

		}
		else if ( base::same_text ( command, L"editlibrary" ) ) {

			wchar_t query [ 200 ] = { };

			reader.word ( query, 200 );
			app->editor_tree_mode = 1;
			base::copy_text ( base::same_text ( query, L"-" ) ? L"" : query, app->editor_library_query.text, 256 );
			app->editor_library_query.length = base::text_length ( app->editor_library_query.text );
			app->editor_library_query.caret = app->editor_library_query.length;
			app->editor_library_query.revision++;
			step ( 3 );

		}
		else if ( base::same_text ( command, L"editadd" ) ) {

			wchar_t name [ 200 ] = { };

			reader.word ( name, 200 );
			app->editor_add_module ( name );
			step ( 3 );

		}
		else if ( base::same_text ( command, L"editenum" ) ) {

			wchar_t key [ 200 ] = { };

			reader.word ( key, 200 );

			const assets::kv3_tree& tree = app->editor_effect.systems [ static_cast < size_t > ( app->editor_system ) ].tree;
			int32_t picked = app->editor_item ? assets::tree_find_id ( tree, app->editor_item ) : tree.root;
			int32_t field = assets::tree_child ( tree, picked, key );

			app->editor_enum_open = field >= 0 ? tree.items [ static_cast < size_t > ( field ) ].id : 0;
			step ( 3 );

		}
		else if ( base::same_text ( command, L"editunset" ) ) {

			app->editor_unset_open = !app->editor_unset_open;
			step ( 3 );

		}
		else if ( base::same_text ( command, L"edithistory" ) ) {

			app->editor_history = !app->editor_history;
			step ( 3 );

		}
		else if ( base::same_text ( command, L"modules" ) ) {

			app->assets_particle_panel = !app->assets_particle_panel;
			step ( 2 );

		}
		else if ( base::same_text ( command, L"snapptr" ) ) {

			uint64_t global = static_cast < uint64_t > ( reader.number ( ) );
			int32_t length = static_cast < int32_t > ( reader.number ( ) );
			uint64_t pointer = 0;

			if ( app->debug_state.image_base && debugger::read_memory ( app->debug_state.image_base + global, &pointer, 8 ) )
				app->snap_capture ( pointer, length );

			step ( 3 );

		}
		else if ( base::same_text ( command, L"attach" ) ) {

			uint32_t id = static_cast < uint32_t > ( reader.number ( ) );

			app->gauge_attach ( id, L"target" );

			step ( 3 );

		}
		else if ( base::same_text ( command, L"idle" ) ) {

			double seconds = reader.number ( );
			wchar_t label [ 64 ];
			double end = clock + seconds;
			int32_t frames = 0;
			int32_t wakes = 0;

			reader.word ( label, 64 );

			while ( clock < end ) {

				if ( app->busy ( ) ) {

					clock += 1.0 / 60.0;
					app->frame ( clock );
					frames++;

					continue;

				}

				double wake = app->wake_after ( );

				if ( wake <= 0.0 )
					break;

				clock += wake;
				wakes++;
				app->pending = base::max ( app->pending, 1 );

			}

			clock = end;

			base::writer path;
			base::writer line;
			base::list < char > text;

			path.add ( prefix ).add ( L"_bench.txt" );
			line.add ( label ).add ( L": " ).number ( frames ).add ( L" frames, " ).number ( wakes ).add ( L" timed wakes in " ).fixed ( seconds, 0 ).add ( L" s\n" );
			files::read ( path.text ( ), text );

			for ( int32_t i = 0; i < line.size ( ); i++ )
				text.push ( static_cast < char > ( line.text ( ) [ i ] ) );

			files::write ( path.text ( ), text.data ( ), text.count ( ) );

		}
		else if ( base::same_text ( command, L"sleep" ) ) {

			base::pause ( static_cast < int32_t > ( reader.number ( ) * 1000.0f ) );
			step ( 3 );

		}
		else if ( base::same_text ( command, L"open" ) ) {

			wchar_t path [ 600 ];

			reader.word ( path, 600 );

			for ( int32_t i = 0; path [ i ]; i++ ) {

				if ( path [ i ] == L'|' )
					path [ i ] = L' ';

			}

			app->open_file ( path );
			step ( 2 );

		} else if ( base::same_text ( command, L"compare" ) ) {

			wchar_t path [ 600 ];

			reader.word ( path, 600 );
			app->compare_with ( path );
			step ( 2 );

		} else if ( base::same_text ( command, L"script" ) ) {

			wchar_t path [ 600 ];

			reader.word ( path, 600 );
			app->run_script_file ( path, nullptr );
			step ( 2 );

		} else if ( base::same_text ( command, L"diff" ) ) {

			app->open_diff ( static_cast < int32_t > ( reader.number ( ) ) );
			step ( 2 );

		} else if ( base::same_text ( command, L"theme" ) ) {

			wchar_t name [ 32 ];

			reader.word ( name, 32 );
			app->set_theme ( base::same_text ( name, L"light" ) );
			step ( 1 );

		} else if ( base::same_text ( command, L"move" ) ) {

			float x = reader.number ( );
			float y = reader.number ( );

			app->mouse_move ( x * scale, y * scale );
			step ( 1 );

		} else if ( base::same_text ( command, L"click" ) ) {

			float x = reader.number ( );
			float y = reader.number ( );

			app->mouse_move ( x * scale, y * scale );
			step ( 2 );
			app->mouse_button ( 0, true );
			step ( 1 );
			app->mouse_button ( 0, false );
			step ( 1 );

		} else if ( base::same_text ( command, L"caret" ) ) {

			app->now->code_line = static_cast < int32_t > ( reader.number ( ) ) - 1;
			app->now->code_col = static_cast < int32_t > ( reader.number ( ) );
			app->now->code_anchor = app->now->code_line;
			app->now->code_anchor_col = app->now->code_col;
			app->now->code_ranged = false;
			app->mouse_leave ( );
			step ( 2 );

		} else if ( base::same_text ( command, L"rclick" ) ) {

			float x = reader.number ( );
			float y = reader.number ( );

			app->mouse_move ( x * scale, y * scale );
			step ( 2 );
			app->mouse_button ( 1, true );
			step ( 2 );

		} else if ( base::same_text ( command, L"down" ) ) {

			app->mouse_button ( 0, true );
			step ( 1 );

		} else if ( base::same_text ( command, L"up" ) ) {

			app->mouse_button ( 0, false );
			step ( 1 );

		} else if ( base::same_text ( command, L"leave" ) ) {

			app->mouse_leave ( );
			step ( 1 );

		} else if ( base::same_text ( command, L"wheel" ) ) {

			app->mouse_wheel ( reader.number ( ), false );
			step ( 1 );

		} else if ( base::same_text ( command, L"cwheel" ) ) {

			app->mouse_wheel ( reader.number ( ), false, true );
			step ( 1 );

		} else if ( base::same_text ( command, L"key" ) ) {

			wchar_t name [ 64 ];
			bool control = false;
			bool shift = false;
			bool alt = false;

			reader.word ( name, 64 );

			uint32_t code = key_code ( name, control, shift, alt );

			if ( code )
				app->key ( code, control, shift, alt );

			step ( 1 );

		} else if ( base::same_text ( command, L"hold" ) ) {

			wchar_t name [ 64 ];
			bool control = false;
			bool shift = false;
			bool alt = false;

			reader.word ( name, 64 );

			uint32_t code = key_code ( name, control, shift, alt );
			int32_t frames = static_cast < int32_t > ( reader.number ( ) );

			if ( code ) {

				app->key ( code, control, shift, alt );
				step ( base::max ( frames, 1 ) );
				app->key_release ( code );

			}

			step ( 1 );

		} else if ( base::same_text ( command, L"type" ) ) {

			wchar_t text [ 256 ];

			reader.word ( text, 256 );

			for ( int32_t i = 0; text [ i ]; i++ ) {

				app->character ( text [ i ] == L'_' ? L' ' : text [ i ] );
				step ( 2 );

			}

		} else if ( base::same_text ( command, L"run" ) ) {

			app->run ( static_cast < ui::command > ( static_cast < int32_t > ( reader.number ( ) ) ) );
			step ( 1 );

		} else if ( base::same_text ( command, L"size" ) ) {

			width = reader.number ( );
			height = reader.number ( );
			app->resize ( static_cast < int32_t > ( width * scale ), static_cast < int32_t > ( height * scale ), scale );
			step ( 2 );

		} else if ( base::same_text ( command, L"shot" ) ) {

			wchar_t name [ 64 ];
			base::writer line;

			reader.word ( name, 64 );
			line.add ( prefix ).add ( L"_" ).add ( name ).add ( L".png" );
			gpu->save ( gpu->chrome, line.text ( ), app->tones [ static_cast < int32_t > ( ui::tone::BASE ) ], app->width, app->height );

		}

	}

	return true;

}

#endif