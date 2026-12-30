#include "stdafx.h"

#include <STDLIB.H>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <map>
#include <string>
#include <vector>
#include <fcntl.h>
#include <list>
#include <cassert>
#include <memory>
#include <limits>
#include <cstring>
#include <new>

#include "crc.h"
#include "__File.h"
#include "TriggerVFS.h"
#include "VFS.h"
#include "VFS_Manager.h"
#include "ErrorEtc.h"


#include "..\..\..\Client\util\classHASH.h"
#include "..\..\..\Common\LRFileSystem\LRArchive.h"


//#define _ENCRYPTION

char UseEncryption;
char crypttable[KEYSIZE];


using LunaROSE::LRFS::LRArchive;


// ============================================================
// LunaROSE LRFS global archive
// ============================================================

static std::unique_ptr<LRArchive>
g_LRArchive;

// ============================================================
// LRFS helper
// ============================================================

static std::string GetLRArchivePath(
    const char* indexFile)
{
    if (indexFile == NULL ||
        indexFile[0] == '\0')
    {
        return "data.lr";
    }

    const std::string path(
        indexFile);

    const std::string::size_type slash =
        path.find_last_of("\\/");

    if (slash ==
        std::string::npos)
    {
        return "data.lr";
    }

    return path.substr(
        0,
        slash + 1) +
        "data.lr";
}


// ============================================================
// LRFS path resolver
// ============================================================
//
// The old ZZ engine sometimes asks TriggerVFS for paths relative
// to the old 3DDATA.VFS root, for example:
//
//     etc\shadowover.dds
//
// Our data.lr currently stores the physical 3DDATA tree:
//
//     3DDATA\ETC\shadowover.dds
//
// Try the requested path first. If that is not present, also try
// adding/removing the 3DDATA prefix. This keeps both old client
// path styles compatible without changing every engine loader.
//
static bool ResolveLRPath(
    const char* requestedPath,
    std::string& resolvedPath)
{
    resolvedPath.clear();

    if (!g_LRArchive ||
        !requestedPath ||
        requestedPath[0] == '\0')
    {
        return false;
    }

    // 1) Exact path first.
    if (g_LRArchive->FileExists(
        requestedPath))
    {
        resolvedPath =
            requestedPath;

        return true;
    }

    std::string path(
        requestedPath);

    // Do not prefix absolute Windows paths.
    const bool looksAbsolute =
        path.size() >= 2 &&
        path[1] == ':';

    if (!looksAbsolute)
    {
        // 2) Old ZZ-engine relative path -> physical 3DDATA path.
        const std::string prefixed =
            std::string("3DDATA\\") +
            path;

        if (g_LRArchive->FileExists(
            prefixed))
        {
            resolvedPath =
                prefixed;

            return true;
        }
    }

    // 3) Also support the reverse form if an archive was packed
    //    without the outer 3DDATA directory.
    if (path.size() > 7)
    {
        std::string prefix =
            path.substr(0, 7);

        for (size_t i = 0;
            i < prefix.size();
            ++i)
        {
            if (prefix[i] == '/')
                prefix[i] = '\\';

            if (prefix[i] >= 'A' &&
                prefix[i] <= 'Z')
            {
                prefix[i] =
                    static_cast<char>(
                        prefix[i] - 'A' + 'a');
            }
        }

        if (prefix == "3ddata\\")
        {
            const std::string stripped =
                path.substr(7);

            if (g_LRArchive->FileExists(
                stripped))
            {
                resolvedPath =
                    stripped;

                return true;
            }
        }
    }

    return false;
}


// ============================================================
// LRFS debug log
// ============================================================

static void LRFS_DebugLog(
    const char* text)
{
    if (!text)
        return;

    FILE* fp = NULL;

    if (fopen_s(
        &fp,
        "LRFS_debug.txt",
        "a") == 0 &&
        fp)
    {
        fprintf(
            fp,
            "%s\n",
            text);

        fclose(
            fp);
    }
}


