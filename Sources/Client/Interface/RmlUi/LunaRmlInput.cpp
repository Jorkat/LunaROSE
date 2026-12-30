#include "stdafx.h"
#include "LunaRmlInput.h"
#include <RmlUi/Core.h>
#include <RmlUi/Core/EventListener.h>
#include <RmlUi/Core/Input.h>
#include <string>

namespace
{
    Rml::Context* g_context = nullptr;
    Rml::Element* g_panel = nullptr;
    Rml::Element* g_button = nullptr;
    Rml::Element* g_status = nullptr;
    unsigned int g_clicks = 0;
    unsigned int g_rmlButtons = 0;
    unsigned int g_legacyButtons = 0;
    bool g_keyboard = false;
    bool g_exclusiveKeyboard = false;
    bool g_blocked = false;
    void (*g_onEnter)() = nullptr;
    HWND g_capture = nullptr;
    unsigned int g_highSurrogate = 0;
    unsigned char g_leadByte = 0;

    class ClickListener : public Rml::EventListener
    {
    public:
        void ProcessEvent(Rml::Event&) override
        {
            if (g_status)
                g_status->SetInnerRML("Button clicks: " + std::to_string(++g_clicks));
        }
    };
    ClickListener g_listener;

    int Modifiers()
    {
        using namespace Rml::Input;
        int mods = 0;
        if (GetKeyState(VK_CONTROL) & 0x8000) mods |= KM_CTRL;
        if (GetKeyState(VK_SHIFT) & 0x8000) mods |= KM_SHIFT;
        if (GetKeyState(VK_MENU) & 0x8000) mods |= KM_ALT;
        if (GetKeyState(VK_CAPITAL) & 1) mods |= KM_CAPSLOCK;
        if (GetKeyState(VK_NUMLOCK) & 1) mods |= KM_NUMLOCK;
        if (GetKeyState(VK_SCROLL) & 1) mods |= KM_SCROLLLOCK;
        return mods;
    }

    bool InsidePanel(Rml::Element* element)
    {
        for (; element; element = element->GetParentNode())
            if (element == g_panel)
                return true;
        return false;
    }

    void ClearKeyboard()
    {
        g_keyboard = false;
        g_highSurrogate = 0;
        g_leadByte = 0;
        if (g_context)
        {
            auto* element = g_context->GetFocusElement();
            if (InsidePanel(element))
                element->Blur();
        }
    }

    void ReleaseOurCapture()
    {
        if (g_capture && GetCapture() == g_capture)
            ReleaseCapture();
        g_capture = nullptr;
    }

    void CancelMouse()
    {
        if (g_context)
        {
            // Release pressed buttons outside the panel, not over a control.
            g_context->ProcessMouseMove(-1, -1, Modifiers());
            for (int i = 0; i != 3; ++i)
                if (g_rmlButtons & (1u << i))
                    g_context->ProcessMouseButtonUp(i, Modifiers());
            g_context->ProcessMouseLeave();
        }
        g_rmlButtons = g_legacyButtons = 0;
        ReleaseOurCapture();
    }

    bool Move(HWND window, LONG x, LONG y, int mods)
    {
        RECT client = {};
        if (!GetClientRect(window, &client) || client.right <= 0 || client.bottom <= 0)
            return false;
        const auto size = g_context->GetDimensions();
        const int px = MulDiv(x, size.x, client.right);
        const int py = MulDiv(y, size.y, client.bottom);
        if (!g_rmlButtons && (x < 0 || y < 0 || x >= client.right || y >= client.bottom))
        {
            g_context->ProcessMouseLeave();
            return false;
        }
        g_context->ProcessMouseMove(px, py, mods);
        return InsidePanel(g_context->GetHoverElement());
    }

    Rml::Input::KeyIdentifier Key(WPARAM vk, LPARAM lp)
    {
        using namespace Rml::Input;
        if (vk >= 'A' && vk <= 'Z')
            return static_cast<KeyIdentifier>(KI_A + vk - 'A');
        if (vk >= '0' && vk <= '9')
            return static_cast<KeyIdentifier>(KI_0 + vk - '0');
        if (vk >= VK_F1 && vk <= VK_F12)
            return static_cast<KeyIdentifier>(KI_F1 + vk - VK_F1);

        const bool extended = (lp & (1L << 24)) != 0;
        switch (vk)
        {
            case VK_BACK: return KI_BACK;
            case VK_TAB: return KI_TAB;
            case VK_RETURN: return KI_RETURN;
            case VK_ESCAPE: return KI_ESCAPE;
            case VK_SPACE: return KI_SPACE;
            case VK_PRIOR: return KI_PRIOR;
            case VK_NEXT: return KI_NEXT;
            case VK_END: return KI_END;
            case VK_HOME: return KI_HOME;
            case VK_LEFT: return KI_LEFT;
            case VK_UP: return KI_UP;
            case VK_RIGHT: return KI_RIGHT;
            case VK_DOWN: return KI_DOWN;
            case VK_INSERT: return KI_INSERT;
            case VK_DELETE: return KI_DELETE;
            case VK_SHIFT:
                return MapVirtualKeyA((static_cast<UINT>(lp) >> 16) & 0xff, MAPVK_VSC_TO_VK_EX)
                    == VK_RSHIFT ? KI_RSHIFT : KI_LSHIFT;
            case VK_CONTROL: return extended ? KI_RCONTROL : KI_LCONTROL;
            case VK_MENU: return extended ? KI_RMENU : KI_LMENU;
            default: return KI_UNKNOWN;
        }
    }

