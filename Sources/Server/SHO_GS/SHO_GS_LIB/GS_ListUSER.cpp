#include "LIB_gsMAIN.h"
#include "GS_ListUSER.h"
#include "GS_ThreadSQL.h"
#include "GS_Party.h"
#include "GS_SocketLSV.h"
#include "GS_SocketASV.h"
#include "IO_Quest.h"
#include <new>

#ifdef	__INC_WORLD
#include "CChatROOM.h"
#include "CThreadGUILD.h"
#endif

extern void IncUserCNT(int iUserCNT, classUSER* pUSER);
extern void DecUserCNT(int iUserCNT, classUSER* pUSER);

// Worker Thread 갯수 = CPU * 2 + 2
CUserLIST::CUserLIST(UINT uiInitDataCNT, UINT uiIncDataCNT)
	: CDataPOOL< classUSER >("CUserPOOL", uiInitDataCNT, uiIncDataCNT)
	, m_csHashACCOUNT(4000)
	, m_csHashCHAR(4000)
	, m_csNullZONE(4000)
#ifdef	__INC_WORLD
	, IOCPSocketSERVER("GS_SocketSERVER", 0, 2, true)
#else
	, IOCPSocketSERVER("GS_SocketSERVER", 2, 2, true)
#endif
{
	m_pHashACCOUNT = new(std::nothrow) classHASH< classUSER* >(1024 * 2);
	m_pHashCHAR = new(std::nothrow) classHASH< classUSER* >(1024 * 2);

	char szTmp[MAX_PATH];
	t_HASHKEY HashKey;
	m_HashLevelUpTRIGGER = new(std::nothrow) t_HASHKEY[MAX_LEVEL];

	if (m_HashLevelUpTRIGGER != NULL)
		::ZeroMemory(m_HashLevelUpTRIGGER, sizeof(t_HASHKEY) * MAX_LEVEL);

	if (m_HashLevelUpTRIGGER != NULL)
	{
		for (int iL = 1; iL < MAX_LEVEL; iL++)
		{
			sprintf(szTmp, "levelup_%d", iL);
			HashKey = ::StrToHashKey(szTmp);

			if (g_QuestList.GetQuest(HashKey))
				m_HashLevelUpTRIGGER[iL] = HashKey;
		}
	}
}

CUserLIST::~CUserLIST()
{
	SAFE_DELETE_ARRAY(m_HashLevelUpTRIGGER);
	SAFE_DELETE(m_pHashCHAR);
	SAFE_DELETE(m_pHashACCOUNT);
}

//-------------------------------------------------------------------------------------------------
void CUserLIST::InitData(classUSER* pData)
{
	if (pData == NULL)
		return;

	pData->Init_GameOBJ();
	pData->InitUSER();
}
void CUserLIST::FreeData(classUSER* pData)
{
	if (pData == NULL)
		return;

	// assert( 0 == pData->m_iSocketIDX );
	pData->Clear_LIST();
	pData->FreeUSER();
}

