#include "plugins/particles/tools/templates/templates.h"
#include "plugins/particles/tools/document/document.h"
#include "base/writer/writer.h"

const wchar_t* const particles::template_names [ template_count ] = { L"Sprite starter", L"Smoke", L"Sparks", L"Tracer", L"Trail", L"Rope", L"Explosion" };

const wchar_t* const particles::template_notes [ template_count ] = {
	L"A soft sprite fountain to build from",
	L"Rising grey puffs that grow and fade",
	L"A burst of hot sparks drawn as trails, with gravity",
	L"One fast streak, like a bullet tracer",
	L"Glowing sprites left behind a moving control point",
	L"A rope that follows an orbiting control point",
	L"A flash with spark, ember and smoke child systems"
};

const int32_t particles::template_motions [ template_count ] = { 0, 0, 0, 0, 2, 1, 0 };

void particles::template_root ( assets::kv3_tree& tree, int32_t limit ) {

	tree = assets::kv3_tree ( );

	assets::kv3_item& top = tree.items.emplace ( );

	top.kind = assets::kv3_kind::OBJECT;
	top.id = tree.next_id++;
	tree.root = 0;
	tb_string ( tree, 0, L"_class", L"CParticleSystemDefinition" );
	tb_number ( tree, 0, L"m_nMaxParticles", static_cast < double > ( limit ), true );

}

int32_t particles::tb_list ( assets::kv3_tree& tree, const wchar_t* key ) {

	int32_t list = assets::tree_child ( tree, tree.root, key );

	return list >= 0 ? list : assets::tree_add ( tree, tree.root, -1, assets::kv3_kind::ARRAY, key );

}

int32_t particles::tb_module ( assets::kv3_tree& tree, int32_t list, const wchar_t* name ) {

	int32_t made = assets::tree_add ( tree, list, -1, assets::kv3_kind::OBJECT, nullptr );

	tb_string ( tree, made, L"_class", name );

	return made;

}

void particles::tb_number ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, double value, bool whole ) {

	assets::tree_set_number ( tree, assets::tree_add ( tree, parent, -1, whole ? assets::kv3_kind::INTEGER : assets::kv3_kind::REAL, key ), value );

}

void particles::tb_string ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const wchar_t* value ) {

	assets::tree_set_string ( tree, assets::tree_add ( tree, parent, -1, assets::kv3_kind::STRING, key ), value );

}

void particles::tb_vector ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, double x, double y, double z ) {

	int32_t made = assets::tree_add ( tree, parent, -1, assets::kv3_kind::ARRAY, key );
	const double values [ 3 ] = { x, y, z };

	for ( double value : values )
		assets::tree_set_number ( tree, assets::tree_add ( tree, made, -1, assets::kv3_kind::REAL, nullptr ), value );

}

void particles::tb_color ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, int32_t r, int32_t g, int32_t b ) {

	int32_t made = assets::tree_add ( tree, parent, -1, assets::kv3_kind::ARRAY, key );
	const int32_t values [ 4 ] = { r, g, b, 255 };

	for ( int32_t value : values )
		assets::tree_set_number ( tree, assets::tree_add ( tree, made, -1, assets::kv3_kind::INTEGER, nullptr ), static_cast < double > ( value ) );

}

