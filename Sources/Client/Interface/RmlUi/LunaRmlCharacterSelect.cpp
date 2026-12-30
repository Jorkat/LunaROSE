#include "stdafx.h"
#include "LunaRmlCharacterSelect.h"
#include "LunaRmlDx9.h"
#include "LunaRmlInput.h"
#include <RmlUi/Core.h>
#include <RmlUi/Core/EventListener.h>
#include <RmlUi/Core/Elements/ElementFormControlInput.h>
#include <string>
#include <vector>

#include "../TypeResource.h"
#include "../ExternalUI/CSelectAvata.h"
#include "../ExternalUI/ExternalUILobby.h"
#include "../../GameData/CGameDataCreateAvatar.h"
#include "../../CJustModelAVT.h"
#include "../../Game.h"
#include "TControlMgr.h"

namespace
{
    Rml::Context* g_context = nullptr;
    Rml::ElementDocument* g_document = nullptr;
    Rml::Element* g_panel = nullptr;
    Rml::Element* g_list = nullptr;
    Rml::Element* g_start = nullptr;
    Rml::Element* g_create = nullptr;
    Rml::Element* g_delete = nullptr;
    Rml::Element* g_exit = nullptr;
    CSelectAvata* g_legacy = nullptr;
    Rml::String g_markup;
    std::vector<std::string> g_rowNames;
    std::vector<int> g_rowIndices;
    bool g_attempted = false;
    bool g_attached = false;
    bool g_drawn = false;
    bool g_active = false;
    bool g_cameraReady = false;
    unsigned int g_pendingAction = 0;
    std::string g_pendingName;
    int g_pendingIndex = -1;
    std::string g_lastClick;
    DWORD g_lastClickTime = 0;
    POINT g_lastClickPoint = {};

    CSelectAvata* Legacy()
    {
        return static_cast<CSelectAvata*>(g_EUILobby.GetEUI(EUI_SELECT_AVATA));
    }

