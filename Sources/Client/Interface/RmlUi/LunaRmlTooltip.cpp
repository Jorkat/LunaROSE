#include "stdafx.h"
#include "LunaRmlTooltip.h"
#include "LunaRmlDx9.h"

#include <RmlUi/Core.h>
#include <string>
#include "../../Game.h"

namespace
{
    constexpr const char* kContext = "lunarose_tooltip";

    struct View
    {
        Rml::Element* panel = nullptr;
        Rml::Element* title = nullptr;
        Rml::Element* divider = nullptr;
    };

    bool Bind(Rml::ElementDocument* document, View& view)
    {
        if (!document)
            return false;
        view.panel = document->GetElementById("panel");
        view.title = document->GetElementById("title_background");
        view.divider = document->GetElementById("title_divider");
        return view.panel && view.title && view.divider;
    }

    Rml::Context* Ensure(int width, int height, View& view)
    {
        // Do not store context/document pointers across device recreation.
        // Rml::Shutdown destroys the context owned by the shared runtime.
        auto* context = Rml::GetContext(kContext);
        if (!context)
        {
            context = Rml::CreateContext(kContext, Rml::Vector2i(width, height));
            if (!context)
                return nullptr;
            auto* document = context->LoadDocument("3DDATA/UI/RML/tooltip.rml");
            if (!Bind(document, view))
            {
                OutputDebugStringA("[LunaROSE RmlUi] Tooltip document unavailable; using legacy tooltip.\n");
                return nullptr;
            }
            document->Show();
            return context;
        }

        return Bind(context->GetDocument(0), view) ? context : nullptr;
    }

    void Px(Rml::Element* element, const char* key, int value)
    {
        element->SetProperty(key, std::to_string(value) + "px");
    }

    void Place(Rml::Element* element, int x, int y, int width, int height,
        int border = 0)
    {
        const bool visible = width > border * 2 && height > border * 2;
        element->SetProperty("display", visible ? "block" : "none");
        if (!visible)
            return;
        Px(element, "left", x);
        Px(element, "top", y);
        Px(element, "width", width - border * 2);
        Px(element, "height", height - border * 2);
    }
}

bool LunaRmlTooltip::Draw(const Layout& layout, int screenWidth, int screenHeight)
{
    if (!LunaRmlDx9::IsReady() || screenWidth <= 0 || screenHeight <= 0 ||
        layout.width <= 2 || layout.height <= 2)
        return false;

    View view;
    auto* context = Ensure(screenWidth, screenHeight, view);
    if (!context)
        return false;

    Place(view.panel, layout.x, layout.y, layout.width, layout.height, 1);

    // Only multi-line tooltips with a bold first line get a header.
    // Single text hints retain a clean, compact, undivided frame.
    if (layout.HasTitle())
    {
        const int dividerY = layout.RowY(0) + layout.rowPitch + 2;
        Place(view.title, layout.x + 1, layout.y + 1,
            layout.width - 2, dividerY - layout.y - 1);
        Place(view.divider, layout.x + layout.padX, dividerY,
            layout.width - 2 * layout.padX, 1);
    }
    else
    {
        Place(view.title, 0, 0, 0, 0);
        Place(view.divider, 0, 0, 0, 0);
    }

    return ::flushSprite() &&
        LunaRmlDx9::RenderContext(context, screenWidth, screenHeight);
}
