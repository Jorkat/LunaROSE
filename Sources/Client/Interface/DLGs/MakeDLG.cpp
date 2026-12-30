#include "StdAfx.h"
#include "MakeDLG.h"
#include "../../../TGameCtrl/ResourceMgr.h"
#include "../../../TGameCtrl/JComboBox.h"
#include "../../../TGameCtrl/JListBox.h"
#include "../../../TGameCtrl/TContainer.h"
#include "../../../TGameCtrl/TListCellRenderer.h"

#include "../../Common/IO_Skill.h"
#include "../../Common/CEconomy.h"
#include "../../Network/CNetwork.h"

#include "../../Game.h"
#include "../../Object.h"

#include "../IO_ImageRes.h"
#include "../CTDrawImpl.h"
#include "../IT_MGR.h"
#include "../CDragItem.h"
#include "../command/uicommand.h"

#include "SubClass/CMakeStateNormal.h"
#include "SubClass/CMakeStateWait.h"
#include "SubClass/CMakeStateResult.h"
#include "../Icon/CIconItem.h"

#include "../../GameData/Event/CTEventManufacture.h"

#include <algorithm>
#include "../CToolTipMgr.h"
#include "../../CApplication.h"
#include "../../Common/io_stb.h"
#include "TCommand.h"
#include "../RmlUi/LunaRmlCrafting.h"


CMakeComboItem::CMakeComboItem( tagITEM& Item )
{
	if( !Item.IsEmpty() )
	{
		SetIdentify( ITEM_NAME( Item.GetTYPE(), Item.GetItemNO() ) );
		m_Item = Item;
	}
	else
	{
		assert( 0 && "Item is Empty @CMakeComboItem::Constructor" );
	}
}


tagITEM& CMakeComboItem::GetItem()
{
	return m_Item;
}

CMakeComboClass::CMakeComboClass( int iClass )
{
	m_iClass = iClass;
	if( CManufacture::GetInstance().GetMakeType() == CManufacture::GEM_TYPE )
	{
		int iLineNo = iClass;	
		const char* pszName = ITEM_NAME( ITEM_TYPE_GEM, iLineNo );
		if( pszName )
		{
			std::string strName = pszName;
			
			std::string::size_type sizeType = strName.find_first_of(' ', 0 );
			if( sizeType != std::string::npos && sizeType != strName.size() )
			{
				std::string strSubName = strName.substr( 0, sizeType );
				SetIdentify( strSubName.c_str() );
			}
			else
			{
				SetIdentify( strName.c_str() );
			}
		}
		else
		{
			SetIdentify( "NoName");
		}
	}
	else
		SetIdentify( CStringManager::GetSingleton().GetItemType(iClass) );
}

int CMakeComboClass::GetClass() const
{
	return m_iClass;
}
//*----------------------------------------------------------------------------------*/
/// Wait State와 Result State는 Modal인것처럼 처리한다.(IsModal에서 항상 return true );
/// Normal State에서는 return CTDialog::IsModal()
//*-----------------------------------------------------------------------------------*/



CMakeDLG::CMakeDLG( int iType )
{
	m_pMakeState[STATE_NORMAL]	= new CMakeStateNormal( this );
	m_pMakeState[STATE_WAIT]	= new CMakeStateWait( this );
	m_pMakeState[STATE_RESULT]	= new CMakeStateResult( this );
	m_pCurrState				= m_pMakeState[STATE_NORMAL];


	m_pDragItem = new CDragItem;
	CTCommand* pCmd = new CTCmdTakeOutItemFromMakeDlg;

	m_pDragItem->AddTarget( iType, NULL );
	m_pDragItem->AddTarget( CDragItem::TARGET_ALL, pCmd );

	CSlot Slot;

	POINT pt ={ 168, 171 };

	m_listMaterialSlot.reserve(g_iMaxCountMaterial);		///제조창에 올려진 아이템의 아이콘이 자리할 슬롯

	///제조할 아이템의 재료가 들어갈 Slot * 4
	for( int i = 0; i < g_iMaxCountMaterial; ++i )
	{
		Slot.SetOffset( pt );		
		Slot.SetParent( iType );
		Slot.SetDragAvailable();
		Slot.SetDragItem( m_pDragItem );

		m_listMaterialSlot.push_back( Slot );
		pt.y += 46;
	}
	
	///제조할 아이템이 들어갈 Slot
	pt.x = 168;
	pt.y = 98;
	m_MakeItemSlot.SetOffset( pt );
	m_MakeItemSlot.SetParent( iType );

	SetDialogType( iType );
}

CMakeDLG::~CMakeDLG()
{
    if(m_rmlSearchCreated) m_rmlSearch.SetFocus(false);
	for( int i = 0; i < STATE_MAX; ++i )
		delete m_pMakeState[i];

	m_MakeItemSlot.DetachIcon();

	std::for_each(
		m_listMaterialSlot.begin(),
		m_listMaterialSlot.end(),
		[](CSlot &slot)
		{
			slot.DetachIcon();
		});

	m_pCurrState = NULL;

	SAFE_DELETE( m_pDragItem );
}

void CMakeDLG::ChangeState( int iState )
{
	if( iState >= 0 && iState < STATE_MAX )
	{
		if(m_rmlActive)
        {
            ResetRmlClicks();
            m_rmlSearch.SetFocus(false);
            m_rmlPopup=false;
            m_rmlPressed=m_rmlHover=0;
        }
        m_pCurrState = m_pMakeState[ iState ];
		m_pCurrState->Init();
	}
}

void CMakeDLG::MoveWindow( POINT pt )
{
	CTDialog::MoveWindow( pt );

	m_MakeItemSlot.MoveWindow(m_rmlActive?m_sPosition:pt);
    if(m_rmlActive) m_rmlSearch.SetPosition(m_sPosition.x+21,m_sPosition.y+51);	

	for(CSlot &slot : m_listMaterialSlot)
		slot.MoveWindow(m_rmlActive?m_sPosition:pt);

	for( int i = 0; i < STATE_MAX; ++i )
		m_pMakeState[i]->MoveWindow( pt );
}


