#include "stdafx.h"
#include ".\helpdlg.h"
#include "../InterfaceType.h"
#include "../it_mgr.h"
#include "../IO_ImageRes.h"


#include "TDefaultTreeNode.h"
#include "TDefaultTreeModel.h"
#include "TDefaultTreeNodeRenderer.h"
#include "Tree.h"
#include "TImage.h"
#include "TListBox.h"
#include "TScrollBar.h"
#include "ResourceMgr.h"
#include "TControlMgr.h"
#include "JContainer.h"
#include "TabbedPane.h"
#include "../../Util/Localizing.h"
#include "../../Common/IO_STB.h"
#include "../../Util/VFSManager.h"
#include "../../CApplication.h"
#include "TCommand.h"
#include "../RmlUi/LunaRmlHelp.h"


namespace
{
    // STBDATA::Load opens a modal error box when a table is missing.
    // Check via the same VFS/loose-file path first so the built-in guide
    // works even if List_Help.STB is not installed.
    bool CanReadHelpIndex(const char* path)
    {
        auto& mgr=CVFSManager::GetSingleton();
        CFileSystem* fs=mgr.GetFileSystem();
        if(!fs)return false;
        bool ok=false;
        if(fs->OpenFile(path))
        {
            const int size=fs->GetSize();
            ok=size>=20&&size<=LunaRmlHelp::MaxFileSize;
            fs->CloseFile();
        }
        mgr.ReturnToManager(fs);return ok;
    }
    std::vector<char> LegacyText(const std::string& utf8)
    {
        std::vector<char> buf(utf8.size()*2+2,0);
        if(!utf8.empty())
        {
            memcpy(buf.data(),utf8.data(),utf8.size());
            CLocalizing::GetSingleton().UTF8ToMBCS(buf.data(),static_cast<int>(buf.size()));
        }
        return buf;
    }
}

CHelpDlg::CHelpDlg(void)
    :m_pTree(nullptr),m_pTreeModel(nullptr),m_pTreeNodeRenderer(nullptr)
{
}

CHelpDlg::~CHelpDlg(void)
{
    if(m_helpSearchCreated && m_helpSearch.IsFocus())m_helpSearch.SetFocus(false);
    if(m_pTreeModel){m_pTreeModel->clear();delete m_pTreeModel;m_pTreeModel=nullptr;}
    delete m_pTreeNodeRenderer;m_pTreeNodeRenderer=nullptr;
    delete m_pTree;m_pTree=nullptr;
    for(auto* page:m_ownedPages)delete page;
    m_ownedPages.clear();m_PageList.clear();
}

bool CHelpDlg::LoadHelpContents(const char* path,LunaRmlHelp::Catalog& catalog)
{
    if(!path||!*path)return false;
    auto& mgr=CVFSManager::GetSingleton();
    CFileSystem* fs=mgr.GetFileSystem();
    if(!fs)return false;
    bool ok=false;
    if(fs->OpenFile(path))
    {
        const int size=fs->GetSize();
        if(size>0&&size<=LunaRmlHelp::MaxFileSize)
        {
            std::vector<unsigned char> bytes(static_cast<size_t>(size));
            if(fs->Read(bytes.data(),static_cast<unsigned int>(size))==size)
                ok=LunaRmlHelp::Parse(bytes,catalog);
        }
        fs->CloseFile();
    }
    mgr.ReturnToManager(fs);
    return ok;
}

