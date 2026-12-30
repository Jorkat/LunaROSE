#pragma once

namespace LunaRmlServerSelect
{
    // Attach lazily because the server list dialog is created by the login reply
    // after CGameStateSelectSvr::Enter has already been called.
    void Tick(bool active);
    void Sync(bool active);
    void Draw();
    bool IsDrawing();

    // Called on leaving server selection and before the shared runtime shuts down.
    void Close();
}
