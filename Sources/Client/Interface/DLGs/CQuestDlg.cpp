#include "stdafx.h"
#include "CQuestDlg.h"
#include "CDialogDlg.h"

#include "../../Game.h"
#include "../../Object.h"
#include "../../Network/CNetwork.h"
#include "../../Common/IO_QUEST.h"
#include "../../Util/Localizing.h"
#include "../CTDrawImpl.h"
#include "../it_MGR.h"
#include "../CToolTipMgr.h"
#include "../IO_ImageRes.h"

#include "../Command/UICommand.h"

#include "subclass/CQuestListItem.h"

#include "SplitHangul.h"
#include "ZListBox.h"
#include "TScrollBar.h"
#include "TPane.h"
#include "TListBox.h"
#include "ResourceMgr.h"
#include "TCommand.h"
#include "../../CApplication.h"
#include "../RmlUi/LunaRmlQuest.h"
#include <cmath>

namespace
{
    bool ValidQuest(int id)
    {
        return id>0 && id<g_QuestList.m_STB.m_nDataCnt &&
            g_QuestList.m_STB.m_ppDESC && g_QuestList.m_STB.m_ppDATA &&
            g_QuestList.m_STB.m_nColCnt>3;
    }
    bool ValidSlot(int slot,int id)
    {
        return g_pAVATAR && slot>=0 && slot<QUEST_PER_PLAYER &&
            ValidQuest(id) && g_pAVATAR->m_Quests.m_QUEST[slot].GetID()==id;
    }
    bool NpcDialogOpen()
    {
        CTDialog* dlg=g_itMGR.FindDlg(DLG_TYPE_DIALOG);
        return dlg && dlg->IsVision();
    }
    // Same network command as the original confirmation, with a second
    // check when the player actually presses OK.
    class CTCmdQuestAbandonChecked : public CTCmdAbandonQuest
    {
    public:
        CTCmdQuestAbandonChecked(int slot,int id):CTCmdAbandonQuest(slot,id){}
        virtual bool Exec(CTObject* pObj)
        {
            if(!ValidSlot(m_iQuestSlotIdx,m_iQuestID)||NpcDialogOpen()) return true;
            return CTCmdAbandonQuest::Exec(pObj);
        }
    };
}

const short QUEST_SLOT_WIDTH  = 40;
const short QUEST_SLOT_HEIGHT = 40;
const short QUEST_SLOT_MAX    = QUEST_ITEM_PER_QUEST;
const POINT QUEST_SLOT_POSITION[QUEST_SLOT_MAX] = { 
	{ 10,347 - 171},{ 51,347 - 171},{ 92, 347 - 171},{ 133, 347- 171},{ 174, 347 - 171},{ 211 , 347 - 171}
};



CQuestDlg::CQuestDlg()
{
	m_pSelectedQuestItem		= NULL;
	m_iPrevSelectedQuestID		= 0;
	m_bMinimize					= false;
    memset(m_iList2QuestIdx,-1,sizeof(m_iList2QuestIdx));
}

CQuestDlg::~CQuestDlg()
{
	SAFE_DELETE( m_pSelectedQuestItem );
}

unsigned int CQuestDlg::Process( UINT uiMsg,WPARAM wParam,LPARAM lParam )
{
	if( !IsVision() ) return 0;

    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady() && LunaRmlQuest::Fits(::getScreenWidth(),::getScreenHeight()))
            return RmlProcess(uiMsg,wParam,lParam);
        RmlRestore(true);
    }

	unsigned iProcID = 0;
	if( iProcID = CTDialog::Process(uiMsg,wParam,lParam)) 
	{
		switch(uiMsg)
		{
		case WM_LBUTTONUP:
			if(On_LButtonUP(iProcID))
				return uiMsg;
			break;
		case WM_LBUTTONDOWN:
			if(On_LButtonDN(iProcID))
				return uiMsg;
			break;
		}
		return uiMsg;
	}
	return 0;
}

bool CQuestDlg::On_LButtonUP( unsigned ID )
{
	switch( ID )
	{
	case IID_BTN_MINIMIZE:
		{
			Minimize();
			break;
		}
	case IID_BTN_MAXIMIZE:
		{
			Maximize();
			break;
		}
	case IID_BTN_ICONIZE:
		g_itMGR.AddDialogIcon( 	GetDialogType() );
		break;
	case IID_BTN_CLOSE:
		Hide();
		break;
    case IID_BTN_ABANDON:
        ConfirmAbandon();
        break;
	default:
		break;
	}
	return false;
}

bool CQuestDlg::On_LButtonDN( unsigned  ID )
{
	switch( ID )
	{
	case IID_ZLIST_ITEM:
		{
			UpdateQuestDescription();
			break;
		}
	default:
		break;
	}
	return true;
}