void CMakeDLG::Draw()
{
	if( !IsVision() ) return;
    if(DrawRml()) return;
    CTDialog::Draw();
	
	CManufacture& MakeData = CManufacture::GetInstance();
	
	///각 재료칸별 성공점 표시
	DrawSuccessPoints();

	/// SubSystem Draw
	m_pCurrState->Draw();

	/// 제조할 아이템 Draw
	m_MakeItemSlot.Draw();

	/// 인벤토리에서 옮긴 재료아이템 Draw
	std::for_each(
		m_listMaterialSlot.begin(),
		m_listMaterialSlot.end(),
		[](CSlot &slot)
		{
			slot.Draw();
		});

	/// 필요 재료 Draw
	D3DXMATRIX mat;	
	D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
	::setTransformSprite( mat );

	RECT  rcDraw = { 27, 189, 27  + 88, 189 + 18 };
	
	RECT  rcDrawCount = { 115, 189, 145, 205 };

	m_vecSingleString.clear();
	for( int i = 0; i < g_iMaxCountMaterial; ++i )
	{
		if( !MakeData.GetRequireMaterial(i).IsEmpty() )
		{			
			CSinglelineString sStrBuf;
			sStrBuf.set_string( MakeData.GetRequireMaterial(i).GetName(), rcDraw, FONT_NORMAL );
			sStrBuf.draw();

			if( sStrBuf.is_ellipsis() )
			{
				m_vecSingleString.push_back( sStrBuf );
			}			

			drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDrawCount ,DT_RIGHT, "%d", MakeData.GetRequireMaterial(i).GetRequireCount() );			
		}
		rcDraw.top		+= 47;
		rcDraw.bottom	+= 47;
		rcDrawCount.top += 47;
		rcDrawCount.bottom += 47;
	}


/*
//홍근 : 제조 성공 확률 제거.
	///Text Draw
	SetRect( &rcDraw, 79,379,79+34,379+15 );
	drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw ,g_dwWHITE,DT_RIGHT,"%d", MakeData.GetSuccessRate() );
*/

	SetRect( &rcDraw, 176,379,176+34,379+15 );
	drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw ,g_dwWHITE,DT_RIGHT,"%d", MakeData.GetCosumeMP() );

	///콤보 Draw
	CWinCtrl* pCtrl = Find( IID_COMBOBOX_CLASS );
	if( pCtrl )
		pCtrl->OwnerDraw();

	pCtrl = Find( IID_COMBOBOX_ITEM );
	if( pCtrl )
		pCtrl->OwnerDraw();
}

void CMakeDLG::DrawSuccessPoints()
{
	CManufacture& MakeData = CManufacture::GetInstance();

	int iAddPosX = 0;
	int iWidth   = 88;
	int iMaxSuccessPoint = 1000;
	POINT ptDraw = { 27 - 4, 204 };
	int iImageIdx = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI,"ID_UPARROW_RED" );

	for( int i = 0; i < g_iMaxCountMaterial; ++i, ptDraw.y += 47 )
	{
		if( !MakeData.GetRequireMaterial(i).IsEmpty() )
		{
			iAddPosX = iWidth * MakeData.GetSuccessPoint( i ) / iMaxSuccessPoint;
			g_DrawImpl.Draw( m_sPosition.x + ptDraw.x + iAddPosX, m_sPosition.y + ptDraw.y, IMAGE_RES_UI, iImageIdx );
		}
	}
}

void CMakeDLG::Update( POINT ptMouse)
{
	if( !IsVision() ) return;
    if(m_rmlActive&&(!LunaRmlDx9::IsReady()||!LunaRmlCrafting::Fits(::getScreenWidth(),::getScreenHeight())))
        RestoreRml();
    if(m_rmlActive) UpdateRml(ptMouse);
    else CTDialog::Update( ptMouse );

	m_MakeItemSlot.Update( ptMouse );
	for_each(
		m_listMaterialSlot.begin(),
		m_listMaterialSlot.end(),
		[&ptMouse](CSlot &slot)
		{
			slot.Update(ptMouse);
		});
	
	m_pCurrState->Update( ptMouse );
    AdvanceBatch();
    if(m_rmlActive) return;


    //긴 아이템 이름 툴팁.
	std::vector<CSinglelineString>::iterator itor = m_vecSingleString.begin();
	while( itor != m_vecSingleString.end() )
	{
		CSinglelineString & sStrBuf = (*itor);

		if( sStrBuf.is_ellipsis() )
		{
			POINT ptPoint = { ptMouse.x - m_sPosition.x , ptMouse.y - m_sPosition.y };
			const RECT& rect_name = sStrBuf.get_rect();
			if( PtInRect( &rect_name, ptPoint ) )
			{
				sStrBuf.get_rect().left;
				sStrBuf.get_rect().top;
				CToolTipMgr::GetInstance().RegToolTip( sStrBuf.get_rect().left + m_sPosition.x - 20, sStrBuf.get_rect().top + m_sPosition.y - 20, sStrBuf.get_string() );
				return;
			}
		}
		itor++;
	}
}

void CMakeDLG::Show()
{
	if( IsVision() )
		return;
	//*------------------------------------------------------------------------------------
	/// 클래스들 로딩
	CWinCtrl* pComponent = Find( IID_COMBOBOX_CLASS );
	assert( pComponent );
	if( pComponent == NULL ) return;
	CJComboBox* pCombo = (CJComboBox*)pComponent;
	pCombo->ClearItem();

	const std::list<int>& MakableClasses  = CManufacture::GetInstance().GetMakableClasses();

	CTObject* pObj = NULL;

	std::list< int >::const_iterator iter;
	for( iter = MakableClasses.begin(); iter != MakableClasses.end(); ++iter )
	{
		pObj = new CMakeComboClass( *iter );
		pCombo->AddItem( pObj );
	}

	if( MakableClasses.empty() )
		return;

	pCombo->SelectItem( 1 );

	//*------------------------------------------------------------------------------------
	ReloadItemList();

	CTDialog::Show();
	m_pCurrState = m_pMakeState[STATE_NORMAL];
    m_batchActive=m_batchStop=m_batchQueued=false;
    m_batchQuantity=1;m_batchMax=0;m_batchMaxDirty=true;m_batchSummary.clear();
    BuildRmlCatalog();
}
bool CMakeDLG::Create( const char* IDD )
{
	CTDialog::Create( IDD );
    m_rmlSearchCreated=m_rmlSearch.Create(0,0,254,19,8);
    if(m_rmlSearchCreated)
    {
        m_rmlSearch.SetControlID(310);
        m_rmlSearch.SetLimitText(80);
        m_rmlSearch.SetTextColor(0);
        m_rmlSearch.Hide();
    }

	CWinCtrl* pComponent = Find( IID_COMBOBOX_ITEM );
	if( pComponent && pComponent->GetControlType() == CTRL_JCOMBOBOX )
	{
		CJComboBox* pCombo = (CJComboBox*)pComponent;
		CJListBox* pJListBox = pCombo->GetListBoxPtr();
		if( pJListBox )
		{
			pJListBox->SetContainer( new CTContainer );
			pJListBox->SetCellRenderer( new CTListCellRenderer );
		}
	}

	pComponent = Find( IID_COMBOBOX_CLASS );
	if( pComponent && pComponent->GetControlType() == CTRL_JCOMBOBOX )
	{
		CJComboBox* pCombo = (CJComboBox*)pComponent;
		CJListBox* pJListBox = pCombo->GetListBoxPtr();
		if( pJListBox )
		{
			pJListBox->SetContainer( new CTContainer );
			pJListBox->SetCellRenderer( new CTListCellRenderer );
		}
	}

	return true;
}

