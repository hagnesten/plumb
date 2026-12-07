#include "plugins/particles/views/viewport/viewport.h"
#include "plugins/particles/views/tree/tree.h"
#include "plugins/particles/tools/document/document.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

const wchar_t* const particles::editor_motion_names [ static_cast < int32_t > ( assets::control_motion::COUNT ) ] = { L"Still", L"Orbit", L"Sway", L"Line" };

const wchar_t* const particles::editor_overlay_names [ editor_overlay_count ] = { L"Overlay", L"Velocity", L"Bounds", L"Age", L"Ids" };

const wchar_t* const particles::editor_stand_in_names [ editor_stand_in_count ] = { L"Stand-in", L"AK-47", L"AWP", L"Knife" };

const wchar_t* const particles::editor_stand_in_paths [ editor_stand_in_count ] = { L"", L"weapons/models/ak47/weapon_rif_ak47.vmdl", L"weapons/models/awp/weapon_snip_awp.vmdl", L"weapons/models/knife/knife_default_ct/weapon_knife_default_ct.vmdl" };

render::color particles::editor::editor_backdrop_color ( ) const {

	if ( editor_backdrop == 1 )
		return render::color ( 0.085f, 0.09f, 0.1f );

	if ( editor_backdrop == 2 )
		return render::color ( 0.42f, 0.43f, 0.45f );

	if ( editor_backdrop == 3 )
		return render::color ( 0.93f, 0.93f, 0.94f );

	return ink ( tone::SUNKEN );

}

float particles::editor::editor_grid_step ( ) const {

	float step = 1.0f;

	while ( step * 10.0f <= editor_camera.distance * 0.25f )
		step *= 10.0f;

	return step;

}

void particles::editor::editor_set_stand_in ( int32_t index ) {

	editor_stand_in = base::clamp ( index, 0, editor_stand_in_count - 1 );
	editor_stage.stand_in.set ( editor_stand_in_paths [ editor_stand_in ] );
	editor_stage.stand_in_control = editor_control_pick;

	if ( editor_stand_in && editor_stage.model ( editor_stand_in_paths [ editor_stand_in ] ) < 0 )
		editor_note = base::text ( L"That model is not in the open archive; open pak01_dir.vpk in the VPK Browser" );

	redraw ( 2 );

}

void particles::source_to_render ( const float* source, float* out ) {

	out [ 0 ] = source [ 0 ];
	out [ 1 ] = source [ 2 ];
	out [ 2 ] = -source [ 1 ];

}

void particles::render_to_source ( const float* render_point, float* out ) {

	out [ 0 ] = render_point [ 0 ];
	out [ 1 ] = -render_point [ 2 ];
	out [ 2 ] = render_point [ 1 ];

}

void particles::overlay_line ( base::list < float >& lines, const float* a, const float* b, render::color tint ) {

	const float* points [ 2 ] = { a, b };

	for ( const float* point : points ) {

		lines.push ( point [ 0 ] );
		lines.push ( point [ 1 ] );
		lines.push ( point [ 2 ] );
		lines.push ( tint.r );
		lines.push ( tint.g );
		lines.push ( tint.b );
		lines.push ( 0.0f );
		lines.push ( 0.0f );

	}

}

float particles::editor::editor_module_cost ( int32_t system, int32_t item ) const {

	if ( system < 0 || system >= editor_effect.systems.count ( ) )
		return -1.0f;

	const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( system ) ].tree;

	if ( item < 0 || item >= tree.items.count ( ) )
		return -1.0f;

	int32_t list = tree.items [ static_cast < size_t > ( item ) ].parent;
	const wchar_t* key = list >= 0 && tree.items [ static_cast < size_t > ( list ) ].keyed ? tree.items [ static_cast < size_t > ( list ) ].key.get ( ) : L"";
	bool initializer = base::same_text ( key, L"m_Initializers" );
	bool operation = base::same_text ( key, L"m_Operators" );

	if ( !initializer && !operation )
		return -1.0f;

	int32_t index = assets::tree_position ( tree, item );
	float total = 0.0f;
	bool found = false;

	for ( const assets::particle_instance& instance : editor_scene.instances ) {

		const base::list < float >& costs = initializer ? instance.init_cost : instance.op_cost;

		if ( instance.entry != system || index < 0 || index >= costs.count ( ) )
			continue;

		total += costs [ static_cast < size_t > ( index ) ];
		found = true;

	}

	return found ? total : -1.0f;

}

void particles::editor::editor_heaviest ( base::writer& out ) const {

	float best = 0.0f;
	base::text name;

	for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( s ) ].tree;
		const wchar_t* keys [ 2 ] = { L"m_Initializers", L"m_Operators" };

		for ( const wchar_t* key : keys ) {

			int32_t list = assets::tree_child ( tree, tree.root, key );

			for ( int32_t k = 0; list >= 0 && k < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++ ) {

				int32_t item = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ];
				float cost = editor_module_cost ( s, item );

				if ( cost > best ) {

					base::writer friendly;

					assets::schema_friendly ( assets::tree_string ( tree, item, L"_class" ), friendly );
					best = cost;
					name.set ( friendly.text ( ) );

				}

			}

		}

	}

	if ( best > 0.0f )
		out.add ( L"  \x00B7  heaviest " ).add ( name.get ( ) ).add ( L" " ).fixed ( best * 1000000.0f, best < 0.00001f ? 2 : 1 ).add ( L" \x00B5s" );

}

