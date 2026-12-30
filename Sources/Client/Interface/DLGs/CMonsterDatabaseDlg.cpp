#include "stdafx.h"
#include "CMonsterDatabaseDlg.h"

#include "../it_mgr.h"

#include "CMonsterListItem.h"

#include "../Icon/CIconItem.h"
#include "../../GameCommon/Item.h"
#include "../CToolTipMgr.h"

#include "ResourceMgr.h"
#include "IO_ImageRes.h"
#include "ZListBox.h"
#include "TScrollBar.h"
#include "TPane.h"
#include <Common/io_stb.h>
#include "TEditBox.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <System/CGame.h>
#include "../../CApplication.h"
#include "../CTDrawImpl.h"
#include "TCommand.h"
#include "../RmlUi/LunaRmlMonster.h"

static std::string MakeLowerCase(const char* pszText)
{
    std::string strResult;

    if (pszText == NULL)
        return strResult;

    strResult = pszText;

    for (std::string::size_type i = 0;
        i < strResult.length();
        ++i)
    {
        strResult[i] = (char)tolower(
            (unsigned char)strResult[i]
        );
    }

    return strResult;
}

CMonsterDatabaseDlg::CMonsterDatabaseDlg()
    : m_iSelectedMonsterID(0)
{
}

CMonsterDatabaseDlg::~CMonsterDatabaseDlg()
{
    ClearMonsterDrops();
}

unsigned int CMonsterDatabaseDlg::Process(
    UINT uiMsg,
    WPARAM wParam,
    LPARAM lParam)
{
    if (!IsVision())
        return 0;

    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady()&&LunaRmlMonster::Fits(::getScreenWidth(),::getScreenHeight()))
            return RmlProcess(uiMsg,wParam,lParam);
        RmlRestore(true);
    }

    // The fallback also pages its drops rather than drawing past the bottom.
    if(uiMsg==WM_MOUSEWHEEL&&g_pCApp)
    {
        POINT mouse={static_cast<short>(LOWORD(lParam)),static_cast<short>(HIWORD(lParam))};
        CWinCtrl* pane=Find(IID_PANE_MONSTER_INFO);
        if(ScreenToClient(g_pCApp->GetHWND(),&mouse)&&pane&&IsInside(mouse.x,mouse.y)&&pane->IsInside(mouse.x,mouse.y))
        {
            const int rows=LegacyDropRows();
            const int total=((int)m_MonsterDrops.size()+7)/8;
            const int max=total>rows?total-rows:0;
            const int step=static_cast<short>(HIWORD(wParam))/WHEEL_DELTA;
            m_legacyDropOffset=LunaRmlMonster::Clamp(m_legacyDropOffset-step,0,max);
            return uiMsg;
        }
    }
    unsigned int uiProcessID = 0;

    uiProcessID =
        CTDialog::Process(uiMsg, wParam, lParam);

    UpdateSearch();

    if (uiProcessID)
    {
        switch (uiMsg)
        {
        case WM_LBUTTONUP:
            if (On_LButtonUP(uiProcessID))
                return uiMsg;
            break;

        case WM_LBUTTONDOWN:
            if (On_LButtonDN(uiProcessID))
                return uiMsg;
            break;

        default:
            break;
        }

        return uiMsg;
    }

    return 0;
}

void CMonsterDatabaseDlg::Draw()
{
    if (!IsVision())
        return;

    if(RmlDraw()) return;
    CTDialog::Draw();

    DrawMonsterInfo();

    POINT ptMouse;
    CGame::GetInstance().Get_MousePos(ptMouse);

    
    DrawMonsterDrops();
    UpdateMonsterDrops(ptMouse);
}

void CMonsterDatabaseDlg::Show()
{
    RmlRestore(false);
    CTDialog::Show();
    m_LastSearchText.clear();
    ClearMonsterDrops();
    LoadMonsters();
    LunaRmlMonster::View view;
    if(LunaRmlMonster::Ensure(::getScreenWidth(),::getScreenHeight(),view)&&RmlApply()) return;
    UpdateMonsterList();
}

void CMonsterDatabaseDlg::Hide()
{
    RmlRestore(false);
    ClearMonsterDrops();
    CTDialog::Hide();
}

void CMonsterDatabaseDlg::Update(POINT ptMouse)
{
    if(!IsVision()) return;
    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady()&&LunaRmlMonster::Fits(::getScreenWidth(),::getScreenHeight()))
        { RmlUpdate(ptMouse);return; }
        RmlRestore(true);
    }
    CTDialog::Update(ptMouse);
    UpdateSearch();
}

int CMonsterDatabaseDlg::LegacyDropRows()
{
    CWinCtrl* pane=Find(IID_PANE_MONSTER_INFO);
    if(!pane)return 0;
    const int available=GetHeight()-pane->GetOffset().y-181-6;
    return available>0?available/41:0;
}

void CMonsterDatabaseDlg::LoadMonsters()
{
    m_MonsterIDs.clear();
    m_iSelectedMonsterID = 0;

    for (int iNpcID = 1;
        iNpcID < g_TblNPC.m_nDataCnt;
        ++iNpcID)
    {
        const char* pszName = NPC_NAME(iNpcID);

        if (pszName == NULL)
            continue;

        if (pszName[0] == '\0')
            continue;

        // Interne of gegroepeerde STB-rijen negeren
        if (pszName[0] == '[')
            continue;

        m_MonsterIDs.push_back(iNpcID);
    }
    // The STB row ID is the catalogue order. LoadMonsters already walks
    // IDs in ascending order, so preserve that order for every search.
}

