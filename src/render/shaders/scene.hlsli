cbuffer scene : register ( b0 ) {

	row_major float4x4 view_projection;
	float4 light;
	float4 eye;
	float4 options;
	row_major float4x4 shadow_projection;

};

static const int MODE_ALBEDO = 1;
static const int MODE_NORMALS = 2;
static const int MODE_UV = 3;
static const int MODE_CLAY = 4;
static const int MODE_WIREFRAME = 5;
static const int MODE_OVERDRAW = 6;
static const int MODE_ROUGHNESS = 7;
static const int MODE_METALNESS = 8;

static const int FLAG_NORMAL = 1;
static const int FLAG_MATERIAL = 2;
static const int FLAG_OCCLUSION = 4;
static const int FLAG_HEMI = 8;
static const int FLAG_TWO_CHANNEL = 16;
static const int FLAG_ROUGH_ONLY = 32;

static const float PI = 3.14159265;

Texture2D color_texture : register ( t0 );
Texture2D normal_texture : register ( t1 );
Texture2D material_texture : register ( t2 );
Texture2D occlusion_texture : register ( t3 );
Texture2D shadow_texture : register ( t4 );
SamplerState wrap_sampler : register ( s0 );
SamplerComparisonState shadow_sampler : register ( s1 );

struct scene_in {

	float3 position : POSITION;
	float3 normal : NORMAL;
	float2 uv : TEXCOORD;

};

struct scene_out {

	float4 position : SV_Position;
	float3 world : WORLD;
	float3 normal : NORMAL;
	float2 uv : TEXCOORD;
	float4 shadow : SHADOW;

};

scene_out vs_scene ( scene_in input ) {

	scene_out output;

	output.position = mul ( float4 ( input.position, 1.0 ), view_projection );
	output.world = input.position;
	output.normal = input.normal;
	output.uv = input.uv;
	output.shadow = mul ( float4 ( input.position, 1.0 ), shadow_projection );

	return output;

}

float3 sky_light ( float3 direction, float blur ) {

	float up = direction.y;
	float3 zenith = float3 ( 0.42, 0.52, 0.68 );
	float3 horizon = float3 ( 0.86, 0.84, 0.80 );
	float3 ground = float3 ( 0.24, 0.21, 0.19 );
	float band = exp ( -abs ( up ) * lerp ( 9.0, 2.0, blur ) );
	float3 sky = up > 0.0 ? lerp ( horizon, zenith, saturate ( up * 1.4 ) ) : lerp ( horizon, ground, saturate ( -up * 3.0 ) );

	return lerp ( sky, horizon, band * 0.35 );

}

float shadow_term ( float4 position ) {

	if ( light.w < 0.5 )
		return 1.0;

	float3 p = position.xyz / position.w;
	float2 uv = p.xy * float2 ( 0.5, -0.5 ) + 0.5;

	if ( uv.x <= 0.0 || uv.y <= 0.0 || uv.x >= 1.0 || uv.y >= 1.0 || p.z >= 1.0 )
		return 1.0;

	float texel = 1.0 / 2048.0;
	float sum = 0.0;

	for ( int y = -1; y <= 1; y++ )
		for ( int x = -1; x <= 1; x++ )
			sum += shadow_texture.SampleCmpLevelZero ( shadow_sampler, uv + float2 ( x, y ) * texel * 1.5, p.z );

	return sum / 9.0;

}

float3 tone_map ( float3 color ) {

	color = saturate ( ( color * ( 2.51 * color + 0.03 ) ) / ( color * ( 2.43 * color + 0.59 ) + 0.14 ) );

	return pow ( color, 1.0 / 2.2 );

}

float3 surface_normal ( scene_out input, float3 n, int flags ) {

	if ( ( flags & FLAG_NORMAL ) == 0 )
		return n;

	float4 texel = normal_texture.Sample ( wrap_sampler, input.uv );
	float3 local;

	if ( flags & FLAG_HEMI ) {

		float2 t = texel.rg * 2.0 - 1.0;
		float2 p = float2 ( t.x + t.y, t.x - t.y ) * 0.5;

		local = normalize ( float3 ( p, 1.0 - abs ( p.x ) - abs ( p.y ) ) );

	} else if ( flags & FLAG_TWO_CHANNEL ) {

		float2 t = texel.rg * 2.0 - 1.0;

		local = float3 ( t, sqrt ( saturate ( 1.0 - dot ( t, t ) ) ) );

	} else
		local = normalize ( texel.rgb * 2.0 - 1.0 );

	float3 dp1 = ddx ( input.world );
	float3 dp2 = ddy ( input.world );
	float2 duv1 = ddx ( input.uv );
	float2 duv2 = ddy ( input.uv );
	float3 dp2perp = cross ( dp2, n );
	float3 dp1perp = cross ( n, dp1 );
	float3 t = dp2perp * duv1.x + dp1perp * duv2.x;
	float3 b = dp2perp * duv1.y + dp1perp * duv2.y;
	float scale = rsqrt ( max ( max ( dot ( t, t ), dot ( b, b ) ), 1e-20 ) );

	return normalize ( t * scale * local.x - b * scale * local.y + n * local.z );

}