uint64_t particles::editor::editor_controls_used ( ) const {

	uint64_t mask = 1;

	for ( const assets::particle_entry& entry : editor_scene.entries ) {

		const base::list < assets::particle_op >* lists [ 3 ] = { &entry.system.emitters, &entry.system.initializers, &entry.system.operators };

		for ( const base::list < assets::particle_op >* list : lists )
			for ( const assets::particle_op& op : *list )
				mask |= 1ull << op.control;

	}

	return mask;

}

void particles::editor::editor_control_tick ( ) {

	for ( int32_t cp = 0; cp < assets::particle_control_limit; cp++ ) {

		editor_scene.control_motion [ cp ] = editor_control_motion [ cp ];

		for ( int32_t i = 0; i < 3; i++ )
			editor_scene.control_base [ cp ] [ i ] = editor_control_base [ cp ] [ i ];

	}

	editor_scene.stop_time = editor_stop_time;

	if ( preview_frame.eye [ 0 ] != 0.0f || preview_frame.eye [ 1 ] != 0.0f || preview_frame.eye [ 2 ] != 0.0f )
		render_to_source ( preview_frame.eye, editor_scene.viewer );

	assets::move_controls ( editor_scene );

}

bool particles::editor::editor_project ( const float* point, math::rect view, math::vec2& out ) const {

	const float* m = preview_frame.matrix;
	float x = point [ 0 ] * m [ 0 ] + point [ 1 ] * m [ 4 ] + point [ 2 ] * m [ 8 ] + m [ 12 ];
	float y = point [ 0 ] * m [ 1 ] + point [ 1 ] * m [ 5 ] + point [ 2 ] * m [ 9 ] + m [ 13 ];
	float w = point [ 0 ] * m [ 3 ] + point [ 1 ] * m [ 7 ] + point [ 2 ] * m [ 11 ] + m [ 15 ];

	if ( w <= 1e-4f )
		return false;

	out = math::vec2 ( view.x + ( x / w * 0.5f + 0.5f ) * view.w, view.y + ( 0.5f - y / w * 0.5f ) * view.h );

	return true;

}

int32_t particles::editor::editor_gizmo_vector ( int32_t& cp ) const {

	cp = 0;

	if ( !editor_item || editor_system < 0 || editor_system >= editor_effect.systems.count ( ) || editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked )
		return -1;

	const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t item = assets::tree_find_id ( tree, editor_item );

	if ( item < 0 || tree.items [ static_cast < size_t > ( item ) ].kind != assets::kv3_kind::OBJECT )
		return -1;

	int32_t transform = assets::tree_child ( tree, item, L"m_TransformInput" );

	cp = transform >= 0 ? static_cast < int32_t > ( assets::tree_number ( tree, transform, L"m_nControlPoint", 0.0 ) ) : static_cast < int32_t > ( assets::tree_number ( tree, item, L"m_nControlPointNumber", 0.0 ) );
	cp = base::clamp ( cp, 0, assets::particle_control_limit - 1 );

	for ( int32_t child : tree.items [ static_cast < size_t > ( item ) ].children ) {

		const assets::kv3_item& node = tree.items [ static_cast < size_t > ( child ) ];

		if ( !node.alive || !node.keyed || node.kind != assets::kv3_kind::ARRAY || node.children.count ( ) != 3 )
			continue;

		if ( !base::contains_folded ( node.key.get ( ), L"offset" ) && !base::contains_folded ( node.key.get ( ), L"position" ) && !base::contains_folded ( node.key.get ( ), L"origin" ) )
			continue;

		bool numbers = true;

		for ( int32_t part : node.children )
			numbers = numbers && ( tree.items [ static_cast < size_t > ( part ) ].kind == assets::kv3_kind::REAL || tree.items [ static_cast < size_t > ( part ) ].kind == assets::kv3_kind::INTEGER );

		if ( numbers )
			return child;

	}

	return -1;

}

bool particles::editor::editor_gizmo_point ( math::rect view, math::vec2& screen, math::vec2& anchor ) const {

	int32_t cp = 0;
	int32_t vector = editor_gizmo_vector ( cp );

	if ( vector < 0 )
		return false;

	const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	float source [ 3 ] = { };
	float point [ 3 ] = { };
	float base_point [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		const assets::kv3_item& part = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( vector ) ].children [ static_cast < size_t > ( i ) ] ) ];

		source [ i ] = editor_scene.control [ cp ] [ i ] + static_cast < float > ( part.kind == assets::kv3_kind::REAL ? part.real : static_cast < double > ( part.integer ) );

	}

	source_to_render ( source, point );
	source_to_render ( editor_scene.control [ cp ], base_point );

	return editor_project ( point, view, screen ) && editor_project ( base_point, view, anchor );

}