void CHelpDlg::BuildLegacyTree()
{
    if(m_catalog.nodes.empty()||!m_pTree)return;
    std::vector<CTDefaultTreeNode*> tree;
    for(const auto& entry:m_catalog.nodes)
    {
        auto title=LegacyText(entry.title.empty()?"Untitled topic":entry.title);
        auto body=LegacyText(entry.body);
        auto* page=new CHelpPage(title.data());
        page->SetPageContents(body.data());
        m_ownedPages.push_back(page);
        m_PageList.insert(std::make_pair(std::string(title.data()),page));
        auto* node=new CTDefaultTreeNode(page);
        if(entry.parent>=0)tree[entry.parent]->add(node);
        tree.push_back(node);
    }
    m_pTreeModel=new CTDefaultTreeModel(tree.front());
    m_pTree->SetTreeModel(m_pTreeModel);

    m_pTreeNodeRenderer=new CTDefaultTreeNodeRenderer;
    const int module=IMAGE_RES_UI;
    const char* names[]={"UI14_MINUS","UI14_PLUS","UI14_CIRCLE_FILLED","UI14_CIRCLE"};
    CTImage* images[4]={};
    for(int i=0;i<4;++i)
    {
        const int graphic=CResourceMgr::GetInstance()->GetImageNID(module,names[i]);
        if(graphic>=0)images[i]=CTControlMgr::GetInstance()->MakeImage(100+i,0,0,9,9,graphic,module);
        if(images[i])images[i]->Show();
    }
    // The old leaf/parent setters dereference their image argument.
    // If any legacy tree art is missing, keep a safe text-only renderer.
    if(images[0]&&images[1]&&images[2]&&images[3])
    {
        m_pTreeNodeRenderer->setOpenImage(images[0]);
        m_pTreeNodeRenderer->setCloseImage(images[1]);
        m_pTreeNodeRenderer->setParentImage(images[2]);
        m_pTreeNodeRenderer->setLeafImage(images[3]);
    }
    else for(auto* image:images)delete image;
    m_pTreeNodeRenderer->Show();
    m_pTree->SetNodeRenderer(m_pTreeNodeRenderer);

    auto* ctrl=Find(IID_TABBEDPANE);
    if(ctrl&&ctrl->GetControlType()==CTRL_TABBEDPANE)
    {
        auto* pane=static_cast<CTabbedPane*>(ctrl);
        if(auto* container=pane->GetTabContainer(IID_TABLIST))
        {
            if(auto* scrollbar=container->Find(IID_TREE_SCROLL))
                static_cast<CTScrollBar*>(scrollbar)->SetModel(m_pTree);
            container->Add(m_pTree);
        }
    }
}

bool CHelpDlg::Create(const char* IDD)
{
    if(!CTDialog::Create(IDD))return false;
    m_pTree=new CTree;
    m_pTree->Init(CTRL_TREE,15,70,175,246);
    m_pTree->SetOffset(20,40);
    m_pTree->SetControlID(IID_TREE);

    STBDATA files;
    char indexPath[]="3DData\\STB\\List_Help.STB";
    if(CanReadHelpIndex(indexPath)&&files.Load(indexPath,true)&&files.m_ppNAME)
    {
        const int language=CStringManager::GetSingleton().GetLanguageIDInGame(CLocalizing::GetSingleton().GetCurrentCharSet());
        if(language>=0&&language<files.m_nDataCnt)
            LoadHelpContents(files.m_ppNAME[language],m_catalog);
        // Prefer the local language; if missing or empty, try the existing
        // English entry rather than inventing a file name.
        if(!m_catalog.HasArticle()&&language!=LANGUAGE_USA&&LANGUAGE_USA<files.m_nDataCnt)
        {
            LunaRmlHelp::Catalog english;
            if(LoadHelpContents(files.m_ppNAME[LANGUAGE_USA],english)&&english.HasArticle())
                m_catalog=std::move(english);
        }
    }
    LunaRmlHelp::AddBasicGuide(m_catalog);
    LunaRmlHelp::Index(m_catalog);
    m_helpUi.Refilter(m_catalog,"","");
    BuildLegacyTree();

    m_helpSearchCreated=m_helpSearch.Create(0,0,180,19,8);
    if(m_helpSearchCreated)
    {
        m_helpSearch.SetControlID(310);
        m_helpSearch.SetLimitText(80);
        m_helpSearch.SetTextColor(0);
        m_helpSearch.Hide();
    }
    return true;
}

