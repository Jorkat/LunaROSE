#include "stdafx.h"
#include "LunaRmlChat.h"
#include "LunaRmlDx9.h"

#include <RmlUi/Core.h>
#include <string>

#include "../DLGs/ChattingDLG.h"
#include "../../Game.h"
#include "TButton.h"
#include "TRadioButton.h"
#include "TListBox.h"
#include "TEditBox.h"
#include "TScrollBar.h"
#include "TScrollBox.h"

namespace
{
    const char* kContext = "lunarose_chat";
    constexpr int kTabCount = 6;
    const int kTabIds[kTabCount] = {
        CChatDLG::IID_BTN_ALL, CChatDLG::IID_BTN_WHISPER,
        CChatDLG::IID_BTN_TRADE, CChatDLG::IID_BTN_PARTY,
        CChatDLG::IID_BTN_CLAN, CChatDLG::IID_BTN_ALLIED
    };
    const char* kTabElements[kTabCount] = {
        "tab_all", "tab_whisper", "tab_trade", "tab_party", "tab_clan", "tab_ally"
    };
    const int kScrollIds[kTabCount] = {
        CChatDLG::IID_SCROLLBAR_ALL, CChatDLG::IID_SCROLLBAR_WHISPER,
        CChatDLG::IID_SCROLLBAR_TRADE, CChatDLG::IID_SCROLLBAR_PARTY,
        CChatDLG::IID_SCROLLBAR_CLAN, CChatDLG::IID_SCROLLBAR_ALLIED
    };
    const int kListIds[kTabCount] = {
        CChatDLG::IID_LISTBOX_ALL, CChatDLG::IID_LISTBOX_WHISPER,
        CChatDLG::IID_LISTBOX_TRADE, CChatDLG::IID_LISTBOX_PARTY,
        CChatDLG::IID_LISTBOX_CLAN, CChatDLG::IID_LISTBOX_ALLIED
    };
    const int kActionIds[] = {
        CChatDLG::IID_BTN_FILTER, CChatDLG::IID_BTN_CAPTURE,
        CChatDLG::IDD_BTN_SCROLLDOWN
    };
    const char* kActionElements[] = { "filter", "capture", "latest" };

    struct Box
    {
        int x = 0, y = 0, w = 0, h = 0;
    };

    int Min(int a, int b) { return a < b ? a : b; }
    int Max(int a, int b) { return a > b ? a : b; }

    bool Valid(Box b) { return b.w > 0 && b.h > 0; }

    Box Rect(CWinCtrl* control)
    {
        if (!control || !control->IsVision())
            return {};
        const POINT p = control->GetPosition();
        return { int(p.x), int(p.y), control->GetWidth(), control->GetHeight() };
    }

    Box Join(Box a, Box b)
    {
        if (!Valid(a)) return b;
        if (!Valid(b)) return a;
        const int x = Min(a.x, b.x), y = Min(a.y, b.y);
        return { x, y, Max(a.x + a.w, b.x + b.w) - x,
            Max(a.y + a.h, b.y + b.h) - y };
    }

    Box Pad(Box b, int n, int sw, int sh)
    {
        if (!Valid(b))
            return {};
        const int x = Max(0, b.x - n), y = Max(0, b.y - n);
        const int endX = Min(sw, b.x + b.w + n);
        const int endY = Min(sh, b.y + b.h + n);
        return { x, y, Max(0, endX - x), Max(0, endY - y) };
    }

    void Px(Rml::Element* element, const char* name, int n)
    {
        element->SetProperty(name, std::to_string(n) + "px");
    }

    // All elements are absolute siblings rooted in the full-screen body.
    // The positions are native screen pixels; the one-pixel border is part
    // of the rectangle, not an extra pixel outside the native hitbox.
    void Place(Rml::Element* element, Box b, int border = 1)
    {
        const bool visible = b.w > 2 * border && b.h > 2 * border;
        element->SetProperty("display", visible ? "block" : "none");
        if (!visible)
            return;
        Px(element, "left", b.x);
        Px(element, "top", b.y);
        Px(element, "width", b.w - 2 * border);
        Px(element, "height", b.h - 2 * border);
    }

    template<class T>
    T* Find(CChatDLG& chat, int id, int expected)
    {
        auto* c = chat.Find(id);
        return c && c->GetControlType() == expected ? static_cast<T*>(c) : nullptr;
    }

    struct ScrollSkin
    {
        Rml::Element* track;
        Rml::Element* up;
        Rml::Element* down;
        Rml::Element* thumb;
    };

    struct View
    {
        Rml::Element* system;
        Rml::Element* messages;
        Rml::Element* edit;
        Rml::Element* tabs[kTabCount];
        Rml::Element* actions[3];
        ScrollSkin scrolls[2];
    };

