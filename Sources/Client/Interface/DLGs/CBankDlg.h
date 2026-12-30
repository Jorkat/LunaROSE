#ifndef _CBANKDLG_
#define _CBANKDLG_

#include "../../../TGameCtrl/TDialog.h"
#include "../../Common/CItem.h"
#include "../../gamedata/cbank.h"
#include "../../gamecommon/iobserver.h"
#include "subclass/CSlot.h"

class CObservable;
class CDragItem;
/**
* 은행에 사용되는 다이얼로그( 인터페이스 )
*	- Observable : CBank( 은행 Data Class )
*
*
* @Author		최종진
* @Date			2005/9/12
*/
class CBankDlg : public CTDialog, public IObserver
{
public:
	CBankDlg( int iType );
	virtual ~CBankDlg(void);

	virtual void			Show();
    virtual void            Hide();
	virtual void			Draw();
	virtual void			Update( POINT ptMouse );
	virtual unsigned int	Process(UINT uiMsg,WPARAM wParam,LPARAM lParam);
	virtual bool			Create( const char* szIDD );
	virtual void			MoveWindow( POINT pt );


	virtual void			Update( CObservable* pObservable, CTObject* pObj );

	int		GetCurrentTab();
	bool	IsFullFirstTab();

	bool	IsPremiumStorage() const;
	int		GetCurrentAccountPage() const;

	void	SetAccountPage(int iPage);
	void	NextAccountPage();
	void	PrevAccountPage();

	int		GetDropBankIndex() const;

	enum eBANK_STORAGE_TYPE
	{
		BANK_STORAGE_ACCOUNT = 0,
		BANK_STORAGE_PREMIUM
	};

	enum
	{
		IID_BTN_CLOSE = 20,
		IID_BTN_SAVE = 21,
		IID_BTN_WITHDRAW = 22,

		IID_RADIOBOX = 30,

		IID_BTN_ACCOUNT = 31,
		IID_BTN_PREMIUM = 34,

		IID_BTN_PAGE_LEFT = 35,
		IID_BTN_PAGE_MINUS = 36,
		IID_BTN_PAGE_PLUS = 37,
		IID_BTN_PAGE_RIGHT = 38,
	};

	enum eBANK_PAGE_HOVER_BUTTON
	{
		BANK_HOVER_NONE = 0,
		BANK_HOVER_MINUS,
		BANK_HOVER_PLUS
	};


private:
    // The Rml shell changes only geometry; every original CSlot is preserved.
    bool m_rmlActive=false,m_rmlMouseOver=false;
    int m_rmlOldWidth=0,m_rmlOldHeight=0,m_rmlHover=0,m_rmlPressed=0;
    POINT m_rmlMouse={},m_rmlDragOffset={};
    POINT m_rmlOldAccount[g_iAccountPageCount][g_iSlotCountPerPage]={};
    POINT m_rmlOldDonate[g_iSlotCountPerPage]={};
    CSlot& VisibleSlot(int slot);
    int RmlDropIndex(POINT mouse);
    void ResetRmlClicks();
    void ApplyRml();
    void RestoreRml();
    void MoveRml(int x,int y);
    bool DrawRml();
    void UpdateRml(POINT mouse);
    void ProcessRmlSlots(UINT uiMsg,WPARAM wParam,LPARAM lParam);
    unsigned ProcessRml(UINT uiMsg,WPARAM wParam,LPARAM lParam);
    void SelectRmlStorage(bool premium);
	void OnLButtonUp( unsigned iProcID, WPARAM wParam, LPARAM lParam );
	void OnLButtonDown( unsigned iProcID, WPARAM wParam, LPARAM lParam );
	void SetTabButtonText( int iID, char* szText );

private:
	int		m_iCurrentStorageType;
	int		m_iCurrAccountPage;
	int		m_iDropBankIndex;

	DWORD m_dwPageHoverStartTime;
	int   m_iPageHoverButton;
	bool  m_bPageHoverTriggered;

	CSlot	m_AccountSlots
		[g_iAccountPageCount]
		[g_iSlotCountPerPage];

	CSlot	m_PremiumSlots
		[g_iSlotCountPerPage];

	CDragItem* m_pDragItem;
};
#endif