UINT CHelpDlg::Process( UINT uiMsg,WPARAM wParam,LPARAM lParam)
{
	if( !IsVision() ) return 0;
    if(m_helpUi.active)
    {
        LunaRmlHelp::View view;
        if(LunaRmlHelp::Fits(::getScreenWidth(),::getScreenHeight())&&LunaRmlHelp::Current(view))
            return ProcessModern(uiMsg,wParam,lParam);
        RestoreModern();
    }

	unsigned iProcID = 0;
	if( iProcID = CTDialog::Process( uiMsg, wParam, lParam ))
	{
		switch( uiMsg )
		{
		case WM_LBUTTONDOWN:
			{
				if( iProcID == IID_TREE )
				{

					CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
					assert( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE );
					if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
					{
						CTabbedPane* pPane = (CTabbedPane*)pCtrl;
						CJContainer* pContainer = pPane->GetTabContainer( IID_TABLIST );
						assert( pContainer );
						if( pContainer )
						{
							pCtrl = pContainer->Find( IID_TREE );
							assert( pCtrl );
							if( pCtrl )
							{
								CTree* pTree = (CTree*)pCtrl;
								ITreeNode* pNode = pTree->GetSelectNode();
								if( pNode && pNode->isLeaf())
								{
									CTObject* pObject  = pNode->getUserObject();

									pContainer = pPane->GetTabContainer( IID_TABDESCRIPTION );
									assert( pContainer );
									if( pContainer )
									{
										pCtrl = pContainer->Find( IID_LIST_DESCRIPTION );
										assert( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX );
										if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
										{
											CTListBox* pList = (CTListBox*)pCtrl;
											pList->ClearText();
											CHelpPage* pHelpPage = (CHelpPage*)pObject;
											for( int i = 0;  i < pHelpPage->GetPageContentsCount(); ++i )
											{
												pList->AppendText( pHelpPage->GetPageContent( i ), D3DCOLOR_ARGB(255,0,0,0) );
											}
											
											pCtrl = pContainer->Find( IID_SCROLLBAR_DESCRIPTION );
											assert( pCtrl );
											if( pCtrl )
											{
												CTScrollBar* pScrollBar = (CTScrollBar*)pCtrl;
												pScrollBar->SetValue(0);
											}
											pList->SetValue(0);
											pPane->SetSelectedIndex( IID_TABDESCRIPTION );
										}
									}
								}
							}
						}
					}
				}
				break;
			}
		case WM_LBUTTONUP:
			{
				switch( iProcID )
				{
				case IID_BTN_ICONIZE:
					g_itMGR.AddDialogIcon( 	GetDialogType() );
					break;
				case IID_BTN_CLOSE:
					Hide();
					break;
				default:
					break;
				}
			}
		default:
			break;
		}
		return uiMsg;
	}
	return 0;
}

void CHelpDlg::Show()
{
    if(!IsVision())CTDialog::Show();
}

void CHelpDlg::Hide()
{
    RestoreModern();
    if(m_helpSearchCreated){m_helpSearch.SetFocus(false);m_helpSearch.CWinCtrl::Hide();}
    CTDialog::Hide();
}

void CHelpDlg::MoveWindow(POINT pt)
{
    CTDialog::MoveWindow(pt);
    if(m_helpUi.active)PositionSearch();
}

void CHelpDlg::PositionSearch()
{
    if(!m_helpSearchCreated)return;
    const auto b=m_helpUi.layout.SearchBox();const auto pos=GetPosition();
    m_helpSearch.SetWidth(b.w-16);m_helpSearch.SetHeight(19);
    m_helpSearch.SetPosition(pos.x+b.x+8,pos.y+b.y+6);
}

void CHelpDlg::MoveModern(int x,int y)
{
    using namespace LunaRmlHelp;
    const POINT off=GetOffset();
    x=Clamp(x,0,int(::getScreenWidth())-GetWidth());y=Clamp(y,0,int(::getScreenHeight())-GetHeight());
    const POINT pos=GetPosition();
    if(pos.x!=x||pos.y!=y){POINT parent={x-off.x,y-off.y};MoveWindow(parent);}
    else PositionSearch();
    m_helpUi.lastX=x;m_helpUi.lastY=y;
    View v;if(Current(v)){Position(v,m_helpUi,GetPosition());v.context->Update();}
}

void CHelpDlg::RestoreModern()
{
    auto& s=m_helpUi;
    if(!s.active)return;
    const POINT pos=GetPosition(),off=GetOffset();
    if(m_helpSearchCreated)
    {m_helpSearch.SetFocus(false);m_helpSearch.CWinCtrl::Hide();}
    s.active=false;s.ResetInput();s.dirtyList=s.dirtyArticle=true;
    SetWidth(s.oldW);SetHeight(s.oldH);
    POINT parent={LunaRmlHelp::Clamp(pos.x,0,int(::getScreenWidth())-GetWidth())-off.x,
                  LunaRmlHelp::Clamp(pos.y,0,int(::getScreenHeight())-GetHeight())-off.y};
    MoveWindow(parent);
}

void CHelpDlg::RefilterHelp()
{
    if(!m_helpSearchCreated)return;
    const std::string raw=m_helpSearch.get_text();
    if(raw!=m_helpUi.query)
        m_helpUi.Refilter(m_catalog,raw,LunaRmlHelp::NormalizeQuery(raw));
}

