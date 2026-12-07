#include "plugins/particles/tools/templates/templates.h"
#include "plugins/particles/tools/document/document.h"
#include "base/writer/writer.h"

const wchar_t* const particles::template_names [ template_count ] = { L"Sprite starter", L"Smoke", L"Sparks", L"Tracer", L"Trail", L"Rope", L"Explosion", L"Dust burst", L"Embers", L"Muzzle flash", L"Water splash", L"Magic ring", L"Rain" };

const wchar_t* const particles::template_notes [ template_count ] = {
	L"A soft sprite fountain to build from",
	L"Rising grey puffs that grow and fade",
	L"A burst of hot sparks drawn as trails, with gravity",
	L"One fast streak, like a bullet tracer",
	L"Glowing sprites left behind a moving control point",
	L"A rope that follows an orbiting control point",
	L"A flash with spark, ember and smoke child systems",
	L"A low ring of brown dust kicked up from the ground",
	L"Warm specks drifting upward and flickering out",
	L"A brief bright flash with a spray of sparks",
	L"Droplets thrown up that fall back, with a ripple ring",
	L"A spinning ring of glowing motes around the control point",
	L"Falling streaks that splash and ripple where they hit the floor"
};

const int32_t particles::template_motions [ template_count ] = { 0, 0, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 0 };

int32_t particles::tb_emit_burst ( assets::kv3_tree& tree, int32_t list, double count ) {

	int32_t made = tb_module ( tree, list, L"C_OP_InstantaneousEmitter" );

	tb_number ( tree, made, L"m_nParticlesToEmit", count, false );

	return made;

}

void particles::tb_range ( assets::kv3_tree& tree, int32_t list, const wchar_t* name, const wchar_t* low_key, const wchar_t* high_key, double low, double high, bool whole ) {

	int32_t made = tb_module ( tree, list, name );

	tb_number ( tree, made, low_key, low, whole );
	tb_number ( tree, made, high_key, high, whole );

}

void particles::template_dust ( assets::kv3_tree& tree ) {

	template_root ( tree, 64 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );

	tb_emit_burst ( tree, emitters, 24.0 );

	int32_t ring = tb_module ( tree, initializers, L"C_INIT_RingWave" );

	tb_number ( tree, ring, L"m_flInitialRadius", 12.0, false );
	tb_number ( tree, ring, L"m_flInitialSpeedMin", 60.0, false );
	tb_number ( tree, ring, L"m_flInitialSpeedMax", 140.0, false );
	tb_range ( tree, initializers, L"C_INIT_RandomLifeTime", L"m_fLifetimeMin", L"m_fLifetimeMax", 1.2, 2.2, false );
	tb_range ( tree, initializers, L"C_INIT_RandomRadius", L"m_flRadiusMin", L"m_flRadiusMax", 14.0, 26.0, false );

	int32_t color = tb_module ( tree, initializers, L"C_INIT_RandomColor" );

	tb_color ( tree, color, L"m_ColorMin", 128, 106, 80 );
	tb_color ( tree, color, L"m_ColorMax", 170, 146, 112 );
	tb_range ( tree, initializers, L"C_INIT_RandomAlpha", L"m_nAlphaMin", L"m_nAlphaMax", 90.0, 150.0, true );
	tb_module ( tree, operators, L"C_OP_Decay" );

	int32_t movement = tb_module ( tree, operators, L"C_OP_BasicMovement" );

	tb_vector ( tree, movement, L"m_Gravity", 0.0, 0.0, 8.0 );
	tb_number ( tree, movement, L"m_fDrag", 0.08, false );
	tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeOutSimple" ), L"m_flFadeOutTime", 0.6, false );

	int32_t grow = tb_module ( tree, operators, L"C_OP_InterpolateRadius" );

	tb_number ( tree, grow, L"m_flStartScale", 0.5, false );
	tb_number ( tree, grow, L"m_flEndScale", 2.0, false );
	tb_module ( tree, renderers, L"C_OP_RenderSprites" );
	tb_list ( tree, L"m_Children" );

}

