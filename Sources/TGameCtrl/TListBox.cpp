#include "StdAfx.h"
#include ".\tlistbox.h"
#include "TScrollBar.h"
#include "TSplitString.h"
#include "TControlMgr.h"
#include "ITFont.h"
#include <assert.h>
CTListBox::CTListBox(void)
{
	m_iFont = 0;
	m_nPutLnNum = 0;
	m_nMaxLnCnt = 0;
	m_nMaxPutChar = 0;
	m_iSelectedItem = -1;
	m_bSelectable = false;
	m_iLineSpace = 2;
	m_iCharWidth = 6;
	m_iCharHeight = 6;
	m_iMaxSize = 0;
	m_pFontMgr = NULL;
}

CTListBox::~CTListBox(void)
{
	m_ITM.clear();
}

bool CTListBox::Create(int iScrX, int iScrY, int iWidth, int iHeight, int iExtent, int iCharWidth, int iCharHeight)
{
	m_iCharWidth = iCharWidth;
	m_iCharHeight = iCharHeight;
	m_nPutLnNum = 0;

	if (m_iCharWidth == 0)
		m_iCharWidth = 6;

	m_nMaxPutChar = iWidth / m_iCharWidth - 1;
	m_nMaxLnCnt = iExtent;
	Init(CTRL_LISTBOX, iScrX, iScrY, iWidth, iHeight);

	m_pFontMgr = CTControlMgr::GetInstance()->GetFontMgr();
	return true;
}
void CTListBox::SetCharWidth(short i)
{
	m_iCharWidth = i;
	if (m_iCharWidth == 0)
		m_iCharWidth = 6;
	m_nMaxPutChar = m_iWidth / m_iCharWidth - 1;
}
void CTListBox::Update(POINT ptMouse)
{

}
bool	CTListBox::ProcessSelectable(UINT uiMsg, WPARAM wParam, LPARAM lParam)
{
	if (uiMsg == WM_KEYDOWN)
	{
		switch (wParam)
		{
		case	VK_DOWN:
		{
			m_iSelectedItem++;
			if (m_iSelectedItem >= GetMaximum())
				m_iSelectedItem = GetMaximum() - 1;
			return true;
		}
		break;
		case VK_UP:
		{
			m_iSelectedItem--;
			if (m_iSelectedItem < 0)
				m_iSelectedItem = 0;
			return true;
		}
		break;
		default:
			break;
		}
		/*		case WM_MOUSEWHEEL:
					{
						RECT rc = { m_sPosition.x, m_sPosition.y, m_iWidth + m_sPosition.x, m_iHeight + m_sPosition.y
					}
				default:
					break;

				RECT rcModel = {0,0,0,0};

				if( m_pScrollModel )
				{
					rcModel = m_pScrollModel->GetWindowRect();
					if( PtInRect( &rcModel, ptMouse ) == 0 && !IsInside( ptMouse.x, ptMouse.y) )
						return 0;
				}
				int zDelta = (int)wParam;
				if( zDelta > 0)
					SetValue( --iValue );
				else
					SetValue( ++iValue );
				return uiMsg;*/
	}

	return false;
}
unsigned int CTListBox::Process(UINT uiMsg, WPARAM wParam, LPARAM lParam)
{
	if (!IsVision()) return 0;

	POINT ptMouse = { LOWORD(lParam), HIWORD(lParam) };

	if (uiMsg == WM_LBUTTONDOWN)
		int mm = 0;

	if (IsSelectable() && ProcessSelectable(uiMsg, wParam, lParam))
		return m_iControlID;


	if ((uiMsg == WM_LBUTTONDOWN || uiMsg == WM_LBUTTONDBLCLK) && IsInside(ptMouse.x, ptMouse.y) && IsSelectable())
	{
		int iExtent = m_nMaxLnCnt;
		int iCount = 0;
		RECT rcHitTest = { 0,0,0,0 };



		if (m_nPutLnNum + m_nMaxLnCnt >= (int)m_ITM.size())///리스트의 최대범위밖으로 안나가도록 수정 
			iExtent = (int)m_ITM.size() - m_nPutLnNum;


		for (int i = m_nPutLnNum; i < m_nPutLnNum + iExtent; ++i, ++iCount)
		{
			rcHitTest.left = m_sPosition.x;
			rcHitTest.top = m_sPosition.y + iCount * (m_iLineSpace + m_iCharHeight);
			rcHitTest.right = rcHitTest.left + m_iWidth;
			rcHitTest.bottom = rcHitTest.top + m_iCharHeight;
			if (PtInRect(&rcHitTest, ptMouse))
			{
				m_iSelectedItem = i;
				return GetControlID();
			}
		}
		//		m_iSelectedItem = -1;
	}
	return 0;
}

