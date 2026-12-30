#include "stdafx.h"
#include ".\cdialogdlg.h"
#include "../../Object.h"
#include "../it_MGR.h"
#include "subclass/CDialogNpcScriptItem.h"
#include "subclass/CDialogNpcScriptAnswerItem.h"
#include "subclass/CDialogNpcScriptAnswerItemNew.h"
#include "../IO_ImageRes.h"
#include "../../Country.h"
#include "CMinimapDlg.h"
#include "ResourceMgr.h"
#include "TCaption.h"
#include "ZListBox.h"
#include "TImage.h"
#include "TButton.h"
#include "zz_interface.h"
#include "../../System/CGame.h"
#include "TCommand.h"
#include "../RmlUi/LunaRmlNpc.h"

const int BG_IMAGE_HEIGHT = 150;
CDialogDlg::CDialogDlg(void)
{
    m_nTargetClientIdx=0;
    m_fNpctalkinterfaceHideTime=0;
	m_hNpcFace = NULL;
	m_heightNpcFace = 0;
	m_widthNpcFace  = 0;
}

CDialogDlg::~CDialogDlg(void)
{

}

void CDialogDlg::SetScript( char* pszScript )
{
	assert( pszScript ); if( pszScript == NULL ) return;

    RmlRestore();
    RmlResetPage();
    m_rmlScript=pszScript;

	if( CCountry::GetSingleton().IsApplyNewVersion() )
	{
		SetHeight( BG_IMAGE_HEIGHT );	
		m_strTempScript.clear();	
		m_strTempScript = pszScript;


		CWinCtrl* pCtrl = Find( IID_ZLISTBOX_ANSWER_EXAMPLE );
		if( pCtrl == NULL ) 
			return;

		CZListBox* pListBox = (CZListBox*)pCtrl;
		pListBox->Clear();
	}
	else
	{
		CTCaption* pCaption = GetCaption();
		assert( pCaption ); if( pCaption == NULL ) return;
		SetHeight( pCaption->GetHeight() );

		CWinCtrl* pCtrl = Find( IID_ZLISTBOX_NPCSCRIPT );
		assert( pCtrl ); if( pCtrl == NULL ) return;

		int iListBoxHeight = 0;
		CZListBox* pListBox = (CZListBox*)pCtrl;
		pListBox->Clear();

		int iWidth		= 350;
		int iImageID    = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "UI13_NPC_SCRIPT_IMAGE_TOP" );
		int iLineHeight = 16;
		CDialogNpcScriptItem* pItem = new CDialogNpcScriptItem( 0, NULL , iImageID, iLineHeight, iWidth , 0 );
		pListBox->Add( pItem ); iListBoxHeight += pItem->GetHeight();


		iImageID    = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "UI13_NPC_SCRIPT_IMAGE_MIDDLE" );
		iLineHeight = 20;
		pItem = new CDialogNpcScriptItem( 1, pszScript , iImageID, iLineHeight, iWidth , 25 );
		pListBox->Add( pItem ); iListBoxHeight += pItem->GetHeight();

		iImageID    = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "UI13_NPC_SCRIPT_IMAGE_BOTTOM" );
		iLineHeight = 16;
		pItem = new CDialogNpcScriptItem( -1, NULL , iImageID, iLineHeight, iWidth , 0);
		pListBox->Add( pItem ); iListBoxHeight += pItem->GetHeight();

		pListBox->SetHeight( iListBoxHeight );
		SetHeight( GetHeight() + iListBoxHeight );

		pListBox->SetValue( 0 );
		pListBox->SetExtent( 3 );


		///답변 예제를 담을 ListBox의 위치를 조정한다.
		pCtrl = Find( IID_ZLISTBOX_ANSWER_EXAMPLE );
		assert( pCtrl ); if( pCtrl == NULL ) return;

		pListBox = (CZListBox*)pCtrl;
		pListBox->SetOffset( 0, GetHeight() );
		MoveWindow( m_sPosition );

		pListBox->Clear();


		int iAnswerListBoxHeight = 0;
		iImageID = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "UI13_NPC_SCRIPT_ANSWER_TOP" );
		iLineHeight  = 10;
		iWidth   = 350;
		CDialogNpcScriptAnswerItem* pAnswerItem = new CDialogNpcScriptAnswerItem( 0, NULL ,0 , NULL , iImageID, iLineHeight, iWidth );
		pListBox->Add( pAnswerItem ); iAnswerListBoxHeight += pAnswerItem->GetHeight();


		iImageID = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "UI13_NPC_SCRIPT_ANSWER_BOTTOM" );
		iLineHeight  = 17;
		pAnswerItem = new CDialogNpcScriptAnswerItem( -1, NULL , 0 , NULL ,iImageID, iLineHeight , iWidth );
		pListBox->Add( pAnswerItem ); iAnswerListBoxHeight += pAnswerItem->GetHeight();

		pListBox->SetExtent( 2 );
		pListBox->SetValue( 0 );
		pListBox->SetHeight( iAnswerListBoxHeight );
		SetHeight( GetHeight() + iAnswerListBoxHeight );
	}
}