void particles::template_embers ( assets::kv3_tree& tree ) {

	template_root ( tree, 128 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );

	tb_number ( tree, tb_module ( tree, emitters, L"C_OP_ContinuousEmitter" ), L"m_flEmitRate", 30.0, false );

	int32_t box = tb_module ( tree, initializers, L"C_INIT_CreateWithinBox" );

	tb_vector ( tree, box, L"m_vecMin", -30.0, -30.0, 0.0 );
	tb_vector ( tree, box, L"m_vecMax", 30.0, 30.0, 10.0 );

	int32_t velocity = tb_module ( tree, initializers, L"C_INIT_VelocityRandom" );

	tb_vector ( tree, velocity, L"m_LocalCoordinateSystemSpeedMin", -15.0, -15.0, 30.0 );
	tb_vector ( tree, velocity, L"m_LocalCoordinateSystemSpeedMax", 15.0, 15.0, 70.0 );
	tb_range ( tree, initializers, L"C_INIT_RandomLifeTime", L"m_fLifetimeMin", L"m_fLifetimeMax", 1.5, 3.0, false );
	tb_range ( tree, initializers, L"C_INIT_RandomRadius", L"m_flRadiusMin", L"m_flRadiusMax", 0.8, 1.8, false );

	int32_t color = tb_module ( tree, initializers, L"C_INIT_RandomColor" );

	tb_color ( tree, color, L"m_ColorMin", 255, 150, 50 );
	tb_color ( tree, color, L"m_ColorMax", 255, 90, 20 );
	tb_module ( tree, operators, L"C_OP_Decay" );
	tb_module ( tree, operators, L"C_OP_BasicMovement" );
	tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeOutSimple" ), L"m_flFadeOutTime", 0.4, false );
	tb_string ( tree, tb_module ( tree, renderers, L"C_OP_RenderSprites" ), L"m_nOutputBlendMode", L"PARTICLE_OUTPUT_BLEND_MODE_ADD" );
	tb_list ( tree, L"m_Children" );

}

void particles::template_droplets ( assets::kv3_tree& tree, bool from_killed, int32_t count, double speed ) {

	template_root ( tree, from_killed ? 3000 : 64 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );
	int32_t burst = tb_emit_burst ( tree, emitters, static_cast < double > ( count ) );

	if ( from_killed ) {

		tb_number ( tree, burst, L"m_flInitFromKilledParentParticles", 0.8, false );
		tb_module ( tree, initializers, L"C_INIT_InitFromParentKilled" );

	}

	int32_t velocity = tb_module ( tree, initializers, L"C_INIT_VelocityRandom" );

	tb_vector ( tree, velocity, L"m_LocalCoordinateSystemSpeedMin", -speed * 0.4, -speed * 0.4, speed * 0.6 );
	tb_vector ( tree, velocity, L"m_LocalCoordinateSystemSpeedMax", speed * 0.4, speed * 0.4, speed );
	tb_range ( tree, initializers, L"C_INIT_RandomLifeTime", L"m_fLifetimeMin", L"m_fLifetimeMax", from_killed ? 0.22 : 0.5, from_killed ? 0.38 : 0.9, false );
	tb_range ( tree, initializers, L"C_INIT_RandomRadius", L"m_flRadiusMin", L"m_flRadiusMax", 1.0, 1.8, false );

	int32_t color = tb_module ( tree, initializers, L"C_INIT_RandomColor" );

	tb_color ( tree, color, L"m_ColorMin", 190, 210, 240 );
	tb_color ( tree, color, L"m_ColorMax", 225, 236, 250 );
	tb_module ( tree, operators, L"C_OP_Decay" );
	tb_vector ( tree, tb_module ( tree, operators, L"C_OP_BasicMovement" ), L"m_Gravity", 0.0, 0.0, -900.0 );

	if ( !from_killed )
		tb_range ( tree, operators, L"C_OP_RestartAfterDuration", L"m_flDurationMin", L"m_flDurationMax", 1.2, 1.2, false );
	tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeOutSimple" ), L"m_flFadeOutTime", 0.5, false );
	tb_string ( tree, tb_module ( tree, renderers, L"C_OP_RenderSprites" ), L"m_nOutputBlendMode", L"PARTICLE_OUTPUT_BLEND_MODE_ADD" );
	tb_list ( tree, L"m_Children" );

}

