#pragma once

#include "LunaRmlNumberInputLayout.h"
#include "LunaRmlDx9.h"
#include <RmlUi/Core.h>
#include <string>

namespace LunaRmlNumberInput
{
    struct View
    {
        Rml::Context* context = nullptr;
        Rml::ElementDocument* document = nullptr;
        Rml::Element* Get(const char* id) const
        {
            return document->GetElementById(id);
        }
    };

    inline bool Bind(const View& view)
    {
        if (!view.document || !view.Get("panel") || !view.Get("amount_field"))
            return false;
        for (const Key& key : Keys)
            if (!view.Get(key.element)) return false;
        return true;
    }

    inline bool Ensure(int sw, int sh, View& view)
    {
        if (!Fits(sw,sh) || !LunaRmlDx9::IsReady()) return false;
        const char* name = "lunarose_number_input";
        view.context = Rml::GetContext(name);
        if (!view.context)
        {
            view.context = Rml::CreateContext(name, Rml::Vector2i(sw,sh));
            if (!view.context) return false;
            view.document = view.context->LoadDocument("3DDATA/UI/RML/number_input.rml");
            if (!Bind(view))
            {
                OutputDebugStringA("[LunaROSE RmlUi] Number input unavailable; using legacy UI.\n");
                return false;
            }
            view.document->Show();
            return true;
        }
        view.document = view.context->GetDocument(0);
        return Bind(view);
    }

    inline void Px(Rml::Element* element, const char* property, int value)
    {
        element->SetProperty(property,std::to_string(value)+"px");
    }

    inline void Place(Rml::Element* element, Box rect)
    {
        // Coordinates in the shared layout include the outer 1px panel frame.
        Px(element,"left",rect.x-1);
        Px(element,"top",rect.y-1);
        Px(element,"width",rect.w-2);
        Px(element,"height",rect.h-2);
    }

    inline void Button(Rml::Element* element, const Key& key,
        bool hover, bool pressed, bool enabled)
    {
        Place(element,key.rect);
        Px(element,"line-height",key.rect.h-2);
        element->SetClass("is-hover",enabled && hover);
        element->SetClass("is-pressed",enabled && pressed);
        element->SetClass("is-disabled",!enabled);
    }
}
