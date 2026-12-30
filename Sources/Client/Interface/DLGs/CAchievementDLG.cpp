#include "stdafx.h"
#include "CAchievementDlg.h"

#include "it_mgr.h"
#include "System/CGame.h"
#include "IO_ImageRes.h"
#include "CTDrawImpl.h"
#include "ResourceMgr.h"
#include "TControlMgr.h"

#include "TScrollBar.h"

#include "../Util/VFSManager.h"
#include "../Util/CFileSystem.h"
#include "avatarinfodlg.h"
#include "../RmlUi/LunaRmlAchievement.h"
#include "../../CApplication.h"
#include "../../Object.h"
#include "TEditBox.h"
#include "TCommand.h"
#include <cctype>

#include <comdef.h>
#include <string>
#include <map>


//-------------------------------------------------------------------------------------------------
// Pending achievement progress
//-------------------------------------------------------------------------------------------------
namespace
{
	typedef std::map<
		int,
		SPendingAchievementProgress
	> PendingAchievementProgressMap;

	PendingAchievementProgressMap
		g_PendingAchievementProgress;
}


//-------------------------------------------------------------------------------------------------
void StorePendingAchievementProgress(
	int iAchievementID,
	int iCurrent,
	bool bCompleted,
	bool bShowPopup
)
{
	if (iAchievementID <= 0)
		return;

	SPendingAchievementProgress& Progress =
		g_PendingAchievementProgress[
			iAchievementID
		];

	Progress.iCurrent =
		iCurrent;

	Progress.bCompleted =
		bCompleted;

	Progress.bShowPopup =
		Progress.bShowPopup || bShowPopup;
}


//-------------------------------------------------------------------------------------------------
bool HasPendingAchievementPopup()
{
	PendingAchievementProgressMap::const_iterator it =
		g_PendingAchievementProgress.begin();

	while (it !=
		g_PendingAchievementProgress.end())
	{
		if (it->second.bShowPopup)
			return true;

		++it;
	}

	return false;
}


//-------------------------------------------------------------------------------------------------
void ApplyPendingAchievementProgress(
	CAchievementDlg* pAchievementDlg
)
{
	if (pAchievementDlg == NULL)
		return;

	PendingAchievementProgressMap::iterator it =
		g_PendingAchievementProgress.begin();

	while (it !=
		g_PendingAchievementProgress.end())
	{
		pAchievementDlg->UpdateAchievementProgress(
			it->first,
			it->second.iCurrent,
			it->second.bCompleted
		);

		if (it->second.bShowPopup)
		{
			CTDialog* pInfoDlg =
				g_itMGR.FindDlg(
					DLG_TYPE_INFO
				);

			/*
				Keep this pending achievement
				until the info dialog exists.
			*/
			if (pInfoDlg == NULL)
			{
				++it;
				continue;
			}

			pAchievementDlg->ShowCompletionPopup(
				it->first
			);
		}

		PendingAchievementProgressMap::iterator
			itErase = it;

		++it;

		g_PendingAchievementProgress.erase(
			itErase
		);
	}
}


//-------------------------------------------------------------------------------------------------
// XML helpers
//-------------------------------------------------------------------------------------------------
namespace
{
	int GetXMLAttributeInt(
		MSXML::IXMLDOMNamedNodeMap* pAttributes,
		const char* pszName
	)
	{
		if (pAttributes == NULL ||
			pszName == NULL)
		{
			return 0;
		}

		MSXML::IXMLDOMNodePtr pAttribute =
			pAttributes->getNamedItem(
				_bstr_t(pszName)
			);

		if (pAttribute == NULL)
			return 0;

		VARIANT Value;
		VariantInit(&Value);

		if (FAILED(
			pAttribute->get_nodeValue(
				&Value
			)
		))
		{
			VariantClear(&Value);
			return 0;
		}

		_bstr_t bstrValue(Value);

		const char* pszValue =
			(const char*)bstrValue;

		const int iResult =
			pszValue != NULL
			? atoi(pszValue)
			: 0;

		VariantClear(&Value);

		return iResult;
	}


	//---------------------------------------------------------------------------------------------
	std::string GetXMLAttributeString(
		MSXML::IXMLDOMNamedNodeMap* pAttributes,
		const char* pszName
	)
	{
		if (pAttributes == NULL ||
			pszName == NULL)
		{
			return "";
		}

		MSXML::IXMLDOMNodePtr pAttribute =
			pAttributes->getNamedItem(
				_bstr_t(pszName)
			);

		if (pAttribute == NULL)
			return "";

		VARIANT Value;
		VariantInit(&Value);

		if (FAILED(
			pAttribute->get_nodeValue(
				&Value
			)
		))
		{
			VariantClear(&Value);
			return "";
		}

		_bstr_t bstrValue(Value);

		const char* pszValue =
			(const char*)bstrValue;

		std::string strResult =
			pszValue != NULL
			? pszValue
			: "";

		VariantClear(&Value);

		return strResult;
	}


	//---------------------------------------------------------------------------------------------
	std::string GetXMLNodeName(
		MSXML::IXMLDOMNode* pNode
	)
	{
		if (pNode == NULL)
			return "";

		BSTR bstrNodeName =
			NULL;

		if (FAILED(
			pNode->get_nodeName(
				&bstrNodeName
			)
		))
		{
			return "";
		}

		if (bstrNodeName == NULL)
			return "";

		_bstr_t strNodeName(
			bstrNodeName,
			false
		);

		const char* pszNodeName =
			(const char*)strNodeName;

		if (pszNodeName == NULL)
			return "";

		return pszNodeName;
	}


	//---------------------------------------------------------------------------------------------
	/*
		Client-side progress requirement.

		The client does NOT evaluate achievement
		conditions.

		This helper only tries to obtain a sensible
		progress maximum for display purposes.

		For example:

			<kill quantity="10" />

		will show:

			0 / 10

		For stat / OR / AND / etc. the achievement
		is treated as boolean and uses 1.
	*/
	int GetDisplayRequiredFromCondition(
		MSXML::IXMLDOMNode* pAchievementNode
	)
	{
		if (pAchievementNode == NULL)
			return 1;

		MSXML::IXMLDOMNodeList*
			pChildList = NULL;

		if (FAILED(
			pAchievementNode->get_childNodes(
				&pChildList
			)
		) ||
			pChildList == NULL)
		{
			return 1;
		}

		long iNodeCount =
			0;

		pChildList->get_length(
			&iNodeCount
		);

		/*
			Only use quantity automatically when the
			achievement has one direct <kill> condition.

			Complex AND/OR/MULTIPLE achievements are
			treated as boolean on the client.
		*/
		int iElementCount =
			0;

		int iKillQuantity =
			0;

		bool bSingleKill =
			false;

		for (
			long i = 0;
			i < iNodeCount;
			++i
			)
		{
			MSXML::IXMLDOMNodePtr pChild =
				pChildList->Getitem(i);

			if (pChild == NULL)
				continue;

			MSXML::DOMNodeType NodeType;

			if (FAILED(
				pChild->get_nodeType(
					&NodeType
				)
			))
			{
				continue;
			}

			if (NodeType !=
				MSXML::NODE_ELEMENT)
			{
				continue;
			}

			++iElementCount;

			const std::string strNodeName =
				GetXMLNodeName(
					pChild
				);

			if (strNodeName == "kill")
			{
				MSXML::IXMLDOMNamedNodeMap*
					pAttributes = NULL;

				if (SUCCEEDED(
					pChild->get_attributes(
						&pAttributes
					)
				) &&
					pAttributes != NULL)
				{
					iKillQuantity =
						GetXMLAttributeInt(
							pAttributes,
							"quantity"
						);

					pAttributes->Release();
					pAttributes = NULL;

					bSingleKill =
						true;
				}
			}
			else
			{
				bSingleKill =
					false;
			}
		}

		pChildList->Release();
		pChildList = NULL;

		if (iElementCount == 1 &&
			bSingleKill &&
			iKillQuantity > 0)
		{
			return iKillQuantity;
		}

		return 1;
	}
}