void	CTListBox::Draw()
{
	if (!IsVision() || m_pFontMgr == NULL || m_bOwnerDraw) return;

	for (
		li_item_vec_itor itemIter = m_ITM.begin();
		itemIter != m_ITM.end();
		++itemIter
		)
	{
		for (
			int iSegment = 0;
			iSegment < itemIter->m_iSegmentCount;
			++iSegment
			)
		{
			SetRectEmpty(
				&itemIter->m_Segments[iSegment].m_rcHitBox
			);
		}
	}

	int iValue = GetValue();///첫번째 찍을 라인
	int iExtent = GetExtent();///화면에 보여줄수 있는 최대 라인수

	if (iValue + iExtent >= (int)m_ITM.size())///리스트의 최대범위밖으로 안나가도록 수정 
		iExtent = (int)m_ITM.size() - iValue;

	m_pFontMgr->SetTransformSprite((float)m_sPosition.x, (float)m_sPosition.y);

	D3DCOLOR	dwColor;

	int iPosY = 0;

	for (int i = iValue; i < iValue + iExtent; ++i)
	{
		if (i >= (int)m_ITM.size() || i < 0)
			break;

		if (m_iSelectedItem == i)
			dwColor = D3DCOLOR_ARGB(255, 255, 128, 0);
		else
			dwColor = m_ITM[i].m_dwColor;

		if (m_ITM[i].m_szTxt[0] != '\0' || m_ITM[i].m_iSegmentCount > 0)
		{
			m_ITM[i].m_bDrawn = true;

			if (m_ITM[i].m_iSegmentCount > 0)
			{
				int iPosX = 0;

				for (
					int iSegment = 0;
					iSegment < m_ITM[i].m_iSegmentCount;
					++iSegment
					)
				{
					t_list_segment& segment =
						m_ITM[i].m_Segments[iSegment];

					if (segment.m_szTxt[0] == '\0')
						continue;

					D3DCOLOR segmentColor =
						segment.m_dwColor;

					if (m_iSelectedItem == i)
					{
						segmentColor =
							D3DCOLOR_ARGB(255, 255, 128, 0);
					}

					m_pFontMgr->Draw(
						m_iFont,
						true,
						iPosX,
						iPosY,
						segmentColor,
						segment.m_szTxt
					);

					if (segment.m_bBold)
					{
						m_pFontMgr->Draw(
							m_iFont,
							true,
							iPosX + 1,
							iPosY,
							segmentColor,
							segment.m_szTxt
						);
					}

					SIZE textSize =
						m_pFontMgr->GetFontTextExtent(
							m_iFont,
							segment.m_szTxt
						);

					int iSegmentWidth =
						textSize.cx;

					if (segment.m_bBold)
						iSegmentWidth += 1;

					segment.m_rcHitBox.left =
						m_sPosition.x + iPosX;

					segment.m_rcHitBox.top =
						m_sPosition.y + iPosY;

					segment.m_rcHitBox.right =
						segment.m_rcHitBox.left +
						iSegmentWidth;

					segment.m_rcHitBox.bottom =
						segment.m_rcHitBox.top +
						m_iCharHeight;

					iPosX += iSegmentWidth;
				}
			}
			else
			{
				if (strlen(m_ITM[i].m_szTxt) > 0)
				{
					m_pFontMgr->Draw(
						m_iFont,
						true,
						0,
						iPosY,
						dwColor,
						m_ITM[i].m_szTxt
					);
				}
				else
				{
					m_pFontMgr->Draw(
						m_iFont,
						true,
						0,
						iPosY,
						dwColor,
						" "
					);
				}
			}

			iPosY += m_iCharHeight + m_iLineSpace;
		}
	}
}

