#pragma once
#include <windows.h>

namespace Rml
{
    class Context;
    class ElementDocument;
}

namespace LunaRmlInput
{
    // Exclusive mode is for the login screen. Optionally submit on Enter.
    bool Attach(Rml::Context* context, Rml::ElementDocument* document,
        bool exclusiveKeyboard = false, void (*onEnter)() = nullptr);
    void SetBlocked(bool blocked);
    void Detach();
    void Tick(HWND window, bool active);
    bool ProcessMouse(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    bool ProcessKeyboard(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
}
