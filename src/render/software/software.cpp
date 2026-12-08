#include "render/software/software.h"

#if !defined ( _WIN32 )

#include "render/png/png.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const render::software_role_spec render::software_role_specs [ static_cast < int32_t > ( render::font::COUNT ) ] = {
	{ 0, false, 12.0f, 0.0f },
	{ 0, true, 12.0f, 0.0f },
	{ 0, false, 11.0f, 0.0f },
	{ 0, true, 11.0f, 0.0f },
	{ 0, true, 10.0f, 0.05f },
	{ 0, true, 12.5f, 0.0f },
	{ 1, true, 20.0f, -0.01f },
	{ 1, true, 28.0f, -0.015f },
	{ 2, false, 13.0f, 0.0f },
	{ 2, true, 13.0f, 0.0f },
	{ 2, false, 12.0f, 0.0f },
	{ 0, true, 12.0f, 0.0f },
	{ 3, false, 13.0f, 0.0f }
};

const wchar_t* const render::software_regular_names [ 8 ] = { L"Ubuntu-R.ttf", L"UbuntuSans-Regular.ttf", L"NotoSans-Regular.ttf", L"DejaVuSans.ttf", L"LiberationSans-Regular.ttf", L"Cantarell-Regular.ttf", L"segoeui.ttf", L"arial.ttf" };
const wchar_t* const render::software_bold_names [ 10 ] = { L"Ubuntu-M.ttf", L"Ubuntu-B.ttf", L"UbuntuSans-Medium.ttf", L"NotoSans-SemiBold.ttf", L"NotoSans-Bold.ttf", L"DejaVuSans-Bold.ttf", L"LiberationSans-Bold.ttf", L"seguisb.ttf", L"segoeuib.ttf", L"arialbd.ttf" };
const wchar_t* const render::software_mono_names [ 7 ] = { L"UbuntuMono-R.ttf", L"UbuntuSansMono-Regular.ttf", L"NotoSansMono-Regular.ttf", L"DejaVuSansMono.ttf", L"LiberationMono-Regular.ttf", L"consola.ttf", L"cour.ttf" };
const wchar_t* const render::software_mono_bold_names [ 7 ] = { L"UbuntuMono-B.ttf", L"UbuntuSansMono-Bold.ttf", L"NotoSansMono-Bold.ttf", L"DejaVuSansMono-Bold.ttf", L"LiberationMono-Bold.ttf", L"consolab.ttf", L"courbd.ttf" };
const wchar_t* const render::software_icon_names [ 3 ] = { L"SegoeIcons.ttf", L"segmdl2.ttf", L"PlumbIcons.ttf" };

bool render::software_search ( const wchar_t* folder, const wchar_t* name, wchar_t* out, int32_t room, int32_t depth ) {

	base::list < platform::folder_entry > entries;

	if ( depth > 5 || !platform::list_folder ( folder, entries ) )
		return false;

	for ( const platform::folder_entry& item : entries ) {

		if ( !item.folder && base::compare_folded ( item.name.get ( ), name ) == 0 ) {

			base::writer path;

			path.add ( folder ).add ( L"/" ).add ( item.name.get ( ) );
			base::copy_text ( path.text ( ), out, room );

			return true;

		}

	}

	for ( const platform::folder_entry& item : entries ) {

		if ( !item.folder )
			continue;

		base::writer path;

		path.add ( folder ).add ( L"/" ).add ( item.name.get ( ) );

		if ( software_search ( path.text ( ), name, out, room, depth + 1 ) )
			return true;

	}

	return false;

}

render::raster_store& render::software_store_of ( void* state ) {

	return *static_cast < render::raster_store* > ( state );

}

void render::software_release_layout ( render::text_layout*& layout ) {

	delete layout;
	layout = nullptr;

}

