#include "stdafx.h"
#include "PersonalStoreManager.h"
#include "LunaShopSignLayout.h"
#include "RmlUi/LunaRmlWorldShop.h"

#include "../CObjCHAR.h"
#include "../Object.h"
#include "../GameData/CPrivateStore.h"
#include "TypeResource.h"
#include "TControlMgr.h"
#include <string>
#include <cstring>

namespace
{
    int MeasureTitle(HNODE font, const char* text)
    {
        return ::getFontTextExtent(font, text).cx;
    }

    // Only names exceeding the text area are shortened; never split an MBCS glyph.
    // The full original title remains in the avatar/store data.
    std::string FitTitle(HNODE font, const std::string& title, int maxWidth)
    {
        const char* ellipsis = "...";
        if (MeasureTitle(font, ellipsis) > maxWidth)
            return std::string();

        const WORD codePage = static_cast<WORD>(
            CTControlMgr::GetInstance()->GetCodePage());
        const char* start = title.c_str();
        const char* end = start + title.size();
        const char* current = start;
        std::string fitted = ellipsis;
        while (current < end)
        {
            const char* next = ::CharNextExA(codePage, current, 0);
            if (next <= current || next > end)
                break;
            std::string candidate(start, next);
            candidate += ellipsis;
            if (MeasureTitle(font, candidate.c_str()) > maxWidth)
                break;
            fitted.swap(candidate);
            current = next;
        }
        return fitted;
    }

    bool HasVisibleTitle(const char* title)
    {
        return title && title[std::strspn(title, " \r\n\t")] != '\0';
    }

    std::string ResolveTitle(CObjAVT* avatar)
    {
        // The title displayed in the local vending window is the current
        // player-set name. For everyone else use the avatar's server title.
        const char* title = nullptr;
        if (avatar == g_pAVATAR && CPrivateStore::GetInstance().IsOpened())
        {
            title = CPrivateStore::GetInstance().GetTitle();
            if (HasVisibleTitle(title))
                return title;
        }
        title = avatar->GetPersonalStoreTitle();
        if (HasVisibleTitle(title))
            return title;

        // If a server title is absent, use the client's localized default.
        const char* name = avatar->Get_NAME();
        char* label = STR_DEFAULT_PRIVATESTORE_TITLE;
        if (HasVisibleTitle(name) && HasVisibleTitle(label))
            return CStr::Printf(label, name);
        return "Personal Shop";
    }

    void DrawModernSign(HNODE texture, const D3DVECTOR& pos, std::string title)
    {
        const HNODE font = g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE]
            ? g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE]
            : g_GameDATA.m_hFONT[FONT_NORMAL];

        for (std::string::size_type i = 0; i < title.size(); ++i)
        {
            if (title[i] == '\r' || title[i] == '\n' || title[i] == '\t')
                title[i] = ' ';
        }

        SIZE measured = ::getFontTextExtent(font, title.c_str());
        const int width = LunaShopSign::Width;
        const int textWidth = LunaShopSign::TextWidth;
        const float x = pos.x - width * 0.5f;
        const float y = pos.y - 70.0f;

        // Draw the complete board in one sprite; no runtime stretching.
        // Preserve the character projection and existing depth and offset.
        D3DXMATRIX mat;
        D3DXMatrixTranslation(&mat, x, y, pos.z);
        ::setTransformSprite(mat);
        const D3DXVECTOR3 origin(0, 0, 0);
        ::drawSprite(texture, NULL, NULL, &origin,
            D3DCOLOR_RGBA(255, 255, 255, 255));
        if (measured.cx > textWidth)
        {
            title = FitTitle(font, title, textWidth);
            measured = ::getFontTextExtent(font, title.c_str());
        }
        if (!title.empty() && measured.cx > 0 && measured.cy > 0)
        {
            // Match the character nameplate's working draw path. Put the
            // glyph-sized rectangle at the centered absolute position and
            // the text slightly in front of the opaque board.
            ::flushSprite();
            const float z = pos.z > 0.0001f ? pos.z - 0.0001f : 0.0f;
            D3DXMatrixTranslation(&mat, pos.x - measured.cx * 0.5f,
                y + (LunaShopSign::Height - measured.cy) * 0.5f, z);
            ::setTransformSprite(mat);
            RECT rect = { 0, 0, measured.cx, measured.cy };
            ::drawFont(font, true, &rect, D3DCOLOR_RGBA(244, 224, 172, 255),
                DT_CENTER, title.c_str());
        }

    }
}

CPersonalStoreManager::CPersonalStoreManager(void)
    : m_ShopTitleBox(0),
      m_iShopTitleBoxWidth(0),
      m_iShopTitleBoxHeight(0),
      m_bModernShopTitle(false)
{
}

