#include "render/gpu/gpu.h"
#include "render/camera/camera.h"
#include "render/canvas/canvas.h"
#include "base/strings/strings.h"
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <dwmapi.h>
#include <d2d1_1.h>
#include <dwrite_2.h>
#include <dcomp.h>
#include <wincodec.h>

IDWriteTextLayout*& render::gpu_written ( render::text_layout*& layout ) {

	return reinterpret_cast < IDWriteTextLayout*& > ( layout );

}

bool render::resource ( int32_t id, const void*& data, uint32_t& size ) {

	HMODULE module = GetModuleHandleW ( nullptr );
	HRSRC found = FindResourceW ( module, MAKEINTRESOURCEW ( id ), MAKEINTRESOURCEW ( 10 ) );

	if ( !found )
		return false;

	HGLOBAL loaded = LoadResource ( module, found );

	if ( !loaded )
		return false;

	data = LockResource ( loaded );
	size = SizeofResource ( module, found );

	return data && size;

}

bool render::gpu::setup ( bool force_software ) {

	if ( !force_software && create ( false ) )
		return true;

	shutdown ( );

	return create ( true );

}

bool render::gpu::healthy ( ) const {

	if ( !device || device->GetDeviceRemovedReason ( ) != S_OK )
		return false;

	BOOL valid = TRUE;

	return !composition || ( SUCCEEDED ( composition->CheckDeviceState ( &valid ) ) && valid );

}

bool render::gpu::create ( bool use_software ) {

	D3D_FEATURE_LEVEL levels [ ] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0 };

	software = use_software;

	if ( FAILED ( D3D11CreateDevice ( nullptr, software ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels, 2, D3D11_SDK_VERSION, &device, nullptr, &context ) ) )
		return false;

	IDXGIDevice* dxgi = nullptr;
	IDXGIAdapter* adapter = nullptr;

	if ( FAILED ( device->QueryInterface ( __uuidof ( IDXGIDevice ), reinterpret_cast < void** > ( &dxgi ) ) ) )
		return false;

	dxgi->GetAdapter ( &adapter );

	if ( !adapter || FAILED ( adapter->GetParent ( __uuidof ( IDXGIFactory2 ), reinterpret_cast < void** > ( &factory ) ) ) ) {

		drop ( adapter );
		drop ( dxgi );

		return false;

	}

	drop ( adapter );

	if ( FAILED ( DCompositionCreateDevice ( dxgi, __uuidof ( IDCompositionDevice ), reinterpret_cast < void** > ( &composition ) ) ) ) {

		drop ( dxgi );

		return false;

	}

	D2D1_FACTORY_OPTIONS options = { };

	options.debugLevel = D2D1_DEBUG_LEVEL_NONE;

	if ( FAILED ( D2D1CreateFactory ( D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof ( ID2D1Factory1 ), &options, reinterpret_cast < void** > ( &d2d ) ) ) ) {

		drop ( dxgi );

		return false;

	}

	if ( FAILED ( d2d->CreateDevice ( dxgi, &d2d_device ) ) ) {

		drop ( dxgi );

		return false;

	}

	drop ( dxgi );

	if ( FAILED ( d2d_device->CreateDeviceContext ( D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &d2d_context ) ) )
		return false;

	D2D1_COLOR_F white = { 1.0f, 1.0f, 1.0f, 1.0f };

	d2d_context->CreateSolidColorBrush ( &white, nullptr, &brush );
	d2d_context->SetTextAntialiasMode ( D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE );
	d2d_context->SetUnitMode ( D2D1_UNIT_MODE_PIXELS );

	if ( FAILED ( DWriteCreateFactory ( DWRITE_FACTORY_TYPE_SHARED, __uuidof ( IDWriteFactory ), reinterpret_cast < IUnknown** > ( &dwrite ) ) ) )
		return false;

	IDWriteFactory2* modern = nullptr;

	if ( SUCCEEDED ( dwrite->QueryInterface ( __uuidof ( IDWriteFactory2 ), reinterpret_cast < void** > ( &modern ) ) ) ) {

		IDWriteRenderingParams2* smooth = nullptr;

		if ( SUCCEEDED ( modern->CreateCustomRenderingParams ( 1.8f, 0.6f, 0.6f, 0.0f, DWRITE_PIXEL_GEOMETRY_FLAT, DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC, DWRITE_GRID_FIT_MODE_DISABLED, &smooth ) ) )
			text_params = smooth;

		modern->Release ( );

	}

	if ( !text_params )
		dwrite->CreateCustomRenderingParams ( 1.8f, 0.6f, 0.0f, DWRITE_PIXEL_GEOMETRY_FLAT, DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC, &text_params );

	if ( text_params )
		d2d_context->SetTextRenderingParams ( text_params );

	dwrite->CreateCustomRenderingParams ( 1.8f, 0.6f, 0.0f, DWRITE_PIXEL_GEOMETRY_FLAT, DWRITE_RENDERING_MODE_OUTLINE, &icon_params );

	if ( !make_shaders ( ) || !make_fonts ( ) )
		return false;

	entries = new text_entry [ entry_room ];

	return true;

}

bool render::gpu::make_shaders ( ) {

	const void* data = nullptr;
	uint32_t size = 0;

	if ( !resource ( 101, data, size ) || FAILED ( device->CreateVertexShader ( data, size, nullptr, &ui_vs ) ) )
		return false;

	D3D11_INPUT_ELEMENT_DESC elements [ ] = {
		{ "RECT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{ "SHAPE", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{ "FILL", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{ "STROKE", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{ "DATA", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 64, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{ "EXTRA", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 80, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		{ "CLIP", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 96, D3D11_INPUT_PER_INSTANCE_DATA, 1 }
	};

	if ( FAILED ( device->CreateInputLayout ( elements, 7, data, size, &ui_layout ) ) )
		return false;

	if ( !resource ( 102, data, size ) || FAILED ( device->CreatePixelShader ( data, size, nullptr, &ui_ps ) ) )
		return false;

	if ( !resource ( 103, data, size ) || FAILED ( device->CreateVertexShader ( data, size, nullptr, &full_vs ) ) )
		return false;

	if ( !resource ( 104, data, size ) || FAILED ( device->CreatePixelShader ( data, size, nullptr, &down_ps ) ) )
		return false;

	if ( !resource ( 105, data, size ) || FAILED ( device->CreatePixelShader ( data, size, nullptr, &up_ps ) ) )
		return false;

	if ( !resource ( 106, data, size ) || FAILED ( device->CreatePixelShader ( data, size, nullptr, &cover_ps ) ) )
		return false;

	if ( !resource ( 107, data, size ) || FAILED ( device->CreateVertexShader ( data, size, nullptr, &scene_vs ) ) )
		return false;

	D3D11_INPUT_ELEMENT_DESC scene_elements [ ] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 }
	};

	if ( FAILED ( device->CreateInputLayout ( scene_elements, 3, data, size, &scene_layout ) ) )
		return false;

	if ( !resource ( 108, data, size ) || FAILED ( device->CreatePixelShader ( data, size, nullptr, &scene_ps ) ) )
		return false;

	if ( !resource ( 109, data, size ) || FAILED ( device->CreateVertexShader ( data, size, nullptr, &particle_vs ) ) )
		return false;

	D3D11_INPUT_ELEMENT_DESC particle_elements [ ] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0 }
	};

	if ( FAILED ( device->CreateInputLayout ( particle_elements, 3, data, size, &particle_layout ) ) )
		return false;

	if ( !resource ( 110, data, size ) || FAILED ( device->CreatePixelShader ( data, size, nullptr, &particle_ps ) ) )
		return false;

	D3D11_BUFFER_DESC constants = { };

	constants.ByteWidth = sizeof ( frame_data );
	constants.Usage = D3D11_USAGE_DYNAMIC;
	constants.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	constants.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	if ( FAILED ( device->CreateBuffer ( &constants, nullptr, &frame_constants ) ) )
		return false;

	constants.ByteWidth = sizeof ( post_data );

	if ( FAILED ( device->CreateBuffer ( &constants, nullptr, &post_constants ) ) )
		return false;

	constants.ByteWidth = sizeof ( scene_data );

	if ( FAILED ( device->CreateBuffer ( &constants, nullptr, &scene_constants ) ) )
		return false;

	D3D11_TEXTURE2D_DESC shadow = { };
	D3D11_DEPTH_STENCIL_VIEW_DESC shadow_depth = { };
	D3D11_SHADER_RESOURCE_VIEW_DESC shadow_read = { };

	shadow.Width = static_cast < UINT > ( scene_shadow_size );
	shadow.Height = static_cast < UINT > ( scene_shadow_size );
	shadow.MipLevels = 1;
	shadow.ArraySize = 1;
	shadow.Format = DXGI_FORMAT_R32_TYPELESS;
	shadow.SampleDesc.Count = 1;
	shadow.Usage = D3D11_USAGE_DEFAULT;
	shadow.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
	shadow_depth.Format = DXGI_FORMAT_D32_FLOAT;
	shadow_depth.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	shadow_read.Format = DXGI_FORMAT_R32_FLOAT;
	shadow_read.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	shadow_read.Texture2D.MipLevels = 1;

	if ( FAILED ( device->CreateTexture2D ( &shadow, nullptr, &scene_shadow ) ) || FAILED ( device->CreateDepthStencilView ( scene_shadow, &shadow_depth, &scene_shadow_depth ) ) || FAILED ( device->CreateShaderResourceView ( scene_shadow, &shadow_read, &scene_shadow_view ) ) )
		return false;

	D3D11_SAMPLER_DESC comparing = { };

	comparing.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
	comparing.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
	comparing.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
	comparing.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
	comparing.BorderColor [ 0 ] = 1.0f;
	comparing.BorderColor [ 1 ] = 1.0f;
	comparing.BorderColor [ 2 ] = 1.0f;
	comparing.BorderColor [ 3 ] = 1.0f;
	comparing.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
	comparing.MaxLOD = D3D11_FLOAT32_MAX;

	if ( FAILED ( device->CreateSamplerState ( &comparing, &scene_shadow_sampler ) ) )
		return false;

	D3D11_RASTERIZER_DESC biased = { };

	biased.FillMode = D3D11_FILL_SOLID;
	biased.CullMode = D3D11_CULL_NONE;
	biased.DepthClipEnable = TRUE;
	biased.DepthBias = 600;
	biased.SlopeScaledDepthBias = 2.5f;
	biased.DepthBiasClamp = 0.01f;

	if ( FAILED ( device->CreateRasterizerState ( &biased, &scene_shadow_raster ) ) )
		return false;

	D3D11_DEPTH_STENCIL_DESC depth = { };

	depth.DepthEnable = TRUE;
	depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
	depth.DepthFunc = D3D11_COMPARISON_LESS;

	if ( FAILED ( device->CreateDepthStencilState ( &depth, &scene_depth_state ) ) )
		return false;

	depth.DepthEnable = FALSE;
	depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;

	if ( FAILED ( device->CreateDepthStencilState ( &depth, &scene_overlay_state ) ) )
		return false;

	D3D11_SAMPLER_DESC wrapping = { };

	wrapping.Filter = D3D11_FILTER_ANISOTROPIC;
	wrapping.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	wrapping.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	wrapping.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	wrapping.MaxLOD = D3D11_FLOAT32_MAX;
	wrapping.MaxAnisotropy = 8;

	if ( FAILED ( device->CreateSamplerState ( &wrapping, &scene_sampler ) ) )
		return false;

	D3D11_BLEND_DESC blending = { };

	blending.RenderTarget [ 0 ].BlendEnable = TRUE;
	blending.RenderTarget [ 0 ].SrcBlend = D3D11_BLEND_ONE;
	blending.RenderTarget [ 0 ].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
	blending.RenderTarget [ 0 ].BlendOp = D3D11_BLEND_OP_ADD;
	blending.RenderTarget [ 0 ].SrcBlendAlpha = D3D11_BLEND_ONE;
	blending.RenderTarget [ 0 ].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
	blending.RenderTarget [ 0 ].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	blending.RenderTarget [ 0 ].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

	if ( FAILED ( device->CreateBlendState ( &blending, &blend ) ) )
		return false;

	blending.RenderTarget [ 0 ].BlendEnable = FALSE;

	if ( FAILED ( device->CreateBlendState ( &blending, &opaque ) ) )
		return false;

	D3D11_RASTERIZER_DESC rasterizer = { };

	rasterizer.FillMode = D3D11_FILL_SOLID;
	rasterizer.CullMode = D3D11_CULL_NONE;
	rasterizer.DepthClipEnable = TRUE;

	if ( FAILED ( device->CreateRasterizerState ( &rasterizer, &raster ) ) )
		return false;

	if ( FAILED ( device->CreateRasterizerState ( &rasterizer, &scene_raster ) ) )
		return false;

	rasterizer.FillMode = D3D11_FILL_WIREFRAME;
	rasterizer.AntialiasedLineEnable = TRUE;

	if ( FAILED ( device->CreateRasterizerState ( &rasterizer, &scene_wire_raster ) ) )
		return false;

	blending.RenderTarget [ 0 ].BlendEnable = TRUE;
	blending.RenderTarget [ 0 ].SrcBlend = D3D11_BLEND_ONE;
	blending.RenderTarget [ 0 ].DestBlend = D3D11_BLEND_ONE;
	blending.RenderTarget [ 0 ].SrcBlendAlpha = D3D11_BLEND_ONE;
	blending.RenderTarget [ 0 ].DestBlendAlpha = D3D11_BLEND_ONE;

	if ( FAILED ( device->CreateBlendState ( &blending, &scene_additive ) ) )
		return false;

	blending.RenderTarget [ 0 ].SrcBlend = D3D11_BLEND_DEST_COLOR;
	blending.RenderTarget [ 0 ].DestBlend = D3D11_BLEND_SRC_COLOR;
	blending.RenderTarget [ 0 ].SrcBlendAlpha = D3D11_BLEND_ZERO;
	blending.RenderTarget [ 0 ].DestBlendAlpha = D3D11_BLEND_ONE;

	if ( FAILED ( device->CreateBlendState ( &blending, &particle_mod ) ) )
		return false;

	D3D11_DEPTH_STENCIL_DESC reading = { };

	reading.DepthEnable = TRUE;
	reading.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
	reading.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;

	if ( FAILED ( device->CreateDepthStencilState ( &reading, &particle_depth ) ) )
		return false;

	D3D11_SAMPLER_DESC sampling = { };

	sampling.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	sampling.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
	sampling.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
	sampling.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	sampling.MaxLOD = D3D11_FLOAT32_MAX;
	sampling.MipLODBias = -0.35f;
	sampling.MaxAnisotropy = 1;

	if ( FAILED ( device->CreateSamplerState ( &sampling, &sampler ) ) )
		return false;

	sampling.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
	sampling.MipLODBias = 0.0f;

	return SUCCEEDED ( device->CreateSamplerState ( &sampling, &point_sampler ) );

}