//-------------------------------------------------------------------------------------------------
// @@ 서로 다른 쓰레드에의해 중복 호출될수 있다...
// @@ 반드시 소켓이 종료되어 있어야 한다.
void CUserLIST::DeleteUSER(classUSER* pUSER, BYTE btLogOutMODE)
{
	if (pUSER == NULL)
		return;

	// 같은 코드 여러번 실행되지 않도록..
	pUSER->LockSOCKET();
	{
		if (pUSER->m_btLogOutMODE) {
			pUSER->UnlockSOCKET();
			return;
		}

		pUSER->m_btLogOutMODE = btLogOutMODE;

		if (pUSER->m_iClanCreateMoney)
			pUSER->CheckClanCreateCondition(2);	// 클랜 생성하다 종료 :: 감소된 조건 복원
	}
	pUSER->UnlockSOCKET();

	if (pUSER->Is_CartDriver() || pUSER->Is_CartGuest()) {
		classUSER* pUser2 =
			(classUSER*)g_pUserLIST->GetSOCKET(pUSER->m_iLinkedCartUsrIDX);

		if (pUser2 != NULL) {
			pUser2->m_iLinkedCartUsrIDX = 0;

			if (pUSER->Is_CartDriver()) {
				// 나가는 케릭이 운전자다.. 손님을 걷기 상태로 변경
				pUser2->m_btRideMODE = 0;
				pUser2->m_btRideATTR = RIDE_ATTR_NORMAL;
			}

			pUser2->m_iLinkedCartObjIDX = 0;
			pUser2->m_iLinkedCartUsrIDX = 0;
		}

		pUSER->m_iLinkedCartObjIDX = 0;
		pUSER->m_iLinkedCartUsrIDX = 0;
	}

	//if ( pUSER->m_pPartyBUFF ) {
	//	pUSER->m_pPartyBUFF->OnDisconnect( pUSER );	
	//}

#ifdef	__INC_WORLD
	g_pChatROOMs->LeftUSER(pUSER);
#endif

	// ZoneThread에서 바로 호출되어 올경우 소켓 닫고 삭제하기..
	this->Del_SOCKET(pUSER->m_iSocketIDX);

	// delete Character from Hash table...
	m_csHashCHAR.Lock();
	if (pUSER->m_HashCHAR) {
#ifdef	__INC_WORLD
		LogString(0xffff, "%d Sub_CHAR[ %s:%s:%s ] ..\n", this->GetUsedSocketCNT(), pUSER->Get_ACCOUNT(), pUSER->Get_NAME(), pUSER->Get_IP());

		g_pThreadMSGR->Add_MessengerCMD(pUSER->Get_NAME(), MSGR_CMD_LOGOUT, NULL, 0);
		if (pUSER->GetClanID())
			g_pThreadGUILD->Add_ClanCMD(GCMD_LOGOUT, pUSER->GetClanID(), NULL, pUSER->Get_NAME());
#endif
		if (!m_pHashCHAR->Delete(pUSER->m_HashCHAR, pUSER)) {
			g_LOG.CS_ODS(0xffff, "ERROR *** Sub_CHAR( %s : %s) not found \n", pUSER->Get_ACCOUNT(), pUSER->Get_IP());
		}
		pUSER->m_HashCHAR = 0;
	}
	m_csHashCHAR.Unlock();

	// delete Account from Hash table...
	m_csHashACCOUNT.Lock();
	if (pUSER->m_HashACCOUNT) {
		this->Sub_NullZONE(&pUSER->m_ZoneNODE);

		if (!m_pHashACCOUNT->Delete(pUSER->m_HashACCOUNT, pUSER)) {
			g_LOG.CS_ODS(0xffff, "ERROR *** Sub_ACCOUNT( %s : %s) not found \n", pUSER->Get_ACCOUNT(), pUSER->Get_IP());
		}
		pUSER->m_HashACCOUNT = 0;

		::DecUserCNT(m_pHashACCOUNT->GetCount(), pUSER);
	}
	m_csHashACCOUNT.Unlock();

#ifdef	__INC_WORLD
	LogString(0xffff, "Delete Char:: %s, Account: %s [ %s ]\n",
		pUSER->Get_NAME(),
		pUSER->Get_ACCOUNT(),
		pUSER->m_IP.Get());
#endif
	if (g_pThreadSQL != NULL)
		g_pThreadSQL->Add_BackUpUSER(pUSER, btLogOutMODE);
}

//-------------------------------------------------------------------------------------------------
bool CUserLIST::SendPacketToSocketIDX(int iClientSocketIDX, classPACKET* pCPacket)
{
	if (pCPacket == NULL)
		return false;

	// 반드시 pCPacket은 1 유저에게 보내는 패킷이어야 한다.
	classUSER* pFindUSER = (classUSER*)this->GetSOCKET(iClientSocketIDX);
	if (pFindUSER) {
		if (!pFindUSER->SendPacket(pCPacket)) {
			// 보내기 실패...
		}

		return true;
	}

	return false;
}

//-------------------------------------------------------------------------------------------------
void CUserLIST::Check_SocketALIVE()
{
	classPACKET* pCPacket = Packet_AllocNLock();
	if (!pCPacket)
		return;

	pCPacket->m_HEADER.m_wType = SRV_ERROR;
	pCPacket->m_HEADER.m_nSize = sizeof(gsv_ERROR);
	pCPacket->m_gsv_ERROR.m_wErrorCODE = 0;

	DWORD dwCurTIME = ::timeGetTime();
	classDLLNODE< CGameOBJ* >* pUserNODE;

	m_csNullZONE.Lock();
	pUserNODE = m_NullZoneLIST.GetHeadNode();
	while (pUserNODE) {
		classUSER* pUser = (classUSER*)pUserNODE->DATA;

		if (pUser != NULL) {
			// 마지막으로 패킷을 보낸후 30초가 넘었으면...
			if (dwCurTIME - pUser->Get_CheckTIME() >= 30 * 1000) {
				pUser->SendPacket(pCPacket);

				// 5분동안 암것도 보내지 못했으면... 짤러~~~~
				if (dwCurTIME - SOCKET_KEEP_ALIVE_TIME > pUser->Get_CheckTIME())
					pUser->CloseSocket();
			}
		}

		pUserNODE = m_NullZoneLIST.GetNextNode(pUserNODE);
	}
	m_csNullZONE.Unlock();

	Packet_ReleaseNUnlock(pCPacket);
}