// ============================================================
// Error
// ============================================================

short __stdcall VGetError(void)
{
    short nCurError =
        g_nLastErr;

    g_nLastErr =
        VERR_NONE;

    return nCurError;
}


// ============================================================
// Encryption table
// ============================================================

bool __stdcall InitVFS(
    DWORD key)
{
    DWORD* EAX =
        reinterpret_cast<DWORD*>(
            crypttable);

    DWORD EDI = 0;
    DWORD ECX = key;
    DWORD EDX = key + 1;

    ECX =
        ECX * 4 + 1;

    for (int i = 0;
        i < 0x400;
        ++i)
    {
        EDI =
            ECX * EDX;

        *EAX =
            EDI;

        ++EAX;

        ECX +=
            4;

        ++EDX;
    }

    return true;
}


// ============================================================
// Open VFS
// ============================================================

VHANDLE __stdcall OpenVFS(
    const char* FileName,
    const char* Mode)
{
    // --------------------------------------------------------
    // First try LunaROSE data.lr.
    //
    // LRFS is OPTIONAL during migration, but it must also be
    // able to operate on its own when one or more legacy VFS
    // files have already been removed.
    // --------------------------------------------------------

    if (!g_LRArchive)
    {
        std::unique_ptr<LRArchive>
            archive(
                new LRArchive());

        const std::string lrPath =
            GetLRArchivePath(
                FileName);

        char debugText[1024];

        sprintf_s(
            debugText,
            sizeof(debugText),
            "[LRFS] OpenVFS: trying archive %s",
            lrPath.c_str());

        LRFS_DebugLog(
            debugText);

        if (archive->Open(
            lrPath))
        {
            sprintf_s(
                debugText,
                sizeof(debugText),
                "[LRFS] OpenVFS: archive opened OK: %s",
                lrPath.c_str());

            LRFS_DebugLog(
                debugText);

            g_LRArchive =
                std::move(
                    archive);
        }
        else
        {
            sprintf_s(
                debugText,
                sizeof(debugText),
                "[LRFS] OpenVFS: archive open FAILED: %s",
                lrPath.c_str());

            LRFS_DebugLog(
                debugText);
        }
    }

    // --------------------------------------------------------
    // Try opening the legacy VFS as fallback.
    //
    // IMPORTANT:
    // Failure here must NOT make OpenVFS fail when data.lr is
    // already available. During migration INDEX.VFS may still
    // reference a VFS file that has intentionally been removed
    // because its contents now live in data.lr.
    // --------------------------------------------------------

    CVFS_Manager* pVFS =
        new (std::nothrow) CVFS_Manager;

    if (!pVFS)
        return NULL;

    if (pVFS->Open(
        FileName,
        Mode))
    {
        LRFS_DebugLog(
            "[LRFS] OpenVFS: legacy VFS opened OK");

        return reinterpret_cast<VHANDLE>(
            pVFS);
    }

    // --------------------------------------------------------
    // Legacy open failed.
    //
    // If LRFS is open, keep the manager alive as a compatibility
    // handle. Old client code expects OpenVFS() to return a
    // non-NULL VHANDLE before it will initialise VFS access.
    //
    // VOpenFile(), VFileExists(), VGetFileLength(), etc. all
    // check g_LRArchive FIRST, so this empty legacy manager is
    // only used as a harmless non-null handle and as fallback
    // for APIs that still expect a CVFS_Manager pointer.
    // --------------------------------------------------------

    if (g_LRArchive)
    {
        LRFS_DebugLog(
            "[LRFS] OpenVFS: legacy VFS open failed, continuing with LRFS-only compatibility handle");

        return reinterpret_cast<VHANDLE>(
            pVFS);
    }

    // Neither LRFS nor the legacy VFS could be opened.
    delete pVFS;

    return NULL;
}


// ============================================================
// Close VFS
// ============================================================