bool render::gpu::make_fonts ( ) {

	IDWriteFontCollection* collection = nullptr;

	if ( FAILED ( dwrite->GetSystemFontCollection ( &collection, FALSE ) ) )
		return false;

	const wchar_t* wanted [ 4 ] [ 2 ] = { { L"Segoe UI Variable Text", L"Segoe UI" }, { L"Segoe UI Variable Display", L"Segoe UI" }, { L"Consolas", L"Cascadia Mono" }, { L"Cascadia Mono", L"Consolas" } };
	const int32_t group_of [ 4 ] = { 0, 0, 1, 2 };
	const float base_size [ 3 ] = { 12.0f, 13.0f, 13.0f };
	const wchar_t* families [ 4 ];

	for ( int32_t i = 0; i < 4; i++ ) {

		UINT32 index = 0;
		BOOL exists = FALSE;
		const wchar_t* chosen = font_names [ group_of [ i ] ];

		if ( chosen [ 0 ] ) {

			collection->FindFamilyName ( chosen, &index, &exists );

			if ( exists ) {

				families [ i ] = chosen;

				continue;

			}

		}

		collection->FindFamilyName ( wanted [ i ] [ 0 ], &index, &exists );
		families [ i ] = exists ? wanted [ i ] [ 0 ] : wanted [ i ] [ 1 ];

	}

	for ( int32_t g = 0; g < 3; g++ ) {

		const wchar_t* used = families [ g == 0 ? 0 : g + 1 ];
		int32_t k = 0;

		for ( ; used [ k ] && k < 63; k++ )
			family_used [ g ] [ k ] = used [ k ];

		family_used [ g ] [ k ] = 0;

	}

	font_role roles [ static_cast < int32_t > ( font::COUNT ) ] = {
		{ 0, DWRITE_FONT_WEIGHT_REGULAR, 12.0f, 0.0f },
		{ 0, DWRITE_FONT_WEIGHT_SEMI_BOLD, 12.0f, 0.0f },
		{ 0, DWRITE_FONT_WEIGHT_REGULAR, 11.0f, 0.0f },
		{ 0, DWRITE_FONT_WEIGHT_SEMI_BOLD, 11.0f, 0.0f },
		{ 0, DWRITE_FONT_WEIGHT_SEMI_BOLD, 10.0f, 0.05f },
		{ 0, DWRITE_FONT_WEIGHT_SEMI_BOLD, 12.5f, 0.0f },
		{ 1, DWRITE_FONT_WEIGHT_SEMI_BOLD, 20.0f, -0.01f },
		{ 1, DWRITE_FONT_WEIGHT_SEMI_BOLD, 28.0f, -0.015f },
		{ 2, DWRITE_FONT_WEIGHT_REGULAR, 13.0f, 0.0f },
		{ 2, DWRITE_FONT_WEIGHT_BOLD, 13.0f, 0.0f },
		{ 2, DWRITE_FONT_WEIGHT_REGULAR, 12.0f, 0.0f },
		{ 0, DWRITE_FONT_WEIGHT_SEMI_BOLD, 12.0f, 0.0f },
		{ 3, DWRITE_FONT_WEIGHT_REGULAR, 13.0f, 0.0f }
	};

	for ( int32_t i = 0; i < static_cast < int32_t > ( font::COUNT ); i++ ) {

		font_role& role = roles [ i ];
		int32_t group = group_of [ role.family ];

		if ( font_sizes [ group ] >= 6.0f && i != static_cast < int32_t > ( font::BRAND ) )
			role.size = role.size * font_sizes [ group ] / base_size [ group ];

		if ( FAILED ( dwrite->CreateTextFormat ( families [ role.family ], collection, static_cast < DWRITE_FONT_WEIGHT > ( role.weight ), DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, role.size, L"en-us", &formats [ i ] ) ) ) {

			collection->Release ( );

			return false;

		}

		formats [ i ]->SetWordWrapping ( DWRITE_WORD_WRAPPING_NO_WRAP );

		if ( SUCCEEDED ( dwrite->CreateEllipsisTrimmingSign ( formats [ i ], &ellipsis [ i ] ) ) ) {

			DWRITE_TRIMMING trimming = { DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };

			formats [ i ]->SetTrimming ( &trimming, ellipsis [ i ] );

		}

		tracking [ i ] = role.tracking * role.size;
		caps [ i ] = role.size * 0.7f;

		UINT32 index = 0;
		BOOL exists = FALSE;

		collection->FindFamilyName ( families [ role.family ], &index, &exists );

		if ( exists ) {

			IDWriteFontFamily* family = nullptr;
			IDWriteFont* face = nullptr;

			if ( SUCCEEDED ( collection->GetFontFamily ( index, &family ) ) && SUCCEEDED ( family->GetFirstMatchingFont ( static_cast < DWRITE_FONT_WEIGHT > ( role.weight ), DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &face ) ) ) {

				DWRITE_FONT_METRICS metrics = { };

				face->GetMetrics ( &metrics );

				if ( metrics.designUnitsPerEm )
					caps [ i ] = static_cast < float > ( metrics.capHeight ) / static_cast < float > ( metrics.designUnitsPerEm ) * role.size;

			}

			drop ( face );
			drop ( family );

		}

	}

	if ( SUCCEEDED ( dwrite->CreateTypography ( &tabular ) ) ) {

		DWRITE_FONT_FEATURE feature = { DWRITE_FONT_FEATURE_TAG_TABULAR_FIGURES, 1 };

		tabular->AddFontFeature ( feature );

	}

	const wchar_t* icon_names [ 2 ] = { L"Segoe Fluent Icons", L"Segoe MDL2 Assets" };

	for ( int32_t i = 0; i < 2 && !icon_face; i++ ) {

		UINT32 index = 0;
		BOOL exists = FALSE;

		collection->FindFamilyName ( icon_names [ i ], &index, &exists );

		if ( !exists )
			continue;

		IDWriteFontFamily* family = nullptr;
		IDWriteFont* face = nullptr;

		if ( SUCCEEDED ( collection->GetFontFamily ( index, &family ) ) && SUCCEEDED ( family->GetFirstMatchingFont ( DWRITE_FONT_WEIGHT_REGULAR, DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &face ) ) )
			face->CreateFontFace ( &icon_face );

		drop ( face );
		drop ( family );

	}

	collection->Release ( );

	return true;

}

bool render::gpu::has_family ( const wchar_t* name ) {

	IDWriteFontCollection* collection = nullptr;

	if ( !dwrite || !name || !name [ 0 ] || FAILED ( dwrite->GetSystemFontCollection ( &collection, FALSE ) ) )
		return false;

	UINT32 index = 0;
	BOOL exists = FALSE;

	collection->FindFamilyName ( name, &index, &exists );
	collection->Release ( );

	return exists != FALSE;

}