bool particles::editor::editor_gizmo_move ( const float* moved ) {

	int32_t cp = 0;
	int32_t vector = editor_gizmo_vector ( cp );

	if ( vector < 0 )
		return false;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	uint32_t id = tree.items [ static_cast < size_t > ( vector ) ].id;
	base::writer label;

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t part = tree.items [ static_cast < size_t > ( vector ) ].children [ static_cast < size_t > ( i ) ];
		double value = tree.items [ static_cast < size_t > ( part ) ].kind == assets::kv3_kind::REAL ? tree.items [ static_cast < size_t > ( part ) ].real : static_cast < double > ( tree.items [ static_cast < size_t > ( part ) ].integer );

		tree.items [ static_cast < size_t > ( part ) ].kind = assets::kv3_kind::REAL;
		assets::tree_set_number ( tree, part, value + static_cast < double > ( moved [ i ] ) );

	}

	assets::schema_label ( tree.items [ static_cast < size_t > ( vector ) ].key.get ( ), label );
	editor_changed ( base::writer ( ).add ( L"Move " ).add ( label.text ( ) ).text ( ), editor_merge_base ^ id );

	return true;

}

void particles::editor::editor_shape_lines ( base::list < float >& lines, render::color tint ) const {

	if ( !editor_item || editor_system < 0 || editor_system >= editor_effect.systems.count ( ) )
		return;

	const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t item = assets::tree_find_id ( tree, editor_item );

	if ( item < 0 )
		return;

	const wchar_t* name = assets::tree_string ( tree, item, L"_class" );
	int32_t transform = assets::tree_child ( tree, item, L"m_TransformInput" );
	int32_t cp = transform >= 0 ? static_cast < int32_t > ( assets::tree_number ( tree, transform, L"m_nControlPoint", 0.0 ) ) : static_cast < int32_t > ( assets::tree_number ( tree, item, L"m_nControlPointNumber", 0.0 ) );
	float center [ 3 ] = { };

	cp = base::clamp ( cp, 0, assets::particle_control_limit - 1 );

	for ( int32_t i = 0; i < 3; i++ )
		center [ i ] = editor_scene.control [ cp ] [ i ];

	auto ring = [ & ] ( float radius, int32_t axis ) {

		for ( int32_t s = 0; s < editor_ring_segments; s++ ) {

			float points [ 2 ] [ 3 ] = { };

			for ( int32_t end = 0; end < 2; end++ ) {

				float angle = static_cast < float > ( s + end ) / static_cast < float > ( editor_ring_segments ) * 6.2831853f;
				float source [ 3 ] = { center [ 0 ], center [ 1 ], center [ 2 ] };
				int32_t first = axis == 0 ? 1 : 0;
				int32_t second = axis == 2 ? 1 : 2;

				source [ first ] += radius * math::cos ( angle );
				source [ second ] += radius * math::sin ( angle );
				source_to_render ( source, points [ end ] );

			}

			overlay_line ( lines, points [ 0 ], points [ 1 ], tint );

		}

	};

	if ( base::contains_folded ( name, L"CreateWithinSphere" ) || base::contains_folded ( name, L"CreateWithinCapsule" ) ) {

		float low = static_cast < float > ( assets::tree_number ( tree, item, L"m_fRadiusMin", 0.0 ) );
		float high = static_cast < float > ( assets::tree_number ( tree, item, L"m_fRadiusMax", 0.0 ) );

		for ( int32_t axis = 0; axis < 3; axis++ ) {

			ring ( base::max ( high, 0.5f ), axis );

			if ( low > 0.01f )
				ring ( low, axis );

		}

	} else if ( base::contains_folded ( name, L"RingWave" ) || base::contains_folded ( name, L"CreateInEpitrochoid" ) ) {

		float radius = static_cast < float > ( assets::tree_number ( tree, item, L"m_flInitialRadius", 10.0 ) );

		ring ( base::max ( radius, 0.5f ), 2 );

	} else if ( base::contains_folded ( name, L"CreateWithinBox" ) ) {

		int32_t low_item = assets::tree_child ( tree, item, L"m_vecMin" );
		int32_t high_item = assets::tree_child ( tree, item, L"m_vecMax" );
		float low [ 3 ] = { };
		float high [ 3 ] = { };

		for ( int32_t i = 0; i < 3; i++ ) {

			if ( low_item >= 0 && i < tree.items [ static_cast < size_t > ( low_item ) ].children.count ( ) )
				low [ i ] = static_cast < float > ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( low_item ) ].children [ static_cast < size_t > ( i ) ] ) ].real );

			if ( high_item >= 0 && i < tree.items [ static_cast < size_t > ( high_item ) ].children.count ( ) )
				high [ i ] = static_cast < float > ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( high_item ) ].children [ static_cast < size_t > ( i ) ] ) ].real );

		}

		for ( int32_t edge = 0; edge < 12; edge++ ) {

			int32_t axis = edge / 4;
			int32_t corner = edge % 4;
			float a [ 3 ] = { };
			float b [ 3 ] = { };
			float ra [ 3 ] = { };
			float rb [ 3 ] = { };
			int32_t other_a = ( axis + 1 ) % 3;
			int32_t other_b = ( axis + 2 ) % 3;

			a [ axis ] = low [ axis ];
			b [ axis ] = high [ axis ];
			a [ other_a ] = b [ other_a ] = ( corner & 1 ) ? high [ other_a ] : low [ other_a ];
			a [ other_b ] = b [ other_b ] = ( corner & 2 ) ? high [ other_b ] : low [ other_b ];

			for ( int32_t i = 0; i < 3; i++ ) {

				a [ i ] += center [ i ];
				b [ i ] += center [ i ];

			}

			source_to_render ( a, ra );
			source_to_render ( b, rb );
			overlay_line ( lines, ra, rb, tint );

		}

	}

}