//-------------------------------------------------------------------------------------------------
void CUserLIST::Send_wsv_CREATE_CHAR(int iSocketIDX, BYTE btResult)
{
#ifndef	__INC_WORLD
	assert(0 && "Send_wsv_CREATE_CHAR");
	return;
#endif
	classPACKET* pCPacket = Packet_AllocNLock();
	if (!pCPacket)
		return;

	pCPacket->m_HEADER.m_wType = WSV_CREATE_CHAR;
	pCPacket->m_HEADER.m_nSize = sizeof(wsv_CREATE_CHAR);
	pCPacket->m_wsv_CREATE_CHAR.m_btResult = btResult;

	this->SendPacketToSocketIDX(iSocketIDX, pCPacket);

	Packet_ReleaseNUnlock(pCPacket);
}

//-------------------------------------------------------------------------------------------------
void CUserLIST::Send_wsv_MEMO(int iSocketIDX, BYTE btTYPE, short nMemoCNT)
{
	classPACKET* pCPacket = Packet_AllocNLock();
	if (!pCPacket)
		return;

	pCPacket->m_HEADER.m_wType = WSV_MEMO;
	pCPacket->m_wsv_MEMO.m_btTYPE = btTYPE;

	if (nMemoCNT >= 0) {
		pCPacket->m_HEADER.m_nSize = sizeof(wsv_MEMO) + sizeof(short);
		pCPacket->m_wsv_MEMO.m_nRecvCNT[0] = nMemoCNT;
	}
	else
		pCPacket->m_HEADER.m_nSize = sizeof(wsv_MEMO);

	this->SendPacketToSocketIDX(iSocketIDX, pCPacket);

	Packet_ReleaseNUnlock(pCPacket);
}

//-------------------------------------------------------------------------------------------------
void CUserLIST::Send_wsv_GUILD_COMMAND(int iSocketIDX, BYTE btResult, char* szStr)
{
	assert(0);
	//classPACKET *pCPacket = Packet_AllocNLock ();
	//if ( !pCPacket )
	//	return;

	//pCPacket->m_HEADER.m_wType = WSV_GUILD_COMMAND;
	//pCPacket->m_HEADER.m_nSize = sizeof( wsv_GUILD_COMMAND );
	//pCPacket->m_wsv_GUILD_COMMAND.m_btRESULT = btResult;

	//if ( szStr )
	//	pCPacket->AppendString( szStr );

	//this->SendPacketToSocketIDX( iSocketIDX, pCPacket );

	//Packet_ReleaseNUnlock( pCPacket );
}

//-------------------------------------------------------------------------------------------------
bool CUserLIST::Add_CHAR(classUSER* pUSER)
{
	if (pUSER == NULL || m_pHashCHAR == NULL)
		return false;

#ifdef	__INC_WORLD
	LogString(LOG_DEBUG, "Add_CHAR[ iSockIDX:%d, %s:%s:%s ] ..\n", pUSER->m_iSocketIDX, pUSER->Get_ACCOUNT(), pUSER->Get_NAME(), pUSER->Get_IP());
#endif
	// GS_CThreadSQL::Run_SqlPACKET()에서 호출되는 함수로 Lock 필요 없다.
	pUSER->m_HashCHAR = CStrVAR::GetHASH(pUSER->Get_NAME());
	m_csHashCHAR.Lock();
	m_pHashCHAR->Insert(pUSER->m_HashCHAR, pUSER);
	m_csHashCHAR.Unlock();

#ifdef	__INC_WORLD
	g_pThreadMSGR->Add_MessengerCMD(pUSER->Get_NAME(), MSGR_CMD_LOGIN, NULL, pUSER->m_iSocketIDX, pUSER->m_dwDBID);
	g_pThreadGUILD->Add_ClanCMD(GCMD_LOGIN, pUSER->m_iSocketIDX, NULL, pUSER->Get_NAME());
#endif

	return true;
}