/*
void CTListBox::SelectItem()
{
	//텍스트 출력

	POINT sPT = { g_ScenMGR.m_iMosPosX,g_ScenMGR.m_iMosPosY };
	RECT  sRT;

	for(int i=0;i<m_nMaxLnCnt;i++) {
		SetRect(&sRT,m_iSX+3,m_iSY+5+(i*m_nOneLnHight),m_iSX+3+m_iWidth,m_iSY+25+(i*m_nOneLnHight));
		if(PtInRect(&sRT,sPT)) {
			m_nSelectLine = i+m_nPutLnNum;
			return;
		}
	}
}
*/

void CTListBox::SetText(int index, const char* text, D3DCOLOR dwColor)
{
	if (text == NULL)	return;
	if (m_ITM.empty()) return;
	if (index < 0 || index >= m_ITM.size()) return;

	t_list_item itm;
	ZeroMemory(&itm, sizeof(t_list_item));
	int iLen = (int)strlen(text);
	if (iLen <= m_nMaxPutChar)
		strcpy(itm.m_szTxt, text);
	else
		strncpy(itm.m_szTxt, text, sizeof(itm.m_szTxt));

	itm.m_dwColor = dwColor;
	m_ITM[index] = itm;
}
///한라인에 표시할수 있는 최대문자길이보다 크면 잘라서 추가한다.
void CTListBox::AppendText(const char* szTxt, D3DCOLOR dwColor, bool bAutoIncValue)
{
	if (szTxt == NULL)
		return;

	///최대 아이템수를 넘으면 제일먼저 들어온 아이템을 버린다.
	if ((m_iMaxSize > 0) && !m_ITM.empty() && (m_iMaxSize <= (int)m_ITM.size()))
		m_ITM.pop_front();

	t_list_item itm;
	ZeroMemory(&itm, sizeof(t_list_item));
	itm.m_bDrawn = false;
	int iLen = (int)strlen(szTxt);


	CTSplitString szString;
	SIZE szSize = szString.GetSizeText(m_iFont, szTxt);

	//홍근 :
	if (szSize.cx <= m_iWidth)
		//if( iLen <= m_nMaxPutChar )
	{
		strcpy(itm.m_szTxt, szTxt);
		itm.m_dwColor = dwColor;
		m_ITM.push_back(itm);
	}
	else
	{
		if (m_nMaxPutChar <= 0)
		{
			strcpy(itm.m_szTxt, szTxt);
			itm.m_dwColor = dwColor;
			m_ITM.push_back(itm);

		}
		else
		{
			CTSplitString TempString(m_iFont, (char*)szTxt, m_iWidth, CTControlMgr::GetInstance()->GetCodePage());
			for (int i = 0; i < TempString.GetLineCount(); ++i)
			{
				strcpy(itm.m_szTxt, TempString.GetString(i));
				itm.m_dwColor = dwColor;
				m_ITM.push_back(itm);
			}
		}
	}
	if (bAutoIncValue)
		SetValue(GetMaximum());
}