    void SendCodepoint(unsigned int cp)
    {
        if (cp >= 32 && cp != 127 && cp <= 0x10ffff &&
            !(cp >= 0xd800 && cp <= 0xdfff))
            g_context->ProcessTextInput(static_cast<Rml::Character>(cp));
    }

    void SendUtf16(unsigned int ch)
    {
        if (ch >= 0xd800 && ch <= 0xdbff)
        {
            g_highSurrogate = ch;
            return;
        }
        if (ch >= 0xdc00 && ch <= 0xdfff)
        {
            if (g_highSurrogate)
                SendCodepoint(0x10000 + ((g_highSurrogate - 0xd800) << 10) + ch - 0xdc00);
        }
        else
            SendCodepoint(ch);
        g_highSurrogate = 0;
    }

    void SendChar(HWND window, WPARAM wp)
    {
        if (IsWindowUnicode(window))
        {
            SendUtf16(static_cast<unsigned int>(wp));
            return;
        }

        // LunaROSE currently uses ANSI Win32 messages. Decode the active
        // Windows code page rather than treating extended bytes as Unicode.
        const auto byte = static_cast<unsigned char>(wp & 0xff);
        if (!g_leadByte && IsDBCSLeadByteEx(CP_ACP, byte))
        {
            g_leadByte = byte;
            return;
        }

        char bytes[2] = {};
        int count = 1;
        if (g_leadByte)
        {
            bytes[0] = static_cast<char>(g_leadByte);
            bytes[1] = static_cast<char>(byte);
            count = 2;
            g_leadByte = 0;
        }
        else
            bytes[0] = static_cast<char>(byte);

        wchar_t wide[2] = {};
        const int length = MultiByteToWideChar(CP_ACP, 0, bytes, count, wide, 2);
        for (int i = 0; i < length; ++i)
            SendUtf16(wide[i]);
    }
}

bool LunaRmlInput::Attach(Rml::Context* context, Rml::ElementDocument* document,
    bool exclusiveKeyboard, void (*onEnter)())
{
    Detach();
    if (!context || !document)
        return false;

    auto* panel = document->GetElementById("panel");
    auto* button = document->GetElementById("test_button");
    auto* status = document->GetElementById("test_status");
    if (!panel || (!exclusiveKeyboard && (!button || !status)))
    {
        OutputDebugStringA("[LunaROSE RmlUi] Phase 4 test elements are missing. Check data.lr.\n");
        return false;
    }

    g_context = context;
    g_panel = panel;
    g_exclusiveKeyboard = exclusiveKeyboard;
    g_blocked = false;
    g_onEnter = onEnter;
    g_button = button;
    g_status = status;
    g_clicks = 0;
    if (g_button)
        g_button->AddEventListener("click", &g_listener);
    g_context->Update();
    ClearKeyboard();
    g_keyboard = exclusiveKeyboard;
    return true;
}

void LunaRmlInput::Detach()
{
    CancelMouse();
    ClearKeyboard();
    if (g_button)
        g_button->RemoveEventListener("click", &g_listener);
    g_button = g_status = g_panel = nullptr;
    g_context = nullptr;
    g_blocked = false;
    g_exclusiveKeyboard = false;
    g_onEnter = nullptr;
}

void LunaRmlInput::SetBlocked(bool blocked)
{
    if (!g_context || blocked == g_blocked)
        return;

    g_blocked = blocked;
    if (blocked)
    {
        CancelMouse();
        ClearKeyboard();
    }
    else
        g_keyboard = g_exclusiveKeyboard;
}