bool render::find_font ( const wchar_t* const* names, int32_t count, wchar_t* out, int32_t room ) {

	wchar_t home [ 512 ] = { };
	int32_t home_length = platform::environment ( L"HOME", home, 480 );
	base::writer local;
	base::writer dot;

	if ( home_length ) {

		local.add ( home ).add ( L"/.local/share/fonts" );
		dot.add ( home ).add ( L"/.fonts" );

	}

	const wchar_t* folders [ 5 ] = { L"/usr/share/fonts", L"/usr/local/share/fonts", home_length ? local.text ( ) : L"", home_length ? dot.text ( ) : L"", L"C:\\Windows\\Fonts" };

	for ( int32_t n = 0; n < count; n++ ) {

		for ( const wchar_t* folder : folders ) {

			if ( folder [ 0 ] && software_search ( folder, names [ n ], out, room, 0 ) )
				return true;

		}

	}

	return false;

}

void render::build_layout ( raster_store& store, const wchar_t* text, int32_t role, float max_width, bool wrap, text_entry& entry ) {

	const role_font& spec = store.roles [ role ];
	const typeface& face = store.faces [ spec.face ];
	text_layout* made = new text_layout ( );
	float scale = spec.size / face.units;
	float line_height = ( face.ascent - face.descent + face.gap ) * scale;
	float baseline = face.ascent * scale;
	int32_t length = base::text_length ( text );
	float pen = 0.0f;
	float widest = 0.0f;
	int32_t line = 0;
	uint16_t previous = 0;
	int32_t line_start = 0;
	int32_t last_space = -1;

	made->face = spec.face;
	made->size = spec.size;

	auto glyph_of = [ & ] ( wchar_t c ) {

		uint16_t index = face.glyph_index ( static_cast < uint32_t > ( c ) );

		return index;

	};

	for ( int32_t i = 0; i < length; i++ ) {

		wchar_t c = text [ i ];

		if ( c == L'\n' ) {

			widest = base::max ( widest, pen );
			pen = 0.0f;
			line++;
			previous = 0;
			line_start = made->glyphs.count ( );
			last_space = -1;

			continue;

		}

		if ( c == L'\t' )
			c = L' ';

		uint16_t index = glyph_of ( c );

		if ( previous )
			pen += face.kerning ( previous, index ) * scale;

		float step = face.advance ( index ) * scale + spec.tracking;

		if ( wrap && max_width > 0.0f && pen + step > max_width && c != L' ' && last_space > line_start ) {

			float shift = made->glyphs [ static_cast < size_t > ( last_space ) ].x + face.advance ( glyph_of ( L' ' ) ) * scale + spec.tracking;

			widest = base::max ( widest, made->glyphs [ static_cast < size_t > ( last_space ) ].x );
			line++;

			for ( int32_t k = last_space + 1; k < made->glyphs.count ( ); k++ ) {

				made->glyphs [ static_cast < size_t > ( k ) ].x -= shift;
				made->glyphs [ static_cast < size_t > ( k ) ].y = baseline + static_cast < float > ( line ) * line_height;

			}

			pen -= shift;
			line_start = last_space + 1;
			last_space = -1;

		}

		layout_glyph& item = made->glyphs.emplace ( );

		item.index = index;
		item.x = pen;
		item.y = baseline + static_cast < float > ( line ) * line_height;

		if ( c == L' ' )
			last_space = made->glyphs.count ( ) - 1;

		pen += step;
		previous = index;

	}

	widest = base::max ( widest, pen );

	if ( !wrap && max_width > 0.0f && widest > max_width ) {

		uint16_t dots = glyph_of ( 0x2026 );
		float dots_width = dots ? face.advance ( dots ) * scale : face.advance ( glyph_of ( L'.' ) ) * scale * 3.0f;
		int32_t keep = 0;

		while ( keep < made->glyphs.count ( ) ) {

			const layout_glyph& item = made->glyphs [ static_cast < size_t > ( keep ) ];
			float right = item.x + face.advance ( item.index ) * scale;

			if ( right + dots_width > max_width )
				break;

			keep++;

		}

		float end = keep ? made->glyphs [ static_cast < size_t > ( keep - 1 ) ].x + face.advance ( made->glyphs [ static_cast < size_t > ( keep - 1 ) ].index ) * scale : 0.0f;

		made->glyphs.resize ( static_cast < size_t > ( keep ) );

		if ( dots ) {

			layout_glyph& item = made->glyphs.emplace ( );

			item.index = dots;
			item.x = end;
			item.y = baseline;

		} else {

			uint16_t dot = glyph_of ( L'.' );

			for ( int32_t k = 0; k < 3; k++ ) {

				layout_glyph& item = made->glyphs.emplace ( );

				item.index = dot;
				item.x = end + static_cast < float > ( k ) * dots_width / 3.0f;
				item.y = baseline;

			}

		}

		widest = end + dots_width;

	}

	entry.layout = made;
	entry.width = widest;
	entry.height = static_cast < float > ( line + 1 ) * line_height;
	entry.baseline = baseline;
	entry.cap = face.cap * scale;

}

