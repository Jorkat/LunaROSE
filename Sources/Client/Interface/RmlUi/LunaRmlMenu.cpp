#include "stdafx.h"
#include "LunaRmlMenu.h"
#include "LunaRmlDx9.h"

#include <RmlUi/Core.h>
#include <string>

#include "../DLGs/CMenuDlg.h"
#include "../it_mgr.h"
#include "../../Game.h"
#include "TButton.h"

namespace
{
    constexpr int kWidth = 248;
    constexpr int kHeight = 356;
    constexpr int kRowX = 7;
    constexpr int kRowY = 39;
    constexpr int kRowWidth = 234;
    constexpr int kRowHeight = 29;
    constexpr int kRowPitch = 31;
    constexpr int kCount = 10;
    constexpr int kGap = 8;

    const char* kRowIds[kCount] =
    {
        "character", "item", "skill", "quest", "community",
        "clan", "help", "achievement", "option", "exit"
    };

    Rml::Context* g_context = nullptr;
    Rml::ElementDocument* g_document = nullptr;
    Rml::Element* g_panel = nullptr;
    Rml::Element* g_rows[kCount] = {};
    bool g_attempted = false;

    // Save native geometry so missing RML files, an unavailable renderer or
    // a failed draw continue to use a functional legacy menu.
    struct SavedControl
    {
        unsigned int id = 0;
        POINT offset = {};
        int width = 0;
        int height = 0;
    };

    struct NativeLayout
    {
        CMenuDlg* owner = nullptr;
        bool active = false;
        int width = 0;
        int height = 0;
        SavedControl controls[kCount];
    };
    NativeLayout g_saved;

    int ClampStart(int position, int size, int screen)
    {
        const int hi = screen > size ? screen - size : 0;
        if (position < 0) return 0;
        if (position > hi) return hi;
        return position;
    }

    // Prefer underneath the HUD. If a smaller client has no vertical
    // space, use a side/above position before falling back to clamping.
    POINT MenuPosition(int sw, int sh, int mw, int mh,
        bool hasHud, int hx, int hy, int hw, int hh)
    {
        if (!hasHud)
            return { 0, ClampStart(150, mh, sh) };

        const int x = ClampStart(hx, mw, sw);
        const int below = hy + hh + kGap;
        const int above = hy - mh - kGap;
        const int right = hx + hw + kGap;
        const int left = hx - mw - kGap;
        const int y = ClampStart(hy, mh, sh);

        if (below >= 0 && below + mh <= sh)
            return { x, below };
        if (above >= 0 && above + mh <= sh)
            return { x, above };
        if (right >= 0 && right + mw <= sw)
            return { right, y };
        if (left >= 0 && left + mw <= sw)
            return { left, y };
        return { x, ClampStart(below, mh, sh) };
    }

    void Px(Rml::Element* element, const char* property, int value)
    {
        element->SetProperty(property, std::to_string(value) + "px");
    }

    bool EnsureDocument(int width, int height)
    {
        if (g_document)
            return true;
        if (g_attempted || !LunaRmlDx9::IsReady())
            return false;
        g_attempted = true;

        g_context = Rml::CreateContext("lunarose_menu", Rml::Vector2i(width, height));
        if (g_context)
            g_document = g_context->LoadDocument("3DDATA/UI/RML/menu.rml");

        if (g_document)
        {
            g_panel = g_document->GetElementById("panel");
            bool ready = g_panel != nullptr;
            for (int i = 0; i < kCount; ++i)
            {
                g_rows[i] = g_document->GetElementById(kRowIds[i]);
                ready = ready && g_rows[i] != nullptr;
            }
            if (ready)
            {
                g_document->Show();
                return true;
            }
        }

        if (g_context)
            Rml::RemoveContext("lunarose_menu");
        g_context = nullptr;
        g_document = nullptr;
        g_panel = nullptr;
        for (auto& row : g_rows)
            row = nullptr;
        OutputDebugStringA("[LunaROSE RmlUi] Menu document unavailable; using legacy menu.\n");
        return false;
    }

    void RestoreLayout(CMenuDlg& menu)
    {
        if (!g_saved.active || g_saved.owner != &menu)
            return;

        menu.SetWidth(g_saved.width);
        menu.SetHeight(g_saved.height);
        for (const auto& saved : g_saved.controls)
        {
            if (auto* ctrl = menu.Find(saved.id))
            {
                ctrl->SetOffset(saved.offset);
                ctrl->SetWidth(saved.width);
                ctrl->SetHeight(saved.height);
            }
        }
        // Move all native children even if the dialog's top-left does not
        // change: their offsets have just been restored.
        const POINT pos = menu.GetPosition();
        const POINT offset = menu.GetOffset();
        POINT parent = { pos.x - offset.x, pos.y - offset.y };
        menu.MoveWindow(parent);
        g_saved = {};
        LunaRmlMenu::Anchor(menu);
    }

