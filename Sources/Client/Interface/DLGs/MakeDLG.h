#ifndef _MAKE_DLG_H
#define _MAKE_DLG_H

#include "../../../TGameCtrl/TDialog.h"
#include "../../../TGameCtrl/TContainerItem.h"
#include "../../Common/CItem.h"
#include "../../gamedata/cmanufacture.h"
#include "../../Common/DataType.h"
#include "../../gamecommon/item.h"
#include "../../gamecommon/iobserver.h"
#include "SubClass/CSlot.h"
#include "singlelinestring.h"
#include "../../../TGameCtrl/TEditBox.h"
#include <string>


class	CMakeState; 
class	CMakeStateNormal;
class	CMakeStateWait;
class	CMakeComboItem;
class	CMakeComboClass;

struct t_PACKET;
class CDragItem;
/**
* 제조시에 사용되는 다이얼로그
*
* @Author		최종진
* @Date			2005/9/14
*/
class CMakeDLG : public CTDialog, public IObserver
{
	///State
	friend class	CMakeStateNormal;
	friend class	CMakeStateWait;
	friend class    CMakeStateResult;
	///Command
	friend class	CTCmdTakeInItem2MakeDlg;
	friend class	CTCmdTakeOutItemFromMakeDlg;
public:

	CMakeDLG( int iType );
	virtual ~CMakeDLG();
	virtual void Draw();
	virtual void Update( POINT ptMouse);
	virtual void Show();
	virtual void Hide();
	virtual unsigned int Process(UINT uiMsg,WPARAM wParam,LPARAM lParam );
	virtual void MoveWindow( POINT pt );
	virtual int	 IsInValidShow();
	virtual bool IsVision();
	virtual bool Create( const char* IDD );
	virtual bool IsModal();

	virtual void Update( CObservable* pObservable, CTObject* pObj );


	enum CTRL_ID{
		
		IID_BTN_START	= 10,
		IID_BTN_CLOSE	= 11,
		IID_COMBOBOX_CLASS	= 25,
		IID_COMBOBOX_ITEM	= 20
	};

	void	RecvResult( t_PACKET * pRecvPacket );
	void	ChangeState( int iState );

private:
	enum STATE_TYPE{
		STATE_NORMAL,
		STATE_WAIT,
		STATE_RESULT,
		STATE_MAX
	};


	///첫번째 슬롯에 아이템이 등록된후 계산된다.
	///만약 첫번째 아이템이 없다면 예상확률을 계산할수 없다( fMatQuality );
	void	DrawSuccessPoints();
	void	ReloadItemList();

private:
    struct CraftRecipe
    {
        tagITEM item;
        int category;
        int level;
        std::string name,lowerName;
    };
    struct CraftCategory
    {
        int id;
        std::string name;
        int count;
    };
    void BuildRmlCatalog();
    void FilterRml(bool resetScroll=true);
    void SelectRmlRecipe(int index);
    void ApplyRml();
    void RestoreRml();
    void MoveRml(int x,int y);
    bool DrawRml();
    void UpdateRml(POINT mouse);
    unsigned ProcessRml(UINT uiMsg,WPARAM wParam,LPARAM lParam);
    void ProcessRmlSlots(UINT uiMsg,WPARAM wParam,LPARAM lParam);
    void ResetRmlClicks();
    void RefreshBatchLimit(bool force=false);
    void StartBatch();
    void AdvanceBatch();
    void CraftAttemptFinished(bool success);
    void FinishBatch(const char* reason);
    void AbortBatch();
    unsigned ProcessBatchRml(UINT msg,WPARAM wp,LPARAM lp);
    bool m_batchActive=false,m_batchStop=false,m_batchQueued=false,m_batchMaxDirty=true;
    int m_batchQuantity=1,m_batchMax=0,m_batchRequested=0,m_batchCompleted=0,m_batchSuccess=0,m_batchFailed=0;
    int m_batchItemType=0,m_batchItemNo=0,m_batchSkill=0;
    DWORD m_batchMaxAt=0,m_batchResultAt=0;
    LunaCraftBatch::Material m_batchMaterials[g_iMaxCountMaterial];
    std::string m_batchSummary;
    std::vector<CraftRecipe> m_rmlRecipes;
    std::vector<CraftCategory> m_rmlCategories;
    std::vector<int> m_rmlFiltered;
    CTEditBox m_rmlSearch;
    std::string m_rmlLastQuery;
    int m_rmlCategory=0,m_rmlScroll=0,m_rmlCatScroll=0,m_rmlSort=0;
    bool m_rmlActive=false,m_rmlPopup=false,m_rmlSearchCreated=false;
    int m_rmlOldWidth=0,m_rmlOldHeight=0,m_rmlPressed=0,m_rmlHover=0;
    POINT m_rmlOldTarget={},m_rmlOldMaterials[g_iMaxCountMaterial]={},m_rmlDragOffset={};
    POINT m_rmlMouse={};
    bool m_rmlMouseOver=false;

    BYTE    m_btRESULT;
	short	m_nStepORInvIDX;
	tagITEM	m_CreateITEM ;
	short	m_nPRO_POINT[g_iMaxCountMaterial];

	CDragItem*			m_pDragItem;
	CMakeState*			m_pCurrState;
	CMakeState*			m_pMakeState[STATE_MAX];

	CSlot							m_MakeItemSlot;			///제조할 아이템 아이콘이 들어갈 슬롯
	std::vector<CSlot>				m_listMaterialSlot;		///제조창에 올려진 아이템의 아이콘이 자리할 슬롯

	std::vector<CSinglelineString>	m_vecSingleString;
};

/**
* 제조 Dialog에서 Combo에 넣어지는 item Class
*/
class CMakeComboItem : public CTContainerItem
{
public:
	CMakeComboItem( tagITEM& Item );
	virtual ~CMakeComboItem(void){}
	tagITEM&	GetItem();
protected:
	tagITEM m_Item;
};

class CMakeComboClass : public CTContainerItem
{
public:
	CMakeComboClass( int iClass );
	virtual ~CMakeComboClass(void){}
	int			GetClass() const;
protected:
	int			m_iClass;
	std::string m_strName;
};

#endif