classUSER* CUserLIST::Find_CHAR(char* szCharName)
{
	if (szCharName == NULL || m_pHashCHAR == NULL)
		return NULL;

	t_HASHKEY HashKEY = CStrVAR::GetHASH(szCharName);

	classUSER* pUSER;
	tagHASH< classUSER* >* pHashNode;

	m_csHashCHAR.Lock();

	pHashNode = m_pHashCHAR->Search(HashKEY);
	pUSER = pHashNode ? pHashNode->m_DATA : NULL;
	while (pUSER) {
		if (!strcmpi(szCharName, pUSER->Get_NAME())) {
			// Find !!!
			break;
		}

		pHashNode = m_pHashCHAR->SearchContinue(pHashNode, HashKEY);
		pUSER = pHashNode ? pHashNode->m_DATA : NULL;
	};
	m_csHashCHAR.Unlock();

	return pUSER;
}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
bool CUserLIST::Add_ACCOUNT(int iSocketIDX, t_PACKET* pRecvPket, char* szAccount)
{
	if (pRecvPket == NULL ||
		szAccount == NULL ||
		m_pHashACCOUNT == NULL)
	{
		return false;
	}

	classUSER* pUSER = (classUSER*)this->GetSOCKET(iSocketIDX);
	if (NULL == pUSER)
		return false;
	classUSER* pFIND = this->Find_ACCOUNT(szAccount);

	if (pFIND)
	{
		if (pFIND->m_bOfflineVending)
		{
			pUSER->m_OfflineVendingLogs = pFIND->m_OfflineVendingLogs;
			pUSER->m_bOfflineVendingLogsSent = false;

			if (!pFIND->m_bOfflineVendingCloseRequested)
			{
				pFIND->m_bOfflineVendingCloseRequested = true;
				pFIND->m_bOfflineVendingSaveDone = false;

				printf(
					"[OFFLINE VENDING] Relog requested for %s, saving shop\n",
					pFIND->Get_NAME()
				);
				fflush(stdout);

				g_pThreadSQL->Add_BackUpUSER(pFIND);
			}
			const DWORD dwWaitStart = ::GetTickCount();
			const DWORD dwWaitLimit = 5000;

			while (this->Find_ACCOUNT(szAccount) != NULL)
			{
				if (::GetTickCount() - dwWaitStart >= dwWaitLimit)
				{
					printf(
						"[OFFLINE VENDING] Relog timeout for account %s\n",
						szAccount
					);
					fflush(stdout);

					pUSER->CloseSocket();
					return false;
				}

				::Sleep(10);
			}

			printf(
				"[OFFLINE VENDING] Shop removed, continuing login for %s\n",
				szAccount
			);
			fflush(stdout);
		}
		else
		{
			pFIND->CloseSocket();
			pUSER->CloseSocket();
			return false;
		}
	}

	if (pUSER->Send_srv_JOIN_SERVER_REPLY(pRecvPket, szAccount)) {
		if (RESULT_CONFIRM_ACCOUNT_OK == pRecvPket->m_wls_CONFIRM_ACCOUNT_REPLY.m_btResult) {
			// 우선 이곳에서 계정 서버에 계정 추가 전송...
			g_pSockASV->Send_zws_ADD_ACCOUNT(szAccount, pUSER->Get_MD5PW(), pUSER->Get_IP());

			// 존에서 빠진 사용자 리스트에 등록...
			g_pUserLIST->Add_NullZONE(&pUSER->m_ZoneNODE);	// CUserLIST::Add_ACCOUNT

			pUSER->m_dwLSID = pRecvPket->m_wls_CONFIRM_ACCOUNT_REPLY.m_dwLSID;
			pUSER->m_dwWSID = pRecvPket->m_wls_CONFIRM_ACCOUNT_REPLY.m_dwWSID;
			pUSER->m_dwRIGHT = pRecvPket->m_wls_CONFIRM_ACCOUNT_REPLY.m_dwRIGHT;
#ifndef	__INC_WORLD
			pUSER->m_dwPayFLAG = pRecvPket->m_wls_CONFIRM_ACCOUNT_REPLY.m_dwPayFLAG;
#else
			pUSER->m_dwPayFLAG = 0x0ffffffff;
#endif
			// this->m_dwLoginTIME = pRecvPket->m_wls_CONFIRM_ACCOUNT_REPLY.m_dwLoginTIME;

			m_csHashACCOUNT.Lock();
			m_pHashACCOUNT->Insert(pUSER->m_HashACCOUNT, pUSER);
			::IncUserCNT(m_pHashACCOUNT->GetCount(), pUSER);
			m_csHashACCOUNT.Unlock();

#ifndef	__INC_WORLD
			// 케릭터 선택해라...
			t_PACKET* pSelCharPket = (t_PACKET*)new BYTE[256];
			{
				short nOffset = sizeof(wls_CONFIRM_ACCOUNT_REPLY) + (short)strlen(szAccount) + 1;	// + '\0'
				/*
					if ( pRecvPket->m_wls_CONFIRM_ACCOUNT_REPLY.m_dwIngStatusFLAG ) {
						::CopyMemory( &pUSER->m_IngSTATUS, pRecvPket->m_wls_CONFIRM_ACCOUNT_REPLY.m_IngSTATUS, sizeof(CIngSTATUS) );
						nOffset += ( sizeof(CIngSTATUS)-sizeof(DWORD) );
					}
				*/
				char* szCharName = Packet_GetStringPtr(pRecvPket, nOffset);

				pSelCharPket->m_HEADER.m_wType = CLI_SELECT_CHAR;
				pSelCharPket->m_HEADER.m_nSize = sizeof(cli_SELECT_CHAR);

				Packet_AppendString(pSelCharPket, szCharName);

				// SQL쓰레드에 등록..
				pUSER->Recv_cli_SELECT_CHAR(pSelCharPket,
					true			/* pRecvPket->m_wls_CONFIRM_ACCOUNT_REPLY.m_bFirstZONE */,
					MOVE_MODE_RUN	/* pRecvPket->m_wls_CONFIRM_ACCOUNT_REPLY.m_btRunMODE  */,
					0 /* pRecvPket->m_wls_CONFIRM_ACCOUNT_REPLY.m_btRideMODE */
				);
			}
			SAFE_DELETE_ARRAY(pSelCharPket);
#endif
		}
		return true;
	}

	pUSER->CloseSocket();
	return false;
}