bool render::gpu::set_fonts ( ) {

	for ( int32_t i = 0; i < entry_room && entries; i++ ) {

		drop ( gpu_written ( entries [ i ].layout ) );
		entries [ i ] = text_entry ( );

	}

	entry_count = 0;

	for ( int32_t i = 0; i < static_cast < int32_t > ( font::COUNT ); i++ ) {

		drop ( ellipsis [ i ] );
		drop ( formats [ i ] );

	}

	drop ( tabular );

	return make_fonts ( );

}

void render::gpu::shutdown ( ) {

	for ( int32_t i = 0; i < entry_room && entries; i++ )
		drop ( gpu_written ( entries [ i ].layout ) );

	delete [ ] entries;
	entries = nullptr;
	entry_count = 0;
	glyph_count = 0;

	for ( int32_t i = 0; i < 4; i++ )
		free_surface ( down [ i ] );

	for ( int32_t i = 0; i < 3; i++ )
		free_surface ( up [ i ] );

	blurred = surface ( );
	free_surface ( scene );
	free_surface ( chrome );
	free_surface ( scene_target );
	drop ( scene_depth_view );
	drop ( scene_depth );
	scene_forget_textures ( );
	drop ( scene_line_buffer );
	drop ( scene_overlay_state );
	scene_line_count = 0;
	drop ( scene_vertices );
	drop ( scene_indices );
	drop ( scene_constants );
	drop ( scene_depth_state );
	drop ( scene_raster );
	drop ( scene_wire_raster );
	drop ( scene_additive );
	drop ( scene_msaa_target );
	drop ( scene_msaa );
	drop ( scene_shadow_view );
	drop ( scene_shadow_depth );
	drop ( scene_shadow );
	drop ( scene_shadow_sampler );
	drop ( scene_shadow_raster );
	drop ( particle_buffer );
	drop ( particle_vs );
	drop ( particle_ps );
	drop ( particle_layout );
	drop ( particle_mod );
	drop ( particle_depth );

	for ( int32_t i = 0; i < particle_texture_slots; i++ ) {

		drop ( particle_views [ i ] );
		drop ( particle_colors [ i ] );

	}
	drop ( scene_sampler );
	drop ( scene_layout );
	drop ( scene_ps );
	drop ( scene_vs );
	scene_index_count = 0;
	drop ( picture_view );
	drop ( picture );
	drop ( brand_view );
	drop ( brand );
	drop ( point_sampler );

	for ( int32_t i = 0; i < static_cast < int32_t > ( font::COUNT ); i++ ) {

		drop ( ellipsis [ i ] );
		drop ( formats [ i ] );

	}

	drop ( tabular );
	drop ( icon_face );
	drop ( icon_params );
	drop ( text_params );
	drop ( dwrite );
	drop ( thumb_view );
	drop ( thumbs );
	drop ( cover_view );
	drop ( covers );
	drop ( instances );
	instance_room = 0;
	drop ( frame_constants );
	drop ( post_constants );
	drop ( sampler );
	drop ( raster );
	drop ( opaque );
	drop ( blend );
	drop ( cover_ps );
	drop ( up_ps );
	drop ( down_ps );
	drop ( full_vs );
	drop ( ui_layout );
	drop ( ui_ps );
	drop ( ui_vs );
	drop ( brush );
	drop ( d2d_context );
	drop ( d2d_device );
	drop ( d2d );
	drop ( composition );
	drop ( factory );

	if ( context )
		context->ClearState ( );

	drop ( context );
	drop ( device );

}

bool render::gpu::make_surface ( surface& result, int32_t surface_width, int32_t surface_height, bool drawable ) {

	free_surface ( result );

	D3D11_TEXTURE2D_DESC desc = { };

	desc.Width = static_cast < UINT > ( base::max ( surface_width, 1 ) );
	desc.Height = static_cast < UINT > ( base::max ( surface_height, 1 ) );
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

	if ( FAILED ( device->CreateTexture2D ( &desc, nullptr, &result.texture ) ) )
		return false;

	if ( FAILED ( device->CreateRenderTargetView ( result.texture, nullptr, &result.target ) ) )
		return false;

	if ( FAILED ( device->CreateShaderResourceView ( result.texture, nullptr, &result.view ) ) )
		return false;

	if ( drawable ) {

		IDXGISurface* dxgi_surface = nullptr;
		D2D1_BITMAP_PROPERTIES1 properties = { };

		properties.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM;
		properties.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
		properties.dpiX = 96.0f;
		properties.dpiY = 96.0f;
		properties.bitmapOptions = D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW;

		if ( FAILED ( result.texture->QueryInterface ( __uuidof ( IDXGISurface ), reinterpret_cast < void** > ( &dxgi_surface ) ) ) )
			return false;

		HRESULT made = d2d_context->CreateBitmapFromDxgiSurface ( dxgi_surface, &properties, &result.bitmap );

		dxgi_surface->Release ( );

		if ( FAILED ( made ) )
			return false;

	}

	result.width = static_cast < int32_t > ( desc.Width );
	result.height = static_cast < int32_t > ( desc.Height );

	return true;

}

void render::gpu::free_surface ( surface& target ) {

	drop ( target.bitmap );
	drop ( target.view );
	drop ( target.target );
	drop ( target.texture );
	target.width = 0;
	target.height = 0;

}

int32_t render::round_up ( int32_t value, int32_t step ) {

	return ( ( value + step - 1 ) / step ) * step;

}

bool render::gpu::prepare ( int32_t target_width, int32_t target_height ) {

	width = target_width;
	height = target_height;

	if ( scene.texture && target_width <= scene.width && target_height <= scene.height && scene.width <= target_width * 2 + 256 && scene.height <= target_height * 2 + 256 )
		return true;

	int32_t w = round_up ( base::max ( target_width, 64 ), 128 );
	int32_t h = round_up ( base::max ( target_height, 64 ), 128 );

	d2d_context->SetTarget ( nullptr );

	if ( !make_surface ( scene, w, h, true ) || !make_surface ( chrome, w, h, true ) )
		return false;

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( !make_surface ( down [ i ], base::max ( w >> ( i + 1 ), 1 ), base::max ( h >> ( i + 1 ), 1 ), false ) )
			return false;

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( !make_surface ( up [ i ], down [ 2 - i ].width, down [ 2 - i ].height, false ) )
			return false;

	}

	blurred = up [ 2 ];

	return true;

}

bool render::make_content ( IDCompositionDevice* composition, output& target, int32_t target_width, int32_t target_height ) {

	IDCompositionSurface* fresh = nullptr;

	if ( FAILED ( composition->CreateSurface ( static_cast < UINT > ( target_width ), static_cast < UINT > ( target_height ), DXGI_FORMAT_B8G8R8A8_UNORM, DXGI_ALPHA_MODE_PREMULTIPLIED, &fresh ) ) )
		return false;

	target.visual->SetContent ( fresh );
	drop ( target.content );
	target.content = fresh;
	target.width = target_width;
	target.height = target_height;

	return true;

}

bool render::gpu::attach ( output& target, HWND__* window, int32_t target_width, int32_t target_height ) {

	if ( FAILED ( composition->CreateTargetForHwnd ( window, TRUE, &target.target ) ) )
		return false;

	if ( FAILED ( composition->CreateVisual ( &target.visual ) ) )
		return false;

	target.window = window;
	target.target->SetRoot ( target.visual );

	if ( !make_content ( composition, target, base::max ( target_width, 1 ), base::max ( target_height, 1 ) ) )
		return false;

	composition->Commit ( );

	return true;

}

bool render::gpu::resize ( output& target, int32_t target_width, int32_t target_height ) {

	target_width = base::max ( target_width, 1 );
	target_height = base::max ( target_height, 1 );

	if ( !target.visual )
		return false;

	if ( target.width == target_width && target.height == target_height )
		return true;

	return make_content ( composition, target, target_width, target_height );

}

void render::gpu::release ( output& target ) {

	drop ( target.content );
	drop ( target.visual );
	drop ( target.target );

}

void render::gpu::present ( output& target, const surface& source ) {

	if ( !target.content || !source.texture )
		return;

	ID3D11Texture2D* texture = nullptr;
	POINT offset = { };

	if ( FAILED ( target.content->BeginDraw ( nullptr, __uuidof ( ID3D11Texture2D ), reinterpret_cast < void** > ( &texture ), &offset ) ) )
		return;

	D3D11_BOX box = { 0, 0, 0, static_cast < UINT > ( base::min ( source.width, target.width ) ), static_cast < UINT > ( base::min ( source.height, target.height ) ), 1 };

	context->CopySubresourceRegion ( texture, 0, static_cast < UINT > ( offset.x ), static_cast < UINT > ( offset.y ), 0, source.texture, 0, &box );
	texture->Release ( );
	target.content->EndDraw ( );
	composition->Commit ( );

}

void render::gpu::commit ( ) {

	if ( composition )
		composition->Commit ( );

}

void render::gpu::finish ( ) {

	D3D11_QUERY_DESC description = { D3D11_QUERY_EVENT, 0 };
	ID3D11Query* query = nullptr;

	if ( FAILED ( device->CreateQuery ( &description, &query ) ) )
		return;

	context->End ( query );

	BOOL done = FALSE;

	while ( context->GetData ( query, &done, sizeof ( done ), 0 ) == S_FALSE )
		YieldProcessor ( );

	query->Release ( );

}

void render::gpu::picture_forget ( ) {

	drop ( picture_view );
	drop ( picture );

}

bool render::gpu::picture_upload ( const uint8_t* bgra, int32_t picture_width, int32_t picture_height ) {

	picture_forget ( );

	if ( !device || !bgra || picture_width <= 0 || picture_height <= 0 )
		return false;

	D3D11_TEXTURE2D_DESC desc = { };
	D3D11_SUBRESOURCE_DATA initial = { };

	desc.Width = static_cast < UINT > ( picture_width );
	desc.Height = static_cast < UINT > ( picture_height );
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_IMMUTABLE;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	initial.pSysMem = bgra;
	initial.SysMemPitch = static_cast < UINT > ( picture_width ) * 4;

	if ( FAILED ( device->CreateTexture2D ( &desc, &initial, &picture ) ) )
		return false;

	if ( FAILED ( device->CreateShaderResourceView ( picture, nullptr, &picture_view ) ) ) {

		drop ( picture );

		return false;

	}

	return true;

}

