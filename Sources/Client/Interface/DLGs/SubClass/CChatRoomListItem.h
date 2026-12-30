#ifndef _ChatRoomListItem_
#define _ChatRoomListItem_
#include "winctrl.h"

/**
* 커뮤니티 창의 대화방 List에 사용되는 item
*
* @Author		최종진
* @Date			2005/9/15
*/

class CChatRoomListItem : public CWinCtrl
{
public:
	CChatRoomListItem( WORD wID, BYTE btRoomType, BYTE btUserCount, const char* pszTitle );
	virtual ~CChatRoomListItem(void);
	virtual void Draw();
	virtual unsigned Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam );
	virtual void SetSelected();
    void Activate();
    WORD GetRoomID() const { return m_wID; }
    BYTE GetRoomType() const { return m_btRoomType; }
    BYTE GetUserCount() const { return m_btUserCount; }
    const char* GetTitle() const { return m_strTitle.c_str(); }


protected:
	WORD		m_wID;
	BYTE		m_btRoomType;
	BYTE		m_btUserCount;
	std::string m_strTitle;

};
#endif