//-------------------------------------------------------------------------------------------------
// CAchievementDlg
//-------------------------------------------------------------------------------------------------
CAchievementDlg::CAchievementDlg()
	: m_iSelectedCategory(
		ACH_CATEGORY_ALL
	),
	m_bAchievementsLoaded(false),
	m_bScrollModelConnected(false)
{
}


//-------------------------------------------------------------------------------------------------
CAchievementDlg::~CAchievementDlg()
{
    if(m_rmlSearch)m_rmlSearch->Hide();
    delete m_rmlSearch;
}


//-------------------------------------------------------------------------------------------------
unsigned int CAchievementDlg::Process(
	UINT uiMsg,
	WPARAM wParam,
	LPARAM lParam
)
{
	if (!IsVision())
		return 0;
    if(RmlPrepare())return RmlProcess(uiMsg,wParam,lParam);


	//---------------------------------------------------------------------------------------------
	// Mouse wheel scrolling
	//---------------------------------------------------------------------------------------------
	/*
		CTDialog::Process() does not necessarily return a control ID
		for WM_MOUSEWHEEL while the mouse is over our custom-drawn
		achievement list.

		Handle the wheel directly here so the scroll model moves
		even though the list itself is not a normal child control.
	*/
	if (uiMsg == WM_MOUSEWHEEL)
	{
		UpdateAchievementScrollModel();


		const short nWheelDelta =
			(short)HIWORD(wParam);


		if (nWheelDelta != 0)
		{
			int iScrollSteps =
				(int)nWheelDelta /
				WHEEL_DELTA;


			if (iScrollSteps == 0)
			{
				iScrollSteps =
					nWheelDelta > 0
					? 1
					: -1;
			}


			m_AchievementScrollModel.SetValue(
				m_AchievementScrollModel.GetValue() -
				iScrollSteps
			);


			CTScrollBar* pScrollBar =
				(CTScrollBar*)Find(
					IID_SCROLLBAR_ACHIEVEMENTS
				);


			if (pScrollBar != NULL)
			{
				pScrollBar->SetValue(
					m_AchievementScrollModel.GetValue()
				);
			}


			return uiMsg;
		}
	}


	unsigned int uiProcessID =
		CTDialog::Process(
			uiMsg,
			wParam,
			lParam
		);


	if (uiProcessID)
	{
		switch (uiMsg)
		{
		case WM_LBUTTONUP:

			if (On_LButtonUP(
				uiProcessID
			))
			{
				return uiMsg;
			}

			break;

		default:
			break;
		}


		return uiMsg;
	}


	return 0;
}

//-------------------------------------------------------------------------------------------------
void CAchievementDlg::UpdateAchievementScrollModel()
{
	const POINT ptDialog =
		GetPosition();

	RECT rcAchievementArea;

	rcAchievementArea.left =
		ptDialog.x + 174;

	rcAchievementArea.top =
		ptDialog.y + 108;

	rcAchievementArea.right =
		ptDialog.x + 570;

	rcAchievementArea.bottom =
		ptDialog.y + 453;

	m_AchievementScrollModel.SetWindowRect(
		rcAchievementArea
	);

	m_AchievementScrollModel.SetExtent(
		5
	);

	m_AchievementScrollModel.SetMaximum(
		GetVisibleAchievementCount()
	);

	if (!m_bScrollModelConnected)
	{
		CTScrollBar* pScrollBar =
			(CTScrollBar*)Find(
				IID_SCROLLBAR_ACHIEVEMENTS
			);

		if (pScrollBar != NULL)
		{
			pScrollBar->SetModel(
				&m_AchievementScrollModel
			);

			pScrollBar->SetValue(
				m_AchievementScrollModel.GetValue()
			);

			m_bScrollModelConnected =
				true;
		}
	}
}


//-------------------------------------------------------------------------------------------------
int CAchievementDlg::GetVisibleAchievementCount() const
{
	int iCount =
		0;

	for (
		size_t i = 0;
		i < m_Achievements.size();
		++i
		)
	{
		const SAchievementData&
			Achievement =
			m_Achievements[i];

		if (m_iSelectedCategory ==
			ACH_CATEGORY_ALL)
		{
			++iCount;
		}
		else if (
			Achievement.iCategory ==
			m_iSelectedCategory
			)
		{
			++iCount;
		}
	}

	return iCount;
}


//-------------------------------------------------------------------------------------------------
void CAchievementDlg::ResetAchievementScroll()
{
	m_AchievementScrollModel.SetValue(
		0
	);

	CTScrollBar* pScrollBar =
		(CTScrollBar*)Find(
			IID_SCROLLBAR_ACHIEVEMENTS
		);

	if (pScrollBar != NULL)
	{
		pScrollBar->MoveHome();
	}
}


//-------------------------------------------------------------------------------------------------
void CAchievementDlg::Draw()
{
	if (!IsVision())
		return;
    if(RmlDraw())return;

	UpdateAchievementScrollModel();

	CTDialog::Draw();

	DrawAchievementList();
}


//-------------------------------------------------------------------------------------------------
void CAchievementDlg::DrawAchievementList()
{
	/*
		The filtering itself is now handled inside
		DrawAchievements().

		So every category uses the same renderer.
	*/
	DrawAchievements();
}