CPersonalStoreManager::~CPersonalStoreManager(void)
{
}

bool CPersonalStoreManager::Init()
{
    FreeResource();

    m_ShopTitleBox = ::loadTexture("LunaROSE_VendingSignClean",
        "3DDATA\\UI\\TEXTURES\\vending_sign_clean.dds", 1, 0);
    if (m_ShopTitleBox &&
        ::getTextureSize(m_ShopTitleBox, m_iShopTitleBoxWidth, m_iShopTitleBoxHeight) &&
        m_iShopTitleBoxWidth == LunaShopSign::Width &&
        m_iShopTitleBoxHeight == LunaShopSign::Height)
    {
        m_bModernShopTitle = true;
        return true;
    }

    // Missing or incompatible fixed-width texture: retain the original store board.
    FreeResource();
    m_ShopTitleBox = ::loadTexture("3DData\\Control\\Res\\shopbox01.dds",
        "3DData\\Control\\Res\\shopbox01.dds", 1, 0);
    if (!m_ShopTitleBox)
    {
#ifdef _DEBUG
        ::MessageBox(NULL, "ShopTitleBox load failed !!", "File open error", MB_OK);
#endif
        return false;
    }

    ::getTextureSize(m_ShopTitleBox, m_iShopTitleBoxWidth, m_iShopTitleBoxHeight);
    return true;
}

void CPersonalStoreManager::FreeResource()
{
    LunaRmlWorldShop::Reset();
    if (m_ShopTitleBox)
    {
        ::unloadTexture(m_ShopTitleBox);
        m_ShopTitleBox = 0;
    }
    m_iShopTitleBoxWidth = 0;
    m_iShopTitleBoxHeight = 0;
    m_bModernShopTitle = false;
}

void CPersonalStoreManager::ClearList()
{
    m_PersonalStoreList.clear();
    LunaRmlWorldShop::Reset();
}

void CPersonalStoreManager::Draw()
{
    if (!g_pObjMGR)
        return;

    // Project every registered live shop once. RmlUi handles the complete
    // fixed-size sign, so native font/depth/cache issues never hide the text.
    const int screenWidth = ::getScreenWidth();
    const int screenHeight = ::getScreenHeight();
    std::vector<LunaRmlWorldShop::Sign> signs;
    signs.reserve(m_PersonalStoreList.size());
    std::list<int>::iterator it = m_PersonalStoreList.begin();
    for (; it != m_PersonalStoreList.end(); ++it)
    {
        CObjAVT* pAVT = g_pObjMGR->Get_CharAVT(*it, true);
        if (!pAVT || !pAVT->IsPersonalStoreMode())
            continue;

        D3DVECTOR pos;
        pAVT->GetScreenPOS(pos);
        if (!LunaRmlWorldShop::IsOnScreen(pos.x, pos.y, pos.z,
            screenWidth, screenHeight))
            continue;

        LunaRmlWorldShop::Sign sign = {
            static_cast<int>(pos.x) - LunaShopSign::Width / 2,
            static_cast<int>(pos.y) - 70, pos.z, ResolveTitle(pAVT) };
        signs.push_back(sign);
    }

    if (LunaRmlWorldShop::Render(signs, screenWidth, screenHeight))
        return;

    if (!m_ShopTitleBox)
        return;

    // Native emergency fallback, only when RmlUi is not available.
    for (const auto& sign : signs)
    {
        D3DVECTOR pos;
        pos.x = static_cast<float>(sign.x + LunaShopSign::Width / 2);
        pos.y = static_cast<float>(sign.y + 70);
        pos.z = sign.z;
        const char* title = sign.title.c_str();
        if (m_bModernShopTitle)
        {
            DrawModernSign(m_ShopTitleBox, pos, title);
            continue;
        }

        // Original board and font behavior if the new texture is unavailable.
        D3DXMATRIX mat;
        D3DXMatrixTranslation(&mat, pos.x - m_iShopTitleBoxWidth / 2,
            pos.y - 70.0f, pos.z);
        ::setTransformSprite(mat);
        const D3DXVECTOR3 origin(0, 0, 0);
        ::drawSprite(m_ShopTitleBox, NULL, NULL, &origin,
            D3DCOLOR_RGBA(255, 255, 255, 255));
        if (title)
        {
            SIZE size = ::getFontTextExtent(g_GameDATA.m_hFONT[FONT_NORMAL], title);
            RECT rect = { 0, m_iShopTitleBoxHeight / 2 - size.cy / 2,
                m_iShopTitleBoxWidth, m_iShopTitleBoxHeight / 2 + size.cy / 2 };
            ::drawFont(g_GameDATA.m_hFONT[FONT_NORMAL], true, &rect,
                g_dwYELLOW, DT_CENTER, title);
        }
    }
}
