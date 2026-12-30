#include "stdafx.h"
#include "LunaRmlLogin.h"
#include "LunaRmlInput.h"

#include <RmlUi/Core.h>
#include <RmlUi/Core/Elements/ElementFormControlInput.h>
#include <RmlUi/Core/EventListener.h>
#include <cstring>

#include "../ExternalUI/CLogin.h"
#include "../ExternalUI/ExternalUILobby.h"
#include "../../CClientStorage.h"
#include "../../Game.h"
#include "../../System/CGame.h"
#include "TEditBox.h"
#include "TControlMgr.h"

namespace
{
    Rml::ElementFormControlInput* g_account = nullptr;
    Rml::ElementFormControlInput* g_password = nullptr;
    Rml::ElementFormControlInput* g_remember = nullptr;
    Rml::Element* g_loginButton = nullptr;
    Rml::Element* g_exitButton = nullptr;
    Rml::Element* g_status = nullptr;
    bool g_active = false;
    bool g_blocked = false;
    bool g_submitting = false;

    CLogin* LegacyLogin()
    {
        return static_cast<CLogin*>(g_EUILobby.GetEUI(EUI_LOGIN));
    }

    CTEditBox* LegacyEdit(CLogin* login, unsigned int id)
    {
        if (!login)
            return nullptr;

        CWinCtrl* control = login->Find(id);
        if (!control || control->GetControlType() != CTRL_EDITBOX)
            return nullptr;
        return static_cast<CTEditBox*>(control);
    }

    Rml::ElementFormControlInput* FindInput(Rml::ElementDocument* document,
        const char* id, const char* type)
    {
        auto* element = document->GetElementById(id);
        if (!element || element->GetTagName() != "input" ||
            element->GetAttribute<Rml::String>("type", "") != type)
            return nullptr;

        // The game is built with /GR- (RTTI disabled). All these tags are the
        // standard RmlUi input elements registered by RmlUi itself.
        return static_cast<Rml::ElementFormControlInput*>(element);
    }

    void Status(const char* message)
    {
        if (g_status)
            g_status->SetInnerRML(message);
    }

    Rml::String EscapeRml(const Rml::String& value)
    {
        Rml::String result;
        for (char c : value)
        {
            switch (c)
            {
                case '&': result += "&amp;"; break;
                case '<': result += "&lt;"; break;
                case '>': result += "&gt;"; break;
                default: result += c; break;
            }
        }
        return result;
    }

    UINT LegacyCodePage()
    {
        UINT cp = CTControlMgr::GetInstance()->GetCodePage();
        return cp ? cp : GetACP();
    }

    // RmlUi uses UTF-8. Preserve the byte encoding expected by the legacy
    // edit boxes and existing password hashing. Never silently replace
    // unsupported characters or truncate a credential.
    bool ToLegacy(const Rml::String& utf8, char* output, int capacity)
    {
        if (utf8.empty() || utf8.size() > 128 ||
            utf8.find('\0') != Rml::String::npos || !output || capacity <= 1)
            return false;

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

    Rml::String FromLegacy(const char* value)
    {
        if (!value || !*value || std::strlen(value) > MAX_ID_LENGTH)
            return {};
        wchar_t wide[128] = {};
        const int chars = MultiByteToWideChar(LegacyCodePage(), 0, value,
            static_cast<int>(std::strlen(value)), wide, 128);
        if (chars <= 0)
            return {};
        char utf8[512] = {};
        const int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
            wide, chars, utf8, sizeof(utf8) - 1, nullptr, nullptr);
        return bytes > 0 ? Rml::String(utf8, bytes) : Rml::String();
    }

    struct Credentials
    {
        char account[32] = {};
        char password[32] = {};
        ~Credentials() { SecureZeroMemory(password, sizeof(password)); }
    };

    // Preserve the existing remembered-account preference. Never save a
    // password. The original login reply saves the name after success.
    void RememberChanged()
    {
        if (!g_remember)
            return;
        const bool remember = g_remember->HasAttribute("checked");
        g_ClientStorage.SetSaveLastConnectID(remember);
        if (!remember)
        {
            g_ClientStorage.SaveLastConnectID(nullptr);
            g_ClientStorage.SaveOptionLastConnectID();
        }
    }

    void FocusField()
    {
        if (g_account && g_password)
        {
            if (g_account->GetValue().empty())
                g_account->Focus();
            else
                g_password->Focus();
        }
    }

    class LoginListener final : public Rml::EventListener
    {
    public:
        void ProcessEvent(Rml::Event&) override { LunaRmlLogin::Submit(); }
    };
    LoginListener g_loginListener;

    class ExitListener final : public Rml::EventListener
    {
    public:
        void ProcessEvent(Rml::Event&) override
        {
            if (!g_active || g_blocked || g_EUILobby.IsModalMessageBoxVisible())
                return;
            g_EUILobby.m_bLoginSuccess = false;
            g_pCApp->SetExitGame();
        }
    };
    ExitListener g_exitListener;

    class RememberListener final : public Rml::EventListener
    {
    public:
        void ProcessEvent(Rml::Event&) override
        {
            if (g_active && !g_blocked)
                RememberChanged();
        }
    };
    RememberListener g_rememberListener;
}

