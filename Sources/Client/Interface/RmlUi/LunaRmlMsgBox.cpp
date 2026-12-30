#include "stdafx.h"
#include "LunaRmlMsgBox.h"
#include "LunaRmlDx9.h"

#include <RmlUi/Core.h>
#include "TMsgBox.h"
#include "TButton.h"
#include "TImage.h"
#include "TCaption.h"
#include "TControlMgr.h"
#include "ITFont.h"
#include <algorithm>
#include <string>

namespace
{
    Rml::Context* g_messageContext = nullptr;
    Rml::ElementDocument* g_messageDocument = nullptr;
    Rml::Element* g_panel = nullptr;
    Rml::Element* g_ok = nullptr;
    Rml::Element* g_cancel = nullptr;
    bool g_attempted = false;

    bool EnsureDocument(int width, int height)
    {
        if (g_messageDocument)
            return true;
        if (g_attempted)
            return false;
        g_attempted = true;

        g_messageContext = Rml::CreateContext(
            "lunarose_messagebox", Rml::Vector2i(width, height));
        if (g_messageContext)
        {
            g_messageDocument = g_messageContext->LoadDocument(
                "3DDATA/UI/RML/messagebox.rml");

            if (g_messageDocument)
            {
                g_panel = g_messageDocument->GetElementById("message_panel");
                g_ok = g_messageDocument->GetElementById("message_ok");
                g_cancel = g_messageDocument->GetElementById("message_cancel");
                if (g_panel && g_ok && g_cancel)
                {
                    g_messageDocument->Show();
                    return true;
                }
            }

            Rml::RemoveContext("lunarose_messagebox");
        }

        g_messageContext = nullptr;
        g_messageDocument = nullptr;
        g_panel = g_ok = g_cancel = nullptr;
        OutputDebugStringA("[LunaROSE RmlUi] Messagebox document unavailable; using legacy UI.\n");
        return false;
    }

    void Px(Rml::Element* element, const char* property, int value)
    {
        element->SetProperty(property, std::to_string(value) + "px");
    }

    bool IsShown(CTButton* button)
    {
        return button && button->IsVision();
    }

    void PositionButton(Rml::Element* element, CTButton* button, bool allowed)
    {
        if (!allowed || !IsShown(button) ||
            button->GetWidth() <= 2 || button->GetHeight() <= 2)
        {
            element->SetProperty("display", "none");
            return;
        }

        element->SetProperty("display", "block");
        const POINT p = button->GetPosition();

        // Same absolute bounds as the original CTButton.
        Px(element, "left", p.x);
        Px(element, "top", p.y);
        Px(element, "width", button->GetWidth() - 2);
        Px(element, "height", button->GetHeight() - 2);
        Px(element, "line-height", button->GetHeight() - 2);
        const bool enabled = button->IsEnable();
        const int state = button->GetButtonState();
        element->SetClass("is-disabled", !enabled);
        element->SetClass("is-hover", enabled && state == CTButton::BS_MOUSEOVER);
        element->SetClass("is-pressed", enabled && state == CTButton::BS_CLICKED);
    }

    void HideUnused(CTButton* button, bool allowed)
    {
        if (!allowed && button && button->IsVision())
        {
            button->SetButtonState(CTButton::BS_NORMAL);
            button->Hide();
        }
    }

    int PanelHeight(CTMsgBox& box, CTButton* ok, CTButton* cancel,
        CTImage* top, CTImage* middle, CTImage* bottom,
        int extraHeight, CJStringParser& parser)
    {
        int height = box.GetHeight();
        if (top && middle && bottom && middle->GetHeight() > 0)
        {
            int lines = parser.GetStringCount();
            if (extraHeight > 0)
                lines += extraHeight / middle->GetHeight() + 1;
            height = (std::max)(height, top->GetHeight() +
                lines * middle->GetHeight() + bottom->GetHeight());
        }
        const short type = box.GetButtonType();
        if (ok && (type & CTMsgBox::BT_OK))
            height = (std::max)(height, int(ok->GetOffset().y) + ok->GetHeight() + 6);
        if (cancel && (type & CTMsgBox::BT_CANCEL))
            height = (std::max)(height, int(cancel->GetOffset().y) + cancel->GetHeight() + 6);
        return height;
    }

    void StretchImage(CTImage* image, int delta)
    {
        if (!image) return;
        image->SetWidth(image->GetWidth() + delta);
        // Keep the XML sprite fallback usable at the widened width.
        image->SetSizeFit(true);
    }

