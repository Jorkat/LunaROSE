#include "stdafx.h"
#include "LunaRmlDx9.h"
#include "LunaRmlFile.h"
#include "LunaRmlInput.h"
#include "LunaRmlSystem.h"

#include "LunaRmlLogin.h"

#include <RmlUi/Core.h>
#include <RmlUi/Core/RenderInterface.h>
#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>

namespace
{
    // D3D9 pre-transformed vertices, using the existing screen coordinates.
    struct UiVertex
    {
        float x, y, z, rhw;
        DWORD color;
        float u, v;
    };

    constexpr DWORD UiFvf = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;

    struct Geometry
    {
        std::vector<UiVertex> vertices;
        std::vector<std::uint32_t> indices;
    };

    class Dx9Renderer final : public Rml::RenderInterface
    {
    public:
        explicit Dx9Renderer(IDirect3DDevice9* device) : m_device(device) {}

        ~Dx9Renderer() override
        {
            EndFrame();
        }

        bool BeginFrame(int width, int height)
        {
            if (!m_device || m_saved || width <= 0 || height <= 0)
                return false;

            if (FAILED(m_device->CreateStateBlock(D3DSBT_ALL, &m_saved)))
                return false;

            if (FAILED(m_saved->Capture()))
            {
                m_saved->Release();
                m_saved = nullptr;
                return false;
            }

            m_width = width;
            m_height = height;

            D3DVIEWPORT9 viewport = {};
            viewport.Width = static_cast<DWORD>(width);
            viewport.Height = static_cast<DWORD>(height);
            viewport.MinZ = 0.0f;
            viewport.MaxZ = 1.0f;

            if (FAILED(m_device->SetViewport(&viewport)))
            {
                EndFrame();
                return false;
            }

            m_device->SetVertexShader(nullptr);
            m_device->SetPixelShader(nullptr);
            m_device->SetFVF(UiFvf);

            m_device->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
            m_device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
            m_device->SetRenderState(D3DRS_LIGHTING, FALSE);
            m_device->SetRenderState(D3DRS_FOGENABLE, FALSE);
            m_device->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
            m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
            m_device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
            m_device->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
            m_device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
            m_device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
            m_device->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
            m_device->SetRenderState(D3DRS_CLIPPING, TRUE);
            m_device->SetRenderState(D3DRS_COLORVERTEX, TRUE);
            m_device->SetRenderState(D3DRS_COLORWRITEENABLE, 0x0f);
            m_device->SetRenderState(D3DRS_WRAP0, 0);
            m_device->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);

            // RmlUi 6 uses premultiplied alpha.
            m_device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
            m_device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            m_device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
            m_device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
            m_device->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);