//-------------------------------------------------------------------------------------------------
void CAchievementDlg::DrawAchievements()
{
	CTDrawImpl* pDrawObj =
		g_itMGR.GetDrawImplPtr();

	if (pDrawObj == NULL)
		return;

	const POINT ptDialog =
		GetPosition();

	const int iStartX =
		ptDialog.x + 176;

	const int iStartY =
		ptDialog.y + 108;

	const int iEntrySpacing =
		70;

	int iVisibleIndex =
		0;

	const int iFirstVisibleIndex =
		m_AchievementScrollModel.GetValue();

	const int iVisibleCount =
		m_AchievementScrollModel.GetExtent();

	const int iLastVisibleIndex =
		iFirstVisibleIndex +
		iVisibleCount;

	for (
		size_t i = 0;
		i < m_Achievements.size();
		++i
		)
	{
		const SAchievementData&
			Achievement =
			m_Achievements[i];

		if (m_iSelectedCategory !=
			ACH_CATEGORY_ALL &&
			Achievement.iCategory !=
			m_iSelectedCategory)
		{
			continue;
		}

		const int iDrawX =
			iStartX;

		if (iVisibleIndex <
			iFirstVisibleIndex)
		{
			++iVisibleIndex;
			continue;
		}

		if (iVisibleIndex >=
			iLastVisibleIndex)
		{
			break;
		}

		const int iDrawRow =
			iVisibleIndex -
			iFirstVisibleIndex;

		const int iDrawY =
			iStartY +
			(iDrawRow * iEntrySpacing);

		CResourceMgr* pResourceMgr =
			CResourceMgr::GetInstance();

		if (pResourceMgr == NULL)
			return;

		const char* pszBackgroundGID =
			Achievement.bCompleted
			? "ACH_ENTRY_BG_NORMAL"
			: "ACH_ENTRY_BG_COMPLETE";

		const int iBackgroundGID =
			pResourceMgr->GetImageNID(
				IMAGE_RES_UI,
				pszBackgroundGID
			);

		if (iBackgroundGID >= 0)
		{
			pDrawObj->Draw(
				iDrawX,
				iDrawY,
				IMAGE_RES_UI,
				iBackgroundGID
			);
		}

		/*
			The background is drawn using absolute
			coordinates.

			Restore the dialog transform before
			drawing fonts.
		*/
		D3DXMATRIX mat;

		D3DXMatrixTranslation(
			&mat,
			(float)ptDialog.x,
			(float)ptDialog.y,
			0.0f
		);

		::setTransformSprite(
			mat
		);

		const int iRelativeX =
			iDrawX -
			ptDialog.x;

		const int iRelativeY =
			iDrawY -
			ptDialog.y;

		//-----------------------------------------------------------------------------------------
		// Title
		//-----------------------------------------------------------------------------------------
		drawFont(
			g_GameDATA.m_hFONT[
				FONT_OUTLINE_11_BOLD
			],
			true,
			iRelativeX + 63,
			iRelativeY + 4,
			D3DCOLOR_ARGB(
				255,
				255,
				255,
				0
			),
			Achievement.strTitle.c_str()
		);


		//-----------------------------------------------------------------------------------------
		// Description
		//
		// Arua has separate unlocked and locked
		// descriptions.
		//-----------------------------------------------------------------------------------------
		const char* pszDescription =
			Achievement.strDescription.c_str();

		if (!Achievement.bCompleted &&
			!Achievement.strLockedDescription.empty())
		{
			pszDescription =
				Achievement
				.strLockedDescription
				.c_str();
		}

		drawFont(
			g_GameDATA.m_hFONT[
				FONT_NORMAL_OUTLINE
			],
			true,
			iRelativeX + 63,
			iRelativeY + 24,
			D3DCOLOR_ARGB(
				255,
				255,
				255,
				255
			),
			pszDescription
		);


		//-----------------------------------------------------------------------------------------
		// Progress
		//-----------------------------------------------------------------------------------------
		char szProgress[64];

		if (Achievement.bCompleted)
		{
			sprintf(
				szProgress,
				"Completed!"
			);
		}
		else
		{
			sprintf(
				szProgress,
				"%d / %d",
				Achievement.iCurrent,
				Achievement.iRequired
			);
		}

		DWORD dwProgressColor =
			Achievement.bCompleted
			? D3DCOLOR_ARGB(
				255,
				120,
				255,
				120
			)
			: D3DCOLOR_ARGB(
				255,
				255,
				255,
				255
			);

		RECT rcProgress =
		{
			iRelativeX + 250,
			iRelativeY + 19,
			iRelativeX + 375,
			iRelativeY + 43
		};

		::drawFont(
			g_GameDATA.m_hFONT[
				FONT_NORMAL_OUTLINE
			],
			true,
			&rcProgress,
			dwProgressColor,
			DT_RIGHT |
			DT_VCENTER,
			szProgress
		);


		//-----------------------------------------------------------------------------------------
		// Reward title
		//-----------------------------------------------------------------------------------------
		if (Achievement.iRewardTitleID > 0 &&
			Achievement.iRewardTitleID <
			g_TblPLAYER_TITLES.m_nDataCnt &&
			g_TblPLAYER_TITLES.m_nColCnt >= 5)
		{
			char* pszRewardTitleName =
				g_TblPLAYER_TITLES
				.m_ppVALUE[
					Achievement.iRewardTitleID
				][1]
						.GetSTR();

					if (pszRewardTitleName != NULL &&
						pszRewardTitleName[0] != '\0')
					{
						char szRewardTitle[256];

						sprintf(
							szRewardTitle,
							"Title: %s",
							pszRewardTitleName
						);

						drawFont(
							g_GameDATA.m_hFONT[
								FONT_NORMAL_OUTLINE
							],
							true,
							iRelativeX + 63,
							iRelativeY + 46,
							D3DCOLOR_ARGB(
								255,
								255,
								255,
								255
							),
							szRewardTitle
						);
					}
		}


		//-----------------------------------------------------------------------------------------
		// Icon
		//-----------------------------------------------------------------------------------------
		const int iIconX =
			iDrawX + 12;

		const int iIconY =
			iDrawY + 12;

		/*
			Keep current behaviour:
			the achievement icon is only visible
			after completion.
		*/
		if (Achievement.bCompleted &&
			Achievement.iIconID > 0)
		{
			pDrawObj->Draw(
				iIconX,
				iIconY,
				Achievement.iIconModule,
				Achievement.iIconID
			);
		}

		++iVisibleIndex;
	}
}


//-------------------------------------------------------------------------------------------------
void CAchievementDlg::Show()
{
	EnsureAchievementsLoaded();

	CTDialog::Show();
}


//-------------------------------------------------------------------------------------------------
void CAchievementDlg::Hide()
{
    RmlRestore();
	CTDialog::Hide();
}


