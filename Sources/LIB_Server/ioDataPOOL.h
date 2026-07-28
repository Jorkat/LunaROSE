/*
	$Header: /LunaROSE/LIB_Server/ioDataPOOL.h 1     27-06-26 04:07a R3L04D $
*/
#ifndef __IODATA_POOL_H
#define __IODATA_POOL_H

#include "LIB_Util.h"
#include "DLLIST.h"
#include "CDataPOOL.h"
#include "classPACKET.h"

#define __USE_PACKET_POOL
#define __USE_RECV_IODATA_POOL
#define __USE_SEND_IODATA_POOL

typedef enum
{
	ioREAD,
	ioWRITE
} IO_MODE, IO_OPERATION;

struct tagIO_DATA
{
	OVERLAPPED m_Overlapped;
	IO_MODE m_IOmode;
	DWORD m_dwIOBytes;
	classPACKET* m_pCPacket;
	classDLLNODE<tagIO_DATA>* m_pNODE;
};

typedef classDLLNODE<tagIO_DATA> IODATANODE;
typedef classDLLNODE<tagIO_DATA>* LPIODATANODE;


//-------------------------------------------------------------------------------------------------
// PACKET POOL
//-------------------------------------------------------------------------------------------------

class CPoolPACKET
#ifdef __USE_PACKET_POOL
	: private CDataPOOL<classPACKET>
