#ifndef BOAT_HULL_HLSLI
#define BOAT_HULL_HLSLI

// the hull seen from above: a pointed prism. x runs along the boat (bow at +x), z across it; each point is scaled by the hull's half-length and half-width.
// (must match Boat::outline in Boat.hh; x is shifted so the shape's centre of mass sits at the origin)
static const float2 hull_outline[5] = { float2(-0.881f, -1.0f), float2(0.619f, -1.0f), float2(1.119f, 0.0f), float2(0.619f, 1.0f), float2(-0.881f, 1.0f) };

// how far a point (in the hull's own axes) is from the hull's surface along its nearest face: negative inside, positive outside; normal is that face's outward direction
float hull_distance(float3 local_position, float3 half_size, out float3 normal)
{
    float best = local_position.y - half_size.y;
    normal = float3(0.0f, 1.0f, 0.0f);

    const float bottom = -local_position.y - half_size.y;

    if (bottom > best)
    {
        best = bottom;
        normal = float3(0.0f, -1.0f, 0.0f);
    }

    for (int i = 0; i < 5; ++i)
    {
        const float2 a = hull_outline[i] * half_size.xz;
        const float2 b = hull_outline[(i + 1) % 5] * half_size.xz;
        const float2 edge = b - a;
        const float2 side = normalize(float2(edge.y, -edge.x));
        const float distance = dot(side, local_position.xz - a);

        if (distance > best)
        {
            best = distance;
            normal = float3(side.x, 0.0f, side.y);
        }
    }

    return best;
}

#endif