bool CHelpDlg::DrawModern()
{
    using namespace LunaRmlHelp;
    auto& s=m_helpUi;
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    View v;
    if(!m_helpSearchCreated||!LunaRmlHelp::Ensure(sw,sh,v)){RestoreModern();return false;}
    if(v.context->GetDimensions()!=Rml::Vector2i(sw,sh))v.context->SetDimensions(Rml::Vector2i(sw,sh));
    const bool resizing=!s.active||s.sw!=sw||s.sh!=sh;
    if(!s.active)
    {
        s.oldW=GetWidth();s.oldH=GetHeight();s.active=true;
        m_helpSearch.CWinCtrl::Show();m_helpSearch.SetFocus(false);
        s.dirtyList=s.dirtyArticle=true;
    }
    if(resizing)
    {
        s.layout=Layout(sw,sh);s.sw=sw;s.sh=sh;s.ResetInput();
        SetWidth(s.layout.w);SetHeight(s.layout.h);
        const auto pos=GetPosition();
        if(!s.placed){s.placed=true;MoveModern((sw-GetWidth())/2,(sh-GetHeight())/2);}
        else MoveModern(pos.x,pos.y);
    }
    RefilterHelp();
    Position(v,s,GetPosition());
    if(resizing||s.dirtyList||s.dirtyArticle||!v.Get("topics")->GetAttribute("data-lr-text")||
        !v.Get("article")->GetAttribute("data-lr-text"))
        Rebuild(v,m_catalog,s,resizing);
    Style(v,m_catalog,s,m_helpSearch.IsFocus());
    if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,sw,sh)){RestoreModern();return false;}
    if(m_helpSearch.IsFocus()||!s.query.empty())m_helpSearch.Draw();
    return true;
}

void CHelpDlg::Draw()
{
    if(!IsVision())return;
    if(DrawModern())return;
    CTDialog::Draw();
}

void CHelpDlg::ScrollHelp(LunaRmlHelp::Side side,int next)
{
    using namespace LunaRmlHelp;
    auto& s=m_helpUi;s.scroll[side]=Clamp(next,0,s.maxScroll[side]);
    View v;if(Current(v)){v.Get(ViewId(side))->SetScrollTop(static_cast<float>(s.scroll[side]));v.context->Update();}
}

int CHelpDlg::HelpHit(POINT mouse)
{
    using namespace LunaRmlHelp;
    View v;const auto& s=m_helpUi;
    if(s.sw!=::getScreenWidth()||s.sh!=::getScreenHeight()||!IsInside(mouse.x,mouse.y)||!Current(v))return None;
    return Action(v,s,GetPosition(),mouse);
}