void CDialogDlg::AddAnswerExample( char* pszScript , int iEventID , void (*fpEventHandle)(int iEventID))
{
    if(!pszScript) return;
    RmlRestore();
    m_rmlChoices.push_back({pszScript,iEventID,fpEventHandle});
    m_rmlDirty=true;
    m_pressed=LunaRmlNpc::None;
	if( CCountry::GetSingleton().IsApplyNewVersion() )
	{
		CWinCtrl* pCtrl = Find( IID_ZLISTBOX_ANSWER_EXAMPLE );
		assert( pCtrl ); if( pCtrl == NULL ) return;
		assert( pszScript ); if( pszScript == NULL ) return;
		CZListBox* pListBox = (CZListBox*)pCtrl;
		int iItemCount = pListBox->GetSize();

		int iWidth	 = g_pCApp->GetWIDTH();

		CDialogNpcScriptAnswerItemNew* pAnswerItem = new CDialogNpcScriptAnswerItemNew( 
															iItemCount + 1, pszScript, iEventID, fpEventHandle, iWidth );

		pListBox->Add( pAnswerItem );
		pListBox->SetExtent( iItemCount + 1 );
		pListBox->SetValue( 0 );
		pListBox->SetHeight( pListBox->GetHeight() + pAnswerItem->GetHeight() );
		pListBox->SetWidth( iWidth );

		SetHeight( GetHeight() + pAnswerItem->GetHeight() );
	}
	else
	{
		CWinCtrl* pCtrl = Find( IID_ZLISTBOX_ANSWER_EXAMPLE );
		assert( pCtrl ); if( pCtrl == NULL ) return;
		assert( pszScript ); if( pszScript == NULL ) return;
		CZListBox* pListBox = (CZListBox*)pCtrl;
		int iItemCount = pListBox->GetSize();

		if( iItemCount <= 0 ) return;

		int iImageID = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "UI13_NPC_SCRIPT_ANSWER_MIDDLE" );
		int iHeight  = 25;
		int iWidth	 = 350;
		CDialogNpcScriptAnswerItem* pAnswerItem = new CDialogNpcScriptAnswerItem( 
															iItemCount -1, pszScript, iEventID, fpEventHandle, 
															iImageID, iHeight , iWidth );



		pListBox->InsertItem( iItemCount - 1 , pAnswerItem  );
		pListBox->SetExtent( pListBox->GetExtent() + 1 );

		pListBox->SetValue( 0 );
		pListBox->SetHeight( pListBox->GetHeight() + pAnswerItem->GetHeight() );

		SetHeight( GetHeight() + pAnswerItem->GetHeight() );
	}
}

unsigned CDialogDlg::Process(unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
	if( !IsVision() ) return 0;
    if(m_fNpctalkinterfaceHideTime>0) return 0;
    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady()&&LunaRmlNpc::Fits(::getScreenWidth(),::getScreenHeight()))
            return RmlProcess(uiMsg,wParam,lParam);
        RmlRestore();
    }
	if( unsigned uiProcID = CTDialog::Process( uiMsg, wParam, lParam ) )
	{
		if( uiProcID == IID_BTN_CLOSE && uiMsg == WM_LBUTTONUP )
			Hide();

		//if( CCountry::GetSingleton().IsApplyNewVersion() )
		//{
		//	if( uiProcID == WM_KEYUP && wParam == VK_ESCAPE )
		//		Hide();
		//}

		return uiMsg;
	}

	if( CCountry::GetSingleton().IsApplyNewVersion() )
		return uiMsg;

	return 0;
}

