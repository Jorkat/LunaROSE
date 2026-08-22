#include "stdafx.h"
#include "AchievementManager.h"

#include "GS_USER.h"
#include "GS_ThreadSQL.h"
#include "GS_ThreadZONE.h"
#include "IO_Quest.h"

#import "msxml.tlb" named_guids

#include <comdef.h>
#include <string>
#include <stdio.h>
#include <errno.h>
#include <new>


CAchievementManager g_AchievementManager;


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

		BSTR bstrNodeName = NULL;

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
	BYTE ParseAchievementOperator(
		const std::string& strOperator
	)
	{
		/*
			Quest operator values:

			0  ==
			1  >
			2  >=
			3  <
			4  <=
			10 !=
		*/

		if (strOperator == "==")
			return 0;

		if (strOperator == ">")
			return 1;

		if (strOperator == ">=")
			return 2;

		if (strOperator == "<")
			return 3;

		if (strOperator == "<=")
			return 4;

		if (strOperator == "!=")
			return 10;

		return 0xff;
	}


	//---------------------------------------------------------------------------------------------
	void DeleteConditionTree(
		SAchievementCondition* pCondition
	)
	{
		if (pCondition == NULL)
			return;

		for (
			size_t i = 0;
			i < pCondition->Children.size();
			++i
			)
		{
			DeleteConditionTree(
				pCondition->Children[i]
			);
		}

		pCondition->Children.clear();

		delete pCondition;
	}


	//---------------------------------------------------------------------------------------------
	SAchievementCondition* ParseConditionNode(
		MSXML::IXMLDOMNode* pNode,
		bool& bValid
	)
	{
		bValid = false;

		if (pNode == NULL)
			return NULL;


		const std::string strNodeName =
			GetXMLNodeName(
				pNode
			);


		if (strNodeName.empty())
			return NULL;


		SAchievementCondition* pCondition =
			new(std::nothrow)
			SAchievementCondition;

		if (pCondition == NULL)
		{
			g_LOG.CS_ODS(
				0xffff,
				"[ACHIEVEMENT] Failed to allocate condition.\n"
			);

			return NULL;
		}


		//-----------------------------------------------------------------------------------------
		// STAT
		//-----------------------------------------------------------------------------------------
		if (strNodeName == "stat")
		{
			MSXML::IXMLDOMNamedNodeMap*
				pAttributes = NULL;

			HRESULT hr =
				pNode->get_attributes(
					&pAttributes
				);

			if (FAILED(hr) ||
				pAttributes == NULL)
			{
				delete pCondition;
				return NULL;
			}


			const std::string strStatID =
				GetXMLAttributeString(
					pAttributes,
					"id"
				);

			const std::string strOperator =
				GetXMLAttributeString(
					pAttributes,
					"op"
				);

			const std::string strValue =
				GetXMLAttributeString(
					pAttributes,
					"value"
				);


			pAttributes->Release();
			pAttributes = NULL;


			if (strStatID.empty() ||
				strOperator.empty() ||
				strValue.empty())
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Invalid <stat> condition. "
					"id='%s' op='%s' value='%s'\n",
					strStatID.c_str(),
					strOperator.c_str(),
					strValue.c_str()
				);

				delete pCondition;
				return NULL;
			}


			const BYTE btOperator =
				ParseAchievementOperator(
					strOperator
				);


			if (btOperator == 0xff)
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Invalid operator '%s' in <stat>.\n",
					strOperator.c_str()
				);

				delete pCondition;
				return NULL;
			}


			pCondition->iType =
				ACHIEVEMENT_CONDITION_STAT;

			pCondition->iStatID =
				atoi(
					strStatID.c_str()
				);

			pCondition->btOperator =
				btOperator;

			pCondition->iValue =
				atoi(
					strValue.c_str()
				);


			bValid = true;

			return pCondition;
		}

		//-----------------------------------------------------------------------------------------
		// CLANGRADE
		//-----------------------------------------------------------------------------------------
		else if (strNodeName == "clangrade")
		{
			MSXML::IXMLDOMNamedNodeMap*
				pAttributes = NULL;


			HRESULT hr =
				pNode->get_attributes(
					&pAttributes
				);


			if (FAILED(hr) ||
				pAttributes == NULL)
			{
				delete pCondition;
				return NULL;
			}


			const std::string strGrade =
				GetXMLAttributeString(
					pAttributes,
					"grade"
				);


			const std::string strOperator =
				GetXMLAttributeString(
					pAttributes,
					"op"
				);


			pAttributes->Release();
			pAttributes = NULL;


			if (strGrade.empty() ||
				strOperator.empty())
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Invalid <clangrade> condition. "
					"grade='%s' op='%s'\n",
					strGrade.c_str(),
					strOperator.c_str()
				);

				delete pCondition;
				return NULL;
			}


			const BYTE btOperator =
				ParseAchievementOperator(
					strOperator
				);


			if (btOperator == 0xff)
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Invalid operator '%s' in <clangrade>.\n",
					strOperator.c_str()
				);

				delete pCondition;
				return NULL;
			}


			pCondition->iType =
				ACHIEVEMENT_CONDITION_CLAN_GRADE;


			pCondition->iClanGrade =
				atoi(
					strGrade.c_str()
				);


			pCondition->btOperator =
				btOperator;


			bValid = true;

			return pCondition;
		}

		//-----------------------------------------------------------------------------------------
		// ZONE
		//-----------------------------------------------------------------------------------------
		else if (strNodeName == "zone")
		{
			MSXML::IXMLDOMNamedNodeMap*
				pAttributes = NULL;


			HRESULT hr =
				pNode->get_attributes(
					&pAttributes
				);


			if (FAILED(hr) ||
				pAttributes == NULL)
			{
				delete pCondition;
				return NULL;
			}


			const std::string strZoneID =
				GetXMLAttributeString(
					pAttributes,
					"id"
				);


			pAttributes->Release();
			pAttributes = NULL;


			if (strZoneID.empty())
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Invalid <zone> condition. id='%s'\n",
					strZoneID.c_str()
				);

				delete pCondition;
				return NULL;
			}


			pCondition->iType =
				ACHIEVEMENT_CONDITION_ZONE;


			pCondition->iZoneID =
				atoi(
					strZoneID.c_str()
				);


			if (pCondition->iZoneID <= 0)
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Invalid zone ID=%d.\n",
					pCondition->iZoneID
				);

				delete pCondition;
				return NULL;
			}


			bValid = true;

			return pCondition;
		}


		//-----------------------------------------------------------------------------------------
		// KILL
		//-----------------------------------------------------------------------------------------
		else if (strNodeName == "kill")
		{
			MSXML::IXMLDOMNamedNodeMap*
				pAttributes = NULL;


			HRESULT hr =
				pNode->get_attributes(
					&pAttributes
				);


			if (FAILED(hr) ||
				pAttributes == NULL)
			{
				delete pCondition;
				return NULL;
			}


			const std::string strKillID =
				GetXMLAttributeString(
					pAttributes,
					"id"
				);


			const std::string strOperator =
				GetXMLAttributeString(
					pAttributes,
					"op"
				);


			const std::string strQuantity =
				GetXMLAttributeString(
					pAttributes,
					"quantity"
				);


			pAttributes->Release();
			pAttributes = NULL;


			if (strKillID.empty() ||
				strOperator.empty() ||
				strQuantity.empty())
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Invalid <kill> condition. "
					"id='%s' op='%s' quantity='%s'\n",
					strKillID.c_str(),
					strOperator.c_str(),
					strQuantity.c_str()
				);

				delete pCondition;
				return NULL;
			}


			const BYTE btOperator =
				ParseAchievementOperator(
					strOperator
				);


			if (btOperator == 0xff)
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Invalid operator '%s' in <kill>.\n",
					strOperator.c_str()
				);

				delete pCondition;
				return NULL;
			}


			pCondition->iType =
				ACHIEVEMENT_CONDITION_KILL;


			pCondition->iKillID =
				atoi(
					strKillID.c_str()
				);


			pCondition->iKillQuantity =
				atoi(
					strQuantity.c_str()
				);


			pCondition->btOperator =
				btOperator;


			if (pCondition->iKillID <= 0 ||
				pCondition->iKillQuantity <= 0)
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Invalid <kill> values. "
					"id=%d quantity=%d\n",
					pCondition->iKillID,
					pCondition->iKillQuantity
				);

				delete pCondition;
				return NULL;
			}


			bValid = true;

			return pCondition;
		}


		//-----------------------------------------------------------------------------------------
		// ITEM
		//-----------------------------------------------------------------------------------------
		else if (strNodeName == "item")
		{
			MSXML::IXMLDOMNamedNodeMap*
				pAttributes = NULL;


			HRESULT hr =
				pNode->get_attributes(
					&pAttributes
				);


			if (FAILED(hr) ||
				pAttributes == NULL)
			{
				delete pCondition;
				return NULL;
			}


			const std::string strItemType =
				GetXMLAttributeString(
					pAttributes,
					"type"
				);


			const std::string strItemID =
				GetXMLAttributeString(
					pAttributes,
					"id"
				);


			const std::string strOperator =
				GetXMLAttributeString(
					pAttributes,
					"op"
				);


			const std::string strQuantity =
				GetXMLAttributeString(
					pAttributes,
					"quantity"
				);


			pAttributes->Release();
			pAttributes = NULL;


			if (strItemType.empty() ||
				strItemID.empty() ||
				strOperator.empty() ||
				strQuantity.empty())
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Invalid <item> condition. "
					"type='%s' id='%s' op='%s' quantity='%s'\n",
					strItemType.c_str(),
					strItemID.c_str(),
					strOperator.c_str(),
					strQuantity.c_str()
				);

				delete pCondition;
				return NULL;
			}


			const BYTE btOperator =
				ParseAchievementOperator(
					strOperator
				);


			if (btOperator == 0xff)
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Invalid operator '%s' in <item>.\n",
					strOperator.c_str()
				);

				delete pCondition;
				return NULL;
			}


			pCondition->iType =
				ACHIEVEMENT_CONDITION_ITEM;


			pCondition->iItemType =
				atoi(
					strItemType.c_str()
				);


			pCondition->iItemID =
				atoi(
					strItemID.c_str()
				);


			pCondition->iItemQuantity =
				atoi(
					strQuantity.c_str()
				);


			pCondition->btOperator =
				btOperator;


			if (pCondition->iItemType <= 0 ||
				pCondition->iItemID <= 0 ||
				pCondition->iItemQuantity < 0)
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Invalid <item> values. "
					"type=%d id=%d quantity=%d\n",
					pCondition->iItemType,
					pCondition->iItemID,
					pCondition->iItemQuantity
				);

				delete pCondition;
				return NULL;
			}


			bValid = true;

			return pCondition;
		}


		//-----------------------------------------------------------------------------------------
		// AND
		//-----------------------------------------------------------------------------------------
		if (strNodeName == "AND")
		{
			pCondition->iType =
				ACHIEVEMENT_CONDITION_AND;
		}


		//-----------------------------------------------------------------------------------------
		// OR
		//-----------------------------------------------------------------------------------------
		else if (strNodeName == "OR")
		{
			pCondition->iType =
				ACHIEVEMENT_CONDITION_OR;
		}


		//-----------------------------------------------------------------------------------------
		// NOT
		//-----------------------------------------------------------------------------------------
		else if (strNodeName == "NOT")
		{
			pCondition->iType =
				ACHIEVEMENT_CONDITION_NOT;
		}


		//-----------------------------------------------------------------------------------------
		// MULTIPLE
		//-----------------------------------------------------------------------------------------
		else if (
			strNodeName == "MULTIPLE" ||
			strNodeName == "Multiple"
			)
		{
			pCondition->iType =
				ACHIEVEMENT_CONDITION_MULTIPLE;


			MSXML::IXMLDOMNamedNodeMap*
				pAttributes = NULL;

			HRESULT hr =
				pNode->get_attributes(
					&pAttributes
				);

			if (FAILED(hr) ||
				pAttributes == NULL)
			{
				delete pCondition;
				return NULL;
			}


			const std::string strCount =
				GetXMLAttributeString(
					pAttributes,
					"count"
				);


			pAttributes->Release();
			pAttributes = NULL;


			if (strCount.empty())
			{
				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] MULTIPLE condition has no count.\n"
				);

				delete pCondition;
				return NULL;
			}


			pCondition->iCount =
				atoi(
					strCount.c_str()
				);
		}


		//-----------------------------------------------------------------------------------------
		// Unknown
		//-----------------------------------------------------------------------------------------
		else
		{
			g_LOG.CS_ODS(
				0xffff,
				"[ACHIEVEMENT] Unsupported condition node: <%s>\n",
				strNodeName.c_str()
			);

			delete pCondition;
			return NULL;
		}


		//-----------------------------------------------------------------------------------------
		// Read child conditions
		//-----------------------------------------------------------------------------------------
		MSXML::IXMLDOMNodeList*
			pChildList = NULL;

		HRESULT hr =
			pNode->get_childNodes(
				&pChildList
			);

		if (FAILED(hr) ||
			pChildList == NULL)
		{
			delete pCondition;
			return NULL;
		}


		long iNodeCount = 0;

		pChildList->get_length(
			&iNodeCount
		);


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


			/*
				Ignore text nodes, comments,
				whitespace etc.
			*/
			if (NodeType !=
				MSXML::NODE_ELEMENT)
			{
				continue;
			}


			bool bChildValid =
				false;

			SAchievementCondition*
				pChildCondition =
				ParseConditionNode(
					pChild,
					bChildValid
				);


			if (!bChildValid ||
				pChildCondition == NULL)
			{
				pChildList->Release();

				DeleteConditionTree(
					pCondition
				);

				return NULL;
			}


			pCondition->Children.push_back(
				pChildCondition
			);
		}


		pChildList->Release();
		pChildList = NULL;


		/*
			AND / OR / NOT / MULTIPLE
			must actually contain conditions.
		*/
		if (pCondition->Children.empty())
		{
			g_LOG.CS_ODS(
				0xffff,
				"[ACHIEVEMENT] Condition <%s> has no child conditions.\n",
				strNodeName.c_str()
			);

			DeleteConditionTree(
				pCondition
			);

			return NULL;
		}


		if (pCondition->iType ==
			ACHIEVEMENT_CONDITION_NOT &&
			pCondition->Children.size() != 1)
		{
			g_LOG.CS_ODS(
				0xffff,
				"[ACHIEVEMENT] NOT must contain exactly one condition.\n"
			);

			DeleteConditionTree(
				pCondition
			);

			return NULL;
		}


		bValid = true;

		return pCondition;
	}


	//---------------------------------------------------------------------------------------------
	bool ParseAchievementConditions(
		MSXML::IXMLDOMNode* pAchievementNode,
		SAchievementCondition*& pRootCondition
	)
	{
		pRootCondition = NULL;

		if (pAchievementNode == NULL)
			return false;


		/*
			Arua behavior:
			The achievement root itself is always AND.
		*/
		SAchievementCondition* pRoot =
			new(std::nothrow)
			SAchievementCondition;

		if (pRoot == NULL)
			return false;


		pRoot->iType =
			ACHIEVEMENT_CONDITION_AND;


		MSXML::IXMLDOMNodeList*
			pChildList = NULL;

		HRESULT hr =
			pAchievementNode->get_childNodes(
				&pChildList
			);

		if (FAILED(hr) ||
			pChildList == NULL)
		{
			delete pRoot;
			return false;
		}


		long iNodeCount = 0;

		pChildList->get_length(
			&iNodeCount
		);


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


			bool bValid =
				false;

			SAchievementCondition*
				pCondition =
				ParseConditionNode(
					pChild,
					bValid
				);


			if (!bValid ||
				pCondition == NULL)
			{
				pChildList->Release();

				DeleteConditionTree(
					pRoot
				);

				return false;
			}


			pRoot->Children.push_back(
				pCondition
			);
		}


		pChildList->Release();
		pChildList = NULL;


		if (pRoot->Children.empty())
		{
			DeleteConditionTree(
				pRoot
			);

			return false;
		}


		pRootCondition =
			pRoot;

		return true;
	}
}


