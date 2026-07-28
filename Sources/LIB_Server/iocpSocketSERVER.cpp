#include "iocpSocketSERVER.h"

#include <algorithm>
#include <cassert>

#include <windows.h>
#include <tchar.h>

#include "classLOG.h"
#include "classSTR.h"
#include "classUTIL.h"
#include "CRandom.h"
#include "ioDataPOOL.h"

// spin lock 4000으로 설정...
IOCPSocketSERVER::IOCPSocketSERVER(
	char* szName,
	BYTE btMulCPU,
	char cAddCPU,
	bool bManageSocketVerify)
	: CCriticalSection(4000)
	, m_IOCP()
	, m_dwWorkerThreadCNT(0)
	, m_ServerName()
	, m_pAcceptTHREAD(nullptr)
	, m_ppWorkerTHREAD(nullptr)
	, m_pSocketIDX(nullptr)
	, m_SocketLIST()
	, m_bManageSocketVerify(bManageSocketVerify)
{
	m_ServerName.Set(szName);

	SYSTEM_INFO sSystemInfo;
	::GetSystemInfo(&sSystemInfo);

#ifndef _DEBUG
	m_dwWorkerThreadCNT = sSystemInfo.dwNumberOfProcessors * btMulCPU + cAddCPU;
	if (m_dwWorkerThreadCNT > 32)
		m_dwWorkerThreadCNT = 32;
#else
	m_dwWorkerThreadCNT = 1;
#endif

	m_IOCP.OpenPort(m_dwWorkerThreadCNT);
}

IOCPSocketSERVER::~IOCPSocketSERVER()
{
	this->Shutdown();
	m_IOCP.ClosePort();
}

bool IOCPSocketSERVER::Active(int iListenTCPPortNO, DWORD dwMaxSocketCount, int iKeepAliveSec)
{
	if (!m_IOCP.GetHANDLE() || m_pSocketIDX)
		return false;

	m_pSocketIDX = new CIndexARRAY<iocpSOCKET*>("IOCPSocketIDX", dwMaxSocketCount);
	m_pSocketIDX->ClearAll();
	m_dwMaxSocketCNT = dwMaxSocketCount;

	this->StartWORKER();
	this->StartACCEPT(iListenTCPPortNO, iKeepAliveSec);
	return true;
}

void IOCPSocketSERVER::ShutdownSOCKET()
{
	if (m_pSocketIDX)
	{
		for (DWORD dwI = 0; dwI < m_dwMaxSocketCNT; ++dwI)
			this->Del_SOCKET(dwI);

		SAFE_DELETE(m_pSocketIDX);
	}
}

void IOCPSocketSERVER::StartACCEPT(int iListenTCPPortNO, int iKeepAliveSec)
{
	if (NULL == m_pAcceptTHREAD)
	{
		m_pAcceptTHREAD = new IOCPSocketAcceptTHREAD(this);
		m_pAcceptTHREAD->Init(iListenTCPPortNO, iKeepAliveSec);
		m_pAcceptTHREAD->Resume();
	}
}

void IOCPSocketSERVER::ShutdownACCEPT()
{
	if (m_pAcceptTHREAD)
	{
		m_pAcceptTHREAD->Free();
		SAFE_DELETE(m_pAcceptTHREAD);
	}
}

void IOCPSocketSERVER::StartWORKER()
{
	if (NULL == m_ppWorkerTHREAD)
	{
		m_ppWorkerTHREAD = new IOCPSocketWorkerTHREAD * [m_dwWorkerThreadCNT];
		for (DWORD dwI = 0; dwI < m_dwWorkerThreadCNT; ++dwI)
		{
			m_ppWorkerTHREAD[dwI] = new IOCPSocketWorkerTHREAD(this);
			m_ppWorkerTHREAD[dwI]->Init(m_IOCP.GetHANDLE(), dwI);
			m_ppWorkerTHREAD[dwI]->Resume();
		}
	}
}