void CQuestDlg::Update( POINT ptMouse )
{
	if( !IsVision() ) return ;
    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady() && LunaRmlQuest::Fits(::getScreenWidth(),::getScreenHeight()))
        {
            RmlUpdate(ptMouse);
            return;
        }
        RmlRestore(true);
    }
	CTDialog::Update( ptMouse );
	
	if( m_pSelectedQuestItem )
		m_pSelectedQuestItem->Update( ptMouse );

	RECT rcSlot = {0,0,0,0};
	tagITEM* pItem = NULL;
	CSplitHangul Spliter;

	int iSelectQuestIdx = GetSelectQuestIdx();
	if( iSelectQuestIdx < 0 )
		return;

	///NPC 대화창이 열려있는 동안에는 포기를 할수 없다.
	CDialogDlg* pDlg = (CDialogDlg*)g_itMGR.FindDlg( DLG_TYPE_DIALOG );
	CWinCtrl* pCtrl = FindChildInPane(IID_PANE_QUESTINFO, IID_BTN_ABANDON);
	if( pDlg && pDlg->IsVision() )
	{
		if( pCtrl && pCtrl->IsVision() )
			pCtrl->SetEnable( false );
	}
	else
	{
		if( pCtrl && pCtrl->IsVision() )
			pCtrl->SetEnable( true );
	}


	///이하 툴팁 표시
	CTDialog* pTDlg = CTDialog::GetProcessMouseOverDialog();
	if( pTDlg && pTDlg != (CTDialog*)this )
			return ;

	CWinCtrl* pPaneQuestInfo = Find( IID_PANE_QUESTINFO );
	assert( pPaneQuestInfo );
	int iOffsetY = 0;
	if( pPaneQuestInfo )
		iOffsetY = pPaneQuestInfo->GetOffset().y;

	for( int i = 0 ; i < QUEST_SLOT_MAX; ++i )
	{
		rcSlot.left = m_sPosition.x + QUEST_SLOT_POSITION[i].x;
		rcSlot.top  = m_sPosition.y + QUEST_SLOT_POSITION[i].y + iOffsetY;
		rcSlot.right  = rcSlot.left + QUEST_SLOT_WIDTH;
		rcSlot.bottom = rcSlot.top  + QUEST_SLOT_HEIGHT;
		if( PtInRect(&rcSlot, ptMouse ))
		{
			pItem = g_pAVATAR->m_Quests.m_QUEST[iSelectQuestIdx].GetSlotITEM( i );
			if( pItem && !pItem->IsEmpty() && pItem->IsValidITEM() )
			{
				CInfo Info;
				Info.Clear();

				POINT ptTemp = ptMouse;
				ptTemp.x += 30;
				Info.SetPosition( ptTemp );
				Info.AddString( ITEM_NAME( pItem->GetTYPE(), pItem->GetItemNO() ));
				
				Spliter.Clear();
				Spliter.DoSplit( (char*)ITEM_DESC( pItem->GetTYPE(), pItem->GetItemNO()), 30 ,CLocalizing::GetSingleton().GetCurrentCodePageNO());
				for( int k = 0; k < Spliter.GetLineCount() ; ++k )
					Info.AddString( Spliter.GetString( k ) );

				
				CToolTipMgr::GetInstance().RegistInfo( Info );
				return;
			}
		}
	}

	//WINCTRL_LIST_ITOR iter;
	//for( iter = m_listChild.begin(); iter != m_listChild.end(); ++iter)
	//{
	//	pCtrl = *iter;
	//	if( pCtrl->GetControlType() == CTRL_IMAGE )
	//		continue;

	//	if( pCtrl->IsInside(ptMouse.x, ptMouse.y ) )
	//	{
	//		CToolTipMgr::GetInstance().RegUIInfo( (short)ptMouse.x, (short)ptMouse.y, GetDialogType(), pCtrl->GetControlID());
	//		break;
	//	}
	//}
}

void CQuestDlg::Draw()
{
	if( !IsVision() ) return ;
    if(RmlDraw()) return;
	CTDialog::Draw();
	if( m_pSelectedQuestItem )
		m_pSelectedQuestItem->Draw();
	DrawItems();
}

void CQuestDlg::UpdateQuestDescription()
{

	CWinCtrl* pAbandonBtn = FindChildInPane(IID_PANE_QUESTINFO, IID_BTN_ABANDON );
	assert( pAbandonBtn );
	if( pAbandonBtn == NULL ) return;

	CWinCtrl* pCtrl = FindChildInPane(IID_PANE_QUESTINFO, IID_LIST_QUESTINFO );
	if( pCtrl == NULL || pCtrl->GetControlType() != CTRL_LISTBOX )
	{
		LogString( LOG_DEBUG,"Not Found ListBox : CQuestDlg::SetQuestDescption() \n");
		pAbandonBtn->Hide();
		return;
	}
	CTListBox* pList = (CTListBox*)pCtrl;
	pList->ClearText();
	if( m_pSelectedQuestItem )
		SAFE_DELETE( m_pSelectedQuestItem );


	int iSelectQuestIdx = GetSelectQuestIdx();
	if( iSelectQuestIdx < 0 )
	{
		pAbandonBtn->Hide();
		return;
	}

	int iQuestID      = g_pAVATAR->m_Quests.m_QUEST[iSelectQuestIdx].GetID();

	if( !ValidQuest(iQuestID) )
	{
		pAbandonBtn->Hide();
		return;
	}
	
	const char* description=QUEST_DESC(iQuestID);
    if(description) pList->AppendText(description,D3DCOLOR_RGBA(255,255,255,255));
	pList->SetValue( 0 );

	m_iPrevSelectedQuestID = iQuestID;
	m_pSelectedQuestItem = new CQuestListItem( iQuestID );
	
	if( CWinCtrl* pPaneCtrl = Find( IID_PANE_QUESTINFO ) )
		m_pSelectedQuestItem->SetOffset( 15, pPaneCtrl->GetOffset().y + 34 );

	m_pSelectedQuestItem->MoveWindow( m_sPosition );
	pAbandonBtn->Show();
}

