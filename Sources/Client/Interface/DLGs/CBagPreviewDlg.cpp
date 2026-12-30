#include "stdafx.h"
#include "CBagPreviewDlg.h"

#include "../it_mgr.h"
#include "SubClass/CBagPreviewListItem.h"
#include "../Icon/CIconItem.h"
#include "../CToolTipMgr.h"
#include "../RmlUi/LunaRmlBag.h"
#include "../../CApplication.h"
#include "TCommand.h"

#include <ZListBox.h>
#include <TPane.h>
#include <TScrollBar.h>
#include <Common/io_stb.h>
#include <System/CGame.h>

CBagPreviewDlg::CBagPreviewDlg()
    : m_iBagID(0)
{
}

CBagPreviewDlg::~CBagPreviewDlg()
{
    if(m_searchCreated&&m_search.IsFocus())m_search.SetFocus(false);
}

unsigned int CBagPreviewDlg::Process(
    UINT uiMsg,
    WPARAM wParam,
    LPARAM lParam)
{
    if (!IsVision())
        return 0;

    if(m_ui.active)
    {
        LunaRmlBag::View v;
        if(LunaRmlBag::Current(v)&&LunaRmlBag::Fits(::getScreenWidth(),::getScreenHeight()))
            return ProcessModern(uiMsg,wParam,lParam);
        RestoreModern();
    }

    if (uiMsg == WM_MOUSEWHEEL)
    {
        CWinCtrl* pListCtrl =
            FindChildInPane(
                IID_PANE_REWARDS,
                IID_ZLIST_REWARDS
            );

        if (pListCtrl &&
            pListCtrl->GetControlType() == CTRL_ZLISTBOX)
        {
            POINT ptMouse;
            CGame::GetInstance().Get_MousePos(ptMouse);

            if (pListCtrl->IsInside(ptMouse.x, ptMouse.y))
            {
                CZListBox* pList =
                    (CZListBox*)pListCtrl;

                int iNewValue = pList->GetValue();

                const short nWheelDelta =
                    GET_WHEEL_DELTA_WPARAM(wParam);

                if (nWheelDelta > 0)
                {
                    --iNewValue;
                }
                else if (nWheelDelta < 0)
                {
                    ++iNewValue;
                }

                pList->SetValue(iNewValue);

                CWinCtrl* pScrollCtrl =
                    FindChildInPane(
                        IID_PANE_REWARDS,
                        IID_SCROLL_REWARDS
                    );

                if (pScrollCtrl &&
                    pScrollCtrl->GetControlType() == CTRL_SCROLLBAR)
                {
                    CTScrollBar* pScrollBar =
                        (CTScrollBar*)pScrollCtrl;

                    pScrollBar->SetValue(
                        pList->GetValue()
                    );
                }

                return uiMsg;
            }
        }
    }

    unsigned int uiProcessID =
        CTDialog::Process(uiMsg, wParam, lParam);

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

void CBagPreviewDlg::Draw()
{
    if (!IsVision())
        return;

    if(DrawModern())return;
    CTDialog::Draw();
}

void CBagPreviewDlg::Show()
{
    CTDialog::Show();
    if(!m_searchCreated)
    {
        m_searchCreated=m_search.Create(0,0,180,19,8);
        if(m_searchCreated)
        {
            m_search.SetControlID(310);
            m_search.SetLimitText(80);
            m_search.SetTextColor(0);
            m_search.CWinCtrl::Hide();
        }
    }
    LoadRewards();
}

void CBagPreviewDlg::Hide()
{
    RestoreModern();
    CTDialog::Hide();
}

void CBagPreviewDlg::SetBagID(int iBagID,int sourceItemNo)
{
    m_iBagID=iBagID;
    m_sourceItemNo=sourceItemNo;
    if(IsVision())LoadRewards();
}

int CBagPreviewDlg::GetBagID() const
{
    return m_iBagID;
}

bool CBagPreviewDlg::On_LButtonUP(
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

bool CBagPreviewDlg::On_LButtonDN(
    unsigned int uiControlID)
{
    return false;
}

CWinCtrl* CBagPreviewDlg::FindChildInPane(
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


namespace
{
    bool ValidReward(int type,int no)
    {
        if(type<ITEM_TYPE_FACE_ITEM||type>ITEM_TYPE_RIDE_PART||no<=0)return false;
        const auto* table=g_pTblSTBs[type];
        return table&&table->m_ppDATA&&no<table->m_nDataCnt&&table->m_ppDATA[no];
    }
    bool IsBagItem(int no,int bag)
    {
        return no>0&&no<g_TblUSEITEM.m_nDataCnt&&g_TblUSEITEM.m_nColCnt>28&&
            g_TblUSEITEM.m_ppDATA&&g_TblUSEITEM.m_ppDATA[no]&&USEITEM_BAG_ID(no)==bag;
    }
}
void CBagPreviewDlg::ResolveName()
{
    m_bagName="Bag Preview";
    int itemNo=m_sourceItemNo;
    if(!IsBagItem(itemNo,m_iBagID))
    {
        itemNo=0;
        // A bag table may be shared. Only infer the name when it is unique.
        if(m_iBagID>0)
            for(int i=1;i<g_TblUSEITEM.m_nDataCnt;++i)
                if(IsBagItem(i,m_iBagID))
                {
                    if(itemNo){itemNo=0;break;}itemNo=i;
                }
    }
    if(itemNo>0)
    {
        const char* name=ITEM_NAME(ITEM_TYPE_USE,itemNo);
        if(name&&*name)m_bagName=name;
    }
}

void CBagPreviewDlg::LoadRewards()
{
    using namespace LunaRmlBag;
    ResolveName();m_rewards.clear();m_icons.clear();
    if(m_iBagID>0&&m_iBagID<g_TblBAGS.m_nDataCnt&&g_TblBAGS.m_ppDATA)
        m_rewards=ReadRewards(g_TblBAGS.m_ppDATA[m_iBagID],g_TblBAGS.m_nColCnt,ValidReward,
            [](int type,int no)->const char*{return ITEM_NAME(type,no);},Fold);
    for(const auto& r:m_rewards)
    {
        tagITEM item;ZeroMemory(&item,sizeof(item));
        item.m_cType=static_cast<BYTE>(r.type);item.m_nItemNo=r.no;
        // Quantity and equipment stats share a union. Never write quantity
        // into equipment data; preview only, no real inventory mutation.
        if(item.IsEnableDupCNT())item.m_uiQuantity=r.quantity;
        else if(item.IsEquipITEM()||item.GetTYPE()==ITEM_TYPE_RIDE_PART)
        {
            item.m_nLife=MAX_ITEM_LIFE;
            item.m_cDurability=Clamp(ITEM_DURABITY(r.type,r.no),0,127);
            item.m_bIsAppraisal=1;
        }
        auto icon=std::unique_ptr<CIconItem>(new CIconItem(&item));
        icon->SetGraphicID(ITEM_ICON_NO(r.type,r.no));
        m_icons.push_back(std::move(icon));
    }
    // Keep the original list populated for clients without RmlUi.
    auto* listCtrl=FindChildInPane(IID_PANE_REWARDS,IID_ZLIST_REWARDS);
    if(listCtrl&&listCtrl->GetControlType()==CTRL_ZLISTBOX)
    {
        auto* list=static_cast<CZListBox*>(listCtrl);list->Clear();list->SetValue(0);
        for(const auto& r:m_rewards)
        {
            auto* pItem=new CBagPreviewListItem(r.type,r.no,r.quantity);
            pItem->Show();list->Add(pItem);
        }
        list->SetValue(0);
    }
    auto* scroll=FindChildInPane(IID_PANE_REWARDS,IID_SCROLL_REWARDS);
    if(scroll&&scroll->GetControlType()==CTRL_SCROLLBAR)static_cast<CTScrollBar*>(scroll)->SetValue(0);
    if(m_searchCreated){m_search.SetText("");m_search.SetFocus(false);}
    m_ui.Filter(m_rewards,"",L"");m_ui.sw=0;
}

void CBagPreviewDlg::Refilter()
{
    if(!m_searchCreated)return;
    const char* value=m_search.get_text();const std::string raw=value?value:"";
    if(raw!=m_ui.query)m_ui.Filter(m_rewards,raw,LunaRmlBag::Query(raw));
}

void CBagPreviewDlg::PositionSearch()
{
    if(!m_searchCreated)return;
    const auto b=m_ui.layout.SearchBox();const auto pos=GetPosition();
    m_search.SetWidth(b.w-16);m_search.SetHeight(19);
    m_search.SetPosition(pos.x+b.x+8,pos.y+b.y+5);
}

void CBagPreviewDlg::MoveWindow(POINT pt)
{
    CTDialog::MoveWindow(pt);
    if(m_ui.active)PositionSearch();
}

void CBagPreviewDlg::MoveModern(int x,int y)
{
    using namespace LunaRmlBag;
    const POINT off=GetOffset();
    x=Clamp(x,0,int(::getScreenWidth())-GetWidth());y=Clamp(y,0,int(::getScreenHeight())-GetHeight());
    const POINT pos=GetPosition();
    if(pos.x!=x||pos.y!=y){POINT p={x-off.x,y-off.y};MoveWindow(p);}
    else PositionSearch();
}

void CBagPreviewDlg::RestoreModern()
{
    auto& s=m_ui;if(!s.active)return;
    if(m_searchCreated){m_search.SetFocus(false);m_search.CWinCtrl::Hide();}
    s.active=false;s.ResetInput();
    const auto pos=GetPosition(),off=GetOffset();
    SetWidth(s.oldW);SetHeight(s.oldH);
    POINT p={LunaRmlBag::Clamp(pos.x,0,int(::getScreenWidth())-GetWidth())-off.x,
             LunaRmlBag::Clamp(pos.y,0,int(::getScreenHeight())-GetHeight())-off.y};
    MoveWindow(p);
}

bool CBagPreviewDlg::DrawModern()
{
    using namespace LunaRmlBag;
    auto& s=m_ui;const int sw=::getScreenWidth(),sh=::getScreenHeight();View v;
    if(!m_searchCreated||!LunaRmlBag::Ensure(sw,sh,v)){RestoreModern();return false;}
    if(v.context->GetDimensions()!=Rml::Vector2i(sw,sh))v.context->SetDimensions(Rml::Vector2i(sw,sh));
    const bool resizing=!s.active||s.sw!=sw||s.sh!=sh;
    if(!s.active)
    {
        s.oldW=GetWidth();s.oldH=GetHeight();s.active=true;
        m_search.CWinCtrl::Show();m_search.SetFocus(false);
    }
    if(resizing)
    {
        s.layout=Layout(sw,sh,int(m_rewards.size()));s.sw=sw;s.sh=sh;s.ResetInput();s.Scroll(s.first);
        SetWidth(s.layout.w);SetHeight(s.layout.h);
        const auto pos=GetPosition();
        if(!s.placed){s.placed=true;MoveModern((sw-GetWidth())/2,(sh-GetHeight())/2);}
        else MoveModern(pos.x,pos.y);
    }
    Refilter();
    Style(v,s,m_rewards,m_bagName,GetPosition(),m_search.IsFocus());
    if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,sw,sh)){RestoreModern();return false;}
    const POINT pos=GetPosition();
    for(int i=0;i<s.layout.Capacity();++i)
    {
        const int index=s.Index(i);if(index<0)continue;
        const auto b=s.layout.Icon(i);POINT p={pos.x+b.x,pos.y+b.y};
        auto& icon=m_icons[index];icon->SetPosition(p);
        // Static preview: no inventory cooldown mask, broken tint or drag.
        icon->CIcon::Draw();
    }
    if(m_search.IsFocus()||!s.query.empty())m_search.Draw();
    return true;
}

UINT CBagPreviewDlg::ProcessModern(UINT msg,WPARAM wp,LPARAM lp)
{
    using namespace LunaRmlBag;
    auto& s=m_ui;
    if(msg==WM_KEYDOWN||msg==WM_CHAR||msg==WM_KEYUP||msg==WM_SYSKEYDOWN)
    {
        if(!m_search.IsFocus())return 0;
        if(msg==WM_KEYDOWN&&wp==VK_RETURN){m_search.SetFocus(false);return msg;}
        m_search.Process(msg,wp,lp);Refilter();return msg;
    }
    switch(msg)
    {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
    default:return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))};
    if(msg==WM_MOUSEWHEEL)CGame::GetInstance().Get_MousePos(mouse);
    const auto pos=GetPosition();const int x=mouse.x-pos.x,y=mouse.y-pos.y;
    const bool inside=IsInside(mouse.x,mouse.y),drag=s.pressed==Drag||s.pressed==Thumb;
    const int hit=inside?s.Hit(x,y):None;s.hover=hit;
    if(msg==WM_MOUSEWHEEL&&inside)
    {
        s.wheel+=static_cast<short>(HIWORD(wp));const int steps=s.wheel/WHEEL_DELTA;s.wheel%=WHEEL_DELTA;
        if(steps){s.pressed=None;s.Scroll(s.first-steps);}
        return msg;
    }
    if(msg==WM_LBUTTONDOWN)
    {
        s.pressed=hit;
        if(hit!=Search)m_search.SetFocus(false);
        if(!inside)return 0;
        if(hit==Search){m_search.SetFocus(true);m_search.Process(msg,wp,lp);}
        else if(hit==Drag){s.dx=x;s.dy=y;}
        else if(hit==Thumb)s.grab=y-s.layout.ThumbBox(s.first,s.Max()).y;
        else if(hit==Track)
        {
            s.Scroll(s.first+(y<s.layout.ThumbBox(s.first,s.Max()).y?-s.layout.rows:s.layout.rows));s.pressed=None;
        }
        return msg;
    }
    if(msg==WM_MOUSEMOVE&&drag)
    {
        if(!(wp&MK_LBUTTON))s.pressed=None;
        else if(s.pressed==Drag)MoveModern(mouse.x-s.dx,mouse.y-s.dy);
        else s.Scroll(s.layout.DragRow(s.first,s.Max(),y,s.grab));
        return msg;
    }
    if(msg==WM_LBUTTONUP)
    {
        const int down=s.pressed;s.pressed=None;
        if(inside&&down==hit)
        {
            if(hit==Close){Hide();return msg;}
            if(hit==Clear){m_search.SetText("");Refilter();}
            else if(hit==Up)s.Scroll(s.first-1);
            else if(hit==Down)s.Scroll(s.first+1);
        }
        return inside||down!=None?msg:0;
    }
    return inside||drag?msg:0;
}