void CMakeDLG::Hide()
{
    m_batchActive=m_batchStop=m_batchQueued=false;m_batchSummary.clear();m_batchMaxDirty=true;
    RestoreRml();
    m_rmlRecipes.clear();m_rmlFiltered.clear();m_rmlCategories.clear();
	m_pCurrState->Hide();
	CTDialog::Hide();
	CManufacture::GetInstance().Clear();
}

unsigned int  CMakeDLG::Process(UINT uiMsg,WPARAM wParam,LPARAM lParam )
{
	if( !IsVision() )
		return 0;

	if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady()&&LunaRmlCrafting::Fits(::getScreenWidth(),::getScreenHeight()))
        {
            if(m_pCurrState==m_pMakeState[STATE_NORMAL]) return ProcessRml(uiMsg,wParam,lParam);
            if(m_batchActive)return ProcessBatchRml(uiMsg,wParam,lParam);
            return m_pCurrState->Process(uiMsg,wParam,lParam);
        }
        RestoreRml();
    }
    return m_pCurrState->Process( uiMsg, wParam, lParam );
}


void CMakeDLG::RecvResult( t_PACKET * pRecvPacket )
{
    // Ignore duplicate or unsolicited replies; only a sent request enters WAIT.
    if(!pRecvPacket||m_pCurrState!=m_pMakeState[STATE_WAIT])return;
	///임시로 저장한다.
	m_btRESULT = pRecvPacket->m_gsv_CREATE_ITEM_REPLY.m_btRESULT;
	m_nStepORInvIDX = pRecvPacket->m_gsv_CREATE_ITEM_REPLY.m_nStepORInvIDX;
	m_CreateITEM	= pRecvPacket->m_gsv_CREATE_ITEM_REPLY.m_CreatedITEM;

	/////성공이나 실패시 추가
	if( m_btRESULT == RESULT_CREATE_ITEM_SUCCESS || m_btRESULT == RESULT_CREATE_ITEM_FAILED )
		memcpy( m_nPRO_POINT, pRecvPacket->m_gsv_CREATE_ITEM_REPLY.m_nPRO_POINT, sizeof( short ) * g_iMaxCountMaterial );


	ChangeState( STATE_RESULT );
}


int CMakeDLG::IsInValidShow()
{
	if( g_pAVATAR && g_pAVATAR->Get_HP() <= 0 )
		return 99;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_DEAL ) )
		return DLG_TYPE_DEAL;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_EXCHANGE ) )
		return DLG_TYPE_EXCHANGE;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_DIALOG ))
		return DLG_TYPE_DIALOG;

	return 0;
}

bool CMakeDLG::IsVision()
{
	if( g_pAVATAR == NULL )
		return CTDialog::IsVision();
	else
		return( CTDialog::IsVision() && g_pAVATAR->Get_HP() > 0 );

	return false;
}

void CMakeDLG::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	if( pObj && strcmp( pObj->toString(), "CTEventMake") == 0 )
	{
		CTEventManufacture* pEvent = (CTEventManufacture*)pObj;
		int iIndex = pEvent->GetIndex();
        m_batchMaxDirty=true;

		switch( pEvent->GetID() )
		{
		case CTEventManufacture::EID_ADD_MATERIAL:
			{
                if(!m_batchActive)m_batchSummary.clear();
				if( iIndex >= 0 && iIndex < g_iMaxCountMaterial )
				{
					if( m_listMaterialSlot[iIndex].GetIcon() )
					{
						assert( 0 && "CIcon이 있는 Slot에 Overwrite 합니다@CMakeDLG::Update");
					}
					else
					{
						CItem* pItem = pEvent->GetItem();
						m_listMaterialSlot[iIndex].AttachIcon( pItem->CreateItemIcon() );
					}
				}
				else
				{
					assert( 0 && "Index is Invalid @CMakeDlg::Update@EID_ADD_MATERIAL");
				}
				break;
			}
		case CTEventManufacture::EID_REMOVE_MATERIAL:
			{

//				CIcon*		pIcon		= NULL;
//				CIconItem*	pItemIcon	= NULL;

				if( iIndex >= 0 && iIndex < (int)m_listMaterialSlot.size() )
				{
					assert( m_listMaterialSlot[iIndex].GetIcon() && "Detach Icon From Empty Slot" );
					m_listMaterialSlot[iIndex].DetachIcon();
				}
				else
				{
					assert( 0 && "Index is Invalid @CMakeDlg::Update@EID_REMOVE_MATERIAL" );
				}
				break;
			}
		case CTEventManufacture::EID_CHANGE_TARGETITEM:
            {
                if(!m_batchActive){m_batchQuantity=1;m_batchSummary.clear();}
				CItem* pItem = 	pEvent->GetItem();
				m_MakeItemSlot.DetachIcon();
				if( pItem )
					m_MakeItemSlot.AttachIcon( pItem->CreateItemIcon() );
				break;
			}
		case CTEventManufacture::EID_CHANGE_ITEMLIST:
			{
				ReloadItemList();	
				break;
			}
		default:
			break;
		}
	}
	else
	{
		assert( pObj && "pObj is NULL or Invalid Type @CMakeDLG::Update" );
	}
}

bool CMakeDLG::IsModal()
{
	assert( m_pCurrState );
	return m_pCurrState->IsModal();
}

void CMakeDLG::ReloadItemList()
{
	/// 해당 클래스들의 
	CWinCtrl* pComponent = Find( IID_COMBOBOX_ITEM );
	if( pComponent == NULL )
	{
		assert( pComponent && "Combo Box 가 없네요" );
		return;
	}


	CJComboBox* pCombo = (CJComboBox*)pComponent;
	pCombo->ClearItem();

	const std::list<tagITEM>& MakableItems  = CManufacture::GetInstance().GetMakableItems();

	tagITEM Item;
	std::list<tagITEM>::const_iterator iterItem;
	CTObject* pObj = NULL;
	for( iterItem = MakableItems.begin(); iterItem != MakableItems.end(); ++iterItem )
	{
		Item = *iterItem;
		pObj = new CMakeComboItem( Item );
		pCombo->AddItem( pObj );
	}

	if( MakableItems.size() >= 1 )
	{
		pCombo->SelectItem( 1 );
		iterItem = MakableItems.begin();
		Item = *iterItem;
		CManufacture::GetInstance().SetMakeItem( Item );
	}
}
void CMakeDLG::BuildRmlCatalog()
{
    using namespace LunaRmlCrafting;
    auto& make=CManufacture::GetInstance();
    m_rmlRecipes.clear();m_rmlCategories.clear();m_rmlFiltered.clear();
    CraftCategory all={0,"All recipe types",0};m_rmlCategories.push_back(all);
    for(int cls:make.GetMakableClasses())
    {
        CMakeComboClass label(cls);
        CraftCategory c={cls,label.GetIndetify(),0};
        std::list<tagITEM> recipes;
        if(!make.GetRecipesForClass(cls,recipes))continue;
        const int cat=static_cast<int>(m_rmlCategories.size());
        for(tagITEM item:recipes)
        {
            if(item.IsEmpty())continue;
            const char* name=ITEM_NAME(item.GetTYPE(),item.GetItemNO());
            if(!name||!*name)continue;
            CraftRecipe r;
            r.item=item;r.category=cat;r.name=name;r.lowerName=Lower(r.name);
            r.level=ITEM_SKILL_LEV(item.GetTYPE(),item.GetItemNO());
            m_rmlRecipes.push_back(r);++c.count;
        }
        m_rmlCategories.push_back(c);
    }
    m_rmlCategories[0].count=static_cast<int>(m_rmlRecipes.size());
    m_rmlCategory=m_rmlScroll=m_rmlCatScroll=m_rmlSort=0;
    m_rmlPopup=false;m_rmlLastQuery.clear();
    if(m_rmlSearchCreated){m_rmlSearch.SetText("");m_rmlSearch.SetFocus(false);}
    FilterRml();
}