void CQuestDlg::Show() 
{
    m_rmlLastWarning.clear();
	CTDialog::Show();
    LunaRmlQuest::View view;
    if(g_pAVATAR && LunaRmlQuest::Ensure(::getScreenWidth(),::getScreenHeight(),view) && RmlApply())
        return;

	CWinCtrl* pCtrl;
	if( m_bMinimize )
	{
		if( pCtrl = FindChildInPane( IID_PANE_QUESTLIST, IID_BTN_MINIMIZE ) )
			pCtrl->Hide();
	}
	else
	{
		if( pCtrl = FindChildInPane( IID_PANE_QUESTLIST, IID_BTN_MAXIMIZE ) )
			pCtrl->Hide();
	}


	if( m_pSelectedQuestItem )
		m_pSelectedQuestItem->Show();

	UpdateQuestList();
}
void CQuestDlg::UpdateQuestList()
{
    if(m_rmlActive) { RmlSync(); return; }
	CWinCtrl* pCtrl = FindChildInPane( IID_PANE_QUESTLIST, IID_ZLIST_QUEST );
	if( pCtrl == NULL )
	{
		LogString( LOG_DEBUG,"Not Found ListBox : CQuestDlg::SetQuestDescption() \n");
		return;
	}

	CZListBox* pList = (CZListBox*)pCtrl;
	pList->Clear();
	memset( m_iList2QuestIdx , -1 ,sizeof( m_iList2QuestIdx ) );
	CQuestListItem* pItem = NULL;
	int iQuestIdx	= 0;
	int iSelectItemIndex = -1;
	int iCount		= 0;
	for( int i = 0; g_pAVATAR && i < QUEST_PER_PLAYER; ++i )
	{
        iQuestIdx=g_pAVATAR->m_Quests.m_QUEST[i].GetID();
		if( ValidQuest(iQuestIdx) )
		{
			pItem = new CQuestListItem( iQuestIdx );
			pItem->SetControlID( IID_ZLIST_ITEM );
			pItem->Show();
			pList->Add( pItem );
			m_iList2QuestIdx[ iCount ] = i;
			if( m_iPrevSelectedQuestID && m_iPrevSelectedQuestID == iQuestIdx )
				iSelectItemIndex = iCount;
			iCount++;
		}
	}

	///이전 선택되어진 QuestIndex가 리스트에 없다면 맨 밑에 있는 퀘스트로 이동
	if( iSelectItemIndex == -1 )
		iSelectItemIndex = pList->GetSize() - 1;

	if( pList->GetSize() )///1개 이상 등록된 Quest가 있을때만
	{
		///스크롤바와 리스트를 힘께 이동시키기 위해서
		pCtrl = FindChildInPane( IID_PANE_QUESTLIST, IID_ZLIST_SCROLLBAR );
		if( pCtrl && pCtrl->GetControlType() == CTRL_SCROLLBAR )
		{
			CTScrollBar* pScrollBar = (CTScrollBar*)pCtrl;
			pScrollBar->SetValue( iSelectItemIndex );
		}
		pList->SetSelected( iSelectItemIndex );
	}
	UpdateQuestDescription();
}
void CQuestDlg::DrawItems()
{
	CTDrawImpl* pDrawObj = g_itMGR.GetDrawImplPtr();

	POINT ptDlg = GetPosition();
	tagITEM* pItem = NULL;
	POINT ptDraw = {0,0};
	int iItemNo = 0;

	int iSelectQuestIdx = GetSelectQuestIdx();
	if( iSelectQuestIdx < 0 )
		return;


	CWinCtrl* pPaneQuestInfo = Find( IID_PANE_QUESTINFO );
	assert( pPaneQuestInfo );
	int iOffsetY = 0;
	if( pPaneQuestInfo )
		iOffsetY = pPaneQuestInfo->GetOffset().y;

	for( int i = 0 ; i < QUEST_SLOT_MAX; ++i )
	{
		pItem = g_pAVATAR->m_Quests.m_QUEST[iSelectQuestIdx].GetSlotITEM( i );
		if( pItem && !pItem->IsEmpty() && pItem->IsValidITEM() )
		{
			ptDraw.x = ptDlg.x + QUEST_SLOT_POSITION[i].x;
			ptDraw.y = ptDlg.y + QUEST_SLOT_POSITION[i].y + iOffsetY ;

			iItemNo = ITEM_ICON_NO( pItem->GetTYPE(), pItem->GetItemNO() );
			pDrawObj->Draw( ptDraw.x ,ptDraw.y ,IMAGE_RES_ITEM, iItemNo );
			if( pItem->IsEnableDupCNT() )
			{
				int iImageIndex =  CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI,"ID_BLACK_PANEL");
				char szCount[32]= {0};
				itoa( pItem->GetQuantity(), szCount, 10 );

				HNODE hFont = g_GameDATA.m_hFONT[ FONT_NORMAL ];
				SIZE size = getFontTextExtent (  hFont, szCount );
				int iWidth = (int)size.cx+4;		
				g_DrawImpl.Draw( (int)ptDraw.x , (int)ptDraw.y, iWidth , IMAGE_RES_UI, iImageIndex ,D3DCOLOR_ARGB(128,255,255,255));
				drawFont( hFont, true, 2, 2 ,g_dwYELLOW, szCount );
			}
		}
	}

	if( QUEST_TIME_LIMIT(g_pAVATAR->m_Quests.m_QUEST[iSelectQuestIdx].GetID())>0 &&
        g_pAVATAR->m_Quests.m_QUEST[iSelectQuestIdx].GetExpirationTIME() )
	{
		D3DXMATRIX mat;	
		D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
		::setTransformSprite( mat );
		RECT rc = { 38,392 - 171 + iOffsetY, 135, 412 - 171 + iOffsetY };
		if( g_pAVATAR->m_Quests.m_QUEST[iSelectQuestIdx].GetRemainTIME() > 0 )
		{
			drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rc, g_dwWHITE, DT_LEFT, 
				CStr::Printf("%d%s %d%s", 
				g_pAVATAR->m_Quests.m_QUEST[iSelectQuestIdx].GetRemainTIME() / 6 ,
				STR_MINUTE, 
				g_pAVATAR->m_Quests.m_QUEST[iSelectQuestIdx].GetRemainTIME() % 6 * 10 ,
				STR_SECOND )
			);
		}
		else
		{
			drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, (int)rc.left, (int)rc.top, g_dwWHITE, STR_TIMEOUT );
		}
	}
	

}

