#include "stdafx.h"
#include "LunaRmlFile.h"

#include "../../Util/VFSManager.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace
{
    constexpr size_t MaxFileSize = 64u * 1024u * 1024u;
    constexpr UINT MaxImageSize = 4096;

    void Trace(const char* status, const std::string& path)
    {
        const std::string message =
            std::string("[LunaROSE RmlUi VFS] ") + status + ": " + path + "\n";
        OutputDebugStringA(message.c_str());
    }

    bool ResolveAssetPath(const Rml::String& input, std::string& result)
    {
        if (input.empty())
            return false;

        std::string path(input.data(), input.size());
        if (path.find('\0') != std::string::npos)
            return false;
        std::replace(path.begin(), path.end(), '/', '\\');

        // Normalize ../ links before passing the archive key to TriggerVFS.
        const std::filesystem::path normalized =
            std::filesystem::path(path).lexically_normal();
        result = normalized.string();

        if (normalized.has_root_path())
        {
            // Phase 2's Windows Verdana is the only temporary disk-only font.
            char windowsDir[MAX_PATH] = {};
            const UINT length = GetWindowsDirectoryA(windowsDir, MAX_PATH);
            if (!length || length >= MAX_PATH)
                return false;

            const std::string font = std::filesystem::path(
                std::string(windowsDir) + "\\Fonts\\verdana.ttf")
                .lexically_normal().string();

            return _stricmp(result.c_str(), font.c_str()) == 0;
        }

        // Game assets may use any path under the 3DDATA root, but not a path
        // escaping that root or a URL.
        const auto first = normalized.begin();
        if (first == normalized.end() ||
            _stricmp(first->string().c_str(), "3DDATA") != 0 ||
            result.size() <= 7 ||
            result.find(':') != std::string::npos)
            return false;

        return true;
    }

    struct CloseFile
    {
        void operator()(CFileSystem* file) const
        {
            if (file)
            {
                file->CloseFile();
                file->ReleaseData();
                delete file;
            }
        }
    };

    bool ReadAll(const Rml::String& source, std::vector<unsigned char>& output)
    {
        output.clear();
        std::string path;

        if (!ResolveAssetPath(source, path))
        {
            Trace("path rejected", std::string(source.data(), source.size()));
            return false;
        }

        // Allocate an independent file object through the existing factory.
        // Do not reopen data.lr or retain a pointer into a borrowed VFS object.
        auto& manager = CVFSManager::GetSingleton();
        std::unique_ptr<CFileSystem, CloseFile> file(
            manager.GetNewFileSystem(VFS_TRIGGER_VFS));

        if (!file || !file->OpenFile(path.c_str(), OPEN_READ_BIN))
        {
            Trace("open failed", path);
            return false;
        }

        // Seek/tell works for both archive entries and loose overrides. It
        // avoids the old normal-file GetSize implementation.
        if (!file->Seek(0, FILE_POS_END))
            return false;

        const long length = file->Tell();
        if (length < 0 || static_cast<size_t>(length) > MaxFileSize ||
            !file->Seek(0, FILE_POS_SET))
            return false;

        output.resize(static_cast<size_t>(length));

        if (length != 0 &&
            file->Read(output.data(), static_cast<unsigned int>(length)) != length)
        {
            Trace("short read", path);
            output.clear();
            return false;
        }

        Trace("read OK", path);
        return true;
    }

    struct MemoryFile
    {
        std::vector<unsigned char> bytes;
        size_t position = 0;
    };

    class LunaFileInterface final : public Rml::FileInterface
    {
    public:
        Rml::FileHandle Open(const Rml::String& path) override
        {
            auto file = std::make_unique<MemoryFile>();
            if (!ReadAll(path, file->bytes))
                return 0;

            return reinterpret_cast<Rml::FileHandle>(file.release());
        }

        void Close(Rml::FileHandle handle) override
        {
            delete reinterpret_cast<MemoryFile*>(handle);
        }

        size_t Read(void* buffer, size_t count, Rml::FileHandle handle) override
        {
            auto* file = reinterpret_cast<MemoryFile*>(handle);
            if (!file || !buffer || !count || file->position > file->bytes.size())
                return 0;

            const size_t available = file->bytes.size() - file->position;
            const size_t actual = std::min(count, available);

            if (actual != 0)
            {
                std::memcpy(buffer, file->bytes.data() + file->position, actual);
                file->position += actual;
            }

            return actual;
        }

        bool Seek(Rml::FileHandle handle, long offset, int origin) override
        {
            auto* file = reinterpret_cast<MemoryFile*>(handle);
            if (!file)
                return false;

            std::int64_t base = 0;
            switch (origin)
            {
            case SEEK_SET: base = 0; break;
            case SEEK_CUR: base = static_cast<std::int64_t>(file->position); break;
            case SEEK_END: base = static_cast<std::int64_t>(file->bytes.size()); break;
            default: return false;
            }

            const std::int64_t next = base + static_cast<std::int64_t>(offset);
            if (next < 0 || next > static_cast<std::int64_t>(file->bytes.size()))
                return false;

            file->position = static_cast<size_t>(next);
            return true;
        }

        size_t Tell(Rml::FileHandle handle) override
        {
            const auto* file = reinterpret_cast<const MemoryFile*>(handle);
            return file ? file->position : 0;
        }
    };
}