void particles::editor::editor_build_overlay ( ) {

	base::list < float >& lines = editor_stage.overlay;

	lines.clear ( );

	if ( editor_exporting )
		return;

	if ( editor_grid ) {

		float step = editor_grid_step ( );
		float half = step * static_cast < float > ( editor_grid_lines ) * 0.5f;
		float origin_x = static_cast < float > ( static_cast < int64_t > ( editor_camera.center [ 0 ] / step ) ) * step;
		float origin_z = static_cast < float > ( static_cast < int64_t > ( editor_camera.center [ 2 ] / step ) ) * step;
		render::color line = ink ( tone::LINE_STRONG );
		render::color axis_x ( 0.78f, 0.32f, 0.3f );
		render::color axis_y ( 0.36f, 0.66f, 0.36f );

		for ( int32_t k = 0; k <= editor_grid_lines; k++ ) {

			float offset = -half + static_cast < float > ( k ) * step;
			float x = origin_x + offset;
			float z = origin_z + offset;
			float a [ 3 ] = { x, 0.0f, origin_z - half };
			float b [ 3 ] = { x, 0.0f, origin_z + half };
			float c [ 3 ] = { origin_x - half, 0.0f, z };
			float d [ 3 ] = { origin_x + half, 0.0f, z };

			overlay_line ( lines, a, b, math::abs ( x ) < step * 0.01f ? axis_y : line );
			overlay_line ( lines, c, d, math::abs ( z ) < step * 0.01f ? axis_x : line );

		}

	}

	uint64_t used = editor_controls_used ( );
	float arm = editor_camera.distance * 0.04f;

	for ( int32_t cp = 0; cp < assets::particle_control_limit; cp++ ) {

		if ( !( used & ( 1ull << cp ) ) )
			continue;

		float center [ 3 ] = { };

		source_to_render ( editor_scene.control [ cp ], center );

		for ( int32_t axis = 0; axis < 3; axis++ ) {

			float a [ 3 ] = { center [ 0 ], center [ 1 ], center [ 2 ] };
			float b [ 3 ] = { center [ 0 ], center [ 1 ], center [ 2 ] };
			render::color tint = axis == 0 ? render::color ( 0.9f, 0.35f, 0.3f ) : ( axis == 1 ? render::color ( 0.35f, 0.55f, 0.95f ) : render::color ( 0.4f, 0.8f, 0.4f ) );

			b [ axis ] += arm;
			overlay_line ( lines, a, b, tint );

		}

	}

	editor_shape_lines ( lines, ink ( tone::ACCENT ) );

	int32_t boxes = 0;
	render::color model_tint ( 0.62f, 0.66f, 0.72f );

	for ( const assets::particle_instance& instance : editor_scene.instances ) {

		if ( instance.entry < 0 || instance.entry >= editor_scene.entries.count ( ) || editor_scene.entries [ static_cast < size_t > ( instance.entry ) ].hidden )
			continue;

		bool models = false;

		for ( const assets::particle_renderer& renderer : editor_scene.entries [ static_cast < size_t > ( instance.entry ) ].system.renderers )
			models = models || ( renderer.draw == assets::particle_draw::MODELS && !editor_stage.model_ready ( renderer.model.get ( ) ) );

		for ( int32_t p = 0; models && p < instance.particles.count ( ) && boxes < editor_model_boxes; p++, boxes++ ) {

			const assets::particle& item = instance.particles [ static_cast < size_t > ( p ) ];
			float half = base::max ( item.radius * 0.5f, 0.5f );
			float center [ 3 ] = { };

			source_to_render ( item.position, center );

			for ( int32_t edge = 0; edge < 12; edge++ ) {

				int32_t axis = edge / 4;
				int32_t other_a = ( axis + 1 ) % 3;
				int32_t other_b = ( axis + 2 ) % 3;
				float a [ 3 ] = { center [ 0 ], center [ 1 ], center [ 2 ] };
				float b [ 3 ] = { center [ 0 ], center [ 1 ], center [ 2 ] };

				a [ axis ] -= half;
				b [ axis ] += half;
				a [ other_a ] += ( edge & 1 ) ? half : -half;
				b [ other_a ] += ( edge & 1 ) ? half : -half;
				a [ other_b ] += ( edge & 2 ) ? half : -half;
				b [ other_b ] += ( edge & 2 ) ? half : -half;
				overlay_line ( lines, a, b, model_tint );

			}

		}

	}

	int32_t drawn = 0;

	for ( const assets::particle_instance& instance : editor_scene.instances ) {

		if ( editor_overlay == 0 || editor_overlay == 4 || instance.entry < 0 || instance.entry >= editor_scene.entries.count ( ) || editor_scene.entries [ static_cast < size_t > ( instance.entry ) ].hidden )
			continue;

		if ( editor_overlay == 2 ) {

			const float* bounds = editor_scene.entries [ static_cast < size_t > ( instance.entry ) ].system.bounds;
			const float* origin = instance.control ? instance.control : editor_scene.control [ 0 ];
			render::color tint = instance.entry == editor_system ? ink ( tone::ACCENT ) : ink ( tone::INK_FAINT );

			for ( int32_t edge = 0; edge < 12; edge++ ) {

				int32_t axis = edge / 4;
				int32_t other_a = ( axis + 1 ) % 3;
				int32_t other_b = ( axis + 2 ) % 3;
				float a [ 3 ] = { };
				float b [ 3 ] = { };
				float ra [ 3 ] = { };
				float rb [ 3 ] = { };

				a [ axis ] = origin [ axis ] + bounds [ axis ];
				b [ axis ] = origin [ axis ] + bounds [ axis + 3 ];
				a [ other_a ] = b [ other_a ] = origin [ other_a ] + bounds [ ( edge & 1 ) ? other_a + 3 : other_a ];
				a [ other_b ] = b [ other_b ] = origin [ other_b ] + bounds [ ( edge & 2 ) ? other_b + 3 : other_b ];
				source_to_render ( a, ra );
				source_to_render ( b, rb );
				overlay_line ( lines, ra, rb, tint );

			}

			continue;

		}

		for ( const assets::particle& item : instance.particles ) {

			if ( drawn++ >= editor_overlay_limit )
				break;

			float center [ 3 ] = { };

			source_to_render ( item.position, center );

			if ( editor_overlay == 1 ) {

				float tip [ 3 ] = { };
				float ahead [ 3 ] = { item.position [ 0 ] + item.velocity [ 0 ] * editor_velocity_scale, item.position [ 1 ] + item.velocity [ 1 ] * editor_velocity_scale, item.position [ 2 ] + item.velocity [ 2 ] * editor_velocity_scale };

				source_to_render ( ahead, tip );
				overlay_line ( lines, center, tip, render::color ( 0.35f, 0.7f, 0.95f ) );

			} else {

				float t = item.lifetime > 1e-4f ? base::clamp ( item.age / item.lifetime, 0.0f, 1.0f ) : 0.0f;
				render::color tint ( 0.3f + 0.65f * t, 0.85f - 0.55f * t, 0.35f );
				float arm = base::max ( item.radius * 0.6f, editor_camera.distance * 0.006f );

				for ( int32_t axis = 0; axis < 3; axis++ ) {

					float a [ 3 ] = { center [ 0 ], center [ 1 ], center [ 2 ] };
					float b [ 3 ] = { center [ 0 ], center [ 1 ], center [ 2 ] };

					a [ axis ] -= arm;
					b [ axis ] += arm;
					overlay_line ( lines, a, b, tint );

				}

			}

		}

	}

}