const render::glyph_bitmap* render::cached_bitmap ( raster_store& store, int32_t face, uint16_t glyph, float pixel_size, float fraction ) {

	uint64_t size_key = static_cast < uint64_t > ( pixel_size * 16.0f + 0.5f );
	uint64_t fraction_key = static_cast < uint64_t > ( fraction * 4.0f + 0.5f ) & 3;
	uint64_t key = ( ( static_cast < uint64_t > ( face ) + 1 ) << 56 ) ^ ( static_cast < uint64_t > ( glyph ) << 32 ) ^ ( size_key << 4 ) ^ fraction_key;
	uint64_t mixed = key * 0x9E3779B97F4A7C15ull;
	int32_t slot = static_cast < int32_t > ( mixed >> 51 ) & ( software_cache_room - 1 );

	if ( store.cache.empty ( ) )
		store.cache.resize ( software_cache_room );

	for ( int32_t probe = 0; probe < software_cache_room; probe++ ) {

		cached_glyph& item = store.cache [ static_cast < size_t > ( slot ) ];

		if ( item.key == key )
			return &item.bitmap;

		if ( !item.key )
			break;

		slot = ( slot + 1 ) & ( software_cache_room - 1 );

	}

	if ( store.cached > software_cache_room * 3 / 4 ) {

		store.cache.clear ( );
		store.cache.resize ( software_cache_room );
		store.cached = 0;
		slot = static_cast < int32_t > ( mixed >> 51 ) & ( software_cache_room - 1 );

	}

	cached_glyph& item = store.cache [ static_cast < size_t > ( slot ) ];
	outline shape;

	item.key = key;
	store.cached++;

	if ( face == 5 ) {

		if ( symbol_outline ( glyph, shape ) )
			rasterize ( shape, pixel_size / symbol_units, static_cast < float > ( fraction_key ) * 0.25f, item.bitmap );

		return &item.bitmap;

	}

	const typeface& source = store.faces [ face ];

	if ( source.glyph_outline ( glyph, shape ) )
		rasterize ( shape, pixel_size / source.units, static_cast < float > ( fraction_key ) * 0.25f, item.bitmap );

	return &item.bitmap;

}

void render::draw_layout ( raster_store& store, pixel_target& target, const text_item& item ) {

	const text_layout* layout = item.layout;

	if ( !layout )
		return;

	float pixel_size = layout->size * item.scale;

	for ( const layout_glyph& glyph : layout->glyphs ) {

		float px = item.x + glyph.x * item.scale;
		float py = item.y + glyph.y * item.scale;
		float whole = math::floor ( px );
		float fraction = px - whole;
		int32_t step = static_cast < int32_t > ( fraction * 4.0f + 0.5f );

		if ( step >= 4 ) {

			whole += 1.0f;
			step = 0;

		}

		const glyph_bitmap* bitmap = cached_bitmap ( store, layout->face, glyph.index, pixel_size, static_cast < float > ( step ) * 0.25f );

		if ( !bitmap || !bitmap->width )
			continue;

		raster_mask ( target, *bitmap, static_cast < int32_t > ( whole ) + bitmap->left, static_cast < int32_t > ( math::round ( py ) ) + bitmap->top, item.tint, item.clip );

	}

}

