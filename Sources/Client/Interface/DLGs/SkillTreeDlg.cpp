#include "stdafx.h"
#include ".\skilltreedlg.h"

#include "icon/ciconskilldummy.h"
#include "../../object.h"
#include "../../gamecommon/skill.h"

#include "expat.h"
#include "../CInfo.h"
#include "../CToolTipMgr.h"
#include "../interfacetype.h"
#include "../IO_ImageRes.h"
#include "../CTDrawImpl.h"
#include "../../Network/CNetwork.h"
#include "../../CApplication.h"
#include "../../Country.h"
#include "../../GameCommon/StringManager.h"
#include "../RmlUi/LunaRmlSkillTree.h"
#include "../../../Common/LunaSkillTreeLearn.h"
#include "TCommand.h"

void node_baseskill::clear()
{
	SAFE_DELETE( m_icon );
	if( m_texture )
		unloadTexture( m_texture );
	
	std::list<node_skill>::iterator iter;
	for( iter = m_children.begin(); iter != m_children.end(); )
	{
		SAFE_DELETE( iter->m_icon );
		iter = m_children.erase( iter );
	}
}

void startElement(void *userData, const char *name, const char **atts)
{
	s_userdata* p = (s_userdata*)userData;

	if( p->depth == 1 )///base skill
	{
		node_baseskill node_base={};
		node_base.m_index   = 0;
		node_base.m_texture = 0;
		node_base.m_icon    = 0;
		node_base.m_level   = 1;

		for( int index = 0; atts[index] != NULL; index += 2 )
		{
			if( strcmpi( atts[index],"INDEX" ) == 0 )
			{
				node_base.m_index = atoi(atts[index + 1]);
			}
			else if( strcmpi( atts[index],"OFFSETX" ) == 0 )
			{
				node_base.m_offset_x = atoi( atts[index+1] );
			}
			else if( strcmpi( atts[index],"OFFSETY" ) == 0 )
			{
				node_base.m_offset_y = atoi( atts[index+1] );
			}
			else if( strcmpi( atts[index],"IMAGE" ) == 0 )
			{
				std::string file = "3DData\\Control\\Res\\";
				file.append( atts[index+1] );

				//setDelayedLoad(0);
				node_base.m_texture = loadTexture ( file.c_str(), 
											file.c_str(),
											1, 
											0 );
				//		ShowChild( IID_TEXT_HOWKER );setDelayedLoad(1);
			}
		}
		
		node_base.m_icon = CSkillTreeDlg::MakeIcon( node_base.m_index , node_base.m_level , 0 ) ;

		p->base_skills.push_back( node_base );
	}
	else if( p->depth > 1 && !(p->base_skills.empty()) )
	{
		node_skill node={};

		node.m_index       = 0;
		node.m_offset_x    = 0;
		node.m_offset_y    = 0;
		node.m_level       = 1;
		node.m_level_limit = 0;

		for( int index = 0; atts[index] != NULL; index += 2 )
		{
			if( strcmpi( atts[index],"INDEX" ) == 0 )
			{
				node.m_index = atoi(atts[index + 1]);
			}
			else if( strcmpi( atts[index],"OFFSETX" ) == 0 )
			{
				node.m_offset_x = atoi( atts[index+1] );
			}
			else if( strcmpi( atts[index],"OFFSETY" ) == 0 )
			{
				node.m_offset_y = atoi( atts[index+1] );
			}
			else if( strcmpi( atts[index],"LEVEL" ) == 0 )
			{
				node.m_level = atoi( atts[index+1] );
			}
			else if( strcmpi( atts[index],"LIMITLEVEL") == 0 )
			{
				node.m_level_limit = atoi( atts[index+1] );
			}
		}

		node.m_icon = CSkillTreeDlg::MakeIcon( node.m_index, node.m_level, node.m_level_limit ) ;
		p->base_skills.back().m_children.push_back( node );
	}

	p->depth += 1;
}

void endElement(void *userData, const char *name)
{
	s_userdata* p = (s_userdata*)userData;
	p->depth -= 1;
}


CSkillTreeDlg::CSkillTreeDlg(void)
{
	m_userdata.clear();
}

CSkillTreeDlg::~CSkillTreeDlg(void)
{
    m_userdata.clear();
}

void CSkillTreeDlg::Show()
{
    CTDialog::Show();
    m_userdata.clear();
    m_legacyLoaded=false;
    m_family=-1;
    m_tab=0; m_selected=0; m_scroll=0;
    m_detailReset=true;
    RmlRefreshFamily();
}

void CSkillTreeDlg::LoadLegacy()
{
    if (m_legacyLoaded || !g_pAVATAR) return;
    m_legacyLoaded=true;

	char buf[MAX_PATH];
	XML_Parser parser = XML_ParserCreate(NULL);
	int done;
    if (!parser) return;


	XML_SetUserData(parser, &m_userdata);
	XML_SetElementHandler(parser, startElement, endElement);
	HideChild( IID_TEXT_SOLDIER	);
	HideChild( IID_TEXT_MUSE );
	HideChild( IID_TEXT_HOWKER );
	HideChild( IID_TEXT_DEALER );
	

	FILE* pFile = NULL;
	switch( g_pAVATAR->Get_JOB() / 100 )
	{
	case 1:
		ShowChild( IID_TEXT_SOLDIER	);
		pFile = fopen( "3DData\\Control\\xml\\skilltree_soldier.xml","r" );
		break;
	case 2:
		ShowChild( IID_TEXT_MUSE );
		pFile = fopen( "3DData\\Control\\xml\\skilltree_muse.xml","r" );
		break;
	case 3:
		ShowChild( IID_TEXT_HOWKER );
		pFile = fopen( "3DData\\Control\\xml\\skilltree_howker.xml","r" );
		break;
	case 4:
		ShowChild( IID_TEXT_DEALER );
		pFile = fopen( "3DData\\Control\\xml\\skilltree_dealer.xml","r" );
		break;
	default:
		break;
	}
	if (!pFile) { XML_ParserFree(parser); return; }

	do 
	{
		size_t len = fread(buf, 1, sizeof(buf), pFile );
		done = len < sizeof(buf);
		if (!XML_Parse(parser, buf, len, done)) 
		{
			XML_ParserFree(parser); fclose(pFile); m_userdata.clear(); return;
		}
	} while (!done);

	XML_ParserFree(parser);

	fclose( pFile );

	///Make Skill Icons from m_userdata;


	MoveWindow( m_sPosition );
}