    bool Bind(Rml::ElementDocument* document, View& view)
    {
        view.system = document->GetElementById("system_log");
        view.messages = document->GetElementById("chat_log");
        view.edit = document->GetElementById("edit");
        if (!view.system || !view.messages || !view.edit)
            return false;
        for (int i = 0; i < kTabCount; ++i)
        {
            view.tabs[i] = document->GetElementById(kTabElements[i]);
            if (!view.tabs[i]) return false;
        }
        for (int i = 0; i < 3; ++i)
        {
            view.actions[i] = document->GetElementById(kActionElements[i]);
            if (!view.actions[i]) return false;
        }
        const char* prefixes[] = { "system_scroll_", "chat_scroll_" };
        for (int i = 0; i < 2; ++i)
        {
            const std::string prefix = prefixes[i];
            auto& scroll = view.scrolls[i];
            scroll.track = document->GetElementById(prefix + "track");
            scroll.up = document->GetElementById(prefix + "up");
            scroll.down = document->GetElementById(prefix + "down");
            scroll.thumb = document->GetElementById(prefix + "thumb");
            if (!scroll.track || !scroll.up || !scroll.down || !scroll.thumb)
                return false;
        }
        return true;
    }

    // No retained Rml pointers. Contexts are owned by the shared runtime
    // and automatically removed by Rml::Shutdown(). Reacquire on every
    // draw, including after logout or DX9 device recreation.
    Rml::Context* Ensure(int width, int height, View& view)
    {
        auto* context = Rml::GetContext(kContext);
        if (!context)
        {
            context = Rml::CreateContext(kContext, Rml::Vector2i(width, height));
            if (!context)
                return nullptr;
            auto* document = context->LoadDocument("3DDATA/UI/RML/chat.rml");
            if (!document || !Bind(document, view))
            {
                // Keep the empty/hidden context until runtime shutdown so
                // missing data.lr resources don't trigger a load every frame.
                OutputDebugStringA("[LunaROSE RmlUi] Chat document unavailable; using legacy chat.\n");
                return nullptr;
            }
            document->Show();
            return context;
        }

        auto* document = context->GetDocument(0);
        if (!document || !Bind(document, view))
            return nullptr;
        return context;
    }

    void Button(Rml::Element* element, CWinCtrl* button, bool enabled,
        bool selected, bool hovered, bool pressed)
    {
        const Box box = Rect(button);
        Place(element, box);
        if (!Valid(box))
            return;
        Px(element, "line-height", Max(1, box.h - 2));
        // Some client XML layouts give the tabs only 45-50 pixels.
        // Match their actual width instead of stretching their hitboxes.
        Px(element, "font-size", box.w < 50 ? 10 : 12);
        element->SetClass("is-active", selected);
        element->SetClass("is-disabled", !enabled);
        element->SetClass("is-hover", enabled && hovered);
        element->SetClass("is-pressed", enabled && pressed);
    }

    void NormalButton(Rml::Element* element, CTButton* button, bool available = true)
    {
        const int state = button ? button->GetButtonState() : CTButton::BS_NORMAL;
        Button(element, button, button && available && button->IsEnable(), false,
            state == CTButton::BS_MOUSEOVER, state == CTButton::BS_CLICKED);
    }

    void RadioButton(Rml::Element* element, CTRadioButton* button, bool selected)
    {
        const int state = button->GetButtonState();
        Button(element, button, button->IsEnable(), selected,
            state == CTRadioButton::BS_MOUSEOVER, false);
    }

    Box ScrollBounds(CTScrollBar* scrollbar)
    {
        if (!scrollbar || !scrollbar->IsVision())
            return {};
        Box bounds = Rect(scrollbar);
        bounds = Join(bounds, Rect(scrollbar->GetVisualPrevButton()));
        bounds = Join(bounds, Rect(scrollbar->GetVisualNextButton()));
        return Join(bounds, Rect(scrollbar->GetVisualScrollBox()));
    }

    void Scrollbar(const ScrollSkin& skin, CTScrollBar* scrollbar, CTListBox* list)
    {
        const bool visible = scrollbar && scrollbar->IsVision();
        const bool scrollable = visible && list->GetMaximum() > list->GetExtent();
        Place(skin.track, visible ? Rect(scrollbar) : Box{});
        NormalButton(skin.up, visible ? scrollbar->GetVisualPrevButton() : nullptr, scrollable);
        NormalButton(skin.down, visible ? scrollbar->GetVisualNextButton() : nullptr, scrollable);
        Place(skin.thumb, scrollable ? Rect(scrollbar->GetVisualScrollBox()) : Box{});
        skin.thumb->SetClass("is-unread", scrollable &&
            list->GetValue() < list->GetMaximum() - list->GetExtent());
    }
}

