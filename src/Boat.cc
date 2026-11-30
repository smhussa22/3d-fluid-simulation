#include "Boat.hh"

#include <algorithm>
#include <cmath>

namespace
{

    constexpr float water_density { 1000.0f };    // kg per cubic metre
    constexpr float linear_damping { 0.3f };      // per second; stands in for hull drag the solver does not capture
    constexpr float angular_damping { 0.8f };     // per second; keeps the rocking from building up

}

Boat::Boat(const ::DirectX::XMFLOAT3& start, float density_fraction) : m_start { start }, m_position { start }
{

    // the pointed prism's footprint is 3.5 (in units of half-length x half-width); mass = density x volume
    const float volume { 3.5f * m_half.x * m_half.z * 2.0f * m_half.y };
    m_mass = density_fraction * water_density * volume;

    // a box's moments of inertia stand in for the prism's
    m_inertia = { m_mass / 3.0f * (m_half.y * m_half.y + m_half.z * m_half.z), m_mass / 3.0f * (m_half.x * m_half.x + m_half.z * m_half.z), m_mass / 3.0f * (m_half.x * m_half.x + m_half.y * m_half.y) };

}

void Boat::reset()
{

    m_position = m_start;
    m_orientation = { 0.0f, 0.0f, 0.0f, 1.0f };
    m_velocity = { 0.0f, 0.0f, 0.0f };
    m_spin = { 0.0f, 0.0f, 0.0f };
    m_throttle = 0.0f;
    m_steer = 0.0f;

}

std::array<::DirectX::XMVECTOR, 3> Boat::_axes() const
{

    // in DirectXMath a rotation matrix's rows are where the x, y and z axes end up
    const ::DirectX::XMMATRIX rotation { ::DirectX::XMMatrixRotationQuaternion(::DirectX::XMLoadFloat4(&m_orientation)) };
    return { rotation.r[0], rotation.r[1], rotation.r[2] };

}

void Boat::update(float dt, const std::array<float, 6>& impulse, float throttle, float steer, float gravity)
{

    const auto axes { _axes() };

    // the engine is a propeller jet in the solver (it pushes water, and the water pushes the boat back), so it only needs to know the controls
    m_throttle = throttle;
    m_steer = steer;

    // linear motion: the water's push and gravity
    ::DirectX::XMVECTOR velocity { ::DirectX::XMLoadFloat3(&m_velocity) };
    velocity = ::DirectX::XMVectorAdd(velocity, ::DirectX::XMVectorScale(::DirectX::XMVectorSet(impulse[0], impulse[1], impulse[2], 0.0f), 1.0f / m_mass));
    velocity = ::DirectX::XMVectorAdd(velocity, ::DirectX::XMVectorSet(0.0f, gravity * dt, 0.0f, 0.0f));

    velocity = ::DirectX::XMVectorScale(velocity, std::exp(-linear_damping * dt));
    ::DirectX::XMStoreFloat3(&m_velocity, velocity);

    // turning: the water's twist (an angular impulse) divided by the moment of inertia about each of the hull's own axes
    ::DirectX::XMVECTOR spin { ::DirectX::XMLoadFloat3(&m_spin) };
    const ::DirectX::XMVECTOR twist { ::DirectX::XMVectorSet(impulse[3], impulse[4], impulse[5], 0.0f) };
    spin = ::DirectX::XMVectorAdd(spin, ::DirectX::XMVectorScale(axes[0], ::DirectX::XMVectorGetX(::DirectX::XMVector3Dot(twist, axes[0])) / m_inertia.x));
    spin = ::DirectX::XMVectorAdd(spin, ::DirectX::XMVectorScale(axes[1], ::DirectX::XMVectorGetX(::DirectX::XMVector3Dot(twist, axes[1])) / m_inertia.y));
    spin = ::DirectX::XMVectorAdd(spin, ::DirectX::XMVectorScale(axes[2], ::DirectX::XMVectorGetX(::DirectX::XMVector3Dot(twist, axes[2])) / m_inertia.z));
    spin = ::DirectX::XMVectorScale(spin, std::exp(-angular_damping * dt));
    ::DirectX::XMStoreFloat3(&m_spin, spin);

    // move, and turn by the spin's angle about the spin's axis
    ::DirectX::XMStoreFloat3(&m_position, ::DirectX::XMVectorAdd(::DirectX::XMLoadFloat3(&m_position), ::DirectX::XMVectorScale(velocity, dt)));
    const float angle { ::DirectX::XMVectorGetX(::DirectX::XMVector3Length(spin)) * dt };

    if (angle > 1e-6f)
    {

        const ::DirectX::XMVECTOR turn { ::DirectX::XMQuaternionRotationAxis(::DirectX::XMVector3Normalize(spin), angle) };
        ::DirectX::XMStoreFloat4(&m_orientation, ::DirectX::XMQuaternionNormalize(::DirectX::XMQuaternionMultiply(::DirectX::XMLoadFloat4(&m_orientation), turn)));

    }

}