int  CQuestDlg::GetSelectQuestIdx()
{
    if(m_rmlActive)
        return ValidSlot(m_roster.selectedSlot,m_roster.selectedID)?m_roster.selectedSlot:-1;
    if(!g_pAVATAR) return -1;
	CWinCtrl* pCtrl = FindChildInPane(IID_PANE_QUESTLIST, IID_ZLIST_QUEST );
	if( pCtrl == NULL )
		return -1;

	CZListBox* pList = (CZListBox*)pCtrl;
	int iListIdx = pList->GetSelectedItemIndex();

	if( iListIdx < 0 || iListIdx >= QUEST_PER_PLAYER )
		return -1;

	const int slot=m_iList2QuestIdx[iListIdx];
    if(slot<0||slot>=QUEST_PER_PLAYER) return -1;
    return ValidQuest(g_pAVATAR->m_Quests.m_QUEST[slot].GetID())?slot:-1;
}

void CQuestDlg::MoveWindow( POINT pt )
{
	CTDialog::MoveWindow( pt );

	if( m_pSelectedQuestItem )
		m_pSelectedQuestItem->MoveWindow( pt );
}
void CQuestDlg::Hide()
{
    RmlRestore(false);
	CTDialog::Hide();
	if( m_pSelectedQuestItem )
		m_pSelectedQuestItem->Hide();

	// 홍근.	
	ActiveListBoxMoveBegin();
}

CWinCtrl* CQuestDlg::FindChildInPane( unsigned uiPaneID, unsigned uiChildID )
{
	CWinCtrl* pCtrl = Find( uiPaneID );
	if( pCtrl && pCtrl->GetControlType() == CTRL_PANE )
	{
		CTPane* pPane = (CTPane*)pCtrl;
		return pPane->FindChild( uiChildID );
	}
	return NULL;
}

void CQuestDlg::Minimize()
{
	CWinCtrl* pCtrl = NULL;
	
	m_bMinimize = true;

	if( pCtrl = FindChildInPane( IID_PANE_QUESTLIST, IID_BTN_MINIMIZE ) )
		pCtrl->Hide();

	if( pCtrl = FindChildInPane( IID_PANE_QUESTLIST, IID_BTN_MAXIMIZE ) )
		pCtrl->Show();


	if( pCtrl = Find( IID_PANE_QUESTINFO ) )
	{
		pCtrl->SetOffset( 0, 56 );
		SetHeight( pCtrl->GetHeight() + 56 );
		if( m_pSelectedQuestItem )
			m_pSelectedQuestItem->SetOffset( 15, pCtrl->GetOffset().y + 34 );

	}

	MoveWindow( m_sPosition );
}

void CQuestDlg::Maximize()
{
	CWinCtrl* pCtrl = NULL;

	m_bMinimize = false;

	if( pCtrl = FindChildInPane( IID_PANE_QUESTLIST, IID_BTN_MINIMIZE ) )
		pCtrl->Show();

	if( pCtrl = FindChildInPane( IID_PANE_QUESTLIST, IID_BTN_MAXIMIZE ) )
		pCtrl->Hide();

	if( pCtrl = Find( IID_PANE_QUESTINFO ) )
	{
		pCtrl->SetOffset( 0, 171 );
		SetHeight( pCtrl->GetHeight() + 171 );
		if( m_pSelectedQuestItem )
			m_pSelectedQuestItem->SetOffset( 15, pCtrl->GetOffset().y + 34 );
	}

	MoveWindow( m_sPosition );
}

//*-------------------------------------------------------------------------------------*/
/// 홍근
/// @brief 현재 활성화된(선택된탭) 리스트박스를 시작으로 이동시킨다
//*-------------------------------------------------------------------------------------*/
void CQuestDlg::ActiveListBoxMoveBegin()
{

#ifdef _WORK

	CWinCtrl* pCtrl = Find( IID_ZLIST_QUEST );
	if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
	{
		CTListBox* pListBox = (CTListBox*)pCtrl;
		pListBox->SetValue( 0 );

		pCtrl = Find( IID_ZLIST_SCROLLBAR );
		if( pCtrl && pCtrl->GetControlType() == CTRL_SCROLLBAR )
		{
			CTScrollBar* pScrollBar = (CTScrollBar*)pCtrl;
			pScrollBar->SetValue( 0 );
		}
	}

#endif
}
// ==========================================================================
// LunaROSE RmlUi quest journal: no legacy XML children are drawn or receive
// mouse input while RML is active, including the old scrollbar/gauge sprites.
// ==========================================================================
namespace
{
    int QuestIcon(int id) { return ValidQuest(id)?QUEST_ICON(id):0; }