void CMonsterDatabaseDlg::UpdateSearch()
{
    CWinCtrl* pCtrl = FindChildInPane(
        IID_PANE_MONSTER_LIST,
        IID_EDIT_SEARCH
    );

    if (pCtrl == NULL)
        return;

    if (pCtrl->GetControlType() != CTRL_EDITBOX)
        return;

    CTEditBox* pEditBox =
        (CTEditBox*)pCtrl;

    const char* pszSearchText =
        pEditBox->get_text();

    std::string strSearchText;

    if (pszSearchText != NULL)
        strSearchText = pszSearchText;

    if (strSearchText == m_LastSearchText)
        return;

    m_LastSearchText = strSearchText;

    if(m_rmlActive) RmlFilter(); else UpdateMonsterList();
}

void CMonsterDatabaseDlg::UpdateMonsterList()
{
    CWinCtrl* pCtrl = FindChildInPane(
        IID_PANE_MONSTER_LIST,
        IID_ZLIST_MONSTERS
    );

    if (pCtrl == NULL)
    {
        LogString(
            LOG_DEBUG,
            "Monster Database: ZListBox not found.\n"
        );

        return;
    }

    if (pCtrl->GetControlType() != CTRL_ZLISTBOX)
    {
        LogString(
            LOG_DEBUG,
            "Monster Database: invalid list control type.\n"
        );

        return;
    }

    CZListBox* pList =
        (CZListBox*)pCtrl;

    pList->Clear();
    m_VisibleMonsterIDs.clear();

    /*
        Zoektekst ophalen
    */
    std::string strSearchText;

    CWinCtrl* pEditCtrl = FindChildInPane(
        IID_PANE_MONSTER_LIST,
        IID_EDIT_SEARCH
    );

    if (pEditCtrl &&
        pEditCtrl->GetControlType() == CTRL_EDITBOX)
    {
        CTEditBox* pEditBox =
            (CTEditBox*)pEditCtrl;

        const char* pszSearchText =
            pEditBox->get_text();

        strSearchText =
            MakeLowerCase(pszSearchText);
    }

    /*
        Monsters filteren en aan de zichtbare lijst toevoegen
    */
    for (unsigned int i = 0;
        i < m_MonsterIDs.size();
        ++i)
    {
        int iNpcID = m_MonsterIDs[i];

        const char* pszMonsterName =
            NPC_NAME(iNpcID);

        if (pszMonsterName == NULL)
            continue;

        std::string strMonsterName =
            MakeLowerCase(pszMonsterName);

        /*
            Bij een lege zoektekst worden alle monsters getoond.

            Anders moet de monsternaam de zoektekst bevatten.
        */
        if (!strSearchText.empty())
        {
            if (strMonsterName.find(strSearchText) ==
                std::string::npos)
            {
                continue;
            }
        }

        m_VisibleMonsterIDs.push_back(iNpcID);

        CMonsterListItem* pItem =
            new CMonsterListItem(iNpcID);

        pItem->SetControlID(
            IID_ZLIST_MONSTER_ITEM
        );

        pItem->Show();

        pList->Add(pItem);
    }

    /*
        Eerste zoekresultaat selecteren
    */
    if (pList->GetSize() > 0)
    {
        pList->SetSelected(0);

        m_iSelectedMonsterID =
            m_VisibleMonsterIDs[0];

        LoadSelectedMonsterDrops();
    }
    else
    {
        /*
            Geen zoekresultaten
        */
        m_iSelectedMonsterID = 0;
        ClearMonsterDrops();
    }

    /*
        Scrollbar altijd terug naar boven zetten
    */
    CWinCtrl* pScrollCtrl =
        FindChildInPane(
            IID_PANE_MONSTER_LIST,
            IID_SCROLL_MONSTERS
        );

    if (pScrollCtrl &&
        pScrollCtrl->GetControlType() == CTRL_SCROLLBAR)
    {
        CTScrollBar* pScrollBar =
            (CTScrollBar*)pScrollCtrl;

        pScrollBar->SetValue(0);
    }
}

void CMonsterDatabaseDlg::DrawMonsterDrops()
{
    if (m_MonsterDrops.empty())
        return;

    CWinCtrl* pPane =
        Find(IID_PANE_MONSTER_INFO);

    if (pPane == NULL)
        return;

    POINT ptDialog = GetPosition();
    POINT ptPaneOffset = pPane->GetOffset();

    const int iStartX =
        ptDialog.x + ptPaneOffset.x + 10;

    const int iStartY =
        ptDialog.y + ptPaneOffset.y + 181;

    const int iIconsPerRow = 8;
    const int iSpacingX = 41;
    const int iSpacingY = 41;

    const int first=m_legacyDropOffset*8;
    const int end=first+LegacyDropRows()*8;
    for (int i=first;i<end&&i<(int)m_MonsterDrops.size();++i)
    {
        CIconItem* pIcon =
            m_MonsterDrops[i].pIcon;

        if (pIcon == NULL)
            continue;

        int iColumn =
            (i-first) % iIconsPerRow;

        int iRow =
            (i-first) / iIconsPerRow;

        POINT ptIcon;

        ptIcon.x =
            iStartX + iColumn * iSpacingX;

        ptIcon.y =
            iStartY + iRow * iSpacingY;

        pIcon->SetPosition(ptIcon);
        pIcon->Draw();
    }
}

