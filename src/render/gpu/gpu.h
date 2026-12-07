#pragma once

#include "base/list/list.h"
#include "base/math/math.h"
#include "render/colors/colors.h"
#include "render/fonts/fonts.h"
#include "render/commands/commands.h"

struct HWND__;
struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11Texture2D;
struct ID3D11RenderTargetView;
struct ID3D11ShaderResourceView;
struct ID3D11Buffer;
struct ID3D11VertexShader;
struct ID3D11PixelShader;
struct ID3D11InputLayout;
struct ID3D11BlendState;
struct ID3D11RasterizerState;
struct ID3D11SamplerState;
struct ID3D11DepthStencilView;
struct ID3D11DepthStencilState;
struct IDXGISwapChain1;
struct IDXGIFactory2;
struct IDCompositionDevice;
struct IDCompositionTarget;
struct IDCompositionVisual;
struct IDCompositionSurface;
struct ID2D1Factory1;
struct ID2D1Device;
struct ID2D1DeviceContext;
struct ID2D1Bitmap1;
struct ID2D1SolidColorBrush;
struct IDWriteFactory;
struct IDWriteTextFormat;
struct IDWriteTextLayout;
struct IDWriteFontFace;
struct IDWriteRenderingParams;
struct IDWriteInlineObject;
struct IDWriteTypography;

namespace render {

	class canvas;

	constexpr int32_t scene_material_slots = 32;

	constexpr int32_t scene_map_count = 4;

	constexpr int32_t scene_texture_slots = scene_material_slots * scene_map_count;

	constexpr int32_t scene_flag_normal = 1;

	constexpr int32_t scene_flag_material = 2;

	constexpr int32_t scene_flag_occlusion = 4;

	constexpr int32_t scene_flag_hemi = 8;

	constexpr int32_t scene_flag_two_channel = 16;

	constexpr int32_t scene_flag_rough_only = 32;

	constexpr uint32_t scene_msaa_samples = 4;

	constexpr int32_t scene_shadow_size = 2048;

	constexpr int32_t particle_texture_slots = 32;

	constexpr uint32_t particle_stride = 9;

	enum class scene_view : int32_t {

		LIT,
		ALBEDO,
		NORMALS,
		UV,
		CLAY,
		WIREFRAME,
		OVERDRAW,
		ROUGHNESS,
		METALNESS,
		COUNT,

	};

	class gpu {

	public:

		bool setup ( bool force_software = false );

		bool healthy ( ) const;

		void shutdown ( );

		bool attach ( output& target, HWND__* window, int32_t width, int32_t height );

		bool resize ( output& target, int32_t width, int32_t height );

		void release ( output& target );

		void present ( output& target, const surface& source );

		void commit ( );

		void finish ( );

		bool prepare ( int32_t width, int32_t height );

		void draw ( canvas& source, surface& target, const surface* backdrop, bool clear, color clear_color );


		void blur ( );

		bool make_covers ( const cover_spec* specs, int32_t count, int32_t total, int32_t size );

		bool upload_cover ( int32_t slot, const uint8_t* pixels );

		bool make_thumbs ( int32_t total, int32_t size );

		bool upload_thumb ( int32_t slot, const uint8_t* pixels );

		text_entry* layout ( const wchar_t* text, font role, float max_width, bool wrap = false );

		const glyph_entry* glyph ( uint32_t code );

		float cap_height ( font role ) const;

		void next_frame ( );

		bool make_surface ( surface& result, int32_t width, int32_t height, bool drawable );

		void free_surface ( surface& target );

		bool save ( const surface& source, const wchar_t* path, color underlay, int32_t width, int32_t height );

		bool set_fonts ( );

		bool has_family ( const wchar_t* name );

		bool scene_mesh ( const float* vertices, int32_t vertex_count, const uint32_t* indices, int32_t index_count );

		bool scene_texture ( int32_t slot, const uint8_t* data, int32_t width, int32_t height, int32_t format );

		void scene_forget_textures ( );

		void scene_parts ( const int32_t* parts, int32_t count );

		bool scene_lines ( const float* vertices, int32_t count );

		bool scene_update_vertices ( const float* vertices, int32_t count );

		bool scene_render ( const float* matrix, const float* light, const float* eye, int32_t width, int32_t height, color background );

		bool scene_read ( base::list < uint8_t >& bgra, int32_t& read_width, int32_t& read_height );

		bool scene_ready ( ) const;

