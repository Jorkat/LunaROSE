#pragma once

#include <RmlUi/Core/FileInterface.h>
#include <RmlUi/Core/Types.h>

struct IDirect3DDevice9;

namespace LunaRmlFile
{
    // The returned interface is owned here, not by RmlUi.
    Rml::FileInterface* GetInterface();

    Rml::TextureHandle LoadTexture(
        IDirect3DDevice9* device,
        Rml::Vector2i& dimensions,
        const Rml::String& source);
}
