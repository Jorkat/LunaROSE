#pragma once

namespace Rml
{
    class Context;
    class ElementDocument;
}

namespace LunaRmlLogin
{
    bool Attach(Rml::Context* context, Rml::ElementDocument* document);
    void Detach();

    // Called before processing input and before rendering. Legacy modal dialogs
    // retain exclusive input until they close.
    void Sync(bool active);
    void Submit();
}
