#include "skin.h"

#include <windows.h>
#include <d3d11.h>
#include <wrl/client.h>

#include "miniz.h"
#include "stb_image.h"

#include <fstream>
#include <sstream>
#include <cctype>

namespace winmap {

using Microsoft::WRL::ComPtr;

namespace {

// Required sprite files for the fixed Winamp 2.x layout.
const char* kRequired[] = {
    "main.bmp", "cbuttons.bmp", "numbers.bmp", "playpaus.bmp",
    "titlebar.bmp", "volume.bmp", "balance.bmp", "posbar.bmp",
    "shufrep.bmp", "text.bmp",
};

bool ReadAll(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    const std::string s = ss.str();
    out.assign(s.begin(), s.end());
    return !out.empty();
}

} // namespace

Skin::Sprite* Skin::Find(const std::string& name) {
    for (auto& [n, sp] : sprites_) if (n == name) return &sp;
    return nullptr;
}
const Skin::Sprite* Skin::Find(const std::string& name) const {
    for (auto& [n, sp] : sprites_) if (n == name) return &sp;
    return nullptr;
}

ImTextureID Skin::Texture(const std::string& name) const {
    const Sprite* s = Find(name);
    return s ? s->tex : nullptr;
}
int Skin::TexWidth(const std::string& name) const {
    const Sprite* s = Find(name);
    return s ? s->w : 0;
}
int Skin::TexHeight(const std::string& name) const {
    const Sprite* s = Find(name);
    return s ? s->h : 0;
}

bool Skin::Load(const std::string& wszPath, ID3D11Device* dev) {
    loaded_ = false;
    sprites_.clear();
    if (!dev) return false;

    std::vector<uint8_t> zipBytes;
    if (!ReadAll(wszPath, zipBytes)) return false;

    mz_zip_archive zip{};
    if (!mz_zip_reader_init_mem(&zip, zipBytes.data(), zipBytes.size(), 0)) return false;

    int fileCount = (int)mz_zip_reader_get_num_files(&zip);
    for (int i = 0; i < fileCount; ++i) {
        mz_zip_archive_file_stat st{};
        if (!mz_zip_reader_file_stat(&zip, i, &st)) continue;
        std::string name = st.m_filename;
        // Only care about BMPs.
        if (name.size() < 4) continue;
        std::string ext = name.substr(name.size() - 4);
        for (auto& c : ext) c = (char)tolower(c);
        if (ext != ".bmp") continue;

        size_t size = 0;
        void* data = mz_zip_reader_extract_to_heap(&zip, i, &size, 0);
        if (!data) continue;

        int w = 0, h = 0, comp = 0;
        unsigned char* px = stbi_load_from_memory(
            static_cast<const stbi_uc*>(data), (int)size, &w, &h, &comp, 4);
        mz_free(data);
        if (!px) continue;

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = (UINT)w;
        desc.Height = (UINT)h;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA sd{};
        sd.pSysMem = px;
        sd.SysMemPitch = (UINT)w * 4;

        ComPtr<ID3D11Texture2D> tex;
        HRESULT hr = dev->CreateTexture2D(&desc, &sd, &tex);
        stbi_image_free(px);
        if (FAILED(hr)) continue;

        ComPtr<ID3D11ShaderResourceView> srv;
        hr = dev->CreateShaderResourceView(tex.Get(), nullptr, &srv);
        if (FAILED(hr)) continue;

        Sprite sp;
        sp.tex = srv.Detach(); // owned for process lifetime
        sp.w = w;
        sp.h = h;
        sprites_.emplace_back(name, sp);
    }

    mz_zip_reader_end(&zip);

    // Require every sprite the layout needs.
    for (const char* req : kRequired) {
        if (!Find(req)) {
            sprites_.clear();
            return false;
        }
    }
    loaded_ = true;
    return true;
}

} // namespace winmap