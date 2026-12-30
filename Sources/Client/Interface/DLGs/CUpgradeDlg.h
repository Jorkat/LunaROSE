#ifndef _CUpgradeDlg_
#define _CUpgradeDlg_
#include "tdialog.h"
#include <string>
#include "subclass/CSlot.h"
#include "../../GameCommon/IObserver.h"

class CDragItem;
class CUpgradeDlgState;
class CUpgradeDlgStateNormal;
class CUpgradeDlgStateWait;
class CUpgradeDlgStateResult;

/**
* 제련에 사용되는 다이얼로그
*	- Observable : CUpgrade
* 
* @Author		최종진
* @Date			2005/9/14
*/
class CUpgradeDlg :	public CTDialog, public IObserver
{
	friend CUpgradeDlgStateNormal;
	friend CUpgradeDlgStateWait;
	friend CUpgradeDlgStateResult;
public:
	CUpgradeDlg( int iType );
	virtual ~CUpgradeDlg(void);
 
	virtual void Update( POINT ptMouse );
	virtual void Show();
	virtual void Hide();
	virtual void Draw();
	virtual void MoveWindow( POINT pt );
	virtual unsigned Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam );

	virtual void Update( CObservable* pObservable, CTObject* pObj );

	void	ChangeState( int iID );


private:
    // The existing target/material CSlots and normal/wait/result states stay authoritative.
    bool m_rmlActive=false,m_rmlMouseOver=false;
    int m_rmlOldWidth=0,m_rmlOldHeight=0,m_rmlRows=3,m_rmlHover=0,m_rmlPressed=0;
    POINT m_rmlOldTarget={},m_rmlOldMaterials[3]={},m_rmlMouse={},m_rmlDragOffset={};
    bool DrawRml();
    void ApplyRml(int rows);
    void RestoreRml();
    void MoveRml(int x,int y);
    void ResetRmlClicks();
    void UpdateRml(POINT mouse);
    void ProcessRmlSlots(unsigned uiMsg,WPARAM wParam,LPARAM lParam);
    unsigned ProcessRml(unsigned uiMsg,WPARAM wParam,LPARAM lParam);
    bool ReadyRml() const;
    unsigned MaterialMask() const;
    std::string RmlStatus(bool ready);

	enum{
		IID_TEXT_COST = 5
	};

	enum STATE_TYPE{
		STATE_NORMAL,
		STATE_WAIT,
		STATE_RESULT,
		STATE_MAX
	};

	CUpgradeDlgState*			m_pCurrState;
	CUpgradeDlgState*			m_pStates[STATE_MAX];

	CDragItem*					m_pDragItemTarget;
	CDragItem*					m_pDragItemMaterial;
	
	CSlot						m_TargetItemSlot;
	CSlot						m_MaterialSlots[3];
};
#endif