bool render::gpu::brand_upload ( const uint8_t* bgra, int32_t edge ) {

	drop ( brand_view );
	drop ( brand );

	if ( !device || !bgra || edge <= 0 )
		return false;

	D3D11_TEXTURE2D_DESC desc = { };

	desc.Width = static_cast < UINT > ( edge );
	desc.Height = static_cast < UINT > ( edge );
	desc.MipLevels = 0;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

	if ( FAILED ( device->CreateTexture2D ( &desc, nullptr, &brand ) ) )
		return false;

	if ( FAILED ( device->CreateShaderResourceView ( brand, nullptr, &brand_view ) ) ) {

		drop ( brand );

		return false;

	}

	context->UpdateSubresource ( brand, 0, nullptr, bgra, static_cast < UINT > ( edge ) * 4, 0 );
	context->GenerateMips ( brand_view );

	return true;

}

void render::gpu::scene_mode ( scene_view mode ) {

	scene_render_mode = static_cast < int32_t > ( mode );

}

void render::gpu::scene_material_flags ( int32_t material, int32_t flags ) {

	if ( material >= 0 && material < scene_material_slots )
		scene_flags [ material ] = flags;

}

void render::gpu::scene_shadow_bounds ( const float* center, float radius, bool enabled ) {

	for ( int32_t i = 0; i < 3; i++ )
		scene_bounds [ i ] = center [ i ];

	scene_bounds [ 3 ] = radius;
	scene_shadows = enabled;

}

bool render::gpu::brand_ready ( ) const {

	return brand_view != nullptr;

}

bool render::gpu::scene_ready ( ) const {

	return scene_vertices && scene_indices && scene_index_count > 0 && scene_target.view;

}

bool render::gpu::scene_mesh ( const float* vertices, int32_t vertex_count, const uint32_t* indices, int32_t index_count ) {

	drop ( scene_vertices );
	drop ( scene_indices );
	scene_index_count = 0;

	if ( !device || vertex_count <= 0 || index_count <= 0 )
		return false;

	D3D11_BUFFER_DESC desc = { };
	D3D11_SUBRESOURCE_DATA initial = { };

	desc.ByteWidth = static_cast < UINT > ( vertex_count ) * 8 * sizeof ( float );
	desc.Usage = D3D11_USAGE_IMMUTABLE;
	desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	initial.pSysMem = vertices;

	if ( FAILED ( device->CreateBuffer ( &desc, &initial, &scene_vertices ) ) )
		return false;

	desc.ByteWidth = static_cast < UINT > ( index_count ) * sizeof ( uint32_t );
	desc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	initial.pSysMem = indices;

	if ( FAILED ( device->CreateBuffer ( &desc, &initial, &scene_indices ) ) ) {

		drop ( scene_vertices );

		return false;

	}

	scene_index_count = index_count;

	return true;

}

void render::gpu::scene_forget_textures ( ) {

	for ( int32_t i = 0; i < scene_texture_slots; i++ ) {

		drop ( scene_color_views [ i ] );
		drop ( scene_colors [ i ] );

	}

}

bool render::gpu::scene_update_vertices ( const float* vertices, int32_t count ) {

	if ( !device || !vertices || count <= 0 )
		return false;

	D3D11_BUFFER_DESC desc = { };
	D3D11_SUBRESOURCE_DATA initial = { };
	ID3D11Buffer* made = nullptr;

	desc.ByteWidth = static_cast < UINT > ( count ) * 8 * sizeof ( float );
	desc.Usage = D3D11_USAGE_IMMUTABLE;
	desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	initial.pSysMem = vertices;

	if ( FAILED ( device->CreateBuffer ( &desc, &initial, &made ) ) )
		return false;

	drop ( scene_vertices );
	scene_vertices = made;

	return true;

}

bool render::gpu::scene_lines ( const float* vertices, int32_t count ) {

	drop ( scene_line_buffer );
	scene_line_count = 0;

	if ( !device || !vertices || count <= 0 )
		return false;

	D3D11_BUFFER_DESC desc = { };
	D3D11_SUBRESOURCE_DATA initial = { };

	desc.ByteWidth = static_cast < UINT > ( count ) * 8 * sizeof ( float );
	desc.Usage = D3D11_USAGE_IMMUTABLE;
	desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	initial.pSysMem = vertices;

	if ( FAILED ( device->CreateBuffer ( &desc, &initial, &scene_line_buffer ) ) )
		return false;

	scene_line_count = count;

	return true;

}

void render::gpu::scene_parts ( const int32_t* parts, int32_t count ) {

	scene_part_list.clear ( );

	for ( int32_t i = 0; parts && i < count * 3; i++ )
		scene_part_list.push ( parts [ i ] );

}

bool render::gpu::scene_texture ( int32_t slot, const uint8_t* data, int32_t texture_width, int32_t texture_height, int32_t format ) {

	if ( slot < 0 || slot >= scene_texture_slots )
		return false;

	drop ( scene_color_views [ slot ] );
	drop ( scene_colors [ slot ] );

	return make_texture ( data, texture_width, texture_height, format, scene_colors [ slot ], scene_color_views [ slot ] );

}

bool render::gpu::particle_texture ( int32_t slot, const uint8_t* data, int32_t texture_width, int32_t texture_height, int32_t format ) {

	if ( slot < 0 || slot >= particle_texture_slots )
		return false;

	drop ( particle_views [ slot ] );
	drop ( particle_colors [ slot ] );

	return make_texture ( data, texture_width, texture_height, format, particle_colors [ slot ], particle_views [ slot ] );

}

bool render::gpu::make_texture ( const uint8_t* data, int32_t texture_width, int32_t texture_height, int32_t format, ID3D11Texture2D*& texture, ID3D11ShaderResourceView*& view ) {

	if ( !device || !data || texture_width <= 0 || texture_height <= 0 )
		return false;

	DXGI_FORMAT chosen = DXGI_FORMAT_UNKNOWN;
	UINT pitch = 0;
	UINT blocks = static_cast < UINT > ( ( texture_width + 3 ) / 4 );

	if ( format == 1 ) {

		chosen = DXGI_FORMAT_BC1_UNORM;
		pitch = blocks * 8;

	} else if ( format == 3 ) {

		chosen = DXGI_FORMAT_BC3_UNORM;
		pitch = blocks * 16;

	} else if ( format == 4 ) {

		chosen = DXGI_FORMAT_BC4_UNORM;
		pitch = blocks * 8;

	} else if ( format == 5 ) {

		chosen = DXGI_FORMAT_BC5_UNORM;
		pitch = blocks * 16;

	} else if ( format == 6 ) {

		chosen = DXGI_FORMAT_BC6H_UF16;
		pitch = blocks * 16;

	} else if ( format == 7 ) {

		chosen = DXGI_FORMAT_BC7_UNORM;
		pitch = static_cast < UINT > ( ( texture_width + 3 ) / 4 ) * 16;

	} else if ( format == 8 ) {

		chosen = DXGI_FORMAT_R8G8B8A8_UNORM;
		pitch = static_cast < UINT > ( texture_width ) * 4;

	} else if ( format == 9 ) {

		chosen = DXGI_FORMAT_B8G8R8A8_UNORM;
		pitch = static_cast < UINT > ( texture_width ) * 4;

	} else
		return false;

	D3D11_TEXTURE2D_DESC desc = { };
	D3D11_SUBRESOURCE_DATA initial = { };

	desc.Width = static_cast < UINT > ( texture_width );
	desc.Height = static_cast < UINT > ( texture_height );
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = chosen;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_IMMUTABLE;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	initial.pSysMem = data;
	initial.SysMemPitch = pitch;

	if ( FAILED ( device->CreateTexture2D ( &desc, &initial, &texture ) ) )
		return false;

	if ( FAILED ( device->CreateShaderResourceView ( texture, nullptr, &view ) ) ) {

		drop ( texture );

		return false;

	}

	return true;

}

bool render::gpu::particle_upload ( const float* vertices, int32_t count, const int32_t* batches, int32_t batch_count ) {

	drop ( particle_buffer );
	particle_vertex_count = 0;
	particle_batch_list.clear ( );

	if ( !device || !vertices || count <= 0 )
		return true;

	D3D11_BUFFER_DESC desc = { };
	D3D11_SUBRESOURCE_DATA initial = { };

	desc.ByteWidth = static_cast < UINT > ( count ) * particle_stride * sizeof ( float );
	desc.Usage = D3D11_USAGE_IMMUTABLE;
	desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	initial.pSysMem = vertices;

	if ( FAILED ( device->CreateBuffer ( &desc, &initial, &particle_buffer ) ) )
		return false;

	particle_vertex_count = count;

	for ( int32_t i = 0; batches && i < batch_count * 4; i++ )
		particle_batch_list.push ( batches [ i ] );

	return true;

}

void render::gpu::scene_show_mesh ( bool shown ) {

	scene_mesh_shown = shown;

}

