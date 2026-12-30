#include "stdafx.h"
#include "VFSManager.h"
#include "CFileSystemNormal.h"
#include "CFileSystemTriggerVFS.h"

#include <algorithm>


CVFSManager __SingletonVFSManager;

static void VFSManager_DebugLog(const char* text)
{
    if (!text)
        return;

    FILE* fp = NULL;

    if (fopen_s(&fp, "VFSManager_debug.txt", "a") == 0 && fp)
    {
        fprintf(fp, "%s\n", text);
        fclose(fp);
    }
}

CVFSManager::CVFSManager()
{
    m_hVFile = NULL;
    m_iVFSType = VFS_NORMAL;
}

CVFSManager::~CVFSManager()
{
    ReleaseAll();
}


/// Get current file system
CFileSystem* CVFSManager::GetNewFileSystem(
    int iVFSType)
{
    CFileSystem* pFileSystem = NULL;

    switch (iVFSType)
    {
    case VFS_NORMAL:
    {
        pFileSystem =
            static_cast<CFileSystem*>(
                new CFileSystemNormal());
    }
    break;

    case VFS_TRIGGER_VFS:
    {
        if (m_hVFile == NULL)
        {
            pFileSystem =
                static_cast<CFileSystem*>(
                    new CFileSystemNormal());

            break;
        }

        CFileSystemTriggerVFS* pFsVFS =
            new CFileSystemTriggerVFS();

        pFsVFS->SetVFS(
            m_hVFile);

        pFileSystem =
            static_cast<CFileSystem*>(
                pFsVFS);
    }
    break;
    }

    return pFileSystem;
}


bool CVFSManager::InitVFS(
    int iVFSType,
    int iReserveCount /*=10*/)
{
    ReleaseAll();

    m_iVFSType =
        iVFSType;

    if (iVFSType == VFS_TRIGGER_VFS &&
        m_hVFile == NULL)
    {
        if (g_pCApp)
        {
            g_pCApp->ErrorBOX(
                "먼저 VFS를 설정하시오",
                "ERROR");
        }

        return false;
    }

    CFileSystem* pFileSystem =
        NULL;

    for (int i = 0;
        i < iReserveCount;
        ++i)
    {
        pFileSystem =
            GetNewFileSystem(
                iVFSType);

        if (pFileSystem == NULL)
        {
            ReleaseAll();
            return false;
        }

        m_VFSList.push_back(
            pFileSystem);
    }

    return true;
}


/// util function for for_each
void ReleaseSingleVFS(
    CFileSystem* pFileSystem)
{
    if (pFileSystem != NULL)
    {
        delete pFileSystem;
        pFileSystem = NULL;
    }
}


void CVFSManager::ReleaseAll()
{
    std::for_each(
        m_VFSList.begin(),
        m_VFSList.end(),
        ReleaseSingleVFS);

    std::for_each(
        m_VFSUsedList.begin(),
        m_VFSUsedList.end(),
        ReleaseSingleVFS);

    m_VFSList.clear();
    m_VFSUsedList.clear();
}


CFileSystem* CVFSManager::GetFileSystem()
{
    CFileSystem* pFileSystem =
        NULL;

    if (m_VFSList.empty())
    {
        pFileSystem =
            GetNewFileSystem(
                m_iVFSType);

        if (pFileSystem == NULL)
            return NULL;

        m_VFSList.push_back(
            pFileSystem);
    }

    pFileSystem =
        m_VFSList.back();

    m_VFSList.pop_back();

    m_VFSUsedList.push_back(
        pFileSystem);

    return pFileSystem;
}


void CVFSManager::ReturnToManager(
    CFileSystem* pFileSystem)
{
    if (pFileSystem == NULL)
        return;

    m_VFSUsedList.remove(
        pFileSystem);

    m_VFSList.push_back(
        pFileSystem);
}


// ============================================================
// File existence
// ============================================================
//
// IMPORTANT:
// For TriggerVFS mode, do NOT borrow a CFileSystem object from
// the pool just to test existence.
//
// The TriggerVFS API is already the central compatibility layer
// and VFileExists() is LRFS-aware:
//
//     loose/legacy client
//           |
//     TriggerVFS.dll
//           |
//     data.lr first
//           |
//     legacy VFS fallback
//
// Calling VFileExists() directly also prevents an old/normal
// CFileSystem object in the pool from incorrectly reporting that
// a data.lr-only file does not exist.
//
bool CVFSManager::IsExistFile(
    const char* pFileName)
{
    if (pFileName == NULL ||
        pFileName[0] == '\0')
    {
        return false;
    }

    char debugText[1024];

    sprintf_s(
        debugText,
        sizeof(debugText),
        "[VFSManager] CHECK: %s | type=%d | handle=%p",
        pFileName,
        m_iVFSType,
        m_hVFile);

    VFSManager_DebugLog(
        debugText);

    // --------------------------------------------------------
    // TriggerVFS / LRFS path
    // --------------------------------------------------------
    if (m_iVFSType == VFS_TRIGGER_VFS &&
        m_hVFile != NULL)
    {
        const bool bExists =
            ::VFileExists(
                m_hVFile,
                pFileName);

        sprintf_s(
            debugText,
            sizeof(debugText),
            "[VFSManager] RESULT: %s | TriggerVFS=%s",
            pFileName,
            bExists ? "TRUE" : "FALSE");

        VFSManager_DebugLog(
            debugText);

        return bExists;
    }

    // --------------------------------------------------------
    // Normal filesystem mode
    // --------------------------------------------------------
    CFileSystem* pFileSystem =
        GetFileSystem();

    if (pFileSystem == NULL)
    {
        sprintf_s(
            debugText,
            sizeof(debugText),
            "[VFSManager] RESULT: %s | NormalFS=NULL | FALSE",
            pFileName);

        VFSManager_DebugLog(
            debugText);

        return false;
    }

    const bool bExists =
        pFileSystem->IsExist(
            pFileName);

    sprintf_s(
        debugText,
        sizeof(debugText),
        "[VFSManager] RESULT: %s | NormalFS=%s",
        pFileName,
        bExists ? "TRUE" : "FALSE");

    VFSManager_DebugLog(
        debugText);

    ReturnToManager(
        pFileSystem);

    return bExists;
}