void __stdcall CloseVFS(
    VHANDLE hVFS)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        pVFS->Close();

        delete pVFS;
        pVFS = NULL;
    }

    // --------------------------------------------------------
    // IMPORTANT:
    //
    // Do NOT close g_LRArchive here.
    //
    // TriggerVFS can open and close legacy VFS manager handles
    // during normal client lifetime (for example around map/
    // resource transitions). data.lr is a shared global archive
    // and must remain available after those temporary managers
    // are closed.
    //
    // g_LRArchive is a static unique_ptr and will be destroyed
    // automatically when TriggerVFS.dll is unloaded/process ends.
    // --------------------------------------------------------
}


// ============================================================
// File info
// ============================================================

void __stdcall VGetFileInfo(
    VHANDLE hVFS,
    const char* FileName,
    VFileInfo* FileInfo,
    bool bCalCrc)
{
    if (!FileInfo ||
        !FileName)
    {
        return;
    }

    // LRFS first.
    if (g_LRArchive)
    {
        std::string lrResolvedPath;

        const LunaROSE::LRFS::FileEntry*
            entry = NULL;

        if (ResolveLRPath(
            FileName,
            lrResolvedPath))
        {
            entry =
                g_LRArchive->FindFile(
                    lrResolvedPath);
        }

        if (entry)
        {
            FileInfo->dwVersion =
                0;

            FileInfo->dwCRC =
                entry->crc32;

            return;
        }
    }

    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        pVFS->GetFileInfo(
            FileName,
            FileInfo,
            bCalCrc);
    }
}


// ============================================================
// Set file info
// ============================================================

bool __stdcall VSetFileInfo(
    VHANDLE hVFS,
    const char* FileName,
    VFileInfo* FileInfo)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return pVFS->SetFileInfo(
            FileName,
            FileInfo);
    }

    return false;
}


// ============================================================
// Add VFS
// ============================================================

bool __stdcall VAddVfs(
    VHANDLE hVFS,
    const char* VfsName)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return pVFS->AddVFS(
            VfsName);
    }

    return false;
}


// ============================================================
// Add File
// ============================================================

short __stdcall VAddFile(
    VHANDLE hVFS,
    const char* VfsName,
    const char* FileName,
    const char* TargetName,
    DWORD dwVersion,
    DWORD dwCrc,
    BYTE btEncType,
    BYTE btCompress,
    bool bUseDel)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        short nRes =
            pVFS->AddFile(
                VfsName,
                FileName,
                TargetName,
                dwVersion,
                dwCrc,
                btEncType,
                btCompress,
                bUseDel);

        if (nRes ==
            VADDFILE_CANTWRITE ||
            nRes ==
            VADDFILE_CANTFLUSH)
        {
            DWORD dwErrCode =
                0;

            switch (nRes)
            {
            case VADDFILE_CANTWRITE:

                dwErrCode =
                    CErrorInfo::GetError() +
                    VADDFILE_FIXEVALUE_CANTWRITE;

                break;

            case VADDFILE_CANTFLUSH:

                dwErrCode =
                    CErrorInfo::GetError() +
                    VADDFILE_FIXEVALUE_CANTFLUSH;

                break;
            }

            if (dwErrCode <= 32767 &&
                dwErrCode > 0)
            {
                nRes =
                    static_cast<short>(
                        dwErrCode);
            }
            else
            {
                nRes =
                    VADDFILE_FIOERROR_ETC;
            }
        }

        return nRes;
    }

    return VADDFILE_INVALIDHANDLE;
}


// ============================================================
// Remove File
// ============================================================

short __stdcall VRemoveFile(
    VHANDLE hVFS,
    const char* FileName)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return pVFS->RemoveFile(
            FileName);
    }

    return VRMVFILE_INVALIDHANDLE;
}


// ============================================================
// Clear blanks
// ============================================================

void __stdcall VClearBlankAll(
    VHANDLE hVFS,
    VCALLBACK_CLEARBLANKALL CallBackProc)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        pVFS->ClearBlankAll(
            CallBackProc);
    }
}