//-------------------------------------------------------------------------------------------------
// CAchievementManager
//-------------------------------------------------------------------------------------------------
CAchievementManager::CAchievementManager()
{
}


//-------------------------------------------------------------------------------------------------
CAchievementManager::~CAchievementManager()
{
	FreeAchievements();
}


//-------------------------------------------------------------------------------------------------
void CAchievementManager::FreeCondition(
	SAchievementCondition* pCondition
)
{
	DeleteConditionTree(
		pCondition
	);
}


//-------------------------------------------------------------------------------------------------
void CAchievementManager::FreeAchievements()
{
	for (
		size_t i = 0;
		i < m_Achievements.size();
		++i
		)
	{
		FreeCondition(
			m_Achievements[i].pRootCondition
		);

		m_Achievements[i].pRootCondition =
			NULL;
	}

	m_Achievements.clear();
}


//-------------------------------------------------------------------------------------------------
bool CAchievementManager::LoadFromXML(
	const char* pszFileName
)
{
	if (pszFileName == NULL ||
		pszFileName[0] == '\0')
	{
		g_LOG.CS_ODS(
			0xffff,
			"[ACHIEVEMENT] Invalid XML filename.\n"
		);

		return false;
	}


	const HRESULT hrCOM =
		CoInitializeEx(
			NULL,
			COINIT_MULTITHREADED
		);


	const bool bMustUninitializeCOM =
		(
			hrCOM == S_OK ||
			hrCOM == S_FALSE
			);


	if (FAILED(hrCOM) &&
		hrCOM != RPC_E_CHANGED_MODE)
	{
		g_LOG.CS_ODS(
			0xffff,
			"[ACHIEVEMENT] CoInitializeEx failed. HRESULT=0x%08X\n",
			(unsigned int)hrCOM
		);

		return false;
	}


	MSXML::IXMLDOMDocument*
		pDocument = NULL;

	MSXML::IXMLDOMElement*
		pRoot = NULL;

	char* pXMLData =
		NULL;

	bool bResult =
		false;


	std::vector<SAchievementDefinition>
		LoadedAchievements;


	do
	{
		//-----------------------------------------------------------------------------------------
		// Read XML file
		//-----------------------------------------------------------------------------------------
		FILE* pFile =
			fopen(
				pszFileName,
				"rb"
			);


		if (pFile == NULL)
		{
			g_LOG.CS_ODS(
				0xffff,
				"[ACHIEVEMENT] fopen failed: %s errno=%d\n",
				pszFileName,
				errno
			);

			break;
		}


		if (fseek(
			pFile,
			0,
			SEEK_END
		) != 0)
		{
			fclose(pFile);
			break;
		}


		const long lFileSize =
			ftell(pFile);


		if (lFileSize <= 0)
		{
			fclose(pFile);
			break;
		}


		if (fseek(
			pFile,
			0,
			SEEK_SET
		) != 0)
		{
			fclose(pFile);
			break;
		}


		pXMLData =
			new(std::nothrow)
			char[lFileSize + 1];


		if (pXMLData == NULL)
		{
			fclose(pFile);

			g_LOG.CS_ODS(
				0xffff,
				"[ACHIEVEMENT] Could not allocate XML buffer.\n"
			);

			break;
		}


		const size_t iBytesRead =
			fread(
				pXMLData,
				1,
				(size_t)lFileSize,
				pFile
			);


		fclose(pFile);
		pFile = NULL;


		if (iBytesRead !=
			(size_t)lFileSize)
		{
			g_LOG.CS_ODS(
				0xffff,
				"[ACHIEVEMENT] Incomplete XML read.\n"
			);

			break;
		}


		pXMLData[iBytesRead] =
			'\0';


		//-----------------------------------------------------------------------------------------
		// Create MSXML document
		//-----------------------------------------------------------------------------------------
		HRESULT hr =
			CoCreateInstance(
				MSXML::CLSID_DOMDocument,
				NULL,
				CLSCTX_INPROC_SERVER,
				MSXML::IID_IXMLDOMDocument,
				(LPVOID*)&pDocument
			);


		if (FAILED(hr) ||
			pDocument == NULL)
		{
			g_LOG.CS_ODS(
				0xffff,
				"[ACHIEVEMENT] Could not create XML DOM. HRESULT=0x%08X\n",
				(unsigned int)hr
			);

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


		const VARIANT_BOOL bLoaded =
			pDocument->loadXML(
				_bstr_t(pXMLData)
			);


		if (bLoaded ==
			VARIANT_FALSE)
		{
			MSXML::IXMLDOMParseErrorPtr
				pParseError =
				pDocument->GetparseError();


			if (pParseError != NULL)
			{
				const _bstr_t bstrReason =
					pParseError->Getreason();


				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] XML parse error at line %d, "
					"position %d: %s\n",
					(int)pParseError->Getline(),
					(int)pParseError->Getlinepos(),
					(const char*)bstrReason
				);
			}


			break;
		}


		hr =
			pDocument->get_documentElement(
				&pRoot
			);


		if (FAILED(hr) ||
			pRoot == NULL)
		{
			g_LOG.CS_ODS(
				0xffff,
				"[ACHIEVEMENT] XML has no root element.\n"
			);

			break;
		}


		const std::string strRootName =
			GetXMLNodeName(
				pRoot
			);


		if (strRootName != "achievements" &&
			strRootName != "Achievements")
		{
			g_LOG.CS_ODS(
				0xffff,
				"[ACHIEVEMENT] Invalid root node <%s>.\n",
				strRootName.c_str()
			);

			break;
		}


		//-----------------------------------------------------------------------------------------
		// Categories
		//-----------------------------------------------------------------------------------------
		MSXML::IXMLDOMNodeList*
			pCategoryList = NULL;


		hr =
			pRoot->get_childNodes(
				&pCategoryList
			);


		if (FAILED(hr) ||
			pCategoryList == NULL)
		{
			break;
		}


		long iCategoryCount = 0;

		pCategoryList->get_length(
			&iCategoryCount
		);


		for (
			long iCategory = 0;
			iCategory < iCategoryCount;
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


			MSXML::DOMNodeType CategoryNodeType;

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


			const std::string strCategoryNodeName =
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
			pCategoryAttributes = NULL;


			//-------------------------------------------------------------------------------------
			// Achievements inside category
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


			long iAchievementCount = 0;

			pAchievementList->get_length(
				&iAchievementCount
			);


			for (
				long iAchievement = 0;
				iAchievement < iAchievementCount;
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


				MSXML::DOMNodeType AchievementNodeType;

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


				const std::string strNodeName =
					GetXMLNodeName(
						pAchievementNode
					);


				if (strNodeName !=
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


				SAchievementDefinition Data;


				Data.iID =
					GetXMLAttributeInt(
						pAttributes,
						"id"
					);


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


				if (Data.iIconModule <= 0)
				{
					Data.iIconModule =
						1;
				}


				Data.strCategory =
					strCategory;


				Data.strName =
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
				pAttributes = NULL;


				if (Data.iID <= 0 ||
					Data.strName.empty())
				{
					g_LOG.CS_ODS(
						0xffff,
						"[ACHIEVEMENT] Invalid achievement definition. "
						"ID=%d Name='%s'\n",
						Data.iID,
						Data.strName.c_str()
					);

					continue;
				}


				if (!ParseAchievementConditions(
					pAchievementNode,
					Data.pRootCondition
				))
				{
					g_LOG.CS_ODS(
						0xffff,
						"[ACHIEVEMENT] Achievement %d '%s' has invalid conditions.\n",
						Data.iID,
						Data.strName.c_str()
					);

					continue;
				}


				LoadedAchievements.push_back(
					Data
				);


				g_LOG.CS_ODS(
					0xffff,
					"[ACHIEVEMENT] Loaded achievement: "
					"ID=%d Category='%s' Name='%s'\n",
					Data.iID,
					Data.strCategory.c_str(),
					Data.strName.c_str()
				);
			}


			pAchievementList->Release();
			pAchievementList = NULL;
		}


		pCategoryList->Release();
		pCategoryList = NULL;


		if (LoadedAchievements.empty())
		{
			g_LOG.CS_ODS(
				0xffff,
				"[ACHIEVEMENT] XML parsed but no valid achievements were found.\n"
			);

			break;
		}


		/*
			Only destroy the old achievements after
			the new XML has successfully loaded.
		*/
		FreeAchievements();

		m_Achievements.swap(
			LoadedAchievements
		);


		g_LOG.CS_ODS(
			0xffff,
			"[ACHIEVEMENT] Successfully loaded %d achievement(s).\n",
			(int)m_Achievements.size()
		);


		bResult =
			true;

	} while (false);


	//---------------------------------------------------------------------------------------------
	// Free unsuccessful temporary definitions
	//---------------------------------------------------------------------------------------------
	for (
		size_t i = 0;
		i < LoadedAchievements.size();
		++i
		)
	{
		DeleteConditionTree(
			LoadedAchievements[i].pRootCondition
		);

		LoadedAchievements[i].pRootCondition =
			NULL;
	}


	LoadedAchievements.clear();


	if (pXMLData != NULL)
	{
		delete[] pXMLData;
		pXMLData = NULL;
	}


	if (pRoot != NULL)
	{
		pRoot->Release();
		pRoot = NULL;
	}


	if (pDocument != NULL)
	{
		pDocument->Release();
		pDocument = NULL;
	}


	if (bMustUninitializeCOM)
	{
		CoUninitialize();
	}


	return bResult;
}