bool LunaRmlChat::Draw(CChatDLG& chat, int activeListId, int activeScrollId, int selectedTab)
{
    const int sw = ::getScreenWidth(), sh = ::getScreenHeight();
    if (!chat.IsVision() || sw <= 0 || sh <= 0 || !LunaRmlDx9::IsReady() ||
        selectedTab < 1 || selectedTab > kTabCount ||
        activeListId != kListIds[selectedTab - 1] ||
        activeScrollId != kScrollIds[selectedTab - 1])
        return false;

    auto* system = Find<CTListBox>(chat, CChatDLG::IDD_LISTBOX_TOP, CTRL_LISTBOX);
    auto* messages = Find<CTListBox>(chat, activeListId, CTRL_LISTBOX);
    auto* edit = Find<CTEditBox>(chat, CChatDLG::IID_EDITBOX, CTRL_EDITBOX);
    auto* systemScroll = Find<CTScrollBar>(chat, CChatDLG::IDD_SCROLLBAR_TOP, CTRL_SCROLLBAR);
    auto* chatScroll = Find<CTScrollBar>(chat, activeScrollId, CTRL_SCROLLBAR);
    if (!system || !messages || !edit || !systemScroll || !chatScroll ||
        !Valid(Rect(system)) || !Valid(Rect(messages)) || !Valid(Rect(edit)))
        return false;

    CTRadioButton* tabs[kTabCount] = {};
    CTButton* actions[3] = {};
    for (int i = 0; i < kTabCount; ++i)
    {
        tabs[i] = Find<CTRadioButton>(chat, kTabIds[i], CTRL_RADIOBUTTON);
        if (!tabs[i] || !Valid(Rect(tabs[i])))
            return false;

        // A mismatched XML or not-yet-selected dialog must keep its old skin.
        if (i != selectedTab - 1)
        {
            auto* other = chat.Find(kListIds[i]);
            auto* otherScroll = chat.Find(kScrollIds[i]);
            if (!other || !otherScroll || other->IsVision() || otherScroll->IsVision())
                return false;
        }
    }

    // Optional controls are painted only if present; never swallow an
    // unfamiliar control type (leave the whole legacy UI intact).
    for (int i = 0; i < 3; ++i)
    {
        if (auto* control = chat.Find(kActionIds[i]))
        {
            if (control->GetControlType() != CTRL_BUTTON)
                return false;
            actions[i] = static_cast<CTButton*>(control);
        }
    }

    View view = {};
    auto* context = Ensure(sw, sh, view);
    if (!context)
        return false;

    Box top = Join(Rect(system), ScrollBounds(systemScroll));
    Box bottom = Join(Rect(messages), ScrollBounds(chatScroll));
    bottom = Join(bottom, Rect(edit));
    for (auto* tab : tabs) bottom = Join(bottom, Rect(tab));
    for (auto* action : actions) bottom = Join(bottom, Rect(action));

    // Both panes share the same horizontal bounds. Keep their individual
    // vertical bounds so the gap and the native text positions stay intact.
    const Box shared = Join(top, bottom);
    top.x = bottom.x = shared.x;
    top.w = bottom.w = shared.w;

    Place(view.system, Pad(top, 2, sw, sh));
    Place(view.messages, Pad(bottom, 2, sw, sh));
    // Keep the border outside the legacy edit-text painting rectangle.
    Place(view.edit, Pad(Rect(edit), 1, sw, sh));
    view.edit->SetClass("is-focus", edit->IsFocus());
    for (int i = 0; i < kTabCount; ++i)
        RadioButton(view.tabs[i], tabs[i], i == selectedTab - 1);
    for (int i = 0; i < 3; ++i)
        NormalButton(view.actions[i], actions[i]);

    Scrollbar(view.scrolls[0], systemScroll, system);
    Scrollbar(view.scrolls[1], chatScroll, messages);

    // Preserve the established DX9 sprite/scene contract. All native text
    // is drawn after the RML background by CChatDLG::Draw().
    return ::flushSprite() && LunaRmlDx9::RenderContext(context, sw, sh);
}

bool LunaRmlChat::IsSkinned(CWinCtrl* control)
{
    if (!control) return false;
    const int type = control->GetControlType();
    const int id = control->GetControlID();

    if (type == CTRL_IMAGE)
        return true; // legacy bitmap backgrounds only
    if (type == CTRL_RADIOBUTTON)
    {
        for (int tab : kTabIds)
            if (id == tab) return true;
    }
    if (type == CTRL_SCROLLBAR)
    {
        if (id == CChatDLG::IDD_SCROLLBAR_TOP) return true;
        for (int scrollbar : kScrollIds)
            if (id == scrollbar) return true;
    }
    if (type == CTRL_BUTTON)
    {
        for (int action : kActionIds)
            if (id == action) return true;
    }
    return false;
}
