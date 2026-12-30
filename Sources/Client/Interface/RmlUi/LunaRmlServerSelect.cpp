#include "stdafx.h"
#include "LunaRmlServerSelect.h"
#include "LunaRmlDx9.h"
#include "LunaRmlInput.h"
#include <RmlUi/Core.h>
#include <RmlUi/Core/EventListener.h>
#include <cstdlib>
#include <string>
#include <utility>

#include "../TypeResource.h"
#include "../ExternalUI/CSelectServer.h"
#include "../ExternalUI/ExternalUILobby.h"
#include "../../GameData/ServerList.h"
#include "../../Game.h"
#include "TControlMgr.h"

namespace
{
    Rml::Context* g_serverContext = nullptr;
    Rml::ElementDocument* g_serverDocument = nullptr;
    Rml::Element* g_panel = nullptr;
    Rml::Element* g_worlds = nullptr;
    Rml::Element* g_channels = nullptr;
    Rml::Element* g_join = nullptr;
    Rml::Element* g_status = nullptr;
    Rml::String g_worldMarkup;
    Rml::String g_channelMarkup;
    Rml::String g_statusMarkup;
    bool g_attempted = false;
    bool g_attached = false;
    bool g_drawn = false;
    bool g_active = false;
    CSelectServer* g_legacy = nullptr;

    CSelectServer* Legacy()
    {
        return static_cast<CSelectServer*>(g_EUILobby.GetEUI(EUI_SELECT_SERVER));
    }

