cbuffer scene : register ( b0 ) {

	row_major float4x4 view_projection;
	float4 light;
	float4 eye;
	float4 options;
	row_major float4x4 shadow_projection;

};

Texture2D sprite_texture : register ( t0 );
SamplerState wrap_sampler : register ( s0 );

struct particle_in {

	float3 position : POSITION;
	float2 uv : TEXCOORD;
	float4 color : COLOR;

};

struct particle_out {

	float4 position : SV_Position;
	float2 uv : TEXCOORD;
	float4 color : COLOR;

};

particle_out vs_particle ( particle_in input ) {

	particle_out output;

	output.position = mul ( float4 ( input.position, 1.0 ), view_projection );
	output.uv = input.uv;
	output.color = input.color;

	return output;

}

float4 ps_particle ( particle_out input ) : SV_Target {

	float4 texel;

	if ( options.x > 0.5 )
		texel = sprite_texture.Sample ( wrap_sampler, input.uv );
	else {

		float2 local = frac ( input.uv ) * 2.0 - 1.0;
		float fall = saturate ( 1.0 - length ( local ) );

		texel = float4 ( 1.0, 1.0, 1.0, fall * fall );

	}

	float3 color = texel.rgb * input.color.rgb;
	float alpha = saturate ( texel.a * input.color.a );
	int mode = ( int ) ( options.z + 0.5 );

	if ( mode == 1 )
		return float4 ( color * alpha, 0.0 );

	if ( mode == 2 )
		return float4 ( lerp ( float3 ( 0.5, 0.5, 0.5 ), color * 0.5, alpha ), 1.0 );

	return float4 ( color * alpha, alpha );

}