//-------------------------------------------------------------------------------------------------
bool CAchievementManager::EvaluateCondition(
	classUSER* pUSER,
	const SAchievementCondition* pCondition
) const
{
	if (pUSER == NULL ||
		pCondition == NULL)
	{
		return false;
	}


	switch (pCondition->iType)
	{
		//-----------------------------------------------------------------------------------------
	case ACHIEVEMENT_CONDITION_AND:
	{
		if (pCondition->Children.empty())
			return false;


		for (
			size_t i = 0;
			i < pCondition->Children.size();
			++i
			)
		{
			if (!EvaluateCondition(
				pUSER,
				pCondition->Children[i]
			))
			{
				return false;
			}
		}


		return true;
	}


	//-----------------------------------------------------------------------------------------
	case ACHIEVEMENT_CONDITION_OR:
	{
		if (pCondition->Children.empty())
			return false;


		for (
			size_t i = 0;
			i < pCondition->Children.size();
			++i
			)
		{
			if (EvaluateCondition(
				pUSER,
				pCondition->Children[i]
			))
			{
				return true;
			}
		}


		return false;
	}


	//-----------------------------------------------------------------------------------------
	case ACHIEVEMENT_CONDITION_NOT:
	{
		if (pCondition->Children.size() != 1)
			return false;


		return !EvaluateCondition(
			pUSER,
			pCondition->Children[0]
		);
	}


	//-----------------------------------------------------------------------------------------
	case ACHIEVEMENT_CONDITION_MULTIPLE:
	{
		if (pCondition->Children.empty())
			return false;


		int iCompletedCount =
			0;


		for (
			size_t i = 0;
			i < pCondition->Children.size();
			++i
			)
		{
			if (EvaluateCondition(
				pUSER,
				pCondition->Children[i]
			))
			{
				++iCompletedCount;
			}
		}


		/*
			Arua Notes:

			count >= 0:
				minimum number of conditions

			count < 0:
				exact number of conditions

			Example:
				count="5"
					=> at least 5

				count="-5"
					=> exactly 5
		*/
		if (pCondition->iCount < 0)
		{
			return iCompletedCount ==
				(-pCondition->iCount);
		}


		return iCompletedCount >=
			pCondition->iCount;
	}


	//-----------------------------------------------------------------------------------------
	case ACHIEVEMENT_CONDITION_STAT:
	{
		return g_QuestList.
			CheckAchievementStat(
				pUSER,
				pCondition->iStatID,
				pCondition->btOperator,
				pCondition->iValue
			);
	}

	case ACHIEVEMENT_CONDITION_CLAN_GRADE:
	{
		// Geen clan = grade 0.
		const int iCurrentGrade =
			pUSER->GetClanID() != 0
			? (int)pUSER->GetClanLEVEL()
			: 0;


		switch (pCondition->btOperator)
		{
		case 0:		// ==
			return iCurrentGrade ==
				pCondition->iClanGrade;

		case 1:		// >
			return iCurrentGrade >
				pCondition->iClanGrade;

		case 2:		// >=
			return iCurrentGrade >=
				pCondition->iClanGrade;

		case 3:		// <
			return iCurrentGrade <
				pCondition->iClanGrade;

		case 4:		// <=
			return iCurrentGrade <=
				pCondition->iClanGrade;

		case 10:	// !=
			return iCurrentGrade !=
				pCondition->iClanGrade;

		default:
			break;
		}


		return false;
	}

	case ACHIEVEMENT_CONDITION_ZONE:
	{
		if (pUSER->GetZONE() == NULL)
			return false;


		const int iCurrentZone =
			(int)pUSER->GetZONE()->Get_ZoneNO();


		return iCurrentZone ==
			pCondition->iZoneID;
	}


	case ACHIEVEMENT_CONDITION_ITEM:
	{
		const int iCurrentQuantity =
			pUSER->GetAchievementItemCount(
				pCondition->iItemType,
				pCondition->iItemID
			);


		switch (pCondition->btOperator)
		{
		case 0:
			return iCurrentQuantity ==
				pCondition->iItemQuantity;

		case 1:
			return iCurrentQuantity >
				pCondition->iItemQuantity;

		case 2:
			return iCurrentQuantity >=
				pCondition->iItemQuantity;

		case 3:
			return iCurrentQuantity <
				pCondition->iItemQuantity;

		case 4:
			return iCurrentQuantity <=
				pCondition->iItemQuantity;

		case 10:
			return iCurrentQuantity !=
				pCondition->iItemQuantity;

		default:
			break;
		}


		return false;
	}


	case ACHIEVEMENT_CONDITION_KILL:
	{
		/*
			Kill conditions are event-driven.
			They are updated by OnMonsterKilled().
		*/
		return false;
	}


	default:
		break;
	}


	return false;
}