void CSkillTreeDlg::Hide()
{
    RmlRestore();
    m_legacyLoaded=false;
	CTDialog::Hide();
	///clear skill icons
	m_userdata.clear();

}

void CSkillTreeDlg::Draw()
{
	if( !IsVision() ) return;
    if (RmlDraw()) return;
    LoadLegacy();
	CTDialog::Draw();
	if( !m_userdata.base_skills.empty() )
	{
		std::list< node_baseskill >::iterator iter_base = m_userdata.base_skills.begin();

		if (!iter_base->m_texture || !iter_base->m_icon) return;

		D3DXMATRIX mat;	
		D3DXMatrixTranslation( &mat, (float)m_sPosition.x + 20, (float)m_sPosition.y + 75, 0 );

		::setTransformSprite( mat );
		::drawSprite( iter_base->m_texture, 
						NULL,
						NULL,
						&D3DXVECTOR3( 0, 0, 0 ),								
						D3DCOLOR_RGBA( 255, 255, 255, 255 ) );

		for( iter_base = m_userdata.base_skills.begin(); iter_base != m_userdata.base_skills.end(); ++iter_base )
		{
			if (iter_base->m_icon) iter_base->m_icon->Draw();
		}

		iter_base = m_userdata.base_skills.begin();
		std::list<node_skill>::iterator iter_children;
		for( iter_children = iter_base->m_children.begin(); iter_children != iter_base->m_children.end(); ++iter_children )
		{
			if (iter_children->m_icon) iter_children->m_icon->Draw();
		}
	}
}

CIconSkill* CSkillTreeDlg::MakeIcon( int skillindex, int level, int level_limit )
{
	if( !g_pAVATAR || !LunaSkillTreeLearn::Valid(skillindex+level-1)) return NULL;
	if( CSkillSlot* pSlot = g_pAVATAR->GetSkillSlot() )
	{
		CSkill* pSkill = pSlot->GetSkillByBaseSkillIDX( skillindex );
		if( pSkill && level_limit && pSkill->GetSkillLevel() > level_limit )
		{
			CIconSkillDummy* pIcon = new CIconSkillDummy( skillindex + level_limit - 1 );		
			pIcon->SetDrawColor( D3DCOLOR_ARGB( 255,255,255,255 ) );
			return pIcon;
		}
		else if( pSkill && pSkill->GetSkillLevel() >= level )///이미 배운 스킬이라면 SkillSlot의 CSkill로 CIconSkill를 생성해서 리턴한다.
			return new CIconSkill( pSkill->GetSkillSlot() );
		else///안배운 스킬이라면 CIconSkillDummy를 리턴한다.
			return new CIconSkillDummy( skillindex + level - 1 );
	}

	return NULL;
}
void CSkillTreeDlg::MoveWindow( POINT pt )
{
	CTDialog::MoveWindow( pt );
	std::list< node_baseskill >::iterator iter_base;
	std::list<node_skill>::iterator iter_children;
	POINT ptDraw;
	for( iter_base = m_userdata.base_skills.begin(); iter_base != m_userdata.base_skills.end(); ++iter_base )
	{
		ptDraw.x = m_sPosition.x + iter_base->m_offset_x;
		ptDraw.y = m_sPosition.y + iter_base->m_offset_y;
		if( iter_base->m_icon )
			iter_base->m_icon->SetPosition( ptDraw );

		for( iter_children = iter_base->m_children.begin(); iter_children != iter_base->m_children.end(); ++iter_children )
		{
			ptDraw.x = m_sPosition.x + iter_children->m_offset_x;
			ptDraw.y = m_sPosition.y + iter_children->m_offset_y;

			if( iter_children->m_icon )
				iter_children->m_icon->SetPosition( ptDraw );
		}
	}
}