    bool CanUsePanel()
    {
        return g_drawn && g_active && g_cameraReady && g_legacy &&
            g_legacy == Legacy() && g_legacy->IsVision() &&
            !g_legacy->RmlWaiting() && !g_EUILobby.IsModalMessageBoxVisible() &&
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

    // Character names, job names and zone names are data, never executable RML.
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

    // Exit/Create transition state synchronously. Do not destroy a context
    // while its click listener or the shared input bridge is executing.
    void QueueAction(unsigned int control)
    {
        if (!CanUsePanel() || g_pendingAction)
            return;
        g_pendingName.clear();
        g_pendingIndex = -1;
        if (control == CSelectAvata::IID_BTN_OK || control == CSelectAvata::IID_BTN_DELETE)
        {
            auto* avatar = CGameDataCreateAvatar::GetInstance().GetSelectedAvatar();
            if (!avatar)
                return;
            g_pendingName = avatar->GetName();
            g_pendingIndex = avatar->GetIndex();
        }
        g_pendingAction = control;
        g_lastClick.clear();
    }

    void Submit()
    {
        QueueAction(CSelectAvata::IID_BTN_OK);
    }

    class CharacterListener final : public Rml::EventListener
    {
    public:
        void ProcessEvent(Rml::Event& event) override
        {
            if (!CanUsePanel() || g_pendingAction)
                return;
            for (auto* element = event.GetTargetElement(); element && element != g_panel;
                element = element->GetParentNode())
            {
                const auto action = element->GetAttribute<Rml::String>("data-action", "");
                if (action == "slot")
                {
                    const int slot = element->GetAttribute<int>("data-slot", -1);
                    auto& model = CGameDataCreateAvatar::GetInstance();
                    std::vector<CJustModelAVT*> avatars;
                    model.GetAvatarList(avatars);
                    if (slot < 0 || slot >= static_cast<int>(g_rowNames.size()) ||
                        slot >= static_cast<int>(avatars.size()) || !avatars[slot] ||
                        avatars[slot]->GetName() != g_rowNames[slot] ||
                        avatars[slot]->GetIndex() != g_rowIndices[slot])
                        return;

                    const std::string name = avatars[slot]->GetName();
                    model.SelectAvatar(slot);
                    POINT point = {};
                    GetCursorPos(&point);
                    const DWORD now = GetTickCount();
                    const bool doubleClick = name == g_lastClick &&
                        now - g_lastClickTime <= GetDoubleClickTime() &&
                        point.x - g_lastClickPoint.x <= 6 &&
                        g_lastClickPoint.x - point.x <= 6 &&
                        point.y - g_lastClickPoint.y <= 6 &&
                        g_lastClickPoint.y - point.y <= 6;
                    g_lastClick = name;
                    g_lastClickTime = now;
                    g_lastClickPoint = point;
                    if (doubleClick)
                        Submit();
                    return;
                }
                if (action == "start") { Submit(); return; }
                if (action == "create") { QueueAction(CSelectAvata::IID_BTN_CREATE); return; }
                if (action == "delete") { QueueAction(CSelectAvata::IID_BTN_DELETE); return; }
                if (action == "exit") { QueueAction(CSelectAvata::IID_BTN_CANCEL); return; }
            }
        }
    };
    CharacterListener g_listener;

    void Refresh()
    {
        if (!g_document || !g_legacy || g_legacy != Legacy())
            return;

        auto& model = CGameDataCreateAvatar::GetInstance();
        std::vector<CJustModelAVT*> avatars;
        model.GetAvatarList(avatars);
        auto* selected = model.GetSelectedAvatar();
        // Keep the 3D selection as the authoritative selected character.
        Rml::String markup;
        g_rowNames.clear();
        g_rowIndices.clear();
        for (size_t i = 0; i < avatars.size() && i < 5; ++i)
        {
            auto* avatar = avatars[i];
            if (!avatar)
                continue;
            const size_t slot = g_rowNames.size();
            g_rowNames.push_back(avatar->GetName());
            g_rowIndices.push_back(avatar->GetIndex());
            const char* job = CStringManager::GetSingleton().GetJobName(avatar->GetJob());
            const Rml::String details = "Level " + std::to_string(avatar->GetLevel()) +
                " " + Utf8(job ? job : "");
            Rml::String zone;
            const DWORD remaining = avatar->GetDeleteRemainSEC();
            if (remaining)
            {
                zone = "Delete in " + std::to_string(remaining / 3600) + "h " +
                    std::to_string((remaining % 3600) / 60) + "m " +
                    std::to_string(remaining % 60) + "s";
            }
            else if (avatar->GetZoneNO() > 0)
            {
                auto* data = CStringManager::GetSingleton().GetZoneStringData(avatar->GetZoneNO());
                if (data)
                    zone = Utf8(data->strName);
            }

            markup += "<div class=\"character-row\" data-action=\"slot\" data-slot=\"" +
                std::to_string(slot) + "\"><div class=\"slot-number\">" + std::to_string(slot + 1) +
                "</div><div class=\"slot-name\">" + Escape(Utf8(avatar->GetName())) +
                "</div><div class=\"slot-details\">" + Escape(details) +
                "</div><div class=\"slot-zone" + Rml::String(remaining ? " deleting" : "") +
                "\">" + Escape(zone) + "</div></div>";
        }
        if (markup.empty())
            markup = "<div class=\"empty-list\">No characters yet.</div>";
        if (markup != g_markup)
        {
            g_list->SetInnerRML(markup);
            g_markup = markup;
        }

        for (int i = 0; i < g_list->GetNumChildren(); ++i)
        {
            auto* row = g_list->GetChild(i);
            const int slot = row->GetAttribute<int>("data-slot", -1);
            row->SetClass("selected", selected && slot >= 0 &&
                slot < static_cast<int>(g_rowNames.size()) &&
                selected->GetName() == g_rowNames[slot] &&
                selected->GetIndex() == g_rowIndices[slot]);
        }
        const bool waiting = g_legacy->RmlWaiting();
        SetDisabled(g_start, waiting || !selected);
        SetDisabled(g_delete, waiting || !selected);
        SetDisabled(g_create, waiting);
        SetDisabled(g_exit, waiting);

        auto* deleteInput = static_cast<Rml::ElementFormControlInput*>(g_delete);
        const Rml::String label = selected && selected->GetDeleteRemainSEC() ? "Restore" : "Delete";
        if (deleteInput->GetValue() != label)
            deleteInput->SetValue(label);
    }

    bool EnsureDocument()
    {
        if (g_document && g_legacy != Legacy())
            LunaRmlCharacterSelect::Close();
        if (g_document)
            return true;
        if (g_attempted || !LunaRmlDx9::IsReady())
            return false;
        auto* legacy = Legacy();
        if (!legacy || !legacy->IsVision())
            return false;
        const int width = ::getScreenWidth();
        const int height = ::getScreenHeight();
        if (width <= 0 || height <= 0)
            return false;

        g_attempted = true;
        g_legacy = legacy;
        g_context = Rml::CreateContext("lunarose_character_select", Rml::Vector2i(width, height));
        if (g_context)
            g_document = g_context->LoadDocument("3DDATA/UI/RML/char_select.rml");
        if (g_document)
        {
            g_panel = g_document->GetElementById("panel");
            g_list = g_document->GetElementById("character_list");
            g_start = g_document->GetElementById("start_button");
            g_create = g_document->GetElementById("create_button");
            g_delete = g_document->GetElementById("delete_button");
            g_exit = g_document->GetElementById("exit_button");
            if (g_panel && g_list && g_start && g_create && g_delete && g_exit &&
                g_delete->GetTagName() == "input")
            {
                g_document->Show();
                g_attached = LunaRmlInput::Attach(g_context, g_document, true, &Submit);
                if (g_attached)
                {
                    g_panel->AddEventListener("click", &g_listener);
                    return true;
                }
            }
        }

        LunaRmlCharacterSelect::Close();
        g_attempted = true;
        OutputDebugStringA("[LunaROSE RmlUi] Character select unavailable; using legacy dialog.\n");
        return false;
    }
}

void LunaRmlCharacterSelect::Tick(bool active, bool cameraReady)
{
    g_active = active;
    g_cameraReady = cameraReady;
    if (!cameraReady)
        g_drawn = false;

    const unsigned int action = g_pendingAction;
    g_pendingAction = 0;
    if (action && CanUsePanel())
    {
        auto* selected = CGameDataCreateAvatar::GetInstance().GetSelectedAvatar();
        if ((action != CSelectAvata::IID_BTN_OK && action != CSelectAvata::IID_BTN_DELETE) ||
            (selected && selected->GetIndex() == g_pendingIndex &&
            selected->GetName() == g_pendingName))
        {
            g_legacy->RmlAction(action);
            // Create/Exit may have called Close() via the state Leave().
            if (!g_context)
                return;
        }
    }

    if ((!active || !cameraReady) && !g_context)
        return;
    if (!EnsureDocument())
        return;
    Refresh();
    Sync(active);
    LunaRmlInput::Tick(g_pCApp->GetHWND(), active && cameraReady);
}

void LunaRmlCharacterSelect::Sync(bool active)
{
    g_active = active;
    if (g_attached)
        LunaRmlInput::SetBlocked(!CanUsePanel());
}

void LunaRmlCharacterSelect::Draw(bool cameraReady)
{
    g_drawn = false;
    g_cameraReady = cameraReady;
    if (cameraReady && !g_GameDATA.m_bNoUI && EnsureDocument() &&
        g_legacy == Legacy() && g_legacy->IsVision())
    {
        Refresh();
        g_drawn = LunaRmlDx9::RenderContext(g_context, ::getScreenWidth(), ::getScreenHeight());
    }
    Sync(g_active);
}

bool LunaRmlCharacterSelect::IsDrawing()
{
    return g_drawn && g_legacy && g_legacy == Legacy() && !g_GameDATA.m_bNoUI;
}

bool LunaRmlCharacterSelect::ProcessShortcut(UINT message, WPARAM wParam, LPARAM lParam)
{
    if (!CanUsePanel() || (message != WM_KEYDOWN && message != WM_KEYUP))
        return false;
    int slot = -1;
    if (wParam >= '1' && wParam <= '5')
        slot = static_cast<int>(wParam - '1');
    else if (wParam >= VK_NUMPAD1 && wParam <= VK_NUMPAD5)
        slot = static_cast<int>(wParam - VK_NUMPAD1);
    if (slot < 0)
        return false;
    if (message == WM_KEYDOWN && !(lParam & (1L << 30)) && !g_pendingAction)
    {
        g_lastClick.clear();
        CGameDataCreateAvatar::GetInstance().SelectAvatar(slot);
    }
    return true;
}

void LunaRmlCharacterSelect::Close()
{
    g_drawn = false;
    g_active = false;
    g_cameraReady = false;
    g_pendingAction = 0;
    g_pendingIndex = -1;
    g_pendingName.clear();
    g_lastClick.clear();
    g_lastClickTime = 0;
    if (g_attached)
    {
        if (g_panel)
            g_panel->RemoveEventListener("click", &g_listener);
        LunaRmlInput::Detach();
        g_attached = false;
    }
    if (g_context)
        Rml::RemoveContext("lunarose_character_select");
    g_context = nullptr;
    g_document = nullptr;
    g_panel = g_list = g_start = g_create = g_delete = g_exit = nullptr;
    g_legacy = nullptr;
    g_markup.clear();
    g_rowNames.clear();
    g_rowIndices.clear();
    g_attempted = false;
}
