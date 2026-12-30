#pragma once

#include "LunaRmlTargetHpLayout.h"
#include "LunaRmlTargetHpFallback.h"
#include "LunaRmlSkill.h"
#include <cstdio>

namespace LunaRmlTargetHp
{
    inline const char* ContextName() { return "lunarose_target_hp"; }

    struct View
    {
        Rml::Context* context = nullptr;
        Rml::ElementDocument* document = nullptr;
        Rml::Element* target = nullptr;
        Rml::Element* name = nullptr;
        Rml::Element* frame = nullptr;
        Rml::Element* fill = nullptr;
        Rml::Element* highlight = nullptr;
        Rml::Element* text = nullptr;
    };

    inline bool Bind(View& v)
    {
        if (!v.document) return false;
        v.target = v.document->GetElementById("target");
        v.name = v.document->GetElementById("target_name");
        v.frame = v.document->GetElementById("hp_frame");
        v.fill = v.document->GetElementById("hp_fill");
        v.highlight = v.document->GetElementById("hp_highlight");
        v.text = v.document->GetElementById("hp_text");
        return v.target && v.name && v.frame && v.fill && v.highlight && v.text;
    }

    inline bool HasFile(const char* path)
    {
        auto* files = Rml::GetFileInterface();
        if (!files) return false;
        auto handle = files->Open(path);
        if (!handle) return false;
        files->Close(handle);
        return true;
    }

    inline bool Ensure(int sw, int sh, View& v)
    {
        // Never cache raw context pointers across RmlUi shutdown / DX9 resets.
        v.context = Rml::GetContext(ContextName());
        if (!v.context)
            v.context = Rml::CreateContext(ContextName(), Rml::Vector2i(sw, sh));
        if (!v.context) return false;

        v.document = v.context->GetDocument(0);
        if (Bind(v)) return true;

        static DWORD failedAt = 0;
        static bool failed = false;
        if (failed && GetTickCount() - failedAt < 1500) return false;

        if (v.document)
        {
            v.context->UnloadDocument(v.document);
            v.document = nullptr;
            v.context->Update();
        }

        const char* path = "3DDATA/UI/RML/target_hp.rml";
        if (HasFile(path) && HasFile("3DDATA/UI/RCSS/target_hp.rcss"))
        {
            v.document = v.context->LoadDocument(path);
            if (Bind(v))
            {
                v.document->Show();
                failed = false;
                return true;
            }
        }

        // If the assets have not made it into data.lr yet, use exactly the
        // same embedded layout. The legacy health bar is the last fallback.
        if (v.document)
        {
            v.context->UnloadDocument(v.document);
            v.document = nullptr;
            v.context->Update();
        }
        v.document = v.context->LoadDocumentFromMemory(FallbackMarkup(), path);
        if (Bind(v))
        {
            v.document->Show();
            failed = false;
            return true;
        }

        if (v.document)
        {
            v.context->UnloadDocument(v.document);
            v.document = nullptr;
            v.context->Update();
        }
        failedAt = GetTickCount();
        failed = true;
        OutputDebugStringA("[LunaROSE RmlUi] Target HP unavailable; using legacy HP bar.\n");
        return false;
    }

    inline bool Draw(const char* name, DWORD nameColor, int hp, int maxHP,
                     const char* hpText, int sw, int sh)
    {
        if (!LunaRmlDx9::IsReady() || !name || !hpText ||
            hp <= 0 || maxHP <= 0 || sh < BarY + BarHeight)
            return false;

        const int width = Width(sw);
        const int inner = width - 2 * Border;
        if (inner <= 0) return false;

        View v;
        if (!Ensure(sw, sh, v)) return false;

        using LunaRmlSkill::Px;
        using LunaRmlSkill::Text;
        using LunaRmlSkill::Show;

        Px(v.target, "left", Left(sw, width));
        Px(v.target, "top", NameY);
        Px(v.target, "width", width);
        Px(v.name, "width", width);
        Px(v.frame, "width", inner);
        Px(v.text, "width", inner);

        const int filled = FillPixels(hp, maxHP, inner);
        Px(v.fill, "width", filled);
        Px(v.highlight, "width", filled);
        Show(v.fill, filled > 0);
        Show(v.highlight, filled > 0);

        char color[8] = {};
        std::snprintf(color, sizeof(color), "#%02x%02x%02x",
            static_cast<unsigned int>((nameColor >> 16) & 255),
            static_cast<unsigned int>((nameColor >> 8) & 255),
            static_cast<unsigned int>(nameColor & 255));
        v.name->SetProperty("color", color);
        Text(v.name, LunaRmlSkill::Escape(name));
        Text(v.text, LunaRmlSkill::Escape(hpText));

        // This context is rendered only when CNameBox has a live monster
        // target. No global context rendering or input interception.
        return ::flushSprite() && LunaRmlDx9::RenderContext(v.context, sw, sh);
    }
}
