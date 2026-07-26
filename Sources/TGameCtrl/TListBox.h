#ifndef	_TLISTBOX_
#define _TLISTBOX_

#include "winctrl.h"
#include "IScrollModel.h"
#include <deque>

#define MAX_LIST_SEGMENTS 8

enum EListSegmentType
{
	LIST_SEGMENT_TEXT = 0,
	LIST_SEGMENT_ITEM_LINK
};

typedef struct
{
	char		m_szTxt[MAX_PATH];
	D3DCOLOR	m_dwColor;
	BYTE		m_btType;
	int			m_iLinkID;
	bool		m_bBold;
	RECT		m_rcHitBox;
} t_list_segment;

typedef struct
{
	char			m_szTxt[MAX_PATH];
	D3DCOLOR		m_dwColor;
	bool			m_bDrawn;

	int				m_iSegmentCount;
	t_list_segment	m_Segments[MAX_LIST_SEGMENTS];
} t_list_item;

typedef std::deque<t_list_item>						li_item_vec;
typedef std::deque<t_list_item>::iterator			li_item_vec_itor;
typedef std::deque<t_list_item>::const_iterator		li_item_vec_const_itor;

class CTScrollBar;
class ITFont;

/**
* ListBox Class : t_list_item을 item으로 가질수 있는 ListBox
*	- ScrollBar를 붙일수 있도록 IScrollModel을 Implement한다.
*
* @Author	최종진
*
* @Date		2003/11/26
*/
class TGAMECTRL_API CTListBox : public CWinCtrl, public IScrollModel
{
public:
	CTListBox(void);
	virtual ~CTListBox(void);

	bool					Create(int iScrX, int iScrY, int iWidth, int iHeight, int iExtent, int iCharWidth, int iCharHeight);
	virtual unsigned int	Process(UINT uiMsg, WPARAM wParam, LPARAM lParam);
	virtual	void			Update(POINT ptMouse);
	virtual void			Draw();

	/// IScrollModel 구현부
	virtual int GetValue();
	virtual int GetExtent();
	virtual int GetMaximum();
	virtual int GetMinimum();

	virtual void SetValue(int i);
	virtual void SetExtent(int i);
	virtual void SetMaximum(int i);
	virtual void SetMinimum(int i);

	virtual RECT GetWindowRect();
	virtual bool IsLastItemDrawn();

	/// 텍스트 추가 삭제
	void	AppendText(const char* szTxt, D3DCOLOR dwColor, bool bAutoIncValue = true);
	void	AppendTextSegments(const t_list_segment* pSegments, int iSegmentCount, bool bAutoIncValue = true);

	/// Returns the item-link ID under the mouse, or 0 when none is hovered.
	int		GetItemLinkAt(POINT ptMouse);

	void	SetText(int index, const char* text, D3DCOLOR dwColor);
	void	DeleteText(int iLineNo);
	const char* GetText(int iLineNo);
	t_list_item	GetItem(int iLineNo);
	void	ClearText();

	const li_item_vec& GetList() { return m_ITM; }

	/// 아이템 선택
	bool	IsSelectable() { return m_bSelectable; }
	void	SetSelectable(bool b) { m_bSelectable = b; }
	short	GetSelectedItemID() { return m_iSelectedItem; }
	const char* GetSelectedItem();
	void	SetSelectedItem(short i) { m_iSelectedItem = i; }

	/// 라인스페이스 (행간)
	void	SetLineSpace(short i) { m_iLineSpace = i; }
	short	GetLineSpace() { return m_iLineSpace; }

	void	SetMaxSize(int i) { m_iMaxSize = i; }
	int		GetMaxSize() { return m_iMaxSize; }

	/// 폰트 크기
	void	SetCharHeight(short i) { m_iCharHeight = i; }
	short	GetCharHeight() { return m_iCharHeight; }

	void	SetCharWidth(short i);
	short	GetCharWidth() { return m_iCharWidth; }

	void	SetFont(int iFont);

protected:
	bool	ProcessSelectable(UINT uiMsg, WPARAM wParam, LPARAM lParam);

protected:
	li_item_vec	m_ITM;
	short		m_nPutLnNum;
	short		m_nMaxLnCnt;
	short		m_nMaxPutChar;
	short		m_iSelectedItem;
	bool		m_bSelectable;
	short		m_iLineSpace;
	short		m_iCharHeight;
	short		m_iCharWidth;
	int			m_iMaxSize;
	ITFont* m_pFontMgr;
	int			m_iFont;
};

#endif /// _TLISTBOX_