void CMonsterDatabaseDlg::UpdateMonsterDrops(
    POINT ptMouse)
{
    const int first=m_legacyDropOffset*8;
    const int end=first+LegacyDropRows()*8;
    for (int i=first;i<end&&i<(int)m_MonsterDrops.size();++i)
    {
        CIconItem* pIcon =
            m_MonsterDrops[i].pIcon;

        if (pIcon == NULL)
            continue;

        pIcon->Update(ptMouse);

        if (pIcon->IsInside(ptMouse))
        {
            CInfo ToolTip;

            pIcon->GetToolTip(
                ToolTip,
                DLG_TYPE_MONSTER_DATABASE,
                0
            );

            if (!ToolTip.IsEmpty())
            {
                POINT ptToolTip = ptMouse;

                ptToolTip.x += 18;
                ptToolTip.y += 18;

                ToolTip.SetPosition(ptToolTip);

                CToolTipMgr::GetInstance().RegistInfo(
                    ToolTip
                );
            }

            break;
        }
    }
}

void CMonsterDatabaseDlg::UpdateSelectedMonster()
{
    CWinCtrl* pCtrl = FindChildInPane(
        IID_PANE_MONSTER_LIST,
        IID_ZLIST_MONSTERS
    );

    if (pCtrl == NULL)
        return;

    if (pCtrl->GetControlType() != CTRL_ZLISTBOX)
        return;

    CZListBox* pList =
        (CZListBox*)pCtrl;

    int iSelectedIndex =
        pList->GetSelectedItemIndex();

    if (iSelectedIndex < 0)
        return;

    if (iSelectedIndex >=
        (int)m_VisibleMonsterIDs.size())
    {
        return;
    }

    m_iSelectedMonsterID =
        m_VisibleMonsterIDs[iSelectedIndex];

    LoadSelectedMonsterDrops();
}

void CMonsterDatabaseDlg::LoadSelectedMonsterDrops()
{
    m_rmlDropOffset=m_legacyDropOffset=m_rmlDropWheel=0;
    ClearMonsterDrops();

    if (m_iSelectedMonsterID <= 0)
        return;

    if (m_iSelectedMonsterID >= g_TblNPC.m_nDataCnt)
        return;

    int iDropTableID =
        NPC_DROP_TYPE(m_iSelectedMonsterID);

    if (iDropTableID < 0)
        return;

    if (iDropTableID >= g_TblDropITEM.m_nDataCnt)
        return;

    for (int iColumn = 0;
        iColumn < g_TblDropITEM.m_nColCnt;
        ++iColumn)
    {
        int iDropItem =
            DROPITEM_ITEMNO(
                iDropTableID,
                iColumn
            );

        // 0 en 1 t/m 4 zijn geen rechtstreekse items
        if (iDropItem <= 1000)
            continue;

        int iItemType = iDropItem / 1000;
        int iItemNo = iDropItem % 1000;

        if (iItemType <= 0 || iItemNo <= 0)
            continue;

        bool bAlreadyAdded = false;

        for (unsigned int i = 0;
            i < m_MonsterDrops.size();
            ++i)
        {
            if (m_MonsterDrops[i].iItemType == iItemType &&
                m_MonsterDrops[i].iItemNo == iItemNo)
            {
                bAlreadyAdded = true;
                break;
            }
        }

        if (bAlreadyAdded)
            continue;

        if (iItemType < ITEM_TYPE_FACE_ITEM ||
            iItemType > ITEM_TYPE_RIDE_PART)
        {
            continue;
        }

        if (g_pTblSTBs[iItemType] == NULL)
            continue;

        if (iItemNo <= 0 ||
            iItemNo >= g_pTblSTBs[iItemType]->m_nDataCnt)
        {
            continue;
        }

        tagITEM* pItem = new tagITEM;

        if (pItem == NULL)
            continue;

        ZeroMemory(pItem, sizeof(tagITEM));

        pItem->m_cType = (BYTE)iItemType;
        pItem->m_nItemNo = iItemNo;
        // A drop catalogue record is a base-item preview, not a rolled
        // inventory item. Quantity aliases equipment option/durability
        // bits in tagBaseITEM's union, so never assign it for gear.
        if (pItem->IsEquipITEM() ||
            pItem->GetTYPE() == ITEM_TYPE_RIDE_PART)
        {
            pItem->m_nGEM_OP = 0;
            pItem->m_bIsAppraisal = 1;
            pItem->m_nLife = MAX_ITEM_LIFE;

            pItem->m_cDurability =
                ITEM_DURABITY(
                    pItem->GetTYPE(),
                    pItem->GetItemNO()
                );
        }
        else if (pItem->IsEnableDupCNT())
        {
            pItem->m_uiQuantity = 1;
        }

        SMonsterDrop sDrop;

        sDrop.iItemType = iItemType;
        sDrop.iItemNo = iItemNo;
        sDrop.pItem = pItem;
        sDrop.pIcon = new CIconItem(pItem);

        if (sDrop.pIcon == NULL)
        {
            delete pItem;
            continue;
        }

        m_MonsterDrops.push_back(sDrop);
    }
}

void CMonsterDatabaseDlg::ClearMonsterDrops()
{
    for (unsigned int i = 0;
        i < m_MonsterDrops.size();
        ++i)
    {
        SAFE_DELETE(m_MonsterDrops[i].pIcon);
        SAFE_DELETE(m_MonsterDrops[i].pItem);
    }

    m_MonsterDrops.clear();
}

bool CMonsterDatabaseDlg::On_LButtonUP(
    unsigned int uiControlID)
{
    switch (uiControlID)
    {
    case IID_BTN_CLOSE:
        Hide();
        return true;

    default:
        break;
    }

    return false;
}

bool CMonsterDatabaseDlg::On_LButtonDN(
    unsigned int uiControlID)
{
    switch (uiControlID)
    {
    case IID_ZLIST_MONSTER_ITEM:
        UpdateSelectedMonster();
        return true;

    default:
        break;
    }

    return false;
}

