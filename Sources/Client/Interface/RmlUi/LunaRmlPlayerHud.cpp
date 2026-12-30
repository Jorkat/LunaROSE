#include "stdafx.h"
#include "LunaRmlPlayerHud.h"
#include "LunaRmlDx9.h"

#include <RmlUi/Core.h>
#include <string>
#include <algorithm>
#include <cstdio>

#include "../DLGs/AvatarInfoDlg.h"
#include "../DLGs/SubClass/CSlot.h"
#include "../CTDrawImpl.h"
#include "../IO_ImageRes.h"
#include "../../Game.h"
#include "../../Object.h"
#include "TButton.h"
#include "TGuage.h"
#include "TControlMgr.h"
#include "ResourceMgr.h"

namespace
{
    Rml::Context* g_context = nullptr;
    Rml::ElementDocument* g_document = nullptr;
    Rml::Element* g_panel = nullptr;
    Rml::Element* g_name = nullptr;
    Rml::Element* g_level = nullptr;
    Rml::Element* g_line = nullptr;
    Rml::Element* g_slot = nullptr;
    Rml::Element* g_menu = nullptr;
    bool g_attempted = false;
    Rml::String g_nameText, g_levelText;

    HNODE g_hpAtlas = 0;
    bool g_hpAttempted = false;

    struct Gauge
    {
        const char* labelId;
        const char* barId;
        const char* fillId;
        const char* textId;
        unsigned int legacyId;
        Rml::Element* label = nullptr;
        Rml::Element* bar = nullptr;
        Rml::Element* fill = nullptr;
        Rml::Element* value = nullptr;
        Rml::String lastText;
    };
    Gauge g_gauges[] =
    {
        {"hp_label", "hp_bar", "hp_fill", "hp_text", CAvatarInfoDlg::IID_GUAGE_HP},
        {"mp_label", "mp_bar", "mp_fill", "mp_text", CAvatarInfoDlg::IID_GUAGE_MP},
        {"exp_label", "exp_bar", "exp_fill", "exp_text", CAvatarInfoDlg::IID_GUAGE_EXP}
    };

    double Fraction(long long value, long long maximum)
    {
        if (maximum <= 0 || value <= 0)
            return 0.0;
        if (value >= maximum)
            return 1.0;
        return static_cast<double>(value) / static_cast<double>(maximum);
    }

    int FillPixels(long long value, long long maximum, int width)
    {
        return width > 0 ? static_cast<int>(Fraction(value, maximum) * width) : 0;
    }

    void Px(Rml::Element* el, const char* property, int value)
    {
        el->SetProperty(property, std::to_string(value) + "px");
    }

    void Show(Rml::Element* el, bool visible)
    {
        el->SetProperty("display", visible ? "block" : "none");
    }

    void Text(Rml::Element* el, Rml::String& cached, const Rml::String& value)
    {
        if (cached != value)
        {
            el->SetInnerRML(value);
            cached = value;
        }
    }

    Rml::String Utf8(const std::string& value)
    {
        if (value.empty())
            return {};
        const UINT configured = CTControlMgr::GetInstance()->GetCodePage();
        const UINT cp = configured ? configured : GetACP();
        int n = MultiByteToWideChar(cp, 0, value.data(),
            static_cast<int>(value.size()), nullptr, 0);
        if (n <= 0)
            return {};
        std::wstring wide(static_cast<size_t>(n), L'\0');
        if (MultiByteToWideChar(cp, 0, value.data(), static_cast<int>(value.size()),
            &wide[0], n) != n)
            return {};
        int bytes = WideCharToMultiByte(CP_UTF8, 0, wide.data(), n,
            nullptr, 0, nullptr, nullptr);
        if (bytes <= 0)
            return {};
        Rml::String out(static_cast<size_t>(bytes), '\0');
        if (WideCharToMultiByte(CP_UTF8, 0, wide.data(), n, &out[0], bytes,
            nullptr, nullptr) != bytes)
            return {};
        return out;
    }

