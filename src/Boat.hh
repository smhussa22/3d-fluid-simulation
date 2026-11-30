#ifndef BOAT_HH
#define BOAT_HH

#include <DirectXMath.h>

#include <array>

// a floating boat: a pointed hull that the water pushes around. the fluid solver collides particles against the hull and adds up the push they give it;
// this class turns that push (plus gravity and the player's throttle and steering) into motion
class Boat
{

public:

    // everything the compute shaders need about the hull, laid out to match the boat rows of the Params cbuffer in common.hlsli
    struct ShaderData
    {

        ::DirectX::XMFLOAT4 center {};   // xyz = hull centre, w = 1 (0 means there is no boat)
        ::DirectX::XMFLOAT4 axis_x {};   // the hull's forward axis in the world
        ::DirectX::XMFLOAT4 axis_y {};   // the hull's up axis in the world
        ::DirectX::XMFLOAT4 axis_z {};   // the hull's sideways axis in the world
        ::DirectX::XMFLOAT4 half {};     // xyz = half-length, half-height, half-width
        ::DirectX::XMFLOAT4 velocity {}; // xyz = linear velocity in m/s, w = throttle
        ::DirectX::XMFLOAT4 spin {};     // xyz = angular velocity in rad/s, w = steering

    };

    // what the ship shader needs to place the model: the hull's pose, and how the model fits it
    struct DrawData
    {

        ::DirectX::XMFLOAT4 center {};   // xyz = the hull's centre
        ::DirectX::XMFLOAT4 axis_x {};   // the hull's forward axis in the world
        ::DirectX::XMFLOAT4 axis_y {};   // up
        ::DirectX::XMFLOAT4 axis_z {};   // sideways
        ::DirectX::XMFLOAT4 fit {};      // x = model scale, y = the model's height at the waterline, z = where the middle of the hull is along the model's length, w = +1 or -1 (which end is the bow)

    };

    // the hull seen from above, scaled by the half-length and half-width (must match hull_outline in boat_hull.hlsli)
    static constexpr std::array<std::array<float, 2>, 5> outline { { { -0.881f, -1.0f }, { 0.619f, -1.0f }, { 1.119f, 0.0f }, { 0.619f, 1.0f }, { -0.881f, 1.0f } } };

    // puts the boat's centre at start; density_fraction is the boat's density as a fraction of water's (0.5 floats half-submerged)
    explicit Boat(const ::DirectX::XMFLOAT3& start, float density_fraction = 0.5f);
    ~Boat() = default;

    Boat(const Boat&) = default;
    Boat& operator=(const Boat&) = default;
    Boat(Boat&&) = default;
    Boat& operator=(Boat&&) = default;

    // back to the starting spot, level and at rest
    void reset();

    // advances the boat by dt seconds: impulse is the water's push summed over those seconds (xyz = linear impulse, then xyz = angular impulse about the centre),
    // including the reaction to its own propeller jet; throttle and steer (-1 to 1) are only passed on to the solver to drive that jet
    void update(float dt, const std::array<float, 6>& impulse, float throttle, float steer, float gravity);

    // keeps the hull above the sloped floor and inside the tank (the water only pushes the boat, it does not stop it going through the sand)
    void collide(const ::DirectX::XMFLOAT3& bounds_min, const ::DirectX::XMFLOAT3& bounds_max, float beach_start, float beach_tan);

    // true if a point is inside the hull, or within margin meters of it
    bool contains(const ::DirectX::XMFLOAT3& point, float margin) const;

    ShaderData shader_data() const;
    DrawData draw_data() const;

    const ::DirectX::XMFLOAT3& position() const;
    const ::DirectX::XMFLOAT3& velocity() const;

    // how far the bow points up (positive) or down, as the sine of the pitch angle
    float pitch() const;

private:

    ::DirectX::XMFLOAT3 m_start {};                        // where the boat starts, and goes back to on reset
    ::DirectX::XMFLOAT3 m_position {};                     // centre of the hull
    ::DirectX::XMFLOAT4 m_orientation { 0.0f, 0.0f, 0.0f, 1.0f }; // rotation as a quaternion
    ::DirectX::XMFLOAT3 m_velocity {};                     // linear velocity in m/s
    ::DirectX::XMFLOAT3 m_spin {};                         // angular velocity in rad/s (world axes)
    ::DirectX::XMFLOAT3 m_half { 1.8f, 0.3f, 0.65f };      // half-length, half-height, half-width of the hull
    float m_throttle { 0.0f };                             // engine setting from -1 (reverse) to 1 (full ahead)
    float m_steer { 0.0f };                                // -1 (left) to 1 (right): which way the propeller jet is angled
    float m_mass { 1.0f };                                 // kg
    ::DirectX::XMFLOAT3 m_inertia { 1.0f, 1.0f, 1.0f };    // moment of inertia about the hull's own forward, up and sideways axes

    // the hull's three axes in the world
    std::array<::DirectX::XMVECTOR, 3> _axes() const;

    // distance from a point (in the hull's own axes) to the hull's surface: negative inside
    float _distance(const ::DirectX::XMFLOAT3& local) const;

};

#endif // BOAT_HH
