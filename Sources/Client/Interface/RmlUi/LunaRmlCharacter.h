#pragma once

// Header-only view: compiled by the existing CharacterDLG.cpp. The game
// dialog retains ownership of input, z-order, network requests and data.
#include "LunaRmlDx9.h"
#include <RmlUi/Core.h>
#include <string>
#include <vector>
#include "TControlMgr.h"

namespace LunaRmlCharacter
{
    constexpr int Width = 420, Height = 418;
    constexpr int TitleRows = 8, TitlePitch = 31;
    constexpr int StatPitch = 32;
    enum Action
    {
        Nothing, Drag, Close, Info, Status, Union,
        PickTitle, CancelTitle, PrevTitle, NextTitle,
        StatFirst = 100, TitleFirst = 200
    };

    struct Faction
    {
        int ability;
        const char* name;
    };
    constexpr Faction Factions[] = {
        {81, "Junon Order"}, {83, "Righteous Crusaders"},
        {84, "Arumic"}, {85, "Ferrell Guild"}
    };

    inline int Clamp(int value, int lo, int hi)
    {
        return value < lo ? lo : (value > hi ? hi : value);
    }
    inline bool Inside(int x, int y, int left, int top, int w, int h)
    {
        return x >= left && y >= top && x < left + w && y < top + h;
    }
    // Coordinates here are inside the one-pixel frame, identical to RCSS.
    inline int Hit(int tab, bool picker, int x, int y)
    {
        if (Inside(x, y, 384, 7, 24, 24)) return Close;
        if (Inside(x, y, 0, 0, 384, 36)) return Drag;
        for (int i = 0; i < 3; ++i)
            if (Inside(x, y, 12 + i * 133, 42, 128, 30))
                return Info + i;
        if (tab == 0 && picker)
        {
            if (Inside(x, y, 312, 81, 96, 27)) return CancelTitle;
            if (Inside(x, y, 12, 365, 64, 32)) return PrevTitle;
            if (Inside(x, y, 344, 365, 64, 32)) return NextTitle;
            for (int i = 0; i < TitleRows; ++i)
                if (Inside(x, y, 12, 113 + i * TitlePitch, 396, 29))
                    return TitleFirst + i;
        }
        else if (tab == 0 && Inside(x, y, 132, 184, 276, 28))
            return PickTitle;
        else if (tab == 1)
        {
            for (int i = 0; i < 6; ++i)
                if (Inside(x, y, 164, 112 + i * StatPitch, 30, 26))
                    return StatFirst + i;
        }
        return Nothing;
    }
    inline int LastTitleOffset(int count)
    {
        return count > TitleRows ? count - TitleRows : 0;
    }
    inline int Percent(long long value, long long maximum)
    {
        if (maximum <= 0 || value <= 0) return 0;
        if (value >= maximum) return 100;
        return static_cast<int>(100.0 * double(value) / double(maximum));
    }
    inline bool Fits(int sw, int sh) { return sw >= Width && sh >= Height; }

    struct View
    {
        Rml::Context* context = nullptr;
        Rml::ElementDocument* document = nullptr;
        Rml::Element* Get(const Rml::String& id) const
        {
            return document->GetElementById(id);
        }
    };
    inline bool Bind(View& view)
    {
        if (!view.document) return false;
        const char* ids[] = {
            "panel", "close", "tab_info", "tab_status", "tab_union",
            "info", "status", "union", "picker", "name", "job", "clan", "title",
            "level", "exp_value", "exp_fill", "stamina_value", "stamina_fill",
            "bonus", "member", "cancel_title", "prev_title", "next_title", "page"
        };
        for (const char* id : ids) if (!view.Get(id)) return false;
        for (int i = 0; i < 6; ++i)
            if (!view.Get("basic" + std::to_string(i)) ||
                !view.Get("plus" + std::to_string(i))) return false;
        for (int i = 0; i < 8; ++i)
            if (!view.Get("combat" + std::to_string(i))) return false;
        for (int i = 0; i < 4; ++i)
            if (!view.Get("faction" + std::to_string(i)) ||
                !view.Get("points" + std::to_string(i))) return false;
        for (int i = 0; i < TitleRows; ++i)
            if (!view.Get("choice" + std::to_string(i))) return false;
        return true;
    }
    inline bool Ensure(int sw, int sh, View& view)
    {
        if (!Fits(sw, sh) || !LunaRmlDx9::IsReady()) return false;
        const char* key = "lunarose_character";
        view.context = Rml::GetContext(key);
        if (!view.context)
        {
            view.context = Rml::CreateContext(key, Rml::Vector2i(sw, sh));
            if (!view.context) return false;
            view.document = view.context->LoadDocument("3DDATA/UI/RML/character.rml");
            if (!Bind(view))
            {
                OutputDebugStringA("[LunaROSE RmlUi] Character document unavailable; using legacy UI.\n");
                return false;
            }
            view.document->Show();
            return true;
        }
        // Never keep a document/element pointer across DX9 recreation.
        view.document = view.context->GetDocument(0);
        return Bind(view);
    }
    inline void Px(Rml::Element* e, const char* property, int value)
    {
        e->SetProperty(property, std::to_string(value) + "px");
    }
    inline void Show(Rml::Element* e, bool show)
    {
        e->SetProperty("display", show ? "block" : "none");
    }
    inline Rml::String Escape(const char* legacy)
    {
        if (!legacy || !*legacy) return {};
        const UINT configured = CTControlMgr::GetInstance()->GetCodePage();
        const UINT cp = configured ? configured : GetACP();
        const int chars = MultiByteToWideChar(cp, 0, legacy, -1, nullptr, 0);
        if (chars <= 1) return {};
        std::wstring wide(static_cast<size_t>(chars), L'\0');
        if (MultiByteToWideChar(cp, 0, legacy, -1, &wide[0], chars) != chars) return {};
        const int bytes = WideCharToMultiByte(CP_UTF8, 0, wide.data(), chars - 1, nullptr, 0, nullptr, nullptr);
        if (bytes <= 0) return {};
        Rml::String utf8(static_cast<size_t>(bytes), '\0');
        if (WideCharToMultiByte(CP_UTF8, 0, wide.data(), chars - 1, &utf8[0], bytes, nullptr, nullptr) != bytes) return {};
        Rml::String out;
        for (char c : utf8)
        {
            switch (c)
            {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += c; break;
            }
        }
        return out;
    }
    inline void Text(Rml::Element* e, const Rml::String& escaped)
    {
        // Cache in the element itself; runtime shutdown cannot leave stale
        // C++ pointers or a stale value associated with a new document.
        if (e->GetAttribute<Rml::String>("data-lr-text", "") != escaped ||
            !e->GetAttribute("data-lr-text"))
        {
            e->SetInnerRML(escaped);
            e->SetAttribute("data-lr-text", escaped);
        }
    }
    inline void Button(Rml::Element* e, int action, int hover, int pressed, bool enabled = true, bool selected = false)
    {
        e->SetClass("is-hover", enabled && hover == action);
        e->SetClass("is-pressed", enabled && pressed == action);
        e->SetClass("is-disabled", !enabled);
        e->SetClass("is-active", selected);
    }
}