    // Character names are data, never executable RML.
    Rml::String Escape(const Rml::String& value)
    {
        Rml::String result;
        for (char c : value)
        {
            switch (c)
            {
            case '&': result += "&amp;"; break;
            case '<': result += "&lt;"; break;
            case '>': result += "&gt;"; break;
            case '"': result += "&quot;"; break;
            case '\'': result += "&#39;"; break;
            default: result += c; break;
            }
        }
        return result;
    }

    bool EnsureDocument(int width, int height)
    {
        if (g_document)
            return true;
        if (g_attempted || !LunaRmlDx9::IsReady())
            return false;
        g_attempted = true;
        g_context = Rml::CreateContext("lunarose_player_hud", Rml::Vector2i(width, height));
        if (g_context)
            g_document = g_context->LoadDocument("3DDATA/UI/RML/player_hud.rml");
        if (g_document)
        {
            g_panel = g_document->GetElementById("panel");
            g_name = g_document->GetElementById("player_name");
            g_level = g_document->GetElementById("player_level");
            g_line = g_document->GetElementById("gold_line");
            g_slot = g_document->GetElementById("equipment_slot");
            g_menu = g_document->GetElementById("menu_button");
            bool ready = g_panel && g_name && g_level && g_line &&
                g_slot && g_menu;
            for (auto& gauge : g_gauges)
            {
                gauge.label = g_document->GetElementById(gauge.labelId);
                gauge.bar = g_document->GetElementById(gauge.barId);
                gauge.fill = g_document->GetElementById(gauge.fillId);
                gauge.value = g_document->GetElementById(gauge.textId);
                ready = ready && gauge.label && gauge.bar && gauge.fill && gauge.value;
            }
            if (ready)
            {
                g_document->Show();
                return true;
            }
        }

        if (g_context)
            Rml::RemoveContext("lunarose_player_hud");
        g_context = nullptr;
        g_document = nullptr;
        OutputDebugStringA("[LunaROSE RmlUi] Player HUD unavailable; using legacy UI.\n");
        return false;
    }

    bool Inside(const POINT& origin, int width, int height, CWinCtrl* control)
    {
        if (!control)
            return false;
        const POINT p = control->GetPosition();
        const int x = static_cast<int>(p.x - origin.x);
        const int y = static_cast<int>(p.y - origin.y);
        return x >= 0 && y >= 0 && control->GetWidth() > 2 && control->GetHeight() > 2 &&
            x + control->GetWidth() <= width && y + control->GetHeight() <= height;
    }

    struct ControlPlacement
    {
        unsigned int id;
        int x, y, width, height;
    };

    constexpr int kHudWidth = 320;
    constexpr int kHudHeight = 142;
    const ControlPlacement kHudControls[] =
    {
        { CAvatarInfoDlg::IID_GUAGE_HP,       48, 42, 190, 22 },
        { CAvatarInfoDlg::IID_GUAGE_MP,       48, 72, 190, 22 },
        { CAvatarInfoDlg::IID_GUAGE_EXP,      48, 102, 190, 22 },
        { CAvatarInfoDlg::IID_BTN_MENU,      251, 100, 58, 25 },
        { CAvatarInfoDlg::IID_BTN_SELFTARGET, 10, 4, 225, 28 }
    };

    struct SavedPlacement
    {
        POINT offset = {};
        int width = 0;
        int height = 0;
        bool present = false;
    };

    struct NativeLayout
    {
        CAvatarInfoDlg* owner = nullptr;
        bool active = false;
        int width = 0;
        int height = 0;
        POINT slotOffset = {};
        SavedPlacement controls[sizeof(kHudControls) / sizeof(kHudControls[0])];
    };
    NativeLayout g_native;

    void Place(CWinCtrl* ctrl, const POINT& origin,
        int x, int y, int width, int height)
    {
        if (!ctrl)
            return;
        ctrl->SetOffset(x, y);
        ctrl->SetWidth(width);
        ctrl->SetHeight(height);
        ctrl->MoveWindow(origin);
    }