void CMakeDLG::FilterRml(bool resetScroll)
{
    using namespace LunaRmlCrafting;
    m_rmlFiltered.clear();
    m_rmlLastQuery=m_rmlSearchCreated?m_rmlSearch.get_text():"";
    const std::string query=Lower(m_rmlLastQuery);
    for(int i=0;i<(int)m_rmlRecipes.size();++i)
    {
        const auto& r=m_rmlRecipes[i];
        if(m_rmlCategory&&r.category!=m_rmlCategory)continue;
        if(!query.empty()&&r.lowerName.find(query)==std::string::npos&&Lower(m_rmlCategories[r.category].name).find(query)==std::string::npos)continue;
        m_rmlFiltered.push_back(i);
    }
    std::stable_sort(m_rmlFiltered.begin(),m_rmlFiltered.end(),[this](int a,int b){
        const auto& x=m_rmlRecipes[a];const auto& y=m_rmlRecipes[b];
        if(m_rmlSort==0&&x.level!=y.level)return x.level<y.level;
        if(m_rmlSort!=2&&x.lowerName!=y.lowerName)return x.lowerName<y.lowerName;
        if(x.item.m_cType!=y.item.m_cType)return x.item.m_cType<y.item.m_cType;
        return x.item.m_nItemNo<y.item.m_nItemNo;
    });
    m_rmlScroll=resetScroll?0:Clamp(m_rmlScroll,0,LastOffset((int)m_rmlFiltered.size(),Rows));
}

void CMakeDLG::SelectRmlRecipe(int index)
{
    if(index<0||index>=(int)m_rmlFiltered.size())return;
    const auto& r=m_rmlRecipes[m_rmlFiltered[index]];
    auto& make=CManufacture::GetInstance();
    if(auto* target=make.GetMakeItem())
        if(target->GetItem().GetTYPE()==r.item.m_cType&&target->GetItem().GetItemNO()==r.item.m_nItemNo)return;
    const int cls=m_rmlCategories[r.category].id;
    auto* classCombo=static_cast<CJComboBox*>(Find(IID_COMBOBOX_CLASS));
    auto* itemCombo=static_cast<CJComboBox*>(Find(IID_COMBOBOX_ITEM));
    if(!classCombo||!itemCombo)return;
    auto* current=static_cast<const CMakeComboClass*>(classCombo->GetSelectedItem());
    if(!current||current->GetClass()!=cls)
    {
        int position=1;
        for(int c:make.GetMakableClasses())
        {
            if(c==cls){classCombo->SelectItem(position);make.SetMakeClass(cls);break;}
            ++position;
        }
    }
    int position=1;
    for(const auto& item:make.GetMakableItems())
    {
        if(item.m_cType==r.item.m_cType&&item.m_nItemNo==r.item.m_nItemNo)
        {
            tagITEM selected=item;
            itemCombo->SelectItem(position);
            make.SetMakeItem(selected);
            return;
        }
        ++position;
    }
}

void CMakeDLG::ResetRmlClicks()
{
    m_MakeItemSlot.ResetClicked();
    for(auto& slot:m_listMaterialSlot)slot.ResetClicked();
}
void CMakeDLG::ApplyRml()
{
    using namespace LunaRmlCrafting;
    if(m_rmlActive)return;
    ResetRmlClicks();
    m_rmlOldWidth=GetWidth();m_rmlOldHeight=GetHeight();
    m_rmlOldTarget=m_MakeItemSlot.GetOffset();
    m_MakeItemSlot.SetOffset(TargetPoint.x,TargetPoint.y);
    for(int i=0;i<g_iMaxCountMaterial;++i)
    {
        m_rmlOldMaterials[i]=m_listMaterialSlot[i].GetOffset();
        auto pt=MaterialPoint(i);m_listMaterialSlot[i].SetOffset(pt.x,pt.y);
    }
    m_rmlPopup=false;m_rmlPressed=m_rmlHover=None;m_rmlMouseOver=false;
    m_rmlActive=true;SetWidth(Width);SetHeight(Height);
    m_rmlSearch.CWinCtrl::Show();m_rmlSearch.SetFocus(false);
    const POINT pos=GetPosition(),off=GetOffset();
    POINT parent={Clamp(pos.x,0,int(::getScreenWidth())-Width)-off.x,Clamp(pos.y,0,int(::getScreenHeight())-Height)-off.y};
    MoveWindow(parent);
}
void CMakeDLG::RestoreRml()
{
    using namespace LunaRmlCrafting;
    if(!m_rmlActive)return;
    if(m_batchActive)m_batchStop=true;
    ResetRmlClicks();m_rmlSearch.SetFocus(false);m_rmlSearch.CWinCtrl::Hide();
    m_rmlActive=false;m_rmlPopup=false;m_rmlPressed=m_rmlHover=None;m_rmlMouseOver=false;
    SetWidth(m_rmlOldWidth);SetHeight(m_rmlOldHeight);
    m_MakeItemSlot.SetOffset(m_rmlOldTarget);
    for(int i=0;i<g_iMaxCountMaterial;++i)m_listMaterialSlot[i].SetOffset(m_rmlOldMaterials[i]);
    const POINT pos=GetPosition(),off=GetOffset();
    POINT parent={Clamp(pos.x,0,int(::getScreenWidth())-GetWidth())-off.x,Clamp(pos.y,0,int(::getScreenHeight())-GetHeight())-off.y};
    MoveWindow(parent);
}
void CMakeDLG::MoveRml(int x,int y)
{
    using namespace LunaRmlCrafting;
    x=Clamp(x,0,int(::getScreenWidth())-Width);y=Clamp(y,0,int(::getScreenHeight())-Height);
    const POINT pos=GetPosition(),off=GetOffset();
    if(pos.x==x&&pos.y==y)return;
    POINT parent={x-off.x,y-off.y};MoveWindow(parent);
}