CWinCtrl* CMonsterDatabaseDlg::FindChildInPane(
    unsigned int uiPaneID,
    unsigned int uiChildID)
{
    CWinCtrl* pCtrl = Find(uiPaneID);

    if (pCtrl &&
        pCtrl->GetControlType() == CTRL_PANE)
    {
        CTPane* pPane =
            (CTPane*)pCtrl;

        return pPane->FindChild(uiChildID);
    }

    return NULL;
}

void CMonsterDatabaseDlg::DrawMonsterInfo()
{
    if (m_iSelectedMonsterID <= 0)
        return;

    if (m_iSelectedMonsterID >= g_TblNPC.m_nDataCnt)
        return;

    CWinCtrl* pPane = Find(IID_PANE_MONSTER_INFO);
    if (pPane == NULL)
        return;

    POINT ptDialog = GetPosition();
    POINT ptPaneOffset = pPane->GetOffset();

    D3DXMATRIX mat;
    D3DXMatrixTranslation(
        &mat,
        (float)ptDialog.x,
        (float)ptDialog.y,
        0.0f
    );
    ::setTransformSprite(mat);

    HNODE hFont = g_GameDATA.m_hFONT[FONT_NORMAL];
    HNODE hHeaderFont = g_GameDATA.m_hFONT[FONT_OUTLINE_11_BOLD];

    const char* pszName = NPC_NAME(m_iSelectedMonsterID);
    if (pszName == NULL)
        pszName = "";

    char szHeader[256] = { 0 };
    _snprintf(
        szHeader,
        sizeof(szHeader) - 1,
        "%s (Lv. %d)",
        pszName,
        NPC_LEVEL(m_iSelectedMonsterID)
    );
    szHeader[sizeof(szHeader) - 1] = '\0';

    /// Pane basis
    const int iBaseX = ptPaneOffset.x;
    const int iBaseY = ptPaneOffset.y;

    /// Header
    const int iHeaderX = iBaseX + 22;
    const int iHeaderY = iBaseY + 37;

    /// Kolommen
    const int iCol1LabelX = iBaseX + 22;
    const int iCol1ValueX = iBaseX + 110;

    const int iCol2LabelX = iBaseX + 160;
    const int iCol2ValueX = iBaseX + 250;

    const int iLineHeight = 26;
    int iY = iBaseY + 77;

    drawFont(
        hHeaderFont,
        true,
        iHeaderX,
        iHeaderY,
        g_dwYELLOW,
        szHeader
    );

    /// Rij 1
    double dHP =
        (double)NPC_HP(m_iSelectedMonsterID) *
        (double)NPC_LEVEL(m_iSelectedMonsterID);

    drawFont(hFont, true, iCol1LabelX, iY, g_dwBLACK, "HP");

    if (dHP >= 1000000.0)
    {
        drawFontf(
            hFont,
            true,
            iCol1ValueX,
            iY,
            g_dwWHITE,
            "%.2fM",
            dHP / 1000000.0
        );
    }
    else if (dHP >= 1000.0)
    {
        drawFontf(
            hFont,
            true,
            iCol1ValueX,
            iY,
            g_dwWHITE,
            "%.2fK",
            dHP / 1000.0
        );
    }
    else
    {
        drawFontf(
            hFont,
            true,
            iCol1ValueX,
            iY,
            g_dwWHITE,
            "%.0f",
            dHP
        );
    }

    drawFont(hFont, true, iCol2LabelX, iY, g_dwBLACK, "Attack Sp.");
    drawFontf(
        hFont,
        true,
        iCol2ValueX,
        iY,
        g_dwWHITE,
        "%d",
        NPC_ATK_SPEED(m_iSelectedMonsterID)
    );

    iY += iLineHeight;

    /// Rij 2
    drawFont(hFont, true, iCol1LabelX, iY, g_dwBLACK, "Attack");
    drawFontf(
        hFont,
        true,
        iCol1ValueX,
        iY,
        g_dwWHITE,
        "%d",
        NPC_ATK(m_iSelectedMonsterID)
    );

    drawFont(hFont, true, iCol2LabelX, iY, g_dwBLACK, "Accuracy");
    drawFontf(
        hFont,
        true,
        iCol2ValueX,
        iY,
        g_dwWHITE,
        "%d",
        NPC_HIT(m_iSelectedMonsterID)
    );

    iY += iLineHeight;

    /// Rij 3
    drawFont(hFont, true, iCol1LabelX, iY, g_dwBLACK, "Defense");
    drawFontf(
        hFont,
        true,
        iCol1ValueX,
        iY,
        g_dwWHITE,
        "%d",
        NPC_DEF(m_iSelectedMonsterID)
    );

    drawFont(hFont, true, iCol2LabelX, iY, g_dwBLACK, "Magic Def.");
    drawFontf(
        hFont,
        true,
        iCol2ValueX,
        iY,
        g_dwWHITE,
        "%d",
        NPC_RES(m_iSelectedMonsterID)
    );

    iY += iLineHeight;

    /// Rij 4
    drawFont(hFont, true, iCol1LabelX, iY, g_dwBLACK, "Dodge");
    drawFontf(
        hFont,
        true,
        iCol1ValueX,
        iY,
        g_dwWHITE,
        "%d",
        NPC_AVOID(m_iSelectedMonsterID)
    );

    drawFont(hFont, true, iCol2LabelX, iY, g_dwBLACK, "Mov. Speed");
    drawFontf(
        hFont,
        true,
        iCol2ValueX,
        iY,
        g_dwWHITE,
        "%d",
        NPC_WALK_SPEED(m_iSelectedMonsterID)
    );

    // Hier komen later de drop-iconen
    const int iStartY =
        ptDialog.y + ptPaneOffset.y + 181;
}