bool render::gpu::setup ( bool force_software ) {

	software = force_software || true;

	if ( !raster_state )
		raster_state = new raster_store ( );

	if ( !entries )
		entries = new text_entry [ entry_room ];

	return set_fonts ( );

}

bool render::gpu::healthy ( ) const {

	return raster_state != nullptr;

}

void render::gpu::shutdown ( ) {

	for ( int32_t i = 0; i < entry_room && entries; i++ )
		software_release_layout ( entries [ i ].layout );

	delete [ ] entries;
	entries = nullptr;
	delete static_cast < raster_store* > ( raster_state );
	raster_state = nullptr;

}

bool render::gpu::set_fonts ( ) {

	raster_store& store = software_store_of ( raster_state );

	for ( int32_t i = 0; i < entry_room && entries; i++ ) {

		software_release_layout ( entries [ i ].layout );
		entries [ i ] = text_entry ( );

	}

	entry_count = 0;
	store.cache.clear ( );
	store.cached = 0;

	const wchar_t* const* lists [ 5 ] = { software_regular_names, software_bold_names, software_mono_names, software_mono_bold_names, software_icon_names };
	const int32_t counts [ 5 ] = { 8, 10, 7, 7, 3 };

	for ( int32_t f = 0; f < 5; f++ ) {

		if ( store.present [ f ] )
			continue;

		wchar_t path [ 1024 ];

		if ( find_font ( lists [ f ], counts [ f ], path, 1024 ) )
			store.present [ f ] = store.faces [ f ].load ( path );

		if ( ( f == 0 || f == 2 ) && store.present [ f ] ) {

			const wchar_t* name = path;

			for ( const wchar_t* at = path; *at; at++ ) {

				if ( *at == L'/' || *at == L'\\' )
					name = at + 1;

			}

			base::copy_text ( name, family_used [ f == 0 ? 0 : 1 ], 64 );

			if ( f == 2 )
				base::copy_text ( name, family_used [ 2 ], 64 );

		}

	}

	if ( !store.present [ 1 ] && store.present [ 0 ] ) {

		store.faces [ 1 ] = store.faces [ 0 ];
		store.present [ 1 ] = true;

	}

	if ( !store.present [ 2 ] && store.present [ 0 ] ) {

		store.faces [ 2 ] = store.faces [ 0 ];
		store.present [ 2 ] = true;

	}

	if ( !store.present [ 3 ] && store.present [ 2 ] ) {

		store.faces [ 3 ] = store.faces [ 2 ];
		store.present [ 3 ] = true;

	}

	for ( int32_t f = 0; f < 4; f++ )
		if ( store.present [ f ] )
			store.faces [ f ].set_weight ( software_face_weights [ f ] );

	const int32_t group_of [ 4 ] = { 0, 0, 1, 2 };
	const float base_size [ 3 ] = { 12.0f, 13.0f, 13.0f };

	for ( int32_t i = 0; i < static_cast < int32_t > ( font::COUNT ); i++ ) {

		const software_role_spec& spec = software_role_specs [ i ];
		role_font& role = store.roles [ i ];
		int32_t group = group_of [ spec.family ];

		role.face = spec.family >= 2 ? ( spec.bold ? 3 : 2 ) : ( spec.bold ? 1 : 0 );
		role.size = spec.size;

		if ( font_sizes [ group ] >= 6.0f && i != static_cast < int32_t > ( font::BRAND ) )
			role.size = role.size * font_sizes [ group ] / base_size [ group ];

		role.tracking = spec.tracking * role.size;
		caps [ i ] = store.present [ role.face ] ? store.faces [ role.face ].cap / store.faces [ role.face ].units * role.size : role.size * 0.7f;
		tracking [ i ] = role.tracking;

	}

	glyph_count = 0;

	return store.present [ 0 ];

}

