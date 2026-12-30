// Include once, at the end of LunaRmlDx9.cpp in place of its old
// StartTest / DrawTest / StopTest definitions. The renderer class stays intact.
#include "LunaRmlFile.h"
#include "LunaRmlSystem.h"
#include "LunaRmlLogin.h"
#include "LunaRmlMsgBox.h"
#include "LunaRmlServerSelect.h"
#include "LunaRmlCharacterSelect.h"
#include "LunaRmlCreateCharacter.h"
#include "LunaRmlPlayerHud.h"
#include "LunaRmlMenu.h"
#include "LunaRmlMinimap.h"
#include "LunaRmlSkillbar.h"
#include "../ExternalUI/ExternalUILobby.h"

namespace
{
    IDirect3DDevice9* g_runtimeDevice = nullptr;
}

bool LunaRmlDx9::StartRuntime(IDirect3DDevice9* device)
{
    if (!device)
        return false;

    if (g_initialised && g_runtimeDevice != device)
        StopTest();

    if (!g_initialised)
    {
        g_renderer = std::make_unique<Dx9Renderer>(device);
        Rml::SetRenderInterface(g_renderer.get());
        Rml::SetFileInterface(LunaRmlFile::GetInterface());
        Rml::SetSystemInterface(LunaRmlSystem::GetInterface(
            g_pCApp ? g_pCApp->GetHWND() : nullptr));

        if (!Rml::Initialise())
        {
            Rml::SetRenderInterface(nullptr);
            Rml::SetFileInterface(nullptr);
            Rml::SetSystemInterface(nullptr);
            g_renderer.reset();
            OutputDebugStringA("[LunaROSE RmlUi] Initialise failed.\n");
            return false;
        }

        g_initialised = true;
        g_runtimeDevice = device;

        const bool regularLoaded = Rml::LoadFontFace(
            "3DDATA/UI/FONTS/DejaVuSans.ttf");
        const bool boldLoaded = Rml::LoadFontFace(
            "3DDATA/UI/FONTS/DejaVuSans-Bold.ttf");
        if (!regularLoaded || !boldLoaded)
        {
            OutputDebugStringA("[LunaROSE RmlUi] Font resources missing.\n");
            StopTest();
            return false;
        }
    }

    return true;
}

bool LunaRmlDx9::StartTest(IDirect3DDevice9* device, int width, int height)
{
    if (width <= 0 || height <= 0 || !StartRuntime(device))
        return false;

    if (g_context)
        return true;

    g_context = Rml::CreateContext(
        "lunarose_dx9_test", Rml::Vector2i(width, height));
    if (!g_context)
        return false;

    auto* document = g_context->LoadDocument("3DDATA/UI/RML/login.rml");
    if (!document)
    {
        CloseLogin();
        return false;
    }

    document->Show();
    if (!LunaRmlLogin::Attach(g_context, document))
    {
        CloseLogin();
        return false;
    }

    return true;
}

bool LunaRmlDx9::IsReady()
{
    return g_initialised && g_renderer != nullptr &&
        g_runtimeDevice == reinterpret_cast<IDirect3DDevice9*>(::getDevice());
}

bool LunaRmlDx9::RenderContext(Rml::Context* context, int width, int height)
{
    if (!IsReady() || !context || width <= 0 || height <= 0)
        return false;

    const auto oldSize = context->GetDimensions();
    if (oldSize.x != width || oldSize.y != height)
        context->SetDimensions(Rml::Vector2i(width, height));

    context->Update();
    if (!g_renderer->BeginFrame(width, height))
        return false;

    context->Render();
    g_renderer->EndFrame();
    return true;
}

void LunaRmlDx9::DrawTest(int width, int height)
{
    RenderContext(g_context, width, height);
}

void LunaRmlDx9::CloseLogin()
{
    LunaRmlLogin::Detach();

    if (g_context && g_initialised)
        Rml::RemoveContext("lunarose_dx9_test");

    g_context = nullptr;
}

void LunaRmlDx9::StopTest()
{
    LunaRmlSkillbar::Reset();
    LunaRmlMinimap::Reset();
    LunaRmlMenu::Reset();
    LunaRmlPlayerHud::Reset();
    LunaRmlCreateCharacter::Close();
    LunaRmlCharacterSelect::Close();
    LunaRmlServerSelect::Close();
    CloseLogin();
    LunaRmlMsgBox::Reset();

    if (g_initialised)
    {
        Rml::Shutdown();
        g_initialised = false;
    }

    Rml::SetRenderInterface(nullptr);
    Rml::SetFileInterface(nullptr);
    Rml::SetSystemInterface(nullptr);

    g_renderer.reset();
    g_runtimeDevice = nullptr;
}

void LunaRmlDx9::ResetScreen()
{
    // The engine's resetScreen is not IDirect3DDevice9::Reset.
    // It destroys the old device and creates an entirely new one.
    // Release RmlUi's textures and contexts before that happens.
    const bool restartRuntime = g_initialised;
    const bool restartLogin = g_context != nullptr;

    if (restartRuntime)
    {
        OutputDebugStringA("[LunaROSE RmlUi] Releasing runtime before DX9 device recreation.\n");
        StopTest();
    }

    ::resetScreen();

    // Do not initialise RmlUi during early application startup.
    if (!restartRuntime)
        return;

    auto* device = reinterpret_cast<IDirect3DDevice9*>(::getDevice());
    const bool started = restartLogin
        ? StartTest(device, ::getScreenWidth(), ::getScreenHeight())
        : StartRuntime(device);

    if (started)
    {
        OutputDebugStringA("[LunaROSE RmlUi] Runtime recreated on the current DX9 device.\n");
    }
    else
    {
        OutputDebugStringA("[LunaROSE RmlUi] Runtime recreation failed; using legacy UI.\n");
        // If a login document was open, restore the original login controls.
        if (restartLogin)
            g_EUILobby.CreateLoginDlg();
    }
}