// LunaROSE RmlUi monster database; STB rows, stats and loot are the
// existing client data, not a second or hard-coded monster database.
namespace
{
    std::string FormatMonsterNumber(long long n)
    {
        std::string s=std::to_string(n);
        const int first=n<0?1:0;
        for(int p=(int)s.size()-3;p>first;p-=3) s.insert(p,",");
        return s;
    }
    bool MonsterAtlasReady(int graphic)
    {
        if(graphic<0) return false;
        CImageRes* res=CImageResManager::GetSingleton().GetImageRes(IMAGE_RES_ITEM);
        if(!res||graphic>=res->GetSpriteCount()) return false;
        stTexture* texture=res->GetTexture(graphic);
        stSprite* sprite=res->GetSprite(graphic);
        return texture&&texture->m_Texture&&sprite&&sprite->m_Rect.right>sprite->m_Rect.left&&sprite->m_Rect.bottom>sprite->m_Rect.top;
    }
    bool IsMonsterID(int id){return id>0&&id<g_TblNPC.m_nDataCnt;}
}

CTEditBox* CMonsterDatabaseDlg::RmlEdit()
{
    CWinCtrl* ctrl=FindChildInPane(IID_PANE_MONSTER_LIST,IID_EDIT_SEARCH);
    return ctrl&&ctrl->GetControlType()==CTRL_EDITBOX?(CTEditBox*)ctrl:NULL;
}

void CMonsterDatabaseDlg::RmlMove(int x,int y)
{
    using namespace LunaRmlMonster;
    const POINT offset=GetOffset();
    POINT parent={Clamp(x,0,::getScreenWidth()-Width)-offset.x,
        Clamp(y,0,::getScreenHeight()-Height)-offset.y};
    CTDialog::MoveWindow(parent);
}

bool CMonsterDatabaseDlg::RmlApply()
{
    using namespace LunaRmlMonster;
    CTEditBox* edit=RmlEdit();
    CWinCtrl* pane=Find(IID_PANE_MONSTER_LIST);
    if(!edit||!pane) return false;
    if(!m_rmlActive)
    {
        m_oldWidth=GetWidth();m_oldHeight=GetHeight();
        m_oldSearchOffset=edit->GetOffset();
        m_oldSearchWidth=edit->GetWidth();m_oldSearchHeight=edit->GetHeight();
        const POINT paneOffset=pane->GetOffset();
        edit->SetOffset(SearchEdit.x-paneOffset.x,SearchEdit.y-paneOffset.y);
        edit->SetWidth(SearchEdit.w);edit->SetHeight(SearchEdit.h);
        edit->SetTextColor(0);
        SetWidth(Width);SetHeight(Height);
        m_rmlActive=true;
        m_rmlPressed=m_rmlHover=None;
        m_rmlListOffset=m_rmlDropOffset=m_rmlListWheel=m_rmlDropWheel=0;
        const char* text=edit->get_text();
        m_LastSearchText=text?text:"";
        RmlFilter();
        // Reposition native children once even if the RML window already fits.
        RmlMove(GetPosition().x,GetPosition().y);
    }
    const POINT pos=GetPosition();
    if(pos.x<0||pos.y<0||pos.x+Width>::getScreenWidth()||pos.y+Height>::getScreenHeight())
        RmlMove(pos.x,pos.y);
    return true;
}

void CMonsterDatabaseDlg::RmlRestore(bool rebuild)
{
    if(!m_rmlActive) return;
    if(CTEditBox* edit=RmlEdit())
    {
        edit->SetOffset(m_oldSearchOffset);
        edit->SetWidth(m_oldSearchWidth);edit->SetHeight(m_oldSearchHeight);
    }
    const POINT pos=GetPosition(),offset=GetOffset();
    SetWidth(m_oldWidth);SetHeight(m_oldHeight);
    m_rmlActive=false;m_rmlHover=m_rmlPressed=0;
    POINT parent={pos.x-offset.x,pos.y-offset.y};CTDialog::MoveWindow(parent);
    if(rebuild) UpdateMonsterList();
}

void CMonsterDatabaseDlg::RmlFilter()
{
    using namespace LunaRmlMonster;
    m_VisibleMonsterIDs.clear();
    const std::string query=MakeLowerCase(m_LastSearchText.c_str());
    for(int id:m_MonsterIDs)
    {
        if(!IsMonsterID(id)) continue;
        const char* name=NPC_NAME(id);
        if(!name||!*name) continue;
        if(Matches(query,MakeLowerCase(name),id))
            m_VisibleMonsterIDs.push_back(id);
    }
    // Preserve the actual NPC row if still in the search results.
    int selected=-1;
    for(int i=0;i<(int)m_VisibleMonsterIDs.size();++i)
        if(m_VisibleMonsterIDs[i]==m_iSelectedMonsterID) {selected=i;break;}
    if(selected<0&&!m_VisibleMonsterIDs.empty())selected=0;
    m_rmlListOffset=selected<0?0:Clamp(selected,0,ListLast((int)m_VisibleMonsterIDs.size()));
    const int next=selected<0?0:m_VisibleMonsterIDs[selected];
    if(next!=m_iSelectedMonsterID)
    {
        m_iSelectedMonsterID=next;LoadSelectedMonsterDrops();
    }
    else if(!next)ClearMonsterDrops();
    m_rmlPressed=None;m_rmlPressedID=0;
}

void CMonsterDatabaseDlg::RmlSelect(int id)
{
    if(!IsMonsterID(id)||id==m_iSelectedMonsterID)return;
    m_iSelectedMonsterID=id;
    LoadSelectedMonsterDrops();
}