void Boat::collide(const ::DirectX::XMFLOAT3& bounds_min, const ::DirectX::XMFLOAT3& bounds_max, float beach_start, float beach_tan)
{

    // check the five bottom corners of the hull against the ground, and all of them against the tank walls
    // (shortcut: only the corners are tested, so a flat patch of hull between two corners can sag into a lump in the sand; fine at this size)
    const auto axes { _axes() };
    float lift { 0.0f };
    float push_x_low { 0.0f };
    float push_x_high { 0.0f };
    float push_z_low { 0.0f };
    float push_z_high { 0.0f };

    for (const auto& point : outline)
    {

        ::DirectX::XMFLOAT3 corner {};
        const ::DirectX::XMVECTOR local { ::DirectX::XMVectorAdd(::DirectX::XMVectorAdd(::DirectX::XMVectorScale(axes[0], point[0] * m_half.x), ::DirectX::XMVectorScale(axes[1], -m_half.y)), ::DirectX::XMVectorScale(axes[2], point[1] * m_half.z)) };
        ::DirectX::XMStoreFloat3(&corner, ::DirectX::XMVectorAdd(::DirectX::XMLoadFloat3(&m_position), local));

        const float ground { bounds_min.y + std::max(0.0f, (corner.x - beach_start) * beach_tan) };
        lift = std::max(lift, ground - corner.y);
        push_x_low = std::max(push_x_low, bounds_min.x + 0.2f - corner.x);
        push_x_high = std::max(push_x_high, corner.x - (bounds_max.x - 0.05f));
        push_z_low = std::max(push_z_low, bounds_min.z + 0.05f - corner.z);
        push_z_high = std::max(push_z_high, corner.z - (bounds_max.z - 0.05f));

    }

    m_position.y += lift;

    // touching the sand or a wall: stop sinking into it and shed spin, so the boat settles instead of tumbling
    const bool touching { lift > 0.0f || push_x_low > 0.0f || push_x_high > 0.0f || push_z_low > 0.0f || push_z_high > 0.0f };

    if (touching)
    {

        m_spin = { m_spin.x * 0.7f, m_spin.y * 0.7f, m_spin.z * 0.7f };

    }

    if (lift > 0.0f)
    {

        m_velocity.y = std::max(m_velocity.y, 0.0f);

    }

    m_position.x += push_x_low - push_x_high;
    m_position.z += push_z_low - push_z_high;

    if (push_x_low > 0.0f)
    {

        m_velocity.x = std::max(m_velocity.x, 0.0f);

    }

    if (push_x_high > 0.0f)
    {

        m_velocity.x = std::min(m_velocity.x, 0.0f);

    }

    if (push_z_low > 0.0f)
    {

        m_velocity.z = std::max(m_velocity.z, 0.0f);

    }

    if (push_z_high > 0.0f)
    {

        m_velocity.z = std::min(m_velocity.z, 0.0f);

    }

}

float Boat::_distance(const ::DirectX::XMFLOAT3& local) const
{

    // the same test the solver runs: the farthest of the hull's planes (top, bottom and the five sides)
    float best { std::max(local.y - m_half.y, -local.y - m_half.y) };

    for (std::size_t i { 0uz }; i < outline.size(); ++i)
    {

        const auto& from { outline[i] };
        const auto& to { outline[(i + 1uz) % outline.size()] };
        const float ax { from[0] * m_half.x };
        const float az { from[1] * m_half.z };
        const float edge_x { to[0] * m_half.x - ax };
        const float edge_z { to[1] * m_half.z - az };
        const float length { std::sqrt(edge_x * edge_x + edge_z * edge_z) };
        best = std::max(best, (edge_z * (local.x - ax) - edge_x * (local.z - az)) / length);

    }

    return best;

}

bool Boat::contains(const ::DirectX::XMFLOAT3& point, float margin) const
{

    const auto axes { _axes() };
    const ::DirectX::XMVECTOR offset { ::DirectX::XMVectorSubtract(::DirectX::XMLoadFloat3(&point), ::DirectX::XMLoadFloat3(&m_position)) };
    const ::DirectX::XMFLOAT3 local { ::DirectX::XMVectorGetX(::DirectX::XMVector3Dot(offset, axes[0])), ::DirectX::XMVectorGetX(::DirectX::XMVector3Dot(offset, axes[1])), ::DirectX::XMVectorGetX(::DirectX::XMVector3Dot(offset, axes[2])) };
    return _distance(local) < margin;

}

Boat::ShaderData Boat::shader_data() const
{

    const auto axes { _axes() };
    ShaderData data {};
    data.center = { m_position.x, m_position.y, m_position.z, 1.0f };
    ::DirectX::XMStoreFloat4(&data.axis_x, axes[0]);
    ::DirectX::XMStoreFloat4(&data.axis_y, axes[1]);
    ::DirectX::XMStoreFloat4(&data.axis_z, axes[2]);
    data.half = { m_half.x, m_half.y, m_half.z, 0.0f };
    data.velocity = { m_velocity.x, m_velocity.y, m_velocity.z, m_throttle };
    data.spin = { m_spin.x, m_spin.y, m_spin.z, m_steer };
    return data;

}

Boat::DrawData Boat::draw_data() const
{

    const auto axes { _axes() };
    DrawData data {};
    data.center = { m_position.x, m_position.y, m_position.z, 1.0f };
    ::DirectX::XMStoreFloat4(&data.axis_x, axes[0]);
    ::DirectX::XMStoreFloat4(&data.axis_y, axes[1]);
    ::DirectX::XMStoreFloat4(&data.axis_z, axes[2]);

    // how the model sits on the hull: the model is 13 units long, so this scale makes the ship about 4.5 m; its waterline is 1 unit above its keel; the middle of its hull is half a unit
    // back from its origin along its length; and its bow points toward +z (set the last number to -1 if it ever sails backward)
    data.fit = { 0.34f, 1.0f, -0.5f, 1.0f };
    return data;

}

const ::DirectX::XMFLOAT3& Boat::position() const
{

    return m_position;

}

const ::DirectX::XMFLOAT3& Boat::velocity() const
{

    return m_velocity;

}

float Boat::pitch() const
{

    return ::DirectX::XMVectorGetY(_axes()[0]);

}