void LunaRmlInput::Tick(HWND window, bool active)
{
    if (!g_context || g_blocked)
        return;
    if (!active)
    {
        if (g_rmlButtons || g_legacyButtons)
            CancelMouse();
        ClearKeyboard();
        g_context->ProcessMouseLeave();
        return;
    }

    if (g_capture && GetCapture() != g_capture)
        CancelMouse();

    // A legacy drag released outside the client may not queue a matching up.
    if (!(GetAsyncKeyState(VK_LBUTTON) & 0x8000)) g_legacyButtons &= ~1u;
    if (!(GetAsyncKeyState(VK_RBUTTON) & 0x8000)) g_legacyButtons &= ~2u;
    if (!(GetAsyncKeyState(VK_MBUTTON) & 0x8000)) g_legacyButtons &= ~4u;

    // Capture can be acquired after the application's message pump drained.
    // Avoid a stuck press if the up message was lost outside the window.
    if (((g_rmlButtons & 1u) && !(GetAsyncKeyState(VK_LBUTTON) & 0x8000)) ||
        ((g_rmlButtons & 2u) && !(GetAsyncKeyState(VK_RBUTTON) & 0x8000)) ||
        ((g_rmlButtons & 4u) && !(GetAsyncKeyState(VK_MBUTTON) & 0x8000)))
        CancelMouse();

    if (!g_rmlButtons)
    {
        POINT p = {};
        RECT rect = {};
        if (GetCursorPos(&p) && ScreenToClient(window, &p) &&
            GetClientRect(window, &rect) && !PtInRect(&rect, p))
            g_context->ProcessMouseLeave();
    }
}

bool LunaRmlInput::ProcessMouse(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (!g_context || !g_panel || !window || g_blocked)
        return false;

    int button = -1;
    bool down = false;
    bool up = false;
    switch (message)
    {
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: button = 0; down = true; break;
        case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: button = 1; down = true; break;
        case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK: button = 2; down = true; break;
        case WM_LBUTTONUP: button = 0; up = true; break;
        case WM_RBUTTONUP: button = 1; up = true; break;
        case WM_MBUTTONUP: button = 2; up = true; break;
        case WM_MOUSEMOVE: case WM_MOUSEWHEEL: break;
        case WM_MOUSELEAVE:
            g_context->ProcessMouseLeave();
            return g_rmlButtons != 0;
        default: return false;
    }

    const int mods = Modifiers();
    POINT p = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
    if (message == WM_MOUSEWHEEL && !ScreenToClient(window, &p))
        return false;
    const bool over = Move(window, p.x, p.y, mods);

    if (message == WM_MOUSEMOVE)
        return g_rmlButtons || (!g_legacyButtons && over);

    if (message == WM_MOUSEWHEEL)
    {
        if (!over || g_legacyButtons)
            return false;
        const float delta = -static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / WHEEL_DELTA;
        g_context->ProcessMouseWheel(Rml::Vector2f(0.0f, delta), mods);
        return true;
    }

    const unsigned int bit = 1u << button;
    if (down)
    {
        if ((!over && !g_rmlButtons) || g_legacyButtons)
        {
            g_legacyButtons |= bit;
            if (!g_exclusiveKeyboard)
                ClearKeyboard();
            return false;
        }

        g_rmlButtons |= bit;
        g_keyboard = true;
        if (!GetCapture())
        {
            SetCapture(window);
            if (GetCapture() == window)
                g_capture = window;
        }
        g_context->ProcessMouseButtonDown(button, mods);
        return true;
    }

    if (up)
    {
        if (g_legacyButtons & bit)
        {
            g_legacyButtons &= ~bit;
            return false;
        }
        if (!(g_rmlButtons & bit))
            return false;
        g_context->ProcessMouseButtonUp(button, mods);
        g_rmlButtons &= ~bit;
        if (!g_rmlButtons)
            ReleaseOurCapture();
        return true;
    }
    return false;
}

bool LunaRmlInput::ProcessKeyboard(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (!g_context || g_blocked || (!g_keyboard && !g_exclusiveKeyboard))
        return false;

    // The existing login accepted Enter from either edit field.
    // Suppress auto-repeat and avoid submitting a second time via RmlUi.
    if (g_onEnter && (message == WM_KEYDOWN || message == WM_KEYUP) &&
        wParam == VK_RETURN)
    {
        if (message == WM_KEYDOWN && !(lParam & (1L << 30)))
            g_onEnter();
        return true;
    }

    switch (message)
    {
        case WM_KEYDOWN:
        case WM_KEYUP:
        {
            const auto key = Key(wParam, lParam);
            if (key != Rml::Input::KI_UNKNOWN)
            {
                if (message == WM_KEYDOWN)
                    g_context->ProcessKeyDown(key, Modifiers());
                else
                    g_context->ProcessKeyUp(key, Modifiers());
            }
            // Do not let the old login receive Enter/Tab while this panel owns input.
            return true;
        }
        case WM_CHAR:
            SendChar(window, wParam);
            return true;
        default:
            // Preserve Win32 system shortcuts (Alt+F4, Alt+Enter, etc.).
            return false;
    }
}
