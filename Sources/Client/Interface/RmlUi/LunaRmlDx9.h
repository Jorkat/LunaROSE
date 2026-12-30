#pragma once

struct IDirect3DDevice9;
namespace Rml { class Context; }

namespace LunaRmlDx9
{
    // Initialise the shared runtime without creating a login document.
    bool StartRuntime(IDirect3DDevice9* device);
    bool StartTest(IDirect3DDevice9* device, int width, int height);
    void DrawTest(int width, int height);

    // Release only the login document/input. Keep RmlUi available in game.
    void CloseLogin();

    bool IsReady();
    bool RenderContext(Rml::Context* context, int width, int height);

    // Wrap every engine resetScreen() that recreates the DX9 device.
    void ResetScreen();

    // Full shutdown, at application exit or before device destruction.
    void StopTest();
}