            m_device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
            m_device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
            m_device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
            m_device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
            m_device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
            m_device->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);

            m_device->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
            m_device->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
            m_device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
            m_device->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
            m_device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
            m_device->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
            m_device->SetTextureStageState(0, D3DTSS_RESULTARG, D3DTA_CURRENT);
            m_device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
            m_device->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

            m_scissorOn = false;
            m_scissor = RECT{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
            ApplyScissor();

            return true;
        }

        void EndFrame()
        {
            if (!m_saved)
                return;

            m_saved->Apply();
            m_saved->Release();
            m_saved = nullptr;
        }

        Rml::CompiledGeometryHandle CompileGeometry(
            Rml::Span<const Rml::Vertex> vertices,
            Rml::Span<const int> indices) override
        {
            if (vertices.size() == 0 || indices.size() == 0 || indices.size() % 3 != 0)
                return 0;

            auto result = std::make_unique<Geometry>();
            result->vertices.reserve(vertices.size());
            result->indices.reserve(indices.size());

            for (const auto& v : vertices)
            {
                UiVertex dst = {};
                dst.x = v.position.x;
                dst.y = v.position.y;
                dst.z = 0.0f;
                dst.rhw = 1.0f;
                dst.color = D3DCOLOR_ARGB(
                    v.colour.alpha, v.colour.red, v.colour.green, v.colour.blue);
                dst.u = v.tex_coord.x;
                dst.v = v.tex_coord.y;
                result->vertices.push_back(dst);
            }

            for (const int index : indices)
            {
                if (index < 0 || static_cast<size_t>(index) >= vertices.size())
                    return 0;

                result->indices.push_back(static_cast<std::uint32_t>(index));
            }

            return reinterpret_cast<Rml::CompiledGeometryHandle>(result.release());
        }

        void RenderGeometry(
            Rml::CompiledGeometryHandle handle,
            Rml::Vector2f translation,
            Rml::TextureHandle texture) override
        {
            const auto* geometry = reinterpret_cast<const Geometry*>(handle);
            if (!m_saved || !geometry || (m_scissorOn && m_scissorEmpty))
                return;

            // Keep the compiled geometry immutable so it can be reused.
            m_scratch = geometry->vertices;
            for (auto& vertex : m_scratch)
            {
                // Correct D3D9's half-pixel screen-space convention.
                vertex.x += translation.x - 0.5f;
                vertex.y += translation.y - 0.5f;
            }

            auto* d3dTexture = reinterpret_cast<IDirect3DTexture9*>(texture);
            m_device->SetTexture(0, d3dTexture);

            const DWORD operation = d3dTexture ? D3DTOP_MODULATE : D3DTOP_SELECTARG1;
            m_device->SetTextureStageState(0, D3DTSS_COLOROP, operation);
            m_device->SetTextureStageState(0, D3DTSS_ALPHAOP, operation);

            const HRESULT result = m_device->DrawIndexedPrimitiveUP(
                D3DPT_TRIANGLELIST, 0,
                static_cast<UINT>(m_scratch.size()),
                static_cast<UINT>(geometry->indices.size() / 3),
                geometry->indices.data(), D3DFMT_INDEX32,
                m_scratch.data(), sizeof(UiVertex));

            if (FAILED(result) && !m_reportedDrawFailure)
            {
                m_reportedDrawFailure = true;
                OutputDebugStringA("[LunaROSE RmlUi] DX9 draw failed.\n");
            }
        }

        void ReleaseGeometry(Rml::CompiledGeometryHandle handle) override
        {
            delete reinterpret_cast<Geometry*>(handle);
        }

        Rml::TextureHandle LoadTexture(
            Rml::Vector2i& dimensions,
            const Rml::String& source) override
        {
            return LunaRmlFile::LoadTexture(
                m_device, dimensions, source
            );
        }

        Rml::TextureHandle GenerateTexture(
            Rml::Span<const Rml::byte> source, Rml::Vector2i dimensions) override
        {
            // RmlUi supplies tightly packed RGBA8 pixels for generated textures.
            if (!m_device || dimensions.x <= 0 || dimensions.y <= 0)
                return 0;

            const std::uint64_t needed =
                static_cast<std::uint64_t>(dimensions.x) * dimensions.y * 4;
            if (needed != source.size())
                return 0;

            IDirect3DTexture9* texture = nullptr;
            if (FAILED(m_device->CreateTexture(
                static_cast<UINT>(dimensions.x), static_cast<UINT>(dimensions.y),
                1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED,
                &texture, nullptr)))
                return 0;

            D3DLOCKED_RECT locked = {};
            if (FAILED(texture->LockRect(0, &locked, nullptr, 0)))
            {
                texture->Release();
                return 0;
            }

            for (int y = 0; y < dimensions.y; ++y)
            {
                auto* dst = reinterpret_cast<DWORD*>(
                    static_cast<BYTE*>(locked.pBits) + y * locked.Pitch);
                const auto* src = source.data() +
                    static_cast<size_t>(y) * dimensions.x * 4;

                for (int x = 0; x < dimensions.x; ++x)
                {
                    dst[x] = D3DCOLOR_ARGB(src[3], src[0], src[1], src[2]);
                    src += 4;
                }
            }

            texture->UnlockRect(0);
            return reinterpret_cast<Rml::TextureHandle>(texture);
        }

        void ReleaseTexture(Rml::TextureHandle handle) override
        {
            if (auto* texture = reinterpret_cast<IDirect3DTexture9*>(handle))
                texture->Release();
        }

        void EnableScissorRegion(bool enable) override
        {
            m_scissorOn = enable;
            ApplyScissor();
        }

        void SetScissorRegion(Rml::Rectanglei region) override
        {
            m_scissor = RECT{
                static_cast<LONG>(region.Left()), static_cast<LONG>(region.Top()),
                static_cast<LONG>(region.Right()), static_cast<LONG>(region.Bottom())};
            ApplyScissor();
        }

    private:
        void ApplyScissor()
        {
            if (!m_saved)
                return;

            RECT rect = {
                std::max<LONG>(0, m_scissor.left),
                std::max<LONG>(0, m_scissor.top),
                std::min<LONG>(static_cast<LONG>(m_width), m_scissor.right),
                std::min<LONG>(static_cast<LONG>(m_height), m_scissor.bottom)
            };

            m_scissorEmpty = rect.right <= rect.left || rect.bottom <= rect.top;
            m_device->SetRenderState(D3DRS_SCISSORTESTENABLE,
                m_scissorOn && !m_scissorEmpty ? TRUE : FALSE);

            if (m_scissorOn && !m_scissorEmpty)
                m_device->SetScissorRect(&rect);
        }

        IDirect3DDevice9* m_device = nullptr; // Borrowed from LunaROSE.
        IDirect3DStateBlock9* m_saved = nullptr;
        int m_width = 0;
        int m_height = 0;
        RECT m_scissor = {};
        bool m_scissorOn = false;
        bool m_scissorEmpty = false;
        bool m_reportedDrawFailure = false;
        std::vector<UiVertex> m_scratch;
    };

    std::unique_ptr<Dx9Renderer> g_renderer;
    Rml::Context* g_context = nullptr;
    bool g_initialised = false;

    const char* TestMarkup = R"RML(
<rml>
<head>
    <title>LunaROSE RmlUi Test</title>
    <style>
        body { margin: 0; font-family: Verdana; font-size: 15px; color: #ffffff; }
        #panel {
            position: absolute;
            left: 24px; top: 24px;
            width: 310px; padding: 14px;
            background-color: #202a40;
            border-width: 2px; border-color: #b7d2ef;
        }
        div {
            display: block;
        }
        #heading { font-size: 19px; color: #f0d483; margin-bottom: 8px; }
        #line { color: #cdd9e7; margin-bottom: 12px; }
        #track { height: 8px; width: 100%; background-color: #394b67; overflow: hidden; }
        #fill { height: 8px; width: 70%; background-color: #79c8a9; }
    </style>
</head>
<body>
    <div id="panel">
        <div id="heading">LunaROSE - RmlUi</div>
        <div id="line">DirectX 9 renderer active</div>
        <div id="track"><div id="fill"></div></div>
    </div>
</body>
</rml>
)RML";
}

#include "LunaRmlDx9Runtime.inl"