void CDialogDlg::Update( POINT ptMouse )
{
	if( !IsVision() ) return;

    if(m_rmlActive&&LunaRmlDx9::IsReady()&&LunaRmlNpc::Fits(::getScreenWidth(),::getScreenHeight()))
        RmlUpdate(ptMouse);
    else
    {
        RmlRestore();
        if(m_fNpctalkinterfaceHideTime<=0) CTDialog::Update(ptMouse);
    }
    if(!IsVision()) return;
	CGameOBJ* pObj = g_pObjMGR?g_pObjMGR->Get_OBJECT( m_nTargetClientIdx ):NULL;

	///NPC Object가 없거나 있는데 거리가 일정 거리 이상이라면 
	if( pObj == NULL || !g_pAVATAR )
		Hide();
	else if( g_pAVATAR->Get_DISTANCE( pObj->Get_CurPOS() ) >= 1000 )
		Hide();
}

void CDialogDlg::SetTargetNpcClientObjectIndex( short iIndex )
{
	m_nTargetClientIdx = iIndex;
    m_rmlDirty=true;
	CGameOBJ* pObj = g_pObjMGR?g_pObjMGR->Get_OBJECT( iIndex ):NULL;
	if( pObj && pObj->IsA( OBJ_NPC) )
	{
		m_strNpcName = pObj->Get_NAME()?pObj->Get_NAME():"";
		CObjNPC* p = (CObjNPC*)pObj;
		
		if( CTDialog* pDlg = g_itMGR.FindDlg( DLG_TYPE_MINIMAP ) )
		{
			CMinimapDLG* pMinimap = (CMinimapDLG*)pDlg;
			if( pMinimap->GetIndicatorNpc( p->Get_CharNO() ) )
				pMinimap->RemoveAutodeleteIndicatorNpc( p->Get_CharNO() );
		}


		if( CCountry::GetSingleton().IsApplyNewVersion() )
		{
			if( m_hNpcFace )
			{
				unloadTexture( m_hNpcFace );
				m_hNpcFace = NULL;
				m_widthNpcFace	= 0;
				m_heightNpcFace = 0;
			}

			m_hNpcFace = CImageResManager::GetSingleton().Load_NpcFace( NPC_FACE_ICON( p->Get_CharNO() ) );
			if( m_hNpcFace )
				::getTextureSize( m_hNpcFace, m_widthNpcFace, m_heightNpcFace );
		}

		m_Script.Clear();
		if( !m_strTempScript.empty() )
		{
			m_Script.SetSplitType( CJStringParser::SPLIT_WORD );
			m_Script.SetDefaultColor( g_dwWHITE );
			m_Script.SetDefaultFont( FONT_OUTLINE_11_BOLD );
			m_Script.SetString( m_strTempScript.c_str(), GetWidth() - ( m_widthNpcFace + 100 ) );
		}
	}
    else m_strNpcName.clear();
}

int	 CDialogDlg::IsInValidShow()
{
	if( g_pAVATAR && g_pAVATAR->Get_HP() <= 0 )
		return 99;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_DEAL ) )
		return DLG_TYPE_DEAL;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_EXCHANGE ) )
		return DLG_TYPE_EXCHANGE;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_DIALOG ))
		return DLG_TYPE_DIALOG;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_MAKE ))
		return DLG_TYPE_MAKE;

	return 0;
}
void CDialogDlg::Hide()
{
    RmlRestore();
    RmlResetPage();
	CTDialog::Hide();
	CZListBox* pListBox = NULL;
	CWinCtrl* pCtrl = Find( IID_ZLISTBOX_NPCSCRIPT );
	assert( pCtrl );
	if( pCtrl )
	{
		pListBox = (CZListBox*)pCtrl;
		pListBox->Clear();
	}

	pCtrl = Find( IID_ZLISTBOX_ANSWER_EXAMPLE );
	assert( pCtrl );
	if( pCtrl )
	{
		pListBox = (CZListBox*)pCtrl;
		pListBox->Clear();
	}

	CTCaption* pCaption = GetCaption();
	if( pCaption )
		SetHeight( pCaption->GetHeight() );

	if( CCountry::GetSingleton().IsApplyNewVersion() )
		g_itMGR.ChangeState( IT_MGR::STATE_NORMAL );
}