		void scene_mode ( scene_view mode );

		void scene_material_flags ( int32_t material, int32_t flags );

		void scene_shadow_bounds ( const float* center, float radius, bool enabled );

		bool particle_texture ( int32_t slot, const uint8_t* data, int32_t texture_width, int32_t texture_height, int32_t format );

		bool particle_upload ( const float* vertices, int32_t count, const int32_t* batches, int32_t batch_count );

		void scene_show_mesh ( bool shown );

		bool picture_upload ( const uint8_t* bgra, int32_t picture_width, int32_t picture_height );

		void picture_forget ( );

		bool brand_upload ( const uint8_t* bgra, int32_t edge );

		bool brand_ready ( ) const;

		wchar_t font_names [ 3 ] [ 64 ] = { };
		float font_sizes [ 3 ] = { };
		wchar_t family_used [ 3 ] [ 64 ] = { };
		surface scene;
		surface chrome;
		surface blurred;
		int32_t width = 0;
		int32_t height = 0;
		bool software = false;
		void* raster_state = nullptr;

	private:

		bool create ( bool use_software );

		bool make_shaders ( );

		bool make_fonts ( );

		void bind_quads ( ID3D11RenderTargetView* target, int32_t target_width, int32_t target_height, const surface* backdrop, canvas& source );

		void run ( canvas& source, ID3D11RenderTargetView* target, ID2D1Bitmap1* bitmap, int32_t target_width, int32_t target_height, const surface* backdrop );

		void words ( canvas& source, const command& item, bool& clipped, float* active );

		base::list < int32_t > held_commands;

		void post ( ID3D11PixelShader* shader, const surface& source, const surface& target, float spread );

		ID3D11Device* device = nullptr;
		ID3D11DeviceContext* context = nullptr;
		IDXGIFactory2* factory = nullptr;
		IDCompositionDevice* composition = nullptr;
		ID2D1Factory1* d2d = nullptr;
		ID2D1Device* d2d_device = nullptr;
		ID2D1DeviceContext* d2d_context = nullptr;
		ID2D1SolidColorBrush* brush = nullptr;
		IDWriteFactory* dwrite = nullptr;
		IDWriteRenderingParams* text_params = nullptr;
		IDWriteRenderingParams* icon_params = nullptr;
		IDWriteTextFormat* formats [ static_cast < int32_t > ( font::COUNT ) ] = { };
		IDWriteInlineObject* ellipsis [ static_cast < int32_t > ( font::COUNT ) ] = { };
		float caps [ static_cast < int32_t > ( font::COUNT ) ] = { };
		float tracking [ static_cast < int32_t > ( font::COUNT ) ] = { };
		IDWriteTypography* tabular = nullptr;
		IDWriteFontFace* icon_face = nullptr;
		ID3D11VertexShader* ui_vs = nullptr;
		ID3D11PixelShader* ui_ps = nullptr;
		ID3D11InputLayout* ui_layout = nullptr;
		ID3D11VertexShader* full_vs = nullptr;
		ID3D11PixelShader* down_ps = nullptr;
		ID3D11PixelShader* up_ps = nullptr;
		ID3D11PixelShader* cover_ps = nullptr;
		ID3D11Buffer* instances = nullptr;
		int32_t instance_room = 0;
		ID3D11Buffer* frame_constants = nullptr;
		ID3D11Buffer* post_constants = nullptr;
		ID3D11BlendState* blend = nullptr;
		ID3D11BlendState* opaque = nullptr;
		ID3D11RasterizerState* raster = nullptr;
		ID3D11SamplerState* sampler = nullptr;
		ID3D11Texture2D* covers = nullptr;
		ID3D11ShaderResourceView* cover_view = nullptr;
		int32_t cover_size = 0;
		int32_t cover_slots = 0;
		int32_t cover_mips = 0;
		ID3D11Texture2D* thumbs = nullptr;
		ID3D11ShaderResourceView* thumb_view = nullptr;
		int32_t thumb_size = 0;
		int32_t thumb_slots = 0;
		int32_t thumb_mips = 0;
		surface down [ 4 ];
		surface up [ 3 ];
		bool make_scene_target ( int32_t target_width, int32_t target_height );

		bool make_texture ( const uint8_t* data, int32_t texture_width, int32_t texture_height, int32_t format, ID3D11Texture2D*& texture, ID3D11ShaderResourceView*& view );