//-------------------------------------------------------------------------------------------------
bool CAchievementDlg::On_LButtonUP(
	unsigned int uiControlID
)
{
	switch (uiControlID)
	{
	case IID_BTN_CLOSE:

		g_itMGR.CloseDialog(
			DLG_TYPE_ACHIEVEMENT
		);

		return true;


	case IID_BTN_ALL:

		m_iSelectedCategory =
			ACH_CATEGORY_ALL;

		ResetAchievementScroll();

		return true;


	case IID_BTN_GENERAL:

		m_iSelectedCategory =
			ACH_CATEGORY_GENERAL;

		ResetAchievementScroll();

		return true;


	case IID_BTN_CLAN:

		m_iSelectedCategory =
			ACH_CATEGORY_CLAN;

		ResetAchievementScroll();

		return true;


	case IID_BTN_EVENTS:

		m_iSelectedCategory =
			ACH_CATEGORY_EVENTS;

		ResetAchievementScroll();

		return true;


	case IID_BTN_MONSTERS:

		m_iSelectedCategory =
			ACH_CATEGORY_MONSTERS;

		ResetAchievementScroll();

		return true;


	case IID_BTN_QUESTS:

		m_iSelectedCategory =
			ACH_CATEGORY_QUESTS;

		ResetAchievementScroll();

		return true;


	case IID_BTN_TRANSPORT:

		m_iSelectedCategory =
			ACH_CATEGORY_TRANSPORT;

		ResetAchievementScroll();

		return true;


	default:
		break;
	}

	return false;
}


//-------------------------------------------------------------------------------------------------
int CAchievementDlg::ParseCategory(
	const std::string& strCategory
) const
{
	if (strCategory == "General")
		return ACH_CATEGORY_GENERAL;

	if (strCategory == "Clan")
		return ACH_CATEGORY_CLAN;

	if (strCategory == "Events")
		return ACH_CATEGORY_EVENTS;

	if (strCategory == "Monsters")
		return ACH_CATEGORY_MONSTERS;

	if (strCategory == "Quests")
		return ACH_CATEGORY_QUESTS;

	if (strCategory == "Transport" || strCategory == "Transportation")
		return ACH_CATEGORY_TRANSPORT;

	return ACH_CATEGORY_ALL;
}


//-------------------------------------------------------------------------------------------------
bool CAchievementDlg::LoadAchievementsFromXML()
{
	CFileSystem* pFileSystem =
		__SingletonVFSManager.GetFileSystem();

	if (pFileSystem == NULL)
		return false;


	const char* pszFileName =
		"3DDATA\\Achievements\\Achievements.xml";


	bool bResult =
		false;


	MSXML::IXMLDOMDocument*
		pDocument = NULL;

	MSXML::IXMLDOMElement*
		pRoot = NULL;

	MSXML::IXMLDOMNodeList*
		pCategoryList = NULL;


	do
	{
		//-----------------------------------------------------------------------------------------
		// Load XML from VFS / loose file
		//-----------------------------------------------------------------------------------------
		if (!pFileSystem->OpenFile(
			pszFileName,
			OPEN_READ_BIN
		))
		{
			break;
		}


		if (!pFileSystem->ReadToMemory())
		{
			break;
		}


		unsigned char* pData =
			pFileSystem->GetData();

		const int iSize =
			pFileSystem->GetSize();


		if (pData == NULL ||
			iSize <= 0)
		{
			break;
		}


		/*
			Do not assume VFS memory is null terminated.
	*/
		std::string strXML(
			(const char*)pData,
			(size_t)iSize
		);


		//-----------------------------------------------------------------------------------------
		// Create XML DOM
		//-----------------------------------------------------------------------------------------
		HRESULT hr =
			CoCreateInstance(
				MSXML::CLSID_DOMDocument,
				NULL,
				CLSCTX_INPROC_SERVER |
				CLSCTX_LOCAL_SERVER,
				MSXML::IID_IXMLDOMDocument,
				(LPVOID*)&pDocument
			);


		if (FAILED(hr) ||
			pDocument == NULL)
		{
			break;
		}


		pDocument->put_async(
			VARIANT_FALSE
		);

		pDocument->put_validateOnParse(
			VARIANT_FALSE
		);

		pDocument->put_resolveExternals(
			VARIANT_FALSE
		);


		const VARIANT_BOOL bXMLLoaded =
			pDocument->loadXML(
				_bstr_t(
					strXML.c_str()
				)
			);


		if (bXMLLoaded ==
			VARIANT_FALSE)
		{
			break;
		}


		//-----------------------------------------------------------------------------------------
		// Root
		//-----------------------------------------------------------------------------------------
		hr =
			pDocument->get_documentElement(
				&pRoot
			);


		if (FAILED(hr) ||
			pRoot == NULL)
		{
			break;
		}


		const std::string strRootName =
			GetXMLNodeName(
				pRoot
			);


		if (strRootName != "achievements" &&
			strRootName != "Achievements")
		{
			break;
		}


		hr =
			pRoot->get_childNodes(
				&pCategoryList
			);


		if (FAILED(hr) ||
			pCategoryList == NULL)
		{
			break;
		}


		m_Achievements.clear();


		long iCategoryNodeCount =
			0;


		pCategoryList->get_length(
			&iCategoryNodeCount
		);


		//-----------------------------------------------------------------------------------------
		// <category>
		//-----------------------------------------------------------------------------------------
		for (
			long iCategory = 0;
			iCategory <
			iCategoryNodeCount;
			++iCategory
			)
		{
			MSXML::IXMLDOMNodePtr
				pCategoryNode =
				pCategoryList->Getitem(
					iCategory
				);


			if (pCategoryNode == NULL)
				continue;


			MSXML::DOMNodeType
				CategoryNodeType;


			if (FAILED(
				pCategoryNode->get_nodeType(
					&CategoryNodeType
				)
			))
			{
				continue;
			}


			if (CategoryNodeType !=
				MSXML::NODE_ELEMENT)
			{
				continue;
			}


			const std::string
				strCategoryNodeName =
				GetXMLNodeName(
					pCategoryNode
				);


			if (strCategoryNodeName !=
				"category")
			{
				continue;
			}


			MSXML::IXMLDOMNamedNodeMap*
				pCategoryAttributes =
				NULL;


			if (FAILED(
				pCategoryNode->get_attributes(
					&pCategoryAttributes
				)
			) ||
				pCategoryAttributes == NULL)
			{
				continue;
			}


			const std::string strCategory =
				GetXMLAttributeString(
					pCategoryAttributes,
					"name"
				);


			pCategoryAttributes->Release();
			pCategoryAttributes =
				NULL;


			const int iCategoryID =
				ParseCategory(
					strCategory
				);


			//-------------------------------------------------------------------------------------
			// Achievements inside this category
			//-------------------------------------------------------------------------------------
			MSXML::IXMLDOMNodeList*
				pAchievementList =
				NULL;


			if (FAILED(
				pCategoryNode->get_childNodes(
					&pAchievementList
				)
			) ||
				pAchievementList == NULL)
			{
				continue;
			}


			long iAchievementNodeCount =
				0;


			pAchievementList->get_length(
				&iAchievementNodeCount
			);


			for (
				long iAchievement = 0;
				iAchievement <
				iAchievementNodeCount;
				++iAchievement
				)
			{
				MSXML::IXMLDOMNodePtr
					pAchievementNode =
					pAchievementList->Getitem(
						iAchievement
					);


				if (pAchievementNode == NULL)
					continue;


				MSXML::DOMNodeType
					AchievementNodeType;


				if (FAILED(
					pAchievementNode->get_nodeType(
						&AchievementNodeType
					)
				))
				{
					continue;
				}


				if (AchievementNodeType !=
					MSXML::NODE_ELEMENT)
				{
					continue;
				}


				const std::string
					strAchievementNodeName =
					GetXMLNodeName(
						pAchievementNode
					);


				if (strAchievementNodeName !=
					"achievement")
				{
					continue;
				}


				MSXML::IXMLDOMNamedNodeMap*
					pAttributes =
					NULL;


				if (FAILED(
					pAchievementNode->get_attributes(
						&pAttributes
					)
				) ||
					pAttributes == NULL)
				{
					continue;
				}


				SAchievementData Data;


				//---------------------------------------------------------------------------------
				// Metadata
				//---------------------------------------------------------------------------------
				Data.iID =
					GetXMLAttributeInt(
						pAttributes,
						"id"
					);


				Data.iCategory =
					iCategoryID;


				Data.iRewardTitleID =
					GetXMLAttributeInt(
						pAttributes,
						"rewardTitleID"
					);


				Data.iGameScore =
					GetXMLAttributeInt(
						pAttributes,
						"gamerscore"
					);


				Data.iIconID =
					GetXMLAttributeInt(
						pAttributes,
						"icon"
					);


				Data.iIconModule =
					GetXMLAttributeInt(
						pAttributes,
						"iconmodule"
					);


				if (Data.iIconModule <= 0 ||
					Data.iIconModule >=
					IMAGE_RES_MAX)
				{
					Data.iIconModule =
						IMAGE_RES_ITEM;
				}


				Data.strTitle =
					GetXMLAttributeString(
						pAttributes,
						"name"
					);


				Data.strDescription =
					GetXMLAttributeString(
						pAttributes,
						"desc"
					);


				Data.strLockedDescription =
					GetXMLAttributeString(
						pAttributes,
						"locked"
					);


				pAttributes->Release();
				pAttributes =
					NULL;


				/*
					The actual achievement conditions
					are server authoritative.

					The client only derives a progress
					maximum for display.
				*/
				Data.iRequired =
					GetDisplayRequiredFromCondition(
						pAchievementNode
					);


				if (Data.iRequired <= 0)
				{
					Data.iRequired =
						1;
				}


				Data.iCurrent =
					0;

				Data.bCompleted =
					false;


				if (Data.iID <= 0 ||
					Data.strTitle.empty())
				{
					continue;
				}


				m_Achievements.push_back(
					Data
				);
			}


			pAchievementList->Release();
			pAchievementList =
				NULL;
		}


		bResult =
			!m_Achievements.empty();


	} while (false);


	if (pCategoryList != NULL)
	{
		pCategoryList->Release();
		pCategoryList =
			NULL;
	}


	if (pRoot != NULL)
	{
		pRoot->Release();
		pRoot =
			NULL;
	}


	if (pDocument != NULL)
	{
		pDocument->Release();
		pDocument =
			NULL;
	}


	pFileSystem->CloseFile();

	pFileSystem->ReleaseData();


	__SingletonVFSManager.ReturnToManager(
		pFileSystem
	);


	return bResult;
}


