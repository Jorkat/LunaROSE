#include "stdafx.h"
#include "LunaRmlMinimap.h"
#include "LunaRmlDx9.h"

#include <RmlUi/Core.h>
#include <string>

#include "../DLGs/CMinimapDLG.h"
#include "../../Game.h"
#include "TPane.h"
#include "TButton.h"
#include "TControlMgr.h"

namespace
{
    constexpr int kFooterHeight = 18;

    Rml::Context* g_context = nullptr;
    Rml::ElementDocument* g_document = nullptr;
    bool g_attempted = false;

    enum ElementIndex
    {
        Panel, Header, Zone, SizeButton, CollapseButton, MapEmpty, Footer,
        Coordinates, ElementCount
    };
    const char* kIds[ElementCount] =
    {
        "panel", "header", "zone", "size_button", "collapse_button",
        "map_empty", "footer", "coordinates"
    };
    Rml::Element* g_elements[ElementCount] = {};
    Rml::String g_lastZone;
    Rml::String g_lastCoordinates;
    Rml::String g_lastSize;
    Rml::String g_lastCollapse;

    void Px(Rml::Element* element, const char* property, int value)
    {
        element->SetProperty(property, std::to_string(value) + "px");
    }

    void Show(Rml::Element* element, bool visible)
    {
        element->SetProperty("display", visible ? "block" : "none");
    }

    void Text(Rml::Element* element, Rml::String& cached,
        const Rml::String& value)
    {
        if (cached != value)
        {
            element->SetInnerRML(value);
            cached = value;
        }
    }

    Rml::String EscapeUtf8(const std::string& value)
    {
        if (value.empty())
            return {};
        const UINT configured = CTControlMgr::GetInstance()->GetCodePage();
        const UINT cp = configured ? configured : GetACP();
        const int chars = MultiByteToWideChar(cp, 0, value.data(),
            static_cast<int>(value.size()), nullptr, 0);
        if (chars <= 0)
            return {};
        std::wstring wide(static_cast<size_t>(chars), L'\0');
        if (MultiByteToWideChar(cp, 0, value.data(),
            static_cast<int>(value.size()), &wide[0], chars) != chars)
            return {};
        const int bytes = WideCharToMultiByte(CP_UTF8, 0, wide.data(),
            chars, nullptr, 0, nullptr, nullptr);
        if (bytes <= 0)
            return {};
        Rml::String utf8(static_cast<size_t>(bytes), '\0');
        if (WideCharToMultiByte(CP_UTF8, 0, wide.data(), chars,
            &utf8[0], bytes, nullptr, nullptr) != bytes)
            return {};
        Rml::String escaped;
        for (char c : utf8)
        {
            switch (c)
            {
            case '&': escaped += "&amp;"; break;
            case '<': escaped += "&lt;"; break;
            case '>': escaped += "&gt;"; break;
            case '"': escaped += "&quot;"; break;
            case '\'': escaped += "&#39;"; break;
            default: escaped += c; break;
            }
        }
        return escaped;
    }

    void Clear()
    {
        if (g_context)
            Rml::RemoveContext("lunarose_minimap");
        g_context = nullptr;
        g_document = nullptr;
        for (auto& element : g_elements)
            element = nullptr;
        g_lastZone.clear();
        g_lastCoordinates.clear();
        g_lastSize.clear();
        g_lastCollapse.clear();
    }

    bool EnsureDocument(int width, int height)
    {
        if (g_document)
            return true;
        if (g_attempted || !LunaRmlDx9::IsReady())
            return false;
        g_attempted = true;
        g_context = Rml::CreateContext("lunarose_minimap",
            Rml::Vector2i(width, height));
        if (g_context)
            g_document = g_context->LoadDocument("3DDATA/UI/RML/minimap.rml");
        if (g_document)
        {
            bool ready = true;
            for (int i = 0; i < ElementCount; ++i)
            {
                g_elements[i] = g_document->GetElementById(kIds[i]);
                ready = ready && g_elements[i] != nullptr;
            }
            if (ready)
            {
                g_document->Show();
                return true;
            }
        }
        Clear();
        OutputDebugStringA("[LunaROSE RmlUi] Minimap unavailable; using legacy UI.\n");
        return false;
    }

    CTButton* FindButton(CTPane* pane, unsigned int id)
    {
        CWinCtrl* control = pane->FindChild(id);
        if (!control || control->GetControlType() != CTRL_BUTTON ||
            !control->IsVision())
            return nullptr;
        return static_cast<CTButton*>(control);
    }

    // Read the real native hitboxes; never resize or move these controls.
    // An incompatible XML layout leaves the entire native minimap visible.
    bool GetButtonRect(CTButton* button, const POINT& origin,
        int mapWidth, int mapHeight, RECT& rect)
    {
        if (!button)
            return false;
        const POINT p = button->GetPosition();
        rect.left = p.x - origin.x;
        rect.top = p.y - origin.y;
        rect.right = rect.left + button->GetWidth();
        rect.bottom = rect.top + button->GetHeight();
        return rect.left >= 0 && rect.top >= 0 &&
            button->GetWidth() >= 4 && button->GetHeight() >= 4 &&
            rect.right <= mapWidth && rect.bottom <= mapHeight;
    }