		void draw_particles ( const float* matrix, const float* eye, ID3D11RenderTargetView* target );
		ID3D11VertexShader* scene_vs = nullptr;
		ID3D11PixelShader* scene_ps = nullptr;
		ID3D11InputLayout* scene_layout = nullptr;
		ID3D11Buffer* scene_vertices = nullptr;
		ID3D11Buffer* scene_indices = nullptr;
		ID3D11Buffer* scene_constants = nullptr;
		ID3D11Texture2D* scene_colors [ scene_texture_slots ] = { };
		ID3D11ShaderResourceView* scene_color_views [ scene_texture_slots ] = { };
		base::list < int32_t > scene_part_list;
		ID3D11Buffer* scene_line_buffer = nullptr;
		int32_t scene_line_count = 0;
		ID3D11DepthStencilState* scene_overlay_state = nullptr;
		ID3D11Texture2D* scene_depth = nullptr;
		ID3D11DepthStencilView* scene_depth_view = nullptr;
		ID3D11DepthStencilState* scene_depth_state = nullptr;
		ID3D11RasterizerState* scene_raster = nullptr;
		ID3D11RasterizerState* scene_wire_raster = nullptr;
		ID3D11BlendState* scene_additive = nullptr;
		int32_t scene_render_mode = 0;
		ID3D11Texture2D* scene_msaa = nullptr;
		ID3D11RenderTargetView* scene_msaa_target = nullptr;
		int32_t scene_samples = 1;
		ID3D11Texture2D* scene_shadow = nullptr;
		ID3D11DepthStencilView* scene_shadow_depth = nullptr;
		ID3D11ShaderResourceView* scene_shadow_view = nullptr;
		ID3D11SamplerState* scene_shadow_sampler = nullptr;
		ID3D11RasterizerState* scene_shadow_raster = nullptr;
		bool scene_shadows = true;
		bool scene_mesh_shown = true;
		ID3D11Texture2D* particle_colors [ particle_texture_slots ] = { };
		ID3D11ShaderResourceView* particle_views [ particle_texture_slots ] = { };
		ID3D11Buffer* particle_buffer = nullptr;
		int32_t particle_vertex_count = 0;
		base::list < int32_t > particle_batch_list;
		ID3D11VertexShader* particle_vs = nullptr;
		ID3D11PixelShader* particle_ps = nullptr;
		ID3D11InputLayout* particle_layout = nullptr;
		ID3D11BlendState* particle_mod = nullptr;
		ID3D11DepthStencilState* particle_depth = nullptr;
		float scene_bounds [ 4 ] = { };
		int32_t scene_flags [ scene_material_slots ] = { };
		ID3D11SamplerState* scene_sampler = nullptr;
		surface scene_target;
		int32_t scene_index_count = 0;
		ID3D11Texture2D* picture = nullptr;
		ID3D11ShaderResourceView* picture_view = nullptr;
		ID3D11Texture2D* brand = nullptr;
		ID3D11ShaderResourceView* brand_view = nullptr;
		ID3D11SamplerState* point_sampler = nullptr;
		text_entry* entries = nullptr;
		text_entry blank_entry;
		int32_t entry_count = 0;
		static constexpr int32_t entry_room = 16384;
		glyph_entry glyphs [ 64 ];
		int32_t glyph_count = 0;
		uint32_t frame = 1;

	};

	template < typename type >
	static void drop ( type*& value ) {

		if ( value ) {

			value->Release ( );
			value = nullptr;

		}

	}

	struct frame_data {

		float target_size [ 2 ];
		float source_size [ 2 ];
		float light [ 4 ];
		float tuning [ 4 ];

	};

	struct scene_data {

		float matrix [ 16 ];
		float light [ 4 ];
		float eye [ 4 ];
		float options [ 4 ];
		float shadow [ 16 ];

	};

	struct post_data {

		float texel [ 2 ];
		float spread;
		float unused;
		float colors [ 4 ] [ 4 ];
		float params [ 4 ];

	};

	bool resource ( int32_t id, const void*& data, uint32_t& size );

	struct font_role {

		int32_t family;
		int32_t weight;
		float size;
		float tracking;

	};

	int32_t round_up ( int32_t value, int32_t step );

	bool make_content ( IDCompositionDevice* composition, output& target, int32_t target_width, int32_t target_height );

	uint64_t text_key ( const wchar_t* text, font role, float max_width );

	IDWriteTextLayout*& gpu_written ( text_layout*& layout );

}