bool particles::editor::editor_sample_color ( math::rect view, math::vec2 at, float reach, double* rgb ) const {

	float nearest = reach;
	bool found = false;

	for ( const assets::particle_instance& instance : editor_scene.instances ) {

		if ( instance.entry < 0 || instance.entry >= editor_scene.entries.count ( ) || editor_scene.entries [ static_cast < size_t > ( instance.entry ) ].hidden )
			continue;

		for ( const assets::particle& item : instance.particles ) {

			float point [ 3 ] = { };
			math::vec2 screen;

			source_to_render ( item.position, point );

			if ( !editor_project ( point, view, screen ) )
				continue;

			float distance = math::abs ( screen.x - at.x ) + math::abs ( screen.y - at.y );

			if ( distance < nearest ) {

				nearest = distance;
				found = true;

				for ( int32_t k = 0; k < 3; k++ )
					rgb [ k ] = static_cast < double > ( base::clamp ( item.color [ k ], 0.0f, 1.0f ) ) * 255.0;

			}

		}

	}

	return found;

}

bool particles::editor::editor_eyedrop_apply ( const double* rgb ) {

	uint32_t target = editor_eyedrop;

	editor_eyedrop = 0;

	if ( !target || editor_system < 0 || editor_system >= editor_effect.systems.count ( ) || editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked )
		return false;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t vector = assets::tree_find_id ( tree, target );

	if ( vector < 0 || tree.items [ static_cast < size_t > ( vector ) ].children.count ( ) < 3 )
		return false;

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t part = tree.items [ static_cast < size_t > ( vector ) ].children [ static_cast < size_t > ( k ) ];
		bool whole = tree.items [ static_cast < size_t > ( part ) ].kind != assets::kv3_kind::REAL;

		if ( whole )
			tree.items [ static_cast < size_t > ( part ) ].kind = assets::kv3_kind::INTEGER;

		assets::tree_set_number ( tree, part, whole ? static_cast < double > ( static_cast < int64_t > ( rgb [ k ] + 0.5 ) ) : rgb [ k ] );

	}

	editor_changed ( L"Pick colour from preview", 0 );

	return true;

}