void particles::template_smoke ( assets::kv3_tree& tree, int32_t burst ) {

	template_root ( tree, 96 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );

	if ( burst > 0 )
		tb_number ( tree, tb_module ( tree, emitters, L"C_OP_InstantaneousEmitter" ), L"m_nParticlesToEmit", static_cast < double > ( burst ), false );
	else
		tb_number ( tree, tb_module ( tree, emitters, L"C_OP_ContinuousEmitter" ), L"m_flEmitRate", 12.0, false );

	int32_t sphere = tb_module ( tree, initializers, L"C_INIT_CreateWithinSphere" );

	tb_number ( tree, sphere, L"m_fRadiusMax", burst > 0 ? 24.0 : 10.0, false );
	tb_number ( tree, sphere, L"m_fSpeedMin", burst > 0 ? 40.0 : 5.0, false );
	tb_number ( tree, sphere, L"m_fSpeedMax", burst > 0 ? 120.0 : 15.0, false );
	tb_vector ( tree, sphere, L"m_LocalCoordinateSystemSpeedMin", 0.0, 0.0, 20.0 );
	tb_vector ( tree, sphere, L"m_LocalCoordinateSystemSpeedMax", 0.0, 0.0, 40.0 );

	int32_t life = tb_module ( tree, initializers, L"C_INIT_RandomLifeTime" );

	tb_number ( tree, life, L"m_fLifetimeMin", 2.5, false );
	tb_number ( tree, life, L"m_fLifetimeMax", 4.0, false );

	int32_t radius = tb_module ( tree, initializers, L"C_INIT_RandomRadius" );

	tb_number ( tree, radius, L"m_flRadiusMin", 20.0, false );
	tb_number ( tree, radius, L"m_flRadiusMax", 35.0, false );

	int32_t color = tb_module ( tree, initializers, L"C_INIT_RandomColor" );

	tb_color ( tree, color, L"m_ColorMin", 104, 104, 108 );
	tb_color ( tree, color, L"m_ColorMax", 150, 148, 145 );

	int32_t alpha = tb_module ( tree, initializers, L"C_INIT_RandomAlpha" );

	tb_number ( tree, alpha, L"m_nAlphaMin", 120.0, true );
	tb_number ( tree, alpha, L"m_nAlphaMax", 180.0, true );
	tb_module ( tree, operators, L"C_OP_Decay" );

	int32_t movement = tb_module ( tree, operators, L"C_OP_BasicMovement" );

	tb_vector ( tree, movement, L"m_Gravity", 0.0, 0.0, 15.0 );
	tb_number ( tree, movement, L"m_fDrag", 0.05, false );
	tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeInSimple" ), L"m_flFadeInTime", 0.2, false );
	tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeOutSimple" ), L"m_flFadeOutTime", 0.5, false );

	int32_t grow = tb_module ( tree, operators, L"C_OP_InterpolateRadius" );

	tb_number ( tree, grow, L"m_flStartScale", 0.6, false );
	tb_number ( tree, grow, L"m_flEndScale", 1.8, false );
	tb_module ( tree, renderers, L"C_OP_RenderSprites" );
	tb_list ( tree, L"m_Children" );

}

void particles::template_sparks ( assets::kv3_tree& tree, int32_t burst, bool warm ) {

	template_root ( tree, 256 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );

	tb_number ( tree, tb_module ( tree, emitters, L"C_OP_InstantaneousEmitter" ), L"m_nParticlesToEmit", static_cast < double > ( burst ), false );

	int32_t sphere = tb_module ( tree, initializers, L"C_INIT_CreateWithinSphere" );

	tb_number ( tree, sphere, L"m_fRadiusMax", 4.0, false );
	tb_number ( tree, sphere, L"m_fSpeedMin", warm ? 60.0 : 150.0, false );
	tb_number ( tree, sphere, L"m_fSpeedMax", warm ? 180.0 : 420.0, false );
	tb_vector ( tree, sphere, L"m_LocalCoordinateSystemSpeedMin", 0.0, 0.0, 80.0 );
	tb_vector ( tree, sphere, L"m_LocalCoordinateSystemSpeedMax", 0.0, 0.0, 200.0 );

	int32_t life = tb_module ( tree, initializers, L"C_INIT_RandomLifeTime" );

	tb_number ( tree, life, L"m_fLifetimeMin", warm ? 0.8 : 0.4, false );
	tb_number ( tree, life, L"m_fLifetimeMax", warm ? 1.6 : 0.9, false );

	int32_t radius = tb_module ( tree, initializers, L"C_INIT_RandomRadius" );

	tb_number ( tree, radius, L"m_flRadiusMin", warm ? 1.5 : 1.0, false );
	tb_number ( tree, radius, L"m_flRadiusMax", warm ? 3.0 : 2.0, false );

	int32_t color = tb_module ( tree, initializers, L"C_INIT_RandomColor" );

	tb_color ( tree, color, L"m_ColorMin", 255, warm ? 120 : 190, warm ? 40 : 110 );
	tb_color ( tree, color, L"m_ColorMax", 255, warm ? 80 : 150, warm ? 20 : 40 );

	int32_t trail = tb_module ( tree, initializers, L"C_INIT_RandomTrailLength" );

	tb_number ( tree, trail, L"m_flMinLength", 0.05, false );
	tb_number ( tree, trail, L"m_flMaxLength", 0.12, false );
	tb_module ( tree, operators, L"C_OP_Decay" );

	int32_t movement = tb_module ( tree, operators, L"C_OP_BasicMovement" );

	tb_vector ( tree, movement, L"m_Gravity", 0.0, 0.0, warm ? -150.0 : -600.0 );
	tb_number ( tree, movement, L"m_fDrag", 0.02, false );
	tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeOutSimple" ), L"m_flFadeOutTime", 0.4, false );

	int32_t render = tb_module ( tree, renderers, warm ? L"C_OP_RenderSprites" : L"C_OP_RenderTrails" );

	tb_string ( tree, render, L"m_nOutputBlendMode", L"PARTICLE_OUTPUT_BLEND_MODE_ADD" );
	tb_list ( tree, L"m_Children" );

}