void CDialogDlg::Draw()
{
	if( !IsVision() ) return;

	// 홍근 : 히어로 퀘스트 추가.
	if( m_fNpctalkinterfaceHideTime > 0 )
	{
		m_fNpctalkinterfaceHideTime -= g_GameDATA.GetElapsedFrameTime();
		return;
	}

    // Keep the alternate-country cinematic/portrait mode native.
    if(!CCountry::GetSingleton().IsApplyNewVersion() && RmlDraw()) return;
    RmlRestore();
	CTDialog::Draw();

	if( CCountry::GetSingleton().IsApplyNewVersion() )
	{

		if( m_hNpcFace )
		{
			// Transform	
			D3DXMATRIX mat;	
			D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y + BG_IMAGE_HEIGHT - m_heightNpcFace, 0 );
			::setTransformSprite( mat );

			::drawSprite( m_hNpcFace,
						NULL,
						NULL,
						&D3DXVECTOR3( 0, 0 , 0 ),								
						D3DCOLOR_RGBA( 255, 255, 255, 255 ) );

			if( !m_strNpcName.empty() )
			{
				D3DXMATRIX mat;	
				D3DXMatrixTranslation( &mat, (float)m_sPosition.x , (float)m_sPosition.y, 0 );
				::setTransformSprite( mat );

				::drawFont( g_GameDATA.m_hFONT[ FONT_OUTLINE_16_BOLD ], true, m_widthNpcFace + 20, 5, g_dwWHITE, m_strNpcName.c_str());
			}

			int offset_y = 40;
			for( int i = 0 ; i < m_Script.GetStringCount(); ++i )
			{
				m_Script.GetString( i )->Draw( m_widthNpcFace + 20, offset_y, false );
				offset_y += m_Script.GetString( i )->GetStringHeight() + 5;
			}
		}
		else
		{
			if( !m_strNpcName.empty() )
			{
				D3DXMATRIX mat;	
				D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y, 0 );
				::setTransformSprite( mat );

				::drawFont( g_GameDATA.m_hFONT[ FONT_OUTLINE_16_BOLD ], true, 100, 5, g_dwWHITE, m_strNpcName.c_str());
			}

			int offset_y = 40;
			for( int i = 0 ; i < m_Script.GetStringCount(); ++i )
			{
				m_Script.GetString( i )->Draw( 100, offset_y, false );
				offset_y += m_Script.GetString( i )->GetStringHeight() + 5;
			}

		}
	}
	else
	{
		if( !m_strNpcName.empty() )
		{
			D3DXMATRIX mat;	
			D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
			::setTransformSprite( mat );
			::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 50, 5, g_dwWHITE, m_strNpcName.c_str());
		}
	}
}

short CDialogDlg::GetTargetNpcClientObjectIndex()
{
	return m_nTargetClientIdx;
}

void CDialogDlg::Show()
{
	CTDialog::Show();

	if( CCountry::GetSingleton().IsApplyNewVersion() )
	{
		POINT pt = { 0, g_pCApp->GetHEIGHT() * 2 / 5 - GetHeight()  };
		MoveWindow( pt );
		SetWidth( g_pCApp->GetWIDTH() );
		g_itMGR.ChangeState( IT_MGR::STATE_NPCDIALOG );
	}
}
bool CDialogDlg::Create( const char* IDD )
{
	if( CTDialog::Create( IDD ) )
	{
		if( CCountry::GetSingleton().IsApplyNewVersion() )
		{
			
			CWinCtrl* pCtrl = Find( IID_BG_IMAGE );
			if( NULL != pCtrl && CTRL_IMAGE == pCtrl->GetControlType() )
			{
				CTImage* pImage = (CTImage*)pCtrl;
				pImage->SetScaleWidth( g_pCApp->GetWIDTH() / pImage->GetWidth() );
			}

			pCtrl = Find( IID_BTN_CLOSE );
			if( NULL != pCtrl  && CTRL_BUTTON == pCtrl->GetControlType() )
			{
				CTButton* pBtn = (CTButton*)pCtrl;
				POINT pt = pBtn->GetOffset();
				pt.x = g_pCApp->GetWIDTH() - pBtn->GetWidth() - 10;
				pBtn->SetOffset( pt );
	//			pBtn->MoveWindow( m_sPosition );
			}

			pCtrl = Find( IID_ZLISTBOX_ANSWER_EXAMPLE );
			if( NULL != pCtrl )
			{
				pCtrl->SetOffset( 20, GetHeight() + 40);
	//			pCtrl->MoveWindow( m_sPosition );
			}

			POINT pt = { 0, g_pCApp->GetHEIGHT() * 2 / 5 - GetHeight()  };

			MoveWindow( pt );
			SetWidth( g_pCApp->GetWIDTH() );
		}
		return true;
	}
	return false;
}