    bool AtlasReady(int module,int graphic)
    {
        if(graphic<0) return false;
        CImageRes* res=CImageResManager::GetSingleton().GetImageRes(module);
        if(!res||graphic>=res->GetSpriteCount()) return false;
        stTexture* texture=res->GetTexture(graphic);
        stSprite* sprite=res->GetSprite(graphic);
        return texture&&texture->m_Texture&&sprite&&
            sprite->m_Rect.right>sprite->m_Rect.left&&sprite->m_Rect.bottom>sprite->m_Rect.top;
    }
    void DrawAtlas(int module,int graphic,int x,int y,int w,int h)
    {
        if(AtlasReady(module,graphic))
            g_DrawImpl.DrawFit(x,y,module,graphic,w,h,D3DCOLOR_RGBA(255,255,255,255));
    }
    std::string QuestName(int id)
    {
        if(!ValidQuest(id)) return {};
        auto name=LunaRmlQuest::Escape(QUEST_NAME(id));
        if(name.empty()) name="Quest #"+std::to_string(id);
        return name;
    }
    bool ItemValid(tagITEM* item)
    { return item&&!item->IsEmpty()&&item->IsValidITEM(); }
    int ItemGraphic(tagITEM* item)
    { return ItemValid(item)?ITEM_ICON_NO(item->GetTYPE(),item->GetItemNO()):-1; }

    void ScrollUI(const LunaRmlQuest::View& v,const char* up,const char* down,
        const char* track,const char* thumb,LunaRmlQuest::Box upBox,
        LunaRmlQuest::Box downBox,LunaRmlQuest::Box trackBox,int cur,
        int maximum,int visible,int upHit,int downHit,int trackHit,int hover,int pressed)
    {
        using namespace LunaRmlQuest;
        Button(v.Get(up),upBox,upHit,hover,pressed,false,cur>0);
        Button(v.Get(down),downBox,downHit,hover,pressed,false,cur<maximum);
        Place(v.Get(track),trackBox,1);
        Place(v.Get(thumb),Thumb(trackBox,cur,maximum,visible),1);
        v.Get(thumb)->SetClass("is-hover",maximum>0&&(hover==trackHit||pressed==trackHit));
        Show(v.Get(thumb),maximum>0);
    }
}

void CQuestDlg::ConfirmAbandon()
{
    if(!g_pAVATAR || NpcDialogOpen()) return;
    const int slot=GetSelectQuestIdx();
    if(slot<0) return;
    const int id=g_pAVATAR->m_Quests.m_QUEST[slot].GetID();
    if(!ValidSlot(slot,id)) return;
    const char* name=QUEST_NAME(id);
    const std::string fallback="Quest #"+std::to_string(id);
    if(!name||!*name) name=fallback.c_str();
    CTCmdQuestAbandonChecked* command=new CTCmdQuestAbandonChecked(slot,id);
    g_itMGR.OpenMsgBox(CStr::Printf(F_STR_QUERY_ABANDON_QUEST,name),
        CMsgBox::BT_OK|CMsgBox::BT_CANCEL,true,0,command,NULL);
}

void CQuestDlg::RmlResetDetail()
{
    m_detailScroll=m_detailMax=0;
    m_detailVisible=1;
    m_detailReset=true;
    m_detailWheel=0;
}

void CQuestDlg::RmlSync()
{
    if(m_rosterOwner!=g_pAVATAR)
    {
        m_roster=LunaRmlQuest::Roster();
        m_rosterOwner=g_pAVATAR;
        m_roster.selectedID=m_iPrevSelectedQuestID;
        RmlResetDetail();
        m_pressed=LunaRmlQuest::None;
    }
    std::vector<LunaRmlQuest::Entry> entries;
    if(g_pAVATAR)
    {
        for(int i=0;i<QUEST_PER_PLAYER;++i)
        {
            const int id=g_pAVATAR->m_Quests.m_QUEST[i].GetID();
            if(ValidQuest(id)) entries.push_back({i,id});
        }
    }
    if(m_roster.Sync(entries))
    {
        RmlResetDetail();
        m_hover=LunaRmlQuest::None;
    }
    m_iPrevSelectedQuestID=m_roster.selectedID;
}

void CQuestDlg::RmlMove(int x,int y)
{
    using namespace LunaRmlQuest;
    const POINT offset=GetOffset();
    POINT parent={Clamp(x,0,::getScreenWidth()>Width?::getScreenWidth()-Width:0)-offset.x,
        Clamp(y,0,::getScreenHeight()>Height?::getScreenHeight()-Height:0)-offset.y};
    CTDialog::MoveWindow(parent);
}

bool CQuestDlg::RmlApply()
{
    using namespace LunaRmlQuest;
    if(!g_pAVATAR) return false;
    if(!m_rmlActive)
    {
        m_oldWidth=GetWidth();m_oldHeight=GetHeight();
        SetWidth(Width);SetHeight(Height);
        m_rmlActive=true;
        m_pressed=m_hover=None;
        m_listWheel=0;
        if(m_iPrevSelectedQuestID!=m_roster.selectedID)
        { m_roster.selectedSlot=-1;m_roster.selectedID=m_iPrevSelectedQuestID; }
        RmlResetDetail();
    }
    const POINT pos=GetPosition();
    if(pos.x<0||pos.y<0||pos.x+Width>::getScreenWidth()||pos.y+Height>::getScreenHeight())
        RmlMove(pos.x,pos.y);
    RmlSync();
    return true;
}

void CQuestDlg::RmlRestore(bool rebuild)
{
    using namespace LunaRmlQuest;
    if(!m_rmlActive) return;
    const POINT pos=GetPosition(),offset=GetOffset();
    SetWidth(m_oldWidth);SetHeight(m_oldHeight);
    m_rmlActive=false;
    m_hover=m_pressed=None;
    POINT parent={pos.x-offset.x,pos.y-offset.y};MoveWindow(parent);
    if(rebuild) UpdateQuestList();
}