int CMonsterDatabaseDlg::RmlHit(POINT mouse)
{
    using namespace LunaRmlMonster;
    const POINT pos=GetPosition();
    const int hit=Hit(mouse.x-pos.x,mouse.y-pos.y);
    if(hit>=RowFirst&&hit<RowFirst+ListRows)
        return m_rmlListOffset+hit-RowFirst<(int)m_VisibleMonsterIDs.size()?hit:None;
    if(hit>=ItemFirst&&hit<ItemFirst+DropSlots)
        return DropIndex(m_rmlDropOffset,hit-ItemFirst)<(int)m_MonsterDrops.size()?hit:None;
    if((hit==DropPrev||hit==DropNext||hit==DropScroll)&&!IsMonsterID(m_iSelectedMonsterID)) return None;
    return hit;
}

void CMonsterDatabaseDlg::RmlScrollDrag(int y)
{
    using namespace LunaRmlMonster;
    if(m_rmlPressed==ListScroll)
    {
        const int max=ListLast((int)m_VisibleMonsterIDs.size());
        m_rmlListOffset=DragValue(ListTrack,Thumb(ListTrack,m_rmlListOffset,max,ListRows),y,m_rmlGrab,max);
    }
    else if(m_rmlPressed==DropScroll)
    {
        const int max=DropLast((int)m_MonsterDrops.size());
        m_rmlDropOffset=DragValue(DropTrack,Thumb(DropTrack,m_rmlDropOffset,max,DropRows),y,m_rmlGrab,max);
    }
}

unsigned CMonsterDatabaseDlg::RmlProcess(UINT msg,WPARAM wp,LPARAM lp)
{
    using namespace LunaRmlMonster;
    CTEditBox* edit=RmlEdit();
    if(edit&&CTEditBox::s_pFocusEdit==edit&&(msg==WM_KEYDOWN||msg==WM_CHAR))
    {
        if(msg==WM_KEYDOWN&&(wp==VK_ESCAPE||wp==VK_RETURN))
        { edit->SetFocus(false);return msg; }
        if(edit->Process(msg,wp,lp))
        { UpdateSearch();return msg; }
        return 0; // the regular client handles clipboard shortcuts
    }
    switch(msg)
    {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
    default:return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))};
    if(msg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse)))return 0;
    const bool inside=IsInside(mouse.x,mouse.y);
    const bool captured=m_rmlPressed==Drag||m_rmlPressed==ListScroll||m_rmlPressed==DropScroll;
    if(!inside&&!captured)
    {
        if(msg==WM_LBUTTONUP)m_rmlPressed=None;
        if(msg==WM_LBUTTONDOWN&&edit&&CTEditBox::s_pFocusEdit==edit)edit->SetFocus(false);
        return 0;
    }
    const POINT pos=GetPosition();const int x=mouse.x-pos.x,y=mouse.y-pos.y;
    const int hit=inside?RmlHit(mouse):None;
    m_rmlHover=hit;
    if(msg==WM_MOUSEWHEEL&&inside)
    {
        const int delta=static_cast<short>(HIWORD(wp));
        if(Inside(ListArea,x,y))
        {
            m_rmlListWheel+=delta;const int steps=m_rmlListWheel/WHEEL_DELTA;m_rmlListWheel%=WHEEL_DELTA;
            m_rmlListOffset=Clamp(m_rmlListOffset-steps*3,0,ListLast((int)m_VisibleMonsterIDs.size()));
        }
        else if(Inside(DropArea,x,y))
        {
            m_rmlDropWheel+=delta;const int steps=m_rmlDropWheel/WHEEL_DELTA;m_rmlDropWheel%=WHEEL_DELTA;
            m_rmlDropOffset=Clamp(m_rmlDropOffset-steps,0,DropLast((int)m_MonsterDrops.size()));
        }
    }
    else if(msg==WM_LBUTTONDOWN&&inside)
    {
        m_rmlPressed=hit;m_rmlPressedID=0;
        if(hit==SearchInput)
        {
            if(edit)edit->SetFocus(true);
        }
        else
        {
            if(edit&&CTEditBox::s_pFocusEdit==edit&&hit!=ClearSearch)edit->SetFocus(false);
            if(hit==Drag)m_rmlDrag={x,y};
            else if(hit==ListScroll||hit==DropScroll)
            {
                const bool list=hit==ListScroll;
                const int max=list?ListLast((int)m_VisibleMonsterIDs.size()):DropLast((int)m_MonsterDrops.size());
                if(max>0)
                {
                    const Box track=list?ListTrack:DropTrack;
                    const Box thumb=Thumb(track,list?m_rmlListOffset:m_rmlDropOffset,max,list?ListRows:DropRows);
                    m_rmlGrab=Inside(thumb,x,y)?y-thumb.y:thumb.h/2;
                    RmlScrollDrag(y);
                }
                else m_rmlPressed=None;
            }
            else if(hit>=RowFirst&&hit<RowFirst+ListRows)
                m_rmlPressedID=m_VisibleMonsterIDs[m_rmlListOffset+hit-RowFirst];
        }
    }
    else if(msg==WM_MOUSEMOVE&&captured)
    {
        if(m_rmlPressed==Drag)RmlMove(mouse.x-m_rmlDrag.x,mouse.y-m_rmlDrag.y);
        else RmlScrollDrag(y);
    }
    else if(msg==WM_LBUTTONUP)
    {
        const int pressed=m_rmlPressed;m_rmlPressed=None;
        if(hit==pressed)
        {
            if(hit==Close)Hide();
            else if(hit==ClearSearch&&edit)
            { edit->SetText("");edit->SetFocus(true);UpdateSearch(); }
            else if(hit==ListPrev)m_rmlListOffset=Clamp(m_rmlListOffset-1,0,ListLast((int)m_VisibleMonsterIDs.size()));
            else if(hit==ListNext)m_rmlListOffset=Clamp(m_rmlListOffset+1,0,ListLast((int)m_VisibleMonsterIDs.size()));
            else if(hit==DropPrev)m_rmlDropOffset=Clamp(m_rmlDropOffset-1,0,DropLast((int)m_MonsterDrops.size()));
            else if(hit==DropNext)m_rmlDropOffset=Clamp(m_rmlDropOffset+1,0,DropLast((int)m_MonsterDrops.size()));
            else if(hit>=RowFirst&&hit<RowFirst+ListRows)
            {
                const int id=m_VisibleMonsterIDs[m_rmlListOffset+hit-RowFirst];
                if(id==m_rmlPressedID)RmlSelect(id);
            }
        }
        m_rmlPressedID=0;
    }
    return msg;
}