void particles::editor::editor_pick_particle ( math::rect view, math::vec2 at, float reach ) {

	float nearest = reach;
	int32_t found_instance = -1;
	int32_t found_particle = -1;

	for ( int32_t n = 0; n < editor_scene.instances.count ( ); n++ ) {

		const assets::particle_instance& instance = editor_scene.instances [ static_cast < size_t > ( n ) ];

		if ( instance.entry < 0 || instance.entry >= editor_scene.entries.count ( ) || editor_scene.entries [ static_cast < size_t > ( instance.entry ) ].hidden )
			continue;

		for ( int32_t p = 0; p < instance.particles.count ( ); p++ ) {

			float point [ 3 ] = { };
			math::vec2 screen;

			source_to_render ( instance.particles [ static_cast < size_t > ( p ) ].position, point );

			if ( !editor_project ( point, view, screen ) )
				continue;

			float distance = math::abs ( screen.x - at.x ) + math::abs ( screen.y - at.y );

			if ( distance < nearest ) {

				nearest = distance;
				found_instance = n;
				found_particle = p;

			}

		}

	}

	editor_pick_note.set ( L"" );

	if ( found_instance < 0 )
		return;

	const assets::particle_instance& instance = editor_scene.instances [ static_cast < size_t > ( found_instance ) ];
	const assets::particle& item = instance.particles [ static_cast < size_t > ( found_particle ) ];
	int32_t system = instance.entry < editor_effect.systems.count ( ) ? instance.entry : -1;
	base::writer note;

	if ( system >= 0 )
		editor_system_title ( system, editor_system_owner ( system ), note );

	note.add ( L"  #" ).number ( static_cast < int64_t > ( item.id ) ).add ( L"  age " ).fixed ( item.age, 2 ).add ( L" of " ).fixed ( item.lifetime, 2 ).add ( L" s  radius " ).fixed ( item.radius, 1 ).add ( L"  alpha " ).fixed ( item.alpha, 2 );
	editor_pick_note.set ( note.text ( ) );
	editor_pick_at = at;
	editor_pick_time = clock;

	if ( system >= 0 && system != editor_system ) {

		editor_system = system;
		editor_item = 0;

	}

}