// ============================================================
// Version functions
// ============================================================

DWORD __stdcall VGetStdVersion(
    VHANDLE hVFS)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
        return pVFS->GetStdVersion();

    return 0;
}


void __stdcall VSetStdVersion(
    VHANDLE hVFS,
    DWORD dwVersion)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        pVFS->SetStdVersion(
            dwVersion);
    }
}


DWORD __stdcall VGetCurVersion(
    VHANDLE hVFS)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
        return pVFS->GetCurVersion();

    return 0;
}


void __stdcall VSetCurVersion(
    VHANDLE hVFS,
    DWORD dwVersion)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        pVFS->SetCurVersion(
            dwVersion);
    }
}


// ============================================================
// Counts
// ============================================================

int __stdcall VGetVfsCount(
    VHANDLE hVFS)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return static_cast<int>(
            pVFS->GetVFSCount());
    }

    return 0;
}


int __stdcall VGetVfsNames(
    VHANDLE hVFS,
    char** ppFiles,
    DWORD dwNum,
    short dwMaxPath)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return static_cast<int>(
            pVFS->GetVfsNames(
                ppFiles,
                dwNum,
                dwMaxPath));
    }

    return 0;
}


int __stdcall VGetFileCount(
    VHANDLE hVFS,
    const char* VfsName)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return static_cast<int>(
            pVFS->GetFileCount(
                VfsName));
    }

    return 0;
}


int __stdcall VGetTotFileCount(
    VHANDLE hVFS)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return static_cast<int>(
            pVFS->GetFileTotCount());
    }

    return 0;
}


int __stdcall VGetFileNames(
    VHANDLE hVFS,
    const char* VfsName,
    char** FileName,
    int nNum,
    int nMax)
{
    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return static_cast<int>(
            pVFS->GetFileNames(
                VfsName,
                FileName,
                nNum,
                nMax));
    }

    return 0;
}


// ============================================================
// Open file
// ============================================================