bool CMakeDLG::DrawRml()
{
    using namespace LunaRmlCrafting;
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    View v;
    if(!m_rmlSearchCreated||m_rmlCategories.empty()||!g_pAVATAR||!LunaRmlCrafting::Ensure(sw,sh,v)){RestoreRml();return false;}
    ApplyRml();
    POINT pos=GetPosition();MoveRml(pos.x,pos.y);pos=GetPosition();
    Px(v.Get("panel"),"left",pos.x);Px(v.Get("panel"),"top",pos.y);
    auto& make=CManufacture::GetInstance();
    auto* target=make.GetMakeItem();
    tagITEM* item=target?&target->GetItem():nullptr;
    const bool has=item&&!item->IsEmpty();
    const bool normal=m_pCurrState==m_pMakeState[STATE_NORMAL];
    const bool result=m_pCurrState==m_pMakeState[STATE_RESULT];
    const int validation=normal?make.IsValidSendMakeItemReq():-1;
    if(normal)RefreshBatchLimit();
    const bool ready=normal&&validation==0&&m_batchMax>0;
    const int count=(int)m_rmlFiltered.size();
    const int visible=Clamp(count-m_rmlScroll,0,Rows);
    const bool focused=m_rmlSearch.IsFocus();
    v.Get("search")->SetClass("focused",focused);
    LunaRmlCrafting::Show(v.Get("placeholder"),!focused&&m_rmlLastQuery.empty());
    Text(v.Get("skill"),Escape(SKILL_NAME(make.GetSkillIndex()))+"  |  Lv. "+std::to_string(SKILL_LEVEL(make.GetSkillIndex())));
    Button(v.Get("close"),CloseBox,Close,m_rmlHover,m_rmlPressed,normal);
    Button(v.Get("clear"),ClearBox,Clear,m_rmlHover,m_rmlPressed,normal&&!m_rmlLastQuery.empty());
    Button(v.Get("category"),CategoryBox,Category,m_rmlHover,m_rmlPressed,normal);
    Button(v.Get("sort"),SortBox,Sort,m_rmlHover,m_rmlPressed,normal&&!m_rmlPopup);
    const auto& cat=m_rmlCategories[m_rmlCategory];
    Text(v.Get("category"),Escape(cat.name.c_str())+" ("+std::to_string(cat.count)+")  v");
    Text(v.Get("sort"),m_rmlSort==0?"Level":m_rmlSort==1?"Name":"Item ID");
    Button(v.Get("up"),UpBox,Up,m_rmlHover,m_rmlPressed,normal&&!m_rmlPopup&&m_rmlScroll>0);
    Button(v.Get("down"),DownBox,Down,m_rmlHover,m_rmlPressed,normal&&!m_rmlPopup&&m_rmlScroll<LastOffset(count,Rows));
    Text(v.Get("range"),count?std::to_string(m_rmlScroll+1)+" - "+std::to_string(m_rmlScroll+visible)+" / "+std::to_string(count):"0 recipes");
    LunaRmlCrafting::Show(v.Get("empty"),!count&&!m_rmlPopup);
    for(int i=0;i<Rows;++i)
    {
        auto* row=v.Get(Id("recipe_",i));
        LunaRmlCrafting::Show(row,i<visible&&!m_rmlPopup);
        if(i>=visible)continue;
        const auto& r=m_rmlRecipes[m_rmlFiltered[m_rmlScroll+i]];
        const bool selected=has&&item->GetTYPE()==r.item.m_cType&&item->GetItemNO()==r.item.m_nItemNo;
        row->SetClass("selected",selected);row->SetClass("is-hover",normal&&!m_rmlPopup&&m_rmlHover==RecipeBase+i);
        Text(v.Get(Id("recipe_name_",i)),Escape(r.name.c_str()));
        Text(v.Get(Id("recipe_detail_",i)),Escape(m_rmlCategories[r.category].name.c_str()));
        Text(v.Get(Id("recipe_level_",i)),"Lv. "+std::to_string(r.level));
    }
    LunaRmlCrafting::Show(v.Get("popup"),m_rmlPopup);
    if(m_rmlPopup)
    {
        const int catCount=(int)m_rmlCategories.size();
        for(int i=0;i<CategoryRows;++i)
        {
            const int index=m_rmlCatScroll+i;
            auto* e=v.Get(Id("cat_",i));LunaRmlCrafting::Show(e,index<catCount);
            if(index>=catCount)continue;
            const auto& c=m_rmlCategories[index];
            Text(e,Escape(c.name.c_str())+" ("+std::to_string(c.count)+")");
            e->SetClass("selected",index==m_rmlCategory);e->SetClass("is-hover",m_rmlHover==CatBase+i);
        }
        auto* up=v.Get("cat_up");auto* down=v.Get("cat_down");
        up->SetClass("is-disabled",m_rmlCatScroll==0);
        down->SetClass("is-disabled",m_rmlCatScroll>=LastOffset(catCount,CategoryRows));
        up->SetClass("is-hover",m_rmlHover==CatPrev);down->SetClass("is-hover",m_rmlHover==CatNext);
    }
    Text(v.Get("target_name"),has?Escape(ITEM_NAME(item->GetTYPE(),item->GetItemNO())):"Select a recipe");
    Text(v.Get("target_detail"),has?"Required skill level "+std::to_string(ITEM_SKILL_LEV(item->GetTYPE(),item->GetItemNO())):"");
    v.Get("target_slot")->SetClass("filled",has);
    Text(v.Get("mp"),"MP / craft: "+std::to_string(make.GetCosumeMP())+"   |   Current MP: "+std::to_string(g_pAVATAR->Get_MP()));
    int total=0,loaded=0;
    for(int i=0;i<g_iMaxCountMaterial;++i)
    {
        auto& req=make.GetRequireMaterial(i);
        const bool need=has&&!req.IsEmpty();
        auto* row=v.Get(Id("material_",i));auto* slot=v.Get(Id("mat_slot_",i));
        LunaRmlCrafting::Show(row,need);LunaRmlCrafting::Show(slot,need);
        if(!need)continue;
        ++total;
        auto* icon=static_cast<CIconItem*>(m_listMaterialSlot[i].GetIcon());
        const int amount=icon?icon->GetQuantity():0,required=req.GetRequireCount();
        const bool enough=icon&&amount>=required;
        if(enough)++loaded;
        slot->SetClass("filled",icon!=nullptr);
        Text(v.Get(Id("mat_name_",i)),Escape(req.GetName()));
        Text(v.Get(Id("mat_detail_",i)),icon?Escape(icon->GetName())+" ("+std::to_string(make.GetMaterialAvailable(i))+" in stack)":"Drag material from inventory");
        auto* qty=v.Get(Id("mat_amount_",i));
        Text(qty,std::to_string(amount)+" / "+std::to_string(required));qty->SetClass("ready",enough);
    }
    LunaRmlCrafting::Show(v.Get("empty_materials"),!total);
    Text(v.Get("empty_materials"),has?"No material requirements.":"Select a recipe to view its materials.");
    Text(v.Get("materials_count"),std::to_string(loaded)+" / "+std::to_string(total)+" ready");
    int progress=0;bool known=false,success=false,failed=false;
    std::string status,chance="--";
    if(normal)
    {
        Text(v.Get("chance_label"),"Estimated success rate");
        known=has&&m_listMaterialSlot[0].GetIcon()!=nullptr;
        progress=known?Clamp(make.GetSuccessRate(),0,100):0;
        if(known)chance=std::to_string(progress)+"%";
        switch(validation)
        {
        case 0: status="Ready to craft.";break;
        case 1: status="Select a recipe.";break;
        case 2: status="Not enough inventory space.";break;
        case 3: status="Not enough MP.";break;
        case 4: case 5: status="Add the required materials.";break;
        default:status="Crafting unavailable.";break;
        }
    }
    else
    {
        Text(v.Get("chance_label"),"Crafting progress");
        status="Waiting for server...";
        if(result)
        {
            auto* state=static_cast<CMakeStateResult*>(m_pMakeState[STATE_RESULT]);
            const bool revealed=state->IsResultRevealed();
            success=revealed&&m_btRESULT==RESULT_CREATE_ITEM_SUCCESS;
            failed=revealed&&m_btRESULT==RESULT_CREATE_ITEM_FAILED;
            status=success?"Crafting successful!":failed?"Crafting failed.":revealed?"Check the result message.":"Processing crafting result...";
            // The original result gauges are sequential, with server-provided limits.
            if(m_btRESULT==RESULT_CREATE_ITEM_SUCCESS||m_btRESULT==RESULT_CREATE_ITEM_FAILED)
            {
                const int steps=m_btRESULT==RESULT_CREATE_ITEM_FAILED?Clamp(m_nStepORInvIDX+1,1,g_iMaxCountMaterial):Clamp(make.GetMaterialCount(),1,g_iMaxCountMaterial);
                int done=0,limit=0;
                for(int i=0;i<steps;++i){const int end=Clamp(m_nPRO_POINT[i]/10,0,3276);limit+=end;done+=Clamp(state->GetProgressValue(i),0,end);}
                progress=revealed?100:limit?Clamp(done*100/limit,0,100):0;
                known=true;chance=std::to_string(progress)+"%";
            }
        }
    }
    if(normal&&!m_batchSummary.empty())status=m_batchSummary;
    if(m_batchActive)
    {
        if(m_batchQueued)
            status=m_batchStop?"Stopping after current craft...":std::to_string(m_batchSuccess)+" successful / "+std::to_string(m_batchFailed)+" failed";
        else if(m_batchStop)status="Stopping after current craft...";
    }
    const bool editQty=normal&&!m_rmlPopup&&m_batchMax>0;
    Button(v.Get("qty_minus"),MinusBox,Minus,m_rmlHover,m_rmlPressed,editQty&&m_batchQuantity>1);
    Button(v.Get("qty_plus"),PlusBox,Plus,m_rmlHover,m_rmlPressed,editQty&&m_batchQuantity<m_batchMax);
    Button(v.Get("qty_max"),MaxBox,Max,m_rmlHover,m_rmlPressed,editQty);
    Text(v.Get("qty_max"),"Max ("+std::to_string(m_batchMax)+")");
    Text(v.Get("qty_label"),m_batchActive?"Attempts":"Quantity");
    Text(v.Get("qty_value"),m_batchActive?std::to_string(m_batchCompleted)+"/"+std::to_string(m_batchRequested):std::to_string(m_batchQuantity));
    Text(v.Get("chance_value"),chance);
    LunaRmlCrafting::Show(v.Get("chance_fill"),known&&progress>0);
    Px(v.Get("chance_fill"),"width",281*progress/100);
    v.Get("chance_fill")->SetClass("ok",success);v.Get("chance_fill")->SetClass("fail",failed);
    Text(v.Get("status"),status);
    const bool summary=normal&&!m_batchSummary.empty();
    v.Get("status")->SetClass("ready",summary?(m_batchFailed==0&&m_batchSuccess>0):ready||success);
    v.Get("status")->SetClass("problem",summary?m_batchFailed>0:(normal&&!ready&&has)||failed);
    Button(v.Get("begin"),BeginBox,Begin,m_rmlHover,m_rmlPressed,(ready&&!m_rmlPopup)||(m_batchActive&&!m_batchStop));
    Text(v.Get("begin"),m_batchActive?(m_batchStop?"Stopping...":"Stop after current"):
        normal?(m_batchQuantity>1?"Craft x"+std::to_string(m_batchQuantity):"Begin crafting"):"Crafting...");
    if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,sw,sh)){RestoreRml();return false;}

    // All item art is drawn by the existing client renderer, not recreated in Rml.
    if(!m_rmlPopup)
        for(int i=0;i<visible;++i)
        {
            const auto& r=m_rmlRecipes[m_rmlFiltered[m_rmlScroll+i]];
            auto pt=RecipeIcon(i);
            g_DrawImpl.Draw(int(pos.x)+pt.x,int(pos.y)+pt.y,IMAGE_RES_ITEM,ITEM_ICON_NO(r.item.m_cType,r.item.m_nItemNo));
        }
    if(focused||!m_rmlLastQuery.empty())m_rmlSearch.Draw();
    if(has)
        g_DrawImpl.Draw(int(pos.x)+TargetPoint.x,int(pos.y)+TargetPoint.y,IMAGE_RES_ITEM,ITEM_ICON_NO(item->GetTYPE(),item->GetItemNO()));
    for(int i=0;i<g_iMaxCountMaterial;++i)
    {
        auto& req=make.GetRequireMaterial(i);
        if(!has||req.IsEmpty())continue;
        // Exact required-item art is a dim hint until the native material is loaded.
        if(!m_listMaterialSlot[i].GetIcon()&&req.GetItemType()>0&&req.GetItemNo()>0)
        {
            auto pt=MaterialPoint(i);
            g_DrawImpl.Draw(int(pos.x)+pt.x,int(pos.y)+pt.y,IMAGE_RES_ITEM,ITEM_ICON_NO(req.GetItemType(),req.GetItemNo()),D3DCOLOR_ARGB(120,255,255,255));
        }
        m_listMaterialSlot[i].Draw();
    }
    return true;
}

