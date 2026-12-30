#include "stdafx.h"
#include "LunaRmlSkillbar.h"
#include "LunaRmlSkillbarLayout.h"
#include "LunaRmlDx9.h"

#include <RmlUi/Core.h>
#include <string>

#include "../DLGs/QuickToolBAR.h"
#include "../../Game.h"
#include "TButton.h"

namespace
{
    using namespace LunaSkillbarLayout;
    Rml::Context* g_context = nullptr;
    Rml::ElementDocument* g_doc = nullptr;
    Rml::Element* g_panel = nullptr;
    Rml::Element* g_title = nullptr;
    Rml::Element* g_buttons[kButtons] = {};
    Rml::Element* g_slots[kSlots] = {};
    Rml::Element* g_labels[kSlots] = {};
    bool g_attempted = false;

    void Px(Rml::Element* element, const char* property, int n)
    {
        element->SetProperty(property, std::to_string(n) + "px");
    }

    // Child coordinates are measured from the outside of our one-pixel frame.
    void Place(Rml::Element* element, Box r, int border = 0)
    {
        Px(element, "left", r.x - 1);
        Px(element, "top", r.y - 1);
        Px(element, "width", r.w - border * 2);
        Px(element, "height", r.h - border * 2);
    }

    void Clear()
    {
        if (g_context)
            Rml::RemoveContext("lunarose_skillbar");
        g_context = nullptr;
        g_doc = nullptr;
        g_panel = nullptr;
        g_title = nullptr;
        for (auto& b : g_buttons) b = nullptr;
        for (auto& s : g_slots) s = nullptr;
        for (auto& l : g_labels) l = nullptr;
    }

    bool Ensure(int width, int height)
    {
        if (g_doc) return true;
        if (g_attempted || !LunaRmlDx9::IsReady()) return false;
        g_attempted = true;
        g_context = Rml::CreateContext("lunarose_skillbar", Rml::Vector2i(width, height));
        if (g_context)
            g_doc = g_context->LoadDocument("3DDATA/UI/RML/skillbar.rml");
        if (g_doc)
        {
            g_panel = g_doc->GetElementById("panel");
            g_title = g_doc->GetElementById("bar_title");
            bool ready = g_panel && g_title;
            for (int i = 0; i < kButtons; ++i)
            {
                const auto id = "bar_button_" + std::to_string(i + 1);
                g_buttons[i] = g_doc->GetElementById(id);
                ready = ready && g_buttons[i];
            }
            for (int i = 0; i < kSlots; ++i)
            {
                const auto id = "slot_" + std::to_string(i + 1);
                const auto label = "key_" + std::to_string(i + 1);
                g_slots[i] = g_doc->GetElementById(id);
                g_labels[i] = g_doc->GetElementById(label);
                ready = ready && g_slots[i] && g_labels[i];
            }
            if (ready)
            {
                g_doc->Show();
                return true;
            }
        }
        Clear();
        OutputDebugStringA("[LunaROSE RmlUi] Skillbar document unavailable; using functional text fallback.\n");
        return false;
    }
}

bool LunaRmlSkillbar::Draw(CQuickBAR& bar, bool vertical, int page,
    CTButton* const (&buttons)[5])
{
    const int sw = ::getScreenWidth(), sh = ::getScreenHeight();
    if (!bar.IsVision() || sw <= 0 || sh <= 0 || !LunaRmlDx9::IsReady())
        return false;
    const auto layout = LunaSkillbarLayout::Make(vertical);
    if (bar.GetWidth() != layout.width || bar.GetHeight() != layout.height)
        return false;
    for (auto* b : buttons)
        if (!b) return false;
    if (!Ensure(sw, sh))
        return false;

    const POINT pos = bar.GetPosition();
    Px(g_panel, "left", pos.x);
    Px(g_panel, "top", pos.y);
    Px(g_panel, "width", layout.width - 2);
    Px(g_panel, "height", layout.height - 2);
    Place(g_title, layout.caption);

    for (int i = 0; i < kButtons; ++i)
    {
        // Use actual hitboxes, so the visual and native input stay in sync.
        const POINT p = buttons[i]->GetPosition();
        const Box rect{int(p.x - pos.x), int(p.y - pos.y),
            buttons[i]->GetWidth(), buttons[i]->GetHeight()};
        Place(g_buttons[i], rect, 1);
        Px(g_buttons[i], "line-height", rect.h - 2);
        g_buttons[i]->SetClass("is-active", i < kPages && i == page);
        g_buttons[i]->SetClass("is-hover", buttons[i]->GetButtonState() == CTButton::BS_MOUSEOVER);
        g_buttons[i]->SetClass("is-pressed", buttons[i]->GetButtonState() == CTButton::BS_CLICKED);
    }

    for (int i = 0; i < kSlots; ++i)
    {
        const Box r = layout.slots[i];
        Place(g_slots[i], {r.x - 2, r.y - 2, r.w + 4, r.h + 4}, 1);
        Place(g_labels[i], {r.x - 2, r.y - 16, r.w + 4, 14});
    }

    // Native skill/item sprites and their cooldowns are drawn afterwards.
    return ::flushSprite() && LunaRmlDx9::RenderContext(g_context, sw, sh);
}

void LunaRmlSkillbar::Reset()
{
    Clear();
    g_attempted = false;
}