VFileHandle* __stdcall VOpenFile(
    const char* FileName,
    VHANDLE hVFS)
{
    if (!FileName)
        return NULL;

    // --------------------------------------------------------
    // LRFS gets priority.
    // --------------------------------------------------------

    std::string lrResolvedPath;

    if (ResolveLRPath(
        FileName,
        lrResolvedPath))
    {
        char debugText[1024];

        sprintf_s(
            debugText,
            sizeof(debugText),
            "[LRFS] FOUND: %s -> %s",
            FileName,
            lrResolvedPath.c_str());

        LRFS_DebugLog(
            debugText);

        const LunaROSE::LRFS::FileEntry* lrEntry =
            g_LRArchive->FindFile(
                lrResolvedPath);

        if (!lrEntry)
        {
            sprintf_s(
                debugText,
                sizeof(debugText),
                "[LRFS] FIND FAILED AFTER EXISTS: %s",
                FileName);

            LRFS_DebugLog(debugText);
            return NULL;
        }

        std::vector<uint8_t> data;

        if (!g_LRArchive->ReadFile(
            lrResolvedPath,
            data))
        {
            sprintf_s(
                debugText,
                sizeof(debugText),
                "[LRFS] READ FAILED: %s | offset=%llu stored=%llu original=%llu",
                FileName,
                static_cast<unsigned long long>(lrEntry->dataOffset),
                static_cast<unsigned long long>(lrEntry->storedSize),
                static_cast<unsigned long long>(lrEntry->originalSize));

            LRFS_DebugLog(debugText);
            return NULL;
        }

        sprintf_s(
            debugText,
            sizeof(debugText),
            "[LRFS] READ OK: %s | %llu bytes",
            FileName,
            static_cast<unsigned long long>(data.size()));

        LRFS_DebugLog(debugText);

        if (data.size() >
            static_cast<size_t>(
                LONG_MAX))
        {
            sprintf_s(
                debugText,
                sizeof(debugText),
                "[LRFS] FILE TOO LARGE: %s | %llu bytes",
                FileName,
                static_cast<unsigned long long>(data.size()));

            LRFS_DebugLog(debugText);
            return NULL;
        }

        VFileHandle* pVF =
            new (std::nothrow) VFileHandle;

        if (!pVF)
        {
            sprintf_s(
                debugText,
                sizeof(debugText),
                "[LRFS] HANDLE ALLOCATION FAILED: %s",
                FileName);

            LRFS_DebugLog(debugText);
            return NULL;
        }

        pVF->fp = NULL;
        pVF->pData = NULL;
        pVF->iAllocOffset = 0;
        pVF->sFileName = FileName;
        pVF->lStartOff = 0;
        pVF->lEndOff =
            static_cast<long>(
                data.size());
        pVF->lCurrentOffset = 0;
        pVF->btFileType = VFILETYPE_LRFS;
        pVF->btEncrypted = 0;
        pVF->hVFS = hVFS;
        pVF->hCVFS = NULL;

        if (!data.empty())
        {
            pVF->pData =
                new (std::nothrow)
                char[data.size()];

            if (!pVF->pData)
            {
                sprintf_s(
                    debugText,
                    sizeof(debugText),
                    "[LRFS] DATA ALLOCATION FAILED: %s | %llu bytes",
                    FileName,
                    static_cast<unsigned long long>(data.size()));

                LRFS_DebugLog(debugText);

                delete pVF;
                return NULL;
            }

            std::memcpy(
                pVF->pData,
                data.data(),
                data.size());
        }

        sprintf_s(
            debugText,
            sizeof(debugText),
            "[LRFS] OPEN OK: %s",
            FileName);

        LRFS_DebugLog(debugText);

        return pVF;
    }

    // --------------------------------------------------------
    // Old VFS fallback.
    // --------------------------------------------------------

    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return pVFS->OpenFile(
            FileName);
    }

    return NULL;
}


// ============================================================
// Close file
// ============================================================

void __stdcall VCloseFile(
    VFileHandle* hVFH)
{
    if (!hVFH)
        return;

    // --------------------------------------------------------
    // LunaROSE LRFS
    // --------------------------------------------------------

    if (hVFH->btFileType ==
        VFILETYPE_LRFS)
    {
        delete[] hVFH->pData;

        hVFH->pData =
            NULL;

        delete hVFH;

        return;
    }

    // --------------------------------------------------------
    // Packed legacy VFS
    // --------------------------------------------------------

    if (hVFH->hCVFS)
    {
        CVFS* pVFS =
            reinterpret_cast<
            CVFS*>(
                hVFH->hCVFS);

        pVFS->CloseFile(
            hVFH);

        return;
    }

    // --------------------------------------------------------
    // Normal external file
    // --------------------------------------------------------

    if (hVFH->btFileType ==
        VFILETYPE_EXTERNAL &&
        hVFH->fp)
    {
        fclose(
            hVFH->fp);

        hVFH->fp =
            NULL;
    }

    delete hVFH;
}


// ============================================================
// File size
// ============================================================

size_t __stdcall vfgetsize(
    VFileHandle* pVFH)
{
    if (!pVFH)
        return 0;

    return static_cast<size_t>(
        pVFH->lEndOff -
        pVFH->lStartOff);
}


// ============================================================
// Get file length by name
// ============================================================

size_t __stdcall VGetFileLength(
    VHANDLE hVFS,
    const char* FileName)
{
    if (!FileName)
        return 0;

    if (g_LRArchive)
    {
        std::string lrResolvedPath;

        const LunaROSE::LRFS::FileEntry*
            entry = NULL;

        if (ResolveLRPath(
            FileName,
            lrResolvedPath))
        {
            entry =
                g_LRArchive->FindFile(
                    lrResolvedPath);
        }

        if (entry)
        {
            return static_cast<size_t>(
                entry->originalSize);
        }
    }

    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return static_cast<size_t>(
            pVFS->GetFileLength(
                FileName));
    }

    return 0;
}