void CDialogDlg::SetNpcFace( HNODE hNode_ )
{
	m_hNpcFace = hNode_;
}

void CDialogDlg::SetNpcName( std::string strName )
{
	m_strNpcName = strName;
    m_rmlDirty=true;
}

//홍근 : 히어로 퀘스트
void CDialogDlg::SetNpctalkinterfaceHide( float fTime )
{
	m_fNpctalkinterfaceHideTime = fTime;
    m_pressed=m_hover=LunaRmlNpc::None;
}

//홍근 : 히어로 퀘스트
float CDialogDlg::GetNpctalkinterfaceHide()
{
	return m_fNpctalkinterfaceHideTime;
}


// LunaROSE RmlUi conversation window. The event scripts and their original
// callback handles stay in charge of all quest, shop and repair operations.
void CDialogDlg::RmlResetPage()
{
    m_rmlScript.clear();m_rmlChoices.clear();
    m_rmlDirty=true;m_rmlResetScroll=true;
    m_scroll=m_maxScroll=m_wheel=0;
    m_hover=m_pressed=LunaRmlNpc::None;
}

void CDialogDlg::RmlMove(int x,int y)
{
    using namespace LunaRmlNpc;
    const POINT offset=GetOffset();
    POINT parent={Clamp(x,0,::getScreenWidth()-GetWidth())-offset.x,
        Clamp(y,0,::getScreenHeight()-GetHeight())-offset.y};
    CTDialog::MoveWindow(parent);
    View v;
    if(Current(v))
    {
        const POINT pos=GetPosition();
        Position(v,pos.x,pos.y,m_visibleHeight);
        v.context->Update();
    }
}

void CDialogDlg::RmlApply(int visible,int screenW,int screenH)
{
    using namespace LunaRmlNpc;
    if(!m_rmlActive)
    {
        m_oldWidth=GetWidth();m_oldHeight=GetHeight();
        m_rmlActive=true;
        m_pressed=m_hover=None;
    }
    m_visibleHeight=visible;
    SetWidth(Width);SetHeight(Header+visible+Bottom);
    const POINT pos=GetPosition();
    if(!m_rmlPlaced)
    {
        m_rmlPlaced=true;
        RmlMove((screenW-Width)/2,(screenH-GetHeight())*2/3);
    }
    else if(pos.x<0||pos.y<0||pos.x+GetWidth()>screenW||pos.y+GetHeight()>screenH)
        RmlMove(pos.x,pos.y);
}

void CDialogDlg::RmlRestore()
{
    if(!m_rmlActive) return;
    const POINT pos=GetPosition(),offset=GetOffset();
    SetWidth(m_oldWidth);SetHeight(m_oldHeight);
    m_rmlActive=false;m_rmlDirty=true;
    m_hover=m_pressed=LunaRmlNpc::None;
    POINT parent={pos.x-offset.x,pos.y-offset.y};
    CTDialog::MoveWindow(parent);
}

bool CDialogDlg::RmlDraw()
{
    using namespace LunaRmlNpc;
    View v;
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    if(!LunaRmlNpc::Ensure(sw,sh,v)) {RmlRestore();return false;}
    if(m_rmlDirty||!m_rmlActive||m_rmlScreenW!=sw||m_rmlScreenH!=sh||
        !v.Get("content")->GetAttribute("data-lr-text"))
    {
        SetContent(v,m_strNpcName,m_rmlScript,m_rmlChoices);
        const int visible=Measure(v,sw,sh);
        RmlApply(visible,sw,sh);
        const POINT pos=GetPosition();
        Position(v,pos.x,pos.y,visible);
        v.context->Update();
        m_maxScroll=MaxScroll(v);
        if(m_rmlResetScroll) m_scroll=0;
        m_scroll=Clamp(m_scroll,0,m_maxScroll);
        m_rmlDirty=false;m_rmlResetScroll=false;
        m_rmlScreenW=sw;m_rmlScreenH=sh;
    }
    else RmlApply(m_visibleHeight,sw,sh);
    const POINT pos=GetPosition();
    Position(v,pos.x,pos.y,m_visibleHeight);
    Style(v,m_visibleHeight,m_scroll,m_maxScroll,m_hover,m_pressed,m_rmlChoices);
    if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,sw,sh))
    {
        RmlRestore();
        return false;
    }
    return true;
}