//-------------------------------------------------------------------------------------------------
void CAchievementDlg::UpdateAchievementProgress(
	int iAchievementID,
	int iCurrent,
	bool bCompleted
)
{
	if (iAchievementID <= 0)
		return;


	if (!m_bAchievementsLoaded)
	{
		if (!LoadAchievementsFromXML())
			return;


		m_bAchievementsLoaded =
			true;


		UpdateAchievementScrollModel();
	}


	for (
		size_t i = 0;
		i < m_Achievements.size();
		++i
		)
	{
		SAchievementData&
			Achievement =
			m_Achievements[i];


		if (Achievement.iID !=
			iAchievementID)
		{
			continue;
		}


		if (iCurrent < 0)
			iCurrent = 0;


        // The server completion bit is authoritative; the XML quantity is only a display hint.


		Achievement.iCurrent =
			iCurrent;


		Achievement.bCompleted =
			bCompleted;


		break;
	}
}


//-------------------------------------------------------------------------------------------------
void CAchievementDlg::ShowCompletionPopup(
	int iAchievementID
)
{
	for (
		size_t i = 0;
		i < m_Achievements.size();
		++i
		)
	{
		const SAchievementData&
			Achievement =
			m_Achievements[i];


		if (Achievement.iID !=
			iAchievementID)
		{
			continue;
		}


		const char* pszRewardTitle =
			"";


		if (Achievement.iRewardTitleID > 0 &&
			Achievement.iRewardTitleID <
			g_TblPLAYER_TITLES.m_nDataCnt &&
            g_TblPLAYER_TITLES.m_nColCnt >= 2)
		{
			pszRewardTitle =
				g_TblPLAYER_TITLES
				.m_ppVALUE[
					Achievement.iRewardTitleID
				][1]
						.GetSTR();


					if (pszRewardTitle ==
						NULL)
					{
						pszRewardTitle =
							"";
					}
		}


		//-----------------------------------------------------------------------------------------
		// System chat
		//-----------------------------------------------------------------------------------------
		std::string szAchievementMessage="Achievement unlocked: "+Achievement.strTitle;


		g_itMGR.AppendChatMsg(
			szAchievementMessage.c_str(),
			IT_MGR::CHAT_TYPE_SYSTEM,
			D3DCOLOR_ARGB(
				255,
				255,
				215,
				0
			)
		);


		//-----------------------------------------------------------------------------------------
		// Popup
		//-----------------------------------------------------------------------------------------
		CTDialog* pDlg =
			g_itMGR.FindDlg(
				DLG_TYPE_INFO
			);


		if (pDlg != NULL)
		{
			CAvatarInfoDlg*
				pAvatarInfoDlg =
				(CAvatarInfoDlg*)pDlg;


			pAvatarInfoDlg->
				ShowAchievementPopup(
					Achievement.strTitle.c_str(),
					Achievement.iIconModule,
					Achievement.iIconID,
					pszRewardTitle
				);
		}


		break;
	}
}


//-------------------------------------------------------------------------------------------------
void CAchievementDlg::EnsureAchievementsLoaded()
{
	if (!m_bAchievementsLoaded)
	{
		if (!LoadAchievementsFromXML())
			return;


		m_bAchievementsLoaded =
			true;


		UpdateAchievementScrollModel();
	}


	ApplyPendingAchievementProgress(
		this
	);
}

