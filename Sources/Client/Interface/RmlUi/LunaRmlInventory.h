#pragma once

#include "LunaRmlInventoryLayout.h"
#include "LunaRmlDx9.h"
#include <RmlUi/Core.h>
#include <string>

namespace LunaRmlInventory
{
    struct View
    {
        Rml::Context* context = nullptr;
        Rml::ElementDocument* document = nullptr;
        Rml::Element* Get(const Rml::String& id) const
        {
            return document->GetElementById(id);
        }
    };
    inline bool Bind(View& view)
    {
        if (!view.document) return false;
        const char* ids[] = {
            "panel", "close", "equipment", "tuning", "bag_equip",
            "bag_use", "bag_etc", "bag_pet", "tuning_items",
            "money", "money_value", "weight", "weight_value",
            "equipment_slots", "pat_slots", "bag_slots"
        };
        for (const char* id : ids) if (!view.Get(id)) return false;
        for (int i = 0; i < EquipCount; ++i)
            if (!view.Get("equip_" + std::to_string(i)) ||
                !view.Get("equip_label_" + std::to_string(i))) return false;
        for (int i = 0; i < ShotCount; ++i)
            if (!view.Get("shot_" + std::to_string(i)) ||
                !view.Get("shot_label_" + std::to_string(i))) return false;
        for (int i = 0; i < MaxPatCount; ++i)
            if (!view.Get("pat_" + std::to_string(i)) ||
                !view.Get("pat_label_" + std::to_string(i))) return false;
        for (int i = 0; i < BagCount; ++i)
            if (!view.Get("bag_" + std::to_string(i))) return false;
        return true;
    }

    inline bool Ensure(int sw, int sh, View& view)
    {
        if (!Fits(sw,sh) || !LunaRmlDx9::IsReady()) return false;
        const char* key = "lunarose_inventory";
        // Context ownership belongs to RmlUi. Reacquire on every draw
        // and never use a document pointer after renderer recreation.
        view.context = Rml::GetContext(key);
        if (!view.context)
        {
            view.context = Rml::CreateContext(key,Rml::Vector2i(sw,sh));
            if (!view.context) return false;
            view.document = view.context->LoadDocument("3DDATA/UI/RML/inventory.rml");
            if (!Bind(view))
            {
                OutputDebugStringA("[LunaROSE RmlUi] Inventory unavailable; using legacy UI.\n");
                return false;
            }
            view.document->Show();
            return true;
        }
        view.document = view.context->GetDocument(0);
        return Bind(view);
    }

    inline void Px(Rml::Element* e, const char* property, int n)
    {
        e->SetProperty(property,std::to_string(n)+"px");
    }
    inline void Place(Rml::Element* e, Box rect, int border = 0)
    {
        // The panel has a one-pixel outer frame.
        Px(e,"left",rect.x-1);
        Px(e,"top",rect.y-1);
        Px(e,"width",rect.w-border*2);
        Px(e,"height",rect.h-border*2);
    }
    inline void Visible(Rml::Element* e, bool show)
    {
        e->SetProperty("display",show ? "block" : "none");
    }
    inline void Text(Rml::Element* e, const Rml::String& text)
    {
        // Only numeric strings and static labels are supplied by this view.
        if (e->GetAttribute<Rml::String>("data-lr-text","") != text ||
            !e->GetAttribute("data-lr-text"))
        {
            e->SetInnerRML(text);
            e->SetAttribute("data-lr-text",text);
        }
    }
    inline void Button(Rml::Element* e, Box rect, int action, int hover,
        int pressed, bool selected = false)
    {
        Place(e,rect,1);
        Px(e,"line-height",rect.h-2);
        e->SetClass("is-active",selected);
        e->SetClass("is-hover",hover == action);
        e->SetClass("is-pressed",pressed == action);
    }

    inline void Slot(Rml::Element* e, Point p, bool occupied, bool hover)
    {
        Place(e,Frame(p),1);
        e->SetClass("is-filled",occupied);
        e->SetClass("is-hover",hover);
    }
    inline void Label(Rml::Element* e, Point p)
    {
        Place(e,{p.x-8,p.y+42,56,15});
    }
}
