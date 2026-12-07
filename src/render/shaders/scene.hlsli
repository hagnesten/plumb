cbuffer scene : register ( b0 ) {

	row_major float4x4 view_projection;
	float4 light;
	float4 eye;
	float4 options;

};

static const int MODE_ALBEDO = 1;
static const int MODE_NORMALS = 2;
static const int MODE_UV = 3;
static const int MODE_CLAY = 4;
static const int MODE_WIREFRAME = 5;
static const int MODE_OVERDRAW = 6;

Texture2D color_texture : register ( t0 );
SamplerState wrap_sampler : register ( s0 );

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

};

scene_out vs_scene ( scene_in input ) {

	scene_out output;

	output.position = mul ( float4 ( input.position, 1.0 ), view_projection );
	output.world = input.position;
	output.normal = input.normal;
	output.uv = input.uv;

	return output;

}

float4 ps_scene ( scene_out input, bool front : SV_IsFrontFace ) : SV_Target {

	if ( options.y > 0.5 )
		return float4 ( input.normal, 1.0 );

	int mode = ( int ) ( options.z + 0.5 );

	if ( mode == MODE_OVERDRAW )
		return float4 ( 0.09, 0.055, 0.02, 1.0 );

	float3 n = normalize ( input.normal ) * ( front ? 1.0 : -1.0 );

	if ( mode == MODE_NORMALS )
		return float4 ( n * 0.5 + 0.5, 1.0 );

	if ( mode == MODE_UV ) {

		float2 cell = floor ( input.uv * 8.0 );
		float checker = fmod ( abs ( cell.x + cell.y ), 2.0 ) < 1.0 ? 1.0 : 0.82;

		return float4 ( float3 ( frac ( input.uv ), 0.25 ) * checker, 1.0 );

	}

	float3 l = normalize ( light.xyz );
	float3 v = normalize ( eye.xyz - input.world );
	float3 h = normalize ( l + v );
	bool textured = options.x > 0.5 && mode != MODE_CLAY && mode != MODE_WIREFRAME;
	float4 base = textured ? color_texture.Sample ( wrap_sampler, input.uv ) : float4 ( 0.62, 0.63, 0.66, 1.0 );

	if ( mode == MODE_ALBEDO )
		return float4 ( base.rgb, 1.0 );
	float diffuse = saturate ( dot ( n, l ) );
	float fill = saturate ( dot ( n, normalize ( float3 ( -l.x, 0.6, -l.z ) ) ) ) * 0.25;
	float specular = pow ( saturate ( dot ( n, h ) ), 48.0 ) * 0.35;
	float3 color = base.rgb * ( 0.28 + diffuse * 0.82 + fill ) + specular;

	return float4 ( saturate ( color ), 1.0 );

}