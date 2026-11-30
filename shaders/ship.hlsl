#include "camera_common.hlsli"
#include "scene_common.hlsli"

cbuffer ShipDraw : register(b1)
{
    float4 center;  // xyz = the hull's centre
    float4 axis_x;  // the hull's forward axis in the world
    float4 axis_y;  // up
    float4 axis_z;  // sideways
    float4 fit;     // x = model scale, y = the model's height at the waterline, z = where the middle of the hull is along the model's length, w = +1 or -1 (which end is the bow)
};

StructuredBuffer<float4> mesh : register(t3);        // two float4 per vertex: (position, u) then (normal, v)
Texture2D<float> water_depth : register(t0);         // distance from the camera to the water's surface at each pixel (0 where there is no water)
Texture2D<float4> palette : register(t2);            // the model's colors
SamplerState palette_sampler : register(s0);

struct VertexOutput
{
    float4 position : SV_Position;
    float3 normal : TEXCOORD0; // the surface direction in the world
    float2 uv : TEXCOORD1;
};

// the model is drawn along +z with its keel at y = 0; turn that into the hull's own axes (x forward, y up, z sideways), then into the world
float3 hull_axes_to_world(float3 local)
{
    return axis_x.xyz * local.x + axis_y.xyz * local.y + axis_z.xyz * local.z;
}

float3 model_to_world(float3 model)
{
    const float3 local = float3((model.z - fit.z) * fit.w, model.y - fit.y, model.x * fit.w) * fit.x;
    return center.xyz + hull_axes_to_world(local);
}

float3 model_direction_to_world(float3 model)
{
    return hull_axes_to_world(float3(model.z * fit.w, model.y, model.x * fit.w));
}

// three vertices per triangle, read straight from the mesh buffer
VertexOutput vs_main(uint id : SV_VertexID)
{
    const uint first = (id / 3) * 3;
    const uint corner = id % 3;

    float4 clip[3];

    for (int i = 0; i < 3; ++i)
    {
        clip[i] = mul(float4(model_to_world(mesh[(first + i) * 2].xyz), 1.0f), view_projection);
    }

    // the default rasterizer only draws clockwise triangles (and the model's handedness is the other way round anyway), so turn any triangle that came out counter-clockwise;
    // the depth test sorts out which faces are in front
    const float2 p0 = clip[0].xy / clip[0].w;
    const float2 p1 = clip[1].xy / clip[1].w;
    const float2 p2 = clip[2].xy / clip[2].w;
    const float winding = (p1.x - p0.x) * (p2.y - p0.y) - (p1.y - p0.y) * (p2.x - p0.x);
    const uint picked = (winding > 0.0f && corner > 0) ? 3 - corner : corner;

    const float4 position_and_u = mesh[(first + picked) * 2];
    const float4 normal_and_v = mesh[(first + picked) * 2 + 1];

    VertexOutput output;
    output.position = clip[picked];
    output.normal = model_direction_to_world(normal_and_v.xyz);
    output.uv = float2(position_and_u.w, normal_and_v.w);
    return output;
}

// the model's colors, lit by the sun. the alpha says whether the water shader may touch this pixel: 1 where the water's surface is in front of the ship (so it is seen through the water),
// 0 where the ship is in front of the water (or there is none), so the ship stays clear
float4 ps_main(VertexOutput input) : SV_Target
{
    float3 normal = normalize(input.normal);

    // sails and thin parts are seen from both sides
    if (dot(normal, camera_toward.xyz) < 0.0f)
    {
        normal = -normal;
    }

    const float3 albedo = palette.Sample(palette_sampler, input.uv).rgb;
    const float3 ambient = lerp(float3(0.3f, 0.3f, 0.33f), float3(0.6f, 0.65f, 0.72f), normal.y * 0.5f + 0.5f);
    const float diffuse = saturate(dot(normal, sun_direction));
    const float3 lit = albedo * (ambient + diffuse * float3(1.0f, 0.95f, 0.85f) * 0.8f);

    const float water = water_depth.Load(int3(input.position.xy, 0));
    const float ship_distance = 1.0f / input.position.w;
    const bool under_water = water > 0.0f && water < ship_distance;
    return float4(lit, under_water ? 1.0f : 0.0f);
}
