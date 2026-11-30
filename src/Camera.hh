#ifndef CAMERA_HH
#define CAMERA_HH

#include <DirectXMath.h>

#include "Window.hh"

#include <cmath>

// yaw, pitch, and roll: https://songho.ca/opengl/gl_camera.html?utm_source=chatgpt.com#:~:text=z%3B%0A%0A%20%20%20%20return%20matrix%3B%0A%7D-,Camera%20Rotation%20(Pitch%2C%20Yaw%2C%20Roll),-Camera%20Rotations%3B%20Pitch
// spherical to cartesian coordinate converison: https://www.getzenquery.com/tools/spherical-coordinate-converter
class Camera
{
public:

    Camera() = default;
    ~Camera() = default;
    
    Camera(const Camera&) = delete;
    Camera& operator=(const Camera&) = delete;
    
    Camera(Camera&&) = delete;
    Camera& operator=(Camera&&) = delete;

    // reads the mouse from the window and updates yaw, pitch and distance (call once per frame)
    void update(Window& window);

    // the camera's vertical field of view in degrees (the normals shader needs the same number to undo the projection)
    static constexpr float fov_degrees { 60.0f };

    // everything the particle shaders need to know about the camera, laid out to match the cbuffer in particles.hlsl
    struct ShaderData
    {

        ::DirectX::XMFLOAT4X4 view_projection {}; // world -> screen
        ::DirectX::XMFLOAT4 right {};             // the camera's right direction in the world (xyz)
        ::DirectX::XMFLOAT4 up {};                // the camera's up direction in the world (xyz)
        ::DirectX::XMFLOAT4 toward {};            // the direction from the scene toward the camera (xyz)
        ::DirectX::XMFLOAT4 eye {};               // where the camera is in the world (xyz)

    };

    // the matrix plus the camera's own axes, so shaders can draw quads that face the camera
    ShaderData shader_data(float aspect) const;

    // points the camera at the middle of a box and backs it off far enough to see the whole box
    void frame(const ::DirectX::XMFLOAT3& box_min, const ::DirectX::XMFLOAT3& box_max);

    // looks at a point from a given distance, turned yaw radians around it and pitch radians above the horizon
    void set_view(const ::DirectX::XMFLOAT3& target, float distance, float yaw, float pitch);

    // slides the point the camera looks at toward a spot on the ground plane by the given fraction (0 to 1), so the camera trails a moving object smoothly
    void follow(const ::DirectX::XMFLOAT3& point, float fraction);

    // builds view * projection for the current camera, ready to upload to the constant buffer
    // takes camera position and builds the matrices ready to render hte scene
    ::DirectX::XMFLOAT4X4 viewProjection(float aspect) const;

private:

    ::DirectX::XMFLOAT3 m_target { 0, 0, 0 }; // the point in 3D space the camera looks at
    float m_yaw { 0.0f };                     // horizontal rotation angle around the target
    float m_pitch { 0.4f };                   // vertical rotation angle around the target
    float m_distance { 2.5f };                // distance between the camera and the target

    // need these two to calculate how far the mouse has moved while dragging the camera
    double m_last_x { 0.0 };                  // stores mouse cursor's x from the last frame, for measuring drag
    double m_last_y { 0.0 };                  // stores mouse cursor's cursor y from the last frame

    // the camera's position in the world, worked out from yaw, pitch, distance and the target
    ::DirectX::XMVECTOR _eye() const
    {

        float x { m_distance * std::cos(m_pitch) * std::sin(m_yaw) };
        float y { m_distance * std::sin(m_pitch) };
        float z { m_distance * std::cos(m_pitch) * std::cos(m_yaw) };

        ::DirectX::XMVECTOR eye { ::DirectX::XMVectorSet(m_target.x + x, m_target.y + y, m_target.z + z, 1.0f) };
        return eye;

    }

};

#endif // CAMERA_HH