void CBagPreviewDlg::UpdateModern(POINT mouse)
{
    using namespace LunaRmlBag;
    auto& s=m_ui;const bool active=g_pCApp&&g_pCApp->IsActive();
    const bool held=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;
    if(!active||!held)s.pressed=None;
    if(!active)m_search.SetFocus(false);
    if(active&&s.pressed==Drag)MoveModern(mouse.x-s.dx,mouse.y-s.dy);
    else if(active&&s.pressed==Thumb)s.Scroll(s.layout.DragRow(s.first,s.Max(),mouse.y-GetPosition().y,s.grab));
    Refilter();
    s.hover=None;
    const auto* top=CTDialog::GetProcessMouseOverDialog();
    if(active&&IsInside(mouse.x,mouse.y)&&(!top||top==this))
    {
        CTDialog::SetProcessMouseOverDialog(this);CWinCtrl::SetProcessMouseOver(true);
        const auto pos=GetPosition();s.hover=s.Hit(mouse.x-pos.x,mouse.y-pos.y);
        if(s.hover>=ItemBase&&s.pressed!=Drag&&s.pressed!=Thumb)
        {
            const int index=s.Index(s.hover-ItemBase);
            if(index>=0)
            {
                CInfo tip;m_icons[index]->GetToolTip(tip,DLG_TYPE_BAG_PREVIEW,INFO_STATUS_DETAIL);
                if(!tip.IsEmpty()){POINT p={mouse.x+18,mouse.y+18};tip.SetPosition(p);CToolTipMgr::GetInstance().RegistInfo(tip);}
            }
        }
        else if(s.hover==Drag&&!held)
            CToolTipMgr::GetInstance().RegToolTip(mouse.x,mouse.y+18,m_bagName.c_str());
    }
    else if(held&&s.pressed==None)m_search.SetFocus(false);
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this))delete command;
        else if(command->IsWaitExecSucceed())Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}
void CBagPreviewDlg::Update(POINT mouse)
{
    if(!IsVision())return;
    LunaRmlBag::View v;
    if(m_ui.active&&LunaRmlBag::Fits(::getScreenWidth(),::getScreenHeight())&&LunaRmlBag::Current(v))UpdateModern(mouse);
    else{RestoreModern();CTDialog::Update(mouse);}
}