    void RestoreNativeLayout(CAvatarInfoDlg& box, CSlot& slot)
    {
        if (!g_native.active || g_native.owner != &box)
            return;
        const POINT pos = box.GetPosition();
        box.SetWidth(g_native.width);
        box.SetHeight(g_native.height);
        for (size_t i = 0; i < sizeof(kHudControls) / sizeof(kHudControls[0]); ++i)
        {
            const auto& saved = g_native.controls[i];
            if (saved.present)
                Place(box.Find(kHudControls[i].id), pos,
                    saved.offset.x, saved.offset.y, saved.width, saved.height);
        }
        slot.SetOffset(g_native.slotOffset);
        slot.MoveWindow(pos);
        g_native = {};
    }

    bool ApplyNativeLayout(CAvatarInfoDlg& box, CSlot& slot)
    {
        // The old dialog may have been destroyed and recreated. Never
        // dereference the saved owner; merely compare its identity.
        if (g_native.owner != &box)
            g_native = {};

        for (size_t i = 0; i < 4; ++i)
        {
            auto* ctrl = box.Find(kHudControls[i].id);
            if (!ctrl || ctrl->GetControlType() !=
                (i < 3 ? CTRL_GUAGE : CTRL_BUTTON))
                return false;
        }

        if (!g_native.active ||
            box.GetWidth() != kHudWidth || box.GetHeight() != kHudHeight)
        {
            g_native = {};
            g_native.owner = &box;
            g_native.active = true;
            g_native.width = box.GetWidth();
            g_native.height = box.GetHeight();
            g_native.slotOffset = slot.GetOffset();
            for (size_t i = 0; i < sizeof(kHudControls) / sizeof(kHudControls[0]); ++i)
            {
                if (auto* ctrl = box.Find(kHudControls[i].id))
                {
                    auto& saved = g_native.controls[i];
                    saved.offset = ctrl->GetOffset();
                    saved.width = ctrl->GetWidth();
                    saved.height = ctrl->GetHeight();
                    saved.present = true;
                }
            }
        }

        const POINT pos = box.GetPosition();
        box.SetWidth(kHudWidth);
        box.SetHeight(kHudHeight);
        for (const auto& c : kHudControls)
            Place(box.Find(c.id), pos, c.x, c.y, c.width, c.height);
        slot.SetOffset(263, 44);
        slot.MoveWindow(pos);
        return true;
    }

    void HideUnusedButtons(CAvatarInfoDlg& box)
    {
        const unsigned int ids[] = {
            CAvatarInfoDlg::IID_BTN_DIALOG2ICON,
            CAvatarInfoDlg::IID_BTN_SCREENSHOT
        };
        for (const auto id : ids)
        {
            if (auto* ctrl = box.Find(id))
            {
                ctrl->Hide();
                ctrl->SetEnable(false);
            }
        }
    }

    bool PositionButton(Rml::Element* el, CAvatarInfoDlg& box, unsigned int id)
    {
        auto* ctrl = box.Find(id);
        const POINT origin = box.GetPosition();
        if (!ctrl || !ctrl->IsVision())
        {
            Show(el, false);
            return true;
        }
        if (ctrl->GetControlType() != CTRL_BUTTON ||
            !Inside(origin, box.GetWidth(), box.GetHeight(), ctrl))
            return false;

        auto* button = static_cast<CTButton*>(ctrl);
        const POINT p = button->GetPosition();
        Show(el, true);
        Px(el, "left", p.x - origin.x - 1);
        Px(el, "top", p.y - origin.y - 1);
        Px(el, "width", button->GetWidth() - 2);
        Px(el, "height", button->GetHeight() - 2);
        Px(el, "line-height", button->GetHeight() - 2);
        // Existing CTButton remains the only input handler, including dialog
        // ordering, modal blocking, click and hover sounds.
        const bool enabled = button->IsEnable();
        const int state = button->GetButtonState();
        el->SetClass("is-disabled", !enabled);
        el->SetClass("is-hover", enabled && state == CTButton::BS_MOUSEOVER);
        el->SetClass("is-pressed", enabled && state == CTButton::BS_CLICKED);
        return true;
    }

