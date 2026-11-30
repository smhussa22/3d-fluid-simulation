#include "common.hlsli"
#include "boat_hull.hlsli"

StructuredBuffer<float4> accelerations : register(t0);  // pressure + viscosity acceleration from the forces pass
RWStructuredBuffer<float4> positions : register(u0);  // particle positions (the renderer reads this too)
RWStructuredBuffer<float4> velocities : register(u1); // particle velocities (w unused)
RWStructuredBuffer<int> boat_impulse : register(u2);
RWStructuredBuffer<float> foams : register(u3);       // how foamy each particle is (0 to 1): rises where the water is churned, fades over a few seconds  // the push the water gives the boat, as fixed-point integers: linear impulse xyz, then angular impulse xyz (atomic adds)

static const float jet_strength = 10.0f; // acceleration (m/s^2) the propeller gives water at its centre at full throttle
static const float impulse_scale = 4096.0f; // fixed-point units per kg m/s (GPUs can only add integers atomically); must match GpuSimulation::take_boat_impulse

[numthreads(256, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    // the last group has spare threads past the end of the buffer
    if (id.x >= particle_count)
    {
        return;
    }

    // work on local copies of this particle's data, written back at the end
    float3 position = positions[id.x].xyz;
    float3 velocity = velocities[id.x].xyz;

    // semi-implicit Euler: update the velocity first, then move using the new velocity
    velocity += accelerations[id.x].xyz * delta_time;
    velocity.y += gravity * delta_time;
    position += velocity * delta_time;

    // the boat: a particle that ends up inside the hull is moved out through the nearest face, and its velocity relative to the hull's surface loses the part pointing into it.
    // that lost momentum is exactly the push the boat feels, so it is added up into the boat's impulse (this is what makes the boat float, bob and get pushed by waves)
    float wake = 0.0f; // foam the boat stirs up in this particle this step

    if (boat_center.w > 0.5f)
    {
        const float3 offset = position - boat_center.xyz;
        const float3 local_position = float3(dot(offset, boat_axis_x.xyz), dot(offset, boat_axis_y.xyz), dot(offset, boat_axis_z.xyz));
        float3 local_normal;
        const float distance = hull_distance(local_position, boat_half.xyz, local_normal);

        // water right next to the hull that is moving relative to it is churned into foam (this is what draws the bow wave and the wake)
        if (distance < 0.3f)
        {
            const float3 rubbing = velocity - (boat_velocity.xyz + cross(boat_spin.xyz, position - boat_center.xyz));
            wake = saturate(length(rubbing) / 0.5f);
        }

        if (distance < 0.0f)
        {
            const float3 normal = local_normal.x * boat_axis_x.xyz + local_normal.y * boat_axis_y.xyz + local_normal.z * boat_axis_z.xyz;
            position -= normal * distance;

            const float3 arm = position - boat_center.xyz;
            const float3 surface_velocity = boat_velocity.xyz + cross(boat_spin.xyz, arm);
            const float into_hull = dot(velocity - surface_velocity, normal);

            if (into_hull < 0.0f)
            {
                const float3 change = -into_hull * normal;
                velocity += change;

                const float3 impulse = -particle_mass * change;
                const float3 twist = cross(arm, impulse);
                InterlockedAdd(boat_impulse[0], (int)round(impulse.x * impulse_scale));
                InterlockedAdd(boat_impulse[1], (int)round(impulse.y * impulse_scale));
                InterlockedAdd(boat_impulse[2], (int)round(impulse.z * impulse_scale));
                InterlockedAdd(boat_impulse[3], (int)round(twist.x * impulse_scale));
                InterlockedAdd(boat_impulse[4], (int)round(twist.y * impulse_scale));
                InterlockedAdd(boat_impulse[5], (int)round(twist.z * impulse_scale));
            }
        }
    }

    // the propeller: water in a ball just behind the stern is pushed backward (angled by the steering), so the boat is driven by the reaction and leaves a wake. the push the boat
    // feels is added up exactly like the hull contact above, so the engine needs no special force on the boat itself
    if (boat_center.w > 0.5f && abs(boat_velocity.w) > 0.001f)
    {
        const float3 forward = normalize(float3(boat_axis_x.x, 0.0f, boat_axis_x.z));
        const float3 sideways = float3(boat_axis_z.x, 0.0f, boat_axis_z.z);
        const float angle = boat_spin.w * 0.6f;
        const float3 jet = -(forward * cos(angle) + sideways * sin(angle)) * boat_velocity.w;

        const float3 propeller = boat_center.xyz + boat_axis_x.xyz * (-1.0f * boat_half.x - 0.1f) - boat_axis_y.xyz * (0.3f * boat_half.y);
        const float reach = 0.4f * boat_half.x;
        const float closeness = 1.0f - length(position - propeller) / reach;

        if (closeness > 0.0f)
        {
            const float3 change = jet * (jet_strength * closeness * delta_time);
            velocity += change;
            wake = 1.0f; // the propeller churns the water white

            const float3 arm = position - boat_center.xyz;
            const float3 impulse = -particle_mass * change;
            const float3 twist = cross(arm, impulse);
            InterlockedAdd(boat_impulse[0], (int)round(impulse.x * impulse_scale));
            InterlockedAdd(boat_impulse[1], (int)round(impulse.y * impulse_scale));
            InterlockedAdd(boat_impulse[2], (int)round(impulse.z * impulse_scale));
            InterlockedAdd(boat_impulse[3], (int)round(twist.x * impulse_scale));
            InterlockedAdd(boat_impulse[4], (int)round(twist.y * impulse_scale));
            InterlockedAdd(boat_impulse[5], (int)round(twist.z * impulse_scale));
        }

        // the stirred-up water just behind the propeller, wider than the jet itself, is whipped into foam too
        if (length(position - propeller) < 2.2f * reach)
        {
            wake = max(wake, 0.8f * saturate(abs(boat_velocity.w) * 2.0f));
        }
    }

    // bounce off the tank walls: put the particle back on the wall and reverse (and weaken) its velocity along that axis
    if (position.x < bounds_min.x)
    {
        position.x = bounds_min.x;
        velocity.x *= -damping;
    }

    // the wave-maker paddle: a wall at the low-x end that slides along x; water it reaches is pushed along at the paddle's speed
    if (position.x < paddle.x)
    {
        position.x = paddle.x;
        velocity.x = max(velocity.x, paddle.y);
    }

    // the sloped beach: the floor rises from beach.x at the slope angle. the ground is only ever below a particle on the beach side, so one plane test covers it;
    // a particle that dips under the plane is pushed back out along the plane's normal and its velocity into the plane is reversed (and weakened)
    if (beach.w > 0.5f)
    {
        const float3 normal = float3(-beach.y, beach.z, 0.0f);
        const float depth = dot(position - float3(beach.x, bounds_min.y, 0.0f), normal);

        if (depth < 0.0f)
        {
            position -= normal * depth;
            const float into_ground = dot(velocity, normal);

            if (into_ground < 0.0f)
            {
                velocity -= (1.0f + damping) * into_ground * normal;
            }
        }
    }

    if (position.x > bounds_max.x)
    {
        position.x = bounds_max.x;
        velocity.x *= -damping;
    }

    if (position.y < bounds_min.y)
    {
        position.y = bounds_min.y;
        velocity.y *= -damping;
    }

    if (position.y > bounds_max.y)
    {
        position.y = bounds_max.y;
        velocity.y *= -damping;
    }

    if (position.z < bounds_min.z)
    {
        position.z = bounds_min.z;
        velocity.z *= -damping;
    }

    if (position.z > bounds_max.z)
    {
        position.z = bounds_max.z;
        velocity.z *= -damping;
    }

    // foam: fast water foams, the boat adds more, and it fades over a few seconds. the foam stays with the particle, so it is carried along with the water and leaves a trail behind the boat
    const float agitation = saturate((length(velocity) - 2.0f) / 2.0f);
    foams[id.x] = max(foams[id.x] * exp(-delta_time / 5.0f), max(agitation, wake));

    positions[id.x] = float4(position, 1.0f);
    velocities[id.x] = float4(velocity, 0.0f);
}
