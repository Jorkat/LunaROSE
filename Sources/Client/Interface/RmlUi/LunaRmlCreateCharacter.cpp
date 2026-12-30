#include "stdafx.h"
#include "LunaRmlCreateCharacter.h"
#include "LunaRmlDx9.h"
#include "LunaRmlInput.h"
#include <RmlUi/Core.h>
#include <RmlUi/Core/EventListener.h>
#include <RmlUi/Core/Elements/ElementFormControlInput.h>
#include <string>
#include <deque>
#include <cstring>

#include "../ExternalUI/CCreateAvata.h"
#include "../ExternalUI/ExternalUILobby.h"
#include "../../Game.h"
#include "TEditBox.h"
#include "TControlMgr.h"

namespace
{
    Rml::Context* g_context = nullptr;
    Rml::ElementDocument* g_document = nullptr;
    Rml::Element* g_panel = nullptr;
    Rml::ElementFormControlInput* g_name = nullptr;
    Rml::Element* g_complete = nullptr;
    Rml::Element* g_back = nullptr;
    Rml::Element* g_status = nullptr;
    CCreateAvata* g_legacy = nullptr;
    bool g_attempted = false;
    bool g_attached = false;
    bool g_drawn = false;
    bool g_active = false;
    bool g_blocked = true;
    unsigned int g_pendingAction = 0;
    Rml::String g_pendingName;

    // These are the existing CCreateAvata maps and selections, not new
    // values. Hidden options use exactly the same data path as visible ones.
    struct OptionBinding
    {
        const char* valueId;
        const char* prevId;
        const char* nextId;
        std::deque<AvatarSelectItem> CCreateAvata::* items;
        int CCreateAvata::* selection;
        Rml::Element* value;
        Rml::Element* prev;
        Rml::Element* next;
        Rml::String lastText;
    };
    OptionBinding g_options[] =
    {
        { "sex_value", "sex_prev", "sex_next", &CCreateAvata::m_mapSex, &CCreateAvata::m_iSelectedSex },
        { "face_value", "face_prev", "face_next", &CCreateAvata::m_mapFace, &CCreateAvata::m_iSelectedFace },
        { "hair_value", "hair_prev", "hair_next", &CCreateAvata::m_mapHair, &CCreateAvata::m_iSelectedHair },
        { "start_point_value", "start_point_prev", "start_point_next", &CCreateAvata::m_mapStartPos, &CCreateAvata::m_iSelectedStartPos },
        { "birth_stone_value", "birth_stone_prev", "birth_stone_next", &CCreateAvata::m_mapBirthStone, &CCreateAvata::m_iSelectedBirthStone }
    };

    CCreateAvata* Legacy()
    {
        return static_cast<CCreateAvata*>(g_EUILobby.GetEUI(EUI_CREATE_AVATA));
    }

    CTEditBox* LegacyEdit(CCreateAvata* dialog)
    {
        if (!dialog)
            return nullptr;
        auto* ctrl = dialog->Find(CCreateAvata::IID_EDITBOX);
        if (!ctrl || ctrl->GetControlType() != CTRL_EDITBOX)
            return nullptr;
        return static_cast<CTEditBox*>(ctrl);
    }

    bool CanUsePanel()
    {
        return g_drawn && g_active && g_legacy && g_legacy == Legacy() &&
            g_legacy->IsVision() && !g_EUILobby.IsModalMessageBoxVisible() &&
            !g_GameDATA.m_bNoUI;
    }

    Rml::String Utf8(const std::string& value)
    {
        if (value.empty())
            return {};
        const UINT configured = CTControlMgr::GetInstance()->GetCodePage();
        const UINT cp = configured ? configured : GetACP();
        int n = MultiByteToWideChar(cp, 0, value.data(),
            static_cast<int>(value.size()), nullptr, 0);
        if (n <= 0)
            return {};
        std::wstring wide(static_cast<size_t>(n), L'\0');
        if (MultiByteToWideChar(cp, 0, value.data(), static_cast<int>(value.size()),
            &wide[0], n) != n)
            return {};
        int bytes = WideCharToMultiByte(CP_UTF8, 0, wide.data(), n,
            nullptr, 0, nullptr, nullptr);
        if (bytes <= 0)
            return {};
        Rml::String out(static_cast<size_t>(bytes), '\0');
        if (WideCharToMultiByte(CP_UTF8, 0, wide.data(), n, &out[0], bytes,
            nullptr, nullptr) != bytes)
            return {};
        return out;
    }

    // Lua labels are data, never executable RML.
    Rml::String Escape(const Rml::String& value)
    {
        Rml::String result;
        for (char c : value)
        {
            switch (c)
            {
            case '&': result += "&amp;"; break;
            case '<': result += "&lt;"; break;
            case '>': result += "&gt;"; break;
            case '"': result += "&quot;"; break;
            case '\'': result += "&#39;"; break;
            default: result += c; break;
            }
        }
        return result;
    }

