#ifndef TEXTURE_HH
#define TEXTURE_HH

#include "Graphics.hh"

#include <Windows.h>
#include <d3d11.h>
#include <wrl/client.h>

#include <string>

// an image loaded from a PNG file, ready for a pixel shader to sample
class Texture
{

public:

    // loads the file (throws if it can't be read)
    Texture(const Graphics& graphics, const std::string& path);
    ~Texture() = default;

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&&) = delete;
    Texture& operator=(Texture&&) = delete;

    // binds the image to pixel shader slot t(slot) and its sampler to s0
    void bind_pixel(const Graphics& graphics, ::UINT slot) const;

private:

    ::Microsoft::WRL::ComPtr<::ID3D11ShaderResourceView> m_srv {};  // view for reading the image in a shader
    ::Microsoft::WRL::ComPtr<::ID3D11SamplerState> m_sampler {};    // how the image is filtered when sampled

};

#endif // TEXTURE_HH