Rml::FileInterface* LunaRmlFile::GetInterface()
{
    static LunaFileInterface fileInterface;
    return &fileInterface;
}

Rml::TextureHandle LunaRmlFile::LoadTexture(
    IDirect3DDevice9* device,
    Rml::Vector2i& dimensions,
    const Rml::String& source)
{
    dimensions = Rml::Vector2i(0, 0);
    if (!device)
        return 0;

    std::vector<unsigned char> bytes;
    if (!ReadAll(source, bytes) || bytes.empty())
        return 0;

    D3DXIMAGE_INFO info = {};
    if (FAILED(D3DXGetImageInfoFromFileInMemory(
        bytes.data(), static_cast<UINT>(bytes.size()), &info)))
        return 0;

    if (!info.Width || !info.Height ||
        info.Width > MaxImageSize || info.Height > MaxImageSize)
        return 0;

    // DXT2/4 contain premultiplied data and need a separate decoding policy.
    if (info.Format == D3DFMT_DXT2 || info.Format == D3DFMT_DXT4)
        return 0;

    IDirect3DTexture9* texture = nullptr;
    if (FAILED(D3DXCreateTextureFromFileInMemoryEx(
        device, bytes.data(), static_cast<UINT>(bytes.size()),
        info.Width, info.Height, 1, 0, D3DFMT_A8R8G8B8,
        D3DPOOL_MANAGED, D3DX_FILTER_LINEAR, D3DX_FILTER_NONE,
        0, nullptr, nullptr, &texture)))
        return 0;

    D3DSURFACE_DESC description = {};
    if (FAILED(texture->GetLevelDesc(0, &description)) ||
        description.Format != D3DFMT_A8R8G8B8 ||
        description.Width > MaxImageSize || description.Height > MaxImageSize)
    {
        texture->Release();
        return 0;
    }

    D3DLOCKED_RECT locked = {};
    if (FAILED(texture->LockRect(0, &locked, nullptr, 0)))
    {
        texture->Release();
        return 0;
    }

    if (locked.Pitch < static_cast<int>(description.Width * 4))
    {
        texture->UnlockRect(0);
        texture->Release();
        return 0;
    }

    // The DX9 renderer uses premultiplied alpha, while typical PNG/TGA
    // image data has straight alpha. A8R8G8B8 memory order is B,G,R,A.
    for (UINT y = 0; y < description.Height; ++y)
    {
        BYTE* row = static_cast<BYTE*>(locked.pBits) + y * locked.Pitch;
        for (UINT x = 0; x < description.Width; ++x)
        {
            BYTE* pixel = row + x * 4;
            const unsigned int alpha = pixel[3];
            for (int c = 0; c < 3; ++c)
                pixel[c] = static_cast<BYTE>((pixel[c] * alpha + 127) / 255);
        }
    }

    texture->UnlockRect(0);
    dimensions = Rml::Vector2i(static_cast<int>(info.Width), static_cast<int>(info.Height));
    return reinterpret_cast<Rml::TextureHandle>(texture);
}
