#ifndef __TRIGGERVFS_H__
#define __TRIGGERVFS_H__

#include <windows.h>
#include <io.h>
#include <map>
#include <string>
#include <vector>
#include "DllMain.h"
#include <stdio.h>

#pragma warning(disable:4251)

#ifdef __DLL
#ifdef TRIGGERVFS_EXPORTS
#define TRIGGERVFS_API __declspec(dllexport)
#else
#define TRIGGERVFS_API __declspec(dllimport)
#endif
#else
#define TRIGGERVFS_API
#endif

#define VHANDLE void*

typedef void(__stdcall* VCALLBACK_CLEARBLANKALL)(int);

#define VFILETYPE_PACKED     0
#define VFILETYPE_EXTERNAL   1
#define VFILETYPE_LRFS       2

struct FileEntry
{
    std::string sFileName;

    long lFileOffset;
    long lFileLength;
    long lBlockSize;

    BYTE cDeleted;
    BYTE btCompressType;
    BYTE btEncType;

    DWORD dwVersion;
    DWORD dwCRC;
};

struct VFileInfo
{
    DWORD dwVersion;
    DWORD dwCRC;
};

struct VFileHandle
{
    FILE* fp;
    char* pData;
    int iAllocOffset;

    std::string sFileName;

    long lStartOff;
    long lEndOff;
    long lCurrentOffset;

    BYTE btFileType;
    BYTE btEncrypted;

    VHANDLE hVFS;
    VHANDLE hCVFS;
};

extern char UseEncryption;

#ifdef __cplusplus
extern "C" {
#endif

#define VFSEEK_CUR SEEK_CUR
#define VFSEEK_END SEEK_END
#define VFSEEK_SET SEEK_SET

    TRIGGERVFS_API bool __stdcall InitVFS(DWORD key);

    TRIGGERVFS_API bool __stdcall __ConvertPath(
        const char* path,
        char* path2);

    TRIGGERVFS_API VHANDLE __stdcall OpenVFS(
        const char* FileName,
        const char* Mode = "r");

    TRIGGERVFS_API void __stdcall CloseVFS(
        VHANDLE hVFS);

    TRIGGERVFS_API bool __stdcall VAddVfs(
        VHANDLE hVFS,
        const char* VfsName);

    TRIGGERVFS_API short __stdcall VAddFile(
        VHANDLE hVFS,
        const char* VfsName,
        const char* FileName,
        const char* TargetName,
        DWORD dwVersion,
        DWORD dwCrc,
        BYTE btEncType,
        BYTE btCompress,
        bool bUseDel);

    TRIGGERVFS_API short __stdcall VRemoveFile(
        VHANDLE hVFS,
        const char* FileName);

    TRIGGERVFS_API void __stdcall VClearBlankAll(
        VHANDLE hVFS,
        VCALLBACK_CLEARBLANKALL CallBackProc = NULL);

    TRIGGERVFS_API void __stdcall VGetFileInfo(
        VHANDLE hVFS,
        const char* FileName,
        VFileInfo* FileInfo,
        bool bCalCrc);

    TRIGGERVFS_API bool __stdcall VSetFileInfo(
        VHANDLE hVFS,
        const char* FileName,
        VFileInfo* FileInfo);

    TRIGGERVFS_API int __stdcall VGetVfsCount(
        VHANDLE hVFS);

    TRIGGERVFS_API int __stdcall VGetVfsNames(
        VHANDLE hVFS,
        char** ppFiles,
        DWORD dwNum,
        short dwMaxPath);

    TRIGGERVFS_API int __stdcall VGetFileCount(
        VHANDLE hVFS,
        const char* VfsName);

    TRIGGERVFS_API int __stdcall VGetTotFileCount(
        VHANDLE hVFS);

    TRIGGERVFS_API int __stdcall VGetFileNames(
        VHANDLE hVFS,
        const char* VfsName,
        char** FileName,
        int nNum,
        int nMax);

    TRIGGERVFS_API DWORD __stdcall VGetStdVersion(
        VHANDLE hVFS);

    TRIGGERVFS_API void __stdcall VSetStdVersion(
        VHANDLE hVFS,
        DWORD dwVersion);

    TRIGGERVFS_API DWORD __stdcall VGetCurVersion(
        VHANDLE hVFS);

    TRIGGERVFS_API void __stdcall VSetCurVersion(
        VHANDLE hVFS,
        DWORD dwVersion);

    TRIGGERVFS_API VFileHandle* __stdcall VOpenFile(
        const char* FileName,
        VHANDLE hVFS);

    TRIGGERVFS_API void __stdcall VCloseFile(
        VFileHandle* hVFH);

    TRIGGERVFS_API size_t __stdcall vfread(
        void* buffer,
        size_t size,
        size_t count,
        VFileHandle* pVFH);

    TRIGGERVFS_API void* __stdcall vfgetdata(
        size_t* psize,
        VFileHandle* pVFH);

    TRIGGERVFS_API int __stdcall vfseek(
        VFileHandle* pVFH,
        long offset,
        int origin);

    TRIGGERVFS_API long __stdcall vftell(
        VFileHandle* pVFH);

    TRIGGERVFS_API int __stdcall vfeof(
        VFileHandle* pVFH);

    TRIGGERVFS_API size_t __stdcall vfgetsize(
        VFileHandle* pVFH);

    TRIGGERVFS_API size_t __stdcall VGetFileLength(
        VHANDLE hVFS,
        const char* FileName);

    TRIGGERVFS_API bool __stdcall VFileExists(
        VHANDLE hVFS,
        const char* FileName);

    TRIGGERVFS_API bool __stdcall VFileExistsInVfs(
        VHANDLE hVFS,
        const char* FileName);

    TRIGGERVFS_API short __stdcall VGetError(void);

    TRIGGERVFS_API short __stdcall VTestFile(
        VHANDLE hVFS,
        const char* FileName);

    TRIGGERVFS_API DWORD __stdcall ComputeCrc(
        VHANDLE hVFS,
        const char* FileName);

#ifdef __cplusplus
}
#endif