void CMonsterDatabaseDlg::RmlUpdate(POINT mouse)
{
    using namespace LunaRmlMonster;
    UpdateSearch(); // also observes paste and IME updates through the native edit box
    const bool active=g_pCApp&&g_pCApp->IsActive();
    if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000))m_rmlPressed=None;
    if(active&&m_rmlPressed==Drag)RmlMove(mouse.x-m_rmlDrag.x,mouse.y-m_rmlDrag.y);
    const POINT pos=GetPosition();
    if(active&&(m_rmlPressed==ListScroll||m_rmlPressed==DropScroll))RmlScrollDrag(mouse.y-pos.y);
    const CTDialog* top=CTDialog::GetProcessMouseOverDialog();
    m_rmlHover=None;
    if(active&&IsInside(mouse.x,mouse.y)&&(!top||top==this))
    {
        CTDialog::SetProcessMouseOverDialog(this);CWinCtrl::SetProcessMouseOver(true);
        m_rmlHover=RmlHit(mouse);
        CInfo info;
        if(m_rmlHover>=ItemFirst&&m_rmlHover<ItemFirst+DropSlots)
        {
            const int index=DropIndex(m_rmlDropOffset,m_rmlHover-ItemFirst);
            CIconItem* icon=m_MonsterDrops[index].pIcon;
            if(icon)icon->GetToolTip(info,DLG_TYPE_MONSTER_DATABASE,0);
        }
        else if(m_rmlHover>=RowFirst&&m_rmlHover<RowFirst+ListRows)
        {
            const int id=m_VisibleMonsterIDs[m_rmlListOffset+m_rmlHover-RowFirst];
            if(IsMonsterID(id))
            {
                const char* name=NPC_NAME(id);
                if(name)info.AddString(name);
                const std::string detail="Level "+std::to_string(NPC_LEVEL(id))+" | ID "+std::to_string(id);
                info.AddString(detail.c_str());
            }
        }
        else if(m_rmlHover==ClearSearch)
        {
            info.AddString("Clear search");
        }
        else if(IsMonsterID(m_iSelectedMonsterID)&&Inside({232,99,385,95},mouse.x-pos.x,mouse.y-pos.y))
        {
            const int id=m_iSelectedMonsterID;
            const int row=Clamp((mouse.y-pos.y-101)/23,0,3);
            const int col=mouse.x-pos.x>=427?1:0;
            const long long stats[]={(long long)NPC_HP(id)*NPC_LEVEL(id),NPC_ATK_SPEED(id),NPC_ATK(id),NPC_HIT(id),NPC_DEF(id),NPC_RES(id),NPC_AVOID(id),NPC_WALK_SPEED(id)};
            static const char* labels[]={"HP","Attack speed","Attack","Accuracy","Defense","Magic defense","Dodge","Move speed"};
            const int index=row*2+col;
            const std::string detail=std::string(labels[index])+": "+FormatMonsterNumber(stats[index]);
            info.AddString(detail.c_str());
        }
        if(!info.IsEmpty())
        { mouse.x+=18;mouse.y+=18;info.SetPosition(mouse);CToolTipMgr::GetInstance().RegistInfo(info); }
    }
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this))delete command;
        else if(command->IsWaitExecSucceed())Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}