bool LunaRmlLogin::Attach(Rml::Context* context, Rml::ElementDocument* document)
{
    Detach();
    if (!context || !document)
        return false;

    // Keep the original route-specific/NHN login unchanged.
    if (g_GameDATA.m_is_NHN_JAPAN || CGame::GetInstance().IsActiveRouteComboBox())
        return false;

    CLogin* login = LegacyLogin();
    if (!LegacyEdit(login, CLogin::IID_EDIT_ID) ||
        !LegacyEdit(login, CLogin::IID_EDIT_PWD))
        return false;

    auto* account = FindInput(document, "account", "text");
    auto* password = FindInput(document, "password", "password");
    auto* remember = FindInput(document, "remember_account", "checkbox");
    auto* loginButton = document->GetElementById("login_button");
    auto* exitButton = document->GetElementById("exit_button");
    auto* status = document->GetElementById("login_status");

    if (!account || !password || !remember || !loginButton || !exitButton || !status)
        return false;

    if (!LunaRmlInput::Attach(context, document, true, &LunaRmlLogin::Submit))
        return false;

    g_account = account;
    g_password = password;
    g_remember = remember;
    g_loginButton = loginButton;
    g_exitButton = exitButton;
    g_status = status;
    g_blocked = false;
    g_submitting = false;

    if (g_ClientStorage.IsSaveLastConnectID())
    {
        g_remember->SetAttribute("checked", true);
        g_account->SetValue(FromLegacy(g_ClientStorage.GetLastConnectedID()));
    }
    else
        g_remember->RemoveAttribute("checked");

    // Version is a local display value, not executable RML.
    if (auto* version = document->GetElementById("client_version"))
        version->SetInnerRML("Version " + EscapeRml(CGame::GetInstance().GetClientFileVersion()));

    g_loginButton->AddEventListener("click", &g_loginListener);
    g_exitButton->AddEventListener("click", &g_exitListener);
    g_remember->AddEventListener("change", &g_rememberListener);

    g_active = true;
    FocusField();
    return true;
}

void LunaRmlLogin::Detach()
{
    // Do not dispatch login/exit while cancelling pressed mouse buttons.
    g_active = false;
    if (g_loginButton)
        g_loginButton->RemoveEventListener("click", &g_loginListener);
    if (g_exitButton)
        g_exitButton->RemoveEventListener("click", &g_exitListener);
    if (g_remember)
        g_remember->RemoveEventListener("change", &g_rememberListener);
    if (g_password)
        g_password->SetValue("");

    LunaRmlInput::Detach();
    g_account = g_password = g_remember = nullptr;
    g_loginButton = g_exitButton = g_status = nullptr;
    g_blocked = g_submitting = false;
}

void LunaRmlLogin::Sync(bool active)
{
    if (!g_active)
        return;

    const bool blocked = !active || g_EUILobby.IsModalMessageBoxVisible();
    if (blocked == g_blocked)
        return;

    g_blocked = blocked;
    LunaRmlInput::SetBlocked(blocked);
    if (!blocked)
        FocusField();
}

void LunaRmlLogin::Submit()
{
    if (!g_active || g_blocked || g_submitting ||
        g_EUILobby.IsModalMessageBoxVisible())
        return;

    Credentials credentials;

    const Rml::String account = g_account->GetValue();
    if (account.empty())
    {
        Status("Enter your account name.");
        g_account->Focus();
        return;
    }
    if (!ToLegacy(account, credentials.account, sizeof(credentials.account)) ||
        std::strlen(credentials.account) > MAX_ID_LENGTH ||
        std::strchr(credentials.account, '\''))
    {
        Status("Invalid account name.");
        g_account->Focus();
        return;
    }

    Rml::String password = g_password->GetValue();
    const bool validPassword = ToLegacy(password, credentials.password,
        sizeof(credentials.password));
    if (!password.empty())
        SecureZeroMemory(&password[0], password.size());

    const size_t passwordLength = std::strlen(credentials.password);
    if (!validPassword || passwordLength < 4 || passwordLength > MAX_PASSWORD_LENGTH)
    {
        Status("Enter a valid password (4-17 characters).");
        g_password->Focus();
        return;
    }

    CLogin* login = LegacyLogin();
    auto* oldAccount = LegacyEdit(login, CLogin::IID_EDIT_ID);
    auto* oldPassword = LegacyEdit(login, CLogin::IID_EDIT_PWD);
    if (!oldAccount || !oldPassword)
    {
        Status("Login is unavailable. Restart the client.");
        return;
    }

    RememberChanged();
    Status("");
    g_submitting = true;

    // Use the unchanged CLogin validation, stored account, connection setup,
    // message boxes and asynchronous login response. Keep its temporary
    // controls hidden; never call Send_cli_LOGIN_REQ directly here.
    oldAccount->SetText(credentials.account);
    oldPassword->SetText(credentials.password);
    g_password->SetValue("");

    const bool started = login->ConnectLoginServer();
    oldPassword->clear_text();
    g_submitting = false;

    if (!started && !g_EUILobby.IsModalMessageBoxVisible())
    {
        Status("Unable to start login. Check your account and password.");
        g_password->Focus();
    }
}