#endif
{
	DECLARE_INSTANCE2(CPoolPACKET)

private:
	/*
		Diagnostic counters.

		Function-local static counters are used instead of class members so the
		existing CPoolPACKET constructor implementation does not need to change.
	*/
	static volatile LONG & StatAllocOnly()
	{
		static volatile LONG value = 0;
		return value;
	}

	static volatile LONG & StatAllocNLock()
	{
		static volatile LONG value = 0;
		return value;
	}

	static volatile LONG & StatReleaseOnly()
	{
		static volatile LONG value = 0;
		return value;
	}

	static volatile LONG & StatReleaseNUnlock()
	{
		static volatile LONG value = 0;
		return value;
	}

	static volatile LONG & StatDecRefCount()
	{
		static volatile LONG value = 0;
		return value;
	}

	static volatile LONG & StatActuallyFreed()
	{
		static volatile LONG value = 0;
		return value;
	}

	static volatile LONG & StatInvalidRefCount()
	{
		static volatile LONG value = 0;
		return value;
	}

	static volatile LONG & StatNextLogAt()
	{
		static volatile LONG value = 8192;
		return value;
	}

	void LogStatisticsIfNeeded()
	{
		const LONG lAllocTotal =
			StatAllocOnly() +
			StatAllocNLock();

		LONG lNextLogAt =
			StatNextLogAt();

		if (lAllocTotal < lNextLogAt)
			return;

		/*
			Only one thread advances the logging threshold.
			Other threads simply continue without printing the same milestone.
		*/
		if (::InterlockedCompareExchange(
				&StatNextLogAt(),
				lNextLogAt + 8192,
				lNextLogAt) != lNextLogAt)
		{
			return;
		}

		g_LOG.CS_ODS(
			0xffff,
			">>>> PACKET STATS: "
			"AllocOnly=%ld, AllocNLock=%ld, "
			"ReleaseOnly=%ld, ReleaseNUnlock=%ld, "
			"DecRef=%ld, Freed=%ld, InvalidRef=%ld, "
			"Used=%d\n",
			StatAllocOnly(),
			StatAllocNLock(),
			StatReleaseOnly(),
			StatReleaseNUnlock(),
			StatDecRefCount(),
			StatActuallyFreed(),
			StatInvalidRefCount(),
			this->GetUsedCNT()
		);
	}

	bool FreeWhenReferenceEnds(
		LPCPACKET pCPacket,
		bool bReleaseNUnlock)
	{
		if (pCPacket == NULL)
			return false;

		if (bReleaseNUnlock)
		{
			::InterlockedIncrement(
				&StatReleaseNUnlock()
			);
		}
		else
		{
			::InterlockedIncrement(
				&StatDecRefCount()
			);
		}

		const long lNewRefCount =
			pCPacket->DecRefCnt();

		if (lNewRefCount == 0)
		{
			::InterlockedIncrement(
				&StatActuallyFreed()
			);

			this->Pool_Free(
				pCPacket
			);

			return true;
		}

		if (lNewRefCount < 0)
		{
			::InterlockedIncrement(
				&StatInvalidRefCount()
			);

			g_LOG.CS_ODS(
				0xffff,
				">>>> ERROR:: Packet reference count became negative. "
				"Packet=%p, RefCnt=%ld\n",
				pCPacket,
				lNewRefCount
			);

			/*
				Do not return a packet with a negative reference count to the
				pool. That could hide a double release and corrupt a packet
				which has already been reused.
			*/
			return false;
		}

		return false;
	}

public:
	static CPoolPACKET * Instance(
		UINT uiInitDataCNT,
		UINT uiIncDataCNT)
	{
		if (m_pCPoolPACKET == NULL)
		{
			m_pCPoolPACKET =
				new CPoolPACKET(
					uiInitDataCNT,
					uiIncDataCNT
				);
		}

		return m_pCPoolPACKET;
	}

#ifndef __USE_PACKET_POOL

	LPCPACKET Pool_Alloc()
	{
		return new(std::nothrow) classPACKET;
	}

	void Pool_Free(
		LPCPACKET pCPacket)
	{
		SAFE_DELETE(
			pCPacket
		);
	}

#endif

private:
	CPoolPACKET(
		UINT uiInitDataCNT,
		UINT uiIncDataCNT
	);

public:
	inline void InitData(
		LPCPACKET pCPacket)
	{
		if (pCPacket == NULL)
			return;

		pCPacket->SetLength(
			0
		);

	}

	LPCPACKET AllocOnly()
	{
		::InterlockedIncrement(
			&StatAllocOnly()
		);

		LPCPACKET pCPacket =
			this->Pool_Alloc();

		if (pCPacket == NULL)
		{
			g_LOG.CS_ODS(
				0xffff,
				">>>> ERROR:: Packet AllocOnly failed. Used=%d\n",
				this->GetUsedCNT()
			);

			_ASSERT(
				pCPacket
			);

			this->LogStatisticsIfNeeded();
			return NULL;
		}

		this->InitData(
			pCPacket
		);

		pCPacket->SetRefCnt(
			0
		);

		this->LogStatisticsIfNeeded();

		return pCPacket;
	}

	void ReleaseOnly(
		LPCPACKET pCPacket)
	{
		if (pCPacket == NULL)
			return;

		::InterlockedIncrement(
			&StatReleaseOnly()
		);

		const long lRefCount =
			pCPacket->GetRefCnt();

		if (lRefCount != 0)
		{
			/*
				Existing LunaROSE code sometimes releases a packet through
				ReleaseOnly after assigning a temporary reference count.
				Keep this diagnostic visible, but preserve the original
				ReleaseOnly behavior and return the packet to the pool.
			*/
			::InterlockedIncrement(
				&StatInvalidRefCount()
			);

			g_LOG.CS_ODS(
				0xffff,
				">>>> WARNING:: Packet ReleaseOnly called with non-zero "
				"reference count. Packet=%p, RefCnt=%ld\n",
				pCPacket,
				lRefCount
			);
		}

		pCPacket->SetRefCnt(
			0
		);

		::InterlockedIncrement(
			&StatActuallyFreed()
		);

		this->Pool_Free(
			pCPacket
		);
	}

	LPCPACKET AllocNLock()
	{
		::InterlockedIncrement(
			&StatAllocNLock()
		);

		LPCPACKET pCPacket =
			this->Pool_Alloc();

		if (pCPacket == NULL)
		{
			g_LOG.CS_ODS(
				0xffff,
				">>>> ERROR:: Packet AllocNLock failed. Used=%d\n",
				this->GetUsedCNT()
			);

			_ASSERT(
				pCPacket
			);

			this->LogStatisticsIfNeeded();
			return NULL;
		}

		this->InitData(
			pCPacket
		);

		pCPacket->SetRefCnt(
			1
		);

		this->LogStatisticsIfNeeded();

		return pCPacket;
	}

	void ReleaseNUnlock(
		LPCPACKET pCPacket)
	{
		this->FreeWhenReferenceEnds(
			pCPacket,
			true
		);
	}

	void DecRefCount(
		LPCPACKET pCPacket)
	{
		this->FreeWhenReferenceEnds(
			pCPacket,
			false
		);
	}

	void LogStatistics()
	{
		g_LOG.CS_ODS(
			0xffff,
			">>>> PACKET STATS: "
			"AllocOnly=%ld, AllocNLock=%ld, "
			"ReleaseOnly=%ld, ReleaseNUnlock=%ld, "
			"DecRef=%ld, Freed=%ld, InvalidRef=%ld, "
			"Used=%d\n",
			StatAllocOnly(),
			StatAllocNLock(),
			StatReleaseOnly(),
			StatReleaseNUnlock(),
			StatDecRefCount(),
			StatActuallyFreed(),
			StatInvalidRefCount(),
			this->GetUsedCNT()
		);
	}
};


//-------------------------------------------------------------------------------------------------
// RECEIVE IO POOL
//-------------------------------------------------------------------------------------------------

class CPoolRECVIO
#ifdef __USE_RECV_IODATA_POOL
	: public CDataPOOL<IODATANODE>
