#include "Texture.hh"

#include "check.hh"

#include <format>
#include <stdexcept>

#define STB_IMAGE_IMPLEMENTATION
#include "../third_party/stb_image.h"

Texture::Texture(const Graphics& graphics, const std::string& path)
{

    // decode the PNG into 4 bytes per pixel
    int width { 0 };
    int height { 0 };
    int channels { 0 };
    unsigned char* pixels { ::stbi_load(path.c_str(), &width, &height, &channels, 4) };

    if (pixels == nullptr)
    {

        throw std::runtime_error { std::format("could not load image {}", path) };

    }

    // upload it as a texture that never changes
    ::D3D11_TEXTURE2D_DESC desc {};
    desc.Width = static_cast<::UINT>(width);
    desc.Height = static_cast<::UINT>(height);
    desc.MipLevels = 1u;
    desc.ArraySize = 1u;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1u;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    const ::D3D11_SUBRESOURCE_DATA initial { pixels, static_cast<::UINT>(width) * 4u, 0u };
    ::Microsoft::WRL::ComPtr<::ID3D11Texture2D> texture {};
    const ::HRESULT created { graphics.device()->CreateTexture2D(&desc, &initial, &texture) };
    ::stbi_image_free(pixels);
    check(created, "CreateTexture2D (image)");
    check(graphics.device()->CreateShaderResourceView(texture.Get(), nullptr, &m_srv), "CreateShaderResourceView (image)");

    // smooth between pixels, and never wrap past the edge of the image
    ::D3D11_SAMPLER_DESC sampler_desc {};
    sampler_desc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler_desc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler_desc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler_desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler_desc.MaxLOD = D3D11_FLOAT32_MAX;
    check(graphics.device()->CreateSamplerState(&sampler_desc, &m_sampler), "CreateSamplerState");

}

void Texture::bind_pixel(const Graphics& graphics, ::UINT slot) const
{

    ::ID3D11ShaderResourceView* view { m_srv.Get() };
    ::ID3D11SamplerState* sampler { m_sampler.Get() };
    graphics.context()->PSSetShaderResources(slot, 1u, &view);
    graphics.context()->PSSetSamplers(0u, 1u, &sampler);

}