bool CQuestDlg::RmlDraw()
{
    using namespace LunaRmlQuest;
    View v;
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    if(!g_pAVATAR)
    {
        RmlRestore(true);
        return false;
    }
    if(!LunaRmlQuest::Ensure(sw,sh,v)||!RmlApply())
    {
        RmlRestore(true);
        ReportRmlFailure();
        return false;
    }
    const POINT pos=GetPosition();
    Px(v.Get("panel"),"left",pos.x);Px(v.Get("panel"),"top",pos.y);
    Button(v.Get("close"),CloseBox,Close,m_hover,m_pressed);
    const int count=(int)m_roster.entries.size(),last=Last(count);
    Text(v.Get("total"),std::to_string(count)+" / "+std::to_string(QUEST_PER_PLAYER));
    ScrollUI(v,"list_up","list_down","list_track","list_thumb",ListUp,ListDown,ListTrack,
        m_roster.offset,last,Rows,ScrollUp,ScrollDown,ScrollList,m_hover,m_pressed);

    // Empty rows aren't drawn at all. The legacy list and its extra
    // floating scrollbar cannot leak into this RML frame.
    for(int row=0;row<Rows;++row)
    {
        const Entry* e=m_roster.AtRow(row);
        auto* bg=v.Get(Id("row_",row));auto* name=v.Get(Id("name_",row));
        auto* frame=v.Get(Id("icon_",row));
        const Box box=Row(row);
        LunaRmlQuest::Show(bg,e!=nullptr);LunaRmlQuest::Show(name,e!=nullptr);
        const int icon=e?QuestIcon(e->id):0;
        const bool hasIcon=icon>0&&AtlasReady(IMAGE_RES_STATE_ICON,icon);
        LunaRmlQuest::Show(frame,hasIcon);
        if(!e) continue;
        const bool selected=e->slot==m_roster.selectedSlot&&e->id==m_roster.selectedID;
        Place(bg,box,1);
        bg->SetClass("is-selected",selected);
        bg->SetClass("is-hover",m_hover==RowFirst+row);
        if(hasIcon) Place(frame,{box.x+5,box.y+6,28,28},1);
        Place(name,{box.x+(hasIcon?40:9),box.y+3,box.w-(hasIcon?45:15),34});
        name->SetClass("is-selected",selected);
        Text(name,QuestName(e->id));
    }

    const int slot=GetSelectQuestIdx();
    CQUEST* quest=slot>=0?&g_pAVATAR->m_Quests.m_QUEST[slot]:nullptr;
    const bool selected=quest!=nullptr;
    LunaRmlQuest::Show(v.Get("empty"),!selected);
    for(const char* id:{"quest_title","detail","item_label","timer","give_up"})
        LunaRmlQuest::Show(v.Get(id),selected);
    for(const char* id:{"detail_up","detail_down","detail_track","detail_thumb"})
        LunaRmlQuest::Show(v.Get(id),selected);

    if(selected)
    {
        const int id=quest->GetID();
        Text(v.Get("quest_title"),QuestName(id));
        Place(v.Get("detail"),Desc,1);
        const auto description=Description(QUEST_DESC(id));
        const Rml::String markup=description.empty()?"No description available.":description;
        auto* desc=v.Get("quest_description");auto* view=v.Get("detail");
        const bool changed=!desc->GetAttribute("data-lr-text")||
            desc->GetAttribute<Rml::String>("data-lr-text","")!=markup;
        Text(desc,markup);
        if(changed||m_detailReset)
        {
            // Measure the actual laid-out RML content (including wrapping)
            // before calculating the manual scrollbar. Nothing is guessed
            // from text length or drawn outside the viewport.
            if(v.context->GetDimensions()!=Rml::Vector2i(sw,sh))
                v.context->SetDimensions(Rml::Vector2i(sw,sh));
            v.context->Update();
            m_detailVisible=Clamp(int(view->GetClientHeight()),1,Desc.h);
            const float overflow=view->GetScrollHeight()-view->GetClientHeight();
            m_detailMax=overflow>0?static_cast<int>(std::ceil(overflow)):0;
            if(m_detailReset) m_detailScroll=0;
            m_detailReset=false;
        }
        m_detailScroll=Clamp(m_detailScroll,0,m_detailMax);
        view->SetScrollTop(static_cast<float>(m_detailScroll));
        ScrollUI(v,"detail_up","detail_down","detail_track","detail_thumb",
            DetailUp,DetailDown,DetailTrack,m_detailScroll,m_detailMax,m_detailVisible,
            ScrollDetailUp,ScrollDetailDown,ScrollDetail,m_hover,m_pressed);
    }
    else
    {
        RmlResetDetail();
        Text(v.Get("quest_title"),"");Text(v.Get("quest_description"),"");
    }

    for(int i=0;i<ItemSlots;++i)
    {
        auto* frame=v.Get(Id("slot_",i));auto* qty=v.Get(Id("quantity_",i));
        const Box b=Item(i);
        tagITEM* item=quest?quest->GetSlotITEM(i):nullptr;
        const bool valid=ItemValid(item);
        LunaRmlQuest::Show(frame,selected);
        LunaRmlQuest::Show(qty,valid&&item->IsEnableDupCNT());
        Place(frame,b,1);
        Place(qty,{b.x+2,b.y+39,b.w-4,14});
        frame->SetClass("has-item",valid);
        frame->SetClass("is-hover",valid&&m_hover==ItemFirst+i);
        Text(qty,valid&&item->IsEnableDupCNT()?std::to_string(item->GetQuantity()):"");
    }

    // QUEST_TIME_LIMIT is in world ticks, six ticks per minute. A
    // percentage/countdown is only shown for a genuinely timed quest.
    const int rawLimit=quest?QUEST_TIME_LIMIT(quest->GetID()):0;
    const bool timed=quest&&rawLimit>0&&quest->GetExpirationTIME()!=0;
    unsigned remaining=timed?quest->GetRemainTIME():0;
    LunaRmlQuest::Show(v.Get("timer_track"),timed);
    LunaRmlQuest::Show(v.Get("timer_fill"),timed&&remaining>0);
    if(selected)
    {
        std::string time="No time limit";
        if(timed)
            time=remaining?"Time remaining: "+std::to_string(remaining/6)+"m "+
                std::to_string((remaining%6)*10)+"s":"Time expired";
        Text(v.Get("timer"),time);
        v.Get("timer")->SetClass("expired",timed&&!remaining);
        Px(v.Get("timer_fill"),"width",TimerWidth(remaining,timed?static_cast<unsigned>(rawLimit):0,263));
    }
    Button(v.Get("give_up"),GiveUp,Abandon,m_hover,m_pressed,false,selected&&!NpcDialogOpen());

    // Render within the existing DX9 sprite/scene, then draw native quest
    // atlas icons into the matching RML slots. No second beginScene.
    if(!::flushSprite())
    {
        LunaRmlQuest::SetError("DX9 sprite flush failed.");
        RmlRestore(true);ReportRmlFailure();return false;
    }
    if(!LunaRmlDx9::RenderContext(v.context,sw,sh))
    {
        LunaRmlQuest::SetError("DX9 quest render failed.");
        RmlRestore(true);ReportRmlFailure();return false;
    }
    LunaRmlQuest::SetError("");
    m_rmlLastWarning.clear();
    for(int row=0;row<Rows;++row)
        if(const Entry* e=m_roster.AtRow(row))
        {
            const int icon=QuestIcon(e->id);
            if(icon>0)
            {
                const Box b=Row(row);
                DrawAtlas(IMAGE_RES_STATE_ICON,icon,pos.x+b.x+8,pos.y+b.y+9,22,22);
            }
        }
    if(quest)
        for(int i=0;i<ItemSlots;++i)
        {
            const Box b=Item(i);
            const int icon=ItemGraphic(quest->GetSlotITEM(i));
            if(icon>=0) DrawAtlas(IMAGE_RES_ITEM,icon,pos.x+b.x+(b.w-36)/2,pos.y+b.y+3,36,36);
        }
    return true;
}