#endif
{
	DECLARE_INSTANCE2(CPoolRECVIO)

public:
	static CPoolRECVIO * Instance(
		UINT uiInitDataCNT,
		UINT uiIncDataCNT)
	{
		if (m_pCPoolRECVIO == NULL)
		{
			m_pCPoolRECVIO =
				new CPoolRECVIO(
					uiInitDataCNT,
					uiIncDataCNT
				);
		}

		return m_pCPoolRECVIO;
	}

#ifndef __USE_RECV_IODATA_POOL

	LPIODATANODE Pool_Alloc()
	{
		return new(std::nothrow) classDLLNODE<tagIO_DATA>;
	}

	void Pool_Free(
		LPIODATANODE pDelNODE)
	{
		if (pDelNODE == NULL)
			return;

		_ASSERT(
			pDelNODE == pDelNODE->DATA.m_pNODE
		);

		SAFE_DELETE(
			pDelNODE
		);
	}

#endif

private:
	CPoolRECVIO(
		UINT uiInitDataCNT,
		UINT uiIncDataCNT
	);

public:
	inline void InitData(
		LPIODATANODE pData)
	{
		if (pData == NULL)
			return;

		::ZeroMemory(
			&pData->DATA.m_Overlapped,
			sizeof(OVERLAPPED)
		);

		pData->DATA.m_dwIOBytes = 0;
		pData->DATA.m_pNODE = pData;
		pData->DATA.m_IOmode = ioREAD;
		pData->DATA.m_pCPacket = NULL;
	}
};


//-------------------------------------------------------------------------------------------------
// SEND IO POOL
//-------------------------------------------------------------------------------------------------

class CPoolSENDIO
#ifdef __USE_SEND_IODATA_POOL
	: public CDataPOOL<IODATANODE>
#endif
{
	DECLARE_INSTANCE2(CPoolSENDIO)

public:
	static CPoolSENDIO * Instance(
		UINT uiInitDataCNT,
		UINT uiIncDataCNT)
	{
		if (m_pCPoolSENDIO == NULL)
		{
			m_pCPoolSENDIO =
				new CPoolSENDIO(
					uiInitDataCNT,
					uiIncDataCNT
				);
		}

		return m_pCPoolSENDIO;
	}

#ifndef __USE_SEND_IODATA_POOL

	LPIODATANODE Pool_Alloc()
	{
		return new(std::nothrow) classDLLNODE<tagIO_DATA>;
	}

	void Pool_Free(
		LPIODATANODE pData)
	{
		if (pData == NULL)
			return;

		_ASSERT(
			pData == pData->DATA.m_pNODE
		);

		SAFE_DELETE(
			pData
		);
	}

#endif

private:
	CPoolSENDIO(
		UINT uiInitDataCNT,
		UINT uiIncDataCNT
	);

public:
	inline void InitData(
		LPIODATANODE pData)
	{
		if (pData == NULL)
			return;

		::ZeroMemory(
			&pData->DATA.m_Overlapped,
			sizeof(OVERLAPPED)
		);

		pData->DATA.m_dwIOBytes = 0;
		pData->DATA.m_pNODE = pData;
		pData->DATA.m_IOmode = ioWRITE;
		pData->DATA.m_pCPacket = NULL;
	}
};


//-------------------------------------------------------------------------------------------------
// SAFE WRAPPERS
//-------------------------------------------------------------------------------------------------

inline classPACKET* Packet_AllocOnly()
{
	CPoolPACKET* pPool =
		CPoolPACKET::GetInstance();

	if (pPool == NULL)
		return NULL;

	return pPool->AllocOnly();
}

inline void Packet_ReleaseOnly(
	classPACKET* pCPacket)
{
	if (pCPacket == NULL)
		return;

	CPoolPACKET* pPool =
		CPoolPACKET::GetInstance();

	if (pPool == NULL)
		return;

	pPool->ReleaseOnly(
		pCPacket
	);
}

inline classPACKET* Packet_AllocNLock()
{
	CPoolPACKET* pPool =
		CPoolPACKET::GetInstance();

	if (pPool == NULL)
		return NULL;

	return pPool->AllocNLock();
}

inline void Packet_ReleaseNUnlock(
	classPACKET* pCPacket)
{
	if (pCPacket == NULL)
		return;

	CPoolPACKET* pPool =
		CPoolPACKET::GetInstance();

	if (pPool == NULL)
		return;

	pPool->ReleaseNUnlock(
		pCPacket
	);
}

inline void Packet_DecRefCount(
	classPACKET* pCPacket)
{
	if (pCPacket == NULL)
		return;

	CPoolPACKET* pPool =
		CPoolPACKET::GetInstance();

	if (pPool == NULL)
		return;

	pPool->DecRefCount(
		pCPacket
	);
}

inline void Packet_LogStatistics()
{
	CPoolPACKET* pPool =
		CPoolPACKET::GetInstance();

	if (pPool == NULL)
		return;

	pPool->LogStatistics();
}

#endif