UINT CHelpDlg::ProcessModern(UINT msg,WPARAM wp,LPARAM lp)
{
    using namespace LunaRmlHelp;
    auto& s=m_helpUi;
    if(msg==WM_KEYDOWN||msg==WM_CHAR||msg==WM_KEYUP||msg==WM_SYSKEYDOWN)
    {
        if(!m_helpSearch.IsFocus())return 0;
        if(msg==WM_KEYDOWN&&wp==VK_RETURN){m_helpSearch.SetFocus(false);return msg;}
        m_helpSearch.Process(msg,wp,lp);
        RefilterHelp();return msg;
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
    const bool inside=IsInside(mouse.x,mouse.y),drag=s.pressed==Drag||s.pressed==LeftThumb||s.pressed==RightThumb;
    const POINT pos=GetPosition();const int x=mouse.x-pos.x,y=mouse.y-pos.y;
    const int hit=inside?HelpHit(mouse):None;
    s.hover=hit;
    if(msg==WM_MOUSEWHEEL&&inside)
    {
        for(Side side:{Topics,Article})if(Inside(s.layout.Pane(side),x,y))
        {
            s.wheel[side]+=static_cast<short>(HIWORD(wp));const int steps=s.wheel[side]/WHEEL_DELTA;s.wheel[side]%=WHEEL_DELTA;
            if(steps){s.pressed=None;ScrollHelp(side,s.scroll[side]-steps*66);}
            break;
        }
        return msg;
    }
    if(msg==WM_LBUTTONDOWN)
    {
        s.pressed=hit;
        if(hit!=Search)m_helpSearch.SetFocus(false);
        if(!inside)return 0;
        if(hit==Search){m_helpSearch.SetFocus(true);m_helpSearch.Process(msg,wp,lp);}
        else if(hit==Drag){s.dx=x;s.dy=y;}
        else if(hit==LeftThumb||hit==RightThumb)
        {
            const Side side=hit==LeftThumb?Topics:Article;
            s.grab=y-s.layout.Thumb(side,s.scroll[side],s.maxScroll[side]).y;
        }
        else if(hit==LeftTrack||hit==RightTrack)
        {
            const Side side=hit==LeftTrack?Topics:Article;
            ScrollHelp(side,s.scroll[side]+(y<s.layout.Thumb(side,s.scroll[side],s.maxScroll[side]).y?-s.layout.View(side).h:s.layout.View(side).h));
            s.pressed=None;
        }
        return msg;
    }
    if(msg==WM_MOUSEMOVE&&drag)
    {
        if(!(wp&MK_LBUTTON))s.pressed=None;
        else if(s.pressed==Drag)MoveModern(mouse.x-s.dx,mouse.y-s.dy);
        else
        {
            const Side side=s.pressed==LeftThumb?Topics:Article;
            ScrollHelp(side,s.layout.DragValue(side,s.scroll[side],s.maxScroll[side],y,s.grab));
        }
        return msg;
    }
    if(msg==WM_LBUTTONUP)
    {
        const int down=s.pressed;s.pressed=None;
        if(inside&&down==hit)
        {
            if(hit==Close){Hide();return msg;}
            if(hit==Minimize){g_itMGR.AddDialogIcon(GetDialogType());return msg;}
            if(hit==Clear){m_helpSearch.SetText("");RefilterHelp();}
            else if(hit>=TopicBase)s.Select(m_catalog,hit-TopicBase);
            else if(hit==LeftUp||hit==LeftDown||hit==RightUp||hit==RightDown)
            {
                const Side side=(hit==LeftUp||hit==LeftDown)?Topics:Article;
                ScrollHelp(side,s.scroll[side]+((hit==LeftUp||hit==RightUp)?-40:40));
            }
        }
        return inside||down!=None?msg:0;
    }
    return inside||drag?msg:0;
}

void CHelpDlg::UpdateModern(POINT mouse)
{
    using namespace LunaRmlHelp;
    auto& s=m_helpUi;const bool active=g_pCApp&&g_pCApp->IsActive();
    const bool held=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;
    if(!active||!held)s.pressed=None;
    if(!active)m_helpSearch.SetFocus(false);
    if(active&&s.pressed==Drag)MoveModern(mouse.x-s.dx,mouse.y-s.dy);
    else if(active&&(s.pressed==LeftThumb||s.pressed==RightThumb))
    {
        const Side side=s.pressed==LeftThumb?Topics:Article;
        ScrollHelp(side,s.layout.DragValue(side,s.scroll[side],s.maxScroll[side],mouse.y-GetPosition().y,s.grab));
    }
    s.hover=None;
    const auto* top=CTDialog::GetProcessMouseOverDialog();
    if(active&&IsInside(mouse.x,mouse.y)&&(!top||top==this))
    {
        CTDialog::SetProcessMouseOverDialog(this);CWinCtrl::SetProcessMouseOver(true);
        s.hover=HelpHit(mouse);
    }
    else if(held&&s.pressed==None)m_helpSearch.SetFocus(false);
    RefilterHelp();
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this))delete command;
        else if(command->IsWaitExecSucceed())Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}

void CHelpDlg::Update(POINT mouse)
{
    if(!IsVision())return;
    LunaRmlHelp::View v;
    if(m_helpUi.active&&LunaRmlHelp::Fits(::getScreenWidth(),::getScreenHeight())&&LunaRmlHelp::Current(v))UpdateModern(mouse);
    else{RestoreModern();CTDialog::Update(mouse);}
}

//*---------------------------------------------------------------------------------------------*/
CHelpPage::CHelpPage( char* pPageName, char* pPageContents )
{
	m_strPageName = std::string( (pPageName)? pPageName:"NULL" );
	SetPageContents( pPageContents );
}

CHelpPage::~CHelpPage()
{
	m_PageContents.clear();
}

void CHelpPage::SetPageContents( char* pszContent )
{ 
	m_PageContents.clear();
	///라인피드 검색해서 한줄씩 넣자.
	assert( pszContent );
	if( pszContent )
	{
		char* p = strtok( pszContent, "\n" );
		while( p != NULL )
		{
			m_PageContents.push_back( p );
			p = strtok( NULL,"\n" );
		}
	}
}
	
int CHelpPage::GetPageContentsCount()
{
	return m_PageContents.size();
}

const char* CHelpPage::GetPageContent( int i )
{
	assert( i >= 0 && i < (int)m_PageContents.size() );
	if( i >= 0 && i < (int)m_PageContents.size() )
		return m_PageContents[i].c_str();	

	return NULL;
}
//*---------------------------------------------------------------------------------------------*/