bool render::gpu::has_family ( const wchar_t* name ) {

	if ( !name || !name [ 0 ] )
		return false;

	for ( int32_t g = 0; g < 3; g++ ) {

		if ( base::compare_folded ( family_used [ g ], name ) == 0 )
			return true;

	}

	return false;

}

bool render::gpu::scene_mesh ( const float* vertices, int32_t vertex_count, const uint32_t* indices, int32_t index_count ) {

	return false;

}

bool render::gpu::scene_texture ( int32_t slot, const uint8_t* data, int32_t texture_width, int32_t texture_height, int32_t format ) {

	return false;

}

void render::gpu::scene_forget_textures ( ) {

}

void render::gpu::scene_parts ( const int32_t* parts, int32_t count ) {

}

bool render::gpu::scene_lines ( const float* vertices, int32_t count ) {

	return false;

}

bool render::gpu::scene_update_vertices ( const float* vertices, int32_t count ) {

	return false;

}

bool render::gpu::scene_render ( const float* matrix, const float* light, const float* eye, int32_t target_width, int32_t target_height, color background ) {

	return false;

}

bool render::gpu::scene_ready ( ) const {

	return false;

}

bool render::gpu::scene_read ( base::list < uint8_t >& bgra, int32_t& read_width, int32_t& read_height ) {

	bgra.clear ( );
	read_width = 0;
	read_height = 0;

	return false;

}

bool render::gpu::picture_upload ( const uint8_t* bgra, int32_t picture_width, int32_t picture_height ) {

	return bgra && picture_width > 0 && picture_height > 0 && false;

}

void render::gpu::picture_forget ( ) {

}

bool render::gpu::brand_upload ( const uint8_t* bgra, int32_t edge ) {

	if ( !bgra || edge <= 0 || !raster_state )
		return false;

	raster_store& store = software_store_of ( raster_state );
	size_t total = static_cast < size_t > ( edge ) * static_cast < size_t > ( edge ) * 4;

	store.brand.resize ( total );

	for ( size_t i = 0; i < total; i++ )
		store.brand [ i ] = bgra [ i ];

	store.brand_edge = edge;

	return true;

}

bool render::gpu::brand_ready ( ) const {

	return raster_state && software_store_of ( raster_state ).brand_edge > 0;

}

void render::gpu::scene_mode ( scene_view mode ) {

	scene_render_mode = static_cast < int32_t > ( mode );

}

void render::gpu::scene_material_flags ( int32_t material, int32_t flags ) {

	if ( material >= 0 && material < scene_material_slots )
		scene_flags [ material ] = flags;

}

bool render::gpu::particle_texture ( int32_t slot, const uint8_t* data, int32_t texture_width, int32_t texture_height, int32_t format ) {

	return slot >= 0 && data && texture_width > 0 && texture_height > 0 && format > 0 && false;

}

bool render::gpu::particle_upload ( const float* vertices, int32_t count, const int32_t* batches, int32_t batch_count ) {

	return vertices && count > 0 && batches && batch_count > 0 && false;

}

void render::gpu::scene_show_mesh ( bool shown ) {

	scene_mesh_shown = shown;

}

void render::gpu::scene_shadow_bounds ( const float* center, float radius, bool enabled ) {

	for ( int32_t i = 0; i < 3; i++ )
		scene_bounds [ i ] = center [ i ];

	scene_bounds [ 3 ] = radius;
	scene_shadows = enabled;

}

