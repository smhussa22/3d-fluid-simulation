#include "Mesh.hh"

#include <DirectXMath.h>

#include <cstdio>
#include <format>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

Mesh::Mesh(const Graphics& graphics, const std::string& path)
{

    std::ifstream file { path };

    if (!file)
    {

        throw std::runtime_error { std::format("could not open model {}", path) };

    }

    // read the file's lists of positions, texture coordinates and normals, then turn every face into plain triangles
    std::vector<::DirectX::XMFLOAT3> positions {};
    std::vector<::DirectX::XMFLOAT2> uvs {};
    std::vector<::DirectX::XMFLOAT3> normals {};
    std::vector<::DirectX::XMFLOAT4> data {};
    std::string line {};

    while (std::getline(file, line))
    {

        std::istringstream words { line };
        std::string kind {};
        words >> kind;

        if (kind == "v")
        {

            ::DirectX::XMFLOAT3 position {};
            words >> position.x >> position.y >> position.z;
            positions.push_back(position);

        }
        else if (kind == "vt")
        {

            ::DirectX::XMFLOAT2 uv {};
            words >> uv.x >> uv.y;
            uvs.push_back(uv);

        }
        else if (kind == "vn")
        {

            ::DirectX::XMFLOAT3 normal {};
            words >> normal.x >> normal.y >> normal.z;
            normals.push_back(normal);

        }
        else if (kind == "f")
        {

            // each corner reads "position/uv/normal" (1-based); a face with more than three corners is cut into a fan of triangles
            struct Corner
            {

                int position { 0 };
                int uv { 0 };
                int normal { 0 };

            };

            std::vector<Corner> corners {};
            std::string token {};

            while (words >> token)
            {

                Corner corner {};
                std::sscanf(token.c_str(), "%d/%d/%d", &corner.position, &corner.uv, &corner.normal);
                corners.push_back(corner);

            }

            for (std::size_t i { 1uz }; i + 1uz < corners.size(); ++i)
            {

                for (const Corner& corner : { corners[0], corners[i], corners[i + 1uz] })
                {

                    const ::DirectX::XMFLOAT3& position { positions.at(static_cast<std::size_t>(corner.position - 1)) };
                    const ::DirectX::XMFLOAT2& uv { uvs.at(static_cast<std::size_t>(corner.uv - 1)) };
                    const ::DirectX::XMFLOAT3& normal { normals.at(static_cast<std::size_t>(corner.normal - 1)) };

                    // the file's v runs up the image, Direct3D's runs down
                    data.emplace_back(position.x, position.y, position.z, uv.x);
                    data.emplace_back(normal.x, normal.y, normal.z, 1.0f - uv.y);

                }

            }

        }

    }

    if (data.empty())
    {

        throw std::runtime_error { std::format("model {} has no triangles", path) };

    }

    m_vertex_count = data.size() / 2uz;
    m_vertices = std::make_unique<Buffer>(graphics, sizeof(::DirectX::XMFLOAT4), data.size(), data.data());

}

const Buffer& Mesh::vertices() const
{

    return *m_vertices;

}

std::size_t Mesh::vertex_count() const
{

    return m_vertex_count;

}