void CMakeDLG::ProcessRmlSlots(UINT msg,WPARAM wp,LPARAM lp)
{
    for(auto& slot:m_listMaterialSlot)if(slot.Process(msg,wp,lp))return;
}

unsigned CMakeDLG::ProcessRml(UINT msg,WPARAM wp,LPARAM lp)
{
    using namespace LunaRmlCrafting;
    if(msg==WM_KEYDOWN||msg==WM_CHAR||msg==WM_KEYUP||msg==WM_SYSKEYDOWN)
    {
        if(!m_rmlSearch.IsFocus())return 0;
        if(msg==WM_KEYDOWN&&wp==VK_RETURN)return msg;
        m_rmlSearch.Process(msg,wp,lp);
        if(m_rmlLastQuery!=m_rmlSearch.get_text())FilterRml();
        return msg;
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
    const POINT pos=GetPosition();
    const bool inside=IsInside(mouse.x,mouse.y);
    const int x=mouse.x-pos.x,y=mouse.y-pos.y;
    const int action=inside?Action(x,y,m_rmlPopup,(int)m_rmlFiltered.size()-m_rmlScroll,(int)m_rmlCategories.size()-m_rmlCatScroll):None;
    if(msg==WM_MOUSEMOVE&&m_rmlPressed==Drag)
    {
        if(wp&MK_LBUTTON)MoveRml(mouse.x-m_rmlDragOffset.x,mouse.y-m_rmlDragOffset.y);
        else m_rmlPressed=None;
        return msg;
    }
    if(msg==WM_MOUSEWHEEL&&inside&&!m_rmlPopup&&Inside({387,376,226,25},x,y))
    {
        RefreshBatchLimit(true);
        const int step=(GetAsyncKeyState(VK_CONTROL)&0x8000)?100:(GetAsyncKeyState(VK_SHIFT)&0x8000)?10:1;
        if(m_batchMax>0)m_batchQuantity=LunaCraftBatch::ClampQuantity(m_batchQuantity+(static_cast<short>(HIWORD(wp))>0?step:-step),m_batchMax);
        return msg;
    }
    if(msg==WM_MOUSEWHEEL&&inside&&Inside({12,109,298,315},x,y))
    {
        const int delta=static_cast<short>(HIWORD(wp)),step=delta>0?-3:3;
        if(m_rmlPopup)m_rmlCatScroll=Clamp(m_rmlCatScroll+step,0,LastOffset((int)m_rmlCategories.size(),CategoryRows));
        else m_rmlScroll=Clamp(m_rmlScroll+step,0,LastOffset((int)m_rmlFiltered.size(),Rows));
        return msg;
    }
    if(msg==WM_LBUTTONDOWN)
    {
        ResetRmlClicks();m_rmlPressed=action;
        if(action!=Search)m_rmlSearch.SetFocus(false);
        if(m_rmlPopup&&(action==None||action==Search||action==Clear||action==Drag||action==Close))
        {
            m_rmlPopup=false;
            if(action==None){m_rmlPressed=None;return inside?msg:0;}
        }
        if(!inside)return 0;
        if(action==Drag)m_rmlDragOffset={x,y};
        else if(action==Search){m_rmlSearch.SetFocus(true);m_rmlSearch.Process(msg,wp,lp);}
        else if(action==None&&!m_rmlPopup)ProcessRmlSlots(msg,wp,lp);
        return msg;
    }
    if(msg==WM_LBUTTONUP)
    {
        const int pressed=m_rmlPressed;m_rmlPressed=None;
        if(inside&&pressed==None&&!m_rmlPopup)ProcessRmlSlots(msg,wp,lp);
        ResetRmlClicks();
        if(inside&&pressed==action)
        {
            if(action==Close){Hide();return msg;}
            if(action==Clear){m_rmlSearch.SetText("");FilterRml();}
            else if(action==Category){m_rmlPopup=!m_rmlPopup;m_rmlCatScroll=Clamp(m_rmlCategory,0,LastOffset((int)m_rmlCategories.size(),CategoryRows));}
            else if(action==Sort){m_rmlSort=(m_rmlSort+1)%3;FilterRml();}
            else if(action==Up)m_rmlScroll=Clamp(m_rmlScroll-1,0,LastOffset((int)m_rmlFiltered.size(),Rows));
            else if(action==Down)m_rmlScroll=Clamp(m_rmlScroll+1,0,LastOffset((int)m_rmlFiltered.size(),Rows));
            else if(action==CatPrev)m_rmlCatScroll=Clamp(m_rmlCatScroll-CategoryRows,0,LastOffset((int)m_rmlCategories.size(),CategoryRows));
            else if(action==CatNext)m_rmlCatScroll=Clamp(m_rmlCatScroll+CategoryRows,0,LastOffset((int)m_rmlCategories.size(),CategoryRows));
            else if(action>=CatBase&&action<CatBase+CategoryRows)
            {
                const int index=m_rmlCatScroll+action-CatBase;
                if(index<(int)m_rmlCategories.size()){m_rmlCategory=index;m_rmlPopup=false;FilterRml();}
            }
            else if(action>=RecipeBase&&action<RecipeBase+Rows)SelectRmlRecipe(m_rmlScroll+action-RecipeBase);
            else if(action==Minus||action==Plus||action==Max)
            {
                RefreshBatchLimit(true);
                if(m_batchMax>0)
                {
                    const int step=(GetAsyncKeyState(VK_CONTROL)&0x8000)?100:(GetAsyncKeyState(VK_SHIFT)&0x8000)?10:1;
                    const int requested=action==Max?m_batchMax:m_batchQuantity+(action==Plus?step:-step);
                    m_batchQuantity=LunaCraftBatch::ClampQuantity(requested,m_batchMax);
                }
            }
            else if(action==Begin&&!m_rmlPopup)StartBatch();
        }
        return inside||pressed!=None?msg:0;
    }
    if(inside&&action==None&&!m_rmlPopup&&msg!=WM_MOUSEWHEEL)ProcessRmlSlots(msg,wp,lp);
    return inside?msg:0;
}

void CMakeDLG::UpdateRml(POINT mouse)
{
    using namespace LunaRmlCrafting;
    const bool active=g_pCApp&&g_pCApp->IsActive();
    const bool normal=m_pCurrState==m_pMakeState[STATE_NORMAL];
    if(!active||(!normal&&!m_batchActive)||!(GetAsyncKeyState(VK_LBUTTON)&0x8000)){ResetRmlClicks();m_rmlPressed=None;}
    if(!active||!normal)m_rmlSearch.SetFocus(false);
    if(active&&normal&&m_rmlPressed==Drag)MoveRml(mouse.x-m_rmlDragOffset.x,mouse.y-m_rmlDragOffset.y);
    const auto* top=CTDialog::GetProcessMouseOverDialog();
    m_rmlMouse=mouse;m_rmlMouseOver=active&&IsInside(mouse.x,mouse.y)&&(!top||top==this);
    m_rmlHover=None;
    if(m_rmlMouseOver)
    {
        CTDialog::SetProcessMouseOverDialog(this);CWinCtrl::SetProcessMouseOver(true);
        const POINT pos=GetPosition();
        if(normal)m_rmlHover=Action(mouse.x-pos.x,mouse.y-pos.y,m_rmlPopup,(int)m_rmlFiltered.size()-m_rmlScroll,(int)m_rmlCategories.size()-m_rmlCatScroll);
        else if(m_batchActive&&Inside(BeginBox,mouse.x-pos.x,mouse.y-pos.y))m_rmlHover=Begin;
        if(m_rmlHover>=RecipeBase&&m_rmlHover<RecipeBase+Rows)
        {
            const int index=m_rmlScroll+m_rmlHover-RecipeBase;
            if(index<(int)m_rmlFiltered.size())
                CToolTipMgr::GetInstance().RegToolTip(mouse.x,mouse.y,m_rmlRecipes[m_rmlFiltered[index]].name.c_str());
        }
    }
    if(m_rmlLastQuery!=m_rmlSearch.get_text())FilterRml();
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this))delete command;
        else if(command->IsWaitExecSucceed())Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}