void IOCPSocketSERVER::ShutdownWORKER()
{
	if (m_ppWorkerTHREAD)
	{
		for (DWORD dwI = 0; dwI < m_dwWorkerThreadCNT; ++dwI)
		{
			m_ppWorkerTHREAD[dwI]->Terminate();
			if (0 == ::PostQueuedCompletionStatus(m_IOCP.GetHANDLE(), -1, 0, nullptr))
			{
				g_LOG.CS_ODS(0xffff,
					"ThreadWORKER::Free() PostQueuedCompletionStatus() return 0, LastERROR: %d(0x%x)",
					GetLastError(), GetLastError());
			}
		}

		DWORD dwDead = 0;
		do
		{
			dwDead = 0;
			for (DWORD dwI = 0; dwI < m_dwWorkerThreadCNT; ++dwI)
			{
				dwDead++;
				if (m_ppWorkerTHREAD[dwI])
				{
					if (m_ppWorkerTHREAD[dwI]->IsFinished())
					{
						SAFE_DELETE(m_ppWorkerTHREAD[dwI]);
					}
					else
					{
						dwDead--;
						::Sleep(10);
					}
				}
			}
		} while (dwDead < m_dwWorkerThreadCNT);

		SAFE_DELETE_ARRAY(m_ppWorkerTHREAD);
	}
}

void IOCPSocketSERVER::CloseIdleSCOKET(DWORD dwIdleMilliSec)
{
	DWORD dwCurTime = ::timeGetTime();
	CDLList<iocpSOCKET*>::tagNODE* pNode, * pDelNode;

	this->Lock();
	{
		pNode = this->m_SocketLIST.GetHeadNode();
		while (pNode)
		{
			if (pNode->m_VALUE->m_bVerified)
			{
				pNode->m_VALUE->m_pSockNODE = NULL;
				pDelNode = pNode;
				pNode = pDelNode->GetNext();
				this->m_SocketLIST.DeleteNFree(pDelNode);
				continue;
			}

			if (dwCurTime - pNode->m_VALUE->m_dwConnTIME >= dwIdleMilliSec)
			{
				g_LOG.CS_ODS(0xffff,
					"Close Idle SOCK:: %s:%d=%d-%d, %s\n",
					GetServerNAME(),
					dwCurTime - pNode->m_VALUE->m_dwConnTIME,
					dwCurTime,
					pNode->m_VALUE->m_dwConnTIME,
					pNode->m_VALUE->Get_IP());

				pNode->m_VALUE->MarkClosing();
				pNode->m_VALUE->CloseSocket();
				pNode->m_VALUE->m_pSockNODE = NULL;

				pDelNode = pNode;
				pNode = pDelNode->GetNext();
				this->m_SocketLIST.DeleteNFree(pDelNode);
				continue;
			}
			pNode = pNode->GetNext();
		}
	}
	this->Unlock();
}

bool IOCPSocketSERVER::New_SOCKET(SOCKET hSocket, sockaddr_in& SockADDR)
{
	char* szIP = ::inet_ntoa(SockADDR.sin_addr);
	t_HASHKEY ipHashKEY = CStrVAR::GetHASH(szIP);

	iocpSOCKET* pSOCKET = this->AllocClientSOCKET();
	if (!pSOCKET)
		return false;

	pSOCKET->Init_SCOKET();
	this->Lock();
	int iSocketIDX = this->m_pSocketIDX->AddData(pSOCKET);
	this->Unlock();
	if (0 == iSocketIDX)
	{
		this->FreeClientSOCKET(pSOCKET);
		return false;
	}

	pSOCKET->m_Socket = hSocket;
	pSOCKET->m_IP.Set(szIP);
	pSOCKET->m_HashKeyIP = ipHashKEY;

	if (!m_IOCP.LinkPort((HANDLE)hSocket, iSocketIDX)
		|| eRESULT_PACKET_OK != pSOCKET->Recv_Start())
	{
		this->Lock();
		{
			m_pSocketIDX->DelData(iSocketIDX);
			this->FreeClientSOCKET(pSOCKET);
			g_LOG.CS_ODS(0xffff, "Failed to create new socket.\n");
		}
		this->Unlock();
		return false;
	}

	if (m_bManageSocketVerify)
	{
		pSOCKET->m_dwConnTIME = ::timeGetTime();
		this->Lock();
		pSOCKET->m_pSockNODE = this->m_SocketLIST.AllocNAppend(pSOCKET);
		this->Unlock();
	}

	pSOCKET->m_iSocketIDX = iSocketIDX;
	this->InitClientSOCKET(pSOCKET);
	return true;
}

