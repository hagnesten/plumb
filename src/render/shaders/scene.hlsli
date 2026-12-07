cbuffer scene : register ( b0 ) {

	row_major float4x4 view_projection;
	float4 light;
	float4 eye;
	float4 options;

};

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

	float3 n = normalize ( input.normal ) * ( front ? 1.0 : -1.0 );
	float3 l = normalize ( light.xyz );
	float3 v = normalize ( eye.xyz - input.world );
	float3 h = normalize ( l + v );
	float4 base = options.x > 0.5 ? color_texture.Sample ( wrap_sampler, input.uv ) : float4 ( 0.62, 0.63, 0.66, 1.0 );
	float diffuse = saturate ( dot ( n, l ) );
	float fill = saturate ( dot ( n, normalize ( float3 ( -l.x, 0.6, -l.z ) ) ) ) * 0.25;
	float specular = pow ( saturate ( dot ( n, h ) ), 48.0 ) * 0.35;
	float3 color = base.rgb * ( 0.28 + diffuse * 0.82 + fill ) + specular;

	return float4 ( saturate ( color ), 1.0 );

}