void particles::template_ripple ( assets::kv3_tree& tree, bool from_killed ) {

	template_root ( tree, from_killed ? 1500 : 4 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );
	int32_t burst = tb_emit_burst ( tree, emitters, 1.0 );

	if ( from_killed ) {

		tb_number ( tree, burst, L"m_flInitFromKilledParentParticles", 0.5, false );
		tb_module ( tree, initializers, L"C_INIT_InitFromParentKilled" );

	}

	tb_range ( tree, initializers, L"C_INIT_RandomLifeTime", L"m_fLifetimeMin", L"m_fLifetimeMax", 0.45, 0.6, false );
	tb_range ( tree, initializers, L"C_INIT_RandomRadius", L"m_flRadiusMin", L"m_flRadiusMax", from_killed ? 8.0 : 30.0, from_killed ? 12.0 : 36.0, false );
	tb_range ( tree, initializers, L"C_INIT_RandomAlpha", L"m_nAlphaMin", L"m_nAlphaMax", 90.0, 130.0, true );

	int32_t color = tb_module ( tree, initializers, L"C_INIT_RandomColor" );

	tb_color ( tree, color, L"m_ColorMin", 170, 195, 230 );
	tb_color ( tree, color, L"m_ColorMax", 170, 195, 230 );

	int32_t grow = tb_module ( tree, operators, L"C_OP_InterpolateRadius" );

	tb_number ( tree, grow, L"m_flStartScale", 0.2, false );
	tb_number ( tree, grow, L"m_flEndScale", 1.0, false );
	tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeOutSimple" ), L"m_flFadeOutTime", 0.7, false );
	tb_module ( tree, operators, L"C_OP_Decay" );

	if ( !from_killed )
		tb_range ( tree, operators, L"C_OP_RestartAfterDuration", L"m_flDurationMin", L"m_flDurationMax", 1.2, 1.2, false );

	int32_t render = tb_module ( tree, renderers, L"C_OP_RenderSprites" );

	tb_string ( tree, render, L"m_nOrientationType", L"PARTICLE_ORIENTATION_WORLD_Z_ALIGNED" );
	tb_string ( tree, render, L"m_nOutputBlendMode", L"PARTICLE_OUTPUT_BLEND_MODE_ADD" );
	tb_list ( tree, L"m_Children" );

}

void particles::template_ring ( assets::kv3_tree& tree ) {

	template_root ( tree, 48 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );

	tb_number ( tree, tb_module ( tree, emitters, L"C_OP_MaintainEmitter" ), L"m_nParticlesToMaintain", 36.0, false );

	int32_t ring = tb_module ( tree, initializers, L"C_INIT_RingWave" );

	tb_number ( tree, ring, L"m_flInitialRadius", 48.0, false );
	tb_number ( tree, ring, L"m_flThickness", 2.0, false );
	tb_range ( tree, initializers, L"C_INIT_RandomLifeTime", L"m_fLifetimeMin", L"m_fLifetimeMax", 1.0, 1.6, false );
	tb_range ( tree, initializers, L"C_INIT_RandomRadius", L"m_flRadiusMin", L"m_flRadiusMax", 3.0, 5.0, false );

	int32_t color = tb_module ( tree, initializers, L"C_INIT_RandomColor" );

	tb_color ( tree, color, L"m_ColorMin", 120, 90, 255 );
	tb_color ( tree, color, L"m_ColorMax", 60, 200, 255 );
	tb_module ( tree, operators, L"C_OP_Decay" );

	int32_t spin = tb_module ( tree, operators, L"C_OP_MovementRotateParticleAroundAxis" );

	tb_vector ( tree, spin, L"m_vecRotAxis", 0.0, 0.0, 1.0 );
	tb_number ( tree, spin, L"m_flRotRate", 120.0, false );
	tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeInSimple" ), L"m_flFadeInTime", 0.2, false );
	tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeOutSimple" ), L"m_flFadeOutTime", 0.4, false );
	tb_string ( tree, tb_module ( tree, renderers, L"C_OP_RenderSprites" ), L"m_nOutputBlendMode", L"PARTICLE_OUTPUT_BLEND_MODE_ADD" );
	tb_list ( tree, L"m_Children" );

}