bool render::gpu::prepare ( int32_t target_width, int32_t target_height ) {

	raster_store& store = software_store_of ( raster_state );

	width = target_width;
	height = target_height;

	size_t wanted = static_cast < size_t > ( base::max ( target_width, 1 ) ) * static_cast < size_t > ( base::max ( target_height, 1 ) ) * 4;

	if ( store.chrome_pixels.size ( ) != wanted )
		store.chrome_pixels.resize ( wanted );

	chrome.pixels = store.chrome_pixels.data ( );
	chrome.width = base::max ( target_width, 1 );
	chrome.height = base::max ( target_height, 1 );

	return true;

}

void render::gpu::draw ( canvas& source, surface& target, const surface*, bool clear, color clear_color ) {

	if ( !target.pixels )
		return;

	raster_store& store = software_store_of ( raster_state );
	pixel_target pixels;

	pixels.pixels = target.pixels;
	pixels.width = target.width;
	pixels.height = target.height;

	if ( clear )
		raster_clear ( pixels, clear_color );

	for ( const command& item : source.commands ) {

		if ( item.type == 0 ) {

			for ( int32_t q = item.first; q < item.first + item.count; q++ ) {

				const quad& shape = source.quads [ static_cast < size_t > ( q ) ];

				if ( static_cast < int32_t > ( shape.shape [ 3 ] ) == static_cast < int32_t > ( kind::BRAND ) ) {

					if ( store.brand_edge > 0 )
						raster_image ( pixels, shape, store.brand.data ( ), store.brand_edge, store.brand_edge );

					continue;

				}

				raster_quad ( pixels, shape );

			}

		} else if ( item.type == 1 )
			draw_layout ( store, pixels, source.texts [ static_cast < size_t > ( item.first ) ] );
		else if ( item.type == 2 ) {

			const glyph_item& glyph = source.glyphs [ static_cast < size_t > ( item.first ) ];
			float pixel_size = glyph.size * glyph.scale;
			float whole = math::floor ( glyph.x );
			int32_t step = static_cast < int32_t > ( ( glyph.x - whole ) * 4.0f + 0.5f ) & 3;
			const glyph_bitmap* bitmap = cached_bitmap ( store, store.present [ 4 ] ? 4 : 5, glyph.index, pixel_size, static_cast < float > ( step ) * 0.25f );

			if ( bitmap && bitmap->width )
				raster_mask ( pixels, *bitmap, static_cast < int32_t > ( whole ) + bitmap->left, static_cast < int32_t > ( math::round ( glyph.y ) ) + bitmap->top, glyph.tint, glyph.clip );

		}

	}

}

void render::gpu::next_frame ( ) {

	frame++;

	if ( entry_count < entry_room / 2 )
		return;

	text_entry* kept = new text_entry [ entry_room ];
	int32_t count = 0;

	for ( int32_t i = 0; i < entry_room; i++ ) {

		text_entry& entry = entries [ i ];

		if ( !entry.layout )
			continue;

		if ( entry.used + 20 < frame ) {

			software_release_layout ( entry.layout );

			continue;

		}

		int32_t slot = static_cast < int32_t > ( entry.key & static_cast < uint64_t > ( entry_room - 1 ) );

		while ( kept [ slot ].layout )
			slot = ( slot + 1 ) & ( entry_room - 1 );

		kept [ slot ] = entry;
		count++;

	}

	delete [ ] entries;
	entries = kept;
	entry_count = count;

}

uint64_t render::text_key ( const wchar_t* text, font role, float max_width ) {

	uint64_t hash = 0xCBF29CE484222325ull;

	for ( int32_t i = 0; text [ i ]; i++ ) {

		hash ^= static_cast < uint64_t > ( text [ i ] );
		hash *= 0x100000001B3ull;

	}

	hash ^= static_cast < uint64_t > ( role ) * 0x9E3779B97F4A7C15ull;
	hash *= 0x100000001B3ull;
	hash ^= static_cast < uint64_t > ( static_cast < int64_t > ( max_width * 2.0f ) + 7 ) * 0xC2B2AE3D27D4EB4Full;
	hash *= 0x100000001B3ull;

	return hash ? hash : 1;

}