unsigned CSkillTreeDlg::Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
	if( !IsVision() ) return 0;
    if (m_rmlActive)
    {
        if (LunaRmlDx9::IsReady() && LunaRmlSkillTree::Fits(::getScreenWidth(),::getScreenHeight()))
            return RmlProcess(uiMsg,wParam,lParam);
        RmlRestore();
    }
	if( unsigned uiProcID = CTDialog::Process( uiMsg, wParam ,lParam ) )
	{
		switch( uiMsg )
		{
		case WM_LBUTTONUP:
			switch( uiProcID )
			{
			case IID_BTN_ICONIZE:
				break;
			case IID_BTN_CLOSE:
				Hide();
				break;
			default:
				break;
			}
			break;
		case WM_LBUTTONDOWN:
			{
				POINT pt = { LOWORD( lParam ), HIWORD( lParam ) };
				std::list< node_baseskill >::iterator iter_base, iter_begin ;
				for( iter_base = m_userdata.base_skills.begin(); iter_base != m_userdata.base_skills.end(); ++iter_base )
				{
					if( iter_base->m_icon && iter_base->m_icon->IsInside( pt ) )
					{
						iter_begin = m_userdata.base_skills.begin();
						int offset_x = iter_base->m_offset_x;
						int offset_y = iter_base->m_offset_y;
						
						iter_base->m_offset_x = iter_begin->m_offset_x;
						iter_base->m_offset_y = iter_begin->m_offset_y;

						iter_begin->m_offset_x = offset_x;
						iter_begin->m_offset_y = offset_y;
						
						node_baseskill node = *iter_base;

						m_userdata.base_skills.erase( iter_base );
						m_userdata.base_skills.push_front( node );
						MoveWindow( m_sPosition );
						return uiMsg;
					}
				}		
			}
		default:
			break;
		}
		return uiMsg;
	}
	return 0;
}

void CSkillTreeDlg::Update( POINT ptMouse )
{
	if( !IsVision() ) return;

	CTDialog::Update( ptMouse );

	if( CTDialog* pDlg = CTDialog::GetProcessMouseOverDialog() )
		if( pDlg != (CTDialog*)this )
			return;


	CInfo	ToolTip;
	ToolTip.Clear();
	

	std::list< node_baseskill >::iterator iter_base;

	for( iter_base = m_userdata.base_skills.begin();iter_base != m_userdata.base_skills.end(); ++iter_base )
	{
		if( iter_base->m_icon && iter_base->m_icon->IsInside( ptMouse ) )
		{
			iter_base->m_icon->GetToolTip( ToolTip ,DLG_TYPE_SKILLTREE, INFO_STATUS_DETAIL );
			ptMouse.x += 20;
			ToolTip.SetPosition( ptMouse );

			if( !ToolTip.IsEmpty() )
				CToolTipMgr::GetInstance().RegistInfo( ToolTip );

			return;
		}
	}

	
	if( !m_userdata.base_skills.empty() )
	{
		iter_base = m_userdata.base_skills.begin();
		std::list<node_skill>::iterator iter_children;
		for( iter_children = iter_base->m_children.begin(); iter_children != iter_base->m_children.end(); ++iter_children )
		{
			if( iter_children->m_icon && iter_children->m_icon->IsInside( ptMouse ) )
			{
				iter_children->m_icon->GetToolTip( ToolTip, DLG_TYPE_SKILLTREE, INFO_STATUS_DETAIL );
				ptMouse.x += 20;
				ToolTip.SetPosition( ptMouse );
				if( !ToolTip.IsEmpty() )
					CToolTipMgr::GetInstance().RegistInfo( ToolTip );

				return;
			}
		}

	}
}

void CSkillTreeDlg::Update( CObservable* pObservable, CTObject* pObj )
{
	if (!m_legacyLoaded) return;
	assert( pObservable );
	assert( pObj );

	if( pObj == NULL || strcmp( pObj->toString(), "CTEventSkill" ) )
	{
		assert( 0 && "Invalid Event Type or Null" );
		return;
	}

	CTEventSkill* pEvent = (CTEventSkill*)pObj;

	int iSkillSlotIndex = pEvent->GetIndex();
	int iPage = iSkillSlotIndex / MAX_LEARNED_SKILL_PER_PAGE;


	switch( pEvent->GetID() )
	{
	case CTEventSkill::EID_ADD_SKILL :
		{
			AddSkill( iSkillSlotIndex );
			break;
		}
	case CTEventSkill::EID_DEL_SKILL :
		{
			RemoveSkill( iSkillSlotIndex );
			break;
		}
	case CTEventSkill::EID_LEVELUP:
		LevelupSkill( iSkillSlotIndex );
		break;
	default:
		assert( 0 && "Invalid Event Skill Type");
		break;
	}
}