//-------------------------------------------------------------------------------------------------
void CAchievementManager::CheckAchievements(
	classUSER* pUSER,
	bool bShowPopup
)
{
	if (pUSER == NULL)
		return;


	/*
		The server manager must contain definitions before
		we can evaluate achievements. If no startup loader
		has run yet, try to load the XML once here.
	*/
	if (m_Achievements.empty())
	{
		static bool s_bTriedAutoLoad = false;

		if (!s_bTriedAutoLoad)
		{
			s_bTriedAutoLoad = true;

			const char* ppAchievementPaths[] =
			{
				"3DDATA\\Achievements\\Achievements.xml",
				"..\\3DDATA\\Achievements\\Achievements.xml",
				"..\\..\\3DDATA\\Achievements\\Achievements.xml",
				"..\\..\\..\\3DDATA\\Achievements\\Achievements.xml"
			};

			const int iPathCount =
				sizeof(ppAchievementPaths) /
				sizeof(ppAchievementPaths[0]);

			printf(
				"[ACHIEVEMENT] Manager empty. Trying to load Achievements.xml...\n"
			);
			fflush(stdout);

			for (int iPath = 0;
				iPath < iPathCount;
				++iPath)
			{
				printf(
					"[ACHIEVEMENT] Trying: %s\n",
					ppAchievementPaths[iPath]
				);
				fflush(stdout);

				if (LoadFromXML(
					ppAchievementPaths[iPath]
				))
				{
					printf(
						"[ACHIEVEMENT] Loaded %d achievement(s) from: %s\n",
						(int)m_Achievements.size(),
						ppAchievementPaths[iPath]
					);
					fflush(stdout);
					break;
				}
			}

			if (m_Achievements.empty())
			{
				printf(
					"[ACHIEVEMENT] ERROR: Could not load Achievements.xml.\n"
				);
				fflush(stdout);
			}
		}
	}


	if (m_Achievements.empty())
		return;


	for (
		size_t i = 0;
		i < m_Achievements.size();
		++i
		)
	{
		const SAchievementDefinition&
			Achievement =
			m_Achievements[i];


		const int iCurrent =
			pUSER->GetAchievementProgress(
				Achievement.iID
			);


		if (iCurrent > 0)
			continue;


		const bool bConditionMet =
			EvaluateCondition(
				pUSER,
				Achievement.pRootCondition
			);


		if (!bConditionMet)
			continue;


		const int iNewCurrent = 1;


		pUSER->SetAchievementProgress(
			Achievement.iID,
			iNewCurrent
		);


		if (Achievement.iRewardTitleID > 0)
		{
			pUSER->UnlockPlayerTitle(
				(short)Achievement.iRewardTitleID
			);
		}


		pUSER->Send_gsv_ACHIEVEMENT_UPDATE(
			Achievement.iID,
			iNewCurrent,
			true,
			Achievement.iRewardTitleID,
			bShowPopup
		);


		g_pThreadSQL->Add_PlayerAchievementUpdate(
			pUSER,
			Achievement.iID,
			iNewCurrent,
			true
		);


		printf(
			"[ACHIEVEMENT] COMPLETE: CharID=%d Achievement=%d Name='%s'\n",
			(int)pUSER->m_dwDBID,
			Achievement.iID,
			Achievement.strName.c_str()
		);
		fflush(stdout);


		g_LOG.CS_ODS(
			0xffff,
			"[ACHIEVEMENT] Achievement completed: "
			"CharID=%d Achievement=%d Name='%s'\n",
			(int)pUSER->m_dwDBID,
			Achievement.iID,
			Achievement.strName.c_str()
		);
	}
}


