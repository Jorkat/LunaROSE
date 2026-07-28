#ifndef __CDATAPOOL_H
#define __CDATAPOOL_H

#include "crtdbg.h"
#include "SLLIST.h"
#include "classSYNCOBJ.h"
#include "classSTR.h"
#include "classLOG.h"

#include <new>

//-------------------------------------------------------------------------------------------------

template <class t_DATA>
class CDataPOOL : public CCriticalSection
{
protected:
	struct CDataNODE : public t_DATA
	{
		bool       m_POOL_bUsed;
		CDataNODE* m_POOL_pNextNODE;

		CDataNODE()
			: m_POOL_bUsed(false)
			, m_POOL_pNextNODE(NULL)
		{
		}
	};

	UINT                    m_uiTotalDataCNT;
	UINT                    m_uiIncDataCNT;
	int                     m_iUsedCNT;

	CStrVAR                  m_PoolName;
	classSLLIST<CDataNODE*>  m_BlockLIST;

	CDataNODE* m_pHeadNODE;
	CDataNODE* m_pTailNODE;

	// Allocates a new block and returns the first node of that block.
	// This function must be called while the pool lock is held, except
	// from the constructor where no other thread can access the pool yet.
	CDataNODE* Create(UINT uiDataCNT)
	{
		if (uiDataCNT == 0)
			return NULL;

		CDataNODE* pDataBLOCK = NULL;

		try
		{
			pDataBLOCK = new CDataNODE[uiDataCNT];
		}
		catch (const std::bad_alloc&)
		{
			g_LOG.CS_ODS(
				0xffff,
				">>>> ERROR:: Pool[ %s ] allocation failed. "
				"Requested: %u, total: %u, used: %d\n",
				m_PoolName.Get(),
				uiDataCNT,
				m_uiTotalDataCNT,
				m_iUsedCNT
			);

			return NULL;
		}

		m_BlockLIST.AllocNAppend(pDataBLOCK);
		m_uiTotalDataCNT += uiDataCNT;

		for (UINT i = 0; i < uiDataCNT; ++i)
		{
			pDataBLOCK[i].m_POOL_bUsed = false;

			pDataBLOCK[i].m_POOL_pNextNODE =
				(i + 1 < uiDataCNT)
				? &pDataBLOCK[i + 1]
				: NULL;
		}

		CDataNODE* pBlockHead = &pDataBLOCK[0];
		CDataNODE* pBlockTail = &pDataBLOCK[uiDataCNT - 1];

		// Append the complete new block to the free list.
		if (m_pTailNODE != NULL)
		{
			m_pTailNODE->m_POOL_pNextNODE = pBlockHead;
		}
		else
		{
			m_pHeadNODE = pBlockHead;
		}

		m_pTailNODE = pBlockTail;

		g_LOG.CS_ODS(
			0xffff,
			">>>> Pool[ %s ] Increase %u data, total: %u, used: %d, free: %u\n",
			m_PoolName.Get(),
			uiDataCNT,
			m_uiTotalDataCNT,
			m_iUsedCNT,
			m_uiTotalDataCNT - static_cast<UINT>(m_iUsedCNT)
		);

		return pBlockHead;
	}

public:
	char* GetPoolNAME()
	{
		return m_PoolName.Get();
	}

	int GetUsedCNT()
	{
		this->Lock();
		const int iUsedCNT = m_iUsedCNT;
		this->Unlock();

		return iUsedCNT;
	}

	UINT GetTotalDataCNT()
	{
		this->Lock();
		const UINT uiTotalDataCNT = m_uiTotalDataCNT;
		this->Unlock();

		return uiTotalDataCNT;
	}

	UINT GetFreeDataCNT()
	{
		this->Lock();

		const UINT uiUsedCNT =
			m_iUsedCNT > 0
			? static_cast<UINT>(m_iUsedCNT)
			: 0;

		const UINT uiFreeDataCNT =
			m_uiTotalDataCNT >= uiUsedCNT
			? m_uiTotalDataCNT - uiUsedCNT
			: 0;

		this->Unlock();

		return uiFreeDataCNT;
	}

