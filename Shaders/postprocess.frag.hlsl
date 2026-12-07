#include "uniforms.hlsli"
#include "Lighting.hlsli"

Texture2D<float4> basemap_texture : register(t0, FRAGMENT_TEXTURE_SPACE);
SamplerState basemap_sampler : register(s0, FRAGMENT_TEXTURE_SPACE);

cbuffer FrameUniforms : register(FRAME_SLOT, FRAGMENT_UNIFORM_SPACE)
{
    Frame frame;
}

cbuffer MaterialUniforms : register(MATERIAL_SLOT, FRAGMENT_UNIFORM_SPACE)
{
    Material material;
}

struct Input
{
    float2 texcoord : TEXCOORD0;
    float4 position : SV_Position;
};

struct Output
{
	float4 color : SV_Target0;
};

float4 main(Input input) : SV_Target0
{
    float3 color = basemap_texture.Sample(basemap_sampler, input.texcoord).rgb;
    
    // invert
    //color = float3(1, 1, 1) - color;
    
    // grayscale
    float avg = (color.r + color.b + color.g) / 3;
    color = float3(avg, avg, avg);
    
    // tint
    color *= material.baseColor.rgb;
    
    // brightness
    color *= material.params[1];
    
    return float4(color, 1);
}