void CSkillTreeDlg::LevelupSkill( int skillslotindex )
{
	if( !g_pAVATAR ) return ;
	CSkillSlot* pSlot = g_pAVATAR->GetSkillSlot();
	assert( pSlot );
	if( pSlot == NULL ) return;

	CSkill* pSkill = pSlot->GetSkill( skillslotindex );

	assert( pSkill );
	if( pSkill == NULL ) 
		return;
	
	int base_skillindex = SKILL_1LEV_INDEX ( pSkill->GetSkillIndex() );
	
	std::list< node_baseskill >::iterator iter_base;
	std::list< node_skill >::iterator iter_child;
	
	for( iter_base = m_userdata.base_skills.begin();iter_base != m_userdata.base_skills.end(); ++iter_base )
	{
		if( iter_base->m_index == base_skillindex && iter_base->m_level == pSkill->GetSkillLevel())
		{
			assert( iter_base->m_icon );
			SAFE_DELETE( iter_base->m_icon );
			iter_base->m_icon = new CIconSkill( skillslotindex );
			MoveWindow( m_sPosition );
		}

		for( iter_child = iter_base->m_children.begin(); iter_child != iter_base->m_children.end(); ++iter_child )
		{
			if( iter_child->m_index == base_skillindex )
			{
				if( iter_child->m_level == pSkill->GetSkillLevel() )
				{
					assert( iter_child->m_icon );
					SAFE_DELETE( iter_child->m_icon );
					iter_child->m_icon = new CIconSkill( skillslotindex );
					MoveWindow( m_sPosition );
				}
				else if( iter_child->m_level_limit && iter_child->m_level_limit + 1 == pSkill->GetSkillLevel() )
				{
					assert( iter_child->m_icon );
					SAFE_DELETE( iter_child->m_icon );
					iter_child->m_icon = new CIconSkillDummy( pSkill->GetSkillIndex() - 1 );
					iter_child->m_icon->SetDrawColor( D3DCOLOR_ARGB( 255,255,255,255 ) );
					MoveWindow( m_sPosition );
				}
			}
		}
	}
}
void CSkillTreeDlg::AddSkill( int skillslotindex )
{
	if( !g_pAVATAR ) return ;
	CSkillSlot* pSlot = g_pAVATAR->GetSkillSlot();
	assert( pSlot );
	if( pSlot == NULL ) return;

	CSkill* pSkill = pSlot->GetSkill( skillslotindex );

	assert( pSkill );
	if( pSkill == NULL ) 
		return;
	
	int base_skillindex = SKILL_1LEV_INDEX ( pSkill->GetSkillIndex() );
	
	std::list< node_baseskill >::iterator iter_base;
	std::list< node_skill >::iterator iter_child;
	
	for( iter_base = m_userdata.base_skills.begin();iter_base != m_userdata.base_skills.end(); ++iter_base )
	{
		if( iter_base->m_index == base_skillindex && iter_base->m_level <= pSkill->GetSkillLevel() )
		{
			assert( iter_base->m_icon );
			SAFE_DELETE( iter_base->m_icon );
			iter_base->m_icon = new CIconSkill( skillslotindex );
			MoveWindow( m_sPosition );
		}

		for( iter_child = iter_base->m_children.begin(); iter_child != iter_base->m_children.end(); ++iter_child )
		{
			if( iter_child->m_index == base_skillindex )
			{
				if( iter_child->m_level <= pSkill->GetSkillLevel() )
				{
					assert( iter_child->m_icon );
					SAFE_DELETE( iter_child->m_icon );
					iter_child->m_icon = new CIconSkill( skillslotindex );
					MoveWindow( m_sPosition );
				}
			}
		}
	}
}

void CSkillTreeDlg::RemoveSkill( int skillslotindex )
{
	if( !g_pAVATAR ) return ;
	CSkillSlot* pSlot = g_pAVATAR->GetSkillSlot();
	assert( pSlot );
	if( pSlot == NULL ) return;

	CSkill* pSkill = pSlot->GetSkill( skillslotindex );

	assert( pSkill );
	if( pSkill == NULL ) 
		return;
	
	int base_skillindex = SKILL_1LEV_INDEX ( pSkill->GetSkillIndex() );
	
	std::list< node_baseskill >::iterator iter_base;
	std::list< node_skill >::iterator iter_child;
	
	for( iter_base = m_userdata.base_skills.begin();iter_base != m_userdata.base_skills.end(); ++iter_base )
	{
		if( iter_base->m_index == base_skillindex )
		{
			assert( iter_base->m_icon );
			SAFE_DELETE( iter_base->m_icon );
			iter_base->m_icon = new CIconSkillDummy( iter_base->m_index );
			MoveWindow( m_sPosition );
		}

		for( iter_child = iter_base->m_children.begin(); iter_child != iter_base->m_children.end(); ++iter_child )
		{
			if( iter_child->m_index == base_skillindex )
			{
				assert( iter_child->m_icon );
				SAFE_DELETE( iter_child->m_icon );
				iter_child->m_icon = new CIconSkillDummy( iter_child->m_index );
				MoveWindow( m_sPosition );
			}
		}
	}
}

// ==========================================================================
// LunaROSE RmlUi skill tree. LIST_SKILL / LIST_CLASS are authoritative.
// The old XML tree is retained only as a renderer fallback.
// ==========================================================================
namespace
{
    using namespace LunaRmlSkillTree;
    using namespace LunaSkillTreeLearn;
    enum TreeHit { None=0, Drag=1, Exit=2, Prev=3, More=4, Buy=5, Tab0=10, Node0=100 };