// ============================================================
// File exists
// ============================================================

bool __stdcall VFileExists(
    VHANDLE hVFS,
    const char* FileName)
{
    if (!FileName)
        return false;

    std::string lrResolvedPath;

    if (ResolveLRPath(
        FileName,
        lrResolvedPath))
    {
        return true;
    }

    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return pVFS->FileExists(
            FileName);
    }

    return false;
}


// ============================================================
// File exists in packed system
// ============================================================

bool __stdcall VFileExistsInVfs(
    VHANDLE hVFS,
    const char* FileName)
{
    if (!FileName)
        return false;

    std::string lrResolvedPath;

    if (ResolveLRPath(
        FileName,
        lrResolvedPath))
    {
        return true;
    }

    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return pVFS->FileExistsInVfs(
            FileName);
    }

    return false;
}


// ============================================================
// Read
// ============================================================

size_t __stdcall vfread(
    void* buffer,
    size_t size,
    size_t count,
    VFileHandle* pVFH)
{
    if (!pVFH ||
        !buffer ||
        size == 0 ||
        count == 0)
    {
        return 0;
    }

    // Prevent size * count overflow.
    if (count >
        (std::numeric_limits<size_t>::max)() /
        size)
    {
        return 0;
    }

    size_t stReadSize =
        size * count;

    size_t stReaded =
        0;

    size_t stItems =
        0;

    const long currentAbsolute =
        pVFH->lStartOff +
        pVFH->lCurrentOffset;

    if (currentAbsolute >=
        pVFH->lEndOff)
    {
        return 0;
    }

    const long bytesRemaining =
        pVFH->lEndOff -
        currentAbsolute;

    if (stReadSize >
        static_cast<size_t>(
            bytesRemaining))
    {
        stReadSize =
            static_cast<size_t>(
                bytesRemaining);
    }

    // --------------------------------------------------------
    // Memory backed data:
    //
    // - LRFS
    // - legacy mapped data
    // --------------------------------------------------------

    if (pVFH->pData)
    {
        stReaded =
            stReadSize;

        std::memcpy(
            buffer,
            pVFH->pData +
            pVFH->iAllocOffset +
            pVFH->lCurrentOffset,
            stReaded);
    }
    else
    {
        if (!pVFH->fp)
            return 0;

        if (fseek(
            pVFH->fp,
            currentAbsolute,
            SEEK_SET) != 0)
        {
            return 0;
        }

        stReaded =
            fread(
                buffer,
                sizeof(BYTE),
                stReadSize,
                pVFH->fp);
    }


#ifdef _ENCRYPTION

#define KEYSIZE 0x1000

    long Mpointer;

    if (pVFH->btEncrypted &&
        UseEncryption == 1)
    {
        Mpointer =
            pVFH->lCurrentOffset %
            KEYSIZE;

        for (size_t k = 0;
            k < stReaded;
            ++k)
        {
            *((char*)buffer + k) ^=
                crypttable[
                    Mpointer];

            ++Mpointer;

            Mpointer %=
                KEYSIZE;
        }
    }

#endif


    pVFH->lCurrentOffset +=
        static_cast<long>(
            stReaded);

    stItems =
        stReaded /
        size;

    return stItems;
}


// ============================================================
// Get complete data pointer
// ============================================================

void* __stdcall vfgetdata(
    size_t* psize,
    VFileHandle* pVFH)
{
    if (!pVFH)
        return NULL;

    if (!pVFH->pData)
        return NULL;

    if (psize)
    {
        *psize =
            static_cast<size_t>(
                pVFH->lEndOff -
                pVFH->lStartOff);
    }

    return pVFH->pData +
        pVFH->iAllocOffset;
}


// ============================================================
// Seek
// ============================================================