void CDialogDlg::RmlScroll(int next)
{
    using namespace LunaRmlNpc;
    m_scroll=Clamp(next,0,m_maxScroll);
    View v;
    if(Current(v))
    {
        v.Get("viewport")->SetScrollTop(static_cast<float>(m_scroll));
        v.context->Update();
    }
}

int CDialogDlg::RmlHit(POINT mouse)
{
    using namespace LunaRmlNpc;
    View v;
    if(!Current(v)||!IsInside(mouse.x,mouse.y)||m_rmlDirty) return None;
    const POINT pos=GetPosition();
    return Action(v,mouse.x-pos.x,mouse.y-pos.y,m_visibleHeight,m_scroll,m_maxScroll,
        pos.x,pos.y,m_rmlChoices);
}

unsigned CDialogDlg::RmlProcess(UINT msg,WPARAM wParam,LPARAM lParam)
{
    using namespace LunaRmlNpc;
    switch(msg)
    {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
    default:return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lParam)),static_cast<short>(HIWORD(lParam))};
    if(msg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse))) return 0;
    const bool inside=IsInside(mouse.x,mouse.y);
    const bool dragging=m_pressed==Drag||m_pressed==Thumb;
    if(!inside&&!dragging)
    {
        if(msg==WM_LBUTTONUP) m_pressed=None;
        m_hover=None;return 0;
    }
    const POINT pos=GetPosition();
    const int y=mouse.y-pos.y;
    const int hit=inside?RmlHit(mouse):None;
    m_hover=hit;

    if(msg==WM_MOUSEWHEEL)
    {
        m_wheel+=static_cast<short>(HIWORD(wParam));
        const int steps=m_wheel/WHEEL_DELTA;
        m_wheel%=WHEEL_DELTA;
        if(steps) {m_pressed=None;RmlScroll(m_scroll-steps*63);}
    }
    else if(msg==WM_LBUTTONDOWN)
    {
        m_pressed=hit;
        if(hit==Drag)
        {
            m_dragOffset.x=mouse.x-pos.x;m_dragOffset.y=y;
        }
        else if(hit==Thumb)
            m_grab=y-ThumbBox(m_visibleHeight,m_scroll,m_maxScroll).y;
        else if(hit==Track)
        {
            const Box thumb=ThumbBox(m_visibleHeight,m_scroll,m_maxScroll);
            RmlScroll(m_scroll+(y<thumb.y?-m_visibleHeight:m_visibleHeight));
            m_pressed=None;
        }
    }
    else if(msg==WM_MOUSEMOVE&&dragging)
    {
        if(m_pressed==Drag) RmlMove(mouse.x-m_dragOffset.x,mouse.y-m_dragOffset.y);
        else RmlScroll(DragValue(m_visibleHeight,m_maxScroll,m_scroll,y,m_grab));
    }
    else if(msg==WM_LBUTTONUP)
    {
        const int pressed=m_pressed;m_pressed=None;
        if(hit==pressed)
        {
            if(hit==Close) {Hide();return msg;}
            if(hit==Up) RmlScroll(m_scroll-42);
            else if(hit==Down) RmlScroll(m_scroll+42);
            else if(hit>=ChoiceFirst)
            {
                // A callback may replace the whole page, close the NPC, open a
                // shop, or start a quest. Do not retain references afterwards.
                Activate(m_rmlChoices,pressed,hit);
                return msg;
            }
        }
    }
    return msg;
}

void CDialogDlg::RmlUpdate(POINT mouse)
{
    using namespace LunaRmlNpc;
    const bool active=g_pCApp&&g_pCApp->IsActive()&&m_fNpctalkinterfaceHideTime<=0;
    if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000)) m_pressed=None;
    if(active&&m_pressed==Drag) RmlMove(mouse.x-m_dragOffset.x,mouse.y-m_dragOffset.y);
    else if(active&&m_pressed==Thumb)
        RmlScroll(DragValue(m_visibleHeight,m_maxScroll,m_scroll,mouse.y-GetPosition().y,m_grab));
    m_hover=None;
    const CTDialog* top=CTDialog::GetProcessMouseOverDialog();
    if(active&&IsInside(mouse.x,mouse.y)&&(!top||top==this))
    {
        CTDialog::SetProcessMouseOverDialog(this);CWinCtrl::SetProcessMouseOver(true);
        m_hover=RmlHit(mouse);
    }
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this)) delete command;
        else if(command->IsWaitExecSucceed()) Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}