void particles::template_rain ( assets::kv3_tree& tree ) {

	template_root ( tree, 2000 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );

	tb_vector ( tree, tree.root, L"m_BoundingBoxMin", -140.0, -140.0, 0.0 );
	tb_vector ( tree, tree.root, L"m_BoundingBoxMax", 140.0, 140.0, 160.0 );
	tb_number ( tree, tb_module ( tree, emitters, L"C_OP_ContinuousEmitter" ), L"m_flEmitRate", 1100.0, false );

	int32_t box = tb_module ( tree, initializers, L"C_INIT_CreateWithinBox" );

	tb_vector ( tree, box, L"m_vecMin", -260.0, -260.0, 460.0 );
	tb_vector ( tree, box, L"m_vecMax", 260.0, 260.0, 560.0 );
	tb_range ( tree, initializers, L"C_INIT_RandomLifeTime", L"m_fLifetimeMin", L"m_fLifetimeMax", 1.5, 1.5, false );
	tb_range ( tree, initializers, L"C_INIT_RandomRadius", L"m_flRadiusMin", L"m_flRadiusMax", 1.0, 1.5, false );
	tb_range ( tree, initializers, L"C_INIT_RandomAlpha", L"m_nAlphaMin", L"m_nAlphaMax", 200.0, 255.0, true );

	int32_t velocity = tb_module ( tree, initializers, L"C_INIT_VelocityRandom" );

	tb_vector ( tree, velocity, L"m_LocalCoordinateSystemSpeedMin", -70.0, -20.0, -1050.0 );
	tb_vector ( tree, velocity, L"m_LocalCoordinateSystemSpeedMax", -50.0, 20.0, -900.0 );
	tb_module ( tree, operators, L"C_OP_BasicMovement" );

	int32_t floor = tb_module ( tree, operators, L"C_OP_PlaneCull" );

	tb_vector ( tree, floor, L"m_vecPlaneDirection", 0.0, 0.0, 1.0 );
	tb_number ( tree, floor, L"m_flPlaneOffset", 0.0, false );
	tb_module ( tree, operators, L"C_OP_Decay" );

	int32_t render = tb_module ( tree, renderers, L"C_OP_RenderTrails" );

	tb_string ( tree, render, L"m_nOutputBlendMode", L"PARTICLE_OUTPUT_BLEND_MODE_ADD" );
	tb_number ( tree, render, L"m_flMaxLength", 70.0, false );
	tb_number ( tree, render, L"m_flOverbrightFactor", 2.0, false );
	tb_list ( tree, L"m_Children" );

}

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

void particles::template_flash ( assets::kv3_tree& tree, double size, double life_time ) {

	template_root ( tree, 4 );

	int32_t emitters = tb_list ( tree, L"m_Emitters" );
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t renderers = tb_list ( tree, L"m_Renderers" );

	tb_number ( tree, tb_module ( tree, emitters, L"C_OP_InstantaneousEmitter" ), L"m_nParticlesToEmit", 1.0, false );

	int32_t life = tb_module ( tree, initializers, L"C_INIT_RandomLifeTime" );

	tb_number ( tree, life, L"m_fLifetimeMin", life_time, false );
	tb_number ( tree, life, L"m_fLifetimeMax", life_time, false );

	int32_t radius = tb_module ( tree, initializers, L"C_INIT_RandomRadius" );

	tb_number ( tree, radius, L"m_flRadiusMin", size * 0.92, false );
	tb_number ( tree, radius, L"m_flRadiusMax", size * 1.08, false );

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

			template_flash ( tree, 120.0, 0.25 );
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

		case effect_template::DUST:
			template_dust ( tree );
			break;

		case effect_template::EMBERS:
			template_embers ( tree );
			break;

		case effect_template::MAGIC_RING:
			template_ring ( tree );
			break;

		case effect_template::MUZZLE_FLASH:
		case effect_template::WATER_SPLASH:
		case effect_template::RAIN: {

			const wchar_t* parts [ 2 ] = { kind == effect_template::MUZZLE_FLASH ? L"_sparks" : L"_splash", L"_ripple" };
			int32_t children = kind == effect_template::MUZZLE_FLASH ? 1 : 2;
			base::writer paths [ 2 ];

			for ( int32_t k = 0; k < children; k++ )
				paths [ k ].add ( L"particles/" ).add ( name ).add ( parts [ k ] ).add ( L".vpcf" );

			if ( kind == effect_template::MUZZLE_FLASH )
				template_flash ( tree, 22.0, 0.06 );
			else if ( kind == effect_template::WATER_SPLASH )
				template_droplets ( tree, false, 28, 220.0 );
			else
				template_rain ( tree );

			for ( int32_t k = 0; k < children; k++ )
				template_child ( tree, paths [ k ].text ( ), 0.0 );

			add ( tree, root_path.text ( ) );

			if ( kind == effect_template::MUZZLE_FLASH ) {

				template_sparks ( tree, 24, false );
				add ( tree, paths [ 0 ].text ( ) );

			} else {

				if ( kind == effect_template::RAIN ) {

					template_droplets ( tree, true, 4, 150.0 );
					add ( tree, paths [ 0 ].text ( ) );

				} else {

					template_droplets ( tree, false, 10, 120.0 );
					add ( tree, paths [ 0 ].text ( ) );

				}

				template_ripple ( tree, kind == effect_template::RAIN );
				add ( tree, paths [ 1 ].text ( ) );

			}

			return;

		}

		default:
			default_system ( tree );
			break;

	}

	add ( tree, root_path.text ( ) );

}