    int Learned(int base,int* slot=nullptr)
    {
        if(slot) *slot=-1;
        if(!g_pAVATAR || !Valid(base)) return 0;
        for(int i=0;i<MAX_LEARNED_SKILL_CNT;++i)
        {
            const int id=g_pAVATAR->m_Skills.m_nSkillINDEX[i];
            if(Valid(id) && SKILL_1LEV_INDEX(id)==base)
            { if(slot) *slot=i; return id; }
        }
        return 0;
    }
    int Next(int current)
    {
        if(!Valid(current)) return 0;
        const int base=SKILL_1LEV_INDEX(current), level=SKILL_LEVEL(current)+1;
        if(Valid(current+1) && SKILL_1LEV_INDEX(current+1)==base && SKILL_LEVEL(current+1)==level)
            return current+1;
        for(int i=1;i<g_SkillList.Get_SkillCNT() && i<=32767;++i)
            if(SKILL_1LEV_INDEX(i)==base && SKILL_LEVEL(i)==level) return i;
        return 0;
    }
    std::string Name(int id)
    {
        if(!Valid(id)) return "Unknown skill";
        auto name=Escape(SKILL_NAME(id));
        return name.empty()?"Skill "+Num(id):name;
    }
    struct Purchase
    {
        int base=0,current=0,target=0,slot=-1,points=0;
        long long zuly=0;
        bool enabled=false;
        const char* status="Select a skill";
    };
    Purchase Check(int base)
    {
        Purchase p;
        p.base=base;
        if(!g_pAVATAR || !Base(base)) return p;
        p.current=Learned(base,&p.slot);
        p.target=p.current?Next(p.current):base;
        if(!p.target) { p.status="Maximum level"; return p; }
        p.points=SKILL_NEED_LEVELUPPOINT(p.target);
        if(p.current && CCountry::GetSingleton().IsApplyNewVersion())
            p.zuly=static_cast<long long>(SKILL_LEVELUP_NEED_ZULY(p.target))*100;
        if(!SafeRequirements(p.target)||p.points<0||p.zuly<0)
        { p.status="Invalid skill data"; return p; }
        if(g_pAVATAR->Get_HP()<=0) { p.status="Unavailable while defeated"; return p; }
        if(!p.current && !Purchasable(base))
        { p.status="Learn using the original method"; return p; }
        if(p.current && (p.slot<0 || p.slot>=MAX_LEARNED_SKILL_CNT ||
            SKILL_TAB_TYPE(p.target)!=SKILL_TAB_TYPE(p.current)))
        { p.status="Invalid skill slot"; return p; }
        if(!p.current && g_pAVATAR->Skill_FindEmptySlot(static_cast<short>(base))<0)
        { p.status="No free skill slots"; return p; }
        if((!p.current && !Job(base,g_pAVATAR->Get_JOB())) ||
            !g_pAVATAR->Skill_CheckJOB(static_cast<short>(p.target)))
        { p.status="Required class or union not met"; return p; }
        if(!g_pAVATAR->Skill_CheckLearnedSKILL(static_cast<short>(p.target)))
        { p.status="Learn the prerequisite skills first"; return p; }
        if(!g_pAVATAR->Skill_CheckNeedABILITY(static_cast<short>(p.target)))
        { p.status="Requirements not met"; return p; }
        if(p.points>g_pAVATAR->GetCur_SkillPOINT())
        { p.status="Not enough skill points"; return p; }
        if(p.zuly>g_pAVATAR->Get_MONEY())
        { p.status="Not enough Zuly"; return p; }
        const bool ok=p.current?
            g_pAVATAR->Skill_LevelUpCondition(static_cast<short>(p.current),static_cast<short>(p.target))==RESULT_SKILL_LEVELUP_SUCCESS:
            g_pAVATAR->Skill_LearnCondition(static_cast<short>(p.target))==RESULT_SKILL_LEARN_SUCCESS;
        p.enabled=ok;
        p.status=ok?(p.current?"Ready to upgrade":"Ready to learn"):"Requirements not met";
        return p;
    }
    std::string DetailMarkup(const Purchase& p,bool pending)
    {
        if(!p.base) return "<div class=\"detail-info\">Select a skill to see its requirements and learn or upgrade it.</div>";
        std::string r="<div class=\"detail-title\">"+Name(p.base)+"</div>";
        r+="<div>Level: "+Num(p.current?SKILL_LEVEL(p.current):0);
        if(p.target) r+=" &gt; "+Num(SKILL_LEVEL(p.target));
        r+="</div><div class=\"detail-section\">";
        r+=SKILL_TAB_TYPE(p.base)==1?"Active skill":"Passive skill";
        r+="</div>";
        const int show=p.target?p.target:(p.current?p.current:p.base);
        if(!Valid(show)) return r;
        if(p.target)
        {
            r+="<div>Skill points: <span class=\"";
            r+=p.points<=g_pAVATAR->GetCur_SkillPOINT()?"detail-good":"detail-bad";
            r+="\">"+Num(p.points)+"</span></div>";
            if(p.zuly>0)
                r+="<div>Zuly: "+std::to_string(p.zuly)+"</div>";
        }
        r+="<div class=\"detail-section\">Requirements</div>";
        if(ClassSet(show))
        {
            r+="<div>"+Escape(CLASS_NAME(SKILL_AVAILBLE_CLASS_SET(show)))+"</div>";
        }
        for(int i=0;i<SKILL_NEED_ABILITY_TYPE_CNT;++i)
        {
            const int a=SKILL_NEED_ABILITY_TYPE(show,i);
            if(a<=0||a>=AT_MAX) continue;
            const int value=SKILL_NEED_ABILITY_VALUE(show,i);
            const bool met=g_pAVATAR->Skill_GetAbilityValue(static_cast<short>(a))>=value;
            r+="<div class=\""+std::string(met?"detail-good":"detail-bad")+"\">"+
                Escape(CStringManager::GetSingleton().GetAbility(a))+": "+Num(value)+"</div>";
        }
        for(int i=0;i<SKILL_NEED_SKILL_CNT;++i)
        {
            const int id=SKILL_NEED_SKILL_INDEX(show,i);
            if(!Valid(id)) continue;
            const int base=SKILL_1LEV_INDEX(id), need=SKILL_NEDD_SKILL_LEVEL(show,i);
            const int got=Learned(base);
            const bool met=got && SKILL_LEVEL(got)>=need;
            r+="<div class=\""+std::string(met?"detail-good":"detail-bad")+"\">"+
                Name(base)+" Lv. "+Num(need)+"</div>";
        }
        r+="<div class=\"detail-section\">Description</div><div>"+
            Escape(SKILL_DESC(show))+"</div>";
        r+="<div class=\"detail-section\">Status</div><div class=\""+
            std::string(p.enabled?"detail-good":"detail-info")+"\">"+
            (pending?"Waiting for server...":p.status)+"</div>";
        return r;
    }
    bool TooltipSafe(int id)
    {
        if(!SafeRequirements(id)) return false;
        for(int i=0;i<SKILL_NEED_SKILL_CNT;++i)
        {
            const int req=SKILL_NEED_SKILL_INDEX(id,i);
            if(!req) continue;
            const int need=SKILL_NEDD_SKILL_LEVEL(id,i);
            const int index=req+need-1;
            if(need<=0 || !Valid(index) || SKILL_1LEV_INDEX(index)!=SKILL_1LEV_INDEX(req)) return false;
        }
        return true;
    }
    void DrawIcon(int id,POINT pos,bool learned)
    {
        if(!Valid(id)) return;
        const int graphic=SKILL_ICON_NO(id);
        CImageRes* res=CImageResManager::GetSingleton().GetImageRes(IMAGE_RES_SKILL_ICON);
        if(!res||graphic<0||graphic>=res->GetSpriteCount()) return;
        stTexture* texture=res->GetTexture(graphic);
        if(!texture||!texture->m_Texture||!res->GetSprite(graphic)) return;
        g_DrawImpl.Draw(pos.x,pos.y,IMAGE_RES_SKILL_ICON,graphic,
            learned?D3DCOLOR_RGBA(255,255,255,255):D3DCOLOR_RGBA(128,128,128,255));
    }
}

