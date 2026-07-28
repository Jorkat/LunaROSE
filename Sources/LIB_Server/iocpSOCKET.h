#ifndef iocpSOCKETH
#define iocpSOCKETH

#include <cassert>
#include <memory>
#include <queue>

#include <winsock.h>

#include "classHASH.h"
#include "classSTR.h"
#include "classSYNCOBJ.h"
#include "DLLIST.h"
#include "CDLList.h"
#include "classTIME.h"
#include "ioDataPOOL.h"

enum ePacketRECV
{
	eRESULT_PACKET_OK = 0,
	eRESULT_PACKET_DISCONNECT
};

class iocpSOCKET
{
public:
	void CloseSocket(void);

	iocpSOCKET();
	virtual ~iocpSOCKET();

	void LockSOCKET()
	{
		m_csSOCKET.Lock();
	}

	void UnlockSOCKET()
	{
		m_csSOCKET.Unlock();
	}

	void Init_SCOKET()
	{
		m_iSocketIDX = 0;
		m_Socket = INVALID_SOCKET;
		m_bWritable = true;
		m_bVerified = false;
		m_pSockNODE = NULL;
		m_lPendingIO = 0;
		m_lClosing = 0;
	}

	SOCKET Get_SOCKET()
	{
		return m_Socket;
	}

	char* Get_IP()
	{
		return m_IP.Get();
	}

	DWORD Get_CheckTIME()
	{
		return m_dwCheckTIME;
	}

	void Clear_LIST(void);

	void AddPendingIO()
	{
		::InterlockedIncrement(&m_lPendingIO);
	}

	LONG ReleasePendingIO()
	{
		return ::InterlockedDecrement(&m_lPendingIO);
	}

	LONG GetPendingIO() const
	{
		return m_lPendingIO;
	}

	bool IsClosing() const
	{
		return m_lClosing != 0;
	}

	void MarkClosing()
	{
		::InterlockedExchange(&m_lClosing, 1);
	}

	bool Fail_Send(tagIO_DATA* pSendDATA);

	ePacketRECV Recv_Start(void);
	ePacketRECV Recv_Complete(tagIO_DATA* pRecvDATA);

	bool Send_Start(classPACKET* pCPacket);
	bool Send_Complete(tagIO_DATA* pSendDATA);

	virtual bool Recv_Done(tagIO_DATA* pRecvDATA);
	virtual bool HandlePACKET(t_PACKETHEADER* pPacket) = 0;

	virtual WORD E_SendP(t_PACKETHEADER* pPacket)
	{
		return pPacket->m_nSize;
	}

	virtual WORD D_RecvH(t_PACKETHEADER* pPacket)
	{
		return pPacket->m_nSize;
	}

	virtual short D_RecvB(t_PACKETHEADER* pPacket)
	{
		return pPacket->m_nSize;
	}

	virtual WORD P_Length(t_PACKETHEADER* pPacket)
	{
		return pPacket->m_nSize;
	}

	classDLLNODE<tagIO_DATA>* Alloc_RecvIODATA(void)
	{
		CPoolRECVIO* pRecvPool = CPoolRECVIO::GetInstance();
		CPoolPACKET* pPacketPool = CPoolPACKET::GetInstance();

		if (pRecvPool == NULL || pPacketPool == NULL)
			return NULL;

		classDLLNODE<tagIO_DATA>* pRecvDATA = pRecvPool->Pool_Alloc();
		if (pRecvDATA == NULL)
			return NULL;

		pRecvPool->InitData(pRecvDATA);
		pRecvDATA->DATA.m_pCPacket = pPacketPool->AllocNLock();

		if (pRecvDATA->DATA.m_pCPacket == NULL)
		{
			pRecvPool->Pool_Free(pRecvDATA);
			return NULL;
		}

		return pRecvDATA;
	}

	static void Free_RecvIODATA(tagIO_DATA* pRecvDATA)
	{
		if (pRecvDATA == NULL)
			return;

		CPoolPACKET* pPacketPool = CPoolPACKET::GetInstance();
		CPoolRECVIO* pRecvPool = CPoolRECVIO::GetInstance();

		if (pPacketPool == NULL || pRecvPool == NULL)
			return;

		if (pRecvDATA->m_pCPacket != NULL)
		{
			/*
				Alloc_RecvIODATA() obtains this packet through AllocNLock(),
				which initializes the reference count to 1. It must therefore
				be returned through ReleaseNUnlock(), not ReleaseOnly().
			*/
			assert(pRecvDATA->m_pCPacket->GetRefCnt() == 1);
			pPacketPool->ReleaseNUnlock(pRecvDATA->m_pCPacket);
			pRecvDATA->m_pCPacket = NULL;
		}

		if (pRecvDATA->m_pNODE != NULL)
		{
			pRecvPool->Pool_Free(pRecvDATA->m_pNODE);
		}
	}

	classDLLNODE<tagIO_DATA>* Alloc_SendIODATA(classPACKET* pCPacket)
	{
		if (pCPacket == NULL)
			return NULL;

		if (0 == pCPacket->GetLength())
		{
			pCPacket->SetLength(this->E_SendP(&pCPacket->m_HEADER));
		}

		if (pCPacket->GetLength() < sizeof(t_PACKETHEADER) ||
			pCPacket->GetLength() > MAX_PACKET_SIZE)
		{
			return NULL;
		}

		CPoolSENDIO* pSendPool = CPoolSENDIO::GetInstance();
		if (pSendPool == NULL)
			return NULL;

		classDLLNODE<tagIO_DATA>* pSendDATA = pSendPool->Pool_Alloc();
		if (pSendDATA == NULL)
			return NULL;

		pSendPool->InitData(pSendDATA);
		pSendDATA->DATA.m_pCPacket = pCPacket;
		pCPacket->IncRefCnt();

		assert(pSendDATA->DATA.m_IOmode == ioWRITE);
		assert(pSendDATA->DATA.m_dwIOBytes == 0);

		return pSendDATA;
	}

	static void Free_SendIODATA(tagIO_DATA* pSendDATA)
	{
		if (pSendDATA == NULL)
			return;

		CPoolPACKET* pPacketPool = CPoolPACKET::GetInstance();
		CPoolSENDIO* pSendPool = CPoolSENDIO::GetInstance();

		if (pPacketPool == NULL || pSendPool == NULL)
			return;

		if (pSendDATA->m_pCPacket != NULL)
		{
			pPacketPool->DecRefCount(pSendDATA->m_pCPacket);
			pSendDATA->m_pCPacket = NULL;
		}

		if (pSendDATA->m_pNODE != NULL)
		{
			pSendPool->Pool_Free(pSendDATA->m_pNODE);
		}
	}

public:
	SOCKET m_Socket;
	int m_iSocketIDX;
	CStrVAR m_IP;
	t_HASHKEY m_HashKeyIP;

	bool m_bVerified;
	CDLList<iocpSOCKET*>::tagNODE* m_pSockNODE;
	DWORD m_dwConnTIME;
	volatile LONG m_lPendingIO;
	volatile LONG m_lClosing;

private:
	ePacketRECV Recv_Continue(tagIO_DATA* pRecvDATA);
	bool Send_Continue(tagIO_DATA* pSendDATA);
	CCriticalSection m_csSOCKET;

protected:
	CCriticalSection m_csSendQ;
	CCriticalSection m_csRecvQ;
	classDLLIST<tagIO_DATA> m_SendList;
	bool m_bWritable;
	classDLLIST<tagIO_DATA> m_RecvList;
	DWORD m_dwCheckTIME;
};

#endif