void render::gpu::draw_particles ( const float* matrix, const float* eye, ID3D11RenderTargetView* target ) {

	if ( !particle_buffer || particle_vertex_count <= 0 || !particle_vs || !particle_ps || !particle_layout )
		return;

	UINT stride = particle_stride * sizeof ( float );
	UINT offset = 0;
	float factor [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	context->OMSetRenderTargets ( 1, &target, scene_depth_view );
	context->OMSetDepthStencilState ( particle_depth, 0 );
	context->RSSetState ( scene_raster );
	context->IASetInputLayout ( particle_layout );
	context->IASetPrimitiveTopology ( D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST );
	context->IASetVertexBuffers ( 0, 1, &particle_buffer, &stride, &offset );
	context->VSSetShader ( particle_vs, nullptr, 0 );
	context->VSSetConstantBuffers ( 0, 1, &scene_constants );
	context->PSSetShader ( particle_ps, nullptr, 0 );
	context->PSSetConstantBuffers ( 0, 1, &scene_constants );
	context->PSSetSamplers ( 0, 1, &scene_sampler );

	for ( int32_t b = 0; b + 3 < particle_batch_list.count ( ); b += 4 ) {

		int32_t first = particle_batch_list [ static_cast < size_t > ( b ) ];
		int32_t count = particle_batch_list [ static_cast < size_t > ( b + 1 ) ];
		int32_t slot = particle_batch_list [ static_cast < size_t > ( b + 2 ) ];
		int32_t blend_kind = particle_batch_list [ static_cast < size_t > ( b + 3 ) ];
		ID3D11ShaderResourceView* view = slot >= 0 && slot < particle_texture_slots ? particle_views [ slot ] : nullptr;
		D3D11_MAPPED_SUBRESOURCE mapped = { };

		if ( first < 0 || count <= 0 || first + count > particle_vertex_count || FAILED ( context->Map ( scene_constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped ) ) )
			continue;

		scene_data* constants = static_cast < scene_data* > ( mapped.pData );

		for ( int32_t i = 0; i < 16; i++ ) {

			constants->matrix [ i ] = matrix [ i ];
			constants->shadow [ i ] = 0.0f;

		}

		for ( int32_t i = 0; i < 4; i++ ) {

			constants->light [ i ] = 0.0f;
			constants->eye [ i ] = i < 3 ? eye [ i ] : 1.0f;

		}

		constants->options [ 0 ] = view ? 1.0f : 0.0f;
		constants->options [ 1 ] = 0.0f;
		constants->options [ 2 ] = static_cast < float > ( blend_kind );
		constants->options [ 3 ] = 0.0f;
		context->Unmap ( scene_constants, 0 );
		context->OMSetBlendState ( blend_kind == 1 ? scene_additive : ( blend_kind == 2 ? particle_mod : blend ), factor, 0xFFFFFFFF );
		context->PSSetShaderResources ( 0, 1, &view );
		context->Draw ( static_cast < UINT > ( count ), static_cast < UINT > ( first ) );

	}

	ID3D11ShaderResourceView* no_view = nullptr;

	context->PSSetShaderResources ( 0, 1, &no_view );

}

bool render::gpu::make_scene_target ( int32_t target_width, int32_t target_height ) {

	if ( scene_target.view && scene_target.width == target_width && scene_target.height == target_height && scene_depth_view )
		return true;

	drop ( scene_depth_view );
	drop ( scene_depth );
	drop ( scene_msaa_target );
	drop ( scene_msaa );

	if ( !make_surface ( scene_target, target_width, target_height, false ) )
		return false;

	scene_target.width = target_width;
	scene_target.height = target_height;

	UINT color_levels = 0;
	UINT depth_levels = 0;

	scene_samples = 1;

	if ( SUCCEEDED ( device->CheckMultisampleQualityLevels ( DXGI_FORMAT_B8G8R8A8_UNORM, scene_msaa_samples, &color_levels ) ) && SUCCEEDED ( device->CheckMultisampleQualityLevels ( DXGI_FORMAT_D24_UNORM_S8_UINT, scene_msaa_samples, &depth_levels ) ) && color_levels > 0 && depth_levels > 0 ) {

		D3D11_TEXTURE2D_DESC color = { };

		color.Width = static_cast < UINT > ( base::max ( target_width, 1 ) );
		color.Height = static_cast < UINT > ( base::max ( target_height, 1 ) );
		color.MipLevels = 1;
		color.ArraySize = 1;
		color.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
		color.SampleDesc.Count = scene_msaa_samples;
		color.Usage = D3D11_USAGE_DEFAULT;
		color.BindFlags = D3D11_BIND_RENDER_TARGET;

		if ( SUCCEEDED ( device->CreateTexture2D ( &color, nullptr, &scene_msaa ) ) && SUCCEEDED ( device->CreateRenderTargetView ( scene_msaa, nullptr, &scene_msaa_target ) ) )
			scene_samples = static_cast < int32_t > ( scene_msaa_samples );
		else {

			drop ( scene_msaa_target );
			drop ( scene_msaa );

		}

	}

	D3D11_TEXTURE2D_DESC desc = { };

	desc.Width = static_cast < UINT > ( base::max ( target_width, 1 ) );
	desc.Height = static_cast < UINT > ( base::max ( target_height, 1 ) );
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	desc.SampleDesc.Count = static_cast < UINT > ( scene_samples );
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

	if ( FAILED ( device->CreateTexture2D ( &desc, nullptr, &scene_depth ) ) )
		return false;

	return SUCCEEDED ( device->CreateDepthStencilView ( scene_depth, nullptr, &scene_depth_view ) );

}

bool render::gpu::scene_render ( const float* matrix, const float* light, const float* eye, int32_t target_width, int32_t target_height, color background ) {

	bool mesh = scene_mesh_shown && scene_vertices && scene_indices && scene_index_count > 0;

	if ( !device || target_width <= 0 || target_height <= 0 || !make_scene_target ( target_width, target_height ) )
		return false;

	float shadow_matrix [ 16 ] = { };
	bool shadowed = mesh && scene_shadows && scene_shadow_depth && scene_shadow_view && scene_bounds [ 3 ] > 0.0f;
	const float* current = matrix;

	if ( shadowed )
		light_matrix ( light, scene_bounds, scene_bounds [ 3 ], shadow_matrix );

	auto set_constants = [ & ] ( bool textured, bool unlit, int32_t flags ) -> bool {

		D3D11_MAPPED_SUBRESOURCE mapped = { };

		if ( FAILED ( context->Map ( scene_constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped ) ) )
			return false;

		scene_data* constants = static_cast < scene_data* > ( mapped.pData );

		for ( int32_t i = 0; i < 16; i++ ) {

			constants->matrix [ i ] = current [ i ];
			constants->shadow [ i ] = shadow_matrix [ i ];

		}

		for ( int32_t i = 0; i < 3; i++ ) {

			constants->light [ i ] = light [ i ];
			constants->eye [ i ] = eye [ i ];

		}

		constants->light [ 3 ] = shadowed ? 1.0f : 0.0f;
		constants->eye [ 3 ] = 1.0f;
		constants->options [ 0 ] = textured ? 1.0f : 0.0f;
		constants->options [ 1 ] = unlit ? 1.0f : 0.0f;
		constants->options [ 2 ] = static_cast < float > ( scene_render_mode );
		constants->options [ 3 ] = static_cast < float > ( flags );
		context->Unmap ( scene_constants, 0 );

		return true;

	};

	float clear [ 4 ] = { background.r, background.g, background.b, 1.0f };
	D3D11_VIEWPORT viewport = { 0.0f, 0.0f, static_cast < float > ( target_width ), static_cast < float > ( target_height ), 0.0f, 1.0f };
	UINT stride = 8 * sizeof ( float );
	UINT offset = 0;
	float factor [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	ID3D11ShaderResourceView* no_shadow = nullptr;

	context->PSSetShaderResources ( 4, 1, &no_shadow );

	if ( shadowed ) {

		D3D11_VIEWPORT shadow_port = { 0.0f, 0.0f, static_cast < float > ( scene_shadow_size ), static_cast < float > ( scene_shadow_size ), 0.0f, 1.0f };

		context->OMSetRenderTargets ( 0, nullptr, scene_shadow_depth );
		context->ClearDepthStencilView ( scene_shadow_depth, D3D11_CLEAR_DEPTH, 1.0f, 0 );
		context->RSSetViewports ( 1, &shadow_port );
		context->RSSetState ( scene_shadow_raster );
		context->OMSetDepthStencilState ( scene_depth_state, 0 );
		context->OMSetBlendState ( opaque, factor, 0xFFFFFFFF );
		context->IASetInputLayout ( scene_layout );
		context->IASetPrimitiveTopology ( D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST );
		context->IASetVertexBuffers ( 0, 1, &scene_vertices, &stride, &offset );
		context->IASetIndexBuffer ( scene_indices, DXGI_FORMAT_R32_UINT, 0 );
		context->VSSetShader ( scene_vs, nullptr, 0 );
		context->VSSetConstantBuffers ( 0, 1, &scene_constants );
		context->PSSetShader ( nullptr, nullptr, 0 );
		current = shadow_matrix;

		if ( set_constants ( false, false, 0 ) ) {

			if ( scene_part_list.empty ( ) )
				context->DrawIndexed ( static_cast < UINT > ( scene_index_count ), 0, 0 );

			for ( int32_t p = 0; p + 2 < scene_part_list.count ( ); p += 3 ) {

				int32_t first = scene_part_list [ static_cast < size_t > ( p ) ];
				int32_t count = scene_part_list [ static_cast < size_t > ( p + 1 ) ];

				if ( first >= 0 && count > 0 && first + count <= scene_index_count )
					context->DrawIndexed ( static_cast < UINT > ( count ), static_cast < UINT > ( first ), 0 );

			}

		}

		current = matrix;

	}

	ID3D11RenderTargetView* drawing = scene_msaa_target ? scene_msaa_target : scene_target.target;

	context->OMSetRenderTargets ( 1, &drawing, scene_depth_view );
	context->ClearRenderTargetView ( drawing, clear );
	context->ClearDepthStencilView ( scene_depth_view, D3D11_CLEAR_DEPTH, 1.0f, 0 );
	bool wire = scene_render_mode == static_cast < int32_t > ( scene_view::WIREFRAME ) && scene_wire_raster;
	bool overdraw = scene_render_mode == static_cast < int32_t > ( scene_view::OVERDRAW ) && scene_additive;

	context->RSSetViewports ( 1, &viewport );
	context->RSSetState ( wire ? scene_wire_raster : scene_raster );
	context->OMSetDepthStencilState ( overdraw ? scene_overlay_state : scene_depth_state, 0 );
	context->OMSetBlendState ( overdraw ? scene_additive : opaque, factor, 0xFFFFFFFF );
	context->IASetInputLayout ( scene_layout );
	context->IASetPrimitiveTopology ( D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST );
	context->IASetVertexBuffers ( 0, 1, &scene_vertices, &stride, &offset );
	context->IASetIndexBuffer ( scene_indices, DXGI_FORMAT_R32_UINT, 0 );
	context->VSSetShader ( scene_vs, nullptr, 0 );
	context->VSSetConstantBuffers ( 0, 1, &scene_constants );
	context->PSSetShader ( scene_ps, nullptr, 0 );
	context->PSSetConstantBuffers ( 0, 1, &scene_constants );
	context->PSSetSamplers ( 0, 1, &scene_sampler );
	context->PSSetSamplers ( 1, 1, &scene_shadow_sampler );

	if ( shadowed )
		context->PSSetShaderResources ( 4, 1, &scene_shadow_view );

	auto bind_material = [ & ] ( int32_t material ) -> int32_t {

		ID3D11ShaderResourceView* views [ scene_map_count ] = { };
		int32_t flags = 0;

		if ( material >= 0 && material < scene_material_slots ) {

			for ( int32_t k = 0; k < scene_map_count; k++ )
				views [ k ] = scene_color_views [ material * scene_map_count + k ];

			flags = scene_flags [ material ];

		}

		if ( !views [ 1 ] )
			flags &= ~scene_flag_normal;

		if ( !views [ 2 ] )
			flags &= ~scene_flag_material;

		if ( !views [ 3 ] )
			flags &= ~scene_flag_occlusion;

		context->PSSetShaderResources ( 0, scene_map_count, views );

		return views [ 0 ] ? flags | 0x10000 : flags;

	};

	if ( mesh && scene_part_list.empty ( ) ) {

		int32_t flags = bind_material ( 0 );

		set_constants ( ( flags & 0x10000 ) != 0, false, flags & 0xFFFF );
		context->DrawIndexed ( static_cast < UINT > ( scene_index_count ), 0, 0 );

	}

	for ( int32_t p = 0; mesh && p + 2 < scene_part_list.count ( ); p += 3 ) {

		int32_t first = scene_part_list [ static_cast < size_t > ( p ) ];
		int32_t count = scene_part_list [ static_cast < size_t > ( p + 1 ) ];
		int32_t slot = scene_part_list [ static_cast < size_t > ( p + 2 ) ];

		if ( first < 0 || count <= 0 || first + count > scene_index_count )
			continue;

		int32_t flags = bind_material ( slot );

		if ( !set_constants ( ( flags & 0x10000 ) != 0, false, flags & 0xFFFF ) )
			continue;

		context->DrawIndexed ( static_cast < UINT > ( count ), static_cast < UINT > ( first ), 0 );

	}

	if ( scene_line_buffer && scene_line_count > 0 && set_constants ( false, true, 0 ) ) {

		context->OMSetDepthStencilState ( scene_overlay_state, 0 );
		context->IASetPrimitiveTopology ( D3D11_PRIMITIVE_TOPOLOGY_LINELIST );
		context->IASetVertexBuffers ( 0, 1, &scene_line_buffer, &stride, &offset );
		bind_material ( -1 );
		context->Draw ( static_cast < UINT > ( scene_line_count ), 0 );

	}

	draw_particles ( matrix, eye, drawing );

	ID3D11RenderTargetView* none = nullptr;

	context->OMSetRenderTargets ( 1, &none, nullptr );
	bind_material ( -1 );
	context->PSSetShaderResources ( 4, 1, &no_shadow );

	if ( scene_msaa && scene_target.texture )
		context->ResolveSubresource ( scene_target.texture, 0, scene_msaa, 0, DXGI_FORMAT_B8G8R8A8_UNORM );
	context->OMSetDepthStencilState ( nullptr, 0 );
	context->RSSetState ( nullptr );

	return true;

}

void render::gpu::bind_quads ( ID3D11RenderTargetView* target, int32_t target_width, int32_t target_height, const surface* backdrop, canvas& source ) {

	UINT stride = sizeof ( quad );
	UINT offset = 0;
	D3D11_VIEWPORT viewport = { 0.0f, 0.0f, static_cast < float > ( target_width ), static_cast < float > ( target_height ), 0.0f, 1.0f };
	ID3D11ShaderResourceView* views [ 7 ] = { backdrop ? backdrop->view : nullptr, backdrop ? blurred.view : nullptr, cover_view, thumb_view, scene_target.view, picture_view, brand_view };
	ID3D11SamplerState* samplers [ 2 ] = { sampler, point_sampler };
	float factor [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	context->IASetInputLayout ( ui_layout );
	context->IASetPrimitiveTopology ( D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP );
	context->IASetVertexBuffers ( 0, 1, &instances, &stride, &offset );
	context->VSSetShader ( ui_vs, nullptr, 0 );
	context->VSSetConstantBuffers ( 0, 1, &frame_constants );
	context->PSSetShader ( ui_ps, nullptr, 0 );
	context->PSSetConstantBuffers ( 0, 1, &frame_constants );
	context->PSSetSamplers ( 0, 2, samplers );
	context->OMSetRenderTargets ( 1, &target, nullptr );
	context->PSSetShaderResources ( 0, 7, views );
	context->OMSetBlendState ( blend, factor, 0xFFFFFFFF );
	context->OMSetDepthStencilState ( nullptr, 0 );
	context->RSSetState ( raster );
	context->RSSetViewports ( 1, &viewport );

}

void render::gpu::run ( canvas& source, ID3D11RenderTargetView* target, ID2D1Bitmap1* bitmap, int32_t target_width, int32_t target_height, const surface* backdrop ) {

	int32_t count = source.quads.count ( );

	if ( count > instance_room ) {

		drop ( instances );
		instance_room = base::max ( count, base::max ( instance_room * 2, 2048 ) );

		D3D11_BUFFER_DESC desc = { };

		desc.ByteWidth = static_cast < UINT > ( instance_room * static_cast < int32_t > ( sizeof ( quad ) ) );
		desc.Usage = D3D11_USAGE_DYNAMIC;
		desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
		desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

		if ( FAILED ( device->CreateBuffer ( &desc, nullptr, &instances ) ) ) {

			instance_room = 0;

			return;

		}

	}

	D3D11_MAPPED_SUBRESOURCE mapped = { };

	if ( count > 0 && SUCCEEDED ( context->Map ( instances, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped ) ) ) {

		__builtin_memcpy ( mapped.pData, source.quads.data ( ), sizeof ( quad ) * static_cast < size_t > ( count ) );
		context->Unmap ( instances, 0 );

	}

	if ( SUCCEEDED ( context->Map ( frame_constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped ) ) ) {

		frame_data* constants = static_cast < frame_data* > ( mapped.pData );

		constants->target_size [ 0 ] = static_cast < float > ( target_width );
		constants->target_size [ 1 ] = static_cast < float > ( target_height );
		constants->source_size [ 0 ] = backdrop ? static_cast < float > ( backdrop->width ) : 1.0f;
		constants->source_size [ 1 ] = backdrop ? static_cast < float > ( backdrop->height ) : 1.0f;
		constants->light [ 0 ] = source.light_at.x;
		constants->light [ 1 ] = source.light_at.y;
		constants->light [ 2 ] = source.light_strength;
		constants->light [ 3 ] = source.time;
		constants->tuning [ 0 ] = 0.0f;
		constants->tuning [ 1 ] = 0.0f;
		constants->tuning [ 2 ] = 0.0f;
		constants->tuning [ 3 ] = 0.0f;
		context->Unmap ( frame_constants, 0 );

	}

	bool clipped = false;
	bool bound = false;
	float active [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	float reach [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	base::list < int32_t >& waiting = held_commands;

	waiting.clear ( );

	auto bounds_of = [ & ] ( const command& item ) {

		const float* box = item.type == 1 ? source.texts [ item.first ].bounds : source.glyphs [ item.first ].bounds;
		const float* clip = item.type == 1 ? source.texts [ item.first ].clip : source.glyphs [ item.first ].clip;

		return math::rect ( base::max ( box [ 0 ], clip [ 0 ] ), base::max ( box [ 1 ], clip [ 1 ] ), base::min ( box [ 2 ], clip [ 2 ] ) - base::max ( box [ 0 ], clip [ 0 ] ), base::min ( box [ 3 ], clip [ 3 ] ) - base::max ( box [ 1 ], clip [ 1 ] ) );

	};

	auto draw_quads = [ & ] ( int32_t first, int32_t total ) {

		if ( total <= 0 )
			return;

		if ( !bound ) {

			bind_quads ( target, target_width, target_height, backdrop, source );
			bound = true;

		}

		context->DrawInstanced ( 4, static_cast < UINT > ( total ), 0, static_cast < UINT > ( first ) );

	};

	auto draw_words = [ & ] ( ) {

		if ( waiting.empty ( ) )
			return;

		ID3D11ShaderResourceView* empty [ 4 ] = { nullptr, nullptr, nullptr, nullptr };

		context->PSSetShaderResources ( 0, 4, empty );
		d2d_context->SetTarget ( bitmap );
		d2d_context->BeginDraw ( );
		clipped = false;

		for ( int32_t at : waiting )
			words ( source, source.commands [ static_cast < size_t > ( at ) ], clipped, active );

		if ( clipped )
			d2d_context->PopAxisAlignedClip ( );

		d2d_context->EndDraw ( );
		waiting.clear ( );
		bound = false;

	};

	for ( int32_t c = 0; c < source.commands.count ( ); c++ ) {

		const command& item = source.commands [ static_cast < size_t > ( c ) ];

		if ( item.type != 0 ) {

			if ( !bitmap )
				continue;

			math::rect box = bounds_of ( item );

			if ( box.w <= 0.0f || box.h <= 0.0f )
				continue;

			if ( waiting.empty ( ) ) {

				reach [ 0 ] = box.x;
				reach [ 1 ] = box.y;
				reach [ 2 ] = box.right ( );
				reach [ 3 ] = box.bottom ( );

			} else {

				reach [ 0 ] = base::min ( reach [ 0 ], box.x );
				reach [ 1 ] = base::min ( reach [ 1 ], box.y );
				reach [ 2 ] = base::max ( reach [ 2 ], box.right ( ) );
				reach [ 3 ] = base::max ( reach [ 3 ], box.bottom ( ) );

			}

			waiting.push ( c );

			continue;

		}

		int32_t start = item.first;
		int32_t end = item.first + item.count;

		for ( int32_t q = item.first; q < end && !waiting.empty ( ); q++ ) {

			const quad& shape = source.quads [ static_cast < size_t > ( q ) ];
			float pad = static_cast < int32_t > ( shape.shape [ 3 ] ) == static_cast < int32_t > ( kind::SHADOW ) ? shape.shape [ 1 ] * 3.0f + 2.0f : 1.5f;
			float low_x = base::max ( shape.rect [ 0 ] - pad, shape.clip [ 0 ] - 1.0f );
			float low_y = base::max ( shape.rect [ 1 ] - pad, shape.clip [ 1 ] - 1.0f );
			float high_x = base::min ( shape.rect [ 0 ] + shape.rect [ 2 ] + pad, shape.clip [ 2 ] + 1.0f );
			float high_y = base::min ( shape.rect [ 1 ] + shape.rect [ 3 ] + pad, shape.clip [ 3 ] + 1.0f );

			if ( high_x <= reach [ 0 ] || low_x >= reach [ 2 ] || high_y <= reach [ 1 ] || low_y >= reach [ 3 ] || high_x <= low_x || high_y <= low_y )
				continue;

			bool touches = false;

			for ( int32_t k = 0; k < waiting.count ( ) && !touches; k++ ) {

				math::rect box = bounds_of ( source.commands [ static_cast < size_t > ( waiting [ static_cast < size_t > ( k ) ] ) ] );

				touches = high_x > box.x && low_x < box.right ( ) && high_y > box.y && low_y < box.bottom ( );

			}

			if ( !touches )
				continue;

			draw_quads ( start, q - start );
			draw_words ( );
			start = q;

		}

		draw_quads ( start, end - start );

	}

	draw_words ( );

	ID3D11ShaderResourceView* empty [ 4 ] = { nullptr, nullptr, nullptr, nullptr };

	context->PSSetShaderResources ( 0, 4, empty );

}

void render::gpu::words ( canvas& source, const command& item, bool& clipped, float* active ) {

	const float* clip = item.type == 1 ? source.texts [ item.first ].clip : source.glyphs [ item.first ].clip;

	if ( !clipped || clip [ 0 ] != active [ 0 ] || clip [ 1 ] != active [ 1 ] || clip [ 2 ] != active [ 2 ] || clip [ 3 ] != active [ 3 ] ) {

		D2D1_MATRIX_3X2_F identity = { 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f };
		D2D1_RECT_F area = { base::max ( clip [ 0 ], -16384.0f ), base::max ( clip [ 1 ], -16384.0f ), base::min ( clip [ 2 ], 16384.0f ), base::min ( clip [ 3 ], 16384.0f ) };

		if ( clipped )
			d2d_context->PopAxisAlignedClip ( );

		d2d_context->SetTransform ( &identity );
		d2d_context->PushAxisAlignedClip ( &area, D2D1_ANTIALIAS_MODE_ALIASED );
		clipped = true;

		for ( int32_t i = 0; i < 4; i++ )
			active [ i ] = clip [ i ];

	}

	if ( item.type == 1 ) {

		const text_item& text = source.texts [ item.first ];
		D2D1_MATRIX_3X2_F place = { text.scale, 0.0f, 0.0f, text.scale, text.x, text.y };
		D2D1_COLOR_F tint = { text.tint.r, text.tint.g, text.tint.b, text.tint.a };
		D2D1_POINT_2F origin = { 0.0f, 0.0f };

		d2d_context->SetTransform ( &place );
		brush->SetColor ( &tint );
		d2d_context->DrawTextLayout ( origin, reinterpret_cast < IDWriteTextLayout* > ( text.layout ), brush, D2D1_DRAW_TEXT_OPTIONS_NO_SNAP );

		return;

	}

	if ( !icon_face )
		return;

	const glyph_item& glyph = source.glyphs [ item.first ];
	D2D1_MATRIX_3X2_F place = { glyph.scale, 0.0f, 0.0f, glyph.scale, glyph.x, glyph.y };
	D2D1_COLOR_F tint = { glyph.tint.r, glyph.tint.g, glyph.tint.b, glyph.tint.a };
	D2D1_POINT_2F origin = { 0.0f, 0.0f };
	UINT16 index = glyph.index;
	FLOAT advance = 0.0f;
	DWRITE_GLYPH_RUN run = { };

	run.fontFace = icon_face;
	run.fontEmSize = glyph.size;
	run.glyphCount = 1;
	run.glyphIndices = &index;
	run.glyphAdvances = &advance;
	d2d_context->SetTransform ( &place );
	brush->SetColor ( &tint );

	if ( icon_params )
		d2d_context->SetTextRenderingParams ( icon_params );

	d2d_context->DrawGlyphRun ( origin, &run, brush, DWRITE_MEASURING_MODE_NATURAL );

	if ( icon_params && text_params )
		d2d_context->SetTextRenderingParams ( text_params );

}

void render::gpu::draw ( canvas& source, surface& target, const surface* backdrop, bool clear, color clear_color ) {

	if ( clear ) {

		float value [ 4 ] = { clear_color.r * clear_color.a, clear_color.g * clear_color.a, clear_color.b * clear_color.a, clear_color.a };

		context->ClearRenderTargetView ( target.target, value );

	}

	run ( source, target.target, target.bitmap, target.width, target.height, backdrop );

}

void render::gpu::post ( ID3D11PixelShader* shader, const surface& source, const surface& target, float spread ) {

	D3D11_MAPPED_SUBRESOURCE mapped = { };

	if ( SUCCEEDED ( context->Map ( post_constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped ) ) ) {

		post_data* constants = static_cast < post_data* > ( mapped.pData );

		__builtin_memset ( constants, 0, sizeof ( post_data ) );
		constants->texel [ 0 ] = 1.0f / static_cast < float > ( source.width );
		constants->texel [ 1 ] = 1.0f / static_cast < float > ( source.height );
		constants->spread = spread;
		context->Unmap ( post_constants, 0 );

	}

	ID3D11ShaderResourceView* empty = nullptr;
	D3D11_VIEWPORT viewport = { 0.0f, 0.0f, static_cast < float > ( target.width ), static_cast < float > ( target.height ), 0.0f, 1.0f };
	float factor [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	context->PSSetShaderResources ( 0, 1, &empty );
	context->OMSetRenderTargets ( 1, &target.target, nullptr );
	context->IASetInputLayout ( nullptr );
	context->IASetPrimitiveTopology ( D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST );
	context->VSSetShader ( full_vs, nullptr, 0 );
	context->PSSetShader ( shader, nullptr, 0 );
	context->PSSetConstantBuffers ( 0, 1, &post_constants );
	context->PSSetSamplers ( 0, 1, &sampler );
	context->PSSetShaderResources ( 0, 1, &source.view );
	context->OMSetBlendState ( opaque, factor, 0xFFFFFFFF );
	context->RSSetState ( raster );
	context->RSSetViewports ( 1, &viewport );
	context->Draw ( 3, 0 );
	context->PSSetShaderResources ( 0, 1, &empty );

}

void render::gpu::blur ( ) {

	post ( down_ps, scene, down [ 0 ], 1.0f );
	post ( down_ps, down [ 0 ], down [ 1 ], 1.0f );
	post ( down_ps, down [ 1 ], down [ 2 ], 1.0f );
	post ( down_ps, down [ 2 ], down [ 3 ], 1.0f );
	post ( up_ps, down [ 3 ], up [ 0 ], 1.0f );
	post ( up_ps, up [ 0 ], up [ 1 ], 1.0f );
	post ( up_ps, up [ 1 ], up [ 2 ], 1.0f );

}

bool render::gpu::make_covers ( const cover_spec* specs, int32_t count, int32_t total, int32_t size ) {

	drop ( cover_view );
	drop ( covers );

	D3D11_TEXTURE2D_DESC desc = { };

	desc.Width = static_cast < UINT > ( size );
	desc.Height = static_cast < UINT > ( size );
	desc.MipLevels = 0;
	desc.ArraySize = static_cast < UINT > ( base::max ( total, count ) );
	desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

	if ( FAILED ( device->CreateTexture2D ( &desc, nullptr, &covers ) ) )
		return false;

	if ( FAILED ( device->CreateShaderResourceView ( covers, nullptr, &cover_view ) ) )
		return false;

	D3D11_VIEWPORT viewport = { 0.0f, 0.0f, static_cast < float > ( size ), static_cast < float > ( size ), 0.0f, 1.0f };

	cover_size = size;
	cover_slots = base::max ( total, count );
	cover_mips = 1;

	for ( int32_t edge = size; edge > 1; edge >>= 1 )
		cover_mips++;
	float factor [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	ID3D11ShaderResourceView* empty = nullptr;

	for ( int32_t i = 0; i < count; i++ ) {

		D3D11_RENDER_TARGET_VIEW_DESC view = { };
		ID3D11RenderTargetView* target = nullptr;

		view.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
		view.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
		view.Texture2DArray.MipSlice = 0;
		view.Texture2DArray.FirstArraySlice = static_cast < UINT > ( i );
		view.Texture2DArray.ArraySize = 1;

		if ( FAILED ( device->CreateRenderTargetView ( covers, &view, &target ) ) )
			return false;

		D3D11_MAPPED_SUBRESOURCE mapped = { };

		if ( SUCCEEDED ( context->Map ( post_constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped ) ) ) {

			post_data* constants = static_cast < post_data* > ( mapped.pData );

			__builtin_memset ( constants, 0, sizeof ( post_data ) );

			for ( int32_t c = 0; c < 4; c++ ) {

				constants->colors [ c ] [ 0 ] = specs [ i ].colors [ c ].r;
				constants->colors [ c ] [ 1 ] = specs [ i ].colors [ c ].g;
				constants->colors [ c ] [ 2 ] = specs [ i ].colors [ c ].b;
				constants->colors [ c ] [ 3 ] = 1.0f;

			}

			constants->params [ 0 ] = specs [ i ].seed;
			constants->params [ 1 ] = static_cast < float > ( specs [ i ].style );
			constants->params [ 2 ] = specs [ i ].grain;
			constants->params [ 3 ] = specs [ i ].vignette;
			context->Unmap ( post_constants, 0 );

		}

		context->PSSetShaderResources ( 0, 1, &empty );
		context->OMSetRenderTargets ( 1, &target, nullptr );
		context->IASetInputLayout ( nullptr );
		context->IASetPrimitiveTopology ( D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST );
		context->VSSetShader ( full_vs, nullptr, 0 );
		context->PSSetShader ( cover_ps, nullptr, 0 );
		context->PSSetConstantBuffers ( 0, 1, &post_constants );
		context->OMSetBlendState ( opaque, factor, 0xFFFFFFFF );
		context->RSSetState ( raster );
		context->RSSetViewports ( 1, &viewport );
		context->Draw ( 3, 0 );
		target->Release ( );

	}

	context->OMSetRenderTargets ( 0, nullptr, nullptr );
	context->GenerateMips ( cover_view );

	return true;

}

bool render::gpu::upload_cover ( int32_t slot, const uint8_t* pixels ) {

	if ( !covers || slot < 0 || slot >= cover_slots || !pixels )
		return false;

	UINT resource = D3D11CalcSubresource ( 0, static_cast < UINT > ( slot ), static_cast < UINT > ( cover_mips ) );

	context->UpdateSubresource ( covers, resource, nullptr, pixels, static_cast < UINT > ( cover_size * 4 ), 0 );

	D3D11_SHADER_RESOURCE_VIEW_DESC view = { };
	ID3D11ShaderResourceView* single = nullptr;

	view.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
	view.Texture2DArray.MostDetailedMip = 0;
	view.Texture2DArray.MipLevels = static_cast < UINT > ( -1 );
	view.Texture2DArray.FirstArraySlice = static_cast < UINT > ( slot );
	view.Texture2DArray.ArraySize = 1;

	if ( FAILED ( device->CreateShaderResourceView ( covers, &view, &single ) ) )
		return false;

	context->GenerateMips ( single );
	single->Release ( );

	return true;

}

bool render::gpu::make_thumbs ( int32_t total, int32_t size ) {

	drop ( thumb_view );
	drop ( thumbs );

	D3D11_TEXTURE2D_DESC desc = { };

	desc.Width = static_cast < UINT > ( size );
	desc.Height = static_cast < UINT > ( size );
	desc.MipLevels = 0;
	desc.ArraySize = static_cast < UINT > ( total );
	desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

	if ( FAILED ( device->CreateTexture2D ( &desc, nullptr, &thumbs ) ) )
		return false;

	if ( FAILED ( device->CreateShaderResourceView ( thumbs, nullptr, &thumb_view ) ) )
		return false;

	thumb_size = size;
	thumb_slots = total;
	thumb_mips = 1;

	for ( int32_t edge = size; edge > 1; edge >>= 1 )
		thumb_mips++;

	return true;

}

bool render::gpu::upload_thumb ( int32_t slot, const uint8_t* pixels ) {

	if ( !thumbs || slot < 0 || slot >= thumb_slots || !pixels )
		return false;

	UINT resource = D3D11CalcSubresource ( 0, static_cast < UINT > ( slot ), static_cast < UINT > ( thumb_mips ) );

	context->UpdateSubresource ( thumbs, resource, nullptr, pixels, static_cast < UINT > ( thumb_size * 4 ), 0 );

	D3D11_SHADER_RESOURCE_VIEW_DESC view = { };
	ID3D11ShaderResourceView* single = nullptr;

	view.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
	view.Texture2DArray.MostDetailedMip = 0;
	view.Texture2DArray.MipLevels = static_cast < UINT > ( -1 );
	view.Texture2DArray.FirstArraySlice = static_cast < UINT > ( slot );
	view.Texture2DArray.ArraySize = 1;

	if ( FAILED ( device->CreateShaderResourceView ( thumbs, &view, &single ) ) )
		return false;

	context->GenerateMips ( single );
	single->Release ( );

	return true;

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

	if ( !text || !text [ 0 ] ) {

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

	int32_t index = static_cast < int32_t > ( role );
	UINT32 length = static_cast < UINT32 > ( base::text_length ( text ) );
	IDWriteTextLayout* created = nullptr;

	if ( FAILED ( dwrite->CreateTextLayout ( text, length, formats [ index ], max_width > 0.0f ? max_width : 100000.0f, 1000.0f, &created ) ) ) {

		blank_entry = text_entry ( );

		return &blank_entry;

	}

	DWRITE_TEXT_RANGE range = { 0, length };

	if ( wrap ) {

		DWRITE_TRIMMING none = { DWRITE_TRIMMING_GRANULARITY_NONE, 0, 0 };

		created->SetWordWrapping ( DWRITE_WORD_WRAPPING_WRAP );
		created->SetTrimming ( &none, nullptr );

	}

	if ( tracking [ index ] != 0.0f ) {

		IDWriteTextLayout1* spaced = nullptr;

		if ( SUCCEEDED ( created->QueryInterface ( __uuidof ( IDWriteTextLayout1 ), reinterpret_cast < void** > ( &spaced ) ) ) ) {

			spaced->SetCharacterSpacing ( 0.0f, tracking [ index ], 0.0f, range );
			spaced->Release ( );

		}

	}

	if ( role == font::SMALL && tabular )
		created->SetTypography ( tabular, range );

	DWRITE_TEXT_METRICS metrics = { };
	DWRITE_LINE_METRICS line = { };
	UINT32 lines = 0;

	created->GetMetrics ( &metrics );
	created->GetLineMetrics ( &line, 1, &lines );

	text_entry& entry = entries [ slot ];

	entry.key = key;
	entry.layout = reinterpret_cast < text_layout* > ( created );
	entry.width = metrics.widthIncludingTrailingWhitespace;
	entry.height = metrics.height;
	entry.baseline = line.baseline;
	entry.cap = caps [ index ];
	entry.used = frame;
	entry_count++;

	return &entry;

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

			drop ( gpu_written ( entry.layout ) );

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

const render::glyph_entry* render::gpu::glyph ( uint32_t code ) {

	for ( int32_t i = 0; i < glyph_count; i++ ) {

		if ( glyphs [ i ].code == code )
			return &glyphs [ i ];

	}

	if ( !icon_face || glyph_count >= 64 )
		return nullptr;

	glyph_entry& entry = glyphs [ glyph_count++ ];
	UINT32 point = code;
	UINT16 index = 0;
	DWRITE_GLYPH_METRICS metrics = { };
	DWRITE_FONT_METRICS font_metrics = { };

	icon_face->GetGlyphIndices ( &point, 1, &index );
	icon_face->GetDesignGlyphMetrics ( &index, 1, &metrics, FALSE );
	icon_face->GetMetrics ( &font_metrics );

	float em = static_cast < float > ( font_metrics.designUnitsPerEm ? font_metrics.designUnitsPerEm : 2048 );
	float left = static_cast < float > ( metrics.leftSideBearing );
	float right = static_cast < float > ( metrics.advanceWidth ) - static_cast < float > ( metrics.rightSideBearing );
	float top = static_cast < float > ( metrics.verticalOriginY ) - static_cast < float > ( metrics.topSideBearing );
	float bottom = static_cast < float > ( metrics.verticalOriginY ) - ( static_cast < float > ( metrics.advanceHeight ) - static_cast < float > ( metrics.bottomSideBearing ) );

	entry.code = code;
	entry.index = index;
	entry.middle_x = ( left + right ) * 0.5f / em;
	entry.middle_y = ( top + bottom ) * 0.5f / em;

	return &entry;

}

float render::gpu::cap_height ( font role ) const {

	return caps [ static_cast < int32_t > ( role ) ];

}

bool render::gpu::scene_read ( base::list < uint8_t >& bgra, int32_t& read_width, int32_t& read_height ) {

	read_width = 0;
	read_height = 0;

	if ( !device || !scene_target.texture || scene_target.width <= 0 || scene_target.height <= 0 )
		return false;

	D3D11_TEXTURE2D_DESC desc = { };
	ID3D11Texture2D* staging = nullptr;

	desc.Width = static_cast < UINT > ( scene_target.width );
	desc.Height = static_cast < UINT > ( scene_target.height );
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_STAGING;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

	if ( FAILED ( device->CreateTexture2D ( &desc, nullptr, &staging ) ) )
		return false;

	context->CopyResource ( staging, scene_target.texture );

	D3D11_MAPPED_SUBRESOURCE mapped = { };

	if ( FAILED ( context->Map ( staging, 0, D3D11_MAP_READ, 0, &mapped ) ) ) {

		staging->Release ( );

		return false;

	}

	read_width = scene_target.width;
	read_height = scene_target.height;
	bgra.resize ( static_cast < size_t > ( read_width ) * static_cast < size_t > ( read_height ) * 4 );

	for ( int32_t y = 0; y < read_height; y++ ) {

		const uint8_t* row = static_cast < const uint8_t* > ( mapped.pData ) + static_cast < size_t > ( y ) * mapped.RowPitch;
		uint8_t* out = bgra.data ( ) + static_cast < size_t > ( y ) * static_cast < size_t > ( read_width ) * 4;

		for ( int32_t x = 0; x < read_width * 4; x++ )
			out [ x ] = ( x & 3 ) == 3 ? 255 : row [ x ];

	}

	context->Unmap ( staging, 0 );
	staging->Release ( );

	return true;

}

bool render::gpu::save ( const surface& source, const wchar_t* path, color underlay, int32_t save_width, int32_t save_height ) {

	save_width = base::min ( save_width, source.width );
	save_height = base::min ( save_height, source.height );

	D3D11_TEXTURE2D_DESC desc = { };
	ID3D11Texture2D* staging = nullptr;

	desc.Width = static_cast < UINT > ( save_width );
	desc.Height = static_cast < UINT > ( save_height );
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_STAGING;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

	if ( FAILED ( device->CreateTexture2D ( &desc, nullptr, &staging ) ) )
		return false;

	D3D11_BOX box = { 0, 0, 0, desc.Width, desc.Height, 1 };

	context->CopySubresourceRegion ( staging, 0, 0, 0, 0, source.texture, 0, &box );

	D3D11_MAPPED_SUBRESOURCE mapped = { };

	if ( FAILED ( context->Map ( staging, 0, D3D11_MAP_READ, 0, &mapped ) ) ) {

		staging->Release ( );

		return false;

	}

	base::list < uint8_t > pixels;

	pixels.resize ( static_cast < size_t > ( save_width ) * static_cast < size_t > ( save_height ) * 4 );

	for ( int32_t y = 0; y < save_height; y++ ) {

		const uint8_t* row = static_cast < const uint8_t* > ( mapped.pData ) + static_cast < size_t > ( y ) * mapped.RowPitch;
		uint8_t* out = pixels.data ( ) + static_cast < size_t > ( y ) * static_cast < size_t > ( save_width ) * 4;

		for ( int32_t x = 0; x < save_width; x++ ) {

			float b = static_cast < float > ( row [ x * 4 + 0 ] ) / 255.0f;
			float g = static_cast < float > ( row [ x * 4 + 1 ] ) / 255.0f;
			float r = static_cast < float > ( row [ x * 4 + 2 ] ) / 255.0f;
			float a = static_cast < float > ( row [ x * 4 + 3 ] ) / 255.0f;

			if ( underlay.a > 0.0f ) {

				b += underlay.b * ( 1.0f - a );
				g += underlay.g * ( 1.0f - a );
				r += underlay.r * ( 1.0f - a );
				a = 1.0f;

			} else if ( a > 0.0f ) {

				b /= a;
				g /= a;
				r /= a;

			}

			out [ x * 4 + 0 ] = static_cast < uint8_t > ( math::saturate ( b ) * 255.0f + 0.5f );
			out [ x * 4 + 1 ] = static_cast < uint8_t > ( math::saturate ( g ) * 255.0f + 0.5f );
			out [ x * 4 + 2 ] = static_cast < uint8_t > ( math::saturate ( r ) * 255.0f + 0.5f );
			out [ x * 4 + 3 ] = static_cast < uint8_t > ( math::saturate ( a ) * 255.0f + 0.5f );

		}

	}

	context->Unmap ( staging, 0 );
	staging->Release ( );

	IWICImagingFactory* imaging = nullptr;
	IWICStream* stream = nullptr;
	IWICBitmapEncoder* encoder = nullptr;
	IWICBitmapFrameEncode* frame_encode = nullptr;
	bool ok = false;

	if ( SUCCEEDED ( CoCreateInstance ( CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, __uuidof ( IWICImagingFactory ), reinterpret_cast < void** > ( &imaging ) ) ) && SUCCEEDED ( imaging->CreateStream ( &stream ) ) && SUCCEEDED ( stream->InitializeFromFilename ( path, GENERIC_WRITE ) ) && SUCCEEDED ( imaging->CreateEncoder ( GUID_ContainerFormatPng, nullptr, &encoder ) ) && SUCCEEDED ( encoder->Initialize ( stream, WICBitmapEncoderNoCache ) ) && SUCCEEDED ( encoder->CreateNewFrame ( &frame_encode, nullptr ) ) && SUCCEEDED ( frame_encode->Initialize ( nullptr ) ) ) {

		WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;

		frame_encode->SetSize ( static_cast < UINT > ( save_width ), static_cast < UINT > ( save_height ) );
		frame_encode->SetPixelFormat ( &format );
		ok = SUCCEEDED ( frame_encode->WritePixels ( static_cast < UINT > ( save_height ), static_cast < UINT > ( save_width * 4 ), static_cast < UINT > ( pixels.size ( ) ), pixels.data ( ) ) ) && SUCCEEDED ( frame_encode->Commit ( ) ) && SUCCEEDED ( encoder->Commit ( ) );

	}

	drop ( frame_encode );
	drop ( encoder );
	drop ( stream );
	drop ( imaging );

	return ok;

}