    bool CanUsePanel()
    {
        return g_drawn && g_active && g_legacy && g_legacy == Legacy() &&
            g_legacy->IsVision() && !g_legacy->RmlWaiting() &&
            !g_EUILobby.IsModalMessageBoxVisible() && !g_GameDATA.m_bNoUI;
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

    // Server and channel names are data, never executable RML.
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

    unsigned int WorldID(Rml::Element* element)
    {
        const auto id = element->GetAttribute<Rml::String>("data-world", "");
        if (id.empty())
            return 0;
        char* end = nullptr;
        const unsigned long number = std::strtoul(id.c_str(), &end, 10);
        return (end && !*end) ? static_cast<unsigned int>(number) : 0;
    }

    void Submit()
    {
        if (CanUsePanel())
            g_legacy->RmlJoin();
    }

    class SelectListener final : public Rml::EventListener
    {
    public:
        void ProcessEvent(Rml::Event& event) override
        {
            if (!CanUsePanel())
                return;
            for (auto* element = event.GetTargetElement(); element;
                element = element->GetParentNode())
            {
                if (element == g_panel)
                    break;
                const auto action = element->GetAttribute<Rml::String>("data-action", "");
                if (action == "world")
                {
                    if (event.GetType() == "click")
                        g_legacy->RmlSelectWorld(WorldID(element));
                    return;
                }
                if (action == "channel")
                {
                    const unsigned int world = WorldID(element);
                    const int channel = element->GetAttribute<int>("data-channel", 0);
                    if (world == g_legacy->RmlWorldID() &&
                        g_legacy->RmlSelectChannel(channel) &&
                        event.GetType() == "dblclick")
                        Submit();
                    return;
                }
                if (action == "join")
                {
                    if (event.GetType() == "click")
                        Submit();
                    return;
                }
                if (action == "close")
                {
                    if (event.GetType() == "click")
                        g_pCApp->SetExitGame();
                    return;
                }
            }
        }
    };
    SelectListener g_listener;

    void SetMarkup(Rml::Element* element, Rml::String& cache, Rml::String markup)
    {
        if (cache != markup)
        {
            element->SetInnerRML(markup);
            cache = std::move(markup);
        }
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

    void Refresh()
    {
        if (!g_legacy || g_legacy != Legacy() || !g_serverDocument)
            return;
        auto& model = CServerList::GetInstance();
        const auto& worlds = model.GetWorldServerList();

        Rml::String worldMarkup;
        bool worldExists = false;
        for (const auto& pair : worlds)
        {
            const auto& world = pair.second;
            if (world.m_world_id == g_legacy->RmlWorldID())
                worldExists = true;
            worldMarkup += "<input type=\"button\" class=\"select-row world-row\" data-action=\"world\" data-world=\"" +
                std::to_string(world.m_world_id) + "\" value=\"" +
                Escape(Utf8(world.m_world_name)) + "\" />";
        }

        // Initial selection comes from the original CSelectServer::Show().
        // Handle any late server list update without choosing an invalid world.
        if (!worldExists && !worlds.empty() && !g_legacy->RmlWaiting() &&
            !g_EUILobby.IsModalMessageBoxVisible())
            g_legacy->RmlSelectWorld(worlds.begin()->second.m_world_id);

        if (worldMarkup.empty())
            worldMarkup = "<div class=\"empty-list\">No servers available.</div>";
        SetMarkup(g_worlds, g_worldMarkup, std::move(worldMarkup));

        const unsigned int selectedWorld = g_legacy->RmlWorldID();
        const auto& channels = model.GetChannelServerList(selectedWorld);
        Rml::String channelMarkup;
        bool channelExists = false;
        for (const auto& channel : channels)
        {
            if (channel.m_channel_id == g_legacy->RmlChannelNo())
                channelExists = true;

            const char* status = STR_SERVERSTATE_SMOOTH;
            const char* state = "available";
            if (channel.m_user_percent > 99)
            {
                status = STR_SERVERSTATE_EXCESS;
                state = "full";
            }
            else if (channel.m_user_percent > 60)
            {
                status = STR_SERVERSTATE_CONFUSION;
                state = "busy";
            }
            else if (channel.m_user_percent > 20)
                status = STR_SERVERSTATE_NORMAL;

            // Keep the original localized server load labels.
            const auto label = Utf8(channel.m_channel_name) +
                " " + Utf8(std::string(status ? status : ""));
            channelMarkup += "<input type=\"button\" class=\"select-row channel-row " +
                Rml::String(state) + "\" data-action=\"channel\" data-world=\"" +
                std::to_string(selectedWorld) + "\" data-channel=\"" +
                std::to_string(channel.m_channel_id) + "\" value=\"" +
                Escape(label) + "\" />";
        }

        if (!channelExists && !channels.empty() && !g_legacy->RmlWaiting() &&
            !g_EUILobby.IsModalMessageBoxVisible())
            channelExists = g_legacy->RmlSelectChannel(channels.front().m_channel_id);

        if (channelMarkup.empty())
            channelMarkup = "<div class=\"empty-list\">No channels available.</div>";
        SetMarkup(g_channels, g_channelMarkup, std::move(channelMarkup));

        // Change selection classes without replacing DOM rows on each click.
        for (int i = 0; i < g_worlds->GetNumChildren(); ++i)
        {
            auto* row = g_worlds->GetChild(i);
            row->SetClass("selected", WorldID(row) != 0 && WorldID(row) == selectedWorld);
            if (row->GetTagName() == "input")
                SetDisabled(row, g_legacy->RmlWaiting());
        }
        for (int i = 0; i < g_channels->GetNumChildren(); ++i)
        {
            auto* row = g_channels->GetChild(i);
            const int channel = row->GetAttribute<int>("data-channel", 0);
            row->SetClass("selected", channel != 0 && channel == g_legacy->RmlChannelNo());
            if (row->GetTagName() == "input")
                SetDisabled(row, g_legacy->RmlWaiting());
        }

        const bool canJoin = selectedWorld != 0 && channelExists && !g_legacy->RmlWaiting();
        SetDisabled(g_join, !canJoin);
        SetMarkup(g_status, g_statusMarkup,
            g_legacy->RmlWaiting() ? "Connecting..." :
            (channels.empty() && selectedWorld ? "Select the world again to refresh." : ""));
    }

    bool EnsureDocument()
    {
        if (g_serverDocument && g_legacy != Legacy())
            LunaRmlServerSelect::Close();
        if (g_serverDocument)
            return true;
        if (g_attempted || !LunaRmlDx9::IsReady() ||
            !CServerList::GetInstance().IsShowChannel())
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
        g_serverContext = Rml::CreateContext("lunarose_server_select",
            Rml::Vector2i(width, height));
        if (g_serverContext)
            g_serverDocument = g_serverContext->LoadDocument(
                "3DDATA/UI/RML/select_server.rml");

        if (g_serverDocument)
        {
            g_panel = g_serverDocument->GetElementById("panel");
            g_worlds = g_serverDocument->GetElementById("world_list");
            g_channels = g_serverDocument->GetElementById("channel_list");
            g_join = g_serverDocument->GetElementById("join_button");
            g_status = g_serverDocument->GetElementById("server_status");
            auto* close = g_serverDocument->GetElementById("close_button");
            if (g_panel && g_worlds && g_channels && g_join && g_status && close)
            {
                g_serverDocument->Show();
                g_attached = LunaRmlInput::Attach(g_serverContext, g_serverDocument,
                    true, &Submit);
                if (g_attached)
                {
                    g_panel->AddEventListener("click", &g_listener);
                    g_panel->AddEventListener("dblclick", &g_listener);
                    return true;
                }
            }
        }

        LunaRmlServerSelect::Close();
        g_attempted = true;
        OutputDebugStringA("[LunaROSE RmlUi] Select server document unavailable; using legacy dialog.\n");
        return false;
    }
}

void LunaRmlServerSelect::Tick(bool active)
{
    g_active = active;
    if (!active && !g_serverContext)
        return;

    if (!EnsureDocument())
        return;

    Refresh();
    Sync(active);
    LunaRmlInput::Tick(g_pCApp->GetHWND(), active);
}

void LunaRmlServerSelect::Sync(bool active)
{
    g_active = active;
    if (g_attached)
        LunaRmlInput::SetBlocked(!CanUsePanel());
}

void LunaRmlServerSelect::Draw()
{
    g_drawn = false;
    if (!g_GameDATA.m_bNoUI && EnsureDocument() && g_legacy == Legacy() &&
        g_legacy->IsVision())
    {
        Refresh();
        g_drawn = LunaRmlDx9::RenderContext(g_serverContext,
            ::getScreenWidth(), ::getScreenHeight());
    }
    Sync(g_active);
}

bool LunaRmlServerSelect::IsDrawing()
{
    return g_drawn && g_legacy && g_legacy == Legacy() &&
        !g_GameDATA.m_bNoUI;
}

void LunaRmlServerSelect::Close()
{
    g_drawn = false;
    g_active = false;

    if (g_attached)
    {
        // Remove callbacks before cancelling mouse capture/pressed buttons.
        if (g_panel)
        {
            g_panel->RemoveEventListener("click", &g_listener);
            g_panel->RemoveEventListener("dblclick", &g_listener);
        }
        LunaRmlInput::Detach();
        g_attached = false;
    }

    if (g_serverContext)
        Rml::RemoveContext("lunarose_server_select");

    g_serverContext = nullptr;
    g_serverDocument = nullptr;
    g_panel = g_worlds = g_channels = g_join = g_status = nullptr;
    g_legacy = nullptr;
    g_worldMarkup.clear();
    g_channelMarkup.clear();
    g_statusMarkup.clear();
    g_attempted = false;
}