    void PlaceButton(Rml::Element* element, CTButton* button,
        const RECT& rect, Rml::String& cache, const char* label)
    {
        // Absolute children are relative to the inner edge of the
        // one-pixel frame. Native positions refer to the outer edge.
        Px(element, "left", rect.left - 1);
        Px(element, "top", rect.top - 1);
        Px(element, "width", rect.right - rect.left - 2);
        Px(element, "height", rect.bottom - rect.top - 2);
        Px(element, "line-height", rect.bottom - rect.top - 2);
        const bool enabled = button->IsEnable();
        const int state = button->GetButtonState();
        element->SetClass("is-disabled", !enabled);
        element->SetClass("is-hover", enabled && state == CTButton::BS_MOUSEOVER);
        element->SetClass("is-pressed", enabled && state == CTButton::BS_CLICKED);
        Text(element, cache, label);
    }
}

bool LunaRmlMinimap::Draw(CMinimapDLG& map, bool expanded, bool minimized,
    bool hasMap, const char* zone, int worldX, int worldY, int captionHeight)
{
    const int sw = ::getScreenWidth();
    const int sh = ::getScreenHeight();
    const int w = map.GetWidth();
    const int h = map.GetHeight();
    if (!map.IsVision() || !LunaRmlDx9::IsReady() ||
        sw <= 0 || sh <= 0 || w < 40 || h < 4)
        return false;

    auto* control = map.Find(expanded ?
        CMinimapDLG::IID_PANE_BIG : CMinimapDLG::IID_PANE_SMALL);
    if (!control || control->GetControlType() != CTRL_PANE ||
        !control->IsVision())
        return false;
    auto* pane = static_cast<CTPane*>(control);

    auto* size = FindButton(pane, expanded ?
        CMinimapDLG::IID_BTN_NORMAL : CMinimapDLG::IID_BTN_EXPAND);
    auto* collapse = FindButton(pane, expanded ?
        CMinimapDLG::IID_BTN_MINIMIZE_BIG : CMinimapDLG::IID_BTN_MINIMIZE_SMALL);
    const POINT pos = map.GetPosition();
    RECT sizeRect = {}, collapseRect = {};
    if (!GetButtonRect(size, pos, w, h, sizeRect) ||
        !GetButtonRect(collapse, pos, w, h, collapseRect))
        return false;

    int headerHeight = minimized ? h : captionHeight;
    if (headerHeight < sizeRect.bottom)
        headerHeight = sizeRect.bottom;
    if (headerHeight < collapseRect.bottom)
        headerHeight = collapseRect.bottom;
    if (headerHeight < 4 || headerHeight > h)
        return false;

    const int firstButton = sizeRect.left < collapseRect.left ?
        sizeRect.left : collapseRect.left;
    const int titleWidth = firstButton - 10;
    if (titleWidth <= 0 || (!minimized && headerHeight + kFooterHeight >= h))
        return false;

    if (!EnsureDocument(sw, sh))
        return false;

    // Transparent center: only the frame, caption and coordinate strip
    // are painted over the original render, which is the fallback.
    auto* panel = g_elements[Panel];
    Px(panel, "left", pos.x);
    Px(panel, "top", pos.y);
    Px(panel, "width", w - 2);
    Px(panel, "height", h - 2);

    const int headerInner = minimized ? h - 2 : headerHeight - 1;
    auto* header = g_elements[Header];
    Px(header, "width", w - 2);
    Px(header, "height", headerInner);

    auto* zoneText = g_elements[Zone];
    Px(zoneText, "width", titleWidth);
    Px(zoneText, "height", headerInner);
    Px(zoneText, "line-height", headerInner);
    Text(zoneText, g_lastZone, EscapeUtf8(zone ? zone : ""));

    PlaceButton(g_elements[SizeButton], size, sizeRect, g_lastSize,
        expanded ? "-" : "+");
    PlaceButton(g_elements[CollapseButton], collapse, collapseRect,
        g_lastCollapse, minimized ? "v" : "^");

    const bool showCoordinates = !minimized && hasMap;
    Show(g_elements[Footer], showCoordinates);
    if (showCoordinates)
    {
        Px(g_elements[Footer], "top", h - kFooterHeight - 1);
        Px(g_elements[Footer], "width", w - 2);
        Text(g_elements[Coordinates], g_lastCoordinates,
            std::to_string(worldX) + ", " + std::to_string(worldY));
    }

    const bool emptyMap = !minimized && !hasMap;
    Show(g_elements[MapEmpty], emptyMap);
    if (emptyMap)
    {
        Px(g_elements[MapEmpty], "top", headerInner);
        Px(g_elements[MapEmpty], "width", w - 2);
        Px(g_elements[MapEmpty], "height", h - headerInner - 2);
    }

    // Do not open or close a DX9 scene or sprite batch here.
    // Flushing preserves the original z order relative to other dialogs.
    return ::flushSprite() && LunaRmlDx9::RenderContext(g_context, sw, sh);
}

void LunaRmlMinimap::Reset()
{
    Clear();
    g_attempted = false;
}