void particles::template_flash ( assets::kv3_tree& tree ) {

	template_root ( tree, 4 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );

	tb_number ( tree, tb_module ( tree, emitters, L"C_OP_InstantaneousEmitter" ), L"m_nParticlesToEmit", 1.0, false );

	int32_t life = tb_module ( tree, initializers, L"C_INIT_RandomLifeTime" );

	tb_number ( tree, life, L"m_fLifetimeMin", 0.25, false );
	tb_number ( tree, life, L"m_fLifetimeMax", 0.25, false );

	int32_t radius = tb_module ( tree, initializers, L"C_INIT_RandomRadius" );

	tb_number ( tree, radius, L"m_flRadiusMin", 110.0, false );
	tb_number ( tree, radius, L"m_flRadiusMax", 130.0, false );

	int32_t color = tb_module ( tree, initializers, L"C_INIT_RandomColor" );

	tb_color ( tree, color, L"m_ColorMin", 255, 220, 160 );
	tb_color ( tree, color, L"m_ColorMax", 255, 200, 120 );
	tb_module ( tree, operators, L"C_OP_Decay" );
	tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeOutSimple" ), L"m_flFadeOutTime", 0.8, false );

	int32_t grow = tb_module ( tree, operators, L"C_OP_InterpolateRadius" );

	tb_number ( tree, grow, L"m_flStartScale", 0.4, false );
	tb_number ( tree, grow, L"m_flEndScale", 1.2, false );
	tb_string ( tree, tb_module ( tree, renderers, L"C_OP_RenderSprites" ), L"m_nOutputBlendMode", L"PARTICLE_OUTPUT_BLEND_MODE_ADD" );
	tb_list ( tree, L"m_Children" );

}

void particles::template_tracer ( assets::kv3_tree& tree ) {

	template_root ( tree, 8 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );

	tb_number ( tree, tb_module ( tree, emitters, L"C_OP_ContinuousEmitter" ), L"m_flEmitRate", 3.0, false );

	int32_t velocity = tb_module ( tree, initializers, L"C_INIT_VelocityRandom" );

	tb_vector ( tree, velocity, L"m_LocalCoordinateSystemSpeedMin", 2400.0, 0.0, 0.0 );
	tb_vector ( tree, velocity, L"m_LocalCoordinateSystemSpeedMax", 2400.0, 0.0, 0.0 );

	int32_t life = tb_module ( tree, initializers, L"C_INIT_RandomLifeTime" );

	tb_number ( tree, life, L"m_fLifetimeMin", 0.2, false );
	tb_number ( tree, life, L"m_fLifetimeMax", 0.2, false );

	int32_t radius = tb_module ( tree, initializers, L"C_INIT_RandomRadius" );

	tb_number ( tree, radius, L"m_flRadiusMin", 1.5, false );
	tb_number ( tree, radius, L"m_flRadiusMax", 1.5, false );

	int32_t color = tb_module ( tree, initializers, L"C_INIT_RandomColor" );

	tb_color ( tree, color, L"m_ColorMin", 255, 230, 150 );
	tb_color ( tree, color, L"m_ColorMax", 255, 230, 150 );

	int32_t trail = tb_module ( tree, initializers, L"C_INIT_RandomTrailLength" );

	tb_number ( tree, trail, L"m_flMinLength", 0.08, false );
	tb_number ( tree, trail, L"m_flMaxLength", 0.08, false );
	tb_module ( tree, operators, L"C_OP_Decay" );
	tb_module ( tree, operators, L"C_OP_BasicMovement" );

	int32_t render = tb_module ( tree, renderers, L"C_OP_RenderTrails" );

	tb_string ( tree, render, L"m_nOutputBlendMode", L"PARTICLE_OUTPUT_BLEND_MODE_ADD" );
	tb_number ( tree, render, L"m_flMaxLength", 400.0, false );
	tb_list ( tree, L"m_Children" );

}

void particles::template_trail ( assets::kv3_tree& tree ) {

	template_root ( tree, 256 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );

	tb_number ( tree, tb_module ( tree, emitters, L"C_OP_ContinuousEmitter" ), L"m_flEmitRate", 60.0, false );

	int32_t life = tb_module ( tree, initializers, L"C_INIT_RandomLifeTime" );

	tb_number ( tree, life, L"m_fLifetimeMin", 0.6, false );
	tb_number ( tree, life, L"m_fLifetimeMax", 0.9, false );

	int32_t radius = tb_module ( tree, initializers, L"C_INIT_RandomRadius" );

	tb_number ( tree, radius, L"m_flRadiusMin", 5.0, false );
	tb_number ( tree, radius, L"m_flRadiusMax", 7.0, false );

	int32_t color = tb_module ( tree, initializers, L"C_INIT_RandomColor" );

	tb_color ( tree, color, L"m_ColorMin", 90, 170, 255 );
	tb_color ( tree, color, L"m_ColorMax", 150, 110, 255 );
	tb_module ( tree, operators, L"C_OP_Decay" );
	tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeOutSimple" ), L"m_flFadeOutTime", 0.7, false );

	int32_t shrink = tb_module ( tree, operators, L"C_OP_InterpolateRadius" );

	tb_number ( tree, shrink, L"m_flStartScale", 1.0, false );
	tb_number ( tree, shrink, L"m_flEndScale", 0.2, false );
	tb_string ( tree, tb_module ( tree, renderers, L"C_OP_RenderSprites" ), L"m_nOutputBlendMode", L"PARTICLE_OUTPUT_BLEND_MODE_ADD" );
	tb_list ( tree, L"m_Children" );

}

