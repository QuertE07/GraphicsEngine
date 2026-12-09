#include "uniforms.hlsli"
#include "Lighting.hlsli"
#include "utils.hlsli"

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
    float2 uv = input.texcoord;
    
    // pixelate
    if (material.iparams[0] & PIXELATE)
        uv = floor(uv * 300.0) / 300.0;
    
    // wave
    if (material.iparams[0] & WAVE)
        uv.x += sin(frame.time + (uv.y * 20.0)) * 0.01;
    
    float3 color = basemap_texture.Sample(basemap_sampler, uv).rgb;
    
    // grayscale
    if (material.iparams[0] & GRAYSCALE)
        color = dot(color, float3(0.299, 0.587, 0.114));
    
    // invert
    if (material.iparams[0] & INVERT)
        color = float3(1, 1, 1) - color;
    
    // tint
    if (material.iparams[0] & TINT)
        color *= material.baseColor.rgb;
    
    // grain
    if (material.iparams[0] & GRAIN)
    {
        float noise = Random(input.position.xy + frame.time);
        color += (noise - 0.5) * 0.5;
    }
    
    // scanline
    if (material.iparams[0] & SCANLINE)
        if (fmod(input.position.y, 3.0) < 1.0)
            color *= 0.75;
    
    // vignette
    if (material.iparams[0] & VIGNETTE)
    {
        float d = distance(uv, float2(0.5, 0.5));
        color *= 1.0 - smoothstep(0.3, 0.8, d);
    }
    
    // posterize
    if (material.iparams[0] & POSTERIZE)
    {
        float levels = max(2.0, (float) material.iparams[1]);
        color = floor(color * (levels - 1.0) + 0.5) / (levels - 1.0);
    }
    
    // brightness
    color *= material.params[1];
    
    return float4(color, 1);
}