render::text_entry* render::gpu::layout ( const wchar_t* text, font role, float max_width, bool wrap ) {

	if ( !text || !text [ 0 ] || !raster_state || !software_store_of ( raster_state ).present [ 0 ] ) {

		blank_entry = text_entry ( );

		return &blank_entry;

	}

	max_width = max_width > 0.0f ? math::floor ( max_width * 2.0f ) * 0.5f : 0.0f;

	uint64_t key = text_key ( text, role, max_width ) ^ ( wrap ? 0x5DEECE66Dull : 0ull );
	int32_t slot = static_cast < int32_t > ( key & static_cast < uint64_t > ( entry_room - 1 ) );

	for ( int32_t probe = 0; probe < entry_room; probe++ ) {

		text_entry& entry = entries [ slot ];

		if ( !entry.layout )
			break;

		if ( entry.key == key ) {

			entry.used = frame;

			return &entry;

		}

		slot = ( slot + 1 ) & ( entry_room - 1 );

	}

	if ( entry_count >= entry_room - 64 ) {

		blank_entry = text_entry ( );

		return &blank_entry;

	}

	text_entry& entry = entries [ slot ];

	build_layout ( software_store_of ( raster_state ), text, static_cast < int32_t > ( role ), max_width, wrap, entry );
	entry.key = key;
	entry.used = frame;
	entry_count++;

	return &entry;

}

const render::glyph_entry* render::gpu::glyph ( uint32_t code ) {

	for ( int32_t i = 0; i < glyph_count; i++ ) {

		if ( glyphs [ i ].code == code )
			return &glyphs [ i ];

	}

	if ( !raster_state || glyph_count >= 64 )
		return nullptr;

	raster_store& store = software_store_of ( raster_state );

	if ( !store.present [ 4 ] ) {

		outline drawn;

		if ( !symbol_outline ( code, drawn ) )
			return nullptr;

		glyph_entry& entry = glyphs [ glyph_count++ ];

		entry.code = code;
		entry.index = static_cast < uint16_t > ( code );
		entry.middle_x = 0.5f;
		entry.middle_y = 0.5f;

		return &entry;

	}

	const typeface& face = store.faces [ 4 ];
	uint16_t index = face.glyph_index ( code );
	outline shape;

	if ( !index || !face.glyph_outline ( index, shape ) || shape.points.empty ( ) )
		return nullptr;

	float min_x = 1e30f;
	float max_x = -1e30f;
	float min_y = 1e30f;
	float max_y = -1e30f;

	for ( const outline_point& p : shape.points ) {

		min_x = base::min ( min_x, p.x );
		max_x = base::max ( max_x, p.x );
		min_y = base::min ( min_y, p.y );
		max_y = base::max ( max_y, p.y );

	}

	glyph_entry& entry = glyphs [ glyph_count++ ];

	entry.code = code;
	entry.index = index;
	entry.middle_x = ( min_x + max_x ) * 0.5f / face.units;
	entry.middle_y = ( min_y + max_y ) * 0.5f / face.units;

	return &entry;

}

float render::gpu::cap_height ( font role ) const {

	return caps [ static_cast < int32_t > ( role ) ];

}

bool render::gpu::save ( const surface& source, const wchar_t* path, color underlay, int32_t save_width, int32_t save_height ) {

	if ( !source.pixels )
		return false;

	save_width = base::min ( save_width, source.width );
	save_height = base::min ( save_height, source.height );

	pixel_target pixels;
	base::list < uint8_t > bytes;

	pixels.pixels = source.pixels;
	pixels.width = source.width;
	pixels.height = source.height;
	bytes.resize ( static_cast < size_t > ( save_width ) * static_cast < size_t > ( save_height ) * 4 );
	raster_bgra ( pixels, bytes.data ( ), save_width * 4, save_width, save_height, underlay, true );

	return write_png ( path, bytes.data ( ), save_width, save_height );

}

#endif