extern short g_nLastErr;

#define VERR_NONE                  0
#define VERR_DELETE_CANTFIND       1
#define VERR_MEM_ALLOCFAIL         2

#define VTEST_SUCCESS              0
#define VTEST_INVALIDHANDLE        1
#define VTEST_CANTOPEN             2
#define VTEST_NOTENOUGHMEM         3
#define VTEST_LENGTHNOTMATCH       4
#define VTEST_CRCNOTMATCH          5
#define VTEST_FILENOTEXISTS        6
#define VTEST_INVALIDRANGE         7
#define VTEST_OUTFILE              8
#define VTEST_CANTKNOWVFSINFO      9
#define VTEST_ZEROLENGTH           10

struct VfsInfo
{
    long lStartOff;
    long lEndOff;
};

#define VADDFILE_SUCCESS               0
#define VADDFILE_INVALIDHANDLE         1
#define VADDFILE_INVALIDVFS            2
#define VADDFILE_CANTOPENFILE          3
#define VADDFILE_EXISTSALREADY         4
#define VADDFILE_DONTEXIST             5
#define VADDFILE_MEMALLOCFAIL          6
#define VADDFILE_CANTWRITE             7
#define VADDFILE_CANTFLUSH             8
#define VADDFILE_CVFS_AddFile_FAILURE  9
#define VADDFILE_ZEROFILESIZE          10
#define VADDFILE_FIOERROR_ETC          11
#define VADDFILE_CVFS_AddFile_NONOE    12

#define VADDFILE_FIXEVALUE_CANTWRITE   15000
#define VADDFILE_FIXEVALUE_CANTFLUSH   20000

#define VRMVFILE_SUCCESS            0
#define VRMVFILE_INVALIDVFS         1
#define VRMVFILE_MEMALLOCFAIL       2
#define VRMVFILE_DONTEXIST          3
#define VRMVFILE_INVALIDHANDLE      4

#endif