#pragma once
#include <windows.h>

namespace LunaRmlCharacterSelect
{
    void Tick(bool active, bool cameraReady);
    void Sync(bool active);
    void Draw(bool cameraReady);
    bool IsDrawing();
    bool ProcessShortcut(UINT message, WPARAM wParam, LPARAM lParam);
    void Close();
}