void particles::editor::draw_editor_viewport ( math::rect view ) {

	plugin::painter& c = paint ( );
	uint64_t used = editor_controls_used ( );

	editor_stage.stand_in_control = editor_control_pick;

	if ( editor_item != editor_highlight_item ) {

		editor_highlight_item = editor_item;
		editor_highlight_at = editor_item ? clock : -10.0;

	}

	float pulse = static_cast < float > ( 1.0 - ( clock - editor_highlight_at ) / editor_highlight_hold );
	int32_t labelled = 0;
	int32_t ringed = 0;

	c.push_clip ( view );

	for ( const assets::particle_instance& instance : editor_scene.instances ) {

		bool picked = pulse > 0.0f && instance.entry == editor_system;

		if ( ( editor_overlay != 4 && !picked ) || instance.entry < 0 || instance.entry >= editor_scene.entries.count ( ) || editor_scene.entries [ static_cast < size_t > ( instance.entry ) ].hidden )
			continue;

		for ( const assets::particle& item : instance.particles ) {

			float point [ 3 ] = { };
			math::vec2 screen;

			source_to_render ( item.position, point );

			if ( !editor_project ( point, view, screen ) )
				continue;

			if ( picked && ringed < editor_highlight_limit ) {

				c.ring ( screen, 6.0f, 1.5f, 0.0f, 6.2832f, ink ( tone::ACCENT ).fade ( pulse ) );
				ringed++;

			}

			if ( editor_overlay == 4 && labelled < editor_id_limit ) {

				c.text ( base::writer ( ).number ( static_cast < int64_t > ( item.id ) ).text ( ), render::font::SMALL, math::vec2 ( screen.x + 5.0f, screen.y - 6.0f ), ink ( tone::INK ) );
				labelled++;

			}

		}

	}

	c.pop_clip ( );

	if ( pulse > 0.0f )
		redraw ( 2 );

	math::vec2 gizmo;
	math::vec2 gizmo_anchor;

	if ( editor_gizmo_point ( view, gizmo, gizmo_anchor ) ) {

		int32_t gizmo_cp = 0;
		int32_t vector = editor_gizmo_vector ( gizmo_cp );
		bool hot = editor_gizmo_drag || ( math::abs ( mouse.x - gizmo.x ) < editor_control_hit && math::abs ( mouse.y - gizmo.y ) < editor_control_hit && over ( view ) );
		base::writer name;

		assets::schema_label ( editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree.items [ static_cast < size_t > ( vector ) ].key.get ( ), name );
		c.push_clip ( view );
		float span = math::abs ( gizmo.x - gizmo_anchor.x ) + math::abs ( gizmo.y - gizmo_anchor.y );
		int32_t dots = base::clamp ( static_cast < int32_t > ( span / 6.0f ), 0, 200 );

		for ( int32_t d = 1; d < dots; d++ ) {

			float t = static_cast < float > ( d ) / static_cast < float > ( dots );

			c.circle ( math::vec2 ( gizmo_anchor.x + ( gizmo.x - gizmo_anchor.x ) * t, gizmo_anchor.y + ( gizmo.y - gizmo_anchor.y ) * t ), 1.0f, ink ( tone::ACCENT ).fade ( 0.7f ) );

		}
		c.fill ( math::rect ( gizmo.x - ( hot ? 5.0f : 4.0f ), gizmo.y - ( hot ? 5.0f : 4.0f ), hot ? 10.0f : 8.0f, hot ? 10.0f : 8.0f ), 1.5f, ink ( tone::ACCENT ) );
		bool crowded = math::abs ( gizmo.x - gizmo_anchor.x ) < editor_gizmo_crowd && math::abs ( gizmo.y - gizmo_anchor.y ) < editor_gizmo_crowd;

		c.text ( name.text ( ), render::font::SMALL, math::vec2 ( crowded ? gizmo.x - 9.0f : gizmo.x + 9.0f, gizmo.y + 9.0f ), ink ( tone::ACCENT ), crowded ? render::align::RIGHT : render::align::LEFT );
		c.pop_clip ( );

		if ( hot && !editor_gizmo_drag && active_id ( ) == 0 )
			tip ( make_id ( "editor_gizmo" ), base::writer ( ).add ( L"Drag to move " ).add ( name.text ( ) ).text ( ), math::rect ( gizmo.x - 6.0f, gizmo.y - 6.0f, 12.0f, 12.0f ) );

	}

	for ( int32_t cp = 0; cp < assets::particle_control_limit; cp++ ) {

		if ( !( used & ( 1ull << cp ) ) )
			continue;

		float point [ 3 ] = { };
		math::vec2 screen;

		source_to_render ( editor_scene.control [ cp ], point );

		if ( !editor_project ( point, view, screen ) )
			continue;

		if ( screen.x < view.x || screen.y < view.y || screen.x > view.right ( ) || screen.y > view.bottom ( ) )
			continue;

		bool picked = cp == editor_control_pick;
		bool hot = editor_control_drag == cp || ( math::abs ( mouse.x - screen.x ) < editor_control_hit && math::abs ( mouse.y - screen.y ) < editor_control_hit && over ( view ) );

		c.circle ( screen, hot ? 6.0f : 5.0f, picked ? ink ( tone::ACCENT ) : ink ( tone::INK_SOFT ) );
		c.circle ( screen, hot ? 3.0f : 2.5f, ink ( tone::PANEL ) );
		c.text ( base::writer ( ).add ( L"CP " ).number ( cp ).text ( ), render::font::SMALL, math::vec2 ( screen.x + 9.0f, screen.y - 9.0f ), picked ? ink ( tone::ACCENT ) : ink ( tone::INK_SOFT ) );

	}

	if ( editor_stats ) {

		int32_t live = assets::live_particles ( editor_scene );
		base::writer parts [ 5 ];
		base::writer line;

		parts [ 0 ].number ( live ).add ( live == 1 ? L" particle" : L" particles" );
		parts [ 1 ].add ( L"  \x00B7  " ).number ( editor_stage.quads ).add ( editor_stage.quads == 1 ? L" quad" : L" quads" );
		parts [ 2 ].add ( L"  \x00B7  " ).number ( editor_scene.instances.count ( ) ).add ( editor_scene.instances.count ( ) == 1 ? L" system" : L" systems" );
		parts [ 3 ].add ( L"  \x00B7  sim " ).fixed ( editor_stage.step_seconds * 1000.0, 3 ).add ( L" ms/step" );
		editor_heaviest ( parts [ 4 ] );

		for ( int32_t k = 0; k < 5; k++ ) {

			base::writer longer;

			longer.add ( line.text ( ) ).add ( parts [ k ].text ( ) );

			if ( k > 0 && c.measure ( longer.text ( ), render::font::MONO ) > view.w - 24.0f )
				break;

			line = longer;

		}

		float line_w = base::min ( c.measure ( line.text ( ), render::font::MONO ), view.w - 24.0f );

		c.fill ( math::rect ( view.x + 6.0f, view.bottom ( ) - 24.0f, line_w + 12.0f, 20.0f ), metric::radius, ink ( tone::PANEL ).fade ( 0.82f ) );
		c.text ( line.text ( ), render::font::MONO, math::vec2 ( view.x + 12.0f, view.bottom ( ) - 14.0f ), ink ( tone::INK_SOFT ), render::align::LEFT, view.w - 24.0f );

	}

	if ( editor_eyedrop ) {

		const wchar_t* hint = L"Click a particle to take its colour";
		float hint_w = base::min ( c.measure ( hint, render::font::SMALL_STRONG ) + 16.0f, view.w - 16.0f );

		c.fill ( math::rect ( view.x + 8.0f, view.y + 54.0f, hint_w, 20.0f ), metric::radius, ink ( tone::ACCENT ) );
		c.text ( hint, render::font::SMALL_STRONG, math::vec2 ( view.x + 16.0f, view.y + 64.0f ), ink ( tone::PANEL ), render::align::LEFT, view.w - 32.0f );

		if ( over ( view ) ) {

			cursor ( plugin::pointer::HAND );
			c.ring ( mouse, 7.0f, 1.5f, 0.0f, 6.2832f, ink ( tone::ACCENT ) );

		}

	}

	if ( !editor_ab.empty ( ) ) {

		const wchar_t* badge = editor_ab_showing ? L"A  stored version" : L"B  current edits";
		float badge_w = c.measure ( badge, render::font::SMALL_STRONG ) + 16.0f;

		c.fill ( math::rect ( view.x + 8.0f, view.y + 30.0f, badge_w, 20.0f ), metric::radius, editor_ab_showing ? ink ( tone::ACCENT ) : ink ( tone::PANEL ).fade ( 0.85f ) );
		c.text ( badge, render::font::SMALL_STRONG, math::vec2 ( view.x + 16.0f, view.y + 40.0f ), editor_ab_showing ? ink ( tone::PANEL ) : ink ( tone::INK ) );

	}

	float chip_h = metric::field - 4.0f;
	float x = view.right ( ) - 10.0f;
	float y = view.y + 6.0f;
	const wchar_t* motion = editor_motion_names [ editor_control_motion [ editor_control_pick ] ];
	base::writer motion_label;

	motion_label.add ( L"CP " ).number ( editor_control_pick ).add ( L": " ).add ( motion );

	base::writer grid_label;

	grid_label.add ( L"Grid" );

	if ( editor_grid )
		grid_label.add ( L" " ).number ( static_cast < int64_t > ( editor_grid_step ( ) ) ).add ( L" u" );

	const wchar_t* labels [ 5 ] = { motion_label.text ( ), L"Stats", grid_label.text ( ),editor_overlay_names [ editor_overlay ], editor_stand_in_names [ editor_stand_in ] };
	const char* names [ 5 ] = { "editor_view_motion", "editor_view_stats", "editor_view_grid", "editor_view_overlay", "editor_view_stand_in" };
	const wchar_t* tips [ 5 ] = { L"How the picked control point moves: still, orbit, sway or line. Drag a control point to place it, click one to pick it", L"Particle, quad and system counts and the simulation cost per step", L"Ground grid with the X and Y axes; the label gives the size of one cell in game units", L"Debug overlay: velocity arrows, system bounds, age color (green new, red old) or particle ids. Click to cycle", L"Stand-in model at the picked control point to judge scale: none, AK-47, AWP or knife. Click to cycle" };
	bool states [ 5 ] = { editor_control_motion [ editor_control_pick ] != 0, editor_stats, editor_grid, editor_overlay != 0, editor_stand_in != 0 };
	float row_w = 0.0f;
	int32_t chips = 5;

	for ( int32_t k = 0; k < 5; k++ )
		row_w += chip_width ( labels [ k ] ) + 4.0f;

	while ( chips > 3 && row_w > view.w - 20.0f ) {

		chips--;
		row_w -= chip_width ( labels [ chips ] ) + 4.0f;

	}

	c.fill ( math::rect ( x - row_w - 2.0f, y - 3.0f, row_w + 8.0f, chip_h + 6.0f ), metric::radius, ink ( tone::PANEL ).fade ( 0.82f ) );

	for ( int32_t k = 0; k < chips; k++ ) {

		float w = chip_width ( labels [ k ] );
		math::rect chip ( x - w, y, w, chip_h );
		uint64_t id = make_id ( names [ k ] );

		if ( gauge_chip ( id, chip, labels [ k ], states [ k ], true ) ) {

			if ( k == 0 )
				editor_control_motion [ editor_control_pick ] = ( editor_control_motion [ editor_control_pick ] + 1 ) % static_cast < int32_t > ( assets::control_motion::COUNT );
			else if ( k == 1 )
				editor_stats = !editor_stats;
			else if ( k == 2 )
				editor_grid = !editor_grid;
			else if ( k == 3 )
				editor_overlay = ( editor_overlay + 1 ) % editor_overlay_count;
			else
				editor_set_stand_in ( ( editor_stand_in + 1 ) % editor_stand_in_count );

		}

		if ( over ( chip ) )
			tip ( id, tips [ k ], chip );

		x -= w + 4.0f;

	}

	if ( editor_pick_note.get ( ) && *editor_pick_note.get ( ) && clock - editor_pick_time < editor_pick_hold ) {

		float w = base::min ( c.measure ( editor_pick_note.get ( ), render::font::SMALL ) + 28.0f, view.w - 16.0f );
		math::rect box ( base::clamp ( editor_pick_at.x + 12.0f, view.x + 8.0f, view.right ( ) - w - 8.0f ), base::clamp ( editor_pick_at.y - 30.0f, view.y + 30.0f, view.bottom ( ) - 30.0f ), w, 22.0f );

		c.fill ( box, metric::radius, ink ( tone::PANEL ).fade ( 0.92f ) );
		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE_STRONG ) );
		c.text ( editor_pick_note.get ( ), render::font::SMALL, math::vec2 ( box.x + 8.0f, box.center ( ).y ), ink ( tone::INK ), render::align::LEFT, box.w - 16.0f );
		redraw ( 2 );

	}

}