#ifndef MESH_HH
#define MESH_HH

#include "Buffer.hh"
#include "Graphics.hh"

#include <cstddef>
#include <memory>
#include <string>

// a triangle mesh loaded from a Wavefront .obj file. the triangles live in a GPU buffer that the vertex shader reads by vertex number (no vertex buffer or input layout, like the rest of the renderer)
class Mesh
{

public:

    // loads positions, normals and texture coordinates (throws if the file can't be read)
    Mesh(const Graphics& graphics, const std::string& path);
    ~Mesh() = default;

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&&) = delete;
    Mesh& operator=(Mesh&&) = delete;

    // two float4 per vertex, three vertices per triangle: (position xyz, u) then (normal xyz, v)
    const Buffer& vertices() const;

    // how many vertices to draw (three per triangle)
    std::size_t vertex_count() const;

private:

    std::unique_ptr<Buffer> m_vertices {}; // the vertex data above
    std::size_t m_vertex_count { 0uz };    // number of vertices

};

#endif // MESH_HH