void CSkillTreeDlg::RmlBuild()
{
    using namespace LunaRmlSkillTree;
    using namespace LunaSkillTreeLearn;
    m_nodes.clear();
    if(g_pAVATAR)
    {
        for(int id=1;id<g_SkillList.Get_SkillCNT() && id<=32767;++id)
        {
            if(!Base(id) || (m_tab && SKILL_TAB_TYPE(id)!=m_tab)) continue;
            // Keep the Dealer's missing Jewel Item Craft visible even if an
            // older data set has an incorrect/missing class collection.
            const char* raw=SKILL_NAME(id);
            const bool jewel=m_family==4 && raw && _stricmp(raw,"Jewel Item Craft")==0;
            if(!Family(id,m_family) && !jewel) continue;
            Node n; n.base=id;
            for(int i=0;i<SKILL_NEED_SKILL_CNT;++i)
            {
                const int need=SKILL_NEED_SKILL_INDEX(id,i);
                if(Valid(need))
                {
                    const int base=SKILL_1LEV_INDEX(need);
                    if(Valid(base) && base!=id &&
                        std::find(n.parents.begin(),n.parents.end(),base)==n.parents.end())
                        n.parents.push_back(base);
                }
            }
            m_nodes.push_back(n);
        }
    }
    m_rows=Layout(m_nodes);
    const int selected=Index(m_nodes,m_selected);
    if(selected<0) m_selected=m_nodes.empty()?0:m_nodes.front().base;
    const int index=Index(m_nodes,m_selected);
    m_scroll=index>=0?Clamp(m_nodes[index].row,0,Last(m_rows)):0;
    m_detailReset=true;
    m_hover=m_pressed=None;
}

void CSkillTreeDlg::RmlRefreshFamily()
{
    const int f=g_pAVATAR?g_pAVATAR->Get_JOB()/100:0;
    if(f==m_family) return;
    m_family=f; m_tab=0; m_selected=0; m_pendingBase=m_pendingTarget=0;
    RmlBuild();
}

void CSkillTreeDlg::RmlMove(int x,int y)
{
    using namespace LunaRmlSkillTree;
    const POINT offset=GetOffset();
    POINT parent={Clamp(x,0,::getScreenWidth()>Width?::getScreenWidth()-Width:0)-offset.x,
        Clamp(y,0,::getScreenHeight()>Height?::getScreenHeight()-Height:0)-offset.y};
    CTDialog::MoveWindow(parent);
}

bool CSkillTreeDlg::RmlApply()
{
    using namespace LunaRmlSkillTree;
    if(!m_rmlActive)
    {
        m_oldWidth=GetWidth(); m_oldHeight=GetHeight();
        SetWidth(Width); SetHeight(Height); m_rmlActive=true;
        m_pressed=m_hover=None; m_wheel=0;
    }
    const POINT pos=GetPosition();
    if(pos.x<0||pos.y<0||pos.x+Width>::getScreenWidth()||pos.y+Height>::getScreenHeight())
        RmlMove(pos.x,pos.y);
    RmlRefreshFamily();
    return true;
}

void CSkillTreeDlg::RmlRestore()
{
    if(!m_rmlActive) return;
    const POINT pos=GetPosition(), offset=GetOffset();
    SetWidth(m_oldWidth); SetHeight(m_oldHeight);
    POINT parent={pos.x-offset.x,pos.y-offset.y}; MoveWindow(parent);
    m_rmlActive=false; m_pressed=m_hover=None;
}

void CSkillTreeDlg::RmlScrollTo(int value)
{
    using namespace LunaRmlSkillTree;
    m_scroll=Clamp(value,0,Last(m_rows));
    m_pressed=m_hover=None;
}

int CSkillTreeDlg::RmlHit(POINT mouse)
{
    using namespace LunaRmlSkillTree;
    const POINT pos=GetPosition();
    const int x=mouse.x-pos.x,y=mouse.y-pos.y;
    if(Inside(Close,x,y)) return Exit;
    if(Inside(Header,x,y)) return Drag;
    if(Inside(Up,x,y)) return Prev;
    if(Inside(Down,x,y)) return More;
    if(Inside(Action,x,y)) return Buy;
    for(int t=0;t<3;++t) if(Inside(Tab(t),x,y)) return Tab0+t;
    for(int i=0;i<(int)m_nodes.size();++i)
        if(Visible(m_nodes[i],m_scroll) && Inside(Card(m_nodes[i].row,m_nodes[i].col,m_scroll),x,y))
            return Node0+i;
    return None;
}

