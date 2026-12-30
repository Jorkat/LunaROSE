#ifndef _SELECTAVATA_
#define _SELECTAVATA_

#include "CExternalUI.h"
#include <vector>
#include <string>
#include "TDialog.h"
#include "TButton.h"

class CJustModelAVT;

struct t_PACKET;

/**
* 캐릭터 선택창에서 사용되는 인터페이스
* - CGameDataCreateAvatar와 같은 부분을 처리하고 있다.
*
* @Warning		과금처리에 따라 4,5번째 슬롯의 캐릭터의 선택이 가능/불가능해진다.
* @Todo			CGameDataCreateAvatar와 같이 정리해서 인터페이스와 데이타를 확연히 구분하던가 한군데( CSelectAvata )로 합치는건?
* @Author		최종진
* @Date			2005/9/6
*/
class CSelectAvata :  public CTDialog
{
public:
	CExternalUIManager*			m_pEUIManager;

	std::vector<CJustModelAVT*> m_CharacterSlots;


public:
	CSelectAvata();
	~CSelectAvata();

	void	SetEUIObserver( CExternalUIManager* pObserver );

	virtual UINT	Process( UINT uiMsg, WPARAM wParam, LPARAM lParam );
	virtual void	Show();

	
	void	SendSelectAvataReq();
	bool RmlWaiting() const { return m_bWaitServerReply; }
	void RmlAction(unsigned int controlID);
	void	RecvAvataList( t_PACKET* recvPacket );

	void	RefreshCharacterSlots();

	virtual void Draw();
	void DrawCharacterSlotText();

	enum
	{
		IID_BTN_CREATE = 10,
		IID_BTN_DELETE = 11,
		IID_BTN_OK = 12,
		IID_BTN_CANCEL = 13,

		IID_PANE_CHARACTER_LIST = 20,

		IID_BTN_CHARACTER_TITLE = 100,

		IID_BTN_CHARACTER_1 = 101,
		IID_BTN_CHARACTER_2 = 102,
		IID_BTN_CHARACTER_3 = 103,
		IID_BTN_CHARACTER_4 = 104,
		IID_BTN_CHARACTER_5 = 105
	};

	enum{
		MSG_TYPE_NORMAL,
		MSG_TYPE_DELETECHAR
	};
private:
	CWinCtrl* FindChildInPane(unsigned uiPaneID, unsigned uiChildID);
	int m_iCharacterPaneX;
	int m_iCharacterPaneY;

	DWORD    m_dwLastClickTime;
	unsigned m_uiLastClickID;
	POINT    m_ptLastClick;

protected:
	void	OnLButtonUp( unsigned iProcID );
	bool	m_bWaitServerReply;

};

#endif //_SELECTAVATA_