	CDataPOOL(char* szName, UINT uiInitDataCNT, UINT uiIncDataCNT)
		: CCriticalSection(4000)
		, m_uiTotalDataCNT(0)
		, m_uiIncDataCNT(uiIncDataCNT)
		, m_iUsedCNT(0)
		, m_PoolName()
		, m_BlockLIST()
		, m_pHeadNODE(NULL)
		, m_pTailNODE(NULL)
	{
		m_PoolName.Set(szName);

		if (uiInitDataCNT > 0)
		{
			this->Create(uiInitDataCNT);
		}
	}

	virtual ~CDataPOOL()
	{
		classSLLNODE<CDataNODE*>* pBlockNODE =
			m_BlockLIST.DeleteHead();

		while (pBlockNODE != NULL)
		{
			SAFE_DELETE_ARRAY(pBlockNODE->DATA);
			SAFE_DELETE(pBlockNODE);

			pBlockNODE =
				m_BlockLIST.DeleteHead();
		}

		m_pHeadNODE = NULL;
		m_pTailNODE = NULL;
		m_uiTotalDataCNT = 0;
		m_iUsedCNT = 0;
	}

	t_DATA* Pool_Alloc()
	{
		this->Lock();

		if (m_pHeadNODE == NULL)
		{
			if (m_uiIncDataCNT == 0 ||
				this->Create(m_uiIncDataCNT) == NULL)
			{
				g_LOG.CS_ODS(
					0xffff,
					">>>> ERROR:: Pool[ %s ] exhausted. "
					"Total: %u, Used: %d\n",
					m_PoolName.Get(),
					m_uiTotalDataCNT,
					m_iUsedCNT
				);

				this->Unlock();
				return NULL;
			}
		}

		CDataNODE* pAllocatedNODE =
			m_pHeadNODE;

		m_pHeadNODE =
			pAllocatedNODE->m_POOL_pNextNODE;

		if (m_pHeadNODE == NULL)
		{
			m_pTailNODE = NULL;
		}

		pAllocatedNODE->m_POOL_pNextNODE = NULL;

		if (pAllocatedNODE->m_POOL_bUsed)
		{
			// This should never happen. It indicates a corrupted free list.
			g_LOG.CS_ODS(
				0xffff,
				">>>> ERROR:: Pool[ %s ] allocated a node already marked as used. "
				"Total: %u, Used: %d, Node: %p\n",
				m_PoolName.Get(),
				m_uiTotalDataCNT,
				m_iUsedCNT,
				pAllocatedNODE
			);

			this->Unlock();
			return NULL;
		}

		pAllocatedNODE->m_POOL_bUsed = true;
		++m_iUsedCNT;

		t_DATA* pDATA =
			static_cast<t_DATA*>(pAllocatedNODE);

		this->Unlock();

		return pDATA;
	}

	void Pool_Free(t_DATA* pDATA)
	{
		if (pDATA == NULL)
			return;

		CDataNODE* pDataNODE =
			static_cast<CDataNODE*>(pDATA);

		this->Lock();

		if (!pDataNODE->m_POOL_bUsed)
		{
			g_LOG.CS_ODS(
				0xffff,
				">>>> ERROR:: Pool[ %s ] duplicated free, "
				"used: %d, total: %u, node: %p\n",
				m_PoolName.Get(),
				m_iUsedCNT,
				m_uiTotalDataCNT,
				pDataNODE
			);

			this->Unlock();
			return;
		}

		pDataNODE->m_POOL_bUsed = false;
		pDataNODE->m_POOL_pNextNODE = NULL;

		--m_iUsedCNT;

		if (m_iUsedCNT < 0)
		{
			g_LOG.CS_ODS(
				0xffff,
				">>>> ERROR:: Pool[ %s ] used count became negative. "
				"Node: %p\n",
				m_PoolName.Get(),
				pDataNODE
			);

			m_iUsedCNT = 0;
			_ASSERT(false);
		}

		if (m_pTailNODE != NULL)
		{
			m_pTailNODE->m_POOL_pNextNODE =
				pDataNODE;
		}
		else
		{
			// Free list was empty.
			m_pHeadNODE =
				pDataNODE;
		}

		m_pTailNODE =
			pDataNODE;

		this->Unlock();
	}
};

#endif