bool CSkillTreeDlg::RmlDraw()
{
    using namespace LunaRmlSkillTree;
    using namespace LunaSkillTreeLearn;
    View view;
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    if(!g_pAVATAR || !LunaRmlSkillTree::Ensure(sw,sh,view) || !RmlApply())
    { RmlRestore(); return false; }
    if(m_pendingBase && (Learned(m_pendingBase)==m_pendingTarget || GetTickCount()-m_pendingAt>=3000))
        m_pendingBase=m_pendingTarget=0;

    const POINT pos=GetPosition();
    Px(view.Get("panel"),"left",pos.x); Px(view.Get("panel"),"top",pos.y);
    Button(view.Get("close"),Close,Exit,m_hover,m_pressed);
    const char* tabs[]={"all","active","passive"};
    for(int t=0;t<3;++t) Button(view.Get(tabs[t]),Tab(t),Tab0+t,m_hover,m_pressed,m_tab==t);
    const char* names[]={"Visitor","Soldier","Muse","Hawker","Dealer"};
    Text(view.Get("family"),m_family>=0&&m_family<=4?names[m_family]:"Unknown");
    Text(view.Get("sp"),"Skill points: "+Num(g_pAVATAR->GetCur_SkillPOINT()));
    Button(view.Get("up"),Up,Prev,m_hover,m_pressed,false,m_scroll>0);
    Button(view.Get("down"),Down,More,m_hover,m_pressed,false,m_scroll<Last(m_rows));
    Text(view.Get("page"),m_rows?
        "Rows "+Num(m_scroll+1)+"-"+Num(Clamp(m_scroll+Rows,0,m_rows))+" of "+Num(m_rows):"No skills");
    LunaRmlSkill::Show(view.Get("empty"),m_nodes.empty());

    std::string graph;
    // Draw only full visible cards and their actual prerequisite connectors.
    for(const auto& n:m_nodes) if(Visible(n,m_scroll))
        for(int parent:n.parents)
        {
            const int i=Index(m_nodes,parent);
            if(i<0||!Visible(m_nodes[i],m_scroll)||m_nodes[i].row>=n.row) continue;
            const Rect a=Card(m_nodes[i].row,m_nodes[i].col,m_scroll),b=Card(n.row,n.col,m_scroll);
            const int ax=a.x+a.w/2,bx=b.x+b.w/2,mid=a.y+a.h+9;
            int requirement=1;
            for(int k=0;k<SKILL_NEED_SKILL_CNT;++k)
            {
                const int req=SKILL_NEED_SKILL_INDEX(n.base,k);
                if(Valid(req)&&SKILL_1LEV_INDEX(req)==parent)
                    requirement=SKILL_NEDD_SKILL_LEVEL(n.base,k);
            }
            const int learned=Learned(parent);
            const bool met=learned&&SKILL_LEVEL(learned)>=requirement;
            Line(graph,ax,a.y+a.h,ax,mid,met);
            Line(graph,ax,mid,bx,mid,met);
            Line(graph,bx,mid,bx,b.y,met);
        }
    for(int i=0;i<(int)m_nodes.size();++i)
    {
        const Node& n=m_nodes[i]; if(!Visible(n,m_scroll)) continue;
        const Rect b=Card(n.row,n.col,m_scroll);
        const int learned=Learned(n.base);
        graph+="<div class=\"tree-node";
        graph+=learned?" is-learned":" is-locked";
        if(n.base==m_selected) graph+=" is-selected";
        if(m_hover==Node0+i) graph+=" is-hover";
        graph+="\" style=\""+Position(b.x,b.y,b.w-2,b.h-2)+"\">";
        graph+="<div class=\"tree-icon\"></div><div class=\"tree-name\">"+Name(n.base)+
            "</div><div class=\"tree-state\">"+(learned?"Lv. "+Num(SKILL_LEVEL(learned)):"Not learned")+"</div></div>";
    }
    Text(view.Get("graph"),graph);
    const Purchase p=Check(m_selected);
    const bool pending=m_pendingBase!=0;
    Text(view.Get("detail_body"),DetailMarkup(p,pending));
    if(m_detailReset) { view.Get("detail")->SetScrollTop(0); m_detailReset=false; }
    Text(view.Get("action"),pending?"Waiting...":!p.base?"Learn":!p.target?"Max level":p.current?"Upgrade":"Learn");
    Button(view.Get("action"),Action,Buy,m_hover,m_pressed,true,p.enabled&&!pending);
    if(!::flushSprite() || !LunaRmlDx9::RenderContext(view.context,sw,sh))
    { RmlRestore(); return false; }
    for(const auto& n:m_nodes) if(Visible(n,m_scroll))
    {
        const Rect b=Card(n.row,n.col,m_scroll);
        const int learned=Learned(n.base);
        DrawIcon(learned?learned:n.base,{pos.x+b.x+5,pos.y+b.y+6},learned!=0);
    }
    return true;
}

void CSkillTreeDlg::RmlBuy()
{
    if(m_pendingBase && GetTickCount()-m_pendingAt<3000) return;
    const Purchase p=Check(m_selected);
    if(!p.enabled || !g_pNet) return;
    m_pendingBase=p.base; m_pendingTarget=p.target; m_pendingAt=GetTickCount();
    if(p.current) g_pNet->Send_cli_SKILL_LEVELUP_REQ(static_cast<BYTE>(p.slot),static_cast<short>(p.target));
    else g_pNet->Send_cli_SKILL_LEARN_REQ(static_cast<short>(p.target));
}