void CTListBox::AppendTextSegments(
	const t_list_segment* pSegments,
	int iSegmentCount,
	bool bAutoIncValue
)
{
	if (pSegments == NULL)
		return;

	if (iSegmentCount <= 0)
		return;

	if (iSegmentCount > MAX_LIST_SEGMENTS)
		iSegmentCount = MAX_LIST_SEGMENTS;

	if ((m_iMaxSize > 0) &&
		!m_ITM.empty() &&
		(m_iMaxSize <= (int)m_ITM.size()))
	{
		m_ITM.pop_front();
	}

	t_list_item item;
	ZeroMemory(&item, sizeof(t_list_item));

	item.m_bDrawn = false;
	item.m_iSegmentCount = iSegmentCount;

	std::string strCompleteText;

	for (int i = 0; i < iSegmentCount; ++i)
	{
		strncpy(
			item.m_Segments[i].m_szTxt,
			pSegments[i].m_szTxt,
			MAX_PATH - 1
		);

		item.m_Segments[i].m_szTxt[MAX_PATH - 1] = '\0';

		item.m_Segments[i].m_dwColor =
			pSegments[i].m_dwColor;

		item.m_Segments[i].m_btType =
			pSegments[i].m_btType;

		item.m_Segments[i].m_iLinkID =
			pSegments[i].m_iLinkID;

		item.m_Segments[i].m_bBold =
			pSegments[i].m_bBold;

		strCompleteText += item.m_Segments[i].m_szTxt;
	}

	strncpy(
		item.m_szTxt,
		strCompleteText.c_str(),
		MAX_PATH - 1
	);

	item.m_szTxt[MAX_PATH - 1] = '\0';

	if (iSegmentCount > 0)
		item.m_dwColor = item.m_Segments[0].m_dwColor;

	m_ITM.push_back(item);

	if (bAutoIncValue)
		SetValue(GetMaximum());
}

int CTListBox::GetItemLinkAt(POINT ptMouse)
{
	if (!IsVision())
		return 0;

	for (
		li_item_vec_itor itemIter = m_ITM.begin();
		itemIter != m_ITM.end();
		++itemIter
		)
	{
		for (
			int iSegment = 0;
			iSegment < itemIter->m_iSegmentCount;
			++iSegment
			)
		{
			t_list_segment& segment =
				itemIter->m_Segments[iSegment];

			if (
				segment.m_btType !=
				LIST_SEGMENT_ITEM_LINK
				)
			{
				continue;
			}

			if (segment.m_iLinkID <= 0)
				continue;

			if (IsRectEmpty(&segment.m_rcHitBox))
				continue;

			if (PtInRect(
				&segment.m_rcHitBox,
				ptMouse
			))
			{
				return segment.m_iLinkID;
			}
		}
	}

	return 0;
}

void CTListBox::ClearText()
{
	m_ITM.clear();
	SetValue(0);
}
void CTListBox::DeleteText(int iLineNo)
{
}

const char* CTListBox::GetText(int iLineNo)
{
	if (iLineNo < 0 || iLineNo >= (short)m_ITM.size()) return NULL;

	return m_ITM[iLineNo].m_szTxt;
}

t_list_item	CTListBox::GetItem(int iLineNo)
{
	t_list_item itm;
	ZeroMemory(&itm, sizeof(t_list_item));
	itm.m_bDrawn = true;
	if (iLineNo < 0 || iLineNo >= (short)m_ITM.size()) return itm;
	return m_ITM[iLineNo];
}

int CTListBox::GetValue()
{
	return m_nPutLnNum;
}
int CTListBox::GetExtent()
{
	return m_nMaxLnCnt;
}
int CTListBox::GetMaximum()
{
	return (int)m_ITM.size();
}
int CTListBox::GetMinimum()
{
	return 0;
}

void CTListBox::SetValue(int i)
{
	if (GetMaximum() <= m_nMaxLnCnt)
	{
		m_nPutLnNum = 0;
	}
	else if (i > GetMaximum() - m_nMaxLnCnt)
	{
		m_nPutLnNum = GetMaximum() - m_nMaxLnCnt;
	}
	else
	{
		m_nPutLnNum = i;
	}

	if (m_nPutLnNum < 0)
		m_nPutLnNum = 0;

}

void CTListBox::SetExtent(int i)
{
	m_nMaxLnCnt = i;
}

void CTListBox::SetMaximum(int i)
{

}

void CTListBox::SetMinimum(int i)
{

}

RECT CTListBox::GetWindowRect()
{
	RECT rc = {
		m_sPosition.x, m_sPosition.y,
		m_sPosition.x + m_iWidth, m_sPosition.y + m_iHeight
	};
	return rc;
}

bool CTListBox::IsLastItemDrawn()
{
	t_list_item	item = GetItem(GetMaximum() - 1);
	return item.m_bDrawn;
}

const char* CTListBox::GetSelectedItem()
{
	return GetText(m_iSelectedItem);
}


void CTListBox::SetFont(int iFont)
{
	m_iFont = iFont;
}