    void SetDisabled(Rml::Element* element, bool disabled)
    {
        if (disabled)
        {
            if (!element->HasAttribute("disabled"))
                element->SetAttribute("disabled", true);
        }
        else if (element->HasAttribute("disabled"))
            element->RemoveAttribute("disabled");
    }

    UINT LegacyCodePage()
    {
        UINT cp = CTControlMgr::GetInstance()->GetCodePage();
        return cp ? cp : GetACP();
    }

    // Preserve the character-name byte encoding expected by the original
    // edit and packet. Never silently replace or truncate a character name.
    bool ToLegacy(const Rml::String& utf8, char* output, int capacity)
    {
        if (utf8.size() > 128 ||
            utf8.find('\0') != Rml::String::npos || !output || capacity <= 1)
            return false;

        if (utf8.empty()) { output[0] = '\0'; return true; }

        wchar_t wide[128] = {};
        const int chars = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
            utf8.data(), static_cast<int>(utf8.size()), wide, 128);
        if (chars <= 0)
            return false;

        const UINT cp = LegacyCodePage();
        BOOL usedDefault = FALSE;
        const DWORD flags = cp == CP_UTF8 ? WC_ERR_INVALID_CHARS : WC_NO_BEST_FIT_CHARS;
        BOOL* defaultFlag = cp == CP_UTF8 ? nullptr : &usedDefault;
        const int bytes = WideCharToMultiByte(cp, flags, wide, chars, output,
            capacity - 1, nullptr, defaultFlag);
        SecureZeroMemory(wide, sizeof(wide));
        if (bytes <= 0 || usedDefault)
        {
            SecureZeroMemory(output, capacity);
            return false;
        }
        output[bytes] = '\0';
        return true;
    }

    void Status(const char* message)
    {
        if (g_status)
            g_status->SetInnerRML(message);
    }

    void MirrorName()
    {
        // The old edit remains alive as the original input data holder.
        // Mirroring also keeps a valid draft across a DX9 device recreation.
        char name[21] = {};
        auto* edit = LegacyEdit(g_legacy);
        if (g_name && edit && ToLegacy(g_name->GetValue(), name, sizeof(name)))
            edit->SetText(name);
    }

    void QueueAction(unsigned int control)
    {
        if (!CanUsePanel() || g_pendingAction)
            return;
        if (control == CCreateAvata::IID_BTN_OK)
        {
            if (!g_legacy->RmlOptionsReady())
                return;
            g_pendingName = g_name->GetValue();
        }
        g_pendingAction = control;
    }

    void Submit()
    {
        QueueAction(CCreateAvata::IID_BTN_OK);
    }

    class CreateListener final : public Rml::EventListener
    {
    public:
        void ProcessEvent(Rml::Event& event) override
        {
            if (!CanUsePanel())
                return;
            for (auto* element = event.GetTargetElement(); element && element != g_panel;
                element = element->GetParentNode())
            {
                const int control = element->GetAttribute<int>("data-action", 0);
                if (control)
                {
                    if (!element->HasAttribute("disabled"))
                        QueueAction(static_cast<unsigned int>(control));
                    return;
                }
            }
        }
    };
    CreateListener g_listener;

    class NameListener final : public Rml::EventListener
    {
    public:
        void ProcessEvent(Rml::Event&) override
        {
            if (CanUsePanel())
            {
                Status("");
                MirrorName();
            }
        }
    };
    NameListener g_nameListener;

    void Refresh()
    {
        if (!g_document || !g_legacy || g_legacy != Legacy())
            return;

        for (auto& option : g_options)
        {
            const auto& items = g_legacy->*(option.items);
            const int selected = g_legacy->*(option.selection);
            const bool valid = selected >= 0 && static_cast<size_t>(selected) < items.size();
            const Rml::String label = valid ? Escape(Utf8(items[selected].m_strIdentify)) : "";
            if (label != option.lastText)
            {
                option.value->SetInnerRML(label);
                option.lastText = label;
            }
            SetDisabled(option.prev, !valid || items.size() < 2);
            SetDisabled(option.next, !valid || items.size() < 2);
        }
        SetDisabled(g_complete, !g_legacy->RmlOptionsReady());
    }

    bool EnsureDocument()
    {
        if (g_document && g_legacy != Legacy())
            LunaRmlCreateCharacter::Close();
        if (g_document)
            return true;
        if (g_attempted || !LunaRmlDx9::IsReady())
            return false;
        auto* legacy = Legacy();
        auto* edit = LegacyEdit(legacy);
        if (!legacy || !legacy->IsVision() || !edit)
            return false;
        const int width = ::getScreenWidth();
        const int height = ::getScreenHeight();
        if (width <= 0 || height <= 0)
            return false;

        g_attempted = true;
        g_legacy = legacy;
        g_context = Rml::CreateContext("lunarose_create_character", Rml::Vector2i(width, height));
        if (g_context)
            g_document = g_context->LoadDocument("3DDATA/UI/RML/create_character.rml");
        if (g_document)
        {
            g_panel = g_document->GetElementById("panel");
            g_complete = g_document->GetElementById("complete_button");
            g_back = g_document->GetElementById("back_button");
            g_status = g_document->GetElementById("create_status");
            auto* name = g_document->GetElementById("character_name");
            if (name && name->GetTagName() == "input" &&
                name->GetAttribute<Rml::String>("type", "") == "text")
                g_name = static_cast<Rml::ElementFormControlInput*>(name);

            bool optionsFound = true;
            for (auto& option : g_options)
            {
                option.value = g_document->GetElementById(option.valueId);
                option.prev = g_document->GetElementById(option.prevId);
                option.next = g_document->GetElementById(option.nextId);
                if (!option.value || !option.prev || !option.next)
                    optionsFound = false;
            }
            if (g_panel && g_complete && g_back && g_status && g_name && optionsFound)
            {
                g_document->Show();
                g_attached = LunaRmlInput::Attach(g_context, g_document, true, &Submit);
                if (g_attached)
                {
                    g_panel->AddEventListener("click", &g_listener);
                    g_name->AddEventListener("change", &g_nameListener);
                    g_name->SetValue(Utf8(edit->get_text() ? edit->get_text() : ""));
                    edit->SetFocus(false);
                    g_blocked = true;
                    LunaRmlInput::SetBlocked(true);
                    Refresh();
                    return true;
                }
            }
        }

        LunaRmlCreateCharacter::Close();
        g_attempted = true;
        OutputDebugStringA("[LunaROSE RmlUi] Create Character unavailable; using legacy dialog.\n");
        return false;
    }

    void DispatchAction(unsigned int control)
    {
        if (control == CCreateAvata::IID_BTN_OK)
        {
            char name[21] = {};
            if (g_pendingName.empty())
            {
                Status("Enter a character name.");
                g_name->Focus();
                return;
            }
            if (!ToLegacy(g_pendingName, name, sizeof(name)))
            {
                Status("Enter a valid character name (max. 20 bytes).");
                g_name->Focus();
                return;
            }
            if (!g_legacy->RmlOptionsReady())
                return;

            Status("");
            // Existing validation, Lua choices and packet remain authoritative.
            g_legacy->RmlSubmit(name);
            if (!g_context)
                return;
            // The original invalid-name handler clears the old edit.
            if (auto* edit = LegacyEdit(g_legacy))
                g_name->SetValue(Utf8(edit->get_text() ? edit->get_text() : ""));
        }
        else
            g_legacy->RmlAction(control);
    }
}

