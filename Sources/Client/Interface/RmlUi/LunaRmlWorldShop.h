#pragma once

#include "../LunaShopSignLayout.h"
#include "LunaRmlSkill.h"
#include <algorithm>
#include <string>
#include <vector>
#include <utility>

// A single non-interactive RmlUi document for every visible vending sign.
// No native font rendering is used in the normal RmlUi path.
namespace LunaRmlWorldShop
{
    struct Sign
    {
        int x;
        int y;
        float z;
        std::string title;
    };

    inline const char* Key() { return "lunarose_world_vending_signs"; }

    inline const char* Markup()
    {
        return R"SHOP(<rml>
<head>
<style>
body {
    position: absolute; left: 0; top: 0; width: 100%; height: 100%;
    margin: 0; padding: 0; font-family: "DejaVu Sans";
    pointer-events: none;
}
#shops { position: absolute; left: 0; top: 0; width: 100%; height: 100%; pointer-events: none; }
.sign { position: absolute; width: 256px; height: 32px; pointer-events: none; }
.plate {
    position: absolute; left: 2px; top: 3px; width: 250px; height: 24px;
    background-color: #202a40; border-width: 1px; border-color: #c5a15b;
    pointer-events: none;
}
.board { position: absolute; left: 0; top: 0; width: 256px; height: 32px; pointer-events: none; }
.title {
    position: absolute; left: 12px; top: 3px; width: 232px; height: 26px;
    line-height: 26px; font-size: 13px; font-weight: bold; color: #f4e0ac;
    text-align: center; white-space: nowrap; overflow: hidden;
    text-overflow: ellipsis; pointer-events: none;
}
</style>
</head>
<body><div id="shops"></div></body>
</rml>)SHOP";
    }

    inline void Reset()
    {
        if (LunaRmlDx9::IsReady() && Rml::GetContext(Key()))
            Rml::RemoveContext(Key());
    }

    inline bool Ensure(int width, int height, Rml::Context*& context,
                       Rml::ElementDocument*& document, Rml::Element*& root)
    {
        context = Rml::GetContext(Key());
        if (!context)
            context = Rml::CreateContext(Key(), Rml::Vector2i(width, height));
        if (!context)
            return false;

        document = context->GetDocument(0);
        if (!document)
        {
            document = context->LoadDocumentFromMemory(
                Markup(), "3DDATA/UI/RML/vending_world.rml");
            if (!document)
            {
                Reset();
                return false;
            }
            document->Show();
        }

        root = document->GetElementById("shops");
        if (!root)
        {
            Reset();
            return false;
        }
        return true;
    }

    inline bool IsOnScreen(float x, float y, float z, int width, int height)
    {
        // Also rejects NaN and points outside the projected D3D depth range.
        return z >= 0.0f && z <= 1.0f &&
               x + LunaShopSign::Width * 0.5f > 0 &&
               x - LunaShopSign::Width * 0.5f < width &&
               y - 70.0f + LunaShopSign::Height > 0 &&
               y - 70.0f < height;
    }

    inline bool Render(std::vector<Sign>& signs, int width, int height)
    {
        if (!LunaRmlDx9::IsReady() || width <= 0 || height <= 0)
            return false;

        if (signs.empty())
        {
            // Keep the empty context available while changing map / shops;
            // clear DOM rows so no closed shop can leave a stale label.
            if (auto* context = Rml::GetContext(Key()))
                if (auto* document = context->GetDocument(0))
                    if (auto* root = document->GetElementById("shops"))
                        while (root->GetNumChildren() > 0)
                            root->RemoveChild(root->GetChild(root->GetNumChildren()-1));
            return true;
        }

        Rml::Context* context = nullptr;
        Rml::ElementDocument* document = nullptr;
        Rml::Element* root = nullptr;
        if (!Ensure(width, height, context, document, root))
            return false;

        // These are screen overlays: farthest first, closest last. Background
        // and title are siblings within each sign so nearer boards cannot
        // accidentally hide their own title behind another shop's plate.
        std::stable_sort(signs.begin(), signs.end(),
            [](const Sign& a, const Sign& b) { return a.z > b.z; });

        const int count = static_cast<int>(signs.size());
        while (root->GetNumChildren() > count)
            root->RemoveChild(root->GetChild(root->GetNumChildren()-1));
        while (root->GetNumChildren() < count)
        {
            auto row = document->CreateElement("div");
            if (!row)
                return false;
            auto* element = root->AppendChild(std::move(row));
            if (!element)
                return false;
            element->SetClassNames("sign");
            element->SetInnerRML(
                "<div class=\"plate\"></div>"
                "<img class=\"board\" src=\"../TEXTURES/vending_sign_clean.dds\" />"
                "<div class=\"title\"></div>");
            if (element->GetNumChildren() != 3)
            {
                root->RemoveChild(element);
                return false;
            }
        }

        for (int i = 0; i < count; ++i)
        {
            auto* row = root->GetChild(i);
            auto* text = row ? row->GetChild(2) : nullptr;
            if (!text)
                return false;

            const Sign& sign = signs[i];
            LunaRmlSkill::Px(row, "left", sign.x);
            LunaRmlSkill::Px(row, "top", sign.y);
            auto escaped = LunaRmlSkill::Escape(sign.title.c_str());
            if (escaped.empty())
                escaped = "Personal Shop";
            LunaRmlSkill::Text(text, escaped);
        }

        // Same proven drawing route as the Vending Shop management dialog.
        // Flush the game's own sprite batch before RmlUi changes DX9 state.
        return ::flushSprite() &&
               LunaRmlDx9::RenderContext(context, width, height);
    }
}
