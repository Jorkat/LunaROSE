#pragma once
#include <windows.h>

namespace Rml
{
    class SystemInterface;
}

namespace LunaRmlSystem
{
    // The returned interface is owned here and stays alive across RmlUi shutdown.
    Rml::SystemInterface* GetInterface(HWND owner);
}