void LunaRmlCreateCharacter::Tick(bool active)
{
    g_active = active;
    const unsigned int action = g_pendingAction;
    g_pendingAction = 0;
    if (action && CanUsePanel())
    {
        DispatchAction(action);
        // Back calls ChangeState(), which closes this context in Leave().
        if (!g_context)
            return;
    }
    if (!active && !g_context)
        return;
    if (!EnsureDocument())
        return;

    Refresh();
    Sync(active);
    if (CanUsePanel())
        MirrorName();
    LunaRmlInput::Tick(g_pCApp->GetHWND(), active);
}

void LunaRmlCreateCharacter::Sync(bool active)
{
    g_active = active;
    if (!g_attached)
        return;
    const bool blocked = !CanUsePanel();
    if (g_blocked != blocked)
    {
        g_blocked = blocked;
        LunaRmlInput::SetBlocked(blocked);
        if (!blocked && g_name)
            g_name->Focus();
    }
}

void LunaRmlCreateCharacter::Draw()
{
    g_drawn = false;
    if (!g_GameDATA.m_bNoUI && EnsureDocument() && g_legacy == Legacy() &&
        g_legacy->IsVision())
    {
        Refresh();
        g_drawn = LunaRmlDx9::RenderContext(g_context, ::getScreenWidth(), ::getScreenHeight());
    }
    Sync(g_active);
}

bool LunaRmlCreateCharacter::IsDrawing()
{
    return g_drawn && g_legacy && g_legacy == Legacy() && !g_GameDATA.m_bNoUI;
}

void LunaRmlCreateCharacter::Close()
{
    g_active = false;
    g_drawn = false;
    g_pendingAction = 0;
    g_pendingName.clear();

    if (g_attached)
    {
        if (g_panel)
            g_panel->RemoveEventListener("click", &g_listener);
        if (g_name)
            g_name->RemoveEventListener("change", &g_nameListener);
        LunaRmlInput::Detach();
        g_attached = false;
    }
    if (g_context)
        Rml::RemoveContext("lunarose_create_character");

    g_context = nullptr;
    g_document = nullptr;
    g_name = nullptr;
    g_panel = g_complete = g_back = g_status = nullptr;
    g_legacy = nullptr;
    g_attempted = false;
    g_blocked = true;
    for (auto& option : g_options)
    {
        option.value = option.prev = option.next = nullptr;
        option.lastText.clear();
    }
}
