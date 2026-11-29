#include "render/software/software.h"

#if !defined ( _WIN32 )

bool render::gpu::setup ( bool force_software ) {

	software = force_software || true;

	return false;

}

bool render::gpu::healthy ( ) const {

	return false;

}

void render::gpu::shutdown ( ) {

}

bool render::gpu::prepare ( int32_t, int32_t ) {

	return false;

}

void render::gpu::draw ( canvas&, surface&, const surface*, bool, color ) {

}

void render::gpu::next_frame ( ) {

	frame++;

}

render::text_entry* render::gpu::layout ( const wchar_t*, font, float, bool ) {

	return nullptr;

}

const render::glyph_entry* render::gpu::glyph ( uint32_t ) {

	return nullptr;

}

bool render::gpu::set_fonts ( ) {

	return false;

}

bool render::gpu::has_family ( const wchar_t* ) {

	return false;

}

bool render::gpu::save ( const surface&, const wchar_t*, color, int32_t, int32_t ) {

	return false;

}

#endif