// LunaROSE achievement dashboard. The legacy XML data and server packets
// remain the sole source of achievement progress and rewards.
namespace
{
    namespace LA=LunaRmlAchievement;
    std::string AchievementLower(std::string s)
    {for(char& c:s)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return s;}
    const char* AchievementDescription(const SAchievementData& a)
    {return !a.bCompleted&&!a.strLockedDescription.empty()?a.strLockedDescription.c_str():a.strDescription.c_str();}
    const char* AchievementReward(const SAchievementData& a)
    {
        if(a.iRewardTitleID<=0||a.iRewardTitleID>=g_TblPLAYER_TITLES.m_nDataCnt||g_TblPLAYER_TITLES.m_nColCnt<2)return "";
        const char* s=g_TblPLAYER_TITLES.m_ppVALUE[a.iRewardTitleID][1].GetSTR();
        return s?s:"";
    }
    std::string AchievementTitleColor(const SAchievementData& a)
    {
        if(!*AchievementReward(a)||g_TblPLAYER_TITLES.m_nColCnt<5)return "#e6ba64";
        char color[8];
        sprintf(color,"#%02x%02x%02x",LA::Clamp(g_TblPLAYER_TITLES.m_ppVALUE[a.iRewardTitleID][2].GetINT(),0,255),
            LA::Clamp(g_TblPLAYER_TITLES.m_ppVALUE[a.iRewardTitleID][3].GetINT(),0,255),
            LA::Clamp(g_TblPLAYER_TITLES.m_ppVALUE[a.iRewardTitleID][4].GetINT(),0,255));
        return color;
    }
    bool AchievementAtlasReady(int module,int graphic)
    {
        if(module<0||module>=IMAGE_RES_MAX||graphic<=0)return false;
        CImageRes* res=CImageResManager::GetSingleton().GetImageRes(module);
        if(!res||graphic>=res->GetSpriteCount())return false;
        auto* texture=res->GetTexture(graphic);auto* sprite=res->GetSprite(graphic);
        return texture&&texture->m_Texture&&sprite&&sprite->m_Rect.right>sprite->m_Rect.left&&sprite->m_Rect.bottom>sprite->m_Rect.top;
    }
    void DrawAchievementAtlas(const SAchievementData& a,POINT p,LA::Box b)
    {
        if(AchievementAtlasReady(a.iIconModule,a.iIconID))
            g_DrawImpl.DrawFit(p.x+b.x+2,p.y+b.y+2,a.iIconModule,a.iIconID,b.w-4,b.h-4,
                a.bCompleted?D3DCOLOR_ARGB(255,255,255,255):D3DCOLOR_ARGB(255,125,133,145));
    }
}
std::vector<int> CAchievementDlg::RmlEntries(bool status) const
{
    std::vector<int> result;
    std::string q=m_rmlSearch?AchievementLower(m_rmlSearch->get_text()):"";
    for(int i=0;i<(int)m_Achievements.size();++i)
    {
        const auto& a=m_Achievements[i];
        if(m_iSelectedCategory!=ACH_CATEGORY_ALL&&a.iCategory!=m_iSelectedCategory)continue;
        if(status&&!LA::MatchesStatus(m_rmlFilter,a.bCompleted))continue;
        if(!q.empty()&&AchievementLower(a.strTitle).find(q)==std::string::npos&&
            AchievementLower(AchievementDescription(a)).find(q)==std::string::npos)continue;
        result.push_back(i);
    }
    return result;
}
void CAchievementDlg::RmlPositionSearch()
{
    if(m_rmlSearch){POINT p=GetPosition(),q={p.x+LA::SearchBox.x+6,p.y+LA::SearchBox.y+4};m_rmlSearch->SetPosition(q);}
}
void CAchievementDlg::RmlMove(int x,int y)
{
    POINT o=GetOffset();
    POINT parent={LA::Clamp(x,0,::getScreenWidth()-LA::Width)-o.x,LA::Clamp(y,0,::getScreenHeight()-LA::Height)-o.y};
    CTDialog::MoveWindow(parent);RmlPositionSearch();
}
void CAchievementDlg::RmlSync()
{
    std::string q=m_rmlSearch->get_text();
    if(q!=m_rmlQuery){m_rmlQuery=q;m_rmlOffset=0;m_rmlSelected=0;m_rmlPressed=LA::None;}
    auto list=RmlEntries(true);
    m_rmlOffset=LA::Clamp(m_rmlOffset,0,LA::Last((int)list.size()));
    bool found=false;for(int idx:list)if(m_Achievements[idx].iID==m_rmlSelected){found=true;break;}
    if(!found)m_rmlSelected=list.empty()?0:m_Achievements[list[0]].iID;
}
bool CAchievementDlg::RmlPrepare()
{
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    if(!g_pAVATAR||!LunaRmlDx9::IsReady()||sw<LA::Width||sh<LA::Height){RmlRestore();return false;}
    LA::View v;
    auto* context=Rml::GetContext(LA::ContextName());
    if((!m_rmlActive||!context||!context->GetDocument(0))&&!LA::Ensure(sw,sh,false,v)){RmlRestore();return false;}
    if(!m_rmlActive)
    {
        if(!m_rmlSearch){m_rmlSearch=new CTEditBox;m_rmlSearch->Create(0,0,304,20,8);m_rmlSearch->SetTextColor(0);m_rmlSearch->SetLimitText(64);}
        m_rmlOldWidth=GetWidth();m_rmlOldHeight=GetHeight();SetWidth(LA::Width);SetHeight(LA::Height);
        m_rmlActive=true;m_rmlPressed=m_rmlHover=LA::None;
        CTEditBox* focus=CTEditBox::s_pFocusEdit;
        m_rmlSearch->Show();m_rmlSearch->SetText(m_rmlQuery.c_str());m_rmlSearch->SetFocus(false);
        if(focus&&focus!=m_rmlSearch)focus->SetFocus(true);
    }
    POINT p=GetPosition();
    if(p.x<0||p.y<0||p.x+LA::Width>sw||p.y+LA::Height>sh)RmlMove(p.x,p.y);
    RmlPositionSearch();RmlSync();return true;
}
void CAchievementDlg::RmlRestore()
{
    if(!m_rmlActive)return;
    m_rmlSearch->Hide();m_rmlActive=false;m_rmlPressed=m_rmlHover=LA::None;
    SetWidth(m_rmlOldWidth);SetHeight(m_rmlOldHeight);
    POINT p=GetPosition(),o=GetOffset(),parent={p.x-o.x,p.y-o.y};
    CTDialog::MoveWindow(parent);UpdateAchievementScrollModel();
}
bool CAchievementDlg::RmlDraw()
{
    using namespace LA;
    if(!RmlPrepare())return false;
    View v;v.context=Rml::GetContext(ContextName());v.document=v.context?v.context->GetDocument(0):nullptr;
    if(!v.document){RmlRestore();return false;}
    POINT p=GetPosition();Px(v.Get("panel"),"left",p.x);Px(v.Get("panel"),"top",p.y);
    Button(v.Get("close"),CloseBox,Close,m_rmlHover,m_rmlPressed);
    int totals[Categories]={},done[Categories]={};
    for(const auto& a:m_Achievements)
    {
        ++totals[0];if(a.bCompleted)++done[0];
        if(a.iCategory>0&&a.iCategory<Categories){++totals[a.iCategory];if(a.bCompleted)++done[a.iCategory];}
    }
    Text(v.Get("total"),Number(done[0])+" / "+Number(totals[0]));Bar(v.Get("total_fill"),{22,105,144,6},done[0],totals[0]);
    for(int i=0;i<Categories;++i)
    {
        auto b=Category(i);auto* row=v.Get(Id("cat_",i));Place(row,b,1);
        row->SetClass("is-selected",i==m_iSelectedCategory);
        row->SetClass("is-hover",m_rmlHover==CategoryFirst+i);
        Text(v.Get(Id("cat_name_",i)),i==0?"All":CategoryName(i));
        Text(v.Get(Id("cat_count_",i)),Number(done[i])+" / "+Number(totals[i]));
        Bar(v.Get(Id("cat_fill_",i)),{24,b.y+41,95,4},done[i],totals[i]);
    }
    Text(v.Get("category_heading"),CategoryName(m_iSelectedCategory));
    Place(v.Get("search"),SearchBox,1);v.Get("search")->SetClass("focus",CTEditBox::s_pFocusEdit==m_rmlSearch);
    LA::Show(v.Get("search_hint"),m_rmlQuery.empty()&&CTEditBox::s_pFocusEdit!=m_rmlSearch);
    Button(v.Get("clear_search"),ClearBox,ClearSearch,m_rmlHover,m_rmlPressed,false,!m_rmlQuery.empty());
    auto unfiltered=RmlEntries(false),list=RmlEntries(true);int completed=0;
    for(int idx:unfiltered)if(m_Achievements[idx].bCompleted)++completed;
    int counts[]={int(unfiltered.size()),completed,int(unfiltered.size())-completed};
    const char* filterNames[]={"All ","Unlocked ","Locked "};
    for(int i=0;i<3;++i)
    {Button(v.Get(Id("filter_",i)),FilterBox(i),FilterFirst+i,m_rmlHover,m_rmlPressed,m_rmlFilter==i);Text(v.Get(Id("filter_",i)),std::string(filterNames[i])+Number(counts[i]));}
    Place(v.Get("list"),ListPanel,1);
    LA::Show(v.Get("empty"),list.empty());Text(v.Get("empty"),m_Achievements.empty()?"No achievements available":"No matching achievements");
    int maximum=Last(int(list.size()));
    Button(v.Get("scroll_up"),ListUp,ScrollUp,m_rmlHover,m_rmlPressed,false,m_rmlOffset>0);
    Button(v.Get("scroll_down"),ListDown,ScrollDown,m_rmlHover,m_rmlPressed,false,m_rmlOffset<maximum);
    Place(v.Get("scroll_track"),ListTrack,1);
    Place(v.Get("scroll_thumb"),Thumb(m_rmlOffset,maximum),1);LA::Show(v.Get("scroll_thumb"),maximum>0);
    v.Get("scroll_thumb")->SetClass("is-hover",maximum>0&&(m_rmlHover==ScrollDrag||m_rmlPressed==ScrollDrag));
    for(int i=0;i<Rows;++i)
    {
        const SAchievementData* a=i+m_rmlOffset<int(list.size())?&m_Achievements[list[i+m_rmlOffset]]:nullptr;
        for(auto prefix:{"row_","icon_","name_","desc_","state_","reward_hint_","row_track_","row_fill_"})LA::Show(v.Get(Id(prefix,i)),a!=nullptr);
        if(!a)continue;
        Box b=Row(i);
        auto* row=v.Get(Id("row_",i));Place(row,b,1);row->SetClass("is-selected",a->iID==m_rmlSelected);row->SetClass("is-hover",m_rmlHover==RowFirst+i);row->SetClass("locked",!a->bCompleted);
        auto* icon=v.Get(Id("icon_",i));Place(icon,RowIcon(i),1);icon->SetClass("locked",!a->bCompleted);
        Label(v,Id("name_",i),{b.x+52,b.y+3,210,20},Escape(a->strTitle.c_str()));v.Get(Id("name_",i))->SetClass("locked",!a->bCompleted);
        const bool hasTitle=*AchievementReward(*a)!=0;
        Label(v,Id("desc_",i),{b.x+52,b.y+23,hasTitle?210:258,20},Escape(AchievementDescription(*a)));
        Label(v,Id("reward_hint_",i),{b.x+268,b.y+23,47,19},hasTitle?"Title":"");
        LA::Show(v.Get(Id("reward_hint_",i)),hasTitle);
        Label(v,Id("state_",i),{b.x+268,b.y+3,47,19},a->bCompleted?"Done":"Locked");v.Get(Id("state_",i))->SetClass("green",a->bCompleted);
        const bool progress=!a->bCompleted&&a->iRequired>1;
        Box progressBox={b.x+52,b.y+44,140,4};
        Place(v.Get(Id("row_track_",i)),progressBox);LA::Show(v.Get(Id("row_track_",i)),progress);
        if(progress)Bar(v.Get(Id("row_fill_",i)),progressBox,a->iCurrent,a->iRequired);else LA::Show(v.Get(Id("row_fill_",i)),false);
    }
    const SAchievementData* selected=nullptr;
    for(int idx:list)if(m_Achievements[idx].iID==m_rmlSelected){selected=&m_Achievements[idx];break;}
    LA::Show(v.Get("detail"),selected!=nullptr);LA::Show(v.Get("detail_empty"),!selected);
    if(selected)
    {
        const auto& a=*selected;
        Place(v.Get("detail_icon"),DetailIcon,1);v.Get("detail_icon")->SetClass("locked",!a.bCompleted);
        Text(v.Get("detail_name"),Escape(a.strTitle.c_str()));v.Get("detail_name")->SetClass("locked",!a.bCompleted);
        Text(v.Get("detail_status"),a.bCompleted?"Unlocked":"Locked");v.Get("detail_status")->SetClass("green",a.bCompleted);
        Text(v.Get("detail_category"),a.iCategory>0?CategoryName(a.iCategory):"Other");
        Text(v.Get("detail_desc"),Escape(AchievementDescription(a)));
        if(m_rmlDetailId!=a.iID){m_rmlDetailId=a.iID;v.Get("detail_desc")->SetScrollTop(0);}
        const bool progress=!a.bCompleted&&a.iRequired>1;
        for(auto id:{"progress_label","progress_text","progress_track","progress_fill"})LA::Show(v.Get(id),progress);
        if(progress)
        {
            Text(v.Get("progress_text"),Number(a.iCurrent)+" / "+Number(a.iRequired));
            Bar(v.Get("progress_fill"),{559,354,208,8},a.iCurrent,a.iRequired);
        }
        const char* title=AchievementReward(a);
        const bool reward=a.bCompleted&&*title;
        for(auto id:{"reward_label","reward_card","reward_player","reward_title"})LA::Show(v.Get(id),reward);
        if(reward)
        {
            Text(v.Get("reward_player"),Escape(g_pAVATAR->Get_NAME()));
            Text(v.Get("reward_title"),"&lt;"+Escape(title)+"&gt;");
            v.Get("reward_title")->SetProperty("color",AchievementTitleColor(a));
        }
    }
    if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,::getScreenWidth(),::getScreenHeight())){RmlRestore();return false;}
    m_rmlSearch->Draw();
    for(int i=0;i<Rows&&i+m_rmlOffset<int(list.size());++i)DrawAchievementAtlas(m_Achievements[list[i+m_rmlOffset]],p,RowIcon(i));
    if(selected)DrawAchievementAtlas(*selected,p,DetailIcon);
    return true;
}
int CAchievementDlg::RmlHit(POINT mouse)
{
    POINT p=GetPosition();int h=LA::Action(mouse.x-p.x,mouse.y-p.y);
    if(h>=LA::RowFirst&&h<LA::RowFirst+LA::Rows&&m_rmlOffset+h-LA::RowFirst>=int(RmlEntries(true).size()))return LA::None;
    return h;
}
unsigned CAchievementDlg::RmlProcess(UINT msg,WPARAM wp,LPARAM lp)
{
    using namespace LA;
    if(CTEditBox::s_pFocusEdit==m_rmlSearch)
    {
        if(msg==WM_KEYDOWN&&(GetAsyncKeyState(VK_CONTROL)&0x8000)&&(wp=='C'||wp=='V'))return 0;
        if(msg==WM_KEYDOWN&&(wp==VK_ESCAPE||wp==VK_RETURN)){m_rmlSearch->SetFocus(false);return msg;}
        if(msg==WM_CHAR||msg==WM_KEYDOWN||msg==WM_KEYUP||msg==WM_SYSKEYDOWN){m_rmlSearch->Process(msg,wp,lp);return msg;}
    }
    switch(msg)
    {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
    default:return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))};
    if(msg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse)))return 0;
    const bool inside=IsInside(mouse.x,mouse.y),captured=m_rmlPressed==Drag||m_rmlPressed==ScrollDrag;
    if(!inside&&!captured){if(msg==WM_LBUTTONUP)m_rmlPressed=None;if(msg==WM_LBUTTONDOWN)m_rmlSearch->SetFocus(false);return 0;}
    POINT p=GetPosition();int x=mouse.x-p.x,y=mouse.y-p.y;
    int hit=inside?RmlHit(mouse):None;m_rmlHover=hit;
    auto list=RmlEntries(true);int maximum=Last(int(list.size()));
    if(msg==WM_MOUSEWHEEL&&inside)
    {
        int delta=static_cast<short>(HIWORD(wp));int steps=delta/WHEEL_DELTA;
        if(!steps&&delta)steps=delta>0?1:-1;
        if(Inside(ListPanel,x,y))m_rmlOffset=Clamp(m_rmlOffset-steps,0,maximum);
        else if(Inside(DetailDesc,x,y))
        {
            auto* ctx=Rml::GetContext(ContextName());auto* doc=ctx?ctx->GetDocument(0):nullptr;
            if(auto* e=doc?doc->GetElementById("detail_desc"):nullptr)e->SetScrollTop(e->GetScrollTop()-steps*38.f);
        }
    }
    else if((msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK)&&inside)
    {
        if(hit==Search){m_rmlSearch->SetFocus(true);m_rmlSearch->Process(msg,wp,lp);m_rmlPressed=None;return msg;}
        m_rmlSearch->SetFocus(false);m_rmlPressed=hit;m_rmlPressedId=0;
        if(hit==Drag)m_rmlDrag={x,y};
        else if(hit==ScrollDrag){Box b=Thumb(m_rmlOffset,maximum);m_rmlGrab=Inside(b,x,y)?y-b.y:b.h/2;m_rmlOffset=DragValue(y,m_rmlGrab,maximum);}
        else if(hit>=RowFirst&&hit<RowFirst+Rows)m_rmlPressedId=m_Achievements[list[m_rmlOffset+hit-RowFirst]].iID;
    }
    else if(msg==WM_MOUSEMOVE&&captured)
    {if(m_rmlPressed==Drag)RmlMove(mouse.x-m_rmlDrag.x,mouse.y-m_rmlDrag.y);else m_rmlOffset=DragValue(y,m_rmlGrab,maximum);}
    else if(msg==WM_LBUTTONUP)
    {
        int pressed=m_rmlPressed;m_rmlPressed=None;
        if(hit==pressed)
        {
            if(hit==Close)g_itMGR.CloseDialog(DLG_TYPE_ACHIEVEMENT);
            else if(hit>=CategoryFirst&&hit<CategoryFirst+Categories){m_iSelectedCategory=hit-CategoryFirst;m_rmlOffset=0;m_rmlSelected=0;}
            else if(hit>=FilterFirst&&hit<FilterFirst+3){m_rmlFilter=hit-FilterFirst;m_rmlOffset=0;m_rmlSelected=0;}
            else if(hit>=RowFirst&&hit<RowFirst+Rows)
            {int index=m_rmlOffset+hit-RowFirst;if(index<int(list.size())&&m_Achievements[list[index]].iID==m_rmlPressedId)m_rmlSelected=m_rmlPressedId;}
            else if(hit==ClearSearch){m_rmlSearch->SetText("");m_rmlSearch->SetFocus(true);m_rmlOffset=0;m_rmlSelected=0;}
            else if(hit==ScrollUp||hit==ScrollDown)m_rmlOffset=Clamp(m_rmlOffset+(hit==ScrollUp?-1:1),0,maximum);
        }
    }
    return msg;
}
void CAchievementDlg::Update(POINT mouse)
{
    using namespace LA;
    if(!IsVision())return;
    if(!RmlPrepare()){CTDialog::Update(mouse);return;}
    bool active=g_pCApp&&g_pCApp->IsActive();
    if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000))m_rmlPressed=None;
    if(active&&m_rmlPressed==Drag)RmlMove(mouse.x-m_rmlDrag.x,mouse.y-m_rmlDrag.y);
    if(active&&m_rmlPressed==ScrollDrag)m_rmlOffset=DragValue(mouse.y-GetPosition().y,m_rmlGrab,Last(int(RmlEntries(true).size())));
    const CTDialog* top=CTDialog::GetProcessMouseOverDialog();m_rmlHover=None;
    if(active&&IsInside(mouse.x,mouse.y)&&(!top||top==this)){CTDialog::SetProcessMouseOverDialog(this);CWinCtrl::SetProcessMouseOver(true);m_rmlHover=RmlHit(mouse);}
    if(CTCommand* command=GetTCommand()){if(command->Exec(this))delete command;else if(command->IsWaitExecSucceed())Push_Front_Cmd(command);else Push_Back_Cmd(command);}
}
