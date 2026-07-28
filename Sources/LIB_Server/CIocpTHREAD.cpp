#include <windows.h>
#include <tchar.h>
#include <crtdbg.h>
#include "classLOG.h"
#include "CIocpTHREAD.h"

CIocpTHREAD::CIocpTHREAD(bool bCreateSuspended)
	: classTHREAD(bCreateSuspended)
	, m_hIOCP(nullptr)
	, m_iThreadNO(0)
{
}

void CIocpTHREAD::Execute()
{
	DWORD dwBytesIO = 0;
	DWORD dwCompletionKey = 0;
	LPOVERLAPPED lpOverlapped = nullptr;

	g_LOG.CS_ODS(0xffff,
		">>>> CIocpTHREAD::Execute() ThreadID: %d(0x%x), WorkerNO: %d\n",
		this->ThreadID, this->ThreadID, m_iThreadNO);

	while (!Terminated)
	{
		dwBytesIO = 0;
		dwCompletionKey = 0;
		lpOverlapped = nullptr;

		BOOL bResult = GetQueuedCompletionStatus(
			m_hIOCP,
			&dwBytesIO,
			&dwCompletionKey,
			&lpOverlapped,
			INFINITE);

		if ((int)dwBytesIO == -1 && lpOverlapped == nullptr)
			break;

		if (!bResult)
		{
			if (lpOverlapped != nullptr)
			{
				DWORD dwErrCODE = ::GetLastError();
				if (dwErrCODE != ERROR_NETNAME_DELETED &&
					dwErrCODE != ERROR_OPERATION_ABORTED)
				{
					g_LOG.CS_ODS(0xffff,
						"$$$$ ERROR[%d]:: socketIdx: %d\n",
						dwErrCODE, dwCompletionKey);
				}

				STATUS_ReturnFALSE(lpOverlapped, dwCompletionKey);
				continue;
			}

			g_LOG.CS_ODS(0xffff,
				"* ERROR:: WorkerThread ID: %d(0x%x), WorkerNO: %d: lpOverlapped == NULL\n",
				this->ThreadID, this->ThreadID, m_iThreadNO);
			break;
		}

		if (dwBytesIO == 0)
		{
			if (lpOverlapped != nullptr)
				STATUS_ReturnFALSE(lpOverlapped, dwCompletionKey);
			continue;
		}

		STATUS_ReturnTRUE(lpOverlapped, dwCompletionKey, dwBytesIO);
	}

	g_LOG.CS_ODS(0xffff,
		"<<<< CIocpTHREAD::Execute() ThreadID: %d(0x%x), WorkerNO: %d\n",
		this->ThreadID, this->ThreadID, m_iThreadNO);
}

bool CIocpTHREAD::Init(HANDLE hIOCP, int iThreadNO)
{
	m_hIOCP = hIOCP;
	m_iThreadNO = iThreadNO;
	return true;
}

void CIocpTHREAD::Free(void)
{
	this->Terminate();

	g_LOG.CS_ODS(0xffff,
		">>> CIocpTHREAD::Free ThreadID: %d(0x%x), WorkerNO: %d\n",
		this->ThreadID, this->ThreadID, m_iThreadNO);

	do
	{
		if (0 == ::PostQueuedCompletionStatus(m_hIOCP, -1, 0, NULL))
		{
			g_LOG.CS_ODS(0xffff,
				"ThreadWORKER::Free() PostQueuedCompletionStatus() return 0, LastERROR: %d(0x%x)",
				GetLastError(), GetLastError());
			break;
		}
	} while (!this->IsFinished());

	g_LOG.CS_ODS(0xffff,
		"<<< CIocpTHREAD::Free ThreadID: %d(0x%x), WorkerNO: %d\n",
		this->ThreadID, this->ThreadID, m_iThreadNO);
}