    bool PositionGauge(Gauge& gauge, CAvatarInfoDlg& box, long long number,
        long long maximum, bool percent)
    {
        auto* ctrl = box.Find(gauge.legacyId);
        if (!ctrl || ctrl->GetControlType() != CTRL_GUAGE)
            return false;
        if (!ctrl->IsVision())
        {
            Show(gauge.label, false);
            Show(gauge.bar, false);
            return true;
        }
        const POINT origin = box.GetPosition();
        if (!Inside(origin, box.GetWidth(), box.GetHeight(), ctrl))
            return false;
        const POINT p = ctrl->GetPosition();
        const int x = static_cast<int>(p.x - origin.x);
        const int y = static_cast<int>(p.y - origin.y);
        const int w = ctrl->GetWidth() - 2;
        const int h = ctrl->GetHeight() - 2;

        Show(gauge.label, x >= 36);
        Show(gauge.bar, true);
        Px(gauge.label, "left", 10);
        Px(gauge.label, "top", y - 1);
        Px(gauge.label, "height", h);
        Px(gauge.label, "line-height", h);
        Px(gauge.bar, "left", x - 1);
        Px(gauge.bar, "top", y - 1);
        Px(gauge.bar, "width", w);
        Px(gauge.bar, "height", h);
        Px(gauge.fill, "width", FillPixels(number, maximum, w));
        Px(gauge.value, "line-height", h);

        if (number < 0) number = 0;
        if (maximum < 0) maximum = 0;
        char value[96] = {};
        if (percent)
            std::snprintf(value, sizeof(value), "%.2f%%", Fraction(number, maximum) * 100.0);
        else
            std::snprintf(value, sizeof(value), "%lld / %lld", number, maximum);
        if (gauge.lastText != value)
        {
            gauge.value->SetInnerRML(value);
            gauge.lastText = value;
        }
        return true;
    }

    void LegacyWorldBar(float x, float y, float z, long long hp, long long maxHP)
    {
        auto* res = CResourceMgr::GetInstance();
        g_DrawImpl.Draw(x, y, z, IMAGE_RES_UI,
            res->GetImageNID(IMAGE_RES_UI, "UI00_GUAGE_BG_AVATAR"),
            D3DCOLOR_ARGB(128, 255, 255, 255));
        const int filled = FillPixels(hp, maxHP, 115);
        if (filled > 0)
            g_DrawImpl.Draw(x, y, z, filled, IMAGE_RES_UI,
                res->GetImageNID(IMAGE_RES_UI, "UI00_GUAGE_RED_AVATAR"));
    }

    void SpriteTransform(float x, float y, float z)
    {
        D3DXMATRIX mat;
        D3DXMatrixTranslation(&mat, x, y, z);
        ::setTransformSprite(mat);
    }

    bool AtlasReady()
    {
        if (!LunaRmlDx9::IsReady() || !g_hpAtlas)
            return false;
        int w = 0, h = 0;
        return ::getTextureSize(g_hpAtlas, w, h) && w == 128 && h == 32;
    }

}

void LunaRmlPlayerHud::PrepareWorldHpBar()
{
    // Called from CGameStateMain::Update BEFORE beginScene().
    // The engine's loadTexture() uploads immediately.
    if (g_hpAttempted || !LunaRmlDx9::IsReady())
        return;

    g_hpAttempted = true;
    g_hpAtlas = ::loadTexture("LunaROSE_PlayerNameplate",
        "3DDATA\\UI\\TEXTURES\\player_nameplate.dds", 1, 0);
}