void CMakeDLG::RefreshBatchLimit(bool force)
{
    if(m_batchActive)return;
    const DWORD now=GetTickCount();
    if(!force&&!m_batchMaxDirty&&now-m_batchMaxAt<250)return;
    m_batchMaxAt=now;m_batchMaxDirty=false;
    m_batchMax=CManufacture::GetInstance().GetBatchLimit();
    m_batchQuantity=LunaCraftBatch::ClampQuantity(m_batchQuantity,m_batchMax);
}

void CMakeDLG::StartBatch()
{
    if(m_batchActive||m_pCurrState!=m_pMakeState[STATE_NORMAL]||!g_pAVATAR)return;
    auto& make=CManufacture::GetInstance();
    RefreshBatchLimit(true);
    if(m_batchMax<=0||!m_MakeItemSlot.GetIcon()||!make.CaptureBatchMaterials(m_batchMaterials))return;
    if(!g_pAVATAR->Skill_ActionCondition(make.GetSkillIndex()))return;
    auto* item=make.GetMakeItem();
    if(!item||item->IsEmpty())return;
    m_batchItemType=item->GetItem().GetTYPE();m_batchItemNo=item->GetItem().GetItemNO();
    m_batchSkill=make.GetSkillIndex();
    m_batchRequested=m_batchQuantity;
    m_batchCompleted=m_batchSuccess=m_batchFailed=0;
    m_batchActive=true;m_batchStop=m_batchQueued=false;m_batchSummary.clear();
    make.SetBatchMaterialLock(true);
    // Exactly the original, validated single-craft packet path.
    static_cast<CMakeStateNormal*>(m_pMakeState[STATE_NORMAL])->OnLButtonUp(IID_BTN_START,0,0);
    if(m_pCurrState!=m_pMakeState[STATE_WAIT])FinishBatch("not sent");
}