// Deferred deletion: keep the completion key valid until all overlapped I/O has completed.
iocpSOCKET* IOCPSocketSERVER::Del_SOCKET(int iSocketIDX)
{
	iocpSOCKET* pSOCKET = NULL;

	this->Lock();
	{
		pSOCKET = this->GetSOCKET(iSocketIDX);
		if (pSOCKET)
		{
			if (!pSOCKET->IsClosing())
			{
				if (pSOCKET->m_pSockNODE)
				{
					this->m_SocketLIST.DeleteNFree(pSOCKET->m_pSockNODE);
					pSOCKET->m_pSockNODE = NULL;
				}

				pSOCKET->MarkClosing();
				pSOCKET->CloseSocket();
			}

			if (pSOCKET->GetPendingIO() == 0)
			{
				m_pSocketIDX->DelData(iSocketIDX);
				pSOCKET->m_iSocketIDX = 0;
				pSOCKET->Clear_LIST();
				this->ClosedClientSOCKET(pSOCKET);
			}
		}
	}
	this->Unlock();

	return pSOCKET;
}

void IOCPSocketSERVER::On_FALSE(LPOVERLAPPED lpOverlapped, DWORD dwCompletionKey)
{
	if (lpOverlapped == NULL)
		return;

	tagIO_DATA* pIOData = (tagIO_DATA*)lpOverlapped;
	iocpSOCKET* pSOCKET = this->GetSOCKET(dwCompletionKey);

	if (pSOCKET == NULL)
	{
		g_LOG.CS_ODS(0xffff,
			"On_FALSE: socket not found for completion key %d; I/O data was not released to avoid a double free.\n",
			dwCompletionKey);
		return;
	}

	pSOCKET->ReleasePendingIO();

	switch (pIOData->m_IOmode)
	{
	case ioREAD:
		iocpSOCKET::Free_RecvIODATA(pIOData);
		break;
	case ioWRITE:
		pSOCKET->Fail_Send(pIOData);
		break;
	default:
		assert(false);
		break;
	}

	this->Del_SOCKET(dwCompletionKey);
}

void IOCPSocketSERVER::On_TRUE(
	LPOVERLAPPED lpOverlapped,
	DWORD dwCompletionKey,
	DWORD dwBytesIO)
{
	if (lpOverlapped == NULL)
		return;

	iocpSOCKET* pSOCKET = this->GetSOCKET(dwCompletionKey);
	tagIO_DATA* pIOData = (tagIO_DATA*)lpOverlapped;

	if (pSOCKET == NULL)
	{
		g_LOG.CS_ODS(0xffff,
			"On_TRUE: socket not found for completion key %d; I/O data was not released to avoid a double free.\n",
			dwCompletionKey);
		return;
	}

	pSOCKET->ReleasePendingIO();
	pIOData->m_dwIOBytes += dwBytesIO;

	switch (pIOData->m_IOmode)
	{
	case ioREAD:
		if (pSOCKET->Recv_Complete(pIOData) == eRESULT_PACKET_DISCONNECT)
			this->Del_SOCKET(dwCompletionKey);
		break;

	case ioWRITE:
		if (!pSOCKET->Send_Complete(pIOData))
			this->Del_SOCKET(dwCompletionKey);
		break;

	default:
		assert(false);
		break;
	}

	if (pSOCKET->IsClosing() && pSOCKET->GetPendingIO() == 0)
		this->Del_SOCKET(dwCompletionKey);
}