bool CMonsterDatabaseDlg::RmlDraw()
{
    using namespace LunaRmlMonster;
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    View v;
    if(!LunaRmlMonster::Ensure(sw,sh,v)||!RmlApply()) {RmlRestore(true);return false;}
    const POINT pos=GetPosition();
    Px(v.Get("panel"),"left",pos.x);Px(v.Get("panel"),"top",pos.y);
    Style(v.Get("close"),Close,m_rmlHover,m_rmlPressed,false);
    CTEditBox* edit=RmlEdit();
    const bool focus=edit&&CTEditBox::s_pFocusEdit==edit;
    LunaRmlMonster::Show(v.Get("search_hint"),m_LastSearchText.empty()&&!focus);
    v.Get("search_bg")->SetClass("is-focus",focus);
    Style(v.Get("clear"),ClearSearch,m_rmlHover,m_rmlPressed,false,!m_LastSearchText.empty());
    const int count=(int)m_VisibleMonsterIDs.size(),dropCount=(int)m_MonsterDrops.size();
    m_rmlListOffset=Clamp(m_rmlListOffset,0,ListLast(count));
    m_rmlDropOffset=Clamp(m_rmlDropOffset,0,DropLast(dropCount));
    for(int i=0;i<ListRows;++i)
    {
        auto* row=v.Get(Id("row_",i));auto* name=v.Get(Id("name_",i));auto* level=v.Get(Id("level_",i));
        const int index=m_rmlListOffset+i;
        const bool valid=index<count;
        LunaRmlMonster::Show(row,valid);LunaRmlMonster::Show(name,valid);LunaRmlMonster::Show(level,valid);
        if(!valid)continue;
        const int id=m_VisibleMonsterIDs[index];
        const bool selected=id==m_iSelectedMonsterID;
        row->SetClass("is-active",selected);
        row->SetClass("is-hover",m_rmlHover==RowFirst+i);
        name->SetClass("is-active",selected);level->SetClass("is-active",selected);
        Text(name,Escape(NPC_NAME(id)));Text(level,std::to_string(NPC_LEVEL(id)));
    }
    LunaRmlMonster::Show(v.Get("list_empty"),count==0);
    Text(v.Get("list_count"),count?std::to_string(m_rmlListOffset+1)+" - "+std::to_string(Clamp(m_rmlListOffset+ListRows,0,count))+" / "+std::to_string(count):"0 monsters");
    const bool selected=IsMonsterID(m_iSelectedMonsterID);
    LunaRmlMonster::Show(v.Get("detail_empty"),!selected);
    for(const char* id:{"monster_name","monster_meta","stat_bg","drop_title","drop_count","drop_bg","drop_range","drop_up","drop_down","drop_track"})
        LunaRmlMonster::Show(v.Get(id),selected);
    for(int i=0;i<8;++i)
    {
        LunaRmlMonster::Show(v.Get(Id("stat_label_",i)),selected);
        LunaRmlMonster::Show(v.Get(Id("stat_value_",i)),selected);
        if(i<6)LunaRmlMonster::Show(v.Get(Id("stat_rule_",i)),selected);
    }
    if(selected)
    {
        const int id=m_iSelectedMonsterID;
        Text(v.Get("monster_name"),Escape(NPC_NAME(id)));
        Text(v.Get("monster_meta"),"Level "+std::to_string(NPC_LEVEL(id))+"  |  Monster ID "+std::to_string(id));
        const long long stats[]={
            (long long)NPC_HP(id)*NPC_LEVEL(id),NPC_ATK_SPEED(id),NPC_ATK(id),NPC_HIT(id),
            NPC_DEF(id),NPC_RES(id),NPC_AVOID(id),NPC_WALK_SPEED(id)
        };
        for(int i=0;i<8;++i)
        {
            const std::string value=FormatMonsterNumber(stats[i]);
            auto* element=v.Get(Id("stat_value_",i));
            element->SetProperty("font-size",value.size()>9?"10px":value.size()>7?"11px":"13px");
            if(value.size()>12)
            {
                char compact[40]={0};
                _snprintf(compact,sizeof(compact)-1,"%.2fB",(double)stats[i]/1000000000.0);
                Text(element,compact);
            }
            else Text(element,value);
        }
    }
    Text(v.Get("drop_count"),std::to_string(dropCount)+" items");
    const int firstDrop=DropIndex(m_rmlDropOffset,0);
    Text(v.Get("drop_range"),dropCount?std::to_string(firstDrop+1)+" - "+std::to_string(Clamp(firstDrop+DropSlots,0,dropCount))+" / "+std::to_string(dropCount):"");
    LunaRmlMonster::Show(v.Get("drop_empty"),selected&&!dropCount);
    for(int i=0;i<DropSlots;++i)
    {
        auto* frame=v.Get(Id("item_",i));
        const bool valid=selected&&firstDrop+i<dropCount;
        LunaRmlMonster::Show(frame,selected&&dropCount>0);
        frame->SetClass("has-item",valid);
        frame->SetClass("is-hover",valid&&m_rmlHover==ItemFirst+i);
    }
    Style(v.Get("list_up"),ListPrev,m_rmlHover,m_rmlPressed,false,m_rmlListOffset>0);
    Style(v.Get("list_down"),ListNext,m_rmlHover,m_rmlPressed,false,m_rmlListOffset<ListLast(count));
    Scroll(v,"list",ListTrack,m_rmlListOffset,ListLast(count),ListRows,ListScroll,m_rmlHover,m_rmlPressed);
    Style(v.Get("drop_up"),DropPrev,m_rmlHover,m_rmlPressed,false,m_rmlDropOffset>0);
    Style(v.Get("drop_down"),DropNext,m_rmlHover,m_rmlPressed,false,m_rmlDropOffset<DropLast(dropCount));
    Scroll(v,"drop",DropTrack,m_rmlDropOffset,selected?DropLast(dropCount):0,DropRows,DropScroll,m_rmlHover,m_rmlPressed);
    if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,sw,sh))
    {RmlRestore(true);return false;}
    // Use real game icons and the genuine engine edit box. Drawing only
    // this page of icons prevents the previous overflow and avoids
    // quantity/cooldown overlays on static drop catalogue entries.
    if(edit)
    {
        const POINT offset=edit->GetOffset();
        POINT parent={pos.x+SearchEdit.x-offset.x,pos.y+SearchEdit.y-offset.y};
        edit->MoveWindow(parent);
        edit->Draw();
    }
    if(selected)
        for(int i=0;i<DropSlots&&firstDrop+i<dropCount;++i)
        {
            const SMonsterDrop& drop=m_MonsterDrops[firstDrop+i];
            const int graphic=ITEM_ICON_NO(drop.iItemType,drop.iItemNo);
            if(MonsterAtlasReady(graphic))
            {
                const Box b=Item(i);
                g_DrawImpl.DrawFit(pos.x+b.x+2,pos.y+b.y+2,IMAGE_RES_ITEM,graphic,38,38,D3DCOLOR_RGBA(255,255,255,255));
            }
        }
    return true;
}