void particles::template_rope ( assets::kv3_tree& tree ) {

	template_root ( tree, 64 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );

	tb_number ( tree, tb_module ( tree, emitters, L"C_OP_ContinuousEmitter" ), L"m_flEmitRate", 30.0, false );

	int32_t life = tb_module ( tree, initializers, L"C_INIT_RandomLifeTime" );

	tb_number ( tree, life, L"m_fLifetimeMin", 1.2, false );
	tb_number ( tree, life, L"m_fLifetimeMax", 1.2, false );

	int32_t radius = tb_module ( tree, initializers, L"C_INIT_RandomRadius" );

	tb_number ( tree, radius, L"m_flRadiusMin", 3.0, false );
	tb_number ( tree, radius, L"m_flRadiusMax", 3.0, false );

	int32_t color = tb_module ( tree, initializers, L"C_INIT_RandomColor" );

	tb_color ( tree, color, L"m_ColorMin", 255, 170, 90 );
	tb_color ( tree, color, L"m_ColorMax", 255, 120, 60 );
	tb_module ( tree, operators, L"C_OP_Decay" );

	int32_t movement = tb_module ( tree, operators, L"C_OP_BasicMovement" );

	tb_vector ( tree, movement, L"m_Gravity", 0.0, 0.0, -40.0 );
	tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeOutSimple" ), L"m_flFadeOutTime", 0.5, false );
	tb_string ( tree, tb_module ( tree, renderers, L"C_OP_RenderRopes" ), L"m_nOutputBlendMode", L"PARTICLE_OUTPUT_BLEND_MODE_ADD" );
	tb_list ( tree, L"m_Children" );

}

void particles::template_child ( assets::kv3_tree& tree, const wchar_t* path, double delay ) {

	int32_t list = tb_list ( tree, L"m_Children" );
	int32_t entry = assets::tree_add ( tree, list, -1, assets::kv3_kind::OBJECT, nullptr );
	int32_t ref = assets::tree_add ( tree, entry, -1, assets::kv3_kind::STRING, L"m_ChildRef" );

	assets::tree_set_string ( tree, ref, path );
	tree.items [ static_cast < size_t > ( ref ) ].flag = 1;

	if ( delay > 0.0 )
		tb_number ( tree, entry, L"m_flDelay", delay, false );

}

void particles::build_template ( effect_template kind, const wchar_t* name, assets::particle_effect& effect ) {

	assets::effect_begin ( effect, name );

	base::writer root_path;

	root_path.add ( L"particles/" ).add ( name ).add ( L".vpcf" );

	auto add = [ & ] ( const assets::kv3_tree& tree, const wchar_t* path ) {

		assets::kv3_document document;

		assets::tree_to_document ( tree, document );
		assets::effect_add_system ( effect, path, false, document );

	};

	assets::kv3_tree tree;

	switch ( kind ) {

		case effect_template::SMOKE:
			template_smoke ( tree, 0 );
			break;

		case effect_template::SPARKS:
			template_sparks ( tree, 60, false );
			break;

		case effect_template::TRACER:
			template_tracer ( tree );
			break;

		case effect_template::TRAIL:
			template_trail ( tree );
			break;

		case effect_template::ROPE:
			template_rope ( tree );
			break;

		case effect_template::EXPLOSION: {

			const wchar_t* parts [ 3 ] = { L"_sparks", L"_embers", L"_smoke" };
			base::writer paths [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				paths [ k ].add ( L"particles/" ).add ( name ).add ( parts [ k ] ).add ( L".vpcf" );

			template_flash ( tree );
			template_child ( tree, paths [ 0 ].text ( ), 0.0 );
			template_child ( tree, paths [ 1 ].text ( ), 0.05 );
			template_child ( tree, paths [ 2 ].text ( ), 0.08 );
			add ( tree, root_path.text ( ) );

			template_sparks ( tree, 80, false );
			add ( tree, paths [ 0 ].text ( ) );
			template_sparks ( tree, 30, true );
			add ( tree, paths [ 1 ].text ( ) );
			template_smoke ( tree, 18 );
			add ( tree, paths [ 2 ].text ( ) );

			return;

		}

		default:
			default_system ( tree );
			break;

	}

	add ( tree, root_path.text ( ) );

}