//-------------------------------------------------------------------------------------------------
classUSER* CUserLIST::Find_ACCOUNT(char* szAccount)
{
	if (szAccount == NULL || m_pHashACCOUNT == NULL)
		return NULL;

	t_HASHKEY HashKEY = CStrVAR::GetHASH(szAccount);

	tagHASH< classUSER* >* pHashNode;

	m_csHashACCOUNT.Lock();
	pHashNode = m_pHashACCOUNT->Search(HashKEY);

	classUSER* pUSER = pHashNode ? pHashNode->m_DATA : NULL;
	while (pUSER) {
		if (!strcmpi(szAccount, pUSER->Get_ACCOUNT())) {
			// Find !!!
			break;
		}

		pHashNode = m_pHashACCOUNT->SearchContinue(pHashNode, HashKEY);
		pUSER = pHashNode ? pHashNode->m_DATA : NULL;
	};
	m_csHashACCOUNT.Unlock();

	return pUSER;
}

classUSER* CUserLIST::Find_IP(char* szIP)
{
	if (szIP == NULL || m_pHashACCOUNT == NULL)
		return NULL;

	classUSER* pResult = NULL;
	tagHASH< classUSER* >* pAccNode = NULL;

	m_csHashACCOUNT.Lock();

	for (int iT = 0; iT < m_pHashACCOUNT->GetTableCount(); iT++)
	{
		pAccNode = m_pHashACCOUNT->GetEntryNode(iT);

		while (pAccNode)
		{
			classUSER* pUser = pAccNode->m_DATA;

			if (pUser != NULL &&
				pUser->Get_IP() != NULL &&
				strcmp(szIP, pUser->Get_IP()) == 0)
			{
				pResult = pUser;
				break;
			}

			pAccNode = pAccNode->m_NEXT;
		}

		if (pResult != NULL)
			break;
	}

	m_csHashACCOUNT.Unlock();

	return pResult;
}

//-------------------------------------------------------------------------------------------------
bool CUserLIST::Kick_ACCOUNT(char* szAccount)
{
	if (szAccount == NULL)
		return false;

	classUSER* pUSER = g_pUserLIST->Find_ACCOUNT(szAccount);
	if (pUSER) {
		pUSER->CloseSocket();
		return true;
	}
	return false;
}