int CQuestDlg::RmlHit(POINT mouse)
{
    using namespace LunaRmlQuest;
    const POINT pos=GetPosition();
    const int hit=Action(mouse.x-pos.x,mouse.y-pos.y);
    if(hit>=RowFirst&&hit<RowFirst+Rows&&!m_roster.AtRow(hit-RowFirst)) return None;
    const int slot=GetSelectQuestIdx();
    if(hit==Abandon&&(slot<0||NpcDialogOpen())) return None;
    if(hit>=ItemFirst&&hit<ItemFirst+ItemSlots &&
        (slot<0||!ItemValid(g_pAVATAR->m_Quests.m_QUEST[slot].GetSlotITEM(hit-ItemFirst))))
        return None;
    if(hit>=ScrollDetailUp&&hit<=ScrollDetail&&slot<0) return None;
    return hit;
}

void CQuestDlg::RmlDragScroll(int y)
{
    using namespace LunaRmlQuest;
    if(m_pressed==ScrollList)
    {
        const int max=Last((int)m_roster.entries.size());
        const Box thumb=Thumb(ListTrack,m_roster.offset,max,Rows);
        m_roster.Scroll(DragValue(ListTrack,thumb,y,m_scrollGrab,max));
    }
    else if(m_pressed==ScrollDetail)
    {
        const Box thumb=Thumb(DetailTrack,m_detailScroll,m_detailMax,m_detailVisible);
        m_detailScroll=DragValue(DetailTrack,thumb,y,m_scrollGrab,m_detailMax);
    }
}