    bool ApplyLayout(CMenuDlg& menu, const unsigned int (&ids)[kCount])
    {
        CTButton* buttons[kCount] = {};
        // Do not guess XML IDs. If a data.lr layout differs, keep the
        // original functioning menu rather than map a row to the wrong action.
        for (int i = 0; i < kCount; ++i)
        {
            auto* ctrl = menu.Find(ids[i]);
            if (!ctrl || ctrl->GetControlType() != CTRL_BUTTON)
                return false;
            for (int j = 0; j < i; ++j)
                if (ids[j] == ids[i])
                    return false;
            buttons[i] = static_cast<CTButton*>(ctrl);
        }

        if (g_saved.owner != &menu)
            g_saved = {};
        if (!g_saved.active ||
            menu.GetWidth() != kWidth || menu.GetHeight() != kHeight)
        {
            g_saved = {};
            g_saved.owner = &menu;
            g_saved.active = true;
            g_saved.width = menu.GetWidth();
            g_saved.height = menu.GetHeight();
            for (int i = 0; i < kCount; ++i)
            {
                auto& saved = g_saved.controls[i];
                saved.id = ids[i];
                saved.offset = buttons[i]->GetOffset();
                saved.width = buttons[i]->GetWidth();
                saved.height = buttons[i]->GetHeight();
            }
        }

        menu.SetWidth(kWidth);
        menu.SetHeight(kHeight);
        for (int i = 0; i < kCount; ++i)
        {
            auto* button = buttons[i];
            button->SetOffset(kRowX, kRowY + i * kRowPitch);
            button->SetWidth(kRowWidth);
            button->SetHeight(kRowHeight);
        }

        LunaRmlMenu::Anchor(menu);
        // Anchor may keep the same top-left; explicitly update offsets.
        const POINT pos = menu.GetPosition();
        const POINT offset = menu.GetOffset();
        POINT parent = { pos.x - offset.x, pos.y - offset.y };
        menu.MoveWindow(parent);

        // These are visual rows only; CTButton is the only click/drag owner.
        for (int i = 0; i < kCount; ++i)
        {
            auto* button = buttons[i];
            auto* row = g_rows[i];
            const POINT point = button->GetPosition();
            row->SetProperty("display", button->IsVision() ? "block" : "none");
            Px(row, "left", point.x - pos.x - 1);
            Px(row, "top", point.y - pos.y - 1);
            Px(row, "width", button->GetWidth() - 2);
            Px(row, "height", button->GetHeight() - 2);
            const bool enabled = button->IsEnable();
            const int state = button->GetButtonState();
            row->SetClass("is-disabled", !enabled);
            row->SetClass("is-hover", enabled && state == CTButton::BS_MOUSEOVER);
            row->SetClass("is-pressed", enabled && state == CTButton::BS_CLICKED);
        }
        return true;
    }
}

void LunaRmlMenu::Anchor(CMenuDlg& menu)
{
    const int width = ::getScreenWidth();
    const int height = ::getScreenHeight();
    if (width <= 0 || height <= 0 ||
        menu.GetWidth() <= 0 || menu.GetHeight() <= 0)
        return;

    CTDialog* hud = g_itMGR.FindDlg(DLG_TYPE_INFO);
    const bool hasHud = hud && hud->IsVision();
    POINT hudPos = {};
    if (hasHud)
        hudPos = hud->GetPosition();

    const POINT desired = MenuPosition(width, height,
        menu.GetWidth(), menu.GetHeight(), hasHud,
        hudPos.x, hudPos.y,
        hasHud ? hud->GetWidth() : 0,
        hasHud ? hud->GetHeight() : 0);
    const POINT current = menu.GetPosition();
    if (current.x != desired.x || current.y != desired.y)
    {
        const POINT offset = menu.GetOffset();
        POINT parent = { desired.x - offset.x, desired.y - offset.y };
        menu.MoveWindow(parent);
    }
}

bool LunaRmlMenu::Draw(CMenuDlg& menu, const unsigned int (&ids)[10])
{
    const auto fallback = [&]()
    {
        RestoreLayout(menu);
        Anchor(menu);
        return false;
    };

    const int width = ::getScreenWidth();
    const int height = ::getScreenHeight();
    if (!menu.IsVision() || !LunaRmlDx9::IsReady() ||
        width < kWidth || height < kHeight ||
        !EnsureDocument(width, height) || !ApplyLayout(menu, ids))
        return fallback();

    const POINT pos = menu.GetPosition();
    Px(g_panel, "left", pos.x);
    Px(g_panel, "top", pos.y);
    Px(g_panel, "width", menu.GetWidth() - 2);
    Px(g_panel, "height", menu.GetHeight() - 2);

    if (!::flushSprite() || !LunaRmlDx9::RenderContext(g_context, width, height))
        return fallback();

    return true;
}

void LunaRmlMenu::Reset()
{
    if (g_context)
        Rml::RemoveContext("lunarose_menu");
    g_context = nullptr;
    g_document = nullptr;
    g_panel = nullptr;
    for (auto& row : g_rows)
        row = nullptr;
    g_attempted = false;

    // Keep the saved original geometry across device recreation. It will
    // be restored on the next Draw if the new renderer/document is unavailable.
}
