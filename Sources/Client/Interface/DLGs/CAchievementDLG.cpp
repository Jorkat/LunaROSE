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
		bShowPopup;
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

	if (strCategory == "Transport")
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


		/*
			Boolean achievements use required = 1.

			Progress achievements such as:
				<kill quantity="10">

			can use their actual required amount.
		*/
		if (iCurrent >
			Achievement.iRequired)
		{
			iCurrent =
				Achievement.iRequired;
		}


		if (iCurrent >=
			Achievement.iRequired)
		{
			bCompleted =
				true;
		}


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
			g_TblPLAYER_TITLES.m_nDataCnt)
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
		char szAchievementMessage[512];


		sprintf(
			szAchievementMessage,
			"Achievement unlocked: %s",
			Achievement.strTitle.c_str()
		);


		g_itMGR.AppendChatMsg(
			szAchievementMessage,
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