void CMakeDLG::CraftAttemptFinished(bool success)
{
    if(!m_batchActive||m_batchQueued)return;
    ++m_batchCompleted;
    if(success)++m_batchSuccess;else ++m_batchFailed;
    m_batchResultAt=GetTickCount();m_batchQueued=true;
}

void CMakeDLG::AdvanceBatch()
{
    if(!m_batchActive||!m_batchQueued||m_pCurrState!=m_pMakeState[STATE_RESULT])return;
    // Give the original result report time to reach the game server. Both
    // packets still use the same ordered connection. Never send speculatively.
    if(GetTickCount()-m_batchResultAt<850)return;
    m_batchQueued=false;
    if(m_batchCompleted>=m_batchRequested){FinishBatch(nullptr);return;}
    if(m_batchStop){FinishBatch("cancelled");return;}
    if(!g_pAVATAR||g_pAVATAR->Get_HP()<=0){FinishBatch("unavailable");return;}
    auto& make=CManufacture::GetInstance();
    auto* item=make.GetMakeItem();
    if(!item||item->IsEmpty()||item->GetItem().GetTYPE()!=m_batchItemType||
        item->GetItem().GetItemNO()!=m_batchItemNo||make.GetSkillIndex()!=m_batchSkill)
    {FinishBatch("recipe changed");return;}
    if(!g_pAVATAR->Skill_ActionCondition(make.GetSkillIndex()))
    {FinishBatch("resources");return;}
    const int validation=make.IsValidSendMakeItemReq();
    if(validation==2){FinishBatch("inventory full");return;}
    if(validation==3){FinishBatch("MP");return;}
    if(!make.RefillBatchMaterials(m_batchMaterials)){FinishBatch("materials");return;}
    if(!m_MakeItemSlot.GetIcon()){FinishBatch("no target");return;}
    ChangeState(STATE_NORMAL);
    static_cast<CMakeStateNormal*>(m_pMakeState[STATE_NORMAL])->OnLButtonUp(IID_BTN_START,0,0);
    if(m_pCurrState!=m_pMakeState[STATE_WAIT])FinishBatch("not sent");
}

void CMakeDLG::FinishBatch(const char* reason)
{
    m_batchActive=m_batchQueued=m_batchStop=false;m_batchMaxDirty=true;m_batchQuantity=1;
    CManufacture::GetInstance().SetBatchMaterialLock(false);
    m_batchSummary=reason?std::string("Stopped (")+reason+"): ":"Done: ";
    m_batchSummary+=std::to_string(m_batchSuccess)+" successful / "+std::to_string(m_batchFailed)+" failed";
    ChangeState(STATE_NORMAL);
}

void CMakeDLG::AbortBatch()
{
    // Existing server-error modal still controls the result state's exit.
    if(!m_batchActive)return;
    m_batchActive=m_batchQueued=m_batchStop=false;m_batchMaxDirty=true;m_batchQuantity=1;
    CManufacture::GetInstance().SetBatchMaterialLock(false);
    m_batchSummary="Server stopped: "+std::to_string(m_batchSuccess)+" successful / "+std::to_string(m_batchFailed)+" failed";
}

unsigned CMakeDLG::ProcessBatchRml(UINT msg,WPARAM wp,LPARAM lp)
{
    using namespace LunaRmlCrafting;
    if(msg==WM_KEYDOWN&&wp==VK_ESCAPE){m_batchStop=true;return 0;}
    if(msg!=WM_LBUTTONDOWN&&msg!=WM_LBUTTONUP&&msg!=WM_MOUSEMOVE)return 0;
    POINT pos=GetPosition();
    const int x=static_cast<short>(LOWORD(lp))-pos.x,y=static_cast<short>(HIWORD(lp))-pos.y;
    const bool stop=Inside(BeginBox,x,y)||Inside(CloseBox,x,y);
    if(msg==WM_LBUTTONDOWN)
    {
        m_rmlPressed=stop?Begin:None;
        return stop?msg:0;
    }
    if(msg==WM_LBUTTONUP)
    {
        const int pressed=m_rmlPressed;m_rmlPressed=None;
        if(stop&&pressed==Begin)m_batchStop=true;
        return stop||pressed==Begin?msg:0;
    }
    return stop?msg:0;
}