    void DrawLegacyText(const POINT& pos, CJStringParser& parser)
    {
        // Preserve the original parser, including {BR}, {B}, {FC=...},
        // localized text, wrapping and the reward icon line positions.
        auto* font = CTControlMgr::GetInstance()->GetFontMgr();
        if (!font)
            return;

        font->SetTransformSprite(float(pos.x), float(pos.y));
        for (int i = 0, y = 30; i < parser.GetStringCount(); ++i, y += 22)
        {
            if (auto* line = parser.GetString(i))
                line->Draw(15, y, false);
        }
    }
}

void LunaRmlMsgBox::ConfigureWidth(CTMsgBox& box, CTImage* top,
    CTImage* middle, CTImage* bottom, CTCaption* caption)
{
    const int screenWidth = ::getScreenWidth();
    const int target = screenWidth > 0 ? (std::min)(340, screenWidth - 24) : 340;
    const int delta = target - box.GetWidth();
    if (delta <= 0) return;

    box.SetWidth(target);
    StretchImage(top, delta);
    StretchImage(middle, delta);
    StretchImage(bottom, delta);
    if (caption)
        caption->SetWidth(caption->GetWidth() + delta);
    // Recalculate the real CTButton x offsets; their native sprite sizes
    // and hit tests remain identical, including when RmlUi is unavailable.
    box.SetButtonType(box.GetButtonType());
}

void LunaRmlMsgBox::FinalizeLayout(CTMsgBox& box, CTButton* ok, CTButton* cancel,
    CTImage* top, CTImage* middle, CTImage* bottom,
    int extraHeight, CJStringParser& parser)
{
    // Match the native dialog's hit bounds to the modern panel.
    box.SetHeight(PanelHeight(box, ok, cancel, top, middle, bottom,
        extraHeight, parser));
}

void LunaRmlMsgBox::SyncButtons(CTMsgBox& box, CTButton* ok, CTButton* cancel)
{
    const short type = box.GetButtonType();
    HideUnused(ok, (type & CTMsgBox::BT_OK) != 0);
    HideUnused(cancel, (type & CTMsgBox::BT_CANCEL) != 0);
}

bool LunaRmlMsgBox::Draw(CTMsgBox& box, CTButton* ok, CTButton* cancel,
    CTImage* top, CTImage* middle, CTImage* bottom,
    int extraHeight, CJStringParser& parser)
{
    if (!box.IsVision())
        return false;

    SyncButtons(box, ok, cancel);
    if (!LunaRmlDx9::IsReady())
        return false;

    const int width = ::getScreenWidth();
    const int height = ::getScreenHeight();
    if (width <= 0 || height <= 0 || box.GetWidth() <= 4 ||
        box.GetHeight() <= 4 || !EnsureDocument(width, height))
        return false;

    const POINT pos = box.GetPosition();

    const int boxHeight = PanelHeight(box, ok, cancel, top, middle, bottom,
        extraHeight, parser);
    const short type = box.GetButtonType();

    Px(g_panel, "left", pos.x);
    Px(g_panel, "top", pos.y);
    Px(g_panel, "width", box.GetWidth() - 4);
    Px(g_panel, "height", boxHeight - 4);

    PositionButton(g_ok, ok, (type & CTMsgBox::BT_OK) != 0);
    PositionButton(g_cancel, cancel, (type & CTMsgBox::BT_CANCEL) != 0);

    // Flush existing D3DX sprites first so the RmlUi frame is drawn in
    // the same z-order as the old dialog (also when messages overlap).
    // The DX9 renderer captures/restores all device state.
    D3DXMATRIX oldTransform;
    const bool hasTransform = ::getTransformSprite(oldTransform) != 0;

    if (!::endSprite())
        return false;

    const bool rendered = LunaRmlDx9::RenderContext(
        g_messageContext, width, height);

    ::beginSprite(D3DXSPRITE_ALPHABLEND);

    if (hasTransform)
        ::setTransformSprite(oldTransform);

    if (!rendered)
        return false;

    DrawLegacyText(pos, parser);
    // Custom titles and real CSlot item icons are drawn by CMsgBox as before.
    return true;
}

void LunaRmlMsgBox::Reset()
{
    // Context ownership remains with RmlUi; Shutdown releases it.
    g_messageContext = nullptr;
    g_messageDocument = nullptr;
    g_panel = g_ok = g_cancel = nullptr;
    g_attempted = false;
}