unsigned CQuestDlg::RmlProcess(UINT msg,WPARAM wParam,LPARAM lParam)
{
    using namespace LunaRmlQuest;
    switch(msg)
    {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
    default:return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lParam)),static_cast<short>(HIWORD(lParam))};
    if(msg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse))) return 0;
    RmlSync();
    const bool inside=IsInside(mouse.x,mouse.y);
    const bool captured=m_pressed==Drag||m_pressed==ScrollList||m_pressed==ScrollDetail;
    if(!inside&&!captured)
    { if(msg==WM_LBUTTONUP) m_pressed=None;return 0; }
    const POINT pos=GetPosition();
    const int x=mouse.x-pos.x,y=mouse.y-pos.y;
    const int hit=inside?RmlHit(mouse):None;
    m_hover=hit;
    if(msg==WM_MOUSEWHEEL&&inside)
    {
        const int delta=static_cast<short>(HIWORD(wParam));
        if(Inside(ListArea,x,y))
        {
            m_listWheel+=delta;const int steps=m_listWheel/WHEEL_DELTA;
            m_listWheel%=WHEEL_DELTA;
            if(steps) m_roster.Scroll(m_roster.offset-steps);
        }
        else if(Inside(Desc,x,y)||Inside(DetailTrack,x,y))
        {
            m_detailWheel+=delta;const int steps=m_detailWheel/WHEEL_DELTA;
            m_detailWheel%=WHEEL_DELTA;
            if(steps) m_detailScroll=Clamp(m_detailScroll-steps*57,0,m_detailMax);
        }
    }
    else if(msg==WM_LBUTTONDOWN&&inside)
    {
        m_pressed=hit;m_pressedQuestSlot=-1;m_pressedQuestID=0;
        if(hit==Drag) m_dragOffset={x,y};
        else if(hit==ScrollList||hit==ScrollDetail)
        {
            const bool list=hit==ScrollList;
            const int max=list?Last((int)m_roster.entries.size()):m_detailMax;
            if(max>0)
            {
                const Box track=list?ListTrack:DetailTrack;
                const Box thumb=Thumb(track,list?m_roster.offset:m_detailScroll,max,list?Rows:m_detailVisible);
                m_scrollGrab=Inside(thumb,x,y)?y-thumb.y:thumb.h/2;
                RmlDragScroll(y);
            }
            else m_pressed=None;
        }
        else if(hit>=RowFirst&&hit<RowFirst+Rows)
        {
            if(const Entry* e=m_roster.AtRow(hit-RowFirst))
            { m_pressedQuestSlot=e->slot;m_pressedQuestID=e->id; }
        }
        else if(hit==Abandon)
        { m_pressedQuestSlot=m_roster.selectedSlot;m_pressedQuestID=m_roster.selectedID; }
    }
    else if(msg==WM_MOUSEMOVE&&captured)
    {
        if(m_pressed==Drag) RmlMove(mouse.x-m_dragOffset.x,mouse.y-m_dragOffset.y);
        else RmlDragScroll(y);
    }
    else if(msg==WM_LBUTTONUP)
    {
        const int pressed=m_pressed;m_pressed=None;
        if(hit==pressed)
        {
            if(hit==Close) Hide();
            else if(hit==ScrollUp) m_roster.Scroll(m_roster.offset-1);
            else if(hit==ScrollDown) m_roster.Scroll(m_roster.offset+1);
            else if(hit==ScrollDetailUp) m_detailScroll=Clamp(m_detailScroll-57,0,m_detailMax);
            else if(hit==ScrollDetailDown) m_detailScroll=Clamp(m_detailScroll+57,0,m_detailMax);
            else if(hit==Abandon&&m_pressedQuestSlot==m_roster.selectedSlot&&
                m_pressedQuestID==m_roster.selectedID) ConfirmAbandon();
            else if(hit>=RowFirst&&hit<RowFirst+Rows)
            {
                if(const Entry* e=m_roster.AtRow(hit-RowFirst))
                    if(e->slot==m_pressedQuestSlot&&e->id==m_pressedQuestID &&
                        m_roster.Select(m_roster.offset+hit-RowFirst))
                    { m_iPrevSelectedQuestID=m_roster.selectedID;RmlResetDetail(); }
            }
        }
        m_pressedQuestSlot=-1;m_pressedQuestID=0;
    }
    return msg;
}

void CQuestDlg::RmlUpdate(POINT mouse)
{
    using namespace LunaRmlQuest;
    RmlSync();
    const bool active=g_pCApp&&g_pCApp->IsActive();
    if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000)) m_pressed=None;
    if(active&&m_pressed==Drag) RmlMove(mouse.x-m_dragOffset.x,mouse.y-m_dragOffset.y);
    if(active&&(m_pressed==ScrollList||m_pressed==ScrollDetail))
        RmlDragScroll(mouse.y-GetPosition().y);
    const CTDialog* top=CTDialog::GetProcessMouseOverDialog();
    m_hover=None;
    if(active&&IsInside(mouse.x,mouse.y)&&(!top||top==this))
    {
        CTDialog::SetProcessMouseOverDialog(this);CWinCtrl::SetProcessMouseOver(true);
        m_hover=RmlHit(mouse);
        CInfo info;info.Clear();
        if(m_hover>=RowFirst&&m_hover<RowFirst+Rows)
        {
            if(const Entry* e=m_roster.AtRow(m_hover-RowFirst))
            {
                auto* ctx=Rml::GetContext(LunaRmlQuest::ContextName());
                auto* doc=ctx?ctx->GetDocument(0):nullptr;
                auto* label=doc?doc->GetElementById(Id("name_",m_hover-RowFirst)):nullptr;
                const char* name=QUEST_NAME(e->id);
                if(name&&*name&&label&&
                    (label->GetScrollHeight()>label->GetClientHeight()+1.0f||
                     label->GetScrollWidth()>label->GetClientWidth()+1.0f))
                    info.AddString(name);
            }
        }
        else if(m_hover>=ItemFirst&&m_hover<ItemFirst+ItemSlots)
        {
            const int slot=GetSelectQuestIdx();
            if(slot>=0)
            {
                tagITEM* item=g_pAVATAR->m_Quests.m_QUEST[slot].GetSlotITEM(m_hover-ItemFirst);
                if(ItemValid(item))
                {
                    const char* name=ITEM_NAME(item->GetTYPE(),item->GetItemNO());
                    const char* desc=ITEM_DESC(item->GetTYPE(),item->GetItemNO());
                    if(name&&*name) info.AddString(name);
                    if(item->IsEnableDupCNT())
                    {
                        const std::string qty="Quantity: "+std::to_string(item->GetQuantity());
                        info.AddString(qty.c_str());
                    }
                    if(desc&&*desc) info.AddDescription(desc);
                }
            }
        }
        if(!info.IsEmpty())
        { mouse.x+=20;info.SetPosition(mouse);CToolTipMgr::GetInstance().RegistInfo(info); }
    }
    // Keep the dialog's engine-owned command queue running.
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this)) delete command;
        else if(command->IsWaitExecSucceed()) Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}


void CQuestDlg::ReportRmlFailure()
{
    const std::string& error=LunaRmlQuest::LastError();
    if(error.empty()||error==m_rmlLastWarning) return;
    m_rmlLastWarning=error;
    const std::string message="[Quest UI] "+error;
    g_itMGR.AppendChatMsg(message.c_str(),IT_MGR::CHAT_TYPE_SYSTEM);
}