float4 ps_scene ( scene_out input, bool front : SV_IsFrontFace ) : SV_Target {

	if ( options.y > 0.5 )
		return float4 ( input.normal, 1.0 );

	int mode = ( int ) ( options.z + 0.5 );
	int flags = ( int ) ( options.w + 0.5 );

	if ( mode == MODE_OVERDRAW )
		return float4 ( 0.09, 0.055, 0.02, 1.0 );

	float3 geometric = normalize ( input.normal ) * ( front ? 1.0 : -1.0 );
	float3 n = mode == MODE_CLAY || mode == MODE_WIREFRAME ? geometric : surface_normal ( input, geometric, flags );

	if ( mode == MODE_NORMALS )
		return float4 ( n * 0.5 + 0.5, 1.0 );

	if ( mode == MODE_UV ) {

		float2 cell = floor ( input.uv * 8.0 );
		float checker = fmod ( abs ( cell.x + cell.y ), 2.0 ) < 1.0 ? 1.0 : 0.82;

		return float4 ( float3 ( frac ( input.uv ), 0.25 ) * checker, 1.0 );

	}

	bool textured = options.x > 0.5 && mode != MODE_CLAY && mode != MODE_WIREFRAME;
	float4 base = textured ? color_texture.Sample ( wrap_sampler, input.uv ) : float4 ( 0.62, 0.63, 0.66, 1.0 );
	float roughness = 0.62;
	float metalness = 0.0;
	float occlusion = 1.0;

	if ( mode == MODE_ALBEDO )
		return float4 ( base.rgb, 1.0 );

	if ( textured && ( flags & FLAG_MATERIAL ) ) {

		float4 packed = material_texture.Sample ( wrap_sampler, input.uv );

		roughness = packed.r;
		metalness = flags & FLAG_ROUGH_ONLY ? 0.0 : packed.g;

	}

	if ( textured && ( flags & FLAG_OCCLUSION ) )
		occlusion = occlusion_texture.Sample ( wrap_sampler, input.uv ).r;

	if ( mode == MODE_ROUGHNESS )
		return float4 ( roughness.xxx, 1.0 );

	if ( mode == MODE_METALNESS )
		return float4 ( metalness.xxx, 1.0 );

	roughness = clamp ( roughness, 0.04, 1.0 );

	float3 albedo = pow ( saturate ( base.rgb ), 2.2 );
	float3 v = normalize ( eye.xyz - input.world );
	float3 f0 = lerp ( float3 ( 0.04, 0.04, 0.04 ), albedo, metalness );
	float nv = saturate ( dot ( n, v ) ) + 1e-4;
	float alpha = roughness * roughness;
	float alpha2 = alpha * alpha;
	float k = ( roughness + 1.0 ) * ( roughness + 1.0 ) / 8.0;
	float3 key = normalize ( light.xyz );
	float3 fill = normalize ( float3 ( -key.x, 0.45, -key.z ) );
	float3 lights [ 2 ] = { key, fill };
	float strengths [ 2 ] = { 3.2, 0.7 };
	float3 color = 0.0;
	float shade = shadow_term ( input.shadow );

	for ( int i = 0; i < 2; i++ ) {

		float3 l = lights [ i ];
		float3 h = normalize ( l + v );
		float nl = saturate ( dot ( n, l ) );
		float nh = saturate ( dot ( n, h ) );
		float vh = saturate ( dot ( v, h ) );
		float d = alpha2 / ( PI * pow ( nh * nh * ( alpha2 - 1.0 ) + 1.0, 2.0 ) );
		float g = ( nv / ( nv * ( 1.0 - k ) + k ) ) * ( nl / ( nl * ( 1.0 - k ) + k ) );
		float3 f = f0 + ( 1.0 - f0 ) * pow ( 1.0 - vh, 5.0 );
		float3 specular = d * g * f / ( 4.0 * nv * nl + 1e-4 );
		float3 diffuse = ( 1.0 - f ) * ( 1.0 - metalness ) * albedo / PI;

		color += ( diffuse + specular ) * strengths [ i ] * nl * ( i == 0 ? shade : 1.0 );

	}

	float4 c0 = float4 ( -1.0, -0.0275, -0.572, 0.022 );
	float4 c1 = float4 ( 1.0, 0.0425, 1.04, -0.04 );
	float4 r = roughness * c0 + c1;
	float a004 = min ( r.x * r.x, exp2 ( -9.28 * nv ) ) * r.x + r.y;
	float2 scale_bias = float2 ( -1.04, 1.04 ) * a004 + r.zw;
	float3 reflected = reflect ( -v, n );
	float3 ambient_diffuse = sky_light ( n, 1.0 ) * albedo * ( 1.0 - metalness );
	float3 ambient_specular = sky_light ( reflected, roughness ) * ( f0 * scale_bias.x + scale_bias.y );

	color += ( ambient_diffuse * 0.55 + ambient_specular * 0.8 ) * occlusion;

	return float4 ( tone_map ( color ), 1.0 );

}