bool LunaRmlPlayerHud::Draw(CAvatarInfoDlg& box, CSlot& equipmentSlot)
{
    HideUnusedButtons(box);
    auto fallback = [&]()
    {
        RestoreNativeLayout(box, equipmentSlot);
        return false;
    };

    if (!box.IsVision() || !g_pAVATAR || !LunaRmlDx9::IsReady() || g_GameDATA.m_bNoUI)
        return fallback();

    const int width = ::getScreenWidth();
    const int height = ::getScreenHeight();
    if (width < kHudWidth || height < kHudHeight ||
        !EnsureDocument(width, height) || !ApplyNativeLayout(box, equipmentSlot))
        return fallback();

    const int panelWidth = box.GetWidth();
    const int panelHeight = box.GetHeight();
    const POINT pos = box.GetPosition();
    Px(g_panel, "left", pos.x);
    Px(g_panel, "top", pos.y);
    Px(g_panel, "width", panelWidth - 2);
    Px(g_panel, "height", panelHeight - 2);
    Px(g_name, "width", panelWidth - 100);
    Px(g_line, "width", panelWidth - 24);
    Px(g_line, "top", 34);
    auto* name = g_pAVATAR->Get_NAME();
    Text(g_name, g_nameText, Escape(Utf8(name ? name : "")));
    Text(g_level, g_levelText, "Lv. " + std::to_string(g_pAVATAR->Get_LEVEL()));

    if (!PositionGauge(g_gauges[0], box, g_pAVATAR->Get_HP(), g_pAVATAR->Get_MaxHP(), false) ||
        !PositionGauge(g_gauges[1], box, g_pAVATAR->Get_MP(), g_pAVATAR->Get_MaxMP(), false) ||
        !PositionGauge(g_gauges[2], box, g_pAVATAR->Get_EXP(),
            g_pAVATAR->Get_NeedEXP(g_pAVATAR->Get_LEVEL()), true))
        return fallback();

    if (Inside(pos, panelWidth, panelHeight, &equipmentSlot))
    {
        const POINT p = equipmentSlot.GetPosition();
        Show(g_slot, true);
        Px(g_slot, "left", p.x - pos.x - 2);
        Px(g_slot, "top", p.y - pos.y - 2);
        Px(g_slot, "width", equipmentSlot.GetWidth());
        Px(g_slot, "height", equipmentSlot.GetHeight());
    }
    else
        Show(g_slot, false);

    if (!PositionButton(g_menu, box, CAvatarInfoDlg::IID_BTN_MENU))
        return fallback();

    if (!::flushSprite() || !LunaRmlDx9::RenderContext(g_context, width, height))
        return fallback();

    return true;
}

void LunaRmlPlayerHud::DrawWorldHpBar(float x, float y, float z, long long hp, long long maxHP)
{
    if (!AtlasReady())
    {
        LegacyWorldBar(x, y, z, hp, maxHP);
        SpriteTransform(x, y, z);
        return;
    }

    const RECT frame = { 0, 0, 115, 14 };
    const D3DXVECTOR3 origin(0, 0, 0);
    SpriteTransform(x, y, z);
    ::drawSprite(g_hpAtlas, &frame, nullptr, &origin, D3DCOLOR_ARGB(255,255,255,255));

    const int filled = FillPixels(hp, maxHP, 111);
    if (filled > 0)
    {
        const RECT fill = { 0, 16, filled, 26 };
        const D3DXVECTOR3 inset(2, 2, 0);
        ::drawSprite(g_hpAtlas, &fill, nullptr, &inset, D3DCOLOR_ARGB(255,255,255,255));
    }

    // The following existing name and title font draws expect this transform.
    SpriteTransform(x, y, z);
}

void LunaRmlPlayerHud::Reset()
{
    if (g_context)
        Rml::RemoveContext("lunarose_player_hud");
    g_context = nullptr;
    g_document = nullptr;
    g_panel = g_name = g_level = g_line = g_slot = g_menu = nullptr;
    for (auto& gauge : g_gauges)
    {
        gauge.label = gauge.bar = gauge.fill = gauge.value = nullptr;
        gauge.lastText.clear();
    }
    g_attempted = false;
    g_nameText.clear();
    g_levelText.clear();
    if (g_hpAtlas)
        ::unloadTexture(g_hpAtlas);
    g_hpAtlas = 0;
    g_hpAttempted = false;
}