//-------------------------------------------------------------------------------------------------
void CAchievementManager::OnMonsterKilled(
	classUSER* pUSER,
	int iMonsterID
)
{
	if (pUSER == NULL ||
		iMonsterID <= 0)
	{
		return;
	}


	for (
		size_t i = 0;
		i < m_Achievements.size();
		++i
		)
	{
		const SAchievementDefinition&
			Achievement =
			m_Achievements[i];


		if (Achievement.pRootCondition == NULL)
			continue;


		const SAchievementCondition*
			pRoot =
			Achievement.pRootCondition;


		/*
			Initial kill support:
			one direct <kill> condition on the achievement root.

			This exactly covers achievements such as:
				<kill id="80" op=">=" quantity="1" />

			OR / MULTIPLE combinations of kill conditions need
			per-child persistent state and are intentionally not
			handled by this first implementation.
		*/
		if (pRoot->iType !=
			ACHIEVEMENT_CONDITION_AND ||
			pRoot->Children.size() != 1)
		{
			continue;
		}


		const SAchievementCondition*
			pKill =
			pRoot->Children[0];


		if (pKill == NULL ||
			pKill->iType !=
			ACHIEVEMENT_CONDITION_KILL)
		{
			continue;
		}


		if (pKill->iKillID !=
			iMonsterID)
		{
			continue;
		}


		int iCurrent =
			pUSER->GetAchievementProgress(
				Achievement.iID
			);


		bool bAlreadyCompleted =
			false;


		switch (pKill->btOperator)
		{
		case 0:		// ==
			bAlreadyCompleted =
				iCurrent ==
				pKill->iKillQuantity;
			break;

		case 1:		// >
			bAlreadyCompleted =
				iCurrent >
				pKill->iKillQuantity;
			break;

		case 2:		// >=
			bAlreadyCompleted =
				iCurrent >=
				pKill->iKillQuantity;
			break;

		case 3:		// <
			bAlreadyCompleted =
				iCurrent <
				pKill->iKillQuantity;
			break;

		case 4:		// <=
			bAlreadyCompleted =
				iCurrent <=
				pKill->iKillQuantity;
			break;

		case 10:	// !=
			bAlreadyCompleted =
				iCurrent !=
				pKill->iKillQuantity;
			break;

		default:
			break;
		}


		if (bAlreadyCompleted)
			continue;


		++iCurrent;


		bool bCompleted =
			false;


		switch (pKill->btOperator)
		{
		case 0:		// ==
			bCompleted =
				iCurrent ==
				pKill->iKillQuantity;
			break;

		case 1:		// >
			bCompleted =
				iCurrent >
				pKill->iKillQuantity;
			break;

		case 2:		// >=
			bCompleted =
				iCurrent >=
				pKill->iKillQuantity;
			break;

		case 3:		// <
			bCompleted =
				iCurrent <
				pKill->iKillQuantity;
			break;

		case 4:		// <=
			bCompleted =
				iCurrent <=
				pKill->iKillQuantity;
			break;

		case 10:	// !=
			bCompleted =
				iCurrent !=
				pKill->iKillQuantity;
			break;

		default:
			break;
		}


		pUSER->SetAchievementProgress(
			Achievement.iID,
			iCurrent
		);


		if (bCompleted &&
			Achievement.iRewardTitleID > 0)
		{
			pUSER->UnlockPlayerTitle(
				(short)Achievement.iRewardTitleID
			);
		}


		pUSER->Send_gsv_ACHIEVEMENT_UPDATE(
			Achievement.iID,
			iCurrent,
			bCompleted,
			Achievement.iRewardTitleID,
			bCompleted
		);


		g_pThreadSQL->Add_PlayerAchievementUpdate(
			pUSER,
			Achievement.iID,
			iCurrent,
			bCompleted
		);


		g_LOG.CS_ODS(
			0xffff,
			"[ACHIEVEMENT] Kill progress: "
			"CharID=%d Achievement=%d Monster=%d "
			"Progress=%d/%d Completed=%d\n",
			(int)pUSER->m_dwDBID,
			Achievement.iID,
			iMonsterID,
			iCurrent,
			pKill->iKillQuantity,
			bCompleted ? 1 : 0
		);


		if (bCompleted)
		{
			printf(
				"[ACHIEVEMENT] COMPLETE: "
				"CharID=%d Achievement=%d Monster=%d Name='%s'\n",
				(int)pUSER->m_dwDBID,
				Achievement.iID,
				iMonsterID,
				Achievement.strName.c_str()
			);

			fflush(stdout);
		}
	}
}


//-------------------------------------------------------------------------------------------------
const SAchievementDefinition*
CAchievementManager::FindAchievementByID(
	int iAchievementID
) const
{
	for (
		size_t i = 0;
		i < m_Achievements.size();
		++i
		)
	{
		if (m_Achievements[i].iID ==
			iAchievementID)
		{
			return &m_Achievements[i];
		}
	}


	return NULL;
}