int __stdcall vfseek(
    VFileHandle* pVFH,
    long offset,
    int origin)
{
    if (!pVFH)
        return -1;

    const long fileSize =
        pVFH->lEndOff -
        pVFH->lStartOff;

    if (fileSize < 0)
        return -1;

    // Use 64-bit arithmetic internally so CUR/END calculations
    // cannot overflow a 32-bit long before validation.
    long long newPosition = 0;

    switch (origin)
    {
    case VFSEEK_SET:
        newPosition =
            static_cast<long long>(
                offset);
        break;

    case VFSEEK_CUR:
        newPosition =
            static_cast<long long>(
                pVFH->lCurrentOffset) +
            static_cast<long long>(
                offset);
        break;

    case VFSEEK_END:
        newPosition =
            static_cast<long long>(
                fileSize) +
            static_cast<long long>(
                offset);
        break;

    default:
        return -1;
    }

    // Never silently clamp invalid seeks.
    if (newPosition < 0 ||
        newPosition >
        static_cast<long long>(
            fileSize))
    {
        return -1;
    }

    const long validatedPosition =
        static_cast<long>(
            newPosition);

    // External files still use the real FILE*.
    if (pVFH->btFileType ==
        VFILETYPE_EXTERNAL &&
        pVFH->fp)
    {
        if (fseek(
            pVFH->fp,
            pVFH->lStartOff +
            validatedPosition,
            SEEK_SET) != 0)
        {
            return -1;
        }
    }

    // Update the logical cursor only after validation succeeded.
    pVFH->lCurrentOffset =
        validatedPosition;

    return 0;
}


// ============================================================
// Tell
// ============================================================

long __stdcall vftell(
    VFileHandle* pVFH)
{
    if (!pVFH)
        return 0;

    return pVFH->lCurrentOffset;
}


// ============================================================
// EOF
// ============================================================

int __stdcall vfeof(
    VFileHandle* pVFH)
{
    if (!pVFH)
        return 1;

    return
        pVFH->lCurrentOffset >=
        (pVFH->lEndOff -
            pVFH->lStartOff)
        ? 1
        : 0;
}


// ============================================================
// Test file
// ============================================================

short __stdcall VTestFile(
    VHANDLE hVFS,
    const char* FileName)
{
    if (!FileName)
        return VTEST_FILENOTEXISTS;

    // For LRFS, successful lookup/open is currently
    // sufficient for the migration stage.
    std::string lrResolvedPath;

    if (ResolveLRPath(
        FileName,
        lrResolvedPath))
    {
        const LunaROSE::LRFS::FileEntry*
            entry =
            g_LRArchive->FindFile(
                lrResolvedPath);

        if (!entry)
            return VTEST_FILENOTEXISTS;

        if (entry->originalSize == 0)
            return VTEST_ZEROLENGTH;

        return VTEST_SUCCESS;
    }

    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return pVFS->TestFile(
            FileName);
    }

    return VTEST_INVALIDHANDLE;
}


// ============================================================
// Compute CRC
// ============================================================

DWORD __stdcall ComputeCrc(
    VHANDLE hVFS,
    const char* FileName)
{
    if (!FileName)
        return 0;

    // LRFS stores CRC in its entry.
    // Currently the V1 writer leaves this at 0 until
    // we implement real CRC generation.
    if (g_LRArchive)
    {
        std::string lrResolvedPath;

        const LunaROSE::LRFS::FileEntry*
            entry = NULL;

        if (ResolveLRPath(
            FileName,
            lrResolvedPath))
        {
            entry =
                g_LRArchive->FindFile(
                    lrResolvedPath);
        }

        if (entry)
        {
            return entry->crc32;
        }
    }

    CVFS_Manager* pVFS =
        reinterpret_cast<
        CVFS_Manager*>(
            hVFS);

    if (pVFS)
    {
        return pVFS->ComputeCrc(
            FileName);
    }

    return 0;
}