unsigned CSkillTreeDlg::RmlProcess(UINT msg,WPARAM wParam,LPARAM lParam)
{
    using namespace LunaRmlSkillTree;
    switch(msg)
    {
    case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK: case WM_MOUSEWHEEL: break;
    default: return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lParam)),static_cast<short>(HIWORD(lParam))};
    if(msg==WM_MOUSEWHEEL && (!g_pCApp || !ScreenToClient(g_pCApp->GetHWND(),&mouse))) return 0;
    const bool inside=IsInside(mouse.x,mouse.y),captured=m_pressed==Drag;
    if(!inside&&!captured)
    { if(msg==WM_LBUTTONUP) m_pressed=None; return 0; }
    const POINT pos=GetPosition();
    const int hit=inside?RmlHit(mouse):None;
    m_hover=hit;
    if(msg==WM_MOUSEWHEEL)
    {
        const int delta=static_cast<short>(HIWORD(wParam));
        if(Inside(Detail,mouse.x-pos.x,mouse.y-pos.y))
        {
            View v;
            if(LunaRmlSkillTree::Ensure(::getScreenWidth(),::getScreenHeight(),v))
            {
                auto* d=v.Get("detail");
                d->SetScrollTop((std::max)(0.0f,(std::min)(d->GetScrollHeight()-d->GetClientHeight(),d->GetScrollTop()-delta*0.5f)));
            }
        }
        else
        {
            m_wheel+=delta; const int steps=m_wheel/WHEEL_DELTA; m_wheel%=WHEEL_DELTA;
            if(steps) RmlScrollTo(m_scroll-steps);
        }
    }
    else if(msg==WM_LBUTTONDOWN)
    {
        m_pressed=hit;
        if(hit==Drag) m_dragOffset={mouse.x-pos.x,mouse.y-pos.y};
    }
    else if(msg==WM_MOUSEMOVE && captured)
        RmlMove(mouse.x-m_dragOffset.x,mouse.y-m_dragOffset.y);
    else if(msg==WM_LBUTTONUP)
    {
        const int pressed=m_pressed; m_pressed=None;
        if(hit==pressed)
        {
            if(hit==Exit) Hide();
            else if(hit==Prev) RmlScrollTo(m_scroll-1);
            else if(hit==More) RmlScrollTo(m_scroll+1);
            else if(hit==Buy) RmlBuy();
            else if(hit>=Tab0 && hit<Tab0+3)
            { m_tab=hit-Tab0; RmlBuild(); }
            else if(hit>=Node0 && hit-Node0<(int)m_nodes.size())
            { m_selected=m_nodes[hit-Node0].base; m_detailReset=true; }
        }
    }
    return msg;
}

void CSkillTreeDlg::RmlUpdate(POINT mouse)
{
    const bool active=g_pCApp && g_pCApp->IsActive();
    if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000)) m_pressed=None;
    if(active&&m_pressed==Drag) RmlMove(mouse.x-m_dragOffset.x,mouse.y-m_dragOffset.y);
    const auto* top=CTDialog::GetProcessMouseOverDialog();
    m_hover=None;
    if(active&&IsInside(mouse.x,mouse.y)&&(!top||top==this))
    {
        CTDialog::SetProcessMouseOverDialog(this); CWinCtrl::SetProcessMouseOver(true);
        m_hover=RmlHit(mouse);
        if(m_hover>=Node0 && m_hover-Node0<(int)m_nodes.size())
        {
            using namespace LunaRmlSkillTree;
            const Node& n=m_nodes[m_hover-Node0];
            const Rect b=Card(n.row,n.col,m_scroll);
            const POINT pos=GetPosition();
            const int id=Learned(n.base);
            const int skill=id?id:n.base;
            if(Inside({b.x+4,b.y+5,42,42},mouse.x-pos.x,mouse.y-pos.y) &&
                TooltipSafe(skill))
            {
                const int next=Next(skill);
                if(!next || TooltipSafe(next))
                {
                    CIconSkillDummy icon(skill);
                    CInfo tip;
                    icon.GetToolTip(tip,DLG_TYPE_SKILLTREE,INFO_STATUS_DETAIL);
                    mouse.x+=20; tip.SetPosition(mouse);
                    if(!tip.IsEmpty()) CToolTipMgr::GetInstance().RegistInfo(tip);
                }
            }
        }
    }
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this)) delete command;
        else if(command->IsWaitExecSucceed()) Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}


// The legacy network header already declares this method, but its original
// implementation was removed. Keep it here to avoid replacing SendPACKET.cpp
// (which may contain other LunaROSE customizations).
void CSendPACKET::Send_cli_SKILL_LEARN_REQ(short nSkillIDX)
{
#ifndef __VIRTUAL_SERVER
    if(!g_pAVATAR || !LunaSkillTreeLearn::Purchasable(nSkillIDX) ||
        !LunaSkillTreeLearn::Job(nSkillIDX,g_pAVATAR->Get_JOB())) return;
    m_pSendPacket->m_HEADER.m_wType=LunaSkillTreeLearn::Request;
    m_pSendPacket->m_HEADER.m_nSize=sizeof(cli_SKILL_LEVELUP_REQ);
    m_pSendPacket->m_cli_SKILL_LEVELUP_REQ.m_btSkillSLOT=LunaSkillTreeLearn::Marker;
    m_pSendPacket->m_cli_SKILL_LEVELUP_REQ.m_nNextLevelSkillIDX=nSkillIDX;
    Send_PACKET(m_pSendPacket);
#endif
}