//-------------------------------------------------------------------------------------------------
void CUserLIST::Send_zws_ACCOUNT_LIST(CClientSOCKET* pSrvSocket, bool bSendToGUMS)
{
	if (pSrvSocket == NULL || m_pHashACCOUNT == NULL)
		return;

	classPACKET* pCPacket = Packet_AllocNLock();

	if (pCPacket == NULL)
		return;

	pCPacket->m_HEADER.m_wType = ZWS_ACCOUNT_LIST;
	pCPacket->m_HEADER.m_nSize = sizeof(zws_ACCOUNT_LIST);
	pCPacket->m_zws_ACCOUNT_LIST.m_nAccountCNT = 0;

	tagHASH<classUSER*>* pAccNODE;

#ifdef	__INC_WORLD
	tag_WLS_ACCOUNT	sInfo;
#else
	tag_ZWS_ACCOUNT sInfo;
#endif

	bool bBuildFailed = false;

	m_csHashACCOUNT.Lock();

	for (int iL = 0;
		iL < m_pHashACCOUNT->GetTableCount() && !bBuildFailed;
		iL++)
	{
		pAccNODE = m_pHashACCOUNT->GetEntryNode(iL);

		while (pAccNODE)
		{
			classUSER* pUser = pAccNODE->m_DATA;

			if (pUser == NULL)
			{
				pAccNODE = pAccNODE->m_NEXT;
				continue;
			}

			::ZeroMemory(&sInfo, sizeof(sInfo));

			sInfo.m_dwLSID = pUser->m_dwLSID;

#ifndef	__INC_WORLD
			sInfo.m_dwGSID = pUser->m_iSocketIDX;
#endif

			sInfo.m_dwLoginTIME = pUser->m_dwLoginTIME;

			if (!pCPacket->AppendData(
				&sInfo,
				sizeof(sInfo)) ||
				!pCPacket->AppendString(
					pUser->Get_ACCOUNT()))
			{
				bBuildFailed = true;
				break;
			}

			if (bSendToGUMS)
			{
				if (!pCPacket->AppendString(pUser->Get_MD5PW()) ||
					!pCPacket->AppendString(pUser->Get_IP()))
				{
					bBuildFailed = true;
					break;
				}
			}
			else
			{
				if (!pCPacket->AppendString(pUser->Get_NAME()))
				{
					bBuildFailed = true;
					break;
				}
			}

			pCPacket->m_wls_ACCOUNT_LIST.m_nAccountCNT++;

			if (pCPacket->m_HEADER.m_nSize >= MAX_PACKET_SIZE - 100)
			{
				pSrvSocket->Packet_Register2SendQ(pCPacket);
				Packet_ReleaseNUnlock(pCPacket);

				pCPacket = Packet_AllocNLock();

				if (pCPacket == NULL)
				{
					bBuildFailed = true;
					break;
				}

				pCPacket->m_HEADER.m_wType = ZWS_ACCOUNT_LIST;
				pCPacket->m_HEADER.m_nSize = sizeof(zws_ACCOUNT_LIST);
				pCPacket->m_zws_ACCOUNT_LIST.m_nAccountCNT = 0;
			}

			pAccNODE = pAccNODE->m_NEXT;
		}
	}

	m_csHashACCOUNT.Unlock();

	if (pCPacket == NULL)
		return;

	if (!bBuildFailed &&
		pCPacket->m_zws_ACCOUNT_LIST.m_nAccountCNT != 0)
	{
		pSrvSocket->Packet_Register2SendQ(pCPacket);
	}

	Packet_ReleaseNUnlock(pCPacket);
}

void CUserLIST::Send_cli_STRESS_TEST(classPACKET* pCPacket)
{
	if (pCPacket == NULL)
		return;

	iocpSOCKET* pSocket;

	for (DWORD dwI = 0; dwI < this->GetMaxSocketCOUNT(); dwI++) {
		pSocket = this->GetSOCKET(dwI);
		if (pSocket) {
			((classUSER*)pSocket)->SendPacket(pCPacket);
		}
	}
}

void CUserLIST::Save_AllUSER()
{
	if (g_pThreadSQL == NULL)
		return;

	iocpSOCKET* pSocket;

	for (DWORD dwI = 0; dwI < this->GetMaxSocketCOUNT(); dwI++) {
		pSocket = this->GetSOCKET(dwI);
		if (pSocket) {
			g_pThreadSQL->UpdateUserRECORD((classUSER*)pSocket);
		}
	}
}

void Save_AllUSER()
{
	if (g_pUserLIST == NULL)
		return;

	g_LOG.CS_ODS(0xfff, ">>>>>>>>>>>>>>>>> Start Save_AllUSER()\n");
	g_pUserLIST->Save_AllUSER();
	g_LOG.CS_ODS(0xfff, "<<<<